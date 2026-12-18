"""Independent HiGHS programs for partial rankings and probability ambiguity."""
from itertools import product

import numpy as np
from scipy.optimize import linprog
from scipy.spatial.distance import cdist


def fit(x, inequalities):
    a, b = zip(*inequalities)
    return linprog(np.asarray(x), A_ub=a, b_ub=b, A_eq=[np.ones(len(x))], b_eq=[1], method="highs")


def preferences():
    # Cost decreases from 10 to 0, service increases from 0 to 3, and habitat from 0 to 1.
    # U increments are the five unknowns. Use direct interpolation of each basis function.
    options = np.array([[1, .3, .2], [8, 2.6, .9], [5, 1.6, .6], [8, 1, .4], [4, 1.2, .55]])
    cost, service, habitat = options.T
    u = np.column_stack([np.interp(cost, [0, 5, 10], basis) for basis in [[1, 1, 0], [1, 0, 0]]] +
                        [np.interp(service, [0, 1, 3], basis) for basis in [[0, 1, 1], [0, 0, 1]]] +
                        [habitat])
    rows = [([-1, 0, 0, 1, 0], -.05)]
    for axis, lo, hi in [([1, 1, 0, 0, 0], .25, .6), ([0, 0, 1, 1, 0], .25, .6), ([0, 0, 0, 0, 1], .1, .25)]:
        rows.extend([(axis, hi), (-np.array(axis), -lo)])
    print("minimum, maximum, worst regret, can be best")
    for x in u:
        print(fit(x, rows).fun, -fit(-x, rows).fun,
              max(-fit(x - y, rows).fun for y in u),
              fit(x, rows + [(y - x, 0.) for y in u]).success)


def robust_risk():
    p = np.array([.5, .25, .15, .1])
    loss = np.array([[1., 3., 12., 29.], [4., 6., 8., 10.], [3., 4., 6., 15.]])
    fails = [[0, 0, 1, 1], [0, 0, 0, 0], [0, 0, 0, 1]]
    rows = [([0, 0, 1, 1], .32), ([0, 0, -1, -1], -.15), ([0, 1, 2, 3], 1.2)]
    # Total variation is the maximum difference of probabilities over all subsets.
    rows += [(mask, p @ mask + .2) for mask in product([0., 1.], repeat=len(p))]
    print("minimum, maximum, failure probability, regret, worst tail")
    for x, f in zip(loss, fails):
        # Alternative tail formulation via the hypograph of all discrete CVaR thresholds.
        full = [(np.r_[row, 0], rhs) for row, rhs in rows]
        full.extend((np.r_[-np.maximum(x - t, 0) / .4, 1.], t) for t in x)
        a, b = zip(*full)
        tail = linprog([0, 0, 0, 0, -1], A_ub=a, b_ub=b, A_eq=[[1, 1, 1, 1, 0]], b_eq=[1],
                       bounds=[(0, 1)] * 4 + [(None, None)], method="highs")
        print(fit(x, rows).fun, -fit(-x, rows).fun, -fit(-np.array(f), rows).fun,
              -fit(loss.min(axis=0) - x, rows).fun, -tail.fun)
        assert cdist([tail.x[:-1]], [p], metric="cityblock")[0, 0] <= .4 + 1e-10


if __name__ == "__main__":
    preferences()
    robust_risk()
