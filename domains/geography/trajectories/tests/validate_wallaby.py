"""Wallaby Creek fixed MODIS subset and an independent posterior calculation.

Online only on a cache miss. Run with the compiled check executable.
Inputs and any exported tables belong in the ignored build tree.
"""

import argparse
import csv
import datetime as dt
import hashlib
import io
import json
from pathlib import Path
import shutil
import subprocess
from urllib.request import urlopen

import numpy as np
from scipy import special, stats

SITE = "https://modis.ornl.gov/rst/api/v1/MOD13Q1/au_victoria_wallaby_creek_2/subset"
BANDS = ["NDVI", "EVI", "VI_Quality", "pixel_reliability", "composite_day_of_the_year"]
EPOCH = dt.date(1970, 1, 1)
YEAR = 365.2425


def get(cache, band):
    path = cache / f"site-{band}.json"
    if not path.exists():
        url = f"{SITE}?band=250m_16_days_{band}&startDate=A2001001&endDate=A2025353"
        curl = shutil.which("curl")
        if curl:
            data = subprocess.check_output(
                [curl, "-fsSL", "--connect-timeout", "15", "--max-time", "90", "--retry", "2", url])
        else:
            with urlopen(url, timeout=90) as source:
                data = source.read()
        json.loads(data)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return json.loads(path.read_bytes())


def observations(cache):
    # Select the centre cell of the same 33 by 33 fixed-site grid for all bands.
    tables = {}
    grid = None
    for band in BANDS:
        raw = get(cache, band)
        geom = tuple(raw[k] for k in ["nrows", "ncols", "xllcorner", "yllcorner", "cellsize", "latitude", "longitude"])
        if geom[:2] != (33, 33) or (grid is not None and geom != grid):
            raise ValueError("unexpected or inconsistent site geometry")
        grid = geom
        if band in ("NDVI", "EVI") and float(raw["scale"]) != .0001:
            raise ValueError("unexpected VI scaling")
        rows = {}
        for row in raw["subset"]:
            start = dt.date.fromisoformat(row["calendar_date"])
            if (start in rows or row["band"] != "250m_16_days_"+band
                    or row["tile"] != "h29v12" or len(row["data"]) != 1089):
                raise ValueError("invalid band date, tile or shape")
            value = row["data"][544]
            if value != int(value):
                raise ValueError("expected raw integer values")
            rows[start] = int(value)
        tables[band] = rows
    schedule = {dt.date(year, 1, 1)+dt.timedelta(days=offset)
                for year in range(2001, 2026) for offset in range(0, 365, 16)}
    if any(rows.keys() != schedule for rows in tables.values()):
        raise ValueError("fixed-site coverage differs from the requested schedule")
    retained = {}
    filtered = repeated = 0
    for start in sorted(schedule):
        ndvi, evi, qa, reliability, ordinal = (tables[band][start] for band in BANDS)
        if (reliability != 0 or (qa & 3) != 0 or ((qa >> 11) & 7) != 1
                or qa & 0xC500 or ((qa >> 6) & 3) == 3
                or min(ndvi, evi) < -2000 or max(ndvi, evi) > 10000):
            filtered += 1
            continue
        # December composites may select an observation from early January.
        year = start.year+int(ordinal < start.timetuple().tm_yday)
        date = dt.date(year, 1, 1)+dt.timedelta(days=ordinal-1)
        if date.year != year or not 0 <= (date-start).days < 16:
            raise ValueError("selection day falls outside its composite")
        if date in retained:
            if retained[date] != (ndvi, evi, qa):
                raise ValueError("conflicting observations for duplicate selection dates")
            repeated += 1
        retained[date] = ndvi, evi, qa
    days = sorted(retained)
    data = "".join(f"{day} {retained[day]}\n" for day in days)
    print("Grid", grid, "retained SHA256", hashlib.sha256(data.encode()).hexdigest())
    print(len(schedule), "composites", filtered, "screened", repeated, "duplicates", len(days), "retained")
    tick = np.array([(day-EPOCH).days for day in days])
    vi = np.array([retained[day][:2] for day in days])*.0001
    print("Longest retained gap", np.diff(tick).max(), "days")
    return tick, vi


def date(day):
    return EPOCH + dt.timedelta(days=int(day))


def evaluate(executable, t, y, split, prior, breaks, h, hazard):
    text = io.StringIO()
    print(split, len(t), breaks, h, 20, 365, 8, hazard, *prior, file=text)
    np.savetxt(text, np.column_stack([t, y]), fmt=["%d", "%.17g"])
    result = subprocess.run([executable.resolve(), "--series"], input=text.getvalue(), text=True,
                            stdout=subprocess.PIPE, check=True)
    rows = [np.fromstring(line, sep=" ") for line in result.stdout.splitlines()]
    count = int(rows[0][2])
    pieces = np.array(rows[4:5+count])
    timing = rows[5+count:5+2*count]
    score = rows[5+2*count]
    smooth = np.array(rows[6+2*count:6+2*count+split])
    test = np.array(rows[6+2*count+split:])
    print("Harmonics, hazard, cap", h, hazard, breaks)
    print("Evidence, MAP mass, MAP breaks", rows[0], "count probabilities", rows[2])
    for i, (a, b, *values) in enumerate(pieces):
        print(date(t[int(a)]), date(t[int(b)-1]), "intercept and annual slope", np.asarray(values[3:5]))
        if i < count:
            q = timing[i]
            print("Break bracket", date(q[0]), date(q[1]), "mass", q[2], "gap probability", rows[3][int(b)-1])
    print("Held-out RMSE, MAE, mean log density, covered", score)
    return rows[:4], pieces, timing, score, smooth, test


def design(t, first, h):
    phi = 2*np.pi*t/YEAR
    cols = [np.ones(len(t)), (t-first)/YEAR]
    for k in range(1, h+1):
        cols.extend([np.cos(k*phi), np.sin(k*phi)])
    return np.column_stack(cols)


def regressions(t, y, prior, h):
    # Independent batch normal equations and determinants. Conjugate
    # likelihood is calculated for every admissible observation interval.
    level, noise, lsd, tsd, ssd, a = prior
    b = (a-1)*noise**2
    precision = np.diag(1/np.array([lsd, tsd]+[ssd]*(2*h))**2)
    p = len(precision)
    n = len(t)
    dates = np.array([date(k).month for k in t])
    evidence = np.full((n+1, n+1), -np.inf)
    beta = np.zeros((n+1, n+1, p))
    cov = np.zeros((n+1, n+1, p, p))
    scale = np.zeros_like(evidence)
    for i in range(n):
        months = np.cumsum(dates[i:, None] == np.arange(1, 13), axis=0)
        count = np.arange(1, n-i+1)
        ok = (count >= 20) & (t[i:]-t[i] >= 365) & ((months > 0).sum(axis=1) >= 8)
        if not np.any(ok):
            continue
        j = i+count[ok]
        x = design(t[i:], t[i], h)
        z = y[i:]-level
        v = precision + np.cumsum(x[:, :, None]*x[:, None, :], axis=0)[ok]
        rhs = np.cumsum(z[:, None]*x, axis=0)[ok]
        inv = np.linalg.inv(v)
        coefficients = np.einsum("mij,mj->mi", inv, rhs)
        rate = b + .5*(np.cumsum(z*z)[ok]-(coefficients*rhs).sum(axis=1))
        shape = a+.5*count[ok]
        evidence[i, j] = (-.5*count[ok]*np.log(2*np.pi)
                          +.5*(np.linalg.slogdet(precision)[1]-np.linalg.slogdet(v)[1])
                          +a*np.log(b)-shape*np.log(rate)+special.gammaln(shape)-special.gammaln(a))
        coefficients[:, 0] += level
        beta[i, j] = coefficients
        cov[i, j] = inv
        scale[i, j] = rate
    return evidence, beta, cov, scale


def validate(t, y, split, prior, breaks, h, hazard, actual):
    summary, pieces, timing, score, smooth, test = actual
    n = split
    a = prior[-1]
    ell, beta, inv, b = regressions(t[:n], y[:n], prior, h)
    # Use ordinary powers of a rescaled transition matrix. Every path to
    # n covers n observations, so the exponential shift cancels.
    odds = np.r_[1., np.expm1(hazard*np.diff(t[:n])/YEAR), 1.]
    weights = np.isfinite(ell)*odds[:, None]
    anchor = ell[0, n]/n
    length = np.arange(n+1)[None, :]-np.arange(n+1)[:, None]
    table = np.exp(ell-anchor*length)*weights
    start = np.eye(1, n+1)[0]
    end = start[::-1]
    f, r, empty = [start], [end], [start]
    for _ in range(breaks+1):
        f.append(f[-1] @ table)
        r.append(table @ r[-1])
        empty.append(empty[-1] @ weights)
    f, r = np.asarray(f), np.asarray(r)
    partition = f[1:, -1].sum()
    prior_count = np.array(empty)[1:, -1]
    np.testing.assert_allclose(summary[0][0], np.log(partition/prior_count.sum())+n*anchor, atol=1e-7, rtol=0.)
    np.testing.assert_allclose(summary[1], prior_count/prior_count.sum(), atol=1e-10)
    np.testing.assert_allclose(summary[2], f[1:, -1]/partition, atol=1e-9)
    # Interior boundaries between nonempty prefix and suffix paths.
    gap = np.einsum("it,ij,jt->t", f[1:], np.fliplr(np.triu(np.ones((breaks+1, breaks+1)), 1)),
                    r[1:])[1:n]/partition
    np.testing.assert_allclose(summary[3], gap, atol=1e-9)
    map_log = 0.
    for k, piece in enumerate(pieces):
        i, j = map(int, piece[:2])
        np.testing.assert_allclose(piece[2:], np.r_[ell[i, j], a+.5*(j-i), b[i, j], beta[i, j]], atol=1e-8)
        map_log += ell[i, j]+np.log(odds[i])
        if k:
            w = f[k, 1:n]*r[len(pieces)-k, 1:n]/f[len(pieces), n]
            np.testing.assert_allclose(timing[k-1][3:], w, atol=1e-9)
    np.testing.assert_allclose(summary[0][1], np.exp(map_log-n*anchor)/partition, atol=1e-9)
    # Independent direct evaluation of each retained-date posterior.
    pairs = np.add.outer(np.arange(breaks+1), np.arange(breaks+1)) <= breaks
    normalized = np.sqrt(partition)
    mass = table*((f[:-1]/normalized).T @ pairs @ (r[:-1]/normalized))
    np.testing.assert_allclose(mass.sum(), 1+gap.sum(), atol=1e-9)
    left, right = np.nonzero(mass > 1e-16)
    reference = []
    for k in range(n):
        covered = (left <= k) & (k < right)
        i, j = left[covered], right[covered]
        w = mass[i, j]
        x = design(np.full(len(i), t[k]), t[:n][i], h)
        mu = (x*beta[i, j]).sum(axis=1)
        trend = beta[i, j, 1]
        noise = b[i, j]/(a+.5*(j-i)-1)
        var = np.einsum("ni,nij,nj->n", x, inv[i, j], x)*noise
        reference.append([w@mu, np.sqrt(w@(var+(mu-w@mu)**2)), w@(mu-(x[:, 2:]*beta[i, j, 2:]).sum(axis=1)),
                          w@trend, np.sqrt(w@(inv[i, j, 1, 1]*noise+(trend-w@trend)**2))])
    np.testing.assert_allclose(smooth, reference, atol=1e-8, rtol=1e-8)
    # Terminal segment posterior mixture and predictive scores.
    i = np.nonzero(mass[:, n] > 0)[0]
    w = mass[i, n]
    df = 2*a+n-i
    reference = []
    for day, value in zip(t[n:], y[n:], strict=True):
        x = design(np.full(len(i), day), t[i], h)
        mu = (x*beta[i, n]).sum(axis=1)
        scale = np.sqrt((1+np.einsum("ni,nij,nj->n", x, inv[i, n], x))*2*b[i, n]/df)
        sd = np.sqrt(w@(scale**2*df/(df-2)+(mu-w@mu)**2))
        reference.append([w@mu, sd, w@stats.t.cdf(value, df, mu, scale), np.log(w@stats.t.pdf(value, df, mu, scale))])
    ref = np.asarray(reference)
    np.testing.assert_allclose(test, ref, atol=1e-8, rtol=1e-8)
    error = ref[:, 0]-y[n:]
    expected = [np.mean(error**2)**.5, np.mean(abs(error)), ref[:, 3].mean(),
                np.sum((ref[:, 2] >= .05) & (ref[:, 2] <= .95))]
    np.testing.assert_allclose(score, expected, atol=1e-8)
    print("All segment, posterior, smoothing and forecast checks passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--output", type=Path, help="optional NDVI trajectory CSV")
    args = parser.parse_args()
    t, indices = observations(args.cache)
    split = int(np.sum(t < (dt.date(2021, 1, 1)-EPOCH).days))
    print(split, "training,", len(t)-split, "held out")
    for k, level in enumerate([.8, .35]):
        prior = (level, .04, 5, 2, 1, 3)
        y = indices[:, k]
        print(["NDVI", "EVI"][k])
        run = evaluate(args.executable, t, y, split, prior, 6, 2, .15)
        validate(t, y, split, prior, 6, 2, .15, run)
        if k == 0:
            for cap, h, rate in [(0, 2, .15), (6, 0, .15), (6, 2, .03)]:
                evaluate(args.executable, t, y, split, prior, cap, h, rate)
            if args.output:
                args.output.parent.mkdir(parents=True, exist_ok=True)
                summary, _, _, _, smooth, test = run
                with args.output.open("w", newline="") as file:
                    writer = csv.writer(file)
                    writer.writerow(["date", "NDVI", "series", "mean", "sd", "level", "slope", "slope_sd", "break_before"])
                    for i, day in enumerate(t):
                        if i < split:
                            writer.writerow([date(day), y[i], "smoothed", *smooth[i], summary[3][i-1] if i else ""])
                        else:
                            writer.writerow([date(day), y[i], "held_out", *test[i-split, :2], "", "", "", ""])


if __name__ == "__main__":
    main()
