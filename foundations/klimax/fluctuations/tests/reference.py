"""Independent physical-coordinate calculation for check_klimax_exposure.

Use SciPy's Schur Lyapunov solver and direct time integration of the
covariance function. No network eigenvectors or phi functions enter it.
"""

from collections import defaultdict
import subprocess
import sys

import numpy as np
from scipy import linalg, stats
from scipy.integrate import quad_vec


def system():
    laplacian = np.zeros((5, 5))
    for i, j, w in [(0, 1, .7), (0, 2, 1.2), (1, 3, .8), (2, 3, 1.3), (3, 4, .9)]:
        e = np.eye(5)[i]-np.eye(5)[j]
        laplacian += w*np.outer(e, e)
    local = np.array([[-.45, 2.3], [-.8, -.21]])
    diffusion = np.diag([.13, .48])
    drift = np.kron(np.eye(5), local)-np.kron(laplacian, diffusion)
    site = [[1, .3], [.3, .4]]
    edge = [[.7, -.2], [-.2, .9]]
    common = np.array([[.6, .1, -.7, .5, .2, .4, 0, 1.3, .8, .1],
                       [-.2, .3, .6, 0, 0, .2, .8, -.5, .4, -.6]])
    power = np.kron(np.eye(5), site) + np.kron(laplacian, edge) + common.T@common
    modes = []
    for frequency in np.linalg.eigvalsh(laplacian):
        a = local-frequency*diffusion
        modes.append([frequency, max(linalg.eigvals(a).real), max(linalg.eigvalsh(.5*(a+a.T))),
                      max(linalg.svdvals(linalg.expm(.7*a)))])
    return laplacian, drift, power, modes


def schedule():
    x = np.array([0, 1, 0, 0, 0, .5, 0, 0, 0, 0])
    y = np.tile([.2, 0], 5)
    z = np.array([0, 0, 1, 0, 0, 0, 0, 0, -1, 0])
    return [(x, -.3, -.3, .07), (y, 0, .5, .08), (x, 0, 1.5, .05),
            (z, .3, .3, .01), (y, .3, 1.2, .2), (x, .3, 1.2, 0),
            (z, .5, .8, .1), (z, .8, 2, .12), (x, 1.5, 1.5, 0),
            (y, 1.5, 2.3, 0), (z, 4.5, 6.3, 0)]


def average(cov, first, second):
    """Integrate in the time difference using the density of X-Y."""
    x, a, b, _ = first
    y, c, d, _ = second
    if a == b and c == d:
        return x@cov(a-c)@y
    points = [a-c, b-d, 0]

    def integrand(h):
        if a == b or c == d:
            weight = 1/max(b-a, d-c)
        else:
            overlap = max(0, min(b, d+h)-max(a, c+h))
            weight = overlap/((b-a)*(d-c))
        return weight*(x@cov(h)@y)

    result, error = quad_vec(integrand, a-d, b-c, points=points, epsabs=1.e-12, epsrel=1.e-12)
    if error > 2.e-10:
        raise ArithmeticError("lag integral did not converge")
    return result


def compute():
    l, a, q, modes = system()
    p = linalg.solve_continuous_lyapunov(a, -q)
    h = np.kron(np.eye(5), [[.6, -1.2]])
    v = h@p@h.T
    moments = [v.mean(), np.trace(v)/5-v.mean(), np.trace(l@v)/5]

    def cov(t):
        z = linalg.expm(a*abs(t))@p
        return z if t >= 0 else z.T

    windows = schedule()
    kernel = np.diag([noise for *_, noise in windows])
    for i, first in enumerate(windows):
        for j, second in enumerate(windows[:i+1]):
            kernel[i, j] += average(cov, first, second)
            kernel[j, i] = kernel[i, j]

    data = np.array([1, 2, 0, 0, -.5, -1, .5])
    n = len(data)
    observed = kernel[:n, :n]
    weights = linalg.solve(observed, kernel[:n, n:])
    mean = weights.T@data
    covariance = kernel[n:, n:]-kernel[n:, :n]@weights
    innovations = linalg.solve_triangular(np.linalg.cholesky(observed), data, lower=True)
    loglike = stats.multivariate_normal.logpdf(data, cov=observed)
    pair = []
    for t in [-1.2, -.1, 0., .4, 7.]:
        response = np.linalg.inv(1j*t*np.eye(10)-a)
        spectrum = response@q@response.conj().T
        for i in range(3):
            x, y = windows[i][0], windows[3-i][0]
            cross = x@spectrum@y
            pair.append([x@cov(t)@y, cross.real, cross.imag])
    return dict(moments=moments, mode=modes, pair=pair, kernel=kernel, mean=mean,
                covariance=covariance, innovations=innovations, loglike=loglike)


def main(binary):
    native = defaultdict(list)
    for line in subprocess.check_output([binary, "--reference"], text=True).splitlines():
        key, *parts = line.split()
        native[key].extend(map(float, parts))
    expected = compute()
    if native.keys() != expected.keys():
        raise ValueError("unexpected report")
    for key, ref in expected.items():
        actual = np.array(native[key]).reshape(np.shape(ref))
        np.testing.assert_allclose(actual, ref, atol=5.e-11, rtol=5.e-11)
        print(key, actual.size, f"max absolute error {np.max(abs(actual-ref)):.4g}")
    print(f"{sum(len(row) for row in native.values())} comparisons passed")


if __name__ == "__main__":
    main(sys.argv[1])
