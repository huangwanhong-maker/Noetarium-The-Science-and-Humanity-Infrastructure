"""Independent continuous steady and semidiscrete transient PNP references."""
import os
from pathlib import Path
import numpy as np
import scipy
from scipy import constants as sc
from scipy.integrate import solve_bvp, solve_ivp
from scipy.optimize import brentq

epsilon = 78.37*sc.epsilon_0
vt = sc.Boltzmann*298.15/sc.elementary_charge
faraday = sc.Avogadro*sc.elementary_charge


def stationary(drop):
    length = 12e-9
    z = np.array([1, -1, -2])
    diffusion = np.array([1.2e-9, 1.9e-9, .85e-9])
    left, right = np.array([12., 8., 2.]), np.array([8., 4., 2.])
    field = drop/vt

    # x is distance divided by channel length. Unknown parameters are
    # fluxes multiplied by length / diffusivity, constant along the pore.
    def ode(x, values, flux):
        grad = values[1]
        c = np.exp(values[2:])
        rho = np.sum(z[:, None]*c, axis=0)-3*np.sin(np.pi*x)**2
        slope = -flux[:, None]/c-z[:, None]*grad
        return np.vstack((grad, -length**2*faraday*rho/(epsilon*vt), slope))

    def ends(a, b, flux):
        return np.r_[a[0], b[0]-field, a[2:]-np.log(left), b[2:]-np.log(right)]

    x = np.linspace(0, 1, 101)
    guess = np.vstack((field*x, np.full_like(x, field),
                       np.log(left[:, None]*(1-x)+right[:, None]*x)))
    flux = left-right-z*field*(left+right)/2
    sol = solve_bvp(ode, ends, x, guess, p=flux, tol=1e-10, bc_tol=1e-12, max_nodes=10000)
    if not sol.success:
        raise RuntimeError(sol.message)
    rates = sol.p*diffusion/length
    values = sol.sol(np.linspace(0., 1., 5))
    charge = epsilon*vt/length*np.array([-values[1, 0], values[1, -1]])
    return [drop, faraday*np.dot(z, rates), *rates, *charge, *(vt*values[0]),
            *np.exp(values[2:]).ravel()]


def transient():
    # Isolate temporal error by integrating the same 24-interval flux
    # discretization with an explicit high-order method in linear c space.
    n, length, voltage, time = 24, 10e-9, .04, 8e-9
    dx = length/n
    z = np.array([1., -1.])[:, None]
    diffusion = np.array([1.3e-9, 2e-9])[:, None]
    j = np.arange(n+1)
    green = np.minimum(j[:, None], j)*(n-np.maximum(j[:, None], j))/n
    weights = np.ones(n+1)
    weights[[0, -1]] = .5

    def solve_poisson(c):
        return j/n*voltage/vt + dx**2*faraday/(epsilon*vt)*(green @ (c[0]-c[1]))

    def rhs(t, y):
        c = y.reshape(2, n+1)
        u = z*np.diff(solve_poisson(c))
        # Integrate the local linear drift equation with a constant field.
        resistance = np.divide(np.expm1(u), u, out=np.ones_like(u), where=(u != 0))
        rates = diffusion/dx*(c[:, :-1]-np.exp(u)*c[:, 1:])/resistance
        return (-np.diff(np.pad(rates, ((0, 0), (1, 1))), axis=1)/(dx*weights)).ravel()

    sol = solve_ivp(rhs, (0, time), np.full(2*(n+1), 10.), method='DOP853',
                    rtol=1e-12, atol=1e-12, max_step=.5*dx**2/np.max(diffusion))
    if not sol.success:
        raise RuntimeError(sol.message)
    c = sol.y[:, -1].reshape(2, n+1)
    v = vt*solve_poisson(c)
    charge = epsilon*(v[0]-v[1])/dx-.5*dx*faraday*(c[0, 0]-c[1, 0])
    return [time, charge, *v[::6], *c[:, ::6].ravel()]


if __name__ == '__main__':
    root = Path(os.environ.get('SCIENCE_CACHE', Path(__file__).resolve().parents[5] / 'data/cache'))
    path = root / 'transport/reference.txt'
    rows = [stationary(drop) for drop in (-.035, 0., .045)]
    rows.append([brentq(lambda v: stationary(v)[1], -.04, .04, xtol=1e-14)])
    rows.append(transient())
    if not all(np.all(np.isfinite(row)) for row in rows):
        raise ValueError('nonfinite transport reference')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(f'# SciPy {scipy.__version__} PNP\n'
                    + ''.join(' '.join(format(v, '.17g') for v in row)+'\n' for row in rows))
    print(path)
