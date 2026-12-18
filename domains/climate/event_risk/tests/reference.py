"""Independent likelihood, bias reduction and causal-bound checks using NumPy/SciPy."""

import itertools

import numpy as np
from scipy import optimize, special, stats


def estimate(covariates, y, total=None, case=None, recalibrate=False):
    """Differentiate the actual penalized likelihood by complex steps."""
    x = np.column_stack([np.ones(len(y)), covariates])
    n = np.ones(len(y)) if total is None else np.asarray(total)
    w = np.ones(len(y)) if case is None else np.asarray(case)
    y = np.asarray(y)

    def objective(b):
        eta = x @ b
        p = 1/(1+np.exp(-eta))
        information = (x.T * (n*w*p*(1-p))) @ x
        value = w @ (y*eta - n*np.log(1+np.exp(eta)))
        return value + .5*np.log(np.linalg.det(information))

    def gradient(b):
        h = 1e-18
        return np.array([objective(b + 1j*h*v).imag/h for v in np.eye(len(b))])

    result = optimize.root(gradient, np.zeros(x.shape[1]), tol=1e-11)
    if np.linalg.norm(gradient(result.x), ord=np.inf) > 1e-7:
        raise RuntimeError(result.message)
    b = result.x.copy()
    shift = 0.
    if recalibrate:
        shift = optimize.brentq(lambda v: w @ (n*special.expit(x @ b + v)-y), -100., 100., xtol=1e-13)
        b[0] += shift
    return b, shift


def mixture_bounds():
    # Enumerate the four possible binary outcomes in each of two strata.
    outcomes = list(itertools.product([0, 1], repeat=2))
    matrix = np.array([[1, i, j] for i, j in outcomes]).T
    equality = np.kron(np.eye(2), matrix)
    rhs = np.array([1, .1, .4, 1, .8, .5])
    objective = np.array([w*int(i == 0 and j == 1) for w in [.25, .75] for i, j in outcomes])
    return [sign*optimize.linprog(sign*objective, A_eq=equality, b_eq=rhs).fun for sign in (1, -1)]


if __name__ == "__main__":
    np.set_printoptions(precision=14)
    values = np.array([[-2, 1], [-1, -1], [0, 1], [1, -1], [2, 1], [2, -1.]])
    y = [0, 1, 1, 4, 4, 8]
    count = [5, 6, 6, 7, 7, 8]
    for weights in [None, [.3, 1.2, 2, .5, 1, 1]]:
        b, shift = estimate(values, y, count, weights, True)
        print("calibrated", b, "shift", shift)
        print("probabilities", special.expit(b[0]+values @ b[1:]))
    for k, n in [(0, 100), (9, 80), (25, 30), (30, 30)]:
        print("Clopper-Pearson", k, n, stats.binomtest(k, n).proportion_ci(confidence_level=.975, method="exact"))
    print("induced", mixture_bounds())
