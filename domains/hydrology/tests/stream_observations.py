"""Compare conditional DO trajectories with USGS observations in Connecticut.

NumPy and SciPy required. Set OPENBLAS_NUM_THREADS=1 for small dense solves.
No data download unless explicitly requested. See stream_metabolism.md.
"""
import argparse
from collections import Counter
import csv
from datetime import datetime, timedelta
from hashlib import sha256
from io import TextIOWrapper
from pathlib import Path
import subprocess
from zipfile import ZipFile

import numpy as np
from scipy.optimize import nnls
from scipy.special import ndtri

BASE = "https://www.sciencebase.gov/catalog/file/get/5eb2e11282cefae35a29d680?f=__disk__"
FILES = {
    "French": ("a9%2Fc4%2F1e%2Fa9c41ecb3b9bf7c2eeb901bb2e40af1f31dbf6a1",
               "acfdea990cd3ff9c6d28138491eef631cc2d8b240a8d54ff0f091a36d7b21b77"),
    "Norwalk": ("69%2F19%2F52%2F691952d74cccc0bb39266903d3342bdd7f6d4754",
                "fa0ab1ccbc7e2b0e99e4b9230eb73505028df098bdd8c83b5964db1808c789ca"),
    "Pequabuck": ("b2%2F0e%2F04%2Fb20e049255491eb3142711ee0b54e02ee751c94d",
                  "38862337adf94a3c9e28c0104109326ed48ecad4bfb5d844608ffd9f402838f6")
}


def archive(directory, name, download):
    key, checksum = FILES[name]
    path = directory / (name+".zip")
    if download and not path.exists():
        directory.mkdir(parents=True, exist_ok=True)
        data = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--max-time", "60",
                                        "--retry", "2", "--max-filesize", "4000000", BASE+key])
        if sha256(data).hexdigest() != checksum:
            raise ValueError(f"unexpected download for {name}")
        with path.open("xb") as output:
            output.write(data)
    if sha256(path.read_bytes()).hexdigest() != checksum:
        raise ValueError(f"archive has changed for {name}")
    return ZipFile(path)


def days(rows):
    groups = {}
    keys = ["DO.obs", "temp.water", "depth", "light"]
    for row in rows:
        groups.setdefault(row["date"], []).append(row)
    train, holdout = [], []
    excluded = Counter()
    for date, block in sorted(groups.items()):
        if len(block) != 96:
            excluded["partial"] += 1
            continue
        times = [datetime.fromisoformat(row["solar.time"]) for row in block]
        if times[0].hour != 4 or times[0].date().isoformat() != date:
            raise ValueError("unexpected solar day")
        if any(b-a != timedelta(minutes=15) for a, b in zip(times, times[1:])):
            excluded["irregular"] += 1
            continue
        if any(row[k] in ("", "NA") for row in block for k in keys):
            excluded["missing"] += 1
            continue
        day = np.array([[float(row[k]) for k in keys] for row in block])
        if not np.all(np.isfinite(day)) or np.any(day < 0):
            raise ValueError("invalid observation")
        (train if times[0].month < 8 else holdout).append(day)
    print("training, held out, omitted", len(train), len(holdout), dict(excluded))
    return np.stack(train), np.stack(holdout)


def joint(x, k600, process_sd):
    """Build mean and covariance of all 95 endpoints with no observation updates."""
    temp, depth, par = np.moveaxis((x[:, 1:, 1:] + x[:, :-1, 1:])/2, -1, 0)
    kelvin = temp+273.15
    sat = np.exp(-139.34411 + 157570.1/kelvin - 66423080/kelvin**2
                 + 1.2438e10/kelvin**3 - 8.621949e11/kelvin**4)
    sc = np.polyval([.00086842, -.10115, 4.8055, -124.34, 1745.1], temp)
    exchange = k600*np.sqrt(600/sc)
    if k600 > 0:
        scale = (1-np.exp(-exchange/96))/exchange
        var = process_sd**2 * (1-np.exp(-exchange/48))/(2*exchange)
    else:
        scale = np.full_like(temp, 1/96)
        var = np.full_like(temp, process_sd**2/96)
    # Propagator from each earlier time to each later time.
    cumulative = np.cumsum(exchange/96, axis=1)
    transfer = np.tril(np.exp(cumulative[:, None, :] - cumulative[:, :, None]))
    inputs = np.stack([scale*exchange*sat, scale*par/par.mean(axis=1, keepdims=True)/depth,
                       -scale/depth], axis=2)
    design = transfer @ inputs
    initial = np.exp(-cumulative)
    design[:, :, 0] += x[:, :1, 0]*initial
    covariance = (transfer*var[:, None, :]) @ transfer.transpose(0, 2, 1)
    covariance += .05**2*(initial[:, :, None]*initial[:, None, :] + np.eye(95))
    return design, covariance, sat


def regress(train, process_sd):
    values = []
    for step in range(61):
        k = step*.5
        design, covariance, _ = joint(train, k, process_sd)
        design[:, :, 0] = train[:, 1:, 0]-design[:, :, 0]
        L = np.linalg.cholesky(covariance)
        whitened = np.linalg.solve(L, design).reshape(-1, 3)
        beta, norm = nnls(whitened[:, 1:], whitened[:, 0])
        nll = .5*(norm**2 + len(whitened)*np.log(2*np.pi)) + np.log(np.diagonal(L, axis1=1, axis2=2)).sum()
        values.append([k, *beta, nll])
    return np.array(values), min(values, key=lambda y: y[3])


def reference(train, holdout, process_sd):
    values, result = regress(train, process_sd)
    k, gpp, resp, nll = result
    design, covariance, equilibrium = joint(holdout, k, process_sd)
    model = design @ [1., gpp, resp]
    observations = holdout[:, 1:, 0]
    candidates = [model, holdout[:, :1, 0], train[:, 1:, 0].mean(axis=0), equilibrium]
    rmses = [np.sqrt(np.mean((v-observations)**2)) for v in candidates]
    std = np.sqrt(np.diagonal(covariance, axis1=1, axis2=2))
    coverage = np.mean(abs(model-observations) <= ndtri(.95)*std)
    scores = [k, *rmses, (model-observations).mean(), coverage]
    print(f"process {process_sd}  K600, GPP, respiration, NLL", np.round(result, 5))
    print("RMSE (model, initial, clock, saturation), bias, coverage", np.round(scores[1:], 5))
    return values, np.array(scores)


def hours(x):
    # For a line on each quarter-hour interval, the fraction spent below 7
    # is the share of its vertical range below 7, including decreasing lines.
    a, b = x[:, :-1], x[:, 1:]
    fraction = np.divide(7-np.minimum(a, b), abs(a-b), where=a!=b, out=(a < 7).astype(float))
    return np.clip(fraction, 0, 1).sum(axis=1)*.25


def coverage(train, holdout):
    split = 3*len(train)//5
    calibration = train[split:]
    _, (k, p, r, _) = regress(train[:split], .7)

    def moments(records):
        design, covariance, _ = joint(records, k, .7)
        return design @ [1, p, r], np.sqrt(np.diagonal(covariance, axis1=1, axis2=2))

    model, scale = moments(calibration)
    score = np.max(abs(model-calibration[:, 1:, 0])/scale, axis=1)
    q = np.sort(score)[int(np.ceil(.9*(len(score)+1)))-1]
    model, scale = moments(holdout)
    truth = holdout[:, 1:, 0]
    covered = np.mean(np.all(abs(model-truth) <= q*scale, axis=1))
    actual = hours(truth)
    scores = [k, q, covered, 2*q*scale.mean(), actual.mean(),
              np.abs(actual-hours(model)).mean(), (hours(model-q*scale)-hours(model+q*scale)).mean()]
    print("K600, multiplier, joint coverage, width, hours below 7, MAE, hours width", np.round(scores, 5))
    return np.array(scores)


def check(train, holdout, executable):
    expected = [reference(train, holdout, process) for process in (.7, .35)]
    calibrated = coverage(train, holdout)
    if executable:
        rows = [str(group)+" "+" ".join(map(str, day.ravel()))
                for group, records in enumerate([train, holdout]) for day in records]
        text = subprocess.check_output([executable.resolve()], input="\n".join(rows)+"\n", text=True)
        lines = text.splitlines()
        if len(lines) != 62*len(expected)+1:
            raise ValueError("incomplete C++ output")
        for j, (grid, scores) in enumerate(expected):
            batch = lines[62*j:62*(j+1)]
            np.testing.assert_allclose(np.loadtxt(batch[:-1]), grid, atol=1e-8, rtol=1e-10)
            np.testing.assert_allclose(np.fromstring(batch[-1], sep=" "), scores, atol=1e-9, rtol=0)
        np.testing.assert_allclose(np.fromstring(lines[-1], sep=" "), calibrated, atol=1e-9, rtol=0)
        print("C++ profiles and held-out predictions confirmed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("executable", type=Path, nargs="?")
    parser.add_argument("--download", action="store_true", help="download missing USGS archives")
    args = parser.parse_args()
    for site in FILES:
        with archive(args.directory, site, args.download) as z:
            for member in sorted(name for name in z.namelist() if name.endswith("inputs.csv")):
                print(member)
                with TextIOWrapper(z.open(member), encoding="utf-8-sig") as data:
                    train, holdout = days(csv.DictReader(data))
                check(train, holdout, args.executable)


if __name__ == "__main__":
    main()
