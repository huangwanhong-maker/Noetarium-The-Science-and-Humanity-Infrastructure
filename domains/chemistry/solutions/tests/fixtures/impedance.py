"""Continuum DC and complex frequency-domain collocation in SciPy."""
import os
from pathlib import Path
import numpy as np
import scipy
from scipy.integrate import solve_bvp

from transport import epsilon, faraday, vt

length = 12e-9
z = np.array([1., -1., -2.])[:, None]
diffusion = np.array([1.2e-9, 1.9e-9, .85e-9])[:, None]
left, right = np.array([12., 8., 2.]), np.array([8., 4., 2.])
alpha = length**2*faraday/(epsilon*vt)
mesh = np.linspace(0., 1., 101)


def base():
    # Unlike the transient reference, the DC state is solved in linear
    # concentration variables with each ionic flux as an extra field.
    drive = .035/vt

    def ode(x, y):
        c = y[2:5]
        rho = np.sum(z*c, axis=0)-3*np.sin(np.pi*x)**2
        return np.vstack((y[1], -alpha*rho, -y[5:]-z*y[1]*c, np.zeros_like(c)))

    def ends(a, b):
        return np.r_[a[0], b[0]-drive, a[2:5]-left, b[2:5]-right]

    c = left[:, None]*(1-mesh)+right[:, None]*mesh
    guess = np.vstack((drive*mesh, np.full_like(mesh, drive), c, np.zeros_like(c)))
    solution = solve_bvp(ode, ends, mesh, guess, tol=2e-10, bc_tol=1e-13, max_nodes=20000)
    if not solution.success:
        raise RuntimeError(solution.message)
    return solution.sol


def reference(dc, mode, frequency):
    iw = 2j*np.pi*frequency

    def ode(x, y):
        if mode == 0:
            operating = dc(x)
            field, concentrations = operating[1], operating[2:5]
        else:
            field, concentrations = 0, left[:, None]
        c = y[2:5]
        return np.vstack((y[1], -alpha*np.sum(z*c, axis=0),
                          -y[5:]-z*(field*c+concentrations*y[1]),
                          -iw*length**2/diffusion*c))

    def ends(a, b):
        # A drive of one thermal voltage. The two surface conditions select
        # either zero flux perturbation or fixed reservoir concentrations.
        return np.r_[a[0]-.5, b[0]+.5, a[5:] if mode == 1 else a[2:5],
                     b[2:5] if mode == 0 else b[5:]]

    # Real block form avoids loss of precision in complex residual control.
    def unpack(y):
        return y[:8]+1j*y[8:]

    def pack(y):
        return np.concatenate((y.real, y.imag))

    def linear_ode(x, y):
        return pack(ode(x, unpack(y)))

    def jac(x, y):
        return np.stack([linear_ode(x, col[:, None]*np.ones_like(y))
                         for col in np.eye(16)], axis=1)

    guess = np.zeros((16, len(mesh)))
    guess[0], guess[1] = .5-mesh, -1.
    solution = solve_bvp(linear_ode, lambda a, b: pack(ends(unpack(a), unpack(b))),
                         mesh, guess, tol=2e-8, bc_tol=1e-11, max_nodes=10000, fun_jac=jac)
    if not solution.success:
        raise RuntimeError(f'{mode}, {frequency}, {solution.message}')
    response = unpack(solution.sol(np.array([0., .5, 1.])))
    plate = -epsilon*response[1, 0]/length
    rates = response[5:, 0]*diffusion[:, 0]/(vt*length)
    admittance = faraday*np.sum(z[:, 0]*rates)+iw*plate
    row = [mode, frequency]
    for value in [admittance, plate, response[0, 1], *(response[2:5, 1]/vt)]:
        row.extend((value.real, value.imag))
    return row


if __name__ == '__main__':
    root = Path(os.environ.get('SCIENCE_CACHE', Path(__file__).resolve().parents[5] / 'data/cache'))
    path = root / 'impedance/reference.txt'
    dc = base()
    rows = np.array([reference(dc, mode, frequency)
                     for mode in range(3) for frequency in (1e5, 1e7, 3e8)])
    if not np.all(np.isfinite(rows)):
        raise ValueError('nonfinite harmonic reference')
    path.parent.mkdir(parents=True, exist_ok=True)
    np.savetxt(path, rows, fmt='%.17g', header=f'SciPy {scipy.__version__} harmonic PNP')
    print(path)
