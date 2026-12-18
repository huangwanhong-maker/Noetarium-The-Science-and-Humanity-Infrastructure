"""Independent NLCD 2016 accuracy and transition checks.

Only --fetch downloads the public USGS release. Read the DBF directly
from the ZIP and compare C++ with NumPy, SciPy and published tables.
"""

import argparse
import hashlib
import io
from functools import lru_cache
from math import comb
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile

import numpy as np
import shapefile
from scipy.stats import hypergeom

URL = ("https://www.sciencebase.gov/catalog/file/get/6553bd41d34ee4b6e05c3fe5"
       "?f=__disk__7a%2F7b%2Fdd%2F7a7bdd3edfb91544251f91686354d4b7259f1a28")
DIGEST = "d8fef70312928e0b993bf9ca50b585943532035ac170c97e0ca35fa838c03599"
AREA = .0009  # km²
LEVEL_ONE = [10, 20, 30, 40, 50, 70, 80, 90]


def check(x, y, atol=1.e-6):
    np.testing.assert_allclose(x, y, atol=atol, rtol=2.e-11, equal_nan=False)


def verify(path):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest != DIGEST:
        raise ValueError(f"Unexpected data version, SHA-256 {digest}")


def load(args):
    path = args.cache / "NLCD2016RefData.zip"
    if args.fetch and not path.exists():
        args.cache.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=args.cache) as directory:
            tmp = Path(directory)/"raw"
            subprocess.run(["curl", "--silent", "--show-error", "--fail", "--location",
                            "--retry", "2", "--max-time", "90", "--output", str(tmp), URL], check=True)
            verify(tmp)
            tmp.replace(path)
    verify(path)
    with ZipFile(path) as archive:
        dbf, = [f for f in archive.namelist() if f.endswith(".dbf")]
        with shapefile.Reader(dbf=io.BytesIO(archive.read(dbf))) as reader:
            records = reader.records()
    if len(records) != 4629 or len({(r["POINT_X"], r["POINT_Y"]) for r in records}) != 4629:
        raise ValueError("Expected one observation per distinct location")

    def column(key):
        return np.array([r[key] for r in records])

    h = column("Strata").astype(int)-1
    check(np.unique(h), np.arange(21))
    groups = [np.flatnonzero(h == k) for k in range(21)]
    sizes = np.bincount(h)
    pop = np.rint(np.bincount(h, weights=column("Weight"))).astype(np.int64)
    check(column("Weight"), (pop/sizes)[h])
    check(column("IncProb"), (sizes/pop)[h], atol=1.e-15)
    if pop.sum() != 8658519089 or np.any(sizes < 2):
        raise ValueError("Inconsistent frame totals")

    def read(first, last):
        return np.column_stack((column(first), column(last))).astype(int)

    mapped = read("LC2011L1", "LC2016L1")
    ref = read("Lpri11L1", "Lpri16L1")
    alt = read("Lalt11L1", "Lalt16L1")
    if np.any(~np.isin(mapped, LEVEL_ONE)) or np.any(~np.isin(ref, LEVEL_ONE)):
        raise ValueError("Unexpected Level I codes")
    # Four alternate Level I fields contain 52 or 81. Use their parent
    # classes for this example. Keep all supplied primary Level I labels.
    if not np.array_equal(np.sort(alt[~np.isin(alt, LEVEL_ONE)]), [52, 52, 52, 81]):
        raise ValueError("Unexpected alternate codes")
    alt = 10*(alt//10)
    projected = 10*(read("Lpri11L2", "Lpri16L2")//10)
    print("Level I primary vs Level II recode disagreements", (ref != projected).sum(axis=0))
    print("Forest membership disagreements", ((ref == 40) != (projected == 40)).sum(axis=0))
    expansion = (AREA*pop/sizes)[h]
    print(f"{len(ref)} samples in {len(pop)} strata, {pop.sum()} pixels, {expansion.sum():.4f} km²")
    print(f"Weighted net forest area from recoded Level II "
          f"{expansion @ np.diff((projected == 40).astype(int), axis=1).ravel():.3f} km²")

    # Explicitly simulated review. Hide the primary interpretation on a
    # random half of every stratum and retain the cheap mapped label.
    rng = np.random.default_rng(491021)
    audited = np.zeros(len(h), dtype=bool)
    for idx in groups:
        audited[rng.choice(idx, len(idx)//2, replace=False)] = True
    source = io.StringIO()
    np.savetxt(source, pop, fmt="%d")
    np.savetxt(source, np.column_stack((h+1, mapped, ref, alt, audited)), fmt="%d")
    output = subprocess.run([args.binary.resolve()], input=source.getvalue(),
                            text=True, check=True, stdout=subprocess.PIPE)
    return iter(output.stdout.splitlines()), groups, pop, mapped, ref, alt, audited


def take(lines, label):
    key, _, body = next(lines).partition(" ")
    if key != label:
        raise ValueError(f"Expected {label}, got {key}")
    return np.fromstring(body, sep=" ")


def joint(lines, groups, pop, response, *, alternate=None, review=None):
    size = response.shape[1]
    area = np.zeros(size)
    covariance = np.zeros((3, size, size))
    for idx, count in zip(groups, pop):
        n = len(idx)
        y = response[idx].astype(float)
        scale = count*AREA
        if alternate is not None:
            b = alternate[idx].astype(float)
            residual = b-y
            covariance[2] += AREA*scale/n * .75*.25 * (residual.T @ residual)
            y = .75*y+.25*b
        if review is None:
            average = y.mean(axis=0)
        else:
            audited, cheap = review
            x = cheap[idx].astype(float)
            subset = audited[idx]
            y = y[subset]
            errors = y-x[subset]
            average = x.mean(axis=0)+errors.mean(axis=0)
            covariance[1] += scale**2*(1/len(y)-1/n)*np.cov(errors.T)
        area += scale*average
        covariance[0] += scale**2*(1/n-1/count)*np.cov(y.T)
    check(take(lines, "cells"), area)
    for label, c in zip(["design", "audit", "prediction"], covariance):
        check(take(lines, label), c.ravel())
    return area, covariance


def measure(lines, name, result, a, b=None):
    x, covariance = result
    a = np.array(a, float)
    value = x @ a
    gradient = a
    if b is not None:
        b = np.array(b, float)
        value /= x @ b
        gradient = (a - value*b)/(x @ b)
    var = np.maximum(0., gradient @ covariance @ gradient)
    actual = take(lines, name)
    check(actual, np.r_[value, var, np.sqrt(var.sum())], atol=2.e-7)
    return actual


def accounts(lines, groups, pop, mapped, ref, alt, audits):
    def codes(x):
        return 2*(x[:, 0] == 40) + (x[:, 1] == 40)

    def onehot(x):
        return np.eye(4)[codes(x)]

    reported = {}
    names = ["opening", "closing", "gain", "loss", "gross", "net"]
    contrasts = [[0, 0, 1, 1], [0, 1, 0, 1], [0, 1, 0, 0], [0, 0, 1, 0],
                 [0, 1, 1, 0], [0, 1, -1, 0]]
    for source, option in [("Primary", {}), ("75/25", {"alternate": onehot(alt)}),
                           ("Simulated audit", {"review": (audits, onehot(mapped))})]:
        result = joint(lines, groups, pop, onehot(ref), **option)
        print(f"{source} forest estimates, area and uncertainty in km²")
        for name, contrast in zip(names, contrasts):
            v = measure(lines, name, result, contrast)
            reported[source, name] = v
            print(f"{name:10} {v[0]:12.2f}  {v[-1]:9.2f}")
        if source == "Primary":
            weight = np.repeat(AREA*pop/np.array(list(map(len, groups))), list(map(len, groups)))
            order = np.concatenate(groups)
            possible = np.column_stack([onehot(x)[order] @ contrasts[-1] for x in [ref, alt]])
            bounds = weight @ np.sort(possible, axis=1)
            reported["Primary", "sensitivity"] = take(lines, "possible_net")
            check(reported["Primary", "sensitivity"], bounds)
            print("Net label sensitivity", bounds)
            print("Gain-loss covariance (km⁴)", result[1][0, 1, 2])
            print("Map net from the probability sample", weight @ (onehot(mapped)[order] @ contrasts[-1]))
        if source == "Simulated audit":
            print(f"{audits.sum()} retained primaries")
            print("Net sampling and review SE", np.sqrt(v[1:3]))
    return reported


def hits(groups, op):
    return np.array([op[idx].sum() for idx in groups], dtype=np.int64)


@lru_cache(maxsize=None)
def exact_endpoint(N, n, x, approximate, denominator):
    # Check that the proposed lower limit is the first integer passing
    # the exact tail inequality. Large-frame floating CDF values can
    # otherwise move the count by a few pixels. Keep all terms integral.
    if x == 0:
        return 0
    total = comb(N, n)

    def inside(k):
        def mass(j):
            return comb(k, j)*comb(N-k, n-j)

        if x*2 <= n:
            numerator = total-sum(mass(j) for j in range(x))
        else:
            numerator = sum(mass(j) for j in range(x, n+1))
        return numerator*denominator >= total

    result = approximate
    while not inside(result):
        result += 1
    while result > x and inside(result-1):
        result -= 1
    return result


def interval(pop, sample, low, high, family=1):
    # Independent SciPy implementation. Invert the survival function
    # for the lower bound. Complement successes for the upper bound.
    def lower(x):
        a, b = x.copy(), pop-sample+x
        while np.any(a < b):
            mid = (a+b)//2
            ok = hypergeom.sf(x-1, pop, mid, sample) >= .025/(len(pop)*family)
            a, b = np.where(ok, a, mid+1), np.where(ok, mid, b)
        return np.array([exact_endpoint(int(N), int(n), int(k), int(root), 40*len(pop)*family)
                         for N, n, k, root in zip(pop, sample, x, a)])

    return AREA*np.array([lower(low).sum(), (pop-lower(sample-high)).sum()])


def check_event(lines, groups, pop, mapped, ref, alt, name, event):
    m, r, a = [event(x) for x in [mapped, ref, alt]]
    sizes = np.array(list(map(len, groups)))
    w = np.zeros(len(m))
    for h, idx in enumerate(groups):
        w[idx] = AREA*pop[h]/len(idx)
    total = w.sum()
    print(f"\n{name}, sample percentage {100*r.mean():.5f}")
    result = joint(lines, groups, pop, np.eye(4)[2*m + r])
    mapped_area = measure(lines, "mapped", result, [0, 0, 1, 1])
    reference = measure(lines, "reference", result, [0, 1, 0, 1])
    bias = measure(lines, "bias", result, [0, -1, 1, 0])
    overall = measure(lines, "overall", result, np.array([1., 0., 0., 1.])/total)
    ua = measure(lines, "user", result, [0, 0, 0, 1], [0, 0, 1, 1])
    pa = measure(lines, "producer", result, [0, 0, 0, 1], [0, 1, 0, 1])
    print("Map vs reference areas", mapped_area[0], reference[0], "bias and SE", bias[[0, -1]])
    print("Reference share percent and SE", reference[[0, -1]]*100/total)
    print("OA, UA, PA percentages and SE", [np.round(x[[0, -1]]*100, 4) for x in (overall, ua, pa)])
    if name == "Level I change":
        # Published table 10, rounded in the source at different precisions.
        check(100*result[0]/total, [94.7579, 1.5975, 2.2041, 1.4405], atol=.000051)
        check(100*reference[-1]/total, .2815, atol=.000051)
        check(100*np.r_[overall[[0, -1]], ua[[0, -1]], pa[[0, -1]]],
              [96.2, .3, 39.5, 1.5, 47.4, 4.4], atol=.051)

    # Producer denominator includes all reference positives. Optimize
    # separately on the mapped and unmapped sides of the event.
    possible = np.column_stack([r & a, r | a])
    agree = np.column_stack([(m == r) & (m == a), (m == r) | (m == a)])
    lo, hi = w @ possible
    t = (w*m) @ possible
    f = (w*~m) @ possible
    check(take(lines, "range"), [lo, hi])
    check(take(lines, "overall_range"), w @ agree/total)
    check(take(lines, "user_range"), t/(w @ m))
    check(take(lines, "producer_range"), t/(t+f[::-1]))
    print("Label sensitivity, area km², UA and PA", (lo, hi), t/(w @ m), t/(t+f[::-1]))

    for option in [r, a]:
        def band(x, y, family=1):
            return interval(pop, sizes, hits(groups, x & y), hits(groups, x | y), family)

        bounds = band(r, option)
        check(take(lines, "interval"), bounds)
        correct = band(m & r, m & option, 3)
        false = band(m & ~r, m & ~option, 3)
        missed = band(~m & r, ~m & option, 3)
        check(take(lines, "user_interval"), correct/(correct+false[::-1]))
        check(take(lines, "producer_interval"), correct/(correct+missed[::-1]))
        print("95% area envelope", bounds)
    checks = np.stack([take(lines, "stratum") for _ in groups])
    count = hits(groups, r)
    rate = count/sizes
    variance = (AREA*pop)**2*(1-sizes/pop)*rate*(1-rate)/(sizes-1)
    check(checks, np.column_stack((pop, sizes, count, AREA*pop*rate, variance)))
    largest = variance.argmax()
    print(f"Zero hits in {(count == 0).sum()} strata, largest variance contribution "
          f"{largest+1} ({variance.max()/variance.sum():.2%}, {count[largest]}/{sizes[largest]})")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    lines, groups, population, mapped, ref, alt, audits = load(args)
    area, cov = joint(lines, groups, population, mapped == ref)
    oa = area/(AREA*population.sum())
    check(100*oa, [78.8, 79.0], atol=.051)
    check(100*np.sqrt(np.diag(cov[0]))/(AREA*population.sum()), [.8, .8], atol=.051)
    print("Level I primary agreement", oa)
    accounts(lines, groups, population, mapped, ref, alt, audits)
    for name, event in [("Level I change", lambda x: x[:, 0] != x[:, 1]),
                        ("Forest loss", lambda x: (x[:, 0] == 40) & (x[:, 1] != 40)),
                        ("Forest gain", lambda x: (x[:, 0] != 40) & (x[:, 1] == 40))]:
        check_event(lines, groups, population, mapped, ref, alt, name, event)
    if next(lines, None) is not None:
        raise ValueError("Unexpected C++ output")
    print("All checks passed.")


if __name__ == "__main__":
    main()
