"""Pinned CaltechDATA Ridgecrest catalogue and independent event-pair reference.

Usage: python3 ridgecrest.py EXECUTABLE --cache DIR [--download] [--repetitions 999]
"""

import argparse
import csv
from datetime import datetime
import hashlib
import io
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import brentq, minimize, root
from scipy.special import logsumexp

URL = ("https://data.caltech.edu/api/records/5af05-cah73/files/"
       "AWR_Hypocenter_Catalog_v2.csv/content")
SHA256 = "fa87745528bddc66e7b1d25a94cba8d2448d38f67c6157c566ae451a84fa3ea8"
ORIGIN = datetime(2019, 7, 6, 3, 19, 53)
SCALES = [5/1440, 1/24, 0.25, 1., 7.]
SHAPES = [[x] for x in SCALES] + [SCALES[:4]]


def selections(cache, download):
    file = cache / "AWR.csv"
    if file.exists():
        raw = file.read_bytes()
    elif download:
        raw = subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                              "--max-time", "90", "--retry", "2", URL],
                             check=True, stdout=subprocess.PIPE).stdout
    else:
        raise FileNotFoundError(f"provide {file} or run with --download")
    if hashlib.sha256(raw).hexdigest() != SHA256:
        raise ValueError("catalogue digest mismatch, verify edition before use")
    if not file.exists():
        cache.mkdir(parents=True, exist_ok=True)
        file.write_bytes(raw)
    events = []
    for row in csv.DictReader(io.StringIO(raw.decode("utf-8"))):
        m = float(row["magnitude_gamma"])
        if m >= 2.5:
            t = (datetime.fromisoformat(row["time"]) - ORIGIN).total_seconds()/86400
            if 0 <= t < 90:
                events.append((t, m))
    events.sort()
    all_days = np.array([t for t, m in events])
    main = all_days[all_days >= 1]
    # Sensitivity only. A short interarrival does not prove duplication.
    spaced = main[np.r_[True, np.diff(main) >= 1/86400]]
    strict = np.array([t for t, m in events if m >= 3 and t >= 1])
    return main, spaced, strict, all_days, main[main >= 2]


def payload(catalogues, repetitions):
    lines = [str(repetitions)]
    for record in catalogues:
        lines += [str(len(record)), " ".join(map(str, record.tolist()))]
    return "\n".join(lines) + "\n"



class Direct:
    """O(N^2) event-pair sums and direct marginal intensity optimization."""

    def __init__(self, times, bounds, background, scales):
        self.start, self.end = bounds
        observed = times[(times >= self.start) & (times < self.end)]
        self.n = len(observed)
        self.cuts = np.r_[observed, self.end]
        previous = times[times < self.end]
        age = self.cuts[:, None] - previous[None, :]
        self.h = np.zeros(self.n)
        self.triggered = np.zeros(self.n + 1)
        minimum_age = np.maximum(self.start - previous, 0.)
        for tau in scales:
            alive = np.exp(-np.maximum(0., age)/tau)
            self.h += np.sum(alive[:-1] * (age[:-1] > 0), axis=1)/tau
            self.triggered += np.sum(np.exp(-minimum_age/tau) - alive, axis=1)
        self.h /= len(scales)
        self.triggered /= len(scales)
        self.B = self.triggered[-1]
        if background == 2:
            self.group = np.searchsorted([4, 8, 16], observed, side="right")
            self.area = np.diff([2., 4., 8., 16., 30.])
            self.forcing = np.ones(self.n)
        else:
            self.group = np.zeros(self.n, dtype=int)
            if background == 0:
                self.forcing = np.ones(self.n)
                self.baseline = self.cuts - self.start
            else:
                self.forcing = .1 / (.1 + observed)
                self.baseline = .1 * np.log((.1 + self.cuts)/(.1 + self.start))
            self.area = self.baseline[-1:]
        self.design = np.zeros((self.n, 1 + len(self.area)))
        self.design[np.arange(self.n), self.group] = self.forcing
        self.design[:, -1] = self.h
        self.totals = np.r_[self.area, self.B]
        self.poisson = np.r_[np.bincount(self.group)/self.area, 0.]

    def score(self, parameters):
        return np.log(self.design @ parameters).sum() - self.totals @ parameters

    def fit(self):
        # Optimize an unrestricted vector of component exposures and
        # refine the active score equations using the full Hessian.
        a = self.design/self.totals

        def objective(v):
            lam = a @ v
            if np.min(lam) <= 0:
                return 1e100, -a.sum(axis=0)
            return v.sum() - np.log(lam).sum(), 1 - a.T @ (1/lam)

        guess = np.full(len(self.totals), self.n/len(self.totals))
        fit = minimize(objective, guess, jac=True, method="L-BFGS-B",
                       bounds=[(0., None)]*len(guess),
                       options={"ftol": 1e-14, "gtol": 1e-10, "maxiter": 300})
        active = fit.x > 1e-7
        reduced = a[:, active]
        v = np.zeros_like(guess)
        v[active] = root(lambda w: 1 - reduced.T @ (1/(reduced @ w)),
                         fit.x[active]).x
        grad = objective(v)[1]
        if min(v) < 0 or min(grad) < -1e-7 or max(abs(grad[active])) > 1e-7:
            raise ArithmeticError("independent optimizer failed KKT checks")
        return v/self.totals

    def support(self, optimum, threshold):
        def eq(mass):
            rates = []
            for g, area in enumerate(self.area):
                mask = self.group == g
                f, h = self.forcing[mask], self.h[mask]

                def derivative(rate):
                    with np.errstate(divide="ignore"):
                        return area - np.sum(f/(rate*f + mass*h))

                if mass == 0:
                    rates.append(len(f)/area)
                elif derivative(0) >= 0:
                    rates.append(0.)
                else:
                    rates.append(brentq(derivative, 0, 1.01*len(f)/area))
            return self.score(np.r_[rates, mass]) - threshold

        if self.score(optimum) < threshold:
            return None
        low = 0. if eq(0) >= 0 else brentq(eq, 0, optimum[-1])
        high = 1 + optimum[-1]
        while eq(high) > 0:
            high *= 2
        return low, brentq(eq, optimum[-1], high)

    def path(self, parameters):
        integral = parameters[-1] * self.triggered
        if len(self.area) == 1:
            integral += parameters[0] * self.baseline
        else:
            for j, a in enumerate([2, 4, 8, 16]):
                integral += parameters[j]*np.clip(self.cuts-a, 0, self.area[j])
        log_path = np.r_[np.log(self.design @ parameters), 0].cumsum() - integral
        gaps = np.diff(np.r_[0., integral])
        cdf = 1 - np.exp(-np.sort(gaps[:-1]))
        d = max(np.max(np.arange(1, self.n + 1)/self.n - cdf),
                np.max(cdf - np.arange(self.n)/self.n))
        return log_path, gaps[-1], d

    def training(self, x):
        ll = self.score(x)
        low, high = self.support(x, ll - 3.84145882069/2)
        # Fully assembled observed information. Project out free nuisance rates.
        lam = self.design @ x
        hessian = (self.design.T/(lam**2)) @ self.design
        active = np.flatnonzero(x[:-1] > 0)
        h = hessian[active, -1]
        information = hessian[-1, -1] - h @ np.linalg.solve(hessian[active][:, active], h)
        return [x[-1], ll, 2*(ll-self.score(self.poisson)), low, high,
                np.mean(x[-1] * self.h/lam), self.path(x)[2], self.B, information, *x[:-1]]


def reference(id_, mode, record):
    train = [Direct(record, (2., 30.), mode, k) for k in SHAPES]
    fit = [t.fit() for t in train]
    j = np.argmax([t.score(x) for x, t in zip(fit, train)])
    results = {("train", id_, mode): [train[j].n, j, *train[j].training(fit[j])]}
    if mode == 2:
        return results
    later = [Direct(record, (30., 90.), mode, k) for k in SHAPES]
    poisson = train[0].poisson
    fixed = [.95*x + .05*poisson for x in fit]
    log_q = logsumexp([p.path(x)[0] for p, x in zip(later, fixed)], axis=0) - np.log(len(fit))
    test = later[j]
    n = np.r_[np.arange(1, test.n+1), test.n]
    null_log = n*(np.log(n/test.baseline)-1.) + np.r_[np.log(test.forcing), 0].cumsum()
    log_e = log_q-null_log
    crossings = test.cuts[log_e >= np.log(20)]
    _, terminal, d = test.path(fixed[j])
    results[("test", id_, mode)] = [test.n, test.score(fixed[j])-test.score(poisson), d,
                                     terminal, log_e[-1], max(log_e),
                                     crossings[0] if len(crossings) else -1]
    for k, point in enumerate(later):
        band = point.support(point.fit(), log_q[-1] - np.log(20))
        if band:
            results[("band", id_, mode, k)] = band
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    parser.add_argument("--repetitions", type=int, default=999)
    args = parser.parse_args()
    catalogues = selections(args.cache, args.download)
    result = subprocess.run([str(args.executable.resolve())],
                            input=payload(catalogues, args.repetitions), text=True,
                            check=True, stdout=subprocess.PIPE)
    actual = {}
    for line in result.stdout.splitlines():
        print(line)
        tag, *values = line.split()
        if tag == "null":
            _, _, above, total, p = map(float, values)
            np.testing.assert_allclose(p, (above+1)/(total+1), atol=1e-12)
            continue
        size = 3 if tag == "band" else 2
        actual[(tag, *map(int, values[:size]))] = list(map(float, values[size:]))
    expected = {}
    for i, record in enumerate(catalogues):
        for mode in range(3 if i in (0, 2) else 2):
            expected.update(reference(i, mode, record))
    if set(actual) != set(expected):
        raise ValueError(f"unexpected C++ results {set(actual) ^ set(expected)}")
    for key, values in expected.items():
        np.testing.assert_allclose(actual[key], values, rtol=2e-7, atol=2e-8, err_msg=str(key))
    print(f"Compared {sum(map(len, expected.values()))} values to the event-pair and SciPy oracle.")


if __name__ == "__main__":
    main()
