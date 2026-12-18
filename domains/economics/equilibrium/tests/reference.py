"""Independent equilibrium calculations. Python 3 with SciPy and NumPy.

No downloads. For the public application, pass a local copy of the pinned
CSV and the path to example_economics_equilibrium. See ../README.md.
"""
from argparse import ArgumentParser
from csv import DictReader
from hashlib import sha256
from io import StringIO
from itertools import permutations
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import brentq, root

np.set_printoptions(precision=14)


def two_region():
    # Axis order in Python is (producer, consumer, sector).
    trade = np.array([[[80., 120.], [25., 30.]], [[20., 50.], [65., 100.]]])
    old = np.array([[[0., 0.], [.04, .1]], [[.08, .05], [0., 0.]]])
    new = old.copy()
    new[0, 1, 0] = .01
    route = np.ones_like(trade)
    route[0, 1, 0] = 1.2
    z = np.array([[.93, 1.], [1., 1.]])
    population = np.array([1., .98])
    costs = np.array([[[.12, .20], [.08, .25]], [[.18, .25], [.10, .15]]])
    theta = np.array([4., 6.])
    labour = 1 - costs.sum(axis=1)
    rev0 = (trade / (1 + old)).sum(axis=1)
    wages0 = (rev0 * labour).sum(axis=1)
    transfers = (trade / (1 + old)).sum(axis=(0, 2)) - rev0.sum(axis=1)
    demand0 = trade.sum(axis=0) - np.einsum("ijk,ik->ij", costs, rev0)
    alpha = demand0 / demand0.sum(axis=1, keepdims=True)
    shares = trade / trade.sum(axis=0)
    print("baseline sales, labour income, transfers", rev0, wages0, transfers)

    def at(wage0, report=False):
        # The numeraire fixes the second wage given the first.
        wage1 = (wages0.sum() - wage0 * wages0[0]) / (population[1] * wages0[1])
        wages = np.array([wage0, wage1])
        bill = wages0 * wages * population

        # Contract the price system independently for each wage guess.
        p = np.ones_like(z)
        for _ in range(100):
            c = wages[:, None]**labour * np.prod(p[:, :, None]**costs, axis=1) / z
            weights = shares * (route * (1 + new) / (1 + old) * c[:, None])**(-theta)
            updated = weights.sum(axis=0)**(-1 / theta)
            if np.max(abs(updated - p)) < 1e-15:
                break
            p = updated
        else:
            raise RuntimeError("price iteration stalled")
        net = weights / weights.sum(axis=0) / (1 + new)

        # At fixed shares, expenditure solves a *linear* input-output
        # system with rebate feedback. Construct the operator on basis vectors.
        def purchases(x):
            flows = x.reshape(2, 2) * net
            revenue = flows.sum(axis=1)
            duties = (flows * new).sum(axis=(0, 2))
            intermediate = np.einsum("ijk,ik->ij", costs, revenue)
            return (intermediate + duties[:, None] * alpha).ravel()

        op = np.column_stack([purchases(v) for v in np.eye(4)])
        final = (bill + transfers)[:, None] * alpha
        x = np.linalg.solve(np.eye(4) - op, final.ravel()).reshape(2, 2)
        revenues = (x * net).sum(axis=1)
        gap = (revenues * labour).sum(axis=1) - bill
        if report:
            assert np.max(abs(gap)) < 1e-11
            duties = (x * net * new).sum(axis=(0, 2))
            budget = bill + transfers + duties
            real = budget / demand0.sum(axis=1) / np.prod(p**alpha, axis=1) / population
            output = revenues / rev0 / c
            print("wages, indices, costs, expenditure", wages, p, c, x)
            print("sales, duty, real consumption, output", revenues, duties, real, output)
            print("trade", x * net * (1 + new))
            decompose(rev0, output)
        return gap[0]

    at(brentq(at, .5, 1.5, xtol=1e-15), True)


def decompose(revenue, output):
    direct = np.array([[60., 10.], [50., 20.]])
    intensity = np.array([[.8, 1.], [1., 1.1]])
    # Evaluate the *levels* in all 24 permutations.
    def amount(selected):
        gross = revenue * output
        scale = gross.sum() if 0 in selected else revenue.sum()
        geo = gross if 1 in selected else revenue
        sector = gross if 2 in selected else revenue
        use = direct / revenue * (intensity if 3 in selected else 1)
        weights = geo.sum(axis=1, keepdims=True) / geo.sum()
        return (scale * weights * sector / sector.sum(axis=1, keepdims=True) * use).sum()

    phi = np.zeros(4)
    for order in permutations(range(4)):
        for j, k in enumerate(order):
            phi[k] += (amount(order[:j+1]) - amount(order[:j])) / 24
    print("pressure total and scale, geography, sector, technique", amount(range(4)), phi)


def sample(path, binary, output=None):
    assert sha256(path.read_bytes()).hexdigest() == "026ece80efcd8fda631d9b16f832271067772a86d7a615622e220e91dd5ac4c1"
    with path.open(encoding="utf-8") as file:
        rows = list(DictReader(file))
    countries = sorted({r["exporter"] for r in rows})
    n = len(countries)
    assert n == 30 and len(rows) == n**2
    f = np.full((n, n), np.nan)
    for r in rows:
        f[countries.index(r["exporter"]), countries.index(r["importer"])] = float(r["trade"])
    assert np.all(f > 0)
    # Recompute both margins. The published E and Y are not equal to
    # sums over the disclosed 30-country submatrix.
    wages0 = f.sum(axis=1)
    expenses = f.sum(axis=0)
    transfers = expenses - wages0
    route = np.full_like(f, 1.1)
    np.fill_diagonal(route, 1.)

    def simulate(t):
        def outcomes(y):
            # Eliminate a wage and every price and expenditure variable.
            wage = np.append(y, (wages0.sum() - y @ wages0[:-1]) / wages0[-1])
            x = wage * wages0 + transfers
            kernel = (wage[:, None] * route**t)**-4 * f / expenses
            price = kernel.sum(axis=0)**(-.25)
            residual = ((kernel / kernel.sum(axis=0)) @ x) / wages0 - wage
            return residual, wage, price, x / expenses / price

        result = root(lambda y: outcomes(y)[0][:-1], np.ones(n - 1), tol=1e-12)
        errors, *data = outcomes(result.x)
        assert np.max(abs(errors)) < 2e-11
        return np.column_stack(data)

    step = 1.e-4
    derivative = (np.log(simulate(step)[:, 2]) - np.log(simulate(-step)[:, 2])) / (2*step)
    expected = np.column_stack((simulate(1), derivative))
    process = subprocess.run([str(binary.resolve())], input=" ".join(map(str, f.ravel())),
                             stdout=subprocess.PIPE, text=True, check=True)
    actual = np.loadtxt(StringIO(process.stdout))
    np.testing.assert_allclose(actual, expected, rtol=0., atol=2e-9)
    print("maximum difference", np.max(abs(actual - expected), axis=0))
    if output:
        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("w", encoding="utf-8") as out:
            print("code,domestic,wage,price,consumption,local_log", file=out)
            for code, share, values in zip(countries, f.diagonal() / expenses, actual):
                print(code, share, *values, sep=",", file=out)
    for code in ("AUS", "BRA", "CAN", "USA"):
        print(code, actual[countries.index(code)])


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--sample", type=Path)
    parser.add_argument("--binary", type=Path)
    parser.add_argument("--output", type=Path, help="optional CSV of verified sample results")
    args = parser.parse_args()
    if args.output and not args.sample:
        parser.error("--output requires the public sample")
    if bool(args.sample) != bool(args.binary):
        parser.error("provide both --sample and --binary, or neither")
    two_region()
    if args.sample:
        sample(args.sample, args.binary, args.output)
