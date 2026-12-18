"""Independent equilibrium and tin–bismuth comparison. See ../README.md."""

from argparse import ArgumentParser
from functools import lru_cache
import io
import subprocess

import numpy as np
from scipy.optimize import brentq, root
from scipy.special import expit, logit, xlogy
from scipy.spatial import ConvexHull

from observations import run_table

R = 8.31446261815324


def properties(t, x, i):
    """Direct evaluation, including at complex x for chemical potentials."""
    a, y = 1 - x, 1 - 2 * x
    if i == 1:
        h, s, cp = -1500.0, 1.0, 19.0
    elif i == 0:
        h = 900 * a - 600 * x + x * a * (9000 - 10000 * y**2 + 45000 * y**4)
        s = a - 2 * x
        cp = 17 * a + 21 * x
    else:
        h = 8100 * a + 6900 * x + x * a * (4000 - 1000 * y)
        s = 14 * a + 10 * x + x * a * (2 + 3 * y)
        cp = 19 * a + 23 * x + x * a * (-1 + 0.5 * y)
    h += cp * (t - 298.15)
    s += cp * np.log(t / 298.15)
    if i != 1:
        s -= R * (xlogy(a, a) + xlogy(x, x))
    return h - t * s, h


@lru_cache(None)
def hull(n, t):
    """Sample the primal free-energy graphs independently. Use Qhull's lower edges."""
    feeds = np.arange(1, 17) / 17
    mesh = np.unique(np.r_[0.0, expit(np.linspace(-26.0, 26.0, 65537)), 1.0, feeds])
    points = []
    for phase in range(n):
        x = np.array([0.58]) if phase == 1 else mesh
        g = np.broadcast_to(properties(t, x, phase)[0], x.shape)
        points.append(np.column_stack([x, g, np.full_like(x, phase)]))
    cloud = np.concatenate(points)
    hull = ConvexHull(cloud[:, :2] / [1, 4000])
    surface = cloud[np.unique(hull.simplices[hull.equations[:, 1] < 0])]
    return surface[surface[:, 0].argsort()]


def slope(t, x, phase):
    return properties(t, x + 1.0e-24j, phase)[0].imag * 1.0e24


@lru_cache(None)
def contact(t, i, j, a, b):
    """Refine the endpoint compositions of a Qhull edge by common tangency."""
    movable = np.array([i != 1, j != 1])
    seed = np.array([a, b])
    start = logit(np.clip(seed[movable], 1e-12, 1 - 1e-12))

    def endpoints(u):
        z = seed.copy()
        z[movable] = expit(u)
        return z

    def errors(u):
        lo, hi = endpoints(u)
        secant = (properties(t, hi, j)[0] - properties(t, lo, i)[0]) / (hi - lo)
        derivatives = np.array([slope(t, lo, i), slope(t, hi, j)])
        return (derivatives[movable] - secant) / 4000

    answer = root(errors, start, tol=1.0e-11)
    lo, hi = endpoints(answer.x)
    if np.max(np.abs(errors(answer.x))) > 3e-7 or lo >= hi:
        raise ValueError(f"contact refinement failed {i} {j} {t} {lo} {hi}")
    return lo, hi


def reference(n, t, x):
    lower = hull(n, t)
    at = np.searchsorted(lower[:, 0], x)
    if abs(lower[at, 0] - x) < 1.0e-12:
        i = lower[at, 2]
        return (*properties(t, x, i), slope(t, x, i), i, x, 1.0, i, x)

    a, _, i = lower[at - 1]
    b, _, j = lower[at]
    lo, hi = contact(t, i, j, a, b)
    f = (hi - x) / (hi - lo)
    if not 0 < f < 1:
        raise ValueError("lever rule failed")
    ga, ha = properties(t, lo, i)
    gb, hb = properties(t, hi, j)
    return f * ga + (1 - f) * gb, f * ha + (1 - f) * hb, (gb - ga) / (hi - lo), i, lo, f, j, hi


def grid_check(executable):
    raw = subprocess.check_output([executable], text=True)
    rows = np.loadtxt(io.StringIO(raw))
    if rows.shape != (256, 12) or np.unique(rows[:, :3], axis=0).shape[0] != 256:
        raise ValueError("unexpected grid")
    errors = []
    for n, t, x, *cpp in rows:
        h = 0.0002
        value = reference(int(n), t, x)
        plus = reference(int(n), t + h, x)
        minus = reference(int(n), t - h, x)
        cp = (plus[1] - minus[1]) / (2 * h)
        errors.append(np.abs(np.array(cpp) - (*value, cp)))
    max_error = np.max(errors, axis=0)
    print("256 states, max absolute errors for G, H, slope, id1, x1, f1, id2, x2, Cp")
    print(max_error)
    limits = [1.0e-6, 1.0e-5, 1.0e-5, 0, 1.0e-8, 1.0e-8, 0, 1.0e-8, 1.0e-5]
    if not np.all(max_error <= limits):
        raise ValueError("Qhull comparison failed")


def tin_bismuth(x, scenario):
    """Fit four common-tangent equations as a linear system.

    Terminal solution grand potentials are ideal log partition functions.
    No search over terminal compositions or tangent slopes is needed.
    """

    def mole(w):
        return (w / 208.98038) / (w / 208.98038 + (1 - w) / 118.710)

    enthalpy = np.array([7168.0, 11114.0])
    entropy = enthalpy / [505.078, 544.552]

    def liquid(t, z, l0, l1):
        f = z * (1 - z) * (l0 + (1 - 2 * z) * l1)
        df = (1 - 2 * z) * (l0 + (1 - 2 * z) * l1) - 2 * z * (1 - z) * l1
        return enthalpy - entropy * t + R * t * np.log([1 - z, z]) + [f - z * df, f + (1 - z) * df]

    if scenario == 0:
        te = brentq(lambda t: np.exp((entropy - enthalpy / t) / R).sum() - 1, 320.0, 535.0)
        a, b = 0.0, 1.0
        z = np.exp((entropy[1] - enthalpy[1] / te) / R)
        l0 = l1 = db = da = 0.0
    else:
        a = mole(0.2101) if scenario == 1 else 0.065
        z, b, te = mole(0.5697), mole(0.9989), 411.95

        def balances(params):
            db, da, l0, l1 = params
            left = R * te * np.log([1 - a, a]) + [0, db]
            right = R * te * np.log([1 - b, b]) + [da, 0]
            return np.r_[left - right, left - liquid(te, z, l0, l1)]

        offset = balances(np.zeros(4))
        columns = [(balances(v) - offset) / 10000 for v in (np.eye(4) * 10000)]
        db, da, l0, l1 = np.linalg.solve(np.column_stack(columns), -offset)
        print(
            f"scenario {scenario}: B penalty {db:.10f}, A penalty {da:.10f}, L0 {l0:.10f}, L1 {l1:.10f}"
        )

    def gap(t, composition):
        mu = liquid(t, composition, l0, l1)
        if scenario == 0:
            return max(mu)
        alpha = np.logaddexp(mu[0] / (R * t), (mu[1] - db) / (R * t))
        beta = np.logaddexp((mu[0] - da) / (R * t), mu[1] / (R * t))
        return max(alpha, beta)

    temperatures = [brentq(gap, 310.0, 600.0, args=(y,)) for y in x]
    h_liquid = enthalpy @ [1 - z, z] + z * (1 - z) * (l0 + (1 - 2 * z) * l1)
    h_solids = ((b - z) * a * db + (z - a) * (1 - b) * da) / (b - a)
    latent = (h_liquid - h_solids) * np.maximum(0.0, np.minimum((x - a) / (z - a), (b - x) / (b - z)))
    return np.column_stack([temperatures, np.full_like(x, te), latent])


def study_check(example):
    x = np.arange(1, 41) / 41
    cpp = run_table(example, x)
    comparison = np.stack([tin_bismuth(x, i) for i in range(3)], axis=1)
    print("120 cases, max absolute errors for liquidus/K, eutectic/K, latent interval/(J/mol)")
    print(np.max(np.abs(comparison - cpp), axis=(0, 1)))
    np.testing.assert_allclose(comparison, cpp, rtol=0.0, atol=1.0e-7)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("grid")
    parser.add_argument("example")
    args = parser.parse_args()
    grid_check(args.grid)
    study_check(args.example)
