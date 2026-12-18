"""Check spatial scans against an independent enumeration of City of Melbourne tree windows."""
import argparse
from collections import Counter
import csv
from decimal import Decimal, ROUND_FLOOR
import json
from pathlib import Path
import subprocess

import numpy as np
from scipy.spatial import cKDTree
from scipy.special import xlogy

ROOT = Path(__file__).resolve().parents[4]
CLASSES = {"< 10 years", "11 - 20 years", "21 - 30 years", "31 - 40 years", "> 41 years"}
TYPES = ("Street", "Park")


def cell(x, spacing, shift):
    i = ((Decimal(str(x)) - shift) / spacing).to_integral_value(rounding=ROUND_FLOOR)
    return int(i) * spacing + spacing // 2 + shift


def aggregate(source, spacing, shift):
    rows = json.loads(source.read_text(encoding="utf-8"))
    counts = Counter()
    seen = set()
    for row in rows:
        uid = row["com_id"]
        if not uid or uid in seen:
            raise ValueError("missing or repeated tree ID")
        seen.add(uid)
        x, y = (cell(row[key], spacing, shift) for key in ("easting", "northing"))
        kind = TYPES.index(row["located_in"])
        # The original textual field distinguishes missing from long life.
        label = row["useful_life_expectency"]
        if label is not None and label not in CLASSES:
            raise ValueError(f"unrecognized life class {label!r}")
        counts[(x, y), kind, 0] += 1
        counts[(x, y), kind, 1] += label is not None
        counts[(x, y), kind, 2] += label == "< 10 years"
    points = sorted({p for p, _, _ in counts})
    n = np.array([[[counts[p, k, i] for i in range(3)] for k in range(2)] for p in points], dtype=np.int64)
    return np.asarray(points), n


def reference(points, units, marks):
    """Find candidate sets by kd-tree. Compare separate unconstrained 2x2 fits with the null."""
    tree = cKDTree(points)
    unique = {tuple(sorted(row)) for r in [0., 250., 500., 1000.]
              for row in tree.query_ball_point(points, r) if 0 < len(row) < len(points)}
    windows = sorted(unique)
    membership = np.zeros((len(windows), len(points)), dtype=np.int64)
    for i, sites in enumerate(windows):
        membership[i, list(sites)] = 1
    units_in, marks_in = membership @ units, membership @ marks
    totals, events = units.sum(axis=0), marks.sum(axis=0)
    units_out = totals - units_in
    marks_out = events - marks_in
    support = (units_in > 0) & (units_out > 0) & (events > 0) & (totals > events)
    null = np.divide(events, totals, out=np.zeros(2), where=totals > 0)

    def log_likelihood(y, n, p):
        return xlogy(y, p) + xlogy(n - y, 1 - p)

    score = -log_likelihood(events, totals, null)
    for n, y in [(units_in, marks_in), (units_out, marks_out)]:
        score = score + log_likelihood(y, n, y / np.maximum(1, n))
    positive = np.where(support & (marks_in * totals > units_in * events), score, 0.).sum(axis=1)
    k = np.argmax(positive)
    return (membership[k], int(support.any(axis=1).sum()), positive[k],
            marks_in[k].sum(), units_in[k] @ null)


def check(binary, points, units, marks, name):
    grid = np.column_stack([points, units[:, 0], marks[:, 0], units[:, 1], marks[:, 1]])
    text = "\n".join(" ".join(map(str, row)) for row in grid) + "\n"
    result = subprocess.run([binary, "--tree-grid"], input=text, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(result.stderr)
    lines = result.stdout.splitlines()
    windows, score, marked, expected, p = map(float, lines[0].split())
    selected = np.zeros(len(points), dtype=int)
    selected[list(map(int, lines[1].split()))] = 1
    maxima = np.array(list(map(float, lines[2:])))
    region, number, best, y, e = reference(points, units, marks)
    np.testing.assert_array_equal(selected, region)
    np.testing.assert_equal((windows, marked, len(maxima)), (number, y, 999))
    np.testing.assert_allclose((score, expected), (best, e), rtol=1e-11, atol=1e-9)
    np.testing.assert_allclose(p, (1 + (maxima >= score - 1e-10).sum()) / 1000)
    print(f"{name}, {number} windows, {int(selected.sum())} cells selected, "
          f"{int(marked)} of {selected @ units.sum(axis=1)} vs {expected:.3f} expected, "
          f"log likelihood ratio {score:.6f}, conditional Monte Carlo p {p:g}")
    return selected


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path, help="check_geography_scan executable")
    parser.add_argument("--cache", type=Path, default=ROOT / "data/cache")
    parser.add_argument("--output", type=Path, help="optional summary CSV under the build tree")
    parser.add_argument("--spacing", choices=[250, 500], default=250, type=int)
    parser.add_argument("--shift", action="store_true", help="offset grid by half a cell east and north")
    args = parser.parse_args()
    points, counts = aggregate(args.cache / "melbourne-urban-forest/all/trees.json",
                               args.spacing, args.spacing // 2 if args.shift else 0)
    total, known, short = np.moveaxis(counts, -1, 0)
    print(f"{len(points)} occupied grid cells, {total.sum()} trees, {known.sum()} assessed, "
          f"{short.sum()} in the shortest class")
    marked = check(args.binary.resolve(), points, known, short, "shortest class among assessed trees")
    missing = check(args.binary.resolve(), points, total, total - known, "missing class among all trees")
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open("w", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(["easting", "northing", "total", "known", "short", "selected", "missing_cluster"])
            writer.writerows(np.column_stack([points, total.sum(axis=1), known.sum(axis=1), short.sum(axis=1),
                                               marked, missing]))
    print("Derived from the Urban Forest inventory, City of Melbourne, CC BY 4.0")


if __name__ == "__main__":
    main()
