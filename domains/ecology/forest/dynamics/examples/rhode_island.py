"""Verify the C++ census model against independent calculations on public FIA data.

Pass the two ZIPs and the compiled executable in that order. Nothing is downloaded
or extracted. See the guide for snapshot hashes, assumptions and interpretation.
"""
import argparse
import csv
from hashlib import sha256
import io
from pathlib import Path
import subprocess
from zipfile import ZipFile

import numpy as np
from scipy.optimize import minimize


def read_table(path, table, fields):
    print(table, sha256(path.read_bytes()).hexdigest())
    with ZipFile(path) as z:
        name, = [n for n in z.namelist() if Path(n).name.upper() == f"RI_{table}.CSV"]
        with io.TextIOWrapper(z.open(name), encoding="utf-8-sig") as src:
            rows = {}
            for row in csv.DictReader(src):
                key = row["CN"]
                if key in rows:
                    raise ValueError("duplicated sequence number")
                rows[key] = {k: row[k] for k in fields.split()}
            return rows


def pairs(tree, plot):
    plots = read_table(plot, "PLOT", "INVYR PREV_PLT_CN REMPER")
    trees = read_table(tree, "TREE", "PREV_TRE_CN PLT_CN STATUSCD DIA DIAHTCD DIACHECK AGENTCD")
    visits = {}
    for key, p in plots.items():
        if "2022" <= p["INVYR"] <= "2025" and p["PREV_PLT_CN"]:
            if p["PREV_PLT_CN"] in visits:
                raise ValueError("ambiguous remeasurement")
            visits[p["PREV_PLT_CN"]] = key

    # Start at the prior visit, before conditioning on survival or later DBH.
    opening = {key: t for key, t in trees.items()
               if t["PLT_CN"] in visits and t["STATUSCD"] == "1"
               and t["DIAHTCD"] == "1" and float(t["DIA"] or 0) >= 5}
    closing = {}
    for t in trees.values():
        key = t["PREV_TRE_CN"]
        if key in opening and t["PLT_CN"] == visits[opening[key]["PLT_CN"]]:
            if key in closing:
                raise ValueError("multiple later measurements for the same tree")
            closing[key] = t
    rows = []
    for key, old in opening.items():
        visit = visits[old["PLT_CN"]]
        p, current = plots[visit], closing.get(key, {})
        status = current.get("STATUSCD", "0")
        if status not in {"0", "1", "2", "3"}:
            raise ValueError("unknown status code")
        # Group 3 includes coded silvicultural and land-clearing deaths.
        code = 3 if status == "2" and current["AGENTCD"] == "80" else int(status)
        usable = int(code == 1 and current["DIAHTCD"] == "1"
                     and old["DIACHECK"] == current["DIACHECK"] == "0"
                     and float(current["DIA"] or 0) > 0)
        d0 = float(old["DIA"]) * 2.54
        d1 = float(current["DIA"]) * 2.54 if usable else 0.
        rows.append((int(p["INVYR"]), visit, float(p["REMPER"]), code, usable, d0, d1))
    return rows


def subset(rows, validation):
    part = [row for row in rows if (row[0] == 2025) == validation]
    # Keep sequence numbers as strings. Converting them to floats risks
    # assigning two visits to the same plot.
    ids = np.array([r[1] for r in part])
    values = np.array([r[2:] for r in part])
    ids, values = ids[values[:, 1] > 0], values[values[:, 1] > 0]
    t, status, usable, d0, d1 = values.T
    print("2025" if validation else "2022–24", "plots, known, unknown, gaps, outcomes,"
          " DBH pairs, shrinkages, mean observed change (cm)",
          len(np.unique(ids)), len(ids), len(part)-len(ids), (min(t), max(t)),
          np.bincount(status.astype(int), minlength=4)[1:], int(usable.sum()),
          int((usable*(d1 < d0)).sum()), np.mean((d1-d0)[usable == 1]))
    return ids, values


def independent_fit(values):
    t, status, usable, d0, d1 = values.T
    events = status != 1
    counts = np.bincount(status.astype(int), minlength=4)[2:]

    def objective(x):
        rates = np.exp(x)
        h = rates.sum()
        return h*t[~events].sum() - counts @ np.log(rates/h) - np.log(-np.expm1(-h*t[events])).sum()

    result = minimize(objective, [-4., -5.], method="Nelder-Mead",
                      options={"xatol": 1e-10, "fatol": 1e-11})
    if not result.success:
        raise ArithmeticError(result.message)
    weight = usable / (t*.05 + 2*.2**2)
    drift = np.sum(weight*t*(d1-d0))/np.sum(weight*t*t)
    return np.array([*np.exp(result.x), drift])


def verify(rows, exe):
    ids, train = subset(rows, False)
    _, test = subset(rows, True)
    rates = independent_fit(train)
    omitted = np.array([independent_fit(train[ids != key]) for key in np.unique(ids)])
    se = omitted.std(axis=0) * np.sqrt(len(omitted)-1)
    t, status, usable, d0, d1 = test.T
    total = rates[:2].sum()
    survival = np.exp(-t * total).sum()
    expected = np.r_[survival, (len(status)-survival)*rates[:2]/total]
    pred = rates[2]*t[usable == 1]
    err = pred-(d1-d0)[usable == 1]

    data = "".join(" ".join(map(str, row)) + "\n" for row in rows)
    lines = subprocess.check_output([exe], text=True, input=data)
    print(lines, end="")
    cpp = {label: list(map(float, rest)) for label, *rest in (line.split() for line in lines.splitlines())}
    np.testing.assert_allclose(cpp["fit"], rates, atol=3e-8, rtol=0)
    np.testing.assert_allclose(cpp["plot_se"], se, atol=3e-8, rtol=0)
    np.testing.assert_allclose(cpp["predicted_survival_death_removal"], expected, atol=3e-5, rtol=0)
    np.testing.assert_allclose(cpp["predicted_dbh_change_rmse"], [pred.mean(), np.sqrt(np.mean(err**2))],
                               atol=1e-11, rtol=0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tree", type=Path)
    parser.add_argument("plot", type=Path)
    parser.add_argument("exe", type=Path)
    args = parser.parse_args()
    verify(pairs(args.tree, args.plot), args.exe.resolve())
