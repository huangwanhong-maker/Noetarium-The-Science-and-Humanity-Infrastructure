"""Independent finite-size checks. Run with Python, NumPy and SciPy and pass the check executable."""
from collections import defaultdict
from functools import cache
import math
import subprocess
import sys

import numpy as np
from scipy.optimize import brentq


@cache
def spins(n):
    return 2.0 * ((np.arange(1 << n)[:, None] >> np.arange(n)) & 1) - 1.0


@cache
def enumerate_square(length):
    configurations = spins(length**2).reshape(-1, length, length)
    neighbours = sum(np.roll(configurations, -1, axis=i) for i in (1, 2))
    return (-(configurations * neighbours).sum((1, 2)), configurations.sum((1, 2)))


def moments(length, beta):
    energy, moment = enumerate_square(length)
    weights = np.exp(-beta * energy)
    n = length**2
    z = weights.sum()

    def avg(x):
        return (x * weights).sum() / z

    e = avg(energy)
    a = avg(abs(moment))
    m2, m4 = avg(moment**2), avg(moment**4)
    binder = 1 - m4 / (3 * m2**2)
    return np.array((e / n, a / n, beta**2 * (avg(energy**2) - e**2) / n,
                     beta * m2 / n, beta * (m2 - a**2) / n, binder,
                     np.log(z / len(energy))))


def slope(length, beta):
    # Complex step, independent of the covariance identity.
    return moments(length, beta + 1e-16j)[5].imag / 1e-16


def quotients(length):
    def diff(beta):
        return moments(length, beta)[5] - moments(length - 1, beta)[5]

    beta = brentq(diff, .35, .51, xtol=5e-15)
    scale = np.log(length / (length - 1))
    ratios = moments(length, beta) / moments(length - 1, beta)
    return [beta, np.log(slope(length, beta) / slope(length - 1, beta)) / scale,
            -np.log(ratios[1]) / scale, np.log(ratios[3]) / scale]


def log_partition(width, height, beta, field):
    # Each row pair carries its vertical bonds and shares its row fields
    # and horizontal bonds equally with the other incident row pair.
    rows = spins(width)
    onsite = beta * (rows * np.roll(rows, 1, axis=1)).sum(axis=1) + field * rows.sum(axis=1)
    transfer = np.exp(beta * (rows @ rows.T) + .5 * (onsite[None, :] + onsite[:, None]))
    return np.log(np.trace(np.linalg.matrix_power(transfer, height)))


def main(program):
    stream = subprocess.check_output([program, "--reference"], text=True)
    spectra = defaultdict(list)
    temperatures = roots = 0
    for line in stream.splitlines():
        record, *fields = line.split()
        if record == "bin":
            w, h, e, m, n = map(int, fields)
            spectra[w, h].append((e, m, n))
        elif record == "thermal":
            w, h = map(int, fields[:2])
            beta, *stats = map(float, fields[2:])
            want = log_partition(w, h, beta, 0)
            np.testing.assert_allclose(stats[-1], want - w * h * math.log(2), atol=2e-13, rtol=1e-14)
            if w <= 4:
                ref = np.insert(moments(w, beta), 6, slope(w, beta))
                np.testing.assert_allclose(stats, ref, atol=5e-13, rtol=2e-13)
            temperatures += 1
        elif record == "root":
            np.testing.assert_allclose(list(map(float, fields[1:])), quotients(int(fields[0])),
                                       rtol=1e-11, atol=1e-12)
            roots += 1
        else:
            raise ValueError(record)
    if (len(spectra), temperatures, roots) != (7, 21, 2):
        raise ValueError("incomplete comparison")
    largest = 0.
    for (w, h), bins in spectra.items():
        if sum(n for _, _, n in bins) != 1 << (w * h):
            raise ValueError("missing multiplicity")
        e, m, n = np.array(bins, dtype=float).T
        for beta, field in ((.25, .1), (.44, -.06), (.6, .3)):
            value = np.log(np.sum(n * np.exp(-beta * e + field * m)))
            ref = log_partition(w, h, beta, field)
            np.testing.assert_allclose(value, ref, rtol=1e-14, atol=2e-13)
            largest = max(largest, abs(value - ref))
    print(f"{temperatures} zero-field and {3 * len(spectra)} biased partition sums and {roots} crossings agree.")
    print(f"Maximum biased log partition discrepancy {largest:.3g}")


if __name__ == "__main__":
    main(sys.argv[1])
