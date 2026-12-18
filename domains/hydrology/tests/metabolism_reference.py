"""Independent full-covariance Gaussian regression, prediction and smoothing.

The C++ code uses sequential updates. Here each interval transition is a
matrix exponential and inference conditions a joint multivariate normal.
"""
import numpy as np
from scipy.linalg import expm, solve, solve_triangular
from scipy.optimize import nnls
from scipy.stats import multivariate_normal

dt = np.array([.07, .10, .125, .15, .17, .12, .15, .115])
depth = np.array([.48, .47, .45, .45, .41, .5, .5, .52])
light = np.array([0, 40, 370, 850, 690, 160, 0, 0])
temp = np.array([18, 18, 19, 22, 23, 22, 20, 19])
data = np.array([8.31, 8.18, 8.25, 9.02, 9.46, 9.01, np.nan, 8.48])
observed = np.where(np.isfinite(data))[0]
sensor, process, initial = .08, .35, .1


def joint(k600):
    n = len(dt)
    # Invert the lower bidiagonal system for the latent time series.
    pre = np.eye(n+1)
    rhs = np.zeros((n+1, 3))
    rhs[0, 0] = 8.5
    variance = [initial**2]
    kelvin = temp + 273.15
    sat = np.exp(-139.34411 + 157570.1/kelvin - 66423080/kelvin**2
                 + 1.2438e10/kelvin**3 - 8.621949e11/kelvin**4)
    sc = np.polyval([.00086842, -.10115, 4.8055, -124.34, 1745.1], temp)
    for j, k in enumerate(k600*np.sqrt(600/sc)):
        m = np.zeros((4, 4))
        m[0] = [-k, sat[j]*k, light[j]/np.average(light, weights=dt)/depth[j], -1/depth[j]]
        phi = expm(m*dt[j])[0]
        pre[j+1, j] = -phi[0]
        rhs[j+1] = phi[1:]
        van_loan = expm(np.array([[-k, process**2], [0, k]])*dt[j])
        variance.append(van_loan[0, 1]*van_loan[0, 0])
    inv = solve_triangular(pre, np.eye(n+1), lower=True)[1:]
    latent = inv@np.diag(variance)@inv.T
    return inv@rhs, latent, latent+np.eye(n)*sensor**2


def conditional(i, m, latent, cov, use):
    h = latent[i, use]
    a = solve(cov[np.ix_(use, use)], h, assume_a="pos") if use.size else h
    return m[i]+a@(data[use]-m[use]), latent[i, i]-a@h


def check():
    fixed = np.array([1, 2.5, 2.8])
    for k in [0, 1, 2, 3, 4, 5, 7, 10, 15]:
        design, latent, cov = joint(k)
        obs_cov = cov[np.ix_(observed, observed)]
        def nll(beta):
            return -multivariate_normal.logpdf(data[observed], mean=design[observed]@beta, cov=obs_cov)

        chol = np.linalg.cholesky(obs_cov)
        x = solve_triangular(chol, design[observed, 1:], lower=True)
        y = solve_triangular(chol, data[observed]-design[observed, 0], lower=True)
        fit, _ = nnls(x, y)
        print("exchange", k, "fit", fit, "nll", nll(np.r_[1, fit]))
        if k != 3:
            continue
        print("covariance", np.linalg.inv(x.T@x))
        print("fixed nll", nll(fixed))
        mean = design@fixed
        print("unconditioned", mean, latent.diagonal())
        for j in range(len(dt)):
            print("time", j, "prior", conditional(j, mean, latent, cov, observed[observed < j]),
                  "filter", conditional(j, mean, latent, cov, observed[observed <= j]),
                  "smooth", conditional(j, mean, latent, cov, observed))


if __name__ == "__main__":
    np.set_printoptions(precision=14)
    check()
