"""Independent physical accounts by NumPy weighted cross tabulation.

Codes 1 and 2 are measured types, code 3 has no carbon coefficients.
Missing scores and types are kept out of paired condition averages.
"""
import numpy as np

before = np.array([1, 1, 1, 1, 2, 2, -1, 2, -1, 3, 1, 2])
after = np.array([1, 1, 1, 2, 1, 2, 1, -1, -1, 1, 3, 1])
area = np.array([.8, .4, 1., .2, .6, 1., .9, .3, .8, .1, .45, 0.])
t = np.histogram2d(before, after, bins=[[-1, 0, 2, 3, 4]]*2, weights=area)[0]
print("transition matrix (-1,1,2,3)\n", t)
print("paired area", t[1:, 1:].sum(), "converted", t[1:, 1:].sum() - np.trace(t[1:, 1:]))


def canopy(values, classes):
    reference = np.where(classes == 1, .8, .5)
    return np.clip(np.array(values) / reference, 0, 1)


initial = canopy([.2, .9, .4, .5, .3, .25, 0, .4, 0, .3, .8, 1], before)
final = canopy([.4, .6, .5, .25, .4, .1, .6, 0, 0, .5, .1, 1], after)
first = (2 * initial + np.array([.1, .9, .8, .2, .4, .6, 0, .1, 0, .2, .6, 1])) / 3
last = (2 * final + np.array([.6, .2, np.nan, .2, .5, .6, .6, 0, 0, .4, .2, 1])) / 3
paired = (before == 1) & (after == 1) & np.isfinite(first + last)
for x, mask in [(first, before == 1), (last, (after == 1) & np.isfinite(last)),
                (first, paired), (last, paired)]:
    print("support and mean", area[mask].sum(), np.average(x[mask], weights=area[mask]))
carbon_a = np.array([0, 100, 60, 0])
carbon_b = np.array([0, 110, 50, 0])
print("carbon", t.sum(axis=1) @ carbon_a, t.sum(axis=0) @ carbon_b)
print("changes on measured types\n", t[1:3, 1:3] * (carbon_b[None, 1:3] - carbon_a[1:3, None]))
