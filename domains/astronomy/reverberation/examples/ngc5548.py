"""Season-by-season validation of continuum and H-beta echoes in NGC 5548."""
import argparse
from hashlib import sha256
from io import BytesIO, StringIO
from pathlib import Path
import subprocess

import numpy as np
from scipy.linalg import cholesky, solve_triangular
from scipy.special import logsumexp


BASE = ("https://raw.githubusercontent.com/svdataman/sour/"
        "e70f037463364c25e42eda33b7a23b35cfc9455b/inst/extdata/")
SHA256 = {
    "c5100.txt": "362f7065d628a7e2fe7e6811367707e643eaff0ba6604a6d4e2832b715269e49",
    "hbeta.txt": "f1f1fd3f54f6d6a34b83c5e057cc18ee52b7653a53cdc5a5c16de2aa01ae3eec",
}
LAGS = np.arange(3., 40., 2.)
EXTENDED = np.arange(3., 76., 2.)


def load(folder, fetch=False):
    curves = []
    for name, digest in SHA256.items():
        target = folder / name
        if target.exists():
            raw = target.read_bytes()
        elif fetch:
            raw = subprocess.check_output(["curl", "-fsSL", "--retry", "2", BASE + name])
        else:
            raise FileNotFoundError(f"{target} missing, use --fetch to populate the cache")
        if sha256(raw).hexdigest() != digest:
            raise ValueError(f"hash mismatch for {target}")
        if not target.exists():
            folder.mkdir(parents=True, exist_ok=True)
            target.write_bytes(raw)
        curve = np.loadtxt(BytesIO(raw))
        if not np.isfinite(curve).all() or not np.all(np.diff(curve[:, 0]) > 0) or np.min(curve[:, 2]) <= 0:
            raise ValueError("invalid time, flux or uncertainty")
        curves.append(curve)
    continuum, line = curves
    # One isolated continuum datum comes 90 days after the last H-beta point.
    gaps = np.flatnonzero(np.diff(line[:, 0]) > 34) + 1
    if (len(continuum), len(line), len(gaps)) != (1548, 1248, 12):
        raise ValueError("unexpected archive size or cadence")
    partitions = np.searchsorted(continuum[:, 0], line[gaps, 0])
    return list(zip(np.split(continuum[:-1], partitions), np.split(line, gaps)))


def run(binary, seasons):
    stream = StringIO()
    for cont, line in seasons:
        print(len(cont), len(line), file=stream)
        np.savetxt(stream, np.vstack((cont, line)), fmt="%.17g")
    response = subprocess.check_output([binary], input=stream.getvalue(), text=True)
    rows = {}
    for record in response.splitlines():
        metric, season, model, *values = record.split()
        key = metric, int(season), int(model)
        if key in rows:
            raise ValueError("duplicate echo record")
        rows[key] = np.array(values, dtype=float)
    return rows


def design(cont, line, variant):
    """Covariance components from the second primitive of the OU kernel."""
    x, y = cont[:, 0], line[:, 0]
    width = 6 if variant >= 2 else 0
    times, _, noise = np.vstack((cont, line)).T
    covariance = np.diag(noise**2)
    if variant == 3:
        covariance = .5 * (covariance + (times[:, None] == times) * np.outer(noise, noise))
    u = np.s_[:len(x)]
    v = np.s_[len(x):]
    a = np.subtract.outer(x, x)
    b = np.subtract.outer(y, y)
    tau = 90.
    covariance[u, u] += 1.4**2 * np.exp(-abs(a)/tau)

    def primitive(z):
        return tau * np.sign(z) * -np.expm1(-abs(z)/tau)

    def second(z):
        return tau**2 * (abs(z)/tau + np.expm1(-abs(z)/tau))

    line_corr = ((second(b+width) + second(b-width) - 2*second(b)) / width**2
                 if width else np.exp(-abs(b)/tau))
    covariance[v, v] += (.65*1.4)**2 * line_corr
    calibration = covariance[u, v].copy()
    for lag in (EXTENDED if variant == 4 else LAGS if variant else [0]):
        d = np.subtract.outer(x, y) + lag
        cross = ((primitive(d+width/2) - primitive(d-width/2)) / width
                 if width else np.exp(-abs(d)/tau))
        covariance[u, v] = calibration + .65 * 1.4**2 * cross
        covariance[v, u] = covariance[u, v].T
        yield covariance


def reference(cont, line, variant):
    # Difference every flux against the first sample of its own band.
    # Keep two anchor readings out of the contrast block. The lower Cholesky
    # triangle of the full block contains the test conditional factor.
    n = len(cont) + 3*len(line)//4 - 2
    z = np.vstack((cont, line))[:, 1]
    i = np.delete(np.arange(len(z)), [0, len(cont)])
    j = np.where(i < len(cont), 0, len(cont))
    contrasts = z[i] - z[j]
    ll, fitted, cov = [], [], []
    for k in design(cont, line, variant):
        r = k[i] - k[j]
        lower = cholesky(r[:, i] - r[:, j], lower=True)
        whitened = solve_triangular(lower, contrasts, lower=True)
        terms = -.5*(np.log(2*np.pi)+whitened**2) - np.log(lower.diagonal())
        ll.append([terms[:n].sum(), terms.sum()])
        fitted.append(z[j[n:]] + lower[n:, :n] @ whitened[:n])
        cov.append(lower[n:, n:] @ lower[n:, n:].T)
    joint = np.asarray(ll)
    norm = logsumexp(joint, axis=0)
    before, after = np.exp(joint-norm).T
    evidence = norm - np.log(len(joint))
    prediction = before @ fitted
    residual = fitted - prediction
    total = np.einsum("i,ijk->jk", before, cov) + (before*residual.T) @ residual
    return dict(before=before, after=after, prediction=prediction,
                covariance=total.ravel(), density=np.array([evidence[0], np.diff(evidence)[0], evidence[1]]))


def validate(rows, seasons):
    count = 0
    worst = 0.
    if len(rows) != 13*5*5:
        raise ValueError("unexpected number of model outputs")
    for season, (cont, line) in enumerate(seasons, 1):
        for model in range(5):
            for label, ref in reference(cont, line, model).items():
                result = rows[label, season, model]
                if result.shape != ref.shape or not np.isfinite(result).all():
                    raise ValueError("shape or finite check failed")
                np.testing.assert_allclose(result, ref, rtol=2e-9, atol=5e-9, equal_nan=False)
                count += result.size
                worst = max(worst, abs(result-ref).max())
    print(f"independent contrast calculation passed for {count} values, largest error {worst:.3g}")


def summary(rows, seasons):
    total = np.zeros((5, 3))
    print("season   n   mean days   updated days   extended mean   RMSE   gain vs prompt (nats)")
    for k, (_, line) in enumerate(seasons, 1):
        hold = line[3*len(line)//4:, 1]
        for model in range(5):
            error = hold-rows["prediction", k, model]
            total[model] += error @ error, rows["density", k, model][1], len(error)
        print(f"{k:6d} {len(hold):3d} {rows['before', k, 2]@LAGS:11.2f} {rows['after', k, 2]@LAGS:14.2f}"
              f" {rows['before', k, 4]@EXTENDED:15.2f}"
              f" {np.mean((hold-rows['prediction', k, 2])**2)**.5:6.3f}"
              f" {rows['density', k, 2][1]-rows['density', k, 0][1]:10.2f}")
    for name, (sq, score, count) in zip(("prompt", "point", "box", "shared", "extended"), total):
        print(f"{name:6s}  n {int(count)}  pooled RMSE {(sq/count)**.5:.5f}  joint score {score:.4f}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    seasons = load(args.cache, args.fetch)
    rows = run(args.binary.resolve(), seasons)
    validate(rows, seasons)
    summary(rows, seasons)
