"""Check two Rhode Island LODES releases against independent array and LP calculations."""

import argparse
from hashlib import sha256
from itertools import permutations
from pathlib import Path
import subprocess

import numpy as np
import pandas as pd
from scipy.optimize import linprog
from scipy.sparse import coo_matrix, vstack
from scipy.special import entr, gammaln, rel_entr, xlogy


DIGEST = {
    2019: "c9770cdeaf9fce10f4209b300c73a98eb6c082ec19b5800c5e2b30b31c5291af",
    2023: "8884c3f7849928955a38ff0f81164fa1cf673b9bc43566b4706e4268ebc9ed6b",
}
AUXILIARY = {
    2019: "c8a97657f429df55f525afa423261a1a12438363e988cdb37007d7839e65e2ad",
    2023: "b7df23b1430f5b789f4107e23e7c5ad8e59f4ceea89479f4dda0a5be9eafafbb",
}
URL = "https://lehd.ces.census.gov/data/lodes/LODES8/ri/od/"
GROUPS = ["SE01", "SE02", "SE03"]


def acquire(folder, url, name, digest, fetch):
    path = folder / name
    if fetch and not path.exists():
        folder.mkdir(parents=True, exist_ok=True)
        data = subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                               "--retry", "2", url + name], stdout=subprocess.PIPE, check=True)
        if sha256(data.stdout).hexdigest() != digest:
            raise ValueError(f"unexpected release for {name}")
        path.write_bytes(data.stdout)
    if sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f"unexpected file for {name}")
    return path


def distances(folder, fetch, labels):
    url = "https://www2.census.gov/geo/docs/maps-data/data/gazetteer/2020_Gazetteer/"
    digest = "70f12ada8fc4bb9e8d72bdd1cd27dcd51125d42c710fea628f71f3402e1c05dc"
    path = acquire(folder, url, "2020_gaz_tracts_44.txt", digest, fetch)
    table = pd.read_csv(path, sep="\t", dtype={"GEOID": str}).set_index("GEOID")
    table.columns = table.columns.str.strip()
    assert table.index.is_unique and set(labels) <= set(table.index)
    points = table.loc[labels, ["INTPTLAT", "INTPTLONG"]].to_numpy()
    lat, lon = np.deg2rad(points).T
    a = np.sin(np.subtract.outer(lat, lat) / 2)**2
    b = np.multiply.outer(np.cos(lat), np.cos(lat)) * np.sin(np.subtract.outer(lon, lon) / 2)**2
    d = np.rint(2 * 6371000 * np.arcsin(np.sqrt(a + b))).astype(int)
    assert np.all(d >= 0)
    return d


def vintage(folder, year, fetch, inbound=False):
    part = "aux" if inbound else "main"
    digests = AUXILIARY if inbound else DIGEST
    path = acquire(folder, URL, f"ri_od_{part}_JT01_{year}.csv.gz", digests[year], fetch)
    cols = ["h_geocode", "w_geocode"]
    df = pd.read_csv(path, usecols=cols + ["S000"] + GROUPS, dtype={c: str for c in cols})
    assert (df[GROUPS] >= 0).all().all()
    assert (df[GROUPS].sum(axis=1) == df["S000"]).all()
    assert df.w_geocode.str.fullmatch(r"44[0-9]{13}").all()
    assert df.h_geocode.str.fullmatch(r"[0-9]{15}").all()
    assert (df.h_geocode.str.startswith("44") == (not inbound)).all()
    return df


def incoming(frames, digits, labels):
    out = []
    for frame in frames:
        table = frame.groupby(frame.w_geocode.str[:digits])[GROUPS].sum()
        assert set(table.index) <= set(labels)
        out.append(table.reindex(labels, fill_value=0).to_numpy())
    return np.stack(out)


def aggregate(df, digits):
    keys = [df[c].str[:digits] for c in ("h_geocode", "w_geocode")]
    labels = sorted(set(keys[0]) | set(keys[1]))
    pairs = pd.MultiIndex.from_product([labels, labels])
    table = df.groupby(keys)[GROUPS].sum().reindex(pairs, fill_value=0)
    assert table.to_numpy().sum() == df.S000.sum()
    return labels, table.to_numpy().reshape(len(labels), len(labels), 3)


def ratio(x, y):
    return np.divide(x, y, out=np.zeros(np.broadcast_shapes(np.shape(x), np.shape(y))), where=y != 0)


def info(x):
    # H(group) + H(location) - H(both), in nats.
    p = x / x.sum()
    return entr(p.sum(0)).sum() + entr(p.sum(1)).sum() - entr(p).sum()


def profile(x):
    mi = info(x)
    group = x.sum(0)
    by_area = x / group
    exposure = by_area.T @ ratio(x, x.sum(1, keepdims=True))
    same = np.dot(group / group.sum(), np.diag(exposure))
    # Overlap of two unit-mass distributions.
    dissimilarity = 1 - np.minimum(by_area[:, 0], by_area[:, 2]).sum()
    return mi, mi / entr(group / group.sum()).sum(), same, dissimilarity, exposure


def expectation(x):
    """Sum the hypergeometric PMF by log factorials, across nondegenerate cells."""
    row = x.sum(1)
    od = x.sum(2)
    n, k, draws = np.broadcast_arrays(row.sum(1)[:, None, None], row[:, None], od[:, :, None])
    lo = np.maximum(0, k + draws - n)
    hi = np.minimum(draws, k)
    # X log(X/E[X]) vanishes at zero and for deterministic tables.
    present = hi > lo
    # The inputs came through C++ with exactly integral margins.
    start = np.maximum(1, lo[present])
    count = hi[present] - start + 1
    v = np.arange(count.sum()) + np.repeat(start - count.cumsum() + count, count)
    n, k, draws = [np.repeat(a[present], count) for a in (n, k, draws)]

    def logchoose(a, b):
        return gammaln(a + 1.) - gammaln(b + 1.) - gammaln(a - b + 1.)

    prob = np.exp(logchoose(k, v) + logchoose(n - k, draws - v) - logchoose(n, draws))
    return prob @ xlogy(v, v * n / (k * draws)) / x.sum()


def moments(x, cost):
    """Use ordered pairs of distinct labels to compute second moments."""
    home, od, work = x.sum(1), x.sum(2), x.sum(0)
    groups, jobs = home.sum(0), work.sum(1)
    neutral = np.zeros_like(work, dtype=float)
    work_cov = np.zeros((len(jobs), 3, 3))
    raw_cov = np.zeros((3, 3))
    for labels, slots, values in zip(home, od, cost):
        n = labels.sum()
        if not n:
            continue
        p = labels / n
        neutral += np.outer(slots, p)
        if n < 2:
            continue
        same_draw = np.diag(p)
        distinct_draws = (np.outer(labels, labels) - np.diag(labels)) / (n * (n - 1))
        work_cov += np.einsum("d,ij->dij", slots, same_draw)
        work_cov += np.einsum("d,ij->dij", slots * (slots - 1), distinct_draws)
        work_cov -= np.einsum("d,ij->dij", slots**2, np.outer(p, p))
        total, squares = np.dot(slots, values), np.dot(slots, values**2)
        raw_cov += squares * same_draw + (total**2 - squares) * distinct_draws
        raw_cov -= total**2 * np.outer(p, p)
    second = np.einsum("di,dj->dij", neutral, neutral) + work_cov
    exposure = ratio(second, jobs[:, None, None]).sum(0) / groups[:, None]
    cov = raw_cov / np.outer(groups, groups)
    actual = np.einsum("ij,ijk->k", cost, x) / groups
    expected = (ratio(od, home.sum(1)[:, None]) * cost).sum(1) @ home / groups
    return neutral, exposure, actual, expected, cov


def limits(x, cost):
    """Continuous network LP has integral extreme points for these margins."""
    cap = x.sum(2)
    rows, cols = cap.shape
    i, j = np.nonzero(cap)
    edges = len(i)
    idx, val = np.arange(edges), np.ones(edges)
    left = coo_matrix((val, (i, idx)), shape=(rows, edges))
    right = coo_matrix((val, (j, idx)), shape=(cols, edges))
    focal = x[:, :, 0]
    bounds = np.column_stack((np.zeros(edges), cap[i, j]))
    out = []
    for a in (left, vstack((left, right))):
        for sign in (1, -1):
            result = linprog(sign * cost[i, j], A_eq=a, b_eq=a @ focal[i, j],
                             bounds=bounds, method="highs")
            assert result.success
            out.append(sign * result.fun)
        assert out[-2] <= (cost * focal).sum() <= out[-1]
    return out


def contexts(check, prefix, table, distance):
    size, group = table.sum(1), table.sum(0)
    for radius in (2000, 5000, 10000, 20000):
        kernel = np.maximum(0., 1 - (distance / radius)**2)**2
        counts = kernel @ table
        local = ratio(counts, counts.sum(1, keepdims=True))
        average = size @ local / size.sum()
        divergence = size @ rel_entr(local, group / group.sum()).sum(1) / size.sum()
        variation = entr(average).sum() - size @ entr(local).sum(1) / size.sum()
        shift = rel_entr(average, group / group.sum()).sum()
        exposure = (table / group).T @ local
        same = (local * table).sum() / size.sum()
        check(prefix + str(radius), divergence, variation, shift, same, average, exposure)


def snapshot(check, prefix, x, cost, distance):
    home, work = x.sum(1), x.sum(0)
    neutral, exposure, actual, expected, cov = moments(x, cost)
    check(prefix + "population", x.sum(), work.sum(0))
    for tag, table in [("home", home), ("work", work), ("neutral", neutral)]:
        check(prefix + tag, *profile(table))
    both = info(x.reshape(-1, 3))
    conditional = both - info(home)
    check(prefix + "chain", both, conditional, both - info(work),
          info(neutral) - info(home), info(work) - info(neutral))
    # Count ordered pairs of distinct jobs at the same workplace.
    jobs = work.sum(1)
    pairs = np.einsum("di,dj->dij", work, work) - np.array([np.diag(v) for v in work])
    count = ratio(pairs[jobs > 1], jobs[jobs > 1, None, None] - 1).sum(0)
    check(prefix + "others", work[jobs == 1].sum(0) / work.sum(0), count / work.sum(0)[:, None])
    chance = expectation(x)
    check(prefix + "chance", chance, conditional - chance, exposure)
    check(prefix + "crossing", actual, expected, cov)
    check(prefix + "low_bounds", limits(x, cost))
    if distance is not None:
        contexts(check, prefix + "home_", home, distance)
        contexts(check, prefix + "work_", work, distance)


def attribute(check, prefix, data):
    home = data.sum(2)
    group = home.sum(1)
    composition = group / group.sum(1, keepdims=True)
    residence = home / group[:, None, :]
    routes = ratio(data, home[:, :, None, :])
    absent = home == 0
    routes = np.where(absent[:, :, None, :], routes[::-1], routes)
    values = []
    for mask in range(8):
        h = composition[mask & 1] * residence[(mask >> 1) & 1]
        d = mask >> 2
        work = np.einsum("ig,ijg->jg", h, routes[d])
        mi, normalized, same, dissimilarity, exposure = profile(work)
        values.append(np.array([info(h), mi, normalized, same, dissimilarity, exposure[0, 2]]))
        check(prefix + str(mask), values[-1], h[absent[d]].sum())
    parts = np.zeros((3, len(values[0])))
    for ordering in permutations(range(3)):
        mask = 0
        for factor in ordering:
            new = mask + (1 << factor)
            parts[factor] += (values[new] - values[mask]) / 6
            mask = new
    check(prefix + "parts", parts)


def longitudinal(check, prefix, data):
    mask = data.sum(2) > 0
    retained = data * mask.all(axis=0)[None, :, None, :]
    share = retained.sum(axis=(1, 2, 3)) / data.sum(axis=(1, 2, 3))
    by_group = retained.sum(axis=(1, 2)) / data.sum(axis=(1, 2))
    check(prefix + "support", (mask[0] != mask[1]).sum(), share, by_group)
    attribute(check, prefix + "observed_", data)
    attribute(check, prefix + "retained_", retained)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--exe", type=Path, required=True)
    args = parser.parse_args()
    _, count, text = experiment(args)
    print(text, end="")
    print(f"verified {count} quantities")


def experiment(args):
    if not __debug__:
        raise ValueError("enable assertions")
    frames = [vintage(args.folder, year, args.fetch) for year in DIGEST]
    aux = [vintage(args.folder, year, args.fetch, True) for year in DIGEST]
    tables = {}
    for key, digits in [("tract", 11), ("county", 5)]:
        (labels, a), (other, b) = [aggregate(frame, digits) for frame in frames]
        assert labels == other
        tables[key] = labels, np.stack((a, b))
    tracts, cubes = tables["tract"]
    counties = tables["county"][0]
    mapping = [counties.index(s[:5]) for s in tracts]
    distance = distances(args.folder, args.fetch, tracts)
    stdin = f"{len(tracts)} {len(counties)}\n" + " ".join(map(str, mapping))
    stdin += "\n" + " ".join(map(str, distance.ravel()))
    stdin += "\n" + " ".join(map(str, cubes.ravel())) + "\n"
    stdin += " ".join(map(str, incoming(aux, 11, tracts).ravel())) + "\n"
    result = subprocess.run([str(args.exe.resolve())], input=stdin, stdout=subprocess.PIPE,
                            check=True, text=True)
    records = {}
    for line in result.stdout.splitlines():
        tag, *items = line.split()
        assert tag not in records
        records[tag] = np.array(items, dtype=float)
    count = 0

    checked = records.copy()

    def check(tag, *items):
        nonlocal count
        ref = np.concatenate([np.ravel(x) for x in items])
        actual = records.pop(tag)
        assert np.isfinite(actual).all() and ref.shape == actual.shape
        np.testing.assert_allclose(actual, ref, atol=2.e-11, rtol=2.e-12, err_msg=tag)
        count += ref.size

    for key, (labels, data) in tables.items():
        border = np.not_equal.outer([s[:5] for s in labels], [s[:5] for s in labels]).astype(int)
        inbound = incoming(aux, len(labels[0]), labels)
        for t, x in enumerate(data):
            work = x.sum(0) + inbound[t]
            check(f"{key}_{t}_inbound", work.sum(), x.sum() / work.sum(),
                  x.sum(axis=(0, 1)) / work.sum(0), *profile(work))
            snapshot(check, f"{key}_{t}_", x, border, distance if key == "tract" else None)
        longitudinal(check, key + "_", data)
    assert not records
    return checked, count, result.stdout


if __name__ == "__main__":
    main()
