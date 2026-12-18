"""Validate National Supported Work experimental earnings and compare jobs.cpp with NumPy/SciPy."""

import argparse
import hashlib
from itertools import product
from pathlib import Path
import subprocess
from urllib.request import urlopen

import numpy as np
from scipy.optimize import linprog

URL = "https://users.nber.org/~rdehejia/data/nswre74_{}.txt"
DIGESTS = {
    "treated": "e7b742fe0ff07a0f45e129b4ff108bb9611cd83d53604732c48a8a0a3e20eda3",
    "control": "a1364cea459d953dc691a667d99194b4ad335d6d550354fe23a5d2dc58d729b5",
}


def panel(cache):
    """Freeze a pseudorandom 60/40 split and five development folds within each arm."""
    cache.mkdir(parents=True, exist_ok=True)
    rows = []
    for arm, n in [("treated", 185), ("control", 260)]:
        path = cache / (arm + ".txt")
        raw = path.read_bytes() if path.exists() else urlopen(URL.format(arm), timeout=30).read()
        if hashlib.sha256(raw).hexdigest() != DIGESTS[arm]:
            raise ValueError(f"unexpected SHA-256 for {arm}")
        if not path.exists():
            path.write_bytes(raw)
        values = np.loadtxt(raw.splitlines())
        if (
            values.shape != (n, 10)
            or not np.isfinite(values).all()
            or not (values[:, 0] == int(arm == "treated")).all()
        ):
            raise ValueError("unexpected experimental sample")

        def key(i):
            return hashlib.sha256(f"nsw-policy-1/{arm}/{i}".encode("ascii")).digest()

        order = sorted(range(n), key=key)
        fold = np.full(n, 5)
        fold[order[: 3 * n // 5]] = np.arange(3 * n // 5) % 5
        # Keep assignment, schooling, lagged earnings, degree status and outcome.
        rows.append(np.column_stack([fold, values[:, [0, 2, 7, 8, 6, 9]]]))
    return np.vstack(rows)


def predict(data, x):
    """Separate normal equations with weighted scaling implicit in the penalty."""
    output = []
    for z in (0, 1):
        arm = data[data[:, 1] == z]
        a, y = arm[:, 2:-1], arm[:, -1]
        train = np.column_stack([np.ones(len(a)), a])
        gram = train.T @ train
        regularizer = 0.1 * len(a) * np.diag(np.r_[0, a.var(axis=0)])
        coef = np.linalg.solve(gram + regularizer, train.T @ y)
        output.append(np.column_stack([np.ones(len(x)), x]) @ coef)
    return np.array(output).T


def pseudo(data, models):
    z, y = data[:, 1], data[:, -1]
    p = z.mean()
    return models + np.column_stack([1 - z, z]) * (y[:, None] - models) / np.array([1 - p, p])


def scores(data):
    result = np.zeros(len(data))
    for fold in range(5):
        test = data[:, 0] == fold
        y = pseudo(data[test], predict(data[~test], data[test, 2:-1]))
        result[test] = y[:, 1] - y[:, 0]
    return result


def membership(x, tree):
    def cut(index):
        if index is None:
            return np.ones(len(x), dtype=bool)
        j, v = index
        return x[:, j] <= v

    root = tree[0]
    if root is None:
        return np.ones((len(x), 1))
    leaves = []
    for keep, branch in [(cut(root), tree[1]), (~cut(root), tree[2])]:
        if branch is None:
            leaves.append(keep)
        else:
            leaves.extend([keep & cut(branch), keep & ~cut(branch)])
    return np.array(leaves, dtype=float).T


def policies(x, test, tau):
    """Search all partitions with SciPy HiGHS, including sensitivity benchmarks."""
    cuts = [(0, v) for v in (8, 9, 10, 11)] + list(product((1, 2), (0, 1000, 3000)))
    previous = x[:, 1:3].max(axis=1) > 0
    weights = np.array([np.ones(len(x)), 1 + 2 * previous, 3 - 2 * previous])
    weighted = tau * weights / weights.sum(axis=1)[:, None]
    group = test[:, -1]
    quota = np.ceil(0.35 * group.sum())
    choices = []
    best = np.full(3, -np.inf)
    for tree in [(None, None, None), *product(cuts, [None] + cuts, [None] + cuts)]:
        a = membership(x, tree)
        if min(a.sum(axis=0)) < 20:
            continue
        b = membership(test, tree)
        g = weighted @ a
        seats = b.sum(axis=0)
        seats_group = group @ b
        for j in range(3):
            r = linprog(
                -g[j],
                A_eq=[seats],
                b_eq=[71],
                A_ub=[-seats_group],
                b_ub=[-quota],
                bounds=(0, 1),
                method="highs",
            )
            if r.status == 2:
                break
            if not r.success:
                raise RuntimeError(r.message)
            best[j] = max(best[j], -r.fun)
        else:
            choices.append((tree, g, seats, seats_group))
    regret = np.inf
    for tree, g, n, m in choices:
        k = g.shape[1]
        # gain_s + regret >= best_s
        lower = np.vstack([np.column_stack([g, np.ones(3)]), np.r_[m, 0.0]])
        r = linprog(
            np.r_[np.zeros(k), 1.0],
            A_eq=[np.r_[n, 0.0]],
            b_eq=[71],
            A_ub=-lower,
            b_ub=-np.r_[best, quota],
            bounds=[(0, 1)] * k + [(0, None)],
            method="highs",
        )
        if not r.success:
            raise RuntimeError(r.message)
        regret = min(regret, r.fun)
    print("Supported partitions with feasible allocations", len(choices))
    return best, regret, weighted, quota / group.sum()


def estimates(test, model, offer, lo=0.0, hi=20000.0):
    """Independent residuals, covariance and support calculations for all six targets."""
    n = len(test)
    z = test[:, 1].astype(bool)
    y = test[:, -1]
    reference = offer[:, 0]
    delta = np.column_stack(
        [offer[:, 1] - reference, offer[:, 2] - reference, offer[:, 2] - offer[:, 1]]
    )
    coeff = np.column_stack([1.0 - offer, -delta]), np.column_stack([offer, delta])
    potentials = pseudo(test, model)
    value = sum(coeff[i] * potentials[:, i, None] for i in (0, 1)).mean(axis=0)
    cov = np.zeros((6, 6))
    for i, idx in enumerate([~z, z]):
        errors = coeff[i][idx] * (y[idx, None] - model[idx, i, None])
        cov += np.cov(errors.T) / sum(idx)
    # Range of the unobserved arm conditional on the observed assignment.
    b = delta[:, 1]
    missing = (1 - 2 * z) * b
    known = -missing * y
    limits = [
        (known + np.minimum(missing * hi, missing * lo)).mean(),
        (known + np.maximum(missing * hi, missing * lo)).mean(),
    ]

    def radius(a, k):
        d = np.stack(
            [
                a * ((v - model[:, 1]) / z.mean() + (w - model[:, 0]) / (1 - z.mean()))
                for v, w in product([lo, hi], repeat=2)
            ]
        )
        return np.ptp(d) * np.sqrt(min(z.sum(), (~z).sum()) * 0.5 * np.log(2 * k / 0.05)) / n

    envelope = value[4] + np.array([-1.0, 1.0]) * radius(b, 6)
    previous = test[:, 3:5].max(axis=1) > 0
    gains = b * (potentials[:, 1] - potentials[:, 0])
    by = [gains[mask].mean() for mask in [previous, ~previous]]
    gap = [radius(b * mask / mask.mean(), 2) for mask in [previous, ~previous]]
    vertices = np.array([[0.2, 0.8], [0.7, 0.3]])
    shifts = vertices @ by
    uncertainty = vertices @ gap
    comp = [shifts.min(), shifts.max(), min(shifts - uncertainty), max(shifts + uncertainty)]
    return dict(
        estimates=value,
        se=np.sqrt(np.diag(cov)),
        covariance=cov.ravel(),
        confidence=envelope,
        identification=limits,
        composition=comp,
    )


def check(dataset, observed):
    # Dehejia and Wahba (1999), Table 2 panel C, NSW, column 1.
    treated = dataset[dataset[:, 1] == 1, -1]
    control = dataset[dataset[:, 1] == 0, -1]
    full = treated.mean() - control.mean()
    se = np.sqrt(treated.var(ddof=1) / len(treated) + control.var(ddof=1) / len(control))
    pooled_variance = (
        (len(treated) - 1) * treated.var(ddof=1) + (len(control) - 1) * control.var(ddof=1)
    ) / (len(dataset) - 2)
    pooled_se = np.sqrt(pooled_variance * (1 / len(treated) + 1 / len(control)))
    print("Full uncapped difference, pooled and separate-arm SE", full, pooled_se, se)
    np.testing.assert_array_equal(np.round([full, pooled_se]), [1794, 633])
    np.testing.assert_allclose([full, se], [1794.342404270271, 670.9965463815241], rtol=1e-11)
    d = dataset.copy()
    d[:, -1] = np.minimum(d[:, -1], 20000.0)
    train, test = d[d[:, 0] != 5], d[d[:, 0] == 5]
    x, xt = train[:, 2:-1], test[:, 2:-1]
    tau = scores(train)
    best, regret, weighted, floor = policies(x, xt, tau)
    expected = dict(scores=[tau.mean(), best[0], regret], benchmarks=best)
    allocation = [np.full(len(xt), 71.0 / len(xt))]
    for name in ("nominal", "robust"):
        parts = observed[name]
        tree = [(int(j), v) if j >= 0 else None for j, v in parts[:6].reshape(3, 2)]
        a, b = membership(x, tree), membership(xt, tree)
        if np.min(a.sum(axis=0)) < 20 or not np.all((parts[6:] >= 0) & (parts[6:] <= 1)):
            raise AssertionError("unsupported leaf or probability")
        p = b @ parts[6:]
        group = xt[:, -1]
        if abs(p.sum() - 71.0) > 1.0e-8 or group @ p / group.sum() < floor - 1.0e-9:
            raise AssertionError("resource limit")
        allocation.append(p)
        scores_train = weighted @ a @ parts[6:]
        if name == "nominal":
            np.testing.assert_allclose(scores_train[0], best[0], atol=1.0e-8)
        else:
            np.testing.assert_allclose((best - scores_train).max(), regret, atol=1.0e-8)
            expected["robust_gains"] = scores_train
    expected["access"] = [
        allocation[1].mean(),
        allocation[2].mean(),
        group @ allocation[1] / group.sum(),
        group @ allocation[2] / group.sum(),
        floor,
    ]
    model = predict(train, xt)
    expected.update(estimates(test, model, np.array(allocation).T))
    # Under the sharp zero null a fixed residual is sampled without
    # replacement. Compare raw totals from a separate random stream.
    f = test[:, 1].mean()
    m = int(test[:, 1].sum())
    y = test[:, -1]
    d = (allocation[2] - allocation[0]) * ((y - model[:, 1]) / f + (y - model[:, 0]) / (1 - f))
    centered = d - d.mean()
    actual = centered[test[:, 1] == 1].sum()
    sd = np.sqrt(m * (1.0 - f) * d.var(ddof=1))
    np.testing.assert_allclose(observed["sharp_null"][0], actual / sd, atol=1e-10)
    rng = np.random.default_rng(991)
    hits = 0
    for _ in range(100):
        selected = np.argpartition(rng.uniform(size=(1000, len(test))), m, axis=1)[:, :m]
        hits += np.count_nonzero(abs(centered[selected].sum(axis=1)) >= abs(actual))
    p = (hits + 1) / 100001
    print("Independent sharp-null Monte Carlo p", p)
    np.testing.assert_allclose(observed["sharp_null"][1], p, atol=0.01)
    for name, v in expected.items():
        np.testing.assert_allclose(observed[name], v, rtol=2.0e-10, atol=1.0e-8, err_msg=name)
    print("SciPy optima, feasibility and held-out estimates agree.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", required=True, type=Path)
    parser.add_argument("--example", required=True)
    args = parser.parse_args()
    data = panel(args.cache)
    text = "".join(" ".join(f"{v:.17g}" for v in row) + "\n" for row in data)
    result = subprocess.check_output([args.example], input=text, text=True)
    observed = {}
    for line in result.splitlines():
        name, *values = line.split()
        observed[name] = np.array(values, dtype=float)
        if name != "covariance":
            print(line)
    check(data, observed)
