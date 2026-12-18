"""Check persistent patch and hole ranks in the Melbourne window by fresh labeling."""

import argparse
import io
import itertools
from pathlib import Path
import subprocess

import numpy as np
from scipy.ndimage import generate_binary_structure, label


def masks(values, missing, radius, high, low):
    # The inner and outer masks are allowed to use different thresholds.
    unknown = np.isnan(values)
    certain = (values - radius >= high) | (unknown & (missing == "fg"))
    possible = (values + radius >= low) | (unknown & (missing != "bg"))
    return certain, possible


def marked(certain, possible, degree, complement):
    if complement:
        # One extra row/column around the image models the exterior.
        certain = np.pad(certain, 1, constant_values=True)
        possible = np.pad(possible, 1, constant_values=True)
        degree = 12 - degree
    labels, _ = label(possible, generate_binary_structure(2, 1 if degree == 4 else 2))
    result = np.unique(labels[certain])
    if 0 in result:
        raise ValueError("masks are not nested")
    return len(result) - int(complement)


def measure(executable, scene):
    data = np.genfromtxt(scene, delimiter=",", names=True)
    values = data["ndvi"].reshape(128, 128)
    if (np.isfinite(values).sum() != 13331 or np.sum(values >= .5) != 5903 or
            not np.array_equal(np.isfinite(values).ravel(), data["clear"].astype(bool))):
        raise ValueError("unexpected scene or mask")
    stream = io.StringIO()
    np.savetxt(stream, np.c_[np.isfinite(values.ravel()), np.nan_to_num(values.ravel())],
               fmt=["%d", "%.17g"])
    output = subprocess.check_output([executable, "--scene"], text=True, input=stream.getvalue())
    expect = {(d, m, r, h, l) for d, m, r in itertools.product((4, 8), ("bg", "fg", "free"), (0., .03))
              for h in range(3, 17) for l in range(3, h+1)}
    table = {}
    for row in output.splitlines():
        d, m, r, h, l, p, q = row.split()
        key = int(d), m, float(r), int(h), int(l)
        expect.remove(key)
        a, b = masks(values, m, float(r), int(h)/20, int(l)/20)
        reference = marked(a, b, int(d), False), marked(~b, ~a, int(d), True)
        if reference != (int(p), int(q)):
            raise ValueError((key, reference, p, q))
        table[key] = reference
    if expect:
        raise ValueError("incomplete comparison")
    print(f"Verified {len(table)} patch and hole rank pairs with independent SciPy labels")
    return values, table


def regions(executable, values):
    """Recover every anchored region from a separately labeled nested pair."""
    stream = io.StringIO()
    np.savetxt(stream, np.c_[np.isfinite(values.ravel()), np.nan_to_num(values.ravel())],
               fmt=["%d", "%.17g"])
    output = subprocess.check_output([executable, "--scene"], text=True, input=stream.getvalue())
    observed = {}
    for line in output.splitlines():
        left, right = line.split("|")
        degree, holes, anchor, lower, upper, *core = map(int, left.split())
        key = degree, holes, anchor
        if key in observed:
            raise ValueError("repeated region")
        observed[key] = lower, upper, core, list(map(int, right.split()))
    a, b = masks(values, "free", .03, .55, .45)
    expected = {}
    for degree in (4, 8):
        for holes, inner, outer, k in [(0, a, b, degree), (1, ~b, ~a, 12-degree)]:
            structure = generate_binary_structure(2, 1 if k == 4 else 2)
            labels, _ = label(outer, structure)
            cores, _ = label(inner, structure)
            edge = set(labels[[0, -1], :].ravel()) | set(labels[:, [0, -1]].ravel())
            for i in np.unique(labels[inner]):
                if holes and i in edge:
                    continue
                region = np.flatnonzero(labels == i)
                ids, counts = np.unique(cores.ravel()[region], return_counts=True)
                counts[ids == 0] = 0
                # SciPy labels are in row-major order. Resolve ties by first site.
                core = min((np.flatnonzero(cores == j) for j in ids[counts == counts.max()]),
                           key=lambda s: s[0])
                expected[degree, holes, int(core[0])] = (400 * len(core), 400 * len(region),
                                                        core.tolist(), region.tolist())
    if expected != observed:
        raise ValueError("core labels, outer extent or area disagrees")
    print(f"Verified the anchors, cores and possible areas of {len(expected)} regions")
    return observed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("scene", type=Path, help="CSV from remote_sensing/tests/validate_scene.py")
    parser.add_argument("--regions", type=Path, help="optional check_geography_region_witnesses executable")
    args = parser.parse_args()
    values, ranks = measure(args.executable.resolve(), args.scene)
    if args.regions:
        identified = regions(args.regions.resolve(), values)
        for degree, holes in itertools.product((4, 8), (0, 1)):
            lower, upper, *_ = max(v for (d, h, _), v in identified.items() if d == degree and h == holes)
            print(degree, "hole" if holes else "patch", "largest core and its outer area in ha",
                  lower / 10000, upper / 10000)
    print("neighbors  missing  radius    .50    .55 to .45")
    for degree, rule, error in itertools.product((4, 8), ("bg", "fg", "free"), (0., .03)):
        same = ranks[degree, rule, error, 10, 10]
        span = ranks[degree, rule, error, 11, 9]
        print(f"{degree:3}        {rule:<4}     {error:.2f}   {str(same):12} {span}")
