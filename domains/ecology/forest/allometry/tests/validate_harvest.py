"""Opt-in comparison with independent NumPy/SciPy calculations on harvest data.

The direct measurements and site names come from Chave et al. (2014),
doi:10.1111/gcb.12629. Cache the original bytes only at the caller's path.
"""
import argparse
import csv
import hashlib
from math import ceil
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import minimize_scalar


URL = ("https://jeromechave.github.io/pantropical_allometry/"
       "Chave_GCB_Direct_Harvest_Data.csv")
SHA = "a6b7a1de274bd5aa13ae536b1dcba0c77cabea3df2d08f49ad1b7e955b4d36bf"


def observations(cache):
    cache.mkdir(exist_ok=True, parents=True)
    file = cache / "chave.csv"
    if file.exists():
        raw = file.read_bytes()
    else:
        raw = subprocess.check_output(["curl", "--fail", "--silent", "--show-error",
                                       "--location", "--proto", "=https", "--retry", "2",
                                       "--connect-timeout", "10", "--max-time", "60", URL])
    if hashlib.sha256(raw).hexdigest() != SHA:
        raise ValueError("Harvest checksum mismatch. Review the source and cache.")
    if not file.exists():
        file.write_bytes(raw)

    header, *rows = csv.reader(raw.decode("ascii").splitlines())
    names = sorted({r[0] for r in rows}, key=lambda s: hashlib.sha256(s.encode()).digest())
    if len(rows) != 4004 or len(names) != 58 or header != [
            "Site", "DBH(cm)", "Total.height(m)", "Dry.total.AGB(kg)", "Wood.specific.gravity"]:
        raise ValueError("Unexpected records")
    records = []
    sites = [[] for _ in names]
    for name, d, h, kg, rho in rows:
        i = names.index(name)
        group = int(i >= 33) + int(i >= 48)
        records.append(f"{group} {i} {d} {h} {rho} {kg}")
        sites[i].append([d, h, rho, kg])
    samples = [np.array(site, dtype=float) for site in sites]
    counts = [sum(map(len, section)) for section in (samples[:33], samples[33:48], samples[48:])]
    print("Training, calibration and evaluation trees", counts)
    return names, samples, "\n".join([str(len(rows))] + records) + "\n"


def features(eq, raw):
    d, h, rho, kg = raw.T
    variables = ([d], [d, rho], [rho * d**2 * h], [d, h, rho])[eq]
    return np.column_stack([np.ones(len(kg)), np.log(np.column_stack([*variables, kg]))])


def reml(features_by_site):
    """Profile out residual variance using centered sufficient statistics."""
    means = np.array([x.mean(axis=0) for x in features_by_site])
    counts = np.array([len(x) for x in features_by_site])
    centered = np.vstack([x - m for x, m in zip(features_by_site, means)])
    within = centered.T @ centered
    df = len(centered) - (means.shape[1] - 1)

    def profile(log_ratio, estimate=False):
        ratio = np.exp(log_ratio)
        weight = counts / (1 + ratio * counts)
        gram = within + (means.T * weight) @ means
        a, b = gram[:-1, :-1], gram[:-1, -1]
        beta = np.linalg.solve(a, b)
        residual = (gram[-1, -1] - b @ beta) / df
        if estimate:
            return beta, residual * np.linalg.inv(a), residual, residual * ratio
        return (df * np.log(residual) + np.log1p(ratio * counts).sum()
                + np.linalg.slogdet(a)[1])

    optimum = minimize_scalar(profile, method="bounded", bounds=(-15, 8),
                              options={"xatol": 1e-7})
    if not optimum.success or not -14 < optimum.x < 7:
        raise ValueError("Unexpected variance ratio")
    return profile(optimum.x, estimate=True)


def forecast(fit, matrix, kg):
    """Use dense log-covariance matrices over a held-out site's trees."""
    beta, covariance, tree, site = fit
    x = matrix[:, :-1]
    fixed = x @ covariance @ x.T
    log_cov = fixed + site + tree * np.eye(len(x))
    mean = np.exp(x @ beta + 0.5 * log_cov.diagonal())
    var = np.expm1(log_cov) * np.outer(mean, mean)
    coeff = mean @ np.expm1(fixed) @ mean
    group = (mean @ np.exp(fixed) @ mean) * np.expm1(site)
    individual = var.sum() - coeff - group
    score = abs(mean.sum() - kg.sum()) / np.sqrt(var.sum())
    return np.array([len(kg), kg.sum(), mean.sum(), coeff, group, individual,
                     var.trace(), np.sum((mean - kg)**2), score])


def metrics(summary, outside):
    n, kg, pred, *_, squared_error, score = summary.T
    return [n.sum(), outside, np.sqrt(squared_error.sum() / n.sum()),
            pred.sum() / kg.sum() - 1, np.median(abs(pred / kg - 1))]


def outside_count(eq, training, target):
    columns = ([0], [0, 2], [0, 1, 2], [0, 1, 2])[eq]
    src = np.vstack(training)[:, columns]
    x = target[:, columns]
    return np.any((x < src.min(axis=0)) | (x > src.max(axis=0)), axis=1).sum()


def compare(eq, names, raw, lines):
    def read(key):
        line = next(lines).split()
        if line[0] != key:
            raise ValueError(f"Expected {key}, received {line[0]}")
        return np.array(line[1:], dtype=float)

    def check(got, want):
        np.testing.assert_allclose(got, want, rtol=2e-5, atol=2e-8, equal_nan=False)

    z = [features(eq, x) for x in raw]
    fit = reml(z[:33])
    trial = np.array([forecast(fit, m, x[:, -1]) for m, x in zip(z[33:], raw[33:])])
    factor = np.sort(trial[:15, -1])[ceil(16 * .9) - 1]
    check(read("model"), [eq, fit[2], fit[3], factor])
    check(read("beta"), fit[0])
    check(read("cov"), fit[1].ravel())
    hold = trial[15:]
    test = metrics(hold, outside_count(eq, raw[:33], np.vstack(raw[48:])))
    check(read("error"), test)

    held = []
    outside = 0
    for i, x in enumerate(raw):
        fit_i = reml(z[:i] + z[i+1:])
        held.append(forecast(fit_i, z[i], x[:, -1]))
        outside += outside_count(eq, raw[:i] + raw[i+1:], x)
    loo = metrics(np.array(held), outside)
    check(read("loo"), loo)
    for i, row in enumerate(held):
        check(read("held"), [i, row[2], row[7], row[3:6].sum(), row[6]])

    sd = np.sqrt(hold[:, 3:6].sum(axis=1))
    for i, (row, width) in enumerate(zip(hold, factor * sd)):
        check(read("site"), [48+i, *row[:7], max(0, row[2] - width), row[2] + width])
    misses = [names[48+i] for i, row in enumerate(hold) if row[-1] > factor]
    ratio = np.median(sd / np.sqrt(hold[:, 6]))
    print(f"Equation {eq}  q={factor:.5f}  median SD ratio={ratio:.3f}  outside band={misses}")
    for label, values in (("test", test), ("all sites", loo)):
        n, outside, rmse, bias, site_error = values
        print(f"  {label:9}  n={n:.0f}  outside={outside}  RMSE={rmse:.2f} kg  "
              f"bias={bias:+.2%}  median absolute site error={site_error:.2%}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--cache", type=Path, required=True)
    args = parser.parse_args()
    names, raw, records = observations(args.cache)
    result = subprocess.run([args.binary.resolve(), "--harvest"], input=records,
                            check=True, stdout=subprocess.PIPE, text=True)
    lines = iter(result.stdout.splitlines())
    for eq in range(4):
        compare(eq, names, raw, lines)
    if next(lines, None) is not None:
        raise ValueError("Unexpected output")
    print("Verified four calibrations, 40 test bands and 232 whole-site holdouts.")


if __name__ == "__main__":
    main()
