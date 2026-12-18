"""Independent reference for check_orbit_determination.cpp. Run with Python, NumPy and SciPy.

Integrate Cartesian equations on both sides of the initial epoch, solve the
light cone with Brent's method, and use finite-difference least squares.
"""
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import brentq, least_squares

gm, c = .000295912208285591, 173.14463267424
r, inc, phase = 1.55, .65, -.5
times = np.array([-44., -33., -26., -18., -13., -6., 0., 5., 11., 19., 25., 32., 44.])
arcsec = np.pi / 648000.


def station(t):
    u = .35 + np.sqrt(gm) * t
    return np.array([np.cos(u), np.sin(u), 0.])


def circular(t):
    u = phase + t * np.sqrt(gm / r**3)
    return r * np.array([np.cos(u), np.cos(inc) * np.sin(u), np.sin(inc) * np.sin(u)])


def light_cone(position, t):
    q = station(t)
    tau = brentq(lambda d: np.linalg.norm(position(t-d) - q) - c*d, 0., .1, xtol=1e-16)
    vector = position(t-tau) - q
    return vector / np.linalg.norm(vector), c*tau


def frame(ra, dec):
    ca, sa, cd, sd = np.cos(ra), np.sin(ra), np.cos(dec), np.sin(dec)
    return np.array([[ca * cd, sa * cd, sd], [-sa, ca, 0.], [-ca * sd, -sa * sd, cd]])


def observation(i, t):
    (x, y, z), _ = light_cone(circular, t)
    e, n = arcsec * np.array([.19 + .03 * (i % 3), .29 - .02 * (i % 4)])
    corr = -.45 if i % 2 else .6
    lower = np.linalg.cholesky([[e**2, e * n * corr], [e * n * corr, n**2]])
    de, dn = lower @ [1.4 * np.sin(2.5 * i + .35), 1.2 * np.cos(1.4 * i - .27)]
    ra, dec = np.arctan2(y, x), np.arcsin(z)
    return frame(ra + de / np.cos(dec), dec + dn), np.linalg.inv(lower)


observations = [observation(i, t) for i, t in enumerate(times)]


def positions(state):
    def rhs(t, y):
        return np.r_[y[3:], -gm * y[:3] / np.linalg.norm(y[:3])**3]

    def integrate(limit):
        sol = solve_ivp(rhs, (0., limit), state, method="DOP853", rtol=4e-14, atol=1e-16, dense_output=True)
        assert sol.success
        return sol.sol

    backward, forward = integrate(-45.), integrate(68.)
    return lambda t: (backward(t) if t < 0. else forward(t))[:3]


def residuals(state):
    position = positions(state)
    errors = []
    for t, (basis, whitening) in zip(times, observations):
        n, _ = light_cone(position, t)
        theta = 2 * np.arcsin(np.linalg.norm(n - basis[0]) / 2)
        errors.extend(whitening @ (basis[1:] @ n) / np.sinc(theta / np.pi))
    return np.array(errors)


def prediction(state):
    n, distance = light_cone(positions(state), 67.)
    return np.r_[np.arctan2(n[1], n[0]) % (2 * np.pi), np.arcsin(n[2]), distance]


def jacobian(f, state):
    steps = np.diag(np.repeat([3.e-6, 3.e-8], 3))
    return np.array([(f(state+h) - f(state-h)) / (2 * sum(h)) for h in steps]).T


if __name__ == "__main__":
    approximate_velocity = (circular(.1) - circular(-.1)) / .2
    initial = np.r_[circular(0.), approximate_velocity]
    fit = least_squares(residuals, initial, jac=lambda x: jacobian(residuals, x), x_scale="jac", xtol=1e-13)
    assert fit.success
    _, s, vt = np.linalg.svd(fit.jac, full_matrices=False)
    cov = (vt.T / s**2) @ vt
    predicted = prediction(fit.x)
    h = jacobian(prediction, fit.x)
    h[0] *= np.cos(predicted[1])
    sky = h @ cov @ h.T
    np.set_printoptions(precision=14)
    print("chi squared", 2 * fit.cost)
    print("state", fit.x)
    print("std deviations", np.sqrt(np.diag(cov)))
    print("sky and range on day 67", predicted)
    print("east, north and range std deviations", np.sqrt(np.diag(sky)))
    print("east/north correlation", sky[0, 1] / np.sqrt(sky[0, 0] * sky[1, 1]))
