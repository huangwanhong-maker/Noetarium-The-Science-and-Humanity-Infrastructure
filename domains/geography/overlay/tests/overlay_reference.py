"""Recompute the synthetic GIS fixture with GEOS via Shapely >= 2.

The C++ tests contain the rounded reference outputs. This optional script
uses no C++ code, rasters, files, network services or random state.
"""
from math import fsum

import shapely
from shapely.geometry import MultiPolygon, Polygon, box


def pixels(cols, rows, o, u, v):
    def corner(x, y):
        return tuple(o[i] + x * u[i] + y * v[i] for i in range(2))

    return [
        Polygon([corner(x, y), corner(x + 1, y), corner(x + 1, y + 1), corner(x, y + 1)])
        for y in range(rows)
        for x in range(cols)
    ]


source = pixels(4, 3, (0, 7), (2, .25), (.5, -2))
target = pixels(3, 4, (1, 0), (2, .5), (-.25, 2))
zone = MultiPolygon([
    Polygon([(0, 1), (7, 1), (7, 4), (4, 3), (5, 7), (1, 8)],
            holes=[[(2, 2), (2, 3), (3, 3), (3, 2)]]),
    box(6, 5, 8, 8)
])
pop = [15, 34, 12, 50, None, 21, 36, 40, 80, 30, 37, 88]
hazard = [4, 2, 3, 1, 2, None, 9, 7, 2, 1, 2, 6]
assert zone.is_valid
print("Shapely", shapely.__version__, "GEOS", shapely.geos_version_string)
print("Zone area", zone.area)
count = [0.0] * len(target)
known, assessed, exposed, weighted, valid_area = [], [], [], [], []
print("Positive intersection areas")
for i, (s, p) in enumerate(zip(source, pop)):
    if p is not None:
        a = zone.intersection(s).area
        known.append(p * a / s.area)
        valid_area.append(a)
    for j, (t, h) in enumerate(zip(target, hazard)):
        a = s.intersection(t).intersection(zone).area
        if a <= 0:
            continue
        print(f"{{{i}, {j}, {a:.16g}}},")
        if p is None:
            continue
        n = p * a / s.area
        count[j] += n
        if h is None:
            continue
        assessed.append(n)
        weighted.append(n * h)
        if h >= 3:
            exposed.append(n)

print("Target counts", count)
print("Known", fsum(known), "Missing area", zone.area - fsum(valid_area))
print("Assessed", fsum(assessed), "Exposed", fsum(exposed))
print("Mean hazard", fsum(weighted) / fsum(assessed))

# Dissolve each class before intersecting, including exterior as a class.
def by_class(cells, classes):
    regions = {c: shapely.union_all([p for p, k in zip(cells, classes) if k == c])
               for c in set(classes)}
    regions[-2] = zone.difference(shapely.union_all(cells))
    return regions


opening = by_class(source, [0, 0, 1, 1, -1, 1, 0, 0, 1, 1, 0, 0])
closing = by_class(target, [0, 1, 1, 1, 0, -1, 1, 0, 0, 0, 1, 0])
print("Class areas by opening and closing code, ordered -2, -1, 0, 1")
for a in sorted(opening):
    print([zone.intersection(opening[a]).intersection(closing[b]).area for b in sorted(closing)])
