"""Read NOAA GHCN-Daily files and check the C++ designs with independent LPs.

The data are observed precipitation. Everything mapping rain into money,
all prices and all uncertainty sets are synthetic research assumptions.
"""

import argparse
import calendar
import hashlib
import io
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from scipy.optimize import linprog
from scipy.sparse import coo_matrix


STATIONS = {
    "USW00012839": "6f9cbf1aed864566489ec97fcfe7253fc926fcbb76c846c613e2452c2f474825",
    "USW00012844": "1f618620b95dd0823be22d8ac34c311580ab06e17391df7f6d6a37acabf006bd",
}
YEARS = list(range(1980, 2009)) + list(range(2010, 2025))
N = 29
END = 410
# Initial limit, available restoration, rate per restored unit, premium, lag.
PACKAGES = [(0., 0., 0., 0., 0), (20., 0., 0., 12., 14),
            (20., 20., .2, 12., 14), (20., 20., .2, 13., 1)]


def check(a, b):
    np.testing.assert_allclose(a, b, rtol=1.e-9, atol=3.e-7, equal_nan=False)


def records(path, station):
    rows = [row for row in path.read_bytes().splitlines()
            if row[17:21] == b"PRCP" and 1980 <= int(row[11:15]) <= 2024]
    digest = hashlib.sha256(b"\n".join(rows)+b"\n").hexdigest()
    if digest != STATIONS[station]:
        raise ValueError(f"Precipitation records changed for {station}, SHA-256 {digest}")
    rainfall, missing = {}, []
    for row in rows:
        y, m = int(row[11:15]), int(row[15:17])
        if row[:11].decode() != station or len(row) != 269:
            raise ValueError("Unexpected daily record")
        days = calendar.monthrange(y, m)[1]
        for d in range(days):
            field = row[21+8*d:21+8*(d+1)]
            value, measure, quality = int(field[:5]), field[5:6], field[6:7]
            key = (y, m, d+1)
            if value < 0 or measure not in (b" ", b"T") or quality != b" ":
                missing.append(key)
            else:
                rainfall[key] = value  # Trace is encoded as zero.
    if missing != ([] if station == "USW00012839" else [(2009, 8, 7)]):
        raise ValueError("Unexpected missing or flagged days")
    return rainfall


def station_data(args, station):
    path = args.cache / f"{station}.dly"
    if args.fetch and not path.exists():
        url = f"https://www.ncei.noaa.gov/pub/data/ghcn/daily/all/{station}.dly"
        args.cache.mkdir(exist_ok=True, parents=True)
        with tempfile.TemporaryDirectory(dir=args.cache) as directory:
            raw = Path(directory)/"station"
            subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                            "--max-time", "90", "--retry", "2", "-o", str(raw), url], check=True)
            records(raw, station)
            raw.replace(path)
    return records(path, station)


def series(args):
    sites = [station_data(args, key) for key in STATIONS]
    source = io.StringIO()
    observations = []
    for y in YEARS:
        records = np.array([[site[y, m, d+1] for site in sites] for m in range(1, 13)
                            for d in range(calendar.monthrange(y, m)[1])])
        print(y, len(records), file=source)
        np.savetxt(source, records, fmt="%d")
        observations.append(records/10.)
    print(f"{len(observations)} complete paired years, {sum(map(len, observations))} station pairs")
    run = subprocess.run([args.binary.resolve()], text=True, check=True, capture_output=False,
                         input=source.getvalue(), stdout=subprocess.PIPE)
    return observations, iter(run.stdout.splitlines())


def ledger(rain, package, delay=False):
    limit, restore, rate, _, lag = package
    due = np.clip(rain-55., 0., 100.).sum(axis=1)/5
    open_days = np.flatnonzero(rain.max(axis=1) >= 90.)
    access = open_days[0]+(37 if delay else 7) if open_days.size else END+1
    raw = limit*np.clip((rain[:, 0]-85.)/75., 0., 1.)
    # Total coverage, restoration and receipts by day. The contract
    # consumes capacity before settling. Daily claims are never reset.
    booked = np.minimum(np.cumsum(raw), limit+restore)
    charges = np.minimum(booked, restore)*rate
    lag += 21 if delay else 0
    net = np.pad(np.cumsum(due), (0, END+1-len(due)), mode="edge")
    net[lag:] += np.pad(charges-booked, (0, END+1-len(due)-lag), mode="edge")
    amounts = np.array([due.sum(), booked[-1], charges[-1], raw.sum()-booked[-1]])
    return amounts, net, np.arange(END+1) >= access


def totals(data, package, x):
    amounts, net, active = data
    reserve, line = x
    outstanding = np.maximum.accumulate(np.maximum(0., net-reserve))
    extra = np.maximum.accumulate(np.maximum(0., net-reserve-active*line))
    days, extra_days = outstanding[:-1].sum(), extra[:-1].sum()
    cash = reserve-net[-1]+outstanding[-1]
    score = (net[-1]+package[3]+.08*reserve+.02*line+.03*outstanding[-1]+.24*extra[-1]
             + .0002*days+.0003*extra_days)
    return np.r_[amounts, cash, outstanding[-1]-extra[-1], extra[-1], days, extra_days, score]


class Model:
    """Sparse LP rows compiled directly for SciPy/HiGHS."""

    def __init__(self):
        self.coef, self.bounds = [], []
        self.rows, self.rhs = [], []

    def var(self, cost=0., lo=0., hi=None):
        self.coef.append(cost)
        self.bounds.append((lo, hi))
        return len(self.bounds)-1

    def at_most(self, terms, rhs):
        self.rows.extend((len(self.rhs), k, v) for k, v in terms if v)
        self.rhs.append(rhs)

    def solve(self):
        i, j, v = zip(*self.rows)
        matrix = coo_matrix((v, (i, j)), shape=(len(self.rhs), len(self.coef))).tocsr()
        opt = linprog(self.coef, A_ub=matrix, b_ub=self.rhs, bounds=self.bounds, method="highs")
        if not opt.success:
            raise RuntimeError(opt.message)
        return opt


def optimize(years, package, distance, radius, fraction):
    # Independent, extensive formulation. Add cash constraints and
    # monotone debt balances for every destination and clearing date.
    # Retain every possible transport route, without generated supports.
    model = Model()
    reserve = model.var(.08, hi=55.)
    line = model.var(.02, hi=55.)
    model.at_most([(reserve, .08), (line, .02)], 16.-package[3])
    threshold = model.var(1., lo=None)
    price = model.var(radius/fraction)
    excess = [model.var(1./(N*fraction)) for _ in range(N)]
    for j, (_, net, enabled) in enumerate(years):
        loss = model.var(lo=None)
        charges = [(loss, -1.)]
        days = np.r_[0, np.flatnonzero(np.diff(net))+1]
        last = None
        for k, d in enumerate(days):
            duration = (days[k+1] if k+1 < len(days) else END)-d
            normal, extra = model.var(), model.var()
            if last is not None:
                for old, new in zip(last, [normal, extra]):
                    model.at_most([(old, 1.), (new, -1.)], 0.)
            last = normal, extra
            model.at_most([(normal, 1.), (line, -float(enabled[d]))], 0.)
            model.at_most([(normal, -1.), (extra, -1.), (reserve, -1.)], -net[d])
            charges.extend([(normal, .0002*duration), (extra, .0005*duration)])
        model.at_most(charges+[(normal, .03), (extra, .27)], -net[-1]-package[3])
        for i in range(N):
            model.at_most([(loss, 1.), (threshold, -1.), (price, -distance[i, j]), (excess[i], -1.)], 0.)
    return model.solve()


def adversary(losses, distance, radius, fraction):
    # Independent primal transport over the upper tail of a frozen design.
    model = Model()
    flow = np.array([[model.var(-value/fraction) for value in losses] for _ in range(N)])
    for row in flow:
        model.at_most([(v, 1.) for v in row], 1./N)
    model.at_most(list(zip(flow.flat, distance.flat)), radius)
    for sign in (1, -1):
        model.at_most([(v, sign) for v in flow.flat], sign*fraction)
    return -model.solve().fun


def read(lines, tag):
    name, _, values = next(lines).partition(" ")
    if name != tag:
        raise ValueError("Unexpected C++ output")
    return np.fromstring(values, sep=" ")


def verify(lines, data, k, mode):
    package = PACKAGES[k]
    fraction = .25 if mode else 1.
    radius = .06 if mode >= 2 else 0.
    design = read(lines, "design")
    check(design[:2], [k, mode])
    x = design[2:4]
    lower, upper, threshold, price = design[4:8]
    if np.min(x) < -1.e-9 or np.max(x) > 55.+1.e-9 or x @ [.08, .02]+package[3] > 16.+1.e-9:
        raise ValueError("Capacity or budget violation")
    all_years = [ledger(r, package) for r in data]
    years = all_years[:N]
    distance = 1.-np.eye(N)
    if mode >= 2:
        years += [ledger(r, package, True) for r in data[:N]]
        distance = np.column_stack([distance, distance+(.2 if mode == 2 else .02)])
    flow, tail = [read(lines, "mass").reshape(distance.shape) for _ in range(2)]
    check(flow.sum(axis=1), np.full(N, 1./N))
    check(tail.sum(), fraction)
    if (np.min(tail) < -1.e-10 or np.max(tail-flow) > 1.e-10 or price < -1.e-10
            or np.sum(flow*distance) > radius+1.e-9):
        raise ValueError("Infeasible transport certificate")
    losses = np.array([totals(y, package, x)[-1] for y in years])
    excess = np.maximum(0., (losses-threshold-price*distance).max(axis=1))
    bound = threshold+(price*radius+excess.mean())/fraction
    check(upper, bound)
    check(upper, np.sum(losses*tail)/fraction)
    ref = optimize(years, package, distance, radius, fraction)
    check(upper, ref.fun)
    check(lower, ref.fun)
    check(adversary(losses, distance, radius, fraction), ref.fun)
    figures = np.stack([totals(y, package, x) for y in all_years])
    annual = np.stack([read(lines, "year") for _ in figures])
    check(annual, figures)
    hold = figures[N:]
    ordered = np.sort(hold[:, -1])[::-1]
    upper_quarter = (ordered[:3].sum()+.75*ordered[3])/3.75
    print(f"{k} {mode}   {x[0]:8.3f}  {x[1]:8.3f}  {ref.fun:8.3f}  {hold[:, -1].mean():8.3f}  "
          f"{upper_quarter:8.3f}  {np.sum(hold[:, 6]>1.e-8):2d}  {hold[:, 6].mean():7.3f}")
    if k == 1 and mode >= 2:
        print("  transport cost, mass moved to delayed histories, threshold, price",
              np.sum(flow*distance), flow[:, N:].sum(), threshold, price)
    if k == 1 and mode == 2:
        print("  holdout annual mean curtailment", hold[:, 3].mean())
        for y in [2017, 2020]:
            print(f"  {y} replay", np.round(hold[YEARS[N:].index(y)], 4))
    return design, annual


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    data, lines = series(args)
    print("k M    reserve      line    fitted   holdout     worst   n   extra")
    for k in range(len(PACKAGES)):
        for mode in range(4):
            verify(lines, data, k, mode)
    if next(lines, None) is not None:
        raise ValueError("Extra C++ rows")
    print("All checks passed.")


if __name__ == "__main__":
    main()
