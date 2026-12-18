"""Tropical forest point pattern. Check the C++ fits and spatial validation."""
import argparse
from hashlib import sha256
import io
from pathlib import Path
import subprocess
import warnings

import numpy as np
import rdata
from scipy.optimize import least_squares
from scipy.spatial import cKDTree
from scipy.special import gammaln

SOURCE = "https://raw.githubusercontent.com/cran/spatstat.data/8f362e9b017b27fe708c70cedf5732a06a3dc0e6/data/bei.rda"
SHA = "35c42321f73ebe8cfef8b88bd3ee8861bae0c8f5be8b5beb6036c5afec227edb"


def load(path, fetch=False):
    if path.exists():
        content = path.read_bytes()
    elif fetch:
        content = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--retry", "2", "--max-time", "60",
                                           "--max-filesize", "250000", SOURCE])
    else:
        raise FileNotFoundError(f"Supply {path} or use --fetch")
    if sha256(content).hexdigest() != SHA:
        raise ValueError("Unexpected bei.rda revision")
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(content)
    with warnings.catch_warnings():
        # Only the underlying numeric arrays of spatstat objects are used.
        warnings.filterwarnings("ignore", message="Missing constructor for R class .*", category=UserWarning)
        raw = rdata.read_rda(path)
    p = raw["bei"]
    coords = np.column_stack([p["x"], p["y"]])
    if int(p["n"][0]) != 3604 or coords.shape != (3604, 2) or len(np.unique(coords, axis=0)) != len(coords):
        raise ValueError("tree count or uniqueness")
    fields = []
    for name in ("elev", "grad"):
        z = raw["bei.extra"][name]
        np.testing.assert_array_equal(z["xcol"], np.arange(201)*5)
        np.testing.assert_array_equal(z["yrow"], np.arange(101)*5)
        v = np.asarray(z["v"])
        if v.shape != (101, 201) or not np.isfinite(v).all():
            raise ValueError("terrain layout")
        fields.append(v[:-1, :-1]/4+v[:-1, 1:]/4+v[1:, :-1]/4+v[1:, 1:]/4)
    x, y = np.meshgrid(np.arange(200)*5+2.5, np.arange(100)*5+2.5)
    h, g = fields
    # Synthetic monitoring: known detection changes with height.
    effort = .7*np.exp(-.35*(h-120)/10)
    if effort.min() <= 0 or effort.max() > 1:
        raise ValueError("invalid thinning probability")
    def index(xy):
        ix, iy = (xy/5).astype(int).T
        return np.ravel_multi_index((iy, ix), x.shape)
    cell = index(coords)
    rng = np.random.default_rng(20261219)
    sample = (rng.random(len(coords)) < effort.ravel()[cell]).astype(int)
    return np.column_stack([a.ravel() for a in (x, y, h, g, effort)]), np.column_stack([coords, sample]), cell


def run(binary, grid, points, cell):
    src = io.StringIO()
    np.savetxt(src, grid[:, 2:], fmt="%.17g")
    np.savetxt(src, points, fmt="%.17g %.17g %d")
    output = subprocess.check_output([binary], text=True, input=src.getvalue())
    results = {}
    for line in output.splitlines():
        tag, *items = line.split()
        k = 3 if tag == "score" else 2
        key = (tag, *map(int, items[:k]))
        if key in results:
            raise ValueError("repeated output")
        results[key] = np.array(items[k:], dtype=float)
    if len(results) != 87:
        raise ValueError("incomplete comparison")
    return results



def features(grid, mode):
    x, y, h, g, _ = grid.T
    h, g = (h-140)/10, (g-.05)*20
    columns = [np.ones_like(x)]
    if mode:
        columns.extend((h, g))
    if mode >= 2:
        columns.extend((h*h, h*g, g*g))
    if mode == 3:
        columns.extend(np.exp(-((x-i)**2+(y-j)**2)/(2*120**2))
                       for j in (125, 375) for i in (125, 375, 625, 875))
    return np.column_stack(columns)


def solve(x, y, area):
    # Directly solve all the Poisson score equations, retaining a free
    # intercept even for comparisons to the conditional C++ model.
    penalty = np.zeros(x.shape[1])
    penalty[6:] = 3
    initial = np.zeros_like(penalty)
    initial[0] = np.log(y.sum()/area.sum())

    def mean(beta):
        return area*np.exp(x @ beta)

    def jac(beta):
        return x.T @ (x*mean(beta)[:, None])+np.diag(penalty)

    opt = least_squares(lambda b: x.T @ (mean(b)-y)+penalty*b, initial,
                        jac=jac, method="lm", xtol=1e-13, ftol=1e-13, gtol=1e-13)
    if not opt.success or np.max(np.abs(opt.fun)) > 1e-7:
        raise ArithmeticError("independent Poisson score solve failed")
    return opt.x, mean(opt.x), np.linalg.inv(jac(opt.x))


def verify(grid, points, cell, report):
    from scipy.special import xlogy
    x, y = grid.T[:2]
    block = (x//50+20*(y//50)).astype(int)
    area = np.full(len(x), .0025)
    counts = np.bincount(cell, minlength=len(x))
    sampled = np.bincount(cell, weights=points[:, 2], minlength=len(x))
    n = len(points)
    i, j = cKDTree(points[:, :2]).query_pairs(80.001, output_type="ndarray").T
    dx, dy = abs(points[i, :2]-points[j, :2]).T
    distance = np.hypot(dx, dy)
    weight = 2*n/(n-1)/((1000-dx)*(500-dy))
    checked = set()

    def check(key, reference):
        np.testing.assert_allclose(report[key], reference, atol=3e-9, rtol=3e-8,
                                   equal_nan=False, err_msg=str(key))
        checked.add(key)

    print(f"{n} stems, {int(sampled.sum())} retained by simulated effort")
    for mode, experiment in ([(k, 0) for k in range(4)]+[(1, k) for k in range(1, 4)]):
        design = features(grid, mode)
        obs = counts if experiment < 2 else sampled
        beta, mu, inverse = solve(design, obs, area*grid[:, 4] if experiment == 3 else area)
        scores = np.zeros((200, len(beta)))
        np.add.at(scores, block, design*(obs-mu)[:, None])
        sandwich = inverse @ scores.T @ scores @ inverse
        if experiment:
            ll = gammaln(obs.sum()+1)+np.sum(obs*np.log(mu/obs.sum())-gammaln(obs+1))
            inverse, sandwich, beta = inverse[1:, 1:], sandwich[1:, 1:], beta[1:]
        else:
            ll = np.sum(obs*np.log(mu)-mu-gammaln(obs+1))
        check(("model", mode, experiment), np.r_[ll, beta, inverse.ravel(), sandwich.ravel()])
        print(mode, experiment, "log L", round(ll, 3), "beta", beta[:3],
              "SE", np.sqrt(inverse.diagonal())[:3], "block", np.sqrt(sandwich.diagonal())[:3])
        if experiment:
            continue
        intensity = mu[cell]/25
        pair_weight = weight/intensity[i]/intensity[j]
        excess = []
        for radius in (5, 10, 20, 40, 80):
            use = distance <= radius
            k = pair_weight[use].sum()
            excess.append(np.sqrt(k/np.pi)-radius)
            check(("pairs", mode, radius), [use.sum(), k, excess[-1]])
        print("L-r", np.round(excess, 4))
        for split in range(3):
            total = np.zeros(6)
            for fold in range(5):
                test = ((2*(x//5)+y//5) % 5 == fold) if split == 0 else (x//200 == fold)
                train = abs(x-(fold*200+100)) >= 150 if split == 2 else ~test
                b, _, _ = solve(design[train], obs[train], area[train])
                mean = area[test]*np.exp(design[test] @ b)
                a = obs[test]
                deviance = 2*np.sum(mean-a+xlogy(a, a/mean))
                gain = np.dot(a, np.log(mean/mean.mean()))
                values = [train.sum(), test.sum(), a.sum(), mean.sum(), deviance, gain]
                check(("score", mode, split, fold), values)
                total += values
            print("holdout", split, "expected, deviance, gain", np.round(total[3:], 3))
    if checked != set(report):
        raise ValueError("output labels")
    print("Verified", len(checked), "records and", sum(map(len, report.values())), "values")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("path", type=Path)
    cli.add_argument("--fetch", action="store_true")
    args = cli.parse_args()
    inputs = load(args.path, args.fetch)
    verify(*inputs, run(args.binary.resolve(), *inputs))
