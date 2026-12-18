"""Recompute independent, synthetic checks using Astropy and dense NumPy.

No input files required. Tests of visit deletion explicitly refit each
training set and evaluate the Gaussian conditional distribution.
"""
from math import log, pi

import astropy
from astropy.timeseries import LombScargle
import numpy as np
from scipy.linalg import solve_triangular
from scipy.optimize import minimize_scalar


i = np.arange(60)
visit, j = i // 2, i % 2
band = (visit + j) % 3
time = visit * .617 + .193 * np.sin(.53 * visit) + .014 * j + (visit % 3) * .004
error = .013 + .004 * ((visit + j) % 4)
duration = .02 + .013 * (i % 10)
regressor = .2 * (visit % 7) - .003 * i
phase = 2 * pi * .803 * time
value = (10 + .25 * band + .015 * time + .17 * np.cos(phase - .4 * band)
         + .07 * np.sin(2 * phase + .2 * band) - .12 * regressor + .013 * np.sin(.2 * i + .06))

print("Astropy", astropy.__version__)
freq = np.array([.241, .551, .803, 1.017, 1.933])
# The comparison statistic is the total improvement divided by total
# null chi-square. Combine separate Astropy fits with *these* weights.
powers, null_chi2 = [], []
for k in range(3):
    mask = band == k
    y, w = value[mask], error[mask]**-2
    powers.append(LombScargle(time[mask], y, error[mask]).power(freq, method="chi2"))
    null_chi2.append(np.sum(w * (y - np.average(y, weights=w))**2))
joint = np.average(powers, weights=null_chi2, axis=0)
print("Independent single-harmonic powers", joint.tolist())
weight = error**-2
window = np.average(np.exp(2j * pi * .21 * time), weights=weight)
print("Window at .21", abs(window)**2)

# Build C as a dense matrix, with no Kalman approximation.
jitter = np.array([.007, .010, .015])
cov = (np.diag(error**2 + jitter[band]**2)
       + .03**2 * np.exp(-np.abs(time[:, None] - time[None, :]) / .87)
       + .02**2 * (visit[:, None] == visit[None, :]))
lower = np.linalg.cholesky(cov)
print("log det C", np.linalg.slogdet(cov)[1])
print("Whitened sum of squares", np.linalg.norm(solve_triangular(lower, value, lower=True))**2)

tm = time - .5 * (time.min() + time.max())
filters = np.eye(3)[band]
null = np.column_stack([filters, filters * tm[:, None], regressor])
penalty = np.zeros((12, 19))
penalty[:, 7:] = np.kron(np.eye(3) - np.ones((3, 3)) / 3., np.eye(4)) / .075


def matrix(f):
    harmonics = []
    for h in (1, 2):
        angle = 2 * pi * h * f * tm
        harmonics.extend([np.sinc(f * h * duration) * func(angle) for func in (np.cos, np.sin)])
    return np.column_stack([null] + [np.column_stack(harmonics) * b[:, None] for b in filters.T])


def score(x, regularize=False):
    a = solve_triangular(lower, x, lower=True)
    y = solve_triangular(lower, value, lower=True)
    if regularize:
        a = np.vstack([a, penalty])
        y = np.r_[y, np.zeros(len(penalty))]
    beta = np.linalg.lstsq(a, y, rcond=None)[0]
    return np.linalg.norm(y - a @ beta)**2, beta


def leave_out(x):
    chi = density = 0.
    for k in np.unique(visit):
        a, b = visit != k, visit == k
        obs = cov[np.ix_(a, a)]
        cross = cov[np.ix_(b, a)]
        gain = np.linalg.solve(obs, cross.T).T
        gram = x[a].T @ np.linalg.solve(obs, x[a]) + penalty.T @ penalty
        beta = np.linalg.solve(gram, x[a].T @ np.linalg.solve(obs, value[a]))
        target = x[b] - gain @ x[a]
        pred = target @ beta + gain @ value[a]
        sigma = cov[np.ix_(b, b)] - gain @ cross.T + target @ np.linalg.solve(gram, target.T)
        if k == 8:
            print("Group 8", pred.tolist(), np.sqrt(np.diag(sigma)).tolist())
        e = value[b] - pred
        q = e @ np.linalg.solve(sigma, e)
        chi += q
        density -= .5 * (q + np.linalg.slogdet(sigma)[1] + len(e) * log(2 * pi))
    print("Predictive chi2 and log score", chi, density)


x = matrix(.803)
baseline = score(null)[0]
loss, beta = score(x, True)
residual = solve_triangular(lower, value - x @ beta, lower=True)
print("Null, penalized minimum, power", baseline, loss, 1 - loss / baseline)
print("Coefficients", beta.tolist())
print("Data chi2", residual @ residual, "penalty", np.linalg.norm(penalty @ beta)**2)
peak = minimize_scalar(lambda f: score(matrix(f), True)[0], bounds=(.79, .82), method="bounded",
                       options={"xatol": 1e-12})
print("Local peak", peak.x, 1 - peak.fun / baseline)
leave_out(x)

# Dense unpenalized local information from numerical differentiation.
beta = score(x)[1]
dx = (matrix(.803 + 1e-7) - matrix(.803 - 1e-7)) / 2e-7
augmented = np.column_stack([x, dx @ beta])
fisher = augmented.T @ np.linalg.solve(cov, augmented)
print("Local frequency standard error", np.sqrt(np.linalg.inv(fisher)[-1, -1]))
