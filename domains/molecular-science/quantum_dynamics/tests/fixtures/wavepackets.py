"""Independent stationary scattering, dense propagation and analytic packet averages.

Run with Python, NumPy and SciPy. No calls into the C++ implementation.
See ../../wavepackets.md for the channel and phase conventions.
"""
import numpy as np
from scipy import integrate, linalg


def propagator():
    # Full unitary DFT and a dense Hermitian eigensystem, no split steps.
    def axis(n, dx, mass):
        modes = np.arange(-(n//2), (n+1)//2)
        k = modes*2*np.pi/(n*dx)
        plane = np.exp(1j*dx*np.outer(np.arange(n), k))/np.sqrt(n)
        return plane @ np.diag(k*k/(2*mass)) @ plane.conj().T

    kinetic = np.kron(axis(7, .8, 1.2), np.eye(5))+np.kron(np.eye(7), axis(5, 1., 2.3))
    x, y = np.meshgrid(.8*np.arange(7)-2.4, np.arange(5)-2., indexing="ij")
    x, y = x.ravel(), y.ravel()
    potential = np.zeros((3, 3, x.size), complex)
    potential[0, 0] = .12*x*x+.15*y*y
    potential[1, 1] = .27-.2*x+.05*y
    potential[2, 2] = -.38+.17*y+.15*x
    potential[0, 1] = .3+.08j*y
    potential[0, 2] = .09*x-.07j
    potential[1, 2] = -.17*y+.06j*x
    for i, j in zip(*np.tril_indices(3, -1)):
        potential[i, j] = np.conj(potential[j, i])
    operator = np.kron(np.eye(3), kinetic)+np.block([[np.diag(v) for v in row] for row in potential])
    phi = np.exp(-((x+.31)/1.4)**2-((y-.5)/1.56)**2+1j*(.63*(x+.31)-.23*(y-.5)))
    initial = np.kron([1., .25j, -.18+.13j], phi)
    initial /= linalg.norm(initial)
    energies, basis = linalg.eigh(operator)
    final = basis @ (np.exp(-1.2j*energies)*(basis.conj().T@initial))
    reduced = final.reshape(3, -1) @ final.reshape(3, -1).conj().T
    energy = (initial.conj() @ operator @ initial).real
    print("3-state mean energy, sigma", energy, linalg.norm(operator@initial-energy*initial))
    print("state [4, 46, 98]", final[[4, 46, 98]].tolist())
    print("correlation", np.vdot(initial, final))
    print("electronic density", reduced.tolist())


def stationary(energy, end, tol):
    # Tully I, both channels open. Propagate the boundary-value problem
    # as a 4x4 fundamental matrix then match exact exterior traveling waves.
    mass = 2000.

    def rhs(x, column):
        h = .01*np.sign(x)*(1-np.exp(-1.6*abs(x)))
        g = .005*np.exp(-x*x)
        v = np.array([[h-energy, g], [g, -h-energy]])
        a = column.reshape(4, 4)
        return np.vstack([a[2:], 2*mass*(v @ a[:2])]).ravel()

    state = np.eye(4).ravel()
    for a, b in [(-end, 0.), (0., end)]:
        solution = integrate.solve_ivp(rhs, [a, b], state, method="DOP853", rtol=tol, atol=tol/10.)
        assert solution.success
        state = solution.y[:, -1]

    def modes(x, direction):
        k = np.sqrt(2*mass*(energy-np.sign(x)*np.array([.01, -.01])))
        wave = np.diag(np.sqrt(mass/k)*np.exp(direction*1j*x*k))
        return np.vstack([wave, direction*1j*k*wave])

    transfer = state.reshape(4, 4)
    incident = transfer @ modes(-end, 1)
    matching = np.hstack([transfer @ modes(-end, -1), -modes(end, 1)])
    amplitudes = linalg.solve(matching, -incident)
    np.testing.assert_allclose(amplitudes.conj().T @ amplitudes, np.eye(2), atol=1e-8, rtol=0)
    return amplitudes[:, 0]


def barrier():
    # Analytic sech^2 transmission averaged over the incident momentum density.
    def integrand(p):
        a, b = np.sinh(np.pi*p), np.cosh(np.pi*np.sqrt(15)/2)
        return (a*a/(a*a+b*b))*np.sqrt(2/np.pi)*2.5*np.exp(-2*2.5**2*(p-2)**2)

    print("Eckart packet transmission", integrate.quad(integrand, 0., 6., epsabs=1e-13, epsrel=1e-13))


if __name__ == "__main__":
    propagator()
    barrier()
    for e in [.022, .026, .030]:
        amp = stationary(e, 16., 2e-13)
        np.testing.assert_allclose(amp, stationary(e, 13., 2e-12), atol=2e-8, rtol=0)
        print("energy", e, "reflection / transmission", amp.tolist(), "probabilities", (abs(amp)**2).tolist())
