"""Optional synthetic cross-check using SciPy roots and nonlinear least squares.

All frequencies in this reference use microhertz. No data files are required.
The determinant, bracketing and finite-difference covariance are independent
of the C++ unwrapped phase, order search and analytic derivatives.
"""

import numpy as np
import scipy
from scipy.optimize import brentq, least_squares

truth = np.array([79.32, 0.165, 0.976])
alpha = 0.012


def angles(nu, parameters):
    spacing, _, phase = parameters
    slope = np.sqrt(1 + 2 * alpha * (nu - 98) / 9.8)
    return np.pi * (slope - 1) / alpha, np.pi * (1e6 / nu / spacing - phase), slope


def determinant(nu, parameters):
    p, g, _ = angles(nu, parameters)
    return np.sin(p) * np.cos(g) - parameters[1] * np.cos(p) * np.sin(g)


def inertia(nu, parameters):
    p, g, slope = angles(nu, parameters)
    spacing, q, _ = parameters
    ratio = np.square(np.cos(g) / np.cos(p))
    return 1 / (1 + 1e-6 * nu**2 * spacing * ratio / (9.8 * slope * q))


def root(a, b, parameters):
    return brentq(determinant, a, b, args=(parameters,), xtol=1e-14)


def main():
    grid = np.linspace(79.0, 124.0, 50001)
    d = determinant(grid, truth)
    modes = np.array([root(grid[i], grid[i + 1], truth) for i in np.flatnonzero(d[1:] * d[:-1] < 0)])
    indices = np.arange(1, modes.size + 1)
    use = ((indices - 1) % 3 == 0) & (indices % 7 != 0)
    selected = modes[use]
    sigma = 0.002 + 0.004 * inertia(selected, truth)
    measured = selected + sigma * np.sin(2.65 * indices[use])
    # Freeze independent brackets around the injected roots. This local
    # reference has access to the assignments withheld from the C++ fit.
    def residual(parameters):
        predicted = np.array([root(nu - 0.125, nu + 0.125, parameters) for nu in selected])
        return (predicted - measured) / sigma

    fit = least_squares(residual, truth, jac="3-point", x_scale="jac", method="trf",
                        ftol=1e-12, xtol=1e-12, gtol=1e-12)
    if not fit.success:
        raise RuntimeError(fit.message)
    covariance = np.linalg.inv(fit.jac.T @ fit.jac)
    np.set_printoptions(precision=13)
    print("SciPy", scipy.__version__, "modes", modes.size, "retained", selected.size)
    print("roots (microhertz)", modes[[0, 17, 42, -1]])
    print("period (s), coupling, phase", fit.x)
    print("chi square", 2 * fit.cost)
    print("covariance", covariance)
    print("standard errors", np.sqrt(np.diag(covariance)))


if __name__ == "__main__":
    main()
