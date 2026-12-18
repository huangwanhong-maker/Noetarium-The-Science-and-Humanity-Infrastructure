"""Optional NumPy/SciPy check using the cached DESI DR2 BAO measurements.

Two numeric blocks, squared exponential followed by Matérn 5/2. Each starts
with a mean vector and six covariance rows in order M, M', M'', H, H', H(0)
at z=1. Here M = D_M/r_d and H = D_H/r_d. The final two rows give mean,
variance, standard deviation and raw second moment for M'-H and the cubic.
"""
from itertools import product
from pathlib import Path

import numpy as np
from numpy.polynomial import Polynomial
from scipy.integrate import quad
from scipy.linalg import cholesky, solve_triangular
from scipy.special import eval_hermitenorm, roots_hermitenorm

DATA = Path(__file__).resolve().parents[4] / "data/cache/desi-dr2-bao"
AMPLITUDE, LENGTH = 2., .65
QUERY = [("M", 1., 0), ("M", 1., 1), ("M", 1., 2),
         ("H", 1., 0), ("H", 1., 1), ("H", 0., 0)]


def inputs():
    raw = np.loadtxt(DATA / "mean.txt", dtype=str, skiprows=1)
    covariance = np.loadtxt(DATA / "covariance.txt")
    fields = {"DM_over_rs": "M", "DH_over_rs": "H"}
    keep = np.isin(raw[:, 2], list(fields))
    selected = raw[keep]
    if raw.shape != (13, 3) or covariance.shape != (13, 13) or sum(keep) != 12:
        raise ValueError("expected the DESI DR2 distance table and its full covariance")
    # The last bin lists H first. Read the field of every row individually.
    data = [(fields[name], float(z), 0) for z, _, name in selected]
    noise = covariance[np.ix_(keep, keep)]
    # Add the exact anchor as a noiseless observation before joint conditioning.
    return data + [("M", 0., 0)], np.r_[selected[:, 1].astype(float), 0.], np.pad(noise, (0, 1))


def prior_mean(row):
    field, z, order = row
    n = order + (field == "H")

    def h(t):
        return 30 / np.sqrt(.3 * (1 + t)**3 + .7)

    if n == 0:
        return quad(h, 0., z, epsabs=1e-13, epsrel=1e-13)[0]
    if n == 1:
        return h(z)
    return -13.5 * (1 + z)**2 / (.3 * (1 + z)**3 + .7)**1.5


def gaussian(delta, order):
    t = delta / LENGTH
    return (-1 / LENGTH)**order * eval_hermitenorm(order, t) * np.exp(-.5 * t**2)


def matern52(delta, order):
    if delta == 0 and order % 2:
        return 0.
    s = np.sqrt(5.) / LENGTH
    t = s * abs(delta)
    p = Polynomial([1., 1., 1/3])
    for _ in range(order):
        p = p.deriv() - p  # differentiate p(t) exp(-t)
    return (-s if delta < 0 else s)**order * p(t) * np.exp(-t)


def posterior(kernel):
    data, y, noise = inputs()
    rows = data + QUERY

    def cov(a, b):
        f, x, i = a
        g, z, j = b
        return 0. if f != g else AMPLITUDE**2 * (-1)**j * kernel(x - z, i + j)

    m = np.array(list(map(prior_mean, rows)))
    joint = np.array([[cov(a, b) for b in rows] for a in rows])
    n = len(y)
    joint[:n, :n] += noise
    # A single block Cholesky gives the innovation map and posterior square root.
    lower = cholesky(joint, lower=True)
    white = solve_triangular(lower[:n, :n], y - m[:n], lower=True)
    return m[n:] + lower[n:, :n] @ white, lower[n:, n:]


def moments(mean, root):
    # Five active Gaussian coordinates. Four nodes per axis integrate degree
    # seven, including the square of the cubic after the affine transform.
    x, w = roots_hermitenorm(4)
    indices = np.array(list(product(range(4), repeat=5)))
    weights = np.prod(w[indices], axis=1)
    weights /= weights.sum()
    m, dm, ddm, h, dh = mean[:5, None] + root[:5, :5] @ x[indices].T
    for value in (dm - h, h**3 + h * (m * ddm - dm**2) - dh * m * dm):
        mu = weights @ value
        var = weights @ (value - mu)**2
        yield mu, var, np.sqrt(var), weights @ value**2


if __name__ == "__main__":
    for kernel in (gaussian, matern52):
        mean, root = posterior(kernel)
        print(*mean)
        for row in root @ root.T:
            print(*row)
        for row in moments(mean, root):
            print(*row)
