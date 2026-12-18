"""Independent, offline numerical references for check_remote_sensing.cpp.

Run with Python, NumPy and SciPy. Uses a root solve for the geometric median,
direct Huber loss minimization with an analytic gradient, and enumeration of
every possible reference sample from two small finite populations.
"""

from itertools import combinations, product

import numpy as np
from scipy.optimize import minimize, root
from scipy.spatial.distance import cdist
from scipy.stats import median_abs_deviation


def composite():
    # Synthetic reflectances for a co-registered six-band stack.
    x = np.array([[(300 + (7 * i * i + 153 * i * (j + 2) + 73 * j * j) % 4500) / 10000
                   for j in range(6)] for i in range(11)])

    def gradient(y):
        difference = y - x
        return np.sum(difference / np.linalg.norm(difference, axis=1)[:, None], axis=0)

    optimum = root(gradient, x.mean(axis=0), tol=1e-12)
    assert optimum.success and np.linalg.norm(optimum.fun) < 1e-10
    print("geomedian", optimum.x)
    print("median distance", np.median(np.linalg.norm(x - optimum.x, axis=1)))
    print("medoid", np.argmin(np.sum(cdist(x, x), axis=1)))


def season():
    i = np.arange(56)
    t = (19 * i + (7 * i) % 11) / 365.2425
    phase = 2 * np.pi * t
    x = np.column_stack([np.ones_like(t), t, np.cos(phase), np.sin(phase),
                         np.cos(2 * phase), np.sin(2 * phase)])
    y = x @ [.4, -.013, .07, .21, .032, -.07] + .003 * ((5 * i) % 11 - 5)
    y[[4, 23, 42]] += [.38, -.51, -.44]
    x, y = x[i % 9 != 1], y[i % 9 != 1]
    sigma, cutoff = .02, 1.345 * .02

    def objective(b):
        r = x @ b - y
        psi = np.clip(r, -cutoff, cutoff)
        loss = r @ psi - .5 * (psi @ psi)
        return loss, x.T @ psi

    solved = minimize(objective, np.zeros(6), jac=True, method="BFGS", tol=1e-11)
    assert np.max(np.abs(solved.jac)) < 1e-9
    b = solved.x
    r = x @ b - y
    noise = max(sigma, median_abs_deviation(r, scale="normal"))
    weights = np.minimum(cutoff / np.abs(r), 1.)
    covariance = noise**2 * np.linalg.inv(x.T @ (weights[:, None] * x))
    print("Huber", b)
    print("slope variance", covariance[1, 1], "downweighted", sum(weights < 1))
    peak = np.arctan2(b[3], b[2]) * 365.2425 / (2 * np.pi)
    radius = np.linalg.norm(b[2:4])
    d_radius = b[2:4] / radius
    d_peak = np.array([-b[3], b[2]]) * 365.2425 / (2 * np.pi * radius**2)
    print("annual component", radius, np.sqrt(d_radius @ covariance[2:4, 2:4] @ d_radius),
          peak, np.sqrt(d_peak @ covariance[2:4, 2:4] @ d_peak))
    t_test = 1111 / 365.2425
    a = 2 * np.pi * t_test
    v = np.array([1, t_test, np.cos(a), np.sin(a), np.cos(2 * a), np.sin(2 * a)])
    print("date 1111", v @ b, np.sqrt(v @ covariance @ v), np.sqrt(noise**2 + v @ covariance @ v))


def finite_population():
    # 2 ha cells. Stratified SRS of 3 of 5, 2 of 4. Reference class 1 indicated by 1.
    values = []
    for a, b in product(combinations([0, 0, 0, 0, 1], 3), combinations([0, 0, 1, 1], 2)):
        values.append((10 * np.mean(a) + 8 * np.mean(b),
                       (10 * (1 - np.mean(a)) + 8 * np.mean(b)) / 18))
    print("population means", np.mean(values, axis=0), "variances", np.var(values, axis=0))


if __name__ == "__main__":
    np.set_printoptions(precision=14)
    composite()
    season()
    finite_population()
