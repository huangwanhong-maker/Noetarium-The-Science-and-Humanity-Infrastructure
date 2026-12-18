"""Reference spatial likelihoods by contingency-table tests and exhaustive allocation."""
from itertools import combinations, product

import numpy as np
from scipy.stats import binom, chi2_contingency

WINDOWS = [(0,), (1,), (0, 1), (2, 3), (2,)]


def scores(totals, found, binary, direction=1):
    n, y = sum(totals), sum(found)

    def single(indices):
        inside = sum(totals[i] for i in indices)
        marked = sum(found[i] for i in indices)
        if direction * (marked * n - inside * y) <= 0:
            return 0
        if binary:
            table = [[marked, inside - marked], [y - marked, n - inside - y + marked]]
            return chi2_contingency(table, correction=False, lambda_="log-likelihood").statistic / 2
        return binom.logpmf(marked, y, marked / y) - binom.logpmf(marked, y, inside / n)

    return np.array([single(w) for w in WINDOWS])


def main():
    n = [3, 2, 1, 2]
    marked = [3, 0, 0, 0]
    obs = scores(n, marked, True)
    print("Bernoulli", obs)
    sites = np.repeat(np.arange(len(n)), n)
    maxima = [scores(n, np.bincount(sites[list(selected)], minlength=len(n)), True).max()
              for selected in combinations(range(len(sites)), sum(marked))]
    print("Conditional p", np.mean(maxima >= obs.max() - 1e-12))
    exposure = [2., 1., 4., 3.]
    y = [2, 1, 0, 0]
    obs = scores(exposure, y, False)
    print("Poisson", obs)
    prob = np.array(exposure) / sum(exposure)
    exact = 0.
    for draw in product(range(len(y)), repeat=sum(y)):
        statistic = scores(exposure, np.bincount(draw, minlength=len(y)), False).max()
        if statistic >= obs.max() - 1e-12:
            exact += np.prod(prob[list(draw)])
    print("Conditional p", exact)
    print("Stratified positive scores", scores(n, marked, True) + scores([2, 3, 2, 1], [0, 3, 1, 0], True))
    print("Stratified negative scores", scores(n, marked, True, -1) + scores([2, 3, 2, 1], [0, 3, 1, 0], True, -1))


if __name__ == "__main__":
    np.set_printoptions(precision=16)
    main()
