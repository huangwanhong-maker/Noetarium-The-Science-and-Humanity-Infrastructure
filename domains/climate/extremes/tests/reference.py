"""Independent daily-index calculations. NumPy >=1.22 and SciPy.

Run without arguments for the synthetic values in check_extremes.cpp.
Pass --binary PATH for comparison with a compiled check_climate_extremes
using the registered Melbourne Open-Meteo cache.
"""
import argparse
import calendar
from datetime import date, timedelta
from itertools import groupby
from pathlib import Path
import subprocess

import numpy as np
from scipy.stats import norm, theilslopes

from hourly import daily, DEFAULT


def synthetic():
    for y in range(2009, 2021):
        for k in range(365 + calendar.isleap(y)):
            # The leap shift intentionally moves March and subsequent weather.
            x = y - 2009
            tx = 25 + (3 * x + k * 5) % 18
            tn = -4 + (7 * x + k * 3) % 22
            pr = (17 * x + 3 * k) % 60 if k % 5 < 2 else 0
            if x == 11 and 45 <= k < 105:
                tx += 10
                tn -= 8
            yield date(y, 1, 1) + timedelta(days=k), tx, tn, pr


def thresholds(rows):
    ref = [row for row in rows if row[0].year <= 2018]
    tx, tn = np.array([(x, n) for d, x, n, _ in ref if (d.month, d.day) != (2, 29)]).T
    pr = np.array([p for _, _, _, p in ref])

    def quantiles(ts, q):
        blocks = np.lib.stride_tricks.sliding_window_view(
            np.pad(ts.reshape((-1, 365)), [(0, 0), (2, 2)], mode="wrap"), 5, axis=1)
        return np.quantile(blocks, q, axis=(0, 2), method="median_unbiased")

    return (quantiles(tx, .9), quantiles(tn, .9), quantiles(tn, .1),
            *np.quantile(pr[pr >= 1], [.95, .99], method="median_unbiased"))


def annual(rows):
    x90, n90, n10, p95, p99 = thresholds(rows)
    for y, body in groupby(rows, key=lambda r: r[0].year):
        tx, tn, pr = np.array([(x, n, p) for _, x, n, p in body]).T

        def expand(values):
            if len(tx) == 365:
                return values
            return np.insert(values, 59, np.mean(values[58:60]))

        def runs(mask):
            return [len(list(g)) for v, g in groupby(mask) if v] or [0]

        above = tx > expand(x90)
        below = tn < expand(n10)
        wet = pr[pr >= 1]
        yield [y, tx.max(), tn.min(), np.mean(tx - tn), 100 * above.mean(),
               100 * (tn > expand(n90)).mean(), 100 * below.mean(),
               sum(r for r in runs(above) if r >= 6), sum(r for r in runs(below) if r >= 6),
               np.count_nonzero(above & (pr < 1)), pr.max(),
               np.convolve(pr, np.ones(5), "valid").max(), wet.sum(), wet.mean(),
               max(runs(pr < 1)), max(runs(pr >= 1)), pr[pr > p95].sum(), pr[pr > p99].sum()]


def trend():
    x = np.array([2001, 2002, 2003, 2005, 2007, 2008, 2010, 2013, 2014, 2016, 2017, 2019])
    y = np.array([4, 2, 9, 3, 7, 7, 10, 9, 20, 1, 8, 11])
    fit = theilslopes(y, x, method="joint")
    score = np.triu(np.sign(y[None, :] - y[:, None]), 1).sum()

    def term(count):
        return count * (count - 1) * (2 * count + 5)

    var = (term(len(y)) - sum(term(n) for n in np.unique(y, return_counts=True)[1])) / 18
    print("trend", fit.slope, fit.intercept, score, var, 2 * norm.sf((score - 1) / np.sqrt(var)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path)
    parser.add_argument("--source", type=Path, default=DEFAULT)
    args = parser.parse_args()
    rows = list(synthetic())
    print("synthetic", *list(annual(rows))[-1])
    print("thresholds", [a[0] for a in thresholds(rows)[:3]], *thresholds(rows)[3:])
    trend()
    if args.binary:
        for series in [rows, list(daily(args.source))]:
            payload = "".join(f"{d.year} {d.month} {d.day} {x} {n} {p}\n" for d, x, n, p in series)
            table = subprocess.check_output([args.binary.resolve(), "--series"], input=payload, text=True)
            actual = np.loadtxt(table.splitlines())
            expected = np.array(list(annual(series)))
            np.testing.assert_allclose(actual, expected, rtol=1e-12, atol=1e-10)
            print(len(series), "days", len(expected), "years checked")
            print("last", *actual[-1])
