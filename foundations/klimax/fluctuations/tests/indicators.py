"""Independent cubature, SVD projection and Gaussian likelihood checks."""

from collections import defaultdict
from itertools import product
import subprocess
import sys

import numpy as np
from scipy import linalg, special, stats

import reference


def comparisons(binary):
    out = subprocess.check_output([binary, "--reference"], text=True)
    actual = np.array(out.split(), dtype=float)

    # Five Hermite nodes integrate through degree nine in each coordinate.
    # The fourth moment of a quadratic observable has degree at most eight.
    nodes, weights = special.roots_hermitenorm(5)
    ids = np.array(list(product(range(5), repeat=3)))
    probability = np.prod(weights[ids]/np.sqrt(2*np.pi), axis=1)
    generators = np.array([[1, .1, -.5, .7, .4, -.2],
                           [.4, .2, -.3, .1, .8, -.5],
                           [1, 0, 0, .2, .3, 1]])
    mean = np.array([1, -.3, .2, .6, .8, .1])

    def measures(data):
        blocks = data.reshape((-1, 3, 2))
        d = blocks[:, :, 0]-blocks[:, :, 1]
        return np.column_stack([.24*np.mean(d**2, axis=1),
                                .24*np.mean(d[:, :-1]*d[:, 1:], axis=1),
                                np.sum(blocks[:, 0]*blocks[:, 2], axis=1),
                                np.sum(blocks**2, axis=(1, 2))/3])

    values = measures(mean+nodes[ids]@generators)
    average = probability@values
    residuals = values-average
    variance = (residuals.T*probability)@residuals
    background = measures(mean)[0]
    proc = probability@measures(nodes[ids][:, :2]@generators[:2])
    error = probability@measures(nodes[ids][:, 2:]@generators[2:])
    third = probability@residuals**3
    fourth = probability@residuals**4-3*np.diag(variance)**2
    expected = np.r_[np.column_stack([background, proc, error, average, third, fourth]).ravel(),
                     variance.ravel()]
    np.testing.assert_allclose(actual, expected, atol=3.e-12, rtol=3.e-12)
    return actual.size


def evidence(binary):
    native = defaultdict(list)
    for line in subprocess.check_output([binary, "--reference"], text=True).splitlines():
        key, *values = line.split()
        native[key].append(list(map(float, values)))

    a = reference.compute()["kernel"]
    n = len(a)
    i = np.arange(n)
    b = .6*a+.4*np.eye(n)+.2*np.outer(np.cos(.6*(i+2)), np.cos(.6*(i+2)))
    data = np.sin(.7*i)+.1*i
    # Construct the contrast space by SVD and use dense Gaussian log
    # densities on it, independently of the generalized eigenvectors.
    design = np.column_stack([np.ones(n), [s[1] for s in reference.schedule()]])
    z = linalg.null_space(design.T)
    m = z.shape[1]
    ar, br, y = z.T@a@z, z.T@b@z, z.T@data
    lam = linalg.eigvalsh(br, ar)
    w = np.array(native["vector"])

    def kl(x, y):
        relative = linalg.solve(y, x)
        value = .5*(np.trace(relative)-m-np.linalg.slogdet(relative)[1])
        variance = .5*np.trace(np.linalg.matrix_power(relative-np.eye(m), 2))
        best = np.trace(relative)/m
        profiled = -.5*np.linalg.slogdet(relative/best)[1]
        return [value, variance, best, profiled]

    def loglike(matrix):
        return stats.multivariate_normal.logpdf(y, cov=matrix)

    sa, sb = y@linalg.solve(ar, y), y@linalg.solve(br, y)
    fit = [sa, sb, loglike(br)-loglike(ar), sa/m, sb/m, loglike(br*sb/m)-loglike(ar*sa/m)]
    blocks = [
        (w@a@w.T, np.eye(m)),
        (w@b@w.T, np.diag(lam)),
        (w@design, np.zeros((m, 2))),
        (native["ratio"], lam[:, None]),
        (native["kl"], [kl(ar, br), kl(br, ar)]),
        (native["fit"], [fit]),
    ]
    for actual, expected in blocks:
        np.testing.assert_allclose(actual, expected, atol=5.e-11, rtol=5.e-11)
    return sum(np.size(expected) for _, expected in blocks)


if __name__ == "__main__":
    print(comparisons(sys.argv[1]), "indicator values matched Gauss-Hermite cubature")
    print(evidence(sys.argv[2]), "contrast and likelihood values matched SciPy")
