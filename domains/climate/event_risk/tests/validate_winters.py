"""Central England cold winters with lagged HadCRUT5 and winter NAO.

Reproduce strictly defined seasonal events, run the C++ executable, and
compare with direct SciPy differentiation and geometric support checks.
Keep all downloaded files and derived outputs under the ignored build tree.
"""

import argparse
import datetime as dt
from decimal import Decimal
import hashlib
import io
from pathlib import Path
import subprocess
from urllib.request import urlopen

import numpy as np
from scipy import spatial, special

from reference import estimate

MET = "https://www.metoffice.gov.uk/hadobs/"
CET = MET + "hadcet/data/mintemp_daily_totals.txt"
GMST = (MET + "hadcrut5/data/HadCRUT.5.2.0.0/analysis/diagnostics/"
        "HadCRUT.5.2.0.0.analysis.summary_series.global.annual.csv")
NAO = "https://crudata.uea.ac.uk/cru/data/nao/nao_3dp.dat"


def get(cache, url):
    path = cache / url.rsplit("/", 1)[-1]
    if not path.exists():
        with urlopen(url, timeout=90) as source:
            data = source.read()
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return path


def winters(cache):
    daily = {}
    for line in get(cache, CET).read_text().splitlines():
        if not line.strip() or line.lstrip().startswith("Date"):
            continue
        day, temperature = line.split()
        stamp = dt.date.fromisoformat(day)
        if not dt.date(1878, 12, 1) <= stamp < dt.date(2025, 3, 1):
            continue
        tenths = Decimal(temperature)*10
        if stamp in daily or tenths != int(tenths) or not -500 <= tenths <= 500:
            raise ValueError(f"invalid temperature on {stamp}")
        daily[stamp] = int(tenths)
    def by_year(table):
        series = {}
        for row in table:
            year = int(row[0])
            if year != row[0] or year in series:
                raise ValueError("invalid or duplicate year")
            series[year] = row[1:]
        return series

    g = by_year(np.loadtxt(get(cache, GMST), delimiter=",", skiprows=1, usecols=(0, 1)))
    nao = by_year(np.loadtxt(get(cache, NAO)))
    records = []
    for y in range(1879, 2026):
        start, end = dt.date(y-1, 12, 1), dt.date(y, 3, 1)
        series = [daily[start + dt.timedelta(days=k)] for k in range((end-start).days)]
        minimum_sum = min(a+b+c for a, b, c in zip(series, series[1:], series[2:]))
        # Ten full calendar years ending before December of the observed winter.
        temperatures = np.array([g[k][0] for k in range(y-11, y-1)])
        local = np.array([nao[y-1][11], nao[y][0], nao[y][1]])
        if not (np.all(abs(temperatures) < 5) and np.all(abs(local) < 15)):
            raise ValueError("missing or implausible predictor")
        records.append([y, minimum_sum, temperatures.mean(), local.mean()])
    return np.asarray(records)


def scores(y, p):
    log_loss = -np.mean(y*np.log(p)+(1-y)*np.log1p(-p))
    return log_loss, np.mean((p-y)**2)


def compare(beta, index):
    p = [np.mean(special.expit(beta[0]+beta[1]*g+beta[2]*index)) for g in [-.25, .5]]
    return [*p, p[1]-p[0], p[1]/p[0], 1-p[0]/p[1]]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", required=True, type=Path)
    parser.add_argument("--output", type=Path, help="optional seasonal records and fits")
    args = parser.parse_args()
    records = winters(args.cache)
    stream = io.StringIO()
    np.savetxt(stream, records, fmt=["%d", "%d", "%.17g", "%.17g"])
    print("Input SHA256", hashlib.sha256(stream.getvalue().encode()).hexdigest())
    proc = subprocess.run([args.executable.resolve(), "--winters"], text=True, input=stream.getvalue(),
                          check=True, stdout=subprocess.PIPE)
    rows = [np.fromstring(line, sep=" ") for line in proc.stdout.splitlines()]
    year, cold, gmst, nao = records.T
    y = (cold <= -210).astype(float)
    x = records[:, 2:]
    b, shift = estimate(x, y, recalibrate=True)
    prob = special.expit(b[0] + x @ b[1:])
    loss, brier = scores(y, prob)
    region = spatial.Delaunay(x)
    def outside(g):
        return region.find_simplex(np.column_stack([np.full(len(nao), g), nao])) < 0
    out0, out1 = outside(-.25), outside(.5)
    supported = ~(out0 | out1)
    extrapolated = np.sum(~supported)
    vif = np.linalg.inv(np.corrcoef(x.T))[0, 0]
    checks = [[*b, shift, loss, brier, 2*len(y)*loss, vif, extrapolated], compare(b, nao), compare(b, -1.5)]
    single, _ = estimate(gmst, y, recalibrate=True)
    calendar = np.column_stack([x, year-year.mean()])
    extra, _ = estimate(calendar, y, recalibrate=True)
    p0, p1 = special.expit(single[0]+np.array([-.25, .5])*single[1])
    checks.append([p0, p1, p1/p0, extra[1], np.linalg.inv(np.corrcoef(calendar.T))[0, 0]])
    historical, _ = estimate(x[:-30], y[:-30], recalibrate=True)
    historical_prob = special.expit(historical[0]+x @ historical[1:])
    late_outside = np.sum(spatial.Delaunay(x[:-30]).find_simplex(x[-30:]) < 0)
    checks.append([*scores(y[-30:], historical_prob[-30:]), late_outside])
    risk0, risk1 = [special.expit(b[0]+b[1]*g+b[2]*nao) for g in [-.25, .5]]
    lower = np.mean(np.where(out1, 0., risk1)-np.where(out0, 1., risk0))
    upper = np.mean(np.where(out1, 1., risk1)-np.where(out0, 0., risk0))
    checks.append([out0.sum(), out1.sum(), supported.mean(), compare(b, nao[supported])[3], lower, upper])
    for test, value in zip(rows[:6], checks):
        np.testing.assert_allclose(test, value, atol=1e-7, rtol=1e-7)
    np.testing.assert_allclose(rows[9:], np.column_stack([year, prob, historical_prob]), atol=1e-8, rtol=1e-7)
    print(f"{int(y.sum())} events in {len(y)} complete winters")
    for name, row in zip(["Intercept, slopes, correction, loss, Brier, deviance, VIF, outside",
                          "Standardized baseline, comparison, change, RR, fraction",
                          "Conditional at NAO -1.5", "Single risks, RR, year-adjusted slope and VIF",
                          "1996 to 2025 loss, Brier, outside",
                          "Outside by arm, retained share, restricted RR, full-target difference range"], rows[:6]):
        print(name, row)
    for row in rows[6:9]:
        print("Block length, blocks, RR 95%, slope 95%", row)
    print("1996 to 2025 observed events", int(y[-30:].sum()),
          "through-1995 event frequency, held-out loss and Brier",
          y[:-30].mean(), *scores(y[-30:], y[:-30].mean()))
    print("Maximum training GMST and minimum test GMST", gmst[:-30].max(), gmst[-30:].min())
    for cutoff in [-6, -8]:
        response = (cold <= 30*cutoff).astype(float)
        alt, _ = estimate(x, response, recalibrate=True)
        print(f"{cutoff} degrees, {int(response.sum())} events, adjusted RR {compare(alt, nao)[3]:.6f}")
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        np.savetxt(args.output, np.column_stack([year, cold/30, gmst, nao, y, prob, historical_prob]),
                   delimiter=",", fmt="%.12g", comments="",
                   header="winter,minimum_three_night_degC,lagged_gmst,winter_nao,event,full_fit,through_1995")
    print("HadCET and HadCRUT5, Met Office Hadley Centre / CRU. NAO, CRU UEA, Jones et al. (1997), ODbL.")


if __name__ == "__main__":
    main()
