"""Valencia sunlight and walking tradeoffs. See ../README.md for provenance.

Inputs from H. Wolf's CoolWalks archive, doi:10.5281/zenodo.11103149.
Walking ways © OpenStreetMap contributors (ODbL). Building inventory of
the Spanish cadastre as processed in CoolWalks. No extracted data bundled.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile

import networkx as nx
import numpy as np
from pyproj import Transformer
import shapely as sg
from shapely.geometry import shape
from scipy import optimize, sparse

URL = "https://zenodo.org/records/11103149/files/CoolWalks_data.zip"
SHA256 = "df7beb1a80719d8648482720783c288928dfe7fc21e84a0d519f274eb47bced8"
CENTER = (-.3755, 39.472)
RADIUS = 350.
# Fixed sensitivity scenarios. Radians from grid north through east.
SUN = np.radians([[42., 115.], [42., 245.]])
ANCHORS = [((-270., -230.), (270., 230.)), ((-270., 210.), (270., -210.)),
           ((-300., 0.), (300., 0.)), ((0., -300.), (0., 300.))]
ALLOWED = {"footway", "residential", "pedestrian", "path", "living_street",
           "unclassified", "service", "tertiary", "steps"}


def verify(src):
    h = hashlib.sha256()
    for piece in iter(lambda: src.read(1 << 20), b""):
        h.update(piece)
    if h.hexdigest() != SHA256:
        raise ValueError("Incomplete or changed CoolWalks release")


def archive(path, fetch):
    if not path.exists() and fetch:
        path.parent.mkdir(parents=True, exist_ok=True)
        # Verify before publishing. Keep scratch on the requested disk,
        # and never replace an existing archive.
        with tempfile.TemporaryFile(dir=path.parent) as temp:
            subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                            "--max-time", "900", URL], stdout=temp, check=True)
            temp.seek(0)
            verify(temp)
            temp.seek(0)
            with path.open("xb") as out:
                shutil.copyfileobj(temp, out)
    with path.open("rb") as src:
        verify(src)
    return zipfile.ZipFile(path)


def prepare(a):
    crs = Transformer.from_crs("EPSG:4326", "EPSG:25830", always_xy=True)
    ox, oy = crs.transform(*CENTER)

    def xy(lon, lat):
        x, y = crs.transform(lon, lat)
        return x-ox, y-oy

    base = "data/exp_raw/valencia/"
    data = json.load(a.open(base+"buildings.geojson"))["features"]
    blocks, omitted = [], 0
    for feature in data:
        height = 3.*feature["properties"]["maxFloors_part"]
        p = shape(feature["geometry"])
        p = sg.transform(p, xy, interleaved=False)
        x1, y1, x2, y2 = p.bounds
        # Retain every footprint whose longest possible shadow at the
        # specified altitudes can intersect the study square.
        reach = RADIUS + max(height-1.1, 0.)/np.tan(SUN[:, 0].min())
        if x2 < -reach or x1 > reach or y2 < -reach or y1 > reach:
            continue
        if height <= 0 or not p.is_valid or p.is_empty:
            omitted += 1
            continue
        blocks.append((sg.remove_repeated_points(p), height))
    print("local buildings", len(blocks), "omitted", omitted)
    indoors = sg.union_all([p for p, _ in blocks]).buffer(-.01)
    sg.prepare(indoors)

    data = json.load(a.open(base+"network_walk.json"))["elements"]
    pos = {a["id"]: xy(a["lon"], a["lat"]) for a in data if a["type"] == "node"}
    g = nx.Graph()
    excluded = 0
    for way in data:
        if way["type"] != "way":
            continue
        tags = way["tags"]
        if tags.get("highway") not in ALLOWED:
            continue
        if any(tags.get(k) not in (None, "0", "no") for k in ("bridge", "tunnel", "layer", "indoor", "area")):
            continue
        if any(tags.get(k) in ("no", "private") for k in ("access", "foot")):
            continue
        for u, v in zip(way["nodes"], way["nodes"][1:]):
            if u not in pos or v not in pos or max(abs(t) for t in pos[u]+pos[v]) > RADIUS:
                continue
            length = math.dist(pos[u], pos[v])
            if length <= 0:
                continue
            if indoors.intersects(sg.LineString([pos[u], pos[v]])):
                excluded += 1
                continue
            g.add_edge(u, v, seconds=max(1, math.floor(length/1.25+.5)))
    largest = max(nx.connected_components(g), key=len)
    print("indoor exclusions", excluded, "other component nodes", len(g)-len(largest))
    labels = sorted(largest)
    graph = nx.relabel_nodes(g.subgraph(largest), dict(zip(labels, range(len(labels)))))
    points = [pos[node] for node in labels]
    edges = sorted((min(i, j), max(i, j), d["seconds"]) for i, j, d in graph.edges(data=True))
    print("vertices", len(points), "undirected segments", len(edges))
    requests = []
    for anchors in ANCHORS:
        u, v = [min(range(len(labels)), key=lambda i: math.dist(points[i], pt)) for pt in anchors]
        fast = nx.shortest_path_length(graph, u, v, weight="seconds")
        print("OSM endpoints", labels[u], labels[v], "fastest", fast)
        requests.append((u, v, 6*fast//5, fast))
    return points, edges, blocks, requests


def inputs(points, edges, blocks, requests):
    rows = []

    def offer(*numbers):
        rows.append(" ".join(str(x) for x in numbers))

    def line(points):
        offer(len(points))
        for point in points:
            offer(*point)

    line(points)
    offer(len(edges))
    for edge in edges:
        offer(*edge)
    offer(len(blocks))
    for poly, height in blocks:
        offer(height)
        line(poly.exterior.coords)
        offer(len(poly.interiors))
        for ring in poly.interiors:
            line(ring.coords)
    offer(len(SUN))
    for s in SUN:
        offer(*s)
    offer(len(requests))
    for source, target, limit, _ in requests:
        offer(source, target, limit)
    return "\n".join(rows)+"\n"


def reference_shade(points, edges, blocks):
    # Independent planar Boolean construction with GEOS. Compute the
    # full shadow polygon and subtract it from each segment.
    lines = np.array([sg.LineString([points[i], points[j]]) for i, j, _ in edges])
    seconds = np.array([d for _, _, d in edges])
    columns = []
    for altitude, azimuth in SUN:
        direction = -np.array([np.sin(azimuth), np.cos(azimuth)])/np.tan(altitude)
        polygons = []
        for block, height in blocks:
            if height <= 1.1:
                continue
            shift = (height-1.1)*direction
            polygons.append(block)
            for ring in [block.exterior, *block.interiors]:
                points_xy = np.array(ring.coords)
                for a, b in zip(points_xy, points_xy[1:]):
                    poly = sg.Polygon([a, b, b+shift, a+shift])
                    if poly.area > 1.e-12:
                        polygons.append(poly)
        mask = sg.union_all(polygons)
        columns.append(sg.length(sg.difference(lines, mask))/sg.length(lines)*seconds)
    return np.stack(columns, axis=1)


def minimax(n, arcs, dose, source, target, limit):
    # Binary flow MILP. The last variable upper-bounds every scenario's
    # exposure. Any disjoint cycles can be deleted without increasing cost.
    count = len(arcs)
    graph = nx.DiGraph()
    graph.add_nodes_from(range(n))
    graph.add_edges_from([(u, v) for u, v, _ in arcs])
    incidence = nx.incidence_matrix(graph, nodelist=range(n),
                                    edgelist=[(u, v) for u, v, _ in arcs], oriented=True)
    rhs = np.zeros(n)
    rhs[source], rhs[target] = -1., 1.
    rows = sparse.hstack([incidence, sparse.csr_matrix((n, 1))])
    durations = np.array([t for _, _, t in arcs])
    limit_time = optimize.LinearConstraint(np.r_[durations, 0.], ub=limit)
    bound = np.column_stack([dose.T, -np.ones(dose.shape[1])])
    opt = optimize.milp(c=np.r_[np.zeros(count), 1.],
                        integrality=np.r_[np.ones(count), 0.],
                        bounds=optimize.Bounds(np.zeros(count+1), np.r_[np.ones(count), np.inf]),
                        constraints=[optimize.LinearConstraint(rows, rhs, rhs),
                                     limit_time, optimize.LinearConstraint(bound, ub=0.)],
                        options={"mip_rel_gap": 0., "time_limit": 90.})
    if not opt.success:
        raise RuntimeError(opt.message)
    return opt.fun


def validate(exe, points, edges, blocks, requests):
    text = inputs(points, edges, blocks, requests)
    result = subprocess.run([exe.resolve()], input=text, text=True, stdout=subprocess.PIPE, check=True)
    records = [line.split() for line in result.stdout.splitlines()]
    actual = np.array([row[2:] for row in records if row[0] == "segment"], float)
    expected = reference_shade(points, edges, blocks)
    print("max absolute error in direct seconds", np.max(abs(actual-expected)))
    np.testing.assert_allclose(actual, expected, rtol=0, atol=1.e-7)
    n = len(points)
    arcs = edges + [(v, u, d) for u, v, d in edges]
    dose = np.vstack([expected, expected])
    walks = [line for line in records if line[0] == "walk"]
    if len(walks) != len(requests):
        raise ValueError("Missing walks")
    for row, (u, v, limit, fast) in zip(walks, requests):
        fastest, elapsed = int(row[4]), int(row[5])
        if fastest != fast or elapsed > limit:
            raise ValueError("Incorrect shortest time or deadline violation")
        ids = list(map(int, row[12:]))
        at, total = u, 0
        for k in ids:
            if arcs[k][0] != at:
                raise ValueError("Broken walk")
            at = arcs[k][1]
            total += arcs[k][2]
        if at != v or total != elapsed:
            raise ValueError("Incorrect destination or time")
        np.testing.assert_allclose(dose[ids].sum(axis=0), np.array(row[9:11], float), rtol=0, atol=2.e-7)
        optimum = [minimax(n, arcs, d, u, v, limit) for d in [dose, dose[:, :1], dose[:, 1:]]]
        np.testing.assert_allclose(np.array(row[6:9], float), optimum, rtol=0, atol=5.e-6)
        np.testing.assert_allclose(max(dose[ids].sum(axis=0)), optimum[0], rtol=0, atol=5.e-6)
        baseline = minimax(n, arcs, dose, u, v, fast)
        np.testing.assert_allclose(float(row[11]), baseline, rtol=0, atol=5.e-6)
        print("query", row[1], "frontier", row[2], "labels", row[3], "seconds", elapsed,
              "limit", limit, "fastest minimax", round(baseline, 4), "minimax and separate minima", np.round(optimum, 4))
    print("GEOS and all mixed-integer route comparisons passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="CoolWalks_data.zip")
    parser.add_argument("exe", type=Path, help="example_urban_valencia")
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    with archive(args.archive, args.fetch) as data:
        validate(args.exe, *prepare(data))
