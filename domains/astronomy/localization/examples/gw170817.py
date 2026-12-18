"""GW170817 localization and an illustrative three-slot coverage study."""
import argparse
import gzip
from hashlib import sha256
import io
import itertools
from pathlib import Path
import subprocess

import astropy_healpix as hp
import astropy.units as u
from astropy.coordinates import angular_separation
from astropy.io import fits
import numpy as np
from scipy.special import ndtr

DCC = "https://dcc.ligo.org/public/0146/G1701985/001/"
ALERT = "https://emfollow.docs.ligo.org/userguide/_static/"
FILES = [
    (DCC, "bayestar_no_virgo.fits.gz", "cb579993d81438afabe73aacf0c5112450514b798c7c5d96c503174a44b7c847"),
    (DCC, "bayestar.fits.gz", "a87f3ca8e441fdf38183a484341944ae0fdc026a5a369546283258901d54e66e"),
    (DCC, "LALInference_v2.fits.gz", "35fcaeb7474c8fa65bb016e01b20a8fd8b1d7db7abf09eadaace96a4b4b39bed"),
    (ALERT, "bayestar.multiorder.fits", "db875e1b8cc8142616de659919995b6239be1ed7e5f73651f5588f841b030d29"),
]
HOST = (197.450341598*u.deg, -23.3814675445*u.deg)
HORIZONS = (48., 42., 36.)
EFF = (.83, .90, .77)


def checked(cache, fetch, record):
    prefix, name, digest = record
    path = cache/name
    if path.is_file():
        data = path.read_bytes()
    elif fetch:
        data = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--max-filesize", "6000000",
                                        "--max-time", "120", "--retry", "2", prefix+name])
    else:
        raise FileNotFoundError(f"{path} missing. Supply it or use --fetch.")
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected version of {name}")
    if not path.exists():
        cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return path


def compact(f, h):
    # Read the fixed-order map in small aligned blocks. Compress only
    # bit-identical tuples, never a tolerance-based merge of nearby values.
    nside = int(h["NSIDE"])
    order = nside.bit_length()-1
    n = int(h["NAXIS2"])
    if (nside != 1 << order or n != 12*nside**2 or h["NAXIS1"] != 32 or h["TUNIT1"] != "pix-1"
            or h["INDXSCHM"] != "IMPLICIT" or [h[f"TFORM{i}"] for i in range(1, 5)] != ["D"]*4
            or [h[f"TTYPE{i}"] for i in range(1, 5)] != ["PROB", "DISTMU", "DISTSIGMA", "DISTNORM"]):
        raise ValueError("Unknown HEALPix table")
    chunks = []
    for base in range(0, n, 4**9):
        size = min(4**9, n-base)
        payload = f.read(size*32)
        packed = np.frombuffer(payload, dtype="V32")
        if len(packed) != size:
            raise ValueError("Incomplete HEALPix record")
        edges = np.r_[0, np.flatnonzero(packed[1:] != packed[:-1])+1, size]
        cells, values = [], []
        for start, stop in zip(edges[:-1], edges[1:]):
            a, b = int(base+start), int(base+stop)
            while a < b:
                k = min(order, ((a & -a).bit_length()-1)//2 if a else order, ((b-a).bit_length()-1)//2)
                cells.append((order-k, a >> (2*k)))
                values.append(start)
                a += 4**k
        level, ipix = np.array(cells).T
        x = np.frombuffer(payload, dtype=">f8").reshape(-1, 4)[values].astype(float)
        x[:, 0] /= np.pi/(3*nside*nside)
        chunks.append(np.column_stack([hp.level_ipix_to_uniq(level, ipix), x]))
    return np.concatenate(chunks)


def load(cache, fetch=False):
    maps = []
    for src in FILES:
        path = checked(cache, fetch, src)
        if path.suffix == ".gz":
            with gzip.open(path) as f:
                fits.Header.fromfile(f)
                h = fits.Header.fromfile(f)
                rows = compact(f, h)
        else:
            with fits.open(path) as fitsfile:
                h = fitsfile[1].header
                fields = ["UNIQ", "PROBDENSITY", "DISTMU", "DISTSIGMA", "DISTNORM"]
                if h["ORDERING"] != "NUNIQ" or h["TUNIT2"] != "sr-1" or h["OBJECT"] != "MS181101ab":
                    raise ValueError("Unknown alert sample")
                rows = np.column_stack([fitsfile[1].data[col] for col in fields])
        if h["PIXTYPE"] != "HEALPIX" or h["COORDSYS"] != "C":
            raise ValueError("Unexpected coordinate system")
        missing = np.isposinf(rows[:, 2]) & (rows[:, 4] == 0)
        if not np.isfinite(rows[~missing]).all() or np.any(rows[~missing, 4] <= 0):
            raise ValueError("Unexpected distance sentinel")
        rows[missing, 2:] = 0
        maps.append(rows)
    return maps


def expand(rows, minimum):
    # Refine coarse leaves to the field grid. Finer leaves need no changes.
    level, pixel = hp.uniq_to_level_ipix(rows[:, 0].astype(np.int64))
    mass = rows[:, 1]*np.pi/(3*4**level)
    count = 4**np.maximum(0, minimum-level)
    start = pixel*count
    high = np.repeat(start, count)+np.arange(count.sum())-np.repeat(count.cumsum()-count, count)
    parent = high >> np.repeat(2*np.maximum(0, level-minimum), count)
    return parent, np.repeat(mass/count, count), count


def pointings(rows):
    parent, mass, _ = expand(rows, 5)
    weight = np.bincount(parent, weights=mass)
    targets = np.argsort(-weight, kind="stable")[:6]
    masks = []
    for pixel in targets:
        a, b = hp.healpix_to_lonlat(pixel, 32, order="nested")
        near = hp.HEALPix(nside=128, order="nested").cone_search_lonlat(a, b, 1.4*u.deg)
        x, y = hp.healpix_to_lonlat(near, 128, order="nested")
        masks.append(np.sort(near[angular_separation(a, b, x, y) <= 1.4*u.deg]))
    print("order 5 centers", targets, "order 7 field sizes", list(map(len, masks)))
    return masks


def radial(rows):
    # Closed-form truncated Gaussian integrals. The C++ side uses direct
    # quadrature of a shifted, rescaled positive kernel.
    _, density, mu, sigma, norm = rows.T
    good = norm > 0
    mu, sigma, norm = mu[good], sigma[good], norm[good]
    ratio = mu/sigma
    phi = lambda t: np.exp(-.5*t*t)/np.sqrt(2*np.pi)
    m0 = ndtr(ratio)
    m1 = mu*m0+sigma*phi(ratio)
    m2 = mu*m1+sigma**2*m0
    m3 = mu*m2+2*sigma**2*m1
    m4 = mu*m3+3*sigma**2*m2
    np.testing.assert_allclose(norm*m2, 1, atol=2e-6, rtol=0)
    def cdf(radius):
        threshold = (radius-mu)/sigma
        tail = (mu**2+sigma**2)*ndtr(-threshold)+sigma*(radius+mu)*phi(threshold)
        ans = np.zeros(len(rows))
        ans[good] = 1-tail/m2
        return np.clip(ans, 0, 1)
    return good, m3/m2, m4/m2, cdf


def run(binary, maps, masks):
    stream = io.StringIO()
    for values in maps:
        print(len(values), file=stream)
        np.savetxt(stream, values, fmt="%d %.17g %.17g %.17g %.17g")
    for pixels in masks:
        print(len(pixels), *pixels, file=stream)
    raw = subprocess.check_output([binary], input=stream.getvalue(), text=True)
    results = {}
    for line in raw.splitlines():
        tag, *row = line.split()
        k = 1 if tag == "map" else 2
        key = (tag, *map(int, row[:k]))
        if key in results:
            raise ValueError("duplicate report")
        results[key] = np.array(row[k:], dtype=float)
    if len(results) != 4*(1+2+343)+6:
        raise ValueError("incomplete report")
    return results


def check(actual, ref):
    np.testing.assert_allclose(actual, ref, atol=2e-9, rtol=2e-8)


def volume(rows, mass, solid, good, cdf):
    # Solve for the density threshold in physical distance units. At each
    # candidate use closed-form Gaussian tails at both sector endpoints.
    from scipy.optimize import brentq
    mu, sigma, norm = rows[good, 2:].T
    density = mass[good]/solid[good]
    alpha = np.full_like(density, -np.inf)
    nonzero = density > 0
    alpha[nonzero] = np.log(density[nonzero]*norm[nonzero]/(np.sqrt(2*np.pi)*sigma[nonzero]))
    target = .9*mass[good].sum()

    def bounds(limit):
        width = sigma*np.sqrt(2*np.maximum(0, alpha-limit))
        return np.maximum(0, mu-width), np.maximum(0, mu+width)

    def residual(limit):
        l, r = bounds(limit)
        return mass@(cdf(r)-cdf(l))-target

    top = alpha.max()
    cutoff = brentq(residual, top-100, top)
    left, right = bounds(cutoff)
    return [target, solid[good]@(right**3-left**3)/3, cutoff]


def describe(rows, values):
    uniq = rows[:, 0].astype(np.int64)
    level, ipix = hp.uniq_to_level_ipix(uniq)
    density = rows[:, 1]
    solid = np.pi/(3*4**level)
    mass = density*solid
    total = mass.sum()
    mass /= total
    nside = 2**int(level.max())
    host = hp.lonlat_to_healpix(*HOST, nside, order="nested")
    index, = np.flatnonzero(ipix == (host >> (2*(level.max()-level))))
    higher, same = density > density[index], density >= density[index]
    deg = (180/np.pi)**2
    good, first, second, cdf = radial(rows)
    valid = mass[good].sum()
    mean = mass[good]@first/valid
    sd = np.sqrt(mass[good]@second/valid-mean**2)
    interval = mass@(cdf(50)-cdf(30))
    expected = [level.max(), total, uniq[index], mass[higher].sum(), mass[same].sum(),
                solid[higher].sum()*deg, solid[same].sum()*deg, valid, mass[~good].sum(),
                mean, sd, interval, interval+mass[~good].sum()]
    order = np.argsort(-density)
    cumulative = np.cumsum(mass[order])
    for p in (.5, .9):
        area = np.interp(p, np.r_[0, cumulative], np.r_[0, np.cumsum(solid[order])])
        limit = density[order[np.searchsorted(cumulative, p)]]
        expected.extend([area*deg, mass[density >= limit].sum()])
    check(values[:-6], expected)
    check(values[-3:], volume(rows, mass, solid, good, cdf))
    for radius, p in zip(values[-6:-3], [.05, .5, .95], strict=True):
        check(cdf(radius)[index], p)
    print("rows", len(rows), "A50 / A90 / searched deg2 / searched mass",
          values[[13, 15, 5, 3]].round(6), "missing / mean / sd", values[8:11].round(8))
    print("  P(30–50 Mpc) bounds", values[11:13].round(7), "counterpart distance quantiles", values[-6:-3].round(4))
    print("  modeled mass enclosed / volume in Mpc^3 / log threshold", values[-3:])


def similarity(a, b):
    # Common breakpoints in the integer grid. No per-pixel array of 50 million entries.
    from scipy.special import rel_entr
    def steps(rows):
        level, pixel = hp.uniq_to_level_ipix(rows[:, 0].astype(np.int64))
        edge = pixel*4**(11-level)
        order = np.argsort(edge)
        return edge[order], rows[order, 1]
    x, px = steps(a)
    y, py = steps(b)
    knots = np.union1d(x, y)
    p = px[np.searchsorted(x, knots, side="right")-1]
    q = py[np.searchsorted(y, knots, side="right")-1]
    w = np.diff(np.r_[knots, 12*4**11])*np.pi/(3*4**11)
    p = p*w/(p@w)
    q = q*w/(q@w)
    m = .5*(p+q)
    return [1-np.abs(p-q).sum()/2, np.sqrt(p*q).sum(), (rel_entr(p, m)+rel_entr(q, m)).sum()/2]


def plans(rows, masks):
    parent, mass, count = expand(rows, 7)
    mass /= mass.sum()
    membership = sum(2**i*np.isin(parent, m) for i, m in enumerate(masks))
    good, _, _, cdf = radial(rows)
    reach = np.stack([cdf(r) for r in HORIZONS])
    # Angular signature + the latest required observation determine
    # the joint moment, since the horizons decrease with time.
    joint = {}
    for j in range(3):
        for unknown in (0, 1):
            weight = mass*np.repeat(reach[j]+unknown*(~good), count)
            hist = np.bincount(membership, weights=weight, minlength=64)
            for bits in range(1, 64):
                joint[j, unknown, bits] = hist[(np.arange(64) & bits) == bits].sum()
    outcomes = {}
    for choices in itertools.product(range(-1, 6), repeat=3):
        events = [k for k, x in enumerate(choices) if x >= 0]
        mask = sum(1 << (6*k+choices[k]) for k in events)
        values = np.zeros((2, 2))
        for size in range(1, len(events)+1):
            for subset in itertools.combinations(events, size):
                bits = sum(1 << x for x in {choices[k] for k in subset})
                eff = np.prod([EFF[k] for k in subset])
                for u in (0, 1):
                    m = eff*joint[max(subset), u, bits]
                    values[0, u] += (-1)**(size+1)*m
                    values[1, u] += (-1)**size*(size-1)*m
        outcomes[mask] = values.ravel()
    return outcomes


def verify(maps, masks, results):
    host_pixel = hp.lonlat_to_healpix(*HOST, 128, order="nested")
    print("fields containing counterpart", [i for i, f in enumerate(masks) if host_pixel in f])
    for i, rows in enumerate(maps):
        print(FILES[i][1])
        describe(rows, results["map", i])
        ref = plans(rows, masks)
        for mask, outcome in ref.items():
            check(results["plan", i, mask], outcome)
        for k in (1, 2):
            chosen, low, high, optimistic, count = results["best", i, k]
            a = 2*(k-1)
            values = np.stack(list(ref.values()))
            check([low, high], ref[int(chosen)][a:a+2])
            check([low, optimistic, count], [*values[:, a:a+2].max(axis=0), 343])
            frozen = int(results["best", 1, k][0])
            print("  need", k, "mask", int(chosen), "probability", round(low, 7),
                  "frozen HLV plan", round(ref[frozen][a], 7))
        for j in range(i):
            stats = results["pair", j, i]
            check(stats, similarity(maps[j], rows))
            print("  overlap, affinity, JS relative to", j, stats)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    maps = load(args.cache, args.fetch)
    masks = pointings(maps[1])
    results = run(args.binary, maps, masks)
    verify(maps, masks, results)
