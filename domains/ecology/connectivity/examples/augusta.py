"""Augusta NLCD, landscape movements with a deadline and candidate treatments."""
import argparse
from hashlib import sha256
from pathlib import Path
import subprocess
import warnings

import numpy as np
import rdata
from scipy.sparse import csr_matrix

URL = ("https://raw.githubusercontent.com/cran/landscapemetrics/"
       "a16b8535945c3d55f663be6c4102ca4a96f19a67/data/augusta_nlcd.rda")
HASH = "6c2d41cbcad5a80721685257e7849f2ca27a8a4b153551318f8c37d2c0b85594"
ROWS, COLS = 22, 33
CELLS = ROWS*COLS
CENTER = np.arange(ROWS)*COLS+16


def load(folder, fetch=False):
    local = folder/"augusta_nlcd.rda"
    if not local.is_file() and not fetch:
        raise FileNotFoundError(f"Supply {local} or use --fetch")
    raw = local.read_bytes() if local.is_file() else subprocess.check_output(
        ["curl", "-fsSL", "--max-time", "60", "--retry", "2", "--proto", "=https", URL])
    if sha256(raw).hexdigest() != HASH:
        raise ValueError("unexpected NLCD raster digest")
    if not local.is_file():
        folder.mkdir(parents=True, exist_ok=True)
        local.write_bytes(raw)
    with warnings.catch_warnings():
        warnings.filterwarnings("ignore", message='Missing constructor for R class "PackedSpatRaster".*')
        a = rdata.read_rda(local)["augusta_nlcd"]
    # The definition string describes the grid. Never execute it.
    if not a.definition[0].startswith("rast(ncols=678, nrows=440, nlyrs=1, xmin=1249665, xmax=1270005, "
                                     "ymin=1246815, ymax=1260015,"):
        raise ValueError("unexpected grid definition")
    x = np.asarray(a.values).reshape(440, 678)
    np.testing.assert_array_equal(np.unique(x), [11, 21, 22, 23, 24, 31, 41, 42, 43, 52, 71, 81, 82, 90, 95])
    blocks = x[:, 9:-9].reshape(ROWS, 20, COLS, 20)
    return np.stack([np.isin(blocks, group).mean((1, 3)) for group in
                     [[41, 42, 43], [22, 23, 24], [11], [90]]], axis=-1).reshape(CELLS, 4)


def launch(binary, cover):
    inputs = "\n".join(" ".join(map(str, row)) for row in cover)+"\n"
    text = subprocess.check_output([binary.resolve()], input=inputs, text=True)
    rows = {}
    for line in text.splitlines():
        key, j, *rest = line.split()
        k = key, int(j)
        values = np.array(rest, dtype=float)
        if k in rows or not np.all(np.isfinite(values)):
            raise ValueError("duplicate or nonfinite output")
        rows[k] = values
    return rows


def kernel(cover, scenario):
    f, d, w, h = cover.T
    r = 1-.82*f+2.5*d+1.5*w
    if scenario >= 2:
        r -= .82*h
    left, right = (32, 0) if scenario == 3 else (0, 32)
    col = np.arange(CELLS) % COLS
    initial = np.where((col == left) & (f > .5), f, 0.)
    initial /= initial.sum()
    goal = (col == right) & (f > .5)
    y, x = np.indices((ROWS, COLS))
    square = np.subtract.outer(x.ravel(), x.ravel())**2 + np.subtract.outer(y.ravel(), y.ravel())**2
    src, dst = np.where((square > 0) & (square <= (1 if scenario == 2 else 2)) & ~goal[:, None])
    cost = .5*(r[src]+r[dst])*np.sqrt(square[src, dst])
    weight = np.ones_like(cost) if scenario < 2 else 1/cost
    probability = weight/np.bincount(src, weight, minlength=CELLS)[src]
    return (initial, goal, src, dst, cost, probability, [.14, .44, .14, .28][scenario],
            48 if scenario == 3 else 72)


def solve(model, mask=0, blocked=False, reference=False):
    initial, goal, src, dst, cost, prob, beta, deadline = model
    treat = ((dst % COLS) == 16) & (((mask >> (dst//COLS//2)) & 1) != 0)
    weight = prob*np.exp(-(0 if reference else beta)*cost*np.where(treat, .35, 1.))
    if blocked:
        weight[treat] = 0
    # Forward killed walk in ordinary probability units, with no outgoing
    # moves at the targets. A successful path contributes at one time only.
    prop = csr_matrix((weight, (dst, src)), shape=(CELLS, CELLS))
    v = initial
    hits = [v[goal].sum()]
    for _ in range(deadline):
        v = prop @ v
        hits.append(v[goal].sum())
    return np.array(hits)



def summarize(model, mask):
    initial, goal, src, dst, cost, prob, beta, deadline = model
    active = np.zeros(CELLS)
    active[CENTER] = np.repeat((mask >> np.arange(11)) & 1, 2)
    reward = cost*active[dst]

    def operator(v):
        return csr_matrix((v*prob*np.exp(-beta*cost), (dst, src)), shape=(CELLS, CELLS))

    # Propagate weighted raw moments to absorption, a different recurrence
    # from conditioning before propagating and accumulating deviations.
    p, c, r, cc, rr, cr = [operator(v) for v in (1., cost, reward, cost**2, reward**2, cost*reward)]
    z = np.zeros((6, CELLS))
    z[0] = initial
    totals = z[:, goal].sum(axis=1)
    history = [initial]
    for _ in range(deadline):
        v, x, y, xx, yy, xy = z
        z = np.stack([p @ v, p @ x+c @ v, p @ y+r @ v, p @ xx+2*(c @ x)+cc @ v,
                      p @ yy+2*(r @ y)+rr @ v, p @ xy+c @ y+r @ x+cr @ v])
        history.append(z[0])
        totals += z[:, goal].sum(axis=1)
    mass = totals[0]
    _, x, y, xx, yy, xy = totals/mass
    h = goal.astype(float)
    visits = np.zeros(CELLS)
    for v in reversed(history):
        visits += h*v
        h = goal+p.T @ h
    return [x, xx-x*x, y, yy-y*y, xy-x*y], visits/mass


def verify(cover, rows):
    tests = 0

    def check(key, i, values):
        nonlocal tests
        x = rows.pop((key, i))
        np.testing.assert_allclose(x, values, rtol=2e-9, atol=1e-10, equal_nan=False)
        tests += len(x)

    masks = [j for j in range(1 << 11) if j.bit_count() <= 2]
    models = [kernel(cover, j) for j in range(4)]
    totals = np.array([[solve(m, mask).sum() for m in models] for mask in masks])
    gains = np.log(totals/totals[0])
    floors = gains[:, :3].min(axis=1)
    regrets = (gains[:, :3].max(axis=0)-gains[:, :3]).max(axis=1)
    floor, minimax = int(floors.argmax()), int(regrets.argmin())
    check("choice", 0, [masks[floor], masks[minimax]])
    for i, mask in enumerate(masks):
        check("plan", mask, np.r_[gains[i, :3], floors[i], regrets[i]])
        check("test", mask, [gains[i, 3]])

    def show(i):
        return [k+1 for k in range(11) if masks[i] & (1 << k)]

    for j, m in enumerate(models):
        prob = solve(m)/totals[0, j]
        moments, visits = summarize(m, masks[minimax])
        check("summary", j, np.r_[np.log(totals[0, j]), np.arange(len(prob))@prob, moments,
                                   np.log(solve(m, reference=True).sum())])
        check("visits", j, visits)
        check("times", j, prob)
        touch = np.array([1-solve(m, 1 << k, blocked=True).sum()/totals[0, j] for k in range(11)])
        check("touch", j, touch)
        chosen = np.expm1(gains[minimax, j])
        self_best = int(gains[:, j].argmax())
        print("Scenario", j, "baseline %.7g, most visited block %s, best %s at %.4f%%, selected gain %.4f%%" %
              (totals[0, j], int(visits[CENTER].reshape(11, 2).sum(1).argmax())+1,
               show(self_best), 100*np.expm1(gains[self_best, j]), 100*chosen))
        print("  Expected steps %.5f, expected cost %.5f, linear log gain %.6f, exact %.6f" %
              (np.arange(len(prob))@prob, moments[0], .65*m[6]*moments[2], gains[minimax, j]))
    if rows:
        raise ValueError("extra result rows")
    print("Maximin", show(floor), "floor %.4f%%" % (100*np.expm1(floors[floor])),
          "minimax", show(minimax), "max log regret %.6f" % regrets[minimax])
    print("Verified", tests, "values over", len(masks), "plans in four movement scenarios.")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("folder", type=Path)
    cli.add_argument("--fetch", action="store_true")
    args = cli.parse_args()
    cover = load(args.folder, args.fetch)
    verify(cover, launch(args.binary, cover))
