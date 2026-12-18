"""Independent weighted comparisons, clustered finite differences and trend LP.

Run without arguments for synthetic references. Pass the local did::mpdta R
file and optionally the C++ executable to verify the public example.
"""

import argparse
import csv
import hashlib
import subprocess
from pathlib import Path

import numpy as np
from scipy.optimize import linprog, root
from scipy.special import expit


def fixture():
    i = np.arange(48)
    g = np.select([i < 10, i < 20, i < 28], [3, 5, 6], default=100)
    stop = np.select([i >= 44, (i == 16) | (i == 17)], [5, 3], default=100)
    x, z = (13 * i % 19 - 9) / 6, (5 * i % 17 - 8) / 5
    X = np.stack([x, z], axis=1)
    w = 1 + .4 * (i * 7 % 5)
    y = []
    for t in range(8):
        noise = .017 * ((11*i + 3*t + 2*i*t) % 17 - 8) + .014 * (i//2 % 5) * np.cos(t + i//2)
        tau = np.where(t >= g, -.015*g + .08*(t-g) + .02*x, 0.)
        y.append(4 + .2*x + .06*t + .025*t*x - .005*t*t*z + noise + tau)
    return g, stop, X, np.stack(y, axis=1), w, i//2


def cohort(data, group, periods, through, method="dr"):
    """Weighted raw-coordinate MLE by direct score root, and least squares by SVD."""
    g, stop, X, y, w, _ = data
    keep = (g == group) | ((g == 100) & (stop > through))
    d = g[keep] == group
    a = np.column_stack([np.ones(d.size), X[keep]])
    w = w[keep]
    delta = y[keep][:, periods] - y[keep, group-1][:, None]
    odds = np.ones(d.size)
    if method in ("odds", "dr"):
        beta = root(lambda u: a.T @ (w * (expit(a @ u)-d)), np.zeros(a.shape[1]), tol=1e-11)
        assert np.linalg.norm(beta.fun) < 1e-8
        odds = np.exp(a @ beta.x)
    if method in ("regression", "dr"):
        sw = np.sqrt(w[~d, None])
        fit = np.linalg.lstsq(a[~d]*sw, delta[~d]*sw, rcond=None)[0]
        delta -= a @ fit
    return (np.average(delta[d], axis=0, weights=w[d])
            - np.average(delta[~d], axis=0, weights=(w*odds)[~d]))


def study(data, groups, event):
    values, weight = [], []
    for group in groups:
        t = group + np.array(event)
        values.append(cohort(data, group, t, max(t)))
        weight.append(sum(data[4][data[0] == group]))
    return np.average(values, axis=0, weights=weight)


def perturb(data, scale):
    g, stop, X, y, w, clusters = data
    return g, stop, X, y, w*scale, clusters


def covariance(data, groups, event, active):
    # Finite-difference the complete fitting procedure, cluster by cluster.
    step = 1e-4
    scores, leave = [], []
    for cluster in active:
        z = (data[-1] == cluster).astype(float)
        def shifted(h):
            return study(perturb(data, np.exp(h*z)), groups, event)
        scores.append((shifted(step) - shifted(-step)) / (2*step))
        leave.append(study(tuple(a[z == 0] for a in data), groups, event))
    n = len(scores)
    s = np.array(scores)
    return s.T @ s * n/(n-1), np.std(leave, axis=0) * np.sqrt(n-1)


def bounds(pre, post, coeff, curvature, relative):
    """Independent slope parameterization, solving with HiGHS."""
    p, q = len(pre), len(post)
    diff = np.diff(np.eye(p+q), axis=0)
    prelevel = np.column_stack([-np.triu(np.ones((p, p))), np.zeros((p, q))])
    postlevel = np.column_stack([np.zeros((q, p)), np.tril(np.ones((q, q)))])
    c = coeff @ postlevel
    solutions = []
    for j in range(p):
        for sign in (-1, 1):
            rows = np.vstack([prelevel, -prelevel])
            rhs = np.r_[pre[:, 1], -pre[:, 0]]
            if curvature is not None:
                rows = np.vstack([rows, diff, -diff])
                rhs = np.r_[rhs, np.full(2*(p+q-1), curvature)]
            if relative is not None:
                slope = np.eye(p+q)
                rows = np.vstack([rows, slope[p:]-relative*sign*slope[j],
                                  -slope[p:]-relative*sign*slope[j]])
                rhs = np.r_[rhs, np.zeros(2*q)]
            low = linprog(c, A_ub=rows, b_ub=rhs, bounds=(None, None))
            high = linprog(-c, A_ub=rows, b_ub=rhs, bounds=(None, None))
            if low.success and high.success:
                solutions.append((low.fun, -high.fun))
            else:
                assert low.status == high.status == 2
    if not solutions:
        return None
    y = coeff[:, None] * post
    return np.array([y.min(axis=1).sum()-max(a[1] for a in solutions),
                     y.max(axis=1).sum()-min(a[0] for a in solutions)])


def synthetic():
    data = fixture()
    for method in ["unadjusted", "regression", "odds", "dr"]:
        print(method, cohort(data, 3, [5], 5, method)[0])
    groups, event = [3, 5, 6], [-3, -2, 0, 1]
    print("fixed cohorts", study(data, groups, event))
    cov, jack = covariance(data, groups, event, np.unique(data[-1]))
    print("covariance", cov)
    print("jackknife", jack)
    pre = np.array([[-.14, -.08], [-.08, -.04], [-.055, -.02]])
    post = np.array([[.09, .13], [.06, .14], [.1, .17]])
    for m, r in [(.03, None), (None, .6), (.03, .6), (.015, .8)]:
        print("bounds", m, r, bounds(pre, post, np.array([.6, -.3, .7]), m, r))


def public(path, executable, county_codes):
    import rdata
    # Pin the source release by content. No automatic downloads or data writes.
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest != "0be3bc5eaaedaa50e047deaf45ad0e193e7210df1644103c63a6c1baa75965d4":
        raise ValueError("unexpected mpdta source, review its design before use")
    df = rdata.read_rda(path)["mpdta"].sort_values(["countyreal", "year"])
    assert df.shape == (2500, 6)
    grouped = df.groupby("countyreal")
    assert grouped.size().eq(5).all()
    assert grouped["lpop"].nunique().eq(1).all()
    assert grouped["first.treat"].nunique().eq(1).all()
    assert (df["year"].to_numpy().reshape(-1, 5) == np.arange(2003, 2008)).all()
    records = grouped.first()
    county = records.index.to_numpy(int)
    if county_codes:
        with county_codes.open(encoding="latin-1", newline="") as f:
            valid = {int(row[1]+row[2]) for row in csv.reader(f) if row[1].isdigit()}
        if not set(county).issubset(valid):
            raise ValueError("unknown county code in the supplied data")
        print("verified 500 county identifiers against the Census list")
    state = county // 1000
    years = records["first.treat"].to_numpy(int)
    g = np.where(years > 0, years-2003, 100)
    x = records["lpop"].to_numpy().reshape(-1, 1)
    y = df["lemp"].to_numpy().reshape(-1, 5)
    data = g, np.full(g.size, 100), x, y, np.ones(g.size), state
    assert all(np.unique(g[state == z]).size == 1 for z in np.unique(state))
    # Rounded unadjusted post-adoption entries from the did package example.
    published = [-.0105, -.0704, -.1373, -.1008, -.0046, -.0412, -.0261]
    raw = [cohort(data, group, [t], t, "unadjusted")[0] for group in (1, 3, 4)
           for t in range(group, 5)]
    np.testing.assert_allclose(raw, published, rtol=0, atol=.00005)
    groups, event = [3, 4], [-3, -2, 0]
    active = np.unique(state[g != 1])
    att = study(data, groups, event)
    cov, jk = covariance(data, groups, event, active)
    print("county estimates", att, "state SE", np.sqrt(np.diag(cov)), "jackknife SE", jk)
    # Independent draws in event coordinates from the full estimated
    # covariance, using NumPy's generator instead of cluster multipliers.
    se = np.sqrt(np.diag(cov))
    draw = np.random.default_rng(82401).multivariate_normal(np.zeros(3), cov, size=200000)
    z = np.abs(draw/se)
    critical = np.quantile(z.max(axis=1), .95)
    pvalue = np.mean(z[:, :2].max(axis=1) >= max(np.abs(att[:2]/se[:2])))
    print("independent Gaussian critical value and pretest", critical, pvalue)
    if executable is None:
        return
    rows = [" ".join(map(str, [id_, year, row[0], *values]))
            for id_, year, row, values in zip(county, years, x, y)]
    output = subprocess.run([str(executable.resolve())], input="\n".join(rows), text=True,
                            stdout=subprocess.PIPE, check=True).stdout
    print(output, end="")
    # Compare event -3 with event +1. Only 2006 is observed in both.
    start = study(data, [3, 4], [-3])[0]
    finish = study(data, [1, 3], [1])[0]
    a, b = study(data, [3], [-3, 1])
    mix = [finish-start, a-start, 0, b-a, finish-b]
    checked_change = checked_bands = False
    fitted, intervals = set(), {}
    sensitivity = {}
    for line in output.splitlines():
        kind, *fields = line.split()
        if kind == "composition":
            np.testing.assert_allclose(np.array(fields, float), mix, atol=2e-11, rtol=0)
            checked_change = True
        if kind == "cell":
            group, t = int(fields[0])-2003, int(fields[1])-2003
            assert (group, t) not in fitted
            fitted.add((group, t))
            assert int(fields[2]) == {1: 1, 3: 3, 4: 9}[group] and int(fields[3]) == 16
            for j, method in enumerate(["unadjusted", "dr"]):
                expected = cohort(data, group, [t], max(group-1, t), method)[0]
                np.testing.assert_allclose(float(fields[4+j]), expected, atol=2e-11, rtol=0)
        if kind == "diagnostics":
            assert list(map(int, fields[:3])) == [28, 3, 16]
            np.testing.assert_allclose(float(fields[3]), critical, atol=.05, rtol=0)
            np.testing.assert_allclose(float(fields[4]), pvalue, atol=.025, rtol=0)
            checked_bands = True
        if kind == "event":
            t = int(fields[0])
            j = event.index(t)
            check = [att[j], np.sqrt(cov[j, j]), jk[j]]
            np.testing.assert_allclose(np.array(fields[1:4], float), check, atol=1e-9, rtol=0)
            intervals[t] = np.array(fields[4:6], float)
        if kind == "trend":
            sensitivity[fields[0]] = fields[1:]
    assert checked_change and checked_bands and len(fitted) == 12 and list(intervals) == event
    for name, m, r in [("relative", None, 1.), ("smooth", .01, None), ("joint", .02, .5)]:
        values = sensitivity[name]
        for box in [np.column_stack([att, att]), np.stack(list(intervals.values()))]:
            expected = bounds(box[:2], box[2:], np.ones(1), m, r)
            if expected is None:
                assert values[:2] == ["empty", "empty"]
            else:
                np.testing.assert_allclose(np.array(values[:2], float), expected, atol=1e-9, rtol=0)
            values = values[2:]
    print("verified 12 pairs, three state-cluster comparisons and six trend projections")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--public", type=Path, help="local did::mpdta R data file")
    parser.add_argument("--executable", type=Path, help="path to example_economics_counties")
    parser.add_argument("--county-codes", type=Path, help="optional local 2010 Census national_county.txt")
    args = parser.parse_args()
    if (args.executable or args.county_codes) and not args.public:
        parser.error("county checks require --public")
    np.set_printoptions(precision=16)
    if args.public:
        public(args.public, args.executable, args.county_codes)
    else:
        synthetic()
