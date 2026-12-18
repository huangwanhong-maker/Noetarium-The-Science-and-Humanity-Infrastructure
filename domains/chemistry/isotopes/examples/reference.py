"""Independent isotope checks, including two public data sources.

No network by default. With --public and --fetch, download NIST WebBook spectra and
the Walters aerosol nitrate dataset (Zenodo 17386838, CC BY 4.0). See ../README.md.
"""

import argparse
import csv
from decimal import Decimal as D, getcontext
from hashlib import sha256
from io import BytesIO, StringIO
import itertools
from math import factorial, prod
from pathlib import Path
import re
import subprocess
from zipfile import ZipFile

import numpy as np

getcontext().prec = 46


def allocations(total, size):
    if size == 1:
        yield (total,)
    else:
        for count in range(total + 1):
            for tail in allocations(total - count, size - 1):
                yield (count,) + tail


def configurations(total, atoms):
    """Full direct multinomial enumeration in decimal arithmetic."""
    for counts in allocations(total, len(atoms)):
        prob = D(factorial(total))/prod(factorial(k) for k in counts)
        mass = D(0)
        number = 0
        for k, (n, m, p) in zip(counts, atoms):
            prob *= D(p)**k
            mass += k*D(m)
            number += n*k
        yield number, mass, prob, counts


def caffeine(exe):
    # Selected NIST isotope masses and fractions, plus an explicit light proton.
    groups = [
        (8, [(12, "12", ".9893"), (13, "13.00335483507", ".0107")]),
        (10, [(1, "1.00782503223", ".999885"), (2, "2.01410177812", ".000115")]),
        (4, [(14, "14.00307400443", ".99636"), (15, "15.00010889888", ".00364")]),
        (2, [(16, "15.99491461957", ".99757"), (17, "16.99913175650", ".00038"),
             (18, "17.99915961286", ".00205")]),
        (1, [(1, "1.00782503223", "1")])]
    full = []
    bins = {}
    for combo in itertools.product(*(configurations(*g) for g in groups)):
        n, m, p, k = zip(*combo)
        number = sum(n)
        mass = sum(m) - D("0.0005485799090441")
        prob = prod(p)
        counts = sum(k, ())
        full.append((number, mass, prob, counts))
        bins.setdefault(number, []).append((mass, prob))
    full.sort(key=lambda row: -row[2])
    output = subprocess.check_output([exe, "--caffeine"], text=True)
    kept = []
    shifts = []
    for line in output.splitlines():
        kind, nominal, *fields = line.split()
        if kind == "fine":
            number, mass, prob, counts = full[len(kept)]
            if int(nominal) != number or tuple(map(int, fields[2:])) != counts:
                raise AssertionError("Wrong configuration or order")
            np.testing.assert_allclose(list(map(float, fields[:2])),
                                       [float(mass), float(prob)], rtol=2e-13, atol=0)
            kept.append(prob)
        elif kind == "nominal":
            shifts.append(int(nominal))
            peaks = bins[int(nominal)]
            p = sum(q for m, q in peaks)
            mean = sum(m*q for m, q in peaks)/p
            variance = sum(q*(m - mean)**2 for m, q in peaks)/p
            np.testing.assert_allclose(list(map(float, fields)),
                                       [float(mean), float(p), float(variance)], rtol=2e-11, atol=0)
        else:
            raise ValueError("Unknown output row")
    if not sum(kept[:-1]) < D(".999999999") <= sum(kept) or shifts != list(range(195, 203)):
        raise AssertionError("Wrong coverage or nominal support")
    print(f"Caffeine: {len(full)} independent configurations, {len(kept)} retained, "
          f"missing probability {1 - sum(kept):.6g}")


def cached(cache, name, url, digest, fetch):
    path = cache / name
    if path.is_file():
        raw = path.read_bytes()
    elif fetch:
        raw = subprocess.check_output(["curl", "--fail", "--silent", "--show-error",
                                       "--location", "--max-time", "60", "--retry", "2",
                                       "--proto", "=https", url])
    else:
        raise FileNotFoundError(f"Missing {path}. Add --fetch to download public measurements.")
    if sha256(raw).hexdigest() != digest:
        raise ValueError(f"SHA-256 mismatch for {name}. Check the source before proceeding.")
    if not path.is_file():
        cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
    return raw


def noble_gases(exe, cache, fetch):
    # Normalized single-charge windows only. The WebBook values are relative intensities.
    records = {
        36: ("C7439909", "817eee894bb99fe8775d61cb824d0fa45fbbad4afcdd6c97cb02ac870be522c2",
             {78: .00355, 80: .02286, 82: .11593, 83: .115, 84: .56987, 86: .17279}),
        54: ("C7440633", "acb75ef64c1abae78dc9fce6124ce8fb0975d9ef2e158dc3558018b7bfbcb849",
             {124: .000952, 126: .000890, 128: .019102, 129: .264006, 130: .040710,
              131: .212324, 132: .269086, 134: .104357, 136: .088573})}
    stream = StringIO()
    expected = []
    for z, (cas, digest, abundances) in records.items():
        url = f"https://webbook.nist.gov/cgi/cbook.cgi?JCAMP={cas}&Index=0&Type=Mass"
        text = cached(cache, cas + ".jdx", url, digest, fetch).decode("ascii")
        lines = text.split("##PEAK TABLE=(XY..XY)")[1].split("##END=")[0]
        all_peaks = dict((int(x), float(y)) for x, y in re.findall(r"(\d+),(\d+)", lines))
        selected = {x: y for x, y in all_peaks.items() if x >= min(abundances)}
        if selected.keys() != abundances.keys():
            raise AssertionError("Unexpected nominal support in the single-charge window")
        masses = np.array(list(abundances))
        values = np.array([selected[n] for n in masses])
        for n, y in zip(masses, values):
            print(z, n, y, file=stream)
        residual = values/values.sum() - np.array(list(abundances.values()))
        expected.append([z, .5*np.linalg.norm(residual, 1), residual @ masses])
    text = subprocess.check_output([exe, "--noble"], text=True, input=stream.getvalue())
    np.testing.assert_allclose(np.loadtxt(StringIO(text)), expected, rtol=1e-11, atol=3e-14)
    for z, distance, shift in expected:
        print(f"Z={z}: total variation {distance:.7f}, mean nominal shift {shift:+.7f}")


def paired(exe, cache, fetch):
    raw = cached(cache, "Data.zip", "https://zenodo.org/records/17386838/files/Data.zip",
                 "40bd9f1d6cfc695f2646dcb191c5c63e5af327732aedbd9a8b605e88af4e2be7", fetch)
    with ZipFile(BytesIO(raw)) as archive:
        def read(path):
            return list(csv.DictReader(StringIO(archive.read(path).decode("utf-8-sig"))))
        pairs = read("Data/Fig5/aerosol_data.csv")
        oxygen = read("Data/Fig6/aerosol_esiorbitrap.csv")
    stream = StringIO()
    expected = []
    series = {}
    keys = ("d15N", "d18O", "D17O")
    for key in keys:
        labels = [key + "_" + k for k in ("Bacteria", "Orbitrap", "Bacteria_SD", "Orbitrap_SD")]
        data = np.array([[float(r[k]) for k in labels] for r in pairs if all(r[k] != "NA" for k in labels)])
        series[key] = data
        print(len(data), file=stream)
        np.savetxt(stream, data)
        x, y, sx, sy = data.T
        # Errors are constant within each pair of methods. Use a total least squares
        # SVD of centered observations in separately standardized coordinates.
        if np.ptp(sx) != 0 or np.ptp(sy) != 0:
            raise ValueError("The SVD reference assumes equal uncertainty across rows")
        z = np.column_stack(((x - x.mean())/sx, (y - y.mean())/sy))
        _, singular, vt = np.linalg.svd(z, full_matrices=False)
        b = (vt[0, 1]*sy[0])/(vt[0, 0]*sx[0])
        a = y.mean() - b*x.mean()
        true_x = x.mean() + sx*(z @ vt[0])*vt[0, 0]
        # Full 2n by (n+2) Jacobian including latent true sample ratios.
        zero = np.zeros_like(x)
        eye = np.eye(len(x))
        J = np.vstack((np.column_stack((zero, zero, eye))/sx[:, None],
                       np.column_stack((np.ones_like(y), true_x, b*eye))/sy[:, None]))
        cov = np.linalg.inv(J.T @ J)
        expected.append([len(x), (y - x).mean(), a, b, cov[0, 0], cov[1, 1],
                         cov[0, 1], singular[-1]**2/(len(x) - 2)])
    for row in oxygen:
        print(row["d17O"], row["d18O"], file=stream)
    output = subprocess.check_output([exe, "--pairs"], input=stream.getvalue(), text=True)
    results = output.splitlines()
    fit = np.loadtxt(results[:3])
    np.testing.assert_allclose(fit, expected, rtol=3e-9, atol=3e-10)
    for key, (n, bias, a, b, va, vb, cov, red) in zip(keys, expected):
        print(f"{key}  n={n}  mean difference {bias:+.5f}  intercept {a:+.5f}  "
              f"slope {b:.6f}  nominal slope SE {np.sqrt(vb):.5f}  reduced chi2 {red:.5f}")
    discrepancy = np.abs(np.array(results[3:], float) - np.array([row["D17O"] for row in oxygen], float))
    # Each reported delta and the derived anomaly has been rounded to one decimal place.
    if len(discrepancy) != 24 or discrepancy.max() > .05*(2 + .52) + 1e-12:
        raise AssertionError("Oxygen anomaly outside the rounding tolerance")
    print(f"24 oxygen anomalies, maximum discrepancy {discrepancy.max():.4f} per mil")
    return series, dict(zip(keys, fit))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--public", type=Path, help="Directory of measured data to check")
    parser.add_argument("--fetch", action="store_true", help="Download missing public data with curl")
    args = parser.parse_args()
    if args.fetch and args.public is None:
        parser.error("--fetch requires --public DIR")
    binary = str(args.executable.resolve())
    caffeine(binary)
    if args.public is not None:
        noble_gases(binary, args.public, args.fetch)
        paired(binary, args.public, args.fetch)
