"""Independent SciPy MILP check of a synthetic restoration portfolio.

Variables are binary site choices, attainable fractions of each target in
each scenario, then the minimum score. No network or external data required.
"""
import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp


costs = np.array([4, 5, 4, 3, 2, 5, 3, 2])
target = np.array([12., 8., 15.])
weight = np.array([2., 2., 1.]) / 5
scenarios = np.array([.6, .25, .15])
amounts = np.array([
    [[10, 0, 9], [5, 0, 7], [2, 0, 5]],
    [[7, 1, 8], [7, 1, 8], [6, 1, 7]],
    [[2, 5, 3], [0, 2, 1], [1, 2, 2]],
    [[0, 3, 4], [0, 4, 3], [0, 3, 4]],
    [[3, 1, 1], [4, 0, 1], [5, 0, 1]],
    [[1, 6, 2], [1, 6, 2], [1, 5, 2]],
    [[2, 0, 6], [2, 1, 6], [1, 1, 6]],
    [[2, 0, 1], [3, 1, 2], [0, 2, 1]],
])


def solve(budget, robust):
    n, s, f = amounts.shape
    variables = n + s * f + 1
    rows = np.zeros((1 + s * (f + 1), variables))
    rows[0, :n] = costs
    upper = np.zeros(len(rows))
    upper[0] = budget
    objective = np.zeros(variables)
    for i in range(s):
        base = 1 + i * (f + 1)
        columns = slice(n + i * f, n + (i + 1) * f)
        rows[base:base+f, :n] = -amounts[:, i].T
        rows[base:base+f, columns] = np.diag(target)
        rows[base+f, columns] = -weight
        rows[base+f, -1] = 1.
        if not robust:
            objective[columns] = -scenarios[i] * weight
    if robust:
        objective[-1] = -1
    result = milp(objective, integrality=np.arange(variables) < n,
                  bounds=Bounds(0, 1), constraints=LinearConstraint(rows, -np.inf, upper),
                  options={"mip_rel_gap": 0})
    if not result.success:
        raise RuntimeError(result.message)
    chosen = np.flatnonzero(result.x[:n] > .5)
    scores = np.minimum(amounts[chosen].sum(axis=0) / target, 1.) @ weight
    print(budget, "worst" if robust else "mean", chosen.tolist(), -result.fun, scores)


if __name__ == "__main__":
    for k in range(6, 17):
        solve(k, False)
        solve(k, True)
