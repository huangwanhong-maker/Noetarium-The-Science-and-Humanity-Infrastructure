"""Compare two EHCVM survey rounds under hypothetical population retention."""
import argparse
from pathlib import Path
import subprocess

import numpy as np
from openpyxl import load_workbook
from scipy.optimize import linprog
from scipy.sparse import csr_matrix

import mpm


def scenarios(folder, fetch):
    # Reuse the pinned, validated historical reader. Audit survey metadata
    # against the original rows before joining two years for an economy.
    complete = mpm.load(folder, fetch, history=True)
    workbook = folder / Path(mpm.WORKBOOKS[1][0]).name
    book = load_workbook(workbook, read_only=True, data_only=True)
    table = list(book.worksheets[0].values)
    book.close()
    np.testing.assert_equal(table[1][3:7], ("Year", "Survey name", "Survey coverage", "Welfare type"))
    rows = {}
    for row in table[3:]:
        iso, year = row[1], row[3]
        if year not in (2018, 2021) or row[4:7] != ("EHCVM", "N", "CONS"):
            continue
        if not all(isinstance(x, (float, int)) for x in row[-7:]):
            continue
        matches = [np.r_[v, h] for country, date, v, h in complete
                   if (country, date) == (iso, year) and np.array_equal(np.r_[v, h], row[-7:])]
        if len(matches) != 1 or (iso, year) in rows:
            raise ValueError(f"ambiguous record for {iso} {year}")
        rows[iso, year] = matches[0]
    pairs = sorted(iso for iso, year in rows if year == 2018 and (iso, 2021) in rows)
    np.testing.assert_equal(pairs, "BEN BFA CIV GNB MLI NER SEN TGO".split())
    return [(iso, rho, rows[iso, 2018], rows[iso, 2021]) for iso in pairs for rho in (1., .9)]


# The C++ scores use integer points. The reference uses mpm.py's logical
# definition of the headcount. Each column of features is one six-bit profile.
FEATURES = np.vstack((mpm.D, mpm.H))
BEFORE = np.repeat(FEATURES, 64, axis=1)
AFTER = np.tile(FEATURES, 64)
ZERO = np.zeros_like(FEATURES)
# Unknowns: 64 by 64 retained cells in row-major order, 64 leavers and
# 64 newcomers. The last two blocks enter exactly one period's statistics.
A = csr_matrix(np.vstack((
    np.repeat(np.eye(3), [4096, 64, 64], axis=1),
    np.block([[BEFORE, FEATURES, ZERO], [AFTER, ZERO, FEATURES]]))))
EDITS = np.abs(AFTER[:6] - BEFORE[:6]).sum(axis=0)
SCORES = {
    "exit": BEFORE[6] * (1 - AFTER[6]),
    "entry": (1 - BEFORE[6]) * AFTER[6],
    "water": BEFORE[5] * (1 - AFTER[5]),
    "move": (EDITS > 0).astype(float),
    "edits": EDITS,
}


def endpoint(c, b):
    fit = linprog(c, A_eq=A, b_eq=b, bounds=(0, None), method="highs",
                  options={"primal_feasibility_tolerance": 1e-9, "dual_feasibility_tolerance": 1e-9})
    if not fit.success:
        raise ArithmeticError(fit.message)
    x, y = fit.x, fit.eqlin.marginals
    if not (x.min() >= -1e-8 and np.max(A.T @ y - c) <= 1e-8):
        raise ArithmeticError("infeasible primal or dual solution")
    np.testing.assert_allclose(A @ x, b, atol=1e-8, rtol=0, equal_nan=False)
    np.testing.assert_allclose(c @ x, b @ y, atol=1e-8, rtol=0, equal_nan=False)
    return c @ x


def bounds(rho, first, last):
    b = np.r_[rho, 1-rho, 1-rho, first, last]
    result = {}
    for name, score in SCORES.items():
        c = np.r_[score, np.zeros(128)]
        result[name] = np.array([endpoint(c, b), -endpoint(-c, b)]) / rho

    # For a single event the cross-sectional event rates suffice. Any
    # within-event profiles can be assigned after coupling the two labels.
    def disappears(a, z):
        return np.array([max(0., a-z-(1-rho)), min(a, 1-z, rho)]) / rho

    mpm.close(result["exit"], disappears(first[6], last[6]))
    mpm.close(result["entry"], disappears(last[6], first[6]))
    mpm.close(result["water"], disappears(first[5], last[5]))
    return result


def verify(binary, cases, synthetic=False):
    lines = [" ".join(map(str, [i, rho, *first, *last]))
             for i, (_, rho, first, last) in enumerate(cases)]
    raw = subprocess.check_output([binary.resolve()], input="\n".join(lines)+"\n", text=True)
    reported = {}
    for line in raw.splitlines():
        name, index, lo, hi = line.split()
        key = int(index), name
        if key in reported:
            raise ValueError(f"duplicate output {key}")
        reported[key] = np.array([float(lo), float(hi)])
    if set(reported) != {(i, name) for i in range(len(cases)) for name in SCORES}:
        raise ValueError("unexpected or missing C++ output")

    if not synthetic:
        print("iso rho head2018 head2021", *(f"{name}_lo {name}_hi" for name in SCORES))
    errors = []
    for i, (iso, rho, first, last) in enumerate(cases):
        expected = bounds(rho, first, last)
        for name, target in expected.items():
            pair = reported[i, name]
            np.testing.assert_allclose(pair, target, atol=2e-8, rtol=0, equal_nan=False,
                                       err_msg=f"{iso} rho={rho} {name}")
            errors.extend(abs(pair-target))
        if synthetic:
            # Both or neither educational deficit in wave one, exactly one
            # in wave two. Every retained profile differs in exactly one bit.
            mpm.close(expected["move"], [1, 1])
            mpm.close(expected["edits"], [1, 1])
        else:
            # On these specific historical rows the separate bounds happen
            # to be sharp. The synthetic example disproves this in general.
            floors = np.maximum(0., abs(first-last) - (1-rho)) / rho
            ceilings = np.minimum(1., np.minimum(first+last, 2-first-last) / rho)
            mpm.close(expected["move"], [floors.max(), 1.])
            mpm.close(expected["edits"], [floors[:6].sum(), ceilings[:6].sum()])
            values = [v for name in SCORES for v in reported[i, name]]
            print(iso, rho, *(f"{x:.8f}" for x in [first[6], last[6], *values]))
    label = "synthetic" if synthetic else "historical"
    print(f"Verified {len(errors)} {label} endpoints. Largest absolute discrepancy {max(errors):.3g}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("folder", type=Path)
    cli.add_argument("--fetch", action="store_true", help="Download the historical workbook if missing")
    args = cli.parse_args()
    verify(args.binary, scenarios(args.folder, args.fetch))
    rates = np.array([0., .5, .5, 0., 0., 0.])
    verify(args.binary, [("synthetic", rho, np.r_[rates, .5], np.r_[rates, 0.])
                         for rho in (1., .9)], synthetic=True)
