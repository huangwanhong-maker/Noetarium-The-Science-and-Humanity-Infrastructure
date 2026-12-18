"""Independent enumeration and finite-difference survey checks. Requires NumPy."""
from itertools import combinations
from math import factorial

import numpy as np

w = np.array([1, 2, 1, 2, 1, 2, 4, 1], dtype=float)
sizes = np.array([2, 1, 3, 2, 4, 2, 1, 3])
x = np.array([2, 4, 5, 6, 8, 10, 12, 20], dtype=float)
y = np.array([3, 7, 4, 10, 5, 12, 9, 25], dtype=float)
shock = np.array([7, 4, 8, 6, 8, 4, 8, 1], dtype=float)
local = np.array([1, 1, 0, 0, 1, 0, 1, 0])
eligible = np.array([2, 0, 2, 1, 3, 2, 1, 2])
served = np.array([0, 0, 0, 1, 2, 1, 1, 2])
circumstances = np.array([[0, 0], [0, 1], [1, 0], [1, 1]]).repeat(2, axis=0)


def report(fn):
    # Perturb all weights inside each cluster together, differentiate the
    # statistic itself and apply stratum-specific sampling corrections.
    epsilon = 1e-5
    derivatives = []
    for cluster in range(4):
        step = epsilon * w * (np.arange(8) // 2 == cluster)
        derivatives.append((fn(w + step) - fn(w - step)) / (2 * epsilon))
    a, b, c, d = derivatives
    se = np.sqrt(.75 * (a - b)**2 + .5 * (c - d)**2)
    print("value", fn(w), "\nSE", se)


def statistics(weights, amounts=x, mask=1):
    mass = sizes * weights * mask
    share = mass / mass.sum()
    mean = share @ amounts
    pairwise = np.abs(amounts[:, None] - amounts)
    gini = share @ pairwise @ share / (2 * mean)
    gap = np.maximum(1 - amounts / 6, 0)
    return np.array([mean, gini, share @ (amounts < 6), share @ gap,
                     share @ gap**2, share @ (30 / amounts)])


def access(weights, columns=(0, 1)):
    total = weights @ eligible
    coverage = weights @ served / total
    keys = [tuple(row[list(columns)]) for row in circumstances]
    penalty = sum(abs((weights * (served - coverage * eligible)) @
                      [k == key for k in keys]) for key in set(keys)) / (2 * total)
    return np.array([coverage, penalty, coverage - penalty, penalty / coverage])


def risks(weights):
    prob = np.array([.25, .25, .5])
    outcomes = np.array([y, shock, x])
    p = prob @ (outcomes < 6)
    gap = np.maximum(1 - outcomes / 6, 0)
    share = weights * sizes
    share /= share.sum()
    return np.array([share @ p, (prob @ gap) @ share, (prob @ gap**2) @ share,
                     share @ (p - (x < 6)), share @ (p >= .5)])


np.set_printoptions(precision=13)
print("mean, Gini, FGT(0,1,2), reference factor")
report(statistics)
report(lambda weights: statistics(weights, mask=local))
print("paired changes")
report(lambda weights: statistics(weights, y) - statistics(weights))
print("coverage, penalty, HOI, D")
report(access)
for key in range(2):
    phi = 0
    for n in range(2):
        for coalition in combinations({0, 1} - {key}, n):
            diff = access(w, coalition + (key,))[1] - access(w, coalition)[1]
            phi += diff * factorial(n) * factorial(1 - n) / factorial(2)
    print("Shapley penalty", key, phi)
print("expected headcount, gap, severity, change and at risk")
report(risks)
# Expand integer population weights and split boundary observations fractionally.
for data in (x, y):
    z = np.sort(np.repeat(data, (w * sizes).astype(int)))
    print("ordered", z, "bottom 40% mean", (z[:10].sum() + .4 * z[10]) / 10.4)
a = statistics(w)
b = statistics(w, y)
g = statistics(w, x * (b[0] / a[0]))
r = statistics(w, y * (a[0] / b[0]))
print("FGT growth contributions", ((g - a + b - r) / 2)[2:5])
print("FGT redistribution contributions", ((r - a + b - g) / 2)[2:5])
print("scenario headcount SD", np.std([b[2], statistics(w, shock)[2], a[2], a[2]]))
