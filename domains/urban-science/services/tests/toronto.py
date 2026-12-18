"""Aggregate accessibility scenarios using Toronto's open data.

Downloads only on request. The executable receives numeric inputs. Compares
flows to SciPy's provider-price dual and bottlenecks to a linear program.
"""

import argparse
import csv
from dataclasses import dataclass
import hashlib
import io
import itertools
import json
from pathlib import Path
import shutil
import subprocess
from urllib.request import urlopen

import numpy as np
import openpyxl
from pyproj import Transformer
from scipy import optimize, sparse, spatial
from shapely.geometry import shape, box
from shapely.ops import transform

ROOT = "https://ckan0.cf.opendata.inter.prod-toronto.ca/dataset/"
FILES = {
    "care.geojson": ("059d37c6-d88b-42fb-b230-ec6a5ec74c24/resource/"
                     "4f5ef49d-15ee-4d73-8b66-90303c5ef746/download/child-care-centres-4326.geojson"),
    "shape.geojson": ("fc443770-ef0a-4025-9c2c-2cb558bfab00/resource/"
                      "0719053b-28b7-48ea-b863-068823a93aaa/download/neighbourhoods-4326.geojson"),
    "ages.xlsx": ("6e19a90f-971c-46b3-852c-0c48c436d1fc/resource/"
                  "19d4a806-7385-4889-acf2-256f1e079060/download/nbhd_2021_census_profile_full_158model.xlsx"),
}
GROUP = {"NA": 0, "EN": 1, "NIA": 2}
PROJECTS = 8
BETA = .001


@dataclass
class Case:
    name: str
    weight: float
    demand: np.ndarray
    group: np.ndarray
    district: np.ndarray
    point: np.ndarray
    i: np.ndarray
    j: np.ndarray
    cost: np.ndarray


def get(cache, filename):
    path = cache / filename
    if not path.exists():
        url = ROOT + FILES[filename]
        curl = shutil.which("curl")
        if curl:
            data = subprocess.check_output(
                [curl, "-fsSL", "--connect-timeout", "15", "--max-time", "90", "--retry", "2", url])
        else:
            with urlopen(url, timeout=90) as source:
                data = source.read()
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    print(filename, "SHA256", hashlib.sha256(path.read_bytes()).hexdigest())
    return path


def features(cache, filename):
    data = json.loads(get(cache, filename).read_bytes())
    if not data["crs"]["properties"]["name"].endswith("CRS84"):
        raise ValueError("the adapter requires the longitude-latitude CRS84 export")
    return data["features"]


def point(geom):
    p = geom.centroid
    if not geom.covers(p):
        p = geom.representative_point()
    return p.x, p.y


def parts(geom, split):
    if not split:
        yield geom
        return
    x0, y0, x1, y1 = geom.bounds
    xm, ym = (x0+x1)/2, (y0+y1)/2
    for left, right in [(x0, xm), (xm, x1)]:
        for bot, top in [(y0, ym), (ym, y1)]:
            part = geom.intersection(box(left, bot, right, top))
            if part.area > 0:
                yield part


def prepare(cache):
    project = Transformer.from_crs("OGC:CRS84", "EPSG:2952", always_xy=True).transform
    wb = openpyxl.load_workbook(get(cache, "ages.xlsx"), read_only=True, data_only=True)
    rows = list(wb["hd2021_census_profile"].iter_rows(max_row=6, values_only=True))
    wb.close()
    if rows[1][0] != "Neighbourhood Number" or rows[5][0].strip() != "0 to 4 years":
        raise ValueError("unexpected profile layout")
    ages = dict(zip(rows[1][1:], rows[5][1:]))
    if len(ages) != 158 or not all(v > 0 for v in ages.values()):
        raise ValueError("incomplete age counts")
    districts = {}
    for f in features(cache, "shape.geojson"):
        props = f["properties"]
        code = int(props["AREA_LONG_CODE"])
        geom = transform(project, shape(f["geometry"]))
        if code in districts or not geom.is_valid or not geom.area > 0:
            raise ValueError("duplicate or invalid geometry")
        districts[code] = (GROUP[props["CLASSIFICATION_CODE"]], geom)
    if districts.keys() != ages.keys():
        raise ValueError("profile/geometry mismatch")
    centres, dates = {}, set()
    for f in features(cache, "care.geojson"):
        a = f["properties"]
        geom = transform(project, shape(f["geometry"]))
        code, count = a["LOC_ID"], a["TGSPACE"]
        if code in centres or len(geom.geoms) != 1 or not isinstance(count, int) or count < 0:
            raise ValueError("duplicate, missing or invalid centre")
        dates.add(a["run_date"])
        centres[code] = (*point(geom), count)
    supply = [centres[k] for k in sorted(centres) if centres[k][2] > 0]
    selected = sorted(districts, key=lambda k: (-ages[k], k))[:PROJECTS]
    candidates = [(*point(districts[k][1]), 0) for k in selected]
    sites = np.asarray(supply+candidates)
    capacity = sites[:, 2]
    attraction = np.where(capacity > 0, capacity/10, 3.)
    print("Contains information licensed under the Open Government Licence – Toronto")
    print("Centre run dates", dates, "positive/total centres", len(supply), len(centres),
          "toddler capacity", int(capacity.sum()), "ages 0–4", sum(ages.values()))
    print("Candidate neighbourhood codes", selected)

    def scenario(name, radius, participation, split, weight):
        # Distribute an illustrative one-year cohort uniformly over each
        # neighbourhood. Split along projected bounding box midlines.
        origins = []
        for code in sorted(districts):
            group, geom = districts[code]
            demand = ages[code]*participation/5
            for part in parts(geom, split):
                origins.append((*point(part), demand*part.area/geom.area, group, code))
        a = np.asarray(origins)
        np.testing.assert_allclose(a[:, 2].sum(), sum(ages.values())*participation/5, rtol=1e-11)
        distance = spatial.distance.cdist(a[:, :2], sites[:, :2])
        i, j = np.nonzero(distance <= radius)
        return Case(name, weight, a[:, 2], a[:, 3].astype(int), a[:, 4].astype(int),
                    a[:, :2], i, j, distance[i, j])

    return capacity, attraction, selected, [
        scenario("central", 1500, .60, False, 4),
        scenario("broader", 3000, .60, False, 1),
        scenario("lower", 1500, .40, False, 1),
        scenario("subdivided", 1500, .60, True, 1),
    ]


def run(executable, capacity, attraction, cases):
    data = io.StringIO()
    print(len(cases), len(capacity), PROJECTS, file=data)
    np.savetxt(data, np.column_stack([capacity, attraction]), fmt="%.17g")
    for s in cases:
        print(len(s.demand), len(s.cost), BETA, s.weight, file=data)
        np.savetxt(data, np.column_stack([s.demand, s.group, np.ones_like(s.demand)]), fmt=["%.17g", "%d", "%d"])
        np.savetxt(data, np.column_stack([s.i, s.j, s.cost]), fmt=["%d", "%d", "%.17g"])
    result = subprocess.run([executable.resolve(), "--toronto"], text=True, input=data.getvalue(),
                            stdout=subprocess.PIPE, check=True)
    return [np.fromstring(line, sep=" ") for line in result.stdout.splitlines()]


def ceiling(s, cap):
    # A continuous LP over eligible pairs. No residual-network calculations.
    k = np.arange(len(s.i))
    a = sparse.csr_matrix((np.ones(2*len(k)), (np.r_[s.i, s.j+len(s.demand)], np.r_[k, k])),
                          shape=(len(s.demand)+len(cap), len(k)))
    result = optimize.linprog(-np.ones(len(k)), A_ub=a, b_ub=np.r_[s.demand, cap])
    if not result.success:
        raise RuntimeError(result.message)
    possible = np.bincount(s.i, cap[s.j], len(s.demand)) > 0
    reach = cap[np.unique(s.j)].sum()
    total, max_served, isolated = s.demand.sum(), -result.fun, s.demand[~possible].sum()
    aggregate = max(total-isolated-reach, 0.)
    return [total, reach, max_served, isolated, aggregate,
            total-max_served-isolated-aggregate, total-max_served]


def solve(s, cap, attraction):
    # Independently minimize the provider dual after eliminating origins.
    # The C++ solver instead eliminates providers analytically.
    weight = attraction[s.j]*np.exp(-BETA*s.cost)*(cap[s.j] > 0)
    n = len(s.demand)

    def objective(price, details=False):
        odds = weight*np.exp(-price[s.j])
        denom = 1+np.bincount(s.i, odds, n)
        flow = s.demand[s.i]*odds/denom[s.i]
        load = np.bincount(s.j, flow, len(cap))
        value = cap @ price + s.demand @ np.log(denom)
        if details:
            return 1-1/denom, load, flow, value
        return value, cap-load

    result = optimize.minimize(objective, np.zeros(len(cap)), method="L-BFGS-B", jac=True,
                               bounds=optimize.Bounds(0, np.inf),
                               options={"ftol": 1e-15, "gtol": 1e-10, "maxiter": 3000, "maxls": 50})
    # Large absolute objectives can stop L-BFGS-B at its relative reduction
    # tolerance. Polish the binding provider equations directly in SciPy.
    price = result.x.copy()
    for _ in range(10):
        p, load, flow, value = objective(price, True)
        residual = load-cap
        if np.max(abs(price-np.maximum(price+residual, 0))) < 1e-9:
            return p, load, flow, value
        active = (price > 0) | (residual > 0)
        f = sparse.csr_matrix((flow, (s.i, s.j)), shape=(n, len(cap)))[:, active]
        hessian = sparse.diags(load[active])-f.T @ sparse.diags(1/s.demand) @ f
        price[active] = np.maximum(price[active]+sparse.linalg.spsolve(hessian, residual[active]), 0.)
    raise RuntimeError("provider prices unresolved")


def scores(s, cap, attraction, actual):
    p, load, flow, dual = solve(s, cap, attraction)
    n, d = len(p), s.demand
    weight = np.exp(-BETA*s.cost)
    demand = np.bincount(s.j, weight*d[s.i], len(cap))
    fca = np.bincount(s.i, weight*cap[s.j]/demand[s.j], n)
    gravity = np.bincount(s.i, weight*cap[s.j], n)
    means = np.bincount(s.group, d*p)/np.bincount(s.group, d)
    mean = np.average(p, weights=d)
    gini = d @ abs(p[:, None]-p) @ d / (2*d.sum()**2*mean)
    def entropy(x):
        y = x[x>0]/mean
        return d[x>0] @ (y*np.log(y))/d.sum()

    index = [p @ d, flow @ s.cost, dual, dual, 0., np.average((1-p)**2, weights=d),
             gini, entropy(p), entropy(means[s.group])]
    for value, check in zip(actual, [ceiling(s, cap), index, means, p, fca, gravity, load, flow], strict=True):
        np.testing.assert_allclose(value, check, atol=2e-7, rtol=1e-8)
    print(s.name, n, "origins", len(s.i), "links")
    print("demand, reachable, maximum, isolated, aggregate, spatial, certificate", actual[0])
    print("served, travel, primal, dual, error, squared deficit, Gini, Theil, between", actual[1])
    print("group rates NA / EN / NIA", actual[2], "FCA above 1", int(np.sum(fca>1)))


def plans(cap, appeal, selected, cases, rows):
    indices = rows[-1].astype(int)
    output = np.stack(rows[:-1])
    expected = {}
    for k in range(3):
        for subset in itertools.combinations(range(PROJECTS), k):
            c = cap.copy()
            for j in subset:
                c[-PROJECTS+j] += 30
            scores = []
            for s in cases:
                p = solve(s, c, appeal)[0]
                scores.append(1-np.average((1-p)**2, weights=s.demand))
            expected[sum(1 << j for j in subset)] = scores
    if sorted(output[:, 0]) != sorted(expected):
        raise AssertionError("portfolio enumeration mismatch")
    values = np.array([expected[mask] for mask in output[:, 0]])
    regret = (values.max(axis=0)-values).max(axis=1)
    summary = np.column_stack([np.average(values, axis=1, weights=[s.weight for s in cases]), regret, values])
    np.testing.assert_allclose(output[:, 1:], summary, atol=1e-9, rtol=0.)
    for col, i in enumerate(indices):
        objective = summary[:, col]*(-1 if col == 1 else 1)
        np.testing.assert_allclose(objective[i], objective.max(), atol=1e-9, rtol=0.)
    print("Portfolios verified", len(expected), "baseline", output[0, 1:])
    for name, i in zip(["expected", "minimax"]+[s.name for s in cases], indices, strict=True):
        portfolio = [code for j, code in enumerate(selected) if int(output[i, 0]) & (1 << j)]
        print(name, portfolio, "mean, regret and scenario scores", output[i, 1:])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--output", type=Path, help="optional projected origin summaries, EPSG 2952")
    args = parser.parse_args()
    cap, attraction, selected, cases = prepare(args.cache)
    rows = run(args.executable, cap, attraction, cases)
    aggregate = []
    for i, case in enumerate(cases):
        actual = rows[i*8:(i+1)*8]
        scores(case, cap, attraction, actual)
        for code, xy, demand, group, rate, fca in zip(case.district, case.point, case.demand, case.group,
                                                       actual[3], actual[4], strict=True):
            aggregate.append([case.name, code, *xy, demand, group, rate, fca])
    plans(cap, attraction, selected, cases, rows[8*len(cases):])
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open("w", newline="") as file:
            writer = csv.writer(file)
            writer.writerow(["scenario", "area", "x", "y", "demand", "group", "rate", "floating_access"])
            writer.writerows(aggregate)


if __name__ == "__main__":
    main()
