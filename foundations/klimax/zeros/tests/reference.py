"""Check example_klimax_zeros with independent row transfer matrices.

Run with paths to the example and sampling check, NumPy and SciPy.
The thermodynamic reference does not take any histogram, root, thermal
slope or cumulant from C++ as input.
"""

import math
import os
from pathlib import Path
import subprocess
import sys

# Small matrices, many calls.
for name in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[name] = "1"

import numpy as np
from scipy.optimize import brentq, root

BC = math.asinh(1) / 2


class Transfer:
    def __init__(self, size):
        self.size = size
        # Step from row a to row b with a's horizontal bonds, ab's
        # vertical bonds and a's field. The trace closes both directions.
        masks = np.arange(2**size)[:, None] >> np.arange(size)
        spins = (2 * (masks & 1) - 1).astype(float)
        bonds = (np.roll(spins, 1, axis=1) * spins).sum(axis=1)
        self.coupling = spins @ spins.T + bonds[:, None]
        self.magnet = spins.sum(axis=1)[:, None]

    def moments(self, beta, field=0):
        mat = np.exp(beta * self.coupling + field * self.magnet)
        # d tr(T^L)=L tr(T^(L-1) dT) follows from cyclicity.
        products = np.linalg.matrix_power(mat, self.size - 1).T * mat
        return np.array(
            [products.sum(), self.size * (self.coupling * products).sum(),
             self.size * (self.magnet * products).sum()]
        )

    def field(self, beta):
        def collect(a, b):
            scale = self.size**2
            theta = brentq(lambda t: self.moments(beta, 1j * t)[0].real,
                           a / scale, b / scale, xtol=1e-15)
            _, db, dh = self.moments(beta, 1j * theta)
            return theta, (-db / (1j * dh)).real

        x, dx = collect(.75, 3)
        y, dy = collect(3, 7.5)
        return x, y, dx, dy, y / x, (x * dy - y * dx) / x**2

    def fisher(self):
        size = self.size
        norm = self.moments(BC)[0]

        def equations(x):
            value = self.moments(complex(*x))[0] / norm
            return value.real, value.imag

        guess = [BC - .28 / size, .8 / size]
        fit = root(equations, guess, tol=1e-12)
        z = complex(*fit.x)
        if abs(self.moments(z)[0]) / self.moments(z.real)[0] > 1e-12:
            raise AssertionError(f"failed independent solve at L={size}")
        if not (.15 < z.real < .56 and .5 < z.imag * size < 1.16):
            raise AssertionError("independent zero outside prescribed box")

        # Fixed meshes check winding by direct phase unwrapping.
        corners = [.15 + .5j / size, .56 + .5j / size,
                   .56 + 1.16j / size, .15 + 1.16j / size]
        for m in (32, 64):
            path = np.concatenate(
                [np.linspace(a, b, m, endpoint=False)
                 for a, b in zip(corners, corners[1:] + corners[:1])]
            )
            values = np.array([self.moments(w)[0] for w in path])
            steps = np.angle(np.roll(values, -1) / values)
            if max(abs(steps)) > np.pi / 2:
                raise AssertionError("insufficient reference contour resolution")
            np.testing.assert_allclose(steps.sum() / (2 * np.pi), 1, atol=1e-12, rtol=0)
        return z

    def inverse_powers(self, axis):
        # Cauchy coefficient extraction of -u (log Z)' on a circle
        # strictly inside the nearest pair. No moment recurrence here.
        radius = (.62 / self.size if axis == "beta" else 1.4 / self.size**2)
        offsets = radius * np.exp(2j * np.pi * np.arange(256) / 256)
        values = []
        for u in offsets:
            if axis == "beta":
                z, derivative, _ = self.moments(BC + u)
            else:
                z, _, derivative = self.moments(BC, u)
            values.append(-u * derivative / z)
        powers = np.fft.fft(values) / len(values)
        np.testing.assert_allclose(powers[:29].imag, 0, atol=2e-13)
        return powers.real, radius


def fit_pair(powers, radius, n):
    a, b, c, d, held = powers[n:n+5]
    # A matrix pencil recovers the two inverse roots from p_n through
    # p_(n+3). Diagonalize instead of solving for the recurrence.
    hankel = [[a, b], [b, c]]
    shifted = [[b, c], [c, d]]
    matrix = np.linalg.solve(hankel, shifted)
    offsets = radius / np.linalg.eigvals(matrix)
    upper = offsets[np.argmax(offsets.imag)]
    x, y = np.trace(matrix) * d, np.linalg.det(matrix) * c
    return upper, abs(held - x + y) / (abs(held) + abs(x) + abs(y))


def compare_crossing(first, second):
    def diff(beta):
        return second.field(beta)[4] - first.field(beta)[4]

    # A coarse scan precedes the local solve. This only diagnoses
    # additional crossings separated by the chosen grid.
    grid = np.linspace(.4, .5, 21)
    signs = np.signbit([diff(beta) for beta in grid])
    hits = np.flatnonzero(np.diff(signs))
    if len(hits) != 1:
        raise AssertionError("ambiguous crossing bracket")
    idx = hits.item()
    beta = brentq(diff, grid[idx], grid[idx + 1], xtol=1e-14)
    x, _, _, _, ratio, slope = first.field(beta)
    y, _, _, _, _, other = second.field(beta)
    denom = math.log(second.size / first.size)
    return (beta, ratio, other - slope, math.log(x / y) / denom,
            math.log(other / slope) / denom)


def compare(program):
    output = subprocess.check_output([str(Path(program).resolve())], text=True)
    observations = {}
    for line in output.splitlines():
        kind, size, *data = line.split()
        key = (kind, int(size))
        if kind == "pair":
            key += (int(data.pop(0)),)
        if key in observations:
            raise AssertionError(f"duplicate {key}")
        observations[key] = np.asarray(data, dtype=float)

    sizes = range(2, 8)
    models = {size: Transfer(size) for size in sizes}
    differences = {}

    def check(key, expected, tol=2e-10):
        actual = observations.pop(key)
        np.testing.assert_allclose(actual, expected, atol=tol, rtol=0, err_msg=str(key))
        differences.setdefault(key[0], []).extend(abs(actual - expected))

    for size, model in models.items():
        check(("field", size), model.field(BC))
        z = model.fisher()
        key = ("fisher", size)
        x, y, radius, count = observations[key]
        if not 0 < radius <= 2e-12 or abs(z - complex(x, y)) > radius:
            raise AssertionError(f"independent zero outside claimed disk at L={size}")
        observations[key] = np.array([x, y, count])
        check(key, [z.real, z.imag, 1], 2e-12)
        f = model.inverse_powers("beta")
        h = model.inverse_powers("field")
        for n in (8, 24):
            t, t_err = fit_pair(*f, n)
            m, m_err = fit_pair(*h, n)
            check(("pair", size, n), [BC + t.real, t.imag, t_err, m.imag, m_err], 1e-9)
        if size >= 3:
            check(("cross", size), compare_crossing(models[size - 1], model))

    for n in (4, 8, 16, 32, 60, 63):
        phi = np.array([1, 3]) * np.pi / (2 * n)
        x, y = np.arccos(np.sqrt(1 - np.exp(-4)) * np.cos(phi))
        check(("chain", n), [x, y, y / x], 1e-10)
    if observations:
        raise AssertionError(f"unexpected rows {list(observations)}")
    for kind, errors in differences.items():
        print(f"{kind}  {len(errors)} quantities, max absolute difference {max(errors):.3g}")


def compare_sampling(program):
    # For each recorded sample, solve the quadratic for exp(H)
    # directly, both before and after deleting each block.
    output = subprocess.check_output([str(Path(program).resolve()), "--sample"], text=True)
    table = np.array([np.fromstring(line, sep=" ") for line in output.splitlines()])
    if table.shape != (512, 199):
        raise AssertionError(f"unexpected sampling table {table.shape}")
    counts = table[:, :192].reshape(512, 64, 3)
    np.testing.assert_array_equal(counts.sum(axis=2), 256)
    totals = counts.sum(axis=1)
    np.testing.assert_array_equal(totals[::2], totals[1::2])

    def quadratic(abc):
        a, b, c = np.moveaxis(abc, -1, 0)
        z = np.log((-b + 1j * np.sqrt(4 * a * c - b * b)) / (2 * c))
        return np.stack([z.real, z.imag], axis=-1)

    full = quadratic(totals)
    deleted = quadratic(totals[:, None, :] - counts)
    mean = deleted.mean(axis=1)
    bias = 63 * (mean - full)
    centered = deleted - mean[:, None, :]
    cov = 63 / 64 * (centered.swapaxes(1, 2) @ centered)
    expected = np.concatenate([full, bias, cov[:, [0, 0, 1], [0, 1, 1]]], axis=1)
    observed = table[:, 192:]
    np.testing.assert_allclose(observed, expected, atol=1.3e-10, rtol=0)
    print(f"sampling  {observed.size} quantities, max absolute difference "
          f"{np.max(abs(observed - expected)):.3g}")
    print("mean variance real, covariance, variance imaginary")
    print("contiguous", observed[::2, 4:].mean(axis=0))
    print("mixed     ", observed[1::2, 4:].mean(axis=0))


if __name__ == "__main__":
    compare(sys.argv[1])
    compare_sampling(sys.argv[2])
