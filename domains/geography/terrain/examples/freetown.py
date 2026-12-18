"""Check split flow on the Freetown terrain tile with sparse triangular solves."""

import argparse
import hashlib
import io
from pathlib import Path
import subprocess
from urllib.request import urlopen

import numpy as np
from PIL import Image
from scipy import ndimage as nd, sparse
from skimage.morphology import reconstruction


URL = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/13/3794/3902.png"
DIGEST = "2038ed8f5d512fda37e252f458ec04f9b2b01f5d8d5a8b4ecf95ac5a51699d80"
RULES = ["D8", "Dinf", "MFD1.1", "MFD4", "MFD1.1-split"]
STEP = np.array([(0, 1), (-1, 1), (-1, 0), (-1, -1),
                 (0, -1), (1, -1), (1, 0), (1, 1)])


def tile(path=None):
    if path:
        raw = Path(path).read_bytes()
    else:
        with urlopen(URL, timeout=45) as response:
            raw = response.read()
    if hashlib.sha256(raw).hexdigest() != DIGEST:
        raise ValueError("terrain tile digest changed")
    rgb = np.asarray(Image.open(io.BytesIO(raw)).convert("RGB"), dtype=float)
    return rgb@np.array([256, 1, 1/256])-32768


def geometry(z):
    # Integrate in latitude. Use a local tangent scale for routing.
    dlon = 2*np.pi/(8192*256)
    lat = np.arctan(np.sinh(np.pi-(3902*256+np.arange(257))*dlon))
    area = -6371008.8**2*dlon*np.diff(np.sin(lat))
    spacing = 6371008.8*dlon*np.cos(lat[128])
    return area[:, None]*(z > 0), spacing


def run(binary, z):
    report = subprocess.check_output([binary], input=" ".join(map(str, z.flat)), text=True)
    return np.fromstring(report, sep=" ").reshape(len(RULES), *z.shape, 7)


def reference_surface(z):
    outlet = z <= 0
    outlet[[0, -1], :] = outlet[:, [0, -1]] = True
    level = reconstruction(np.where(outlet, z, z.max()), z, method="erosion",
                           footprint=np.ones((3, 3)))
    lower = nd.minimum_filter(level, size=3) < level
    rank = np.where(lower | outlet, 0, -1)
    # An equal-height step to a rank-k site is admissible at rank k+1.
    # Non-periodic boundary cells already have rank zero.
    k = 0
    while (rank < 0).any():
        candidates = np.zeros(z.shape, bool)
        for step in STEP:
            candidates |= ((np.roll(rank == k, step, axis=(0, 1))) &
                           (np.roll(level, step, axis=(0, 1)) == level))
        if not (candidates & (rank < 0)).any():
            raise ArithmeticError("flat frontier did not advance")
        rank[(rank < 0) & candidates] = k+1
        k += 1
    return outlet, level, rank


def matrix(name, spacing, outlet, level, rank):
    """Raster shifts and slopes. Return a sparse, substochastic routing matrix."""
    origin = np.arange(level.size).reshape(level.shape)
    dest = np.stack([np.roll(origin, -d, axis=(0, 1)) for d in STEP])
    lengths = np.hypot(*STEP.T)*spacing
    drop = level-level.ravel()[dest]
    slope = np.maximum(drop, 0)/lengths[:, None, None]
    downhill = slope.max(axis=0) > 0
    # One-hot array for the steepest individual ray, including ties.
    def choose(values):
        return (np.arange(8)[:, None, None] == np.argmax(values, axis=0)).astype(float)
    if name.startswith("MFD"):
        power = slope**(4 if name == "MFD4" else 1.1)
        weights = power / np.where(downhill, power.sum(axis=0), 1)
    else:
        weights = choose(slope)
    if name == "Dinf":
        # Compute signed derivatives in each of eight triangular sectors.
        # Boundary or exterior maxima are already covered by the steepest ray.
        best = slope.max(axis=0)
        for k in range(0, 8, 2):
            for corner in [(k-1) % 8, (k+1) % 8]:
                x = drop[k]/spacing
                y = (drop[corner]-drop[k])/spacing
                magnitude = np.hypot(x, y)
                take = (y > 0) & (y < x) & (magnitude > best)
                w = np.arctan2(y[take], x[take])/(np.pi/4)
                weights[:, take] = 0
                weights[k, take] = 1-w
                weights[corner, take] = w
                best[take] = magnitude[take]
    equal = (drop == 0) & (rank.ravel()[dest] == rank-1)
    flat = rank > 0
    if name.endswith("split"):
        weights[:, flat] = equal[:, flat]/equal[:, flat].sum(axis=0)
    else:
        weights[:, flat] = choose(equal/lengths[:, None, None])[:, flat]
    weights[:, outlet] = 0
    k, r, c = np.nonzero(weights)
    link = (origin[r, c], dest[k, r, c])
    p = sparse.csr_matrix((weights[k, r, c], link), shape=(level.size, level.size))
    length = sparse.csr_matrix((lengths[k]*weights[k, r, c], link), shape=p.shape)
    return p, length


def evaluate(z, inputs, volume, spacing, name):
    outlet, level, rank = inputs
    p, length = matrix(name, spacing, outlet, level, rank)
    order = np.lexsort((rank.ravel(), level.ravel()))
    inv = np.argsort(order)

    def solve(mat, rhs, up=False):
        a = sparse.eye(z.size, format="csr")-mat[order, :][:, order]
        if sparse.triu(a, 1).nnz:
            raise AssertionError("cycle in routing")
        x = sparse.linalg.spsolve_triangular(a.T if up else a, rhs[order], lower=not up)
        return x[inv]

    # Forward total accumulation. The transpose corresponds to input from upslope.
    area = solve(p, volume.ravel(), up=True)
    low = solve(p, (z.ravel() <= 0).astype(float))
    target = area >= 250000
    live = sparse.diags((~target).astype(float))
    q = live@p
    prob, moment = solve(q, np.column_stack([target, target*level.ravel()])).T
    distance = solve(q, live@(length@prob))
    wet = prob > 0
    distance[wet] /= prob[wet]
    drop = np.where(wet, level.ravel()-moment/np.where(wet, prob, 1), 0.)
    return np.stack([level, rank, *[x.reshape(z.shape) for x in (area, low, prob, distance, drop)]], axis=-1)


def check(binary, z):
    inputs = reference_surface(z)
    volume, spacing = geometry(z)
    native = run(binary, z)
    print(f"{spacing:.5f} m, {volume.sum()/1e6:.5f} km², {(inputs[1] > z).sum()} raised cells")
    print("method, channel sites, overlap with D8, fraction reaching low cells, fraction reaching "
          "a channel, mean distance (m), mean drop (m)")
    base = native[0, :, :, 2] >= 250000
    for name, rows in zip(RULES, native):
        ref = evaluate(z, inputs, volume, spacing, name)
        np.testing.assert_array_equal(rows[..., :2], ref[..., :2])
        np.testing.assert_allclose(rows[..., 2], ref[..., 2], atol=2e-6, rtol=2e-9)
        np.testing.assert_allclose(rows[..., 3:], ref[..., 3:], atol=2e-9, rtol=2e-9)
        channel = rows[..., 2] >= 250000
        overlap = (base & channel).sum()/(base | channel).sum()
        low, target, distance, height = np.moveaxis(rows[..., 3:], -1, 0)
        print(name, channel.sum(), f"{overlap:.5f}", f"{np.average(low, weights=volume):.5f}",
              f"{np.average(target, weights=volume):.5f}", f"{np.average(distance, weights=volume*target):.5f}",
              f"{np.average(height, weights=volume*target):.5f}")
    print(native.size, "cell comparisons passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("binary")
    parser.add_argument("--tile", help="Local PNG. Otherwise read the tile from AWS in memory")
    args = parser.parse_args()
    check(args.binary, tile(args.tile))
