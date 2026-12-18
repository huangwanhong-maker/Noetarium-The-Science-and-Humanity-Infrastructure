"""Optional six-state kinetic analysis on three public dihedral time series."""

import argparse
import hashlib
from pathlib import Path
import subprocess
from urllib.request import urlopen

import numpy as np
from scipy.optimize import least_squares
from scipy.special import xlogy

NAME = "alanine-dipeptide-3x250ns-backbone-dihedrals.npz"
URL = "https://ftp.imp.fu-berlin.de/pub/cmb-data/" + NAME
DIGEST = "f5ad30768a7cf3451b3061cb2ecb7f7d1de8c13044534376d26a6653d4cd5717"


def load(cache, download=False):
    path = cache / NAME
    if not path.exists():
        if not download:
            raise FileNotFoundError("supply --download or cache the archive in " + str(cache))
        with urlopen(URL, timeout=60) as response:
            raw = response.read(10_000_000)
        if hashlib.sha256(raw).hexdigest() != DIGEST:
            raise ValueError("unexpected dihedral file")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
    if hashlib.sha256(path.read_bytes()).hexdigest() != DIGEST:
        raise ValueError("checksum mismatch")
    with np.load(path, allow_pickle=False) as archive:
        angles = np.array([archive[f"arr_{i}"] for i in range(3)], dtype=float)
    if angles.shape != (3, 250000, 2) or not np.isfinite(angles).all():
        raise ValueError("expected three complete dihedral traces")
    phi, psi = np.moveaxis(np.degrees(angles), 2, 0)
    # Periodic partition. Bins on either side of the angle seam coincide.
    return 2*(np.digitize(phi, [-112, 0, 120]) % 3) + (np.digitize(psi, [-100, 60]) % 2)


def counts(traces, lag):
    codes = traces[..., :-lag]*6 + traces[..., lag:]
    return np.bincount(codes.ravel(), minlength=36).reshape(6, 6)


def fit(c):
    # Optimize directly over log symmetric fluxes. The first free flux
    # is held fixed to remove the common scale of all positive edges.
    i, j = np.nonzero(np.triu(c+c.T))
    base = np.log((c+c.T)[i, j] / 2)

    def model(x):
        w = np.zeros_like(c, dtype=float)
        w[i, j] = w[j, i] = np.exp(np.r_[base[0], x])
        m = w.sum(axis=1)
        return w / m[:, None], m / m.sum()

    def score(x):
        p, _ = model(x)
        residual = c - p*c.sum(axis=1, keepdims=True)
        return ((residual+residual.T)[i, j] / (c+c.T)[i, j])[1:]

    result = least_squares(score, base[1:], method="lm", xtol=2e-14, gtol=2e-14, ftol=2e-14)
    if not result.success or np.max(np.abs(result.fun)) > 1e-10:
        raise RuntimeError("independent flux optimization failed")
    return model(result.x)


def reference(c, lag, held):
    p, pi = fit(c)
    modes = np.sort(np.abs(np.linalg.eigvals(p)))
    slow = -lag / np.log(modes[-2])
    # Absorbing chain fundamental matrices for the two distinct stopping rules.
    fundamental = np.linalg.inv(np.eye(5) - p[:-1, :-1])
    mean = fundamental.sum(axis=1)
    second = (2*fundamental-np.eye(5)) @ mean
    sd = np.r_[np.sqrt(second-mean**2), 0] * lag
    passage = np.r_[mean, 0] * lag
    middle = np.linalg.inv(np.eye(4)-p[1:-1, 1:-1])
    q = np.r_[0., middle @ p[1:-1, -1], 1.]
    rho = pi * q * (1-q)
    current = pi[:, None] * p * np.maximum(q[None, :] - q[:, None], 0)
    start = pi[0] * p[0] @ q
    rate = start / (pi @ (1-q)) / lag
    # First-step decomposition from state 0 including direct hits.
    duration = lag * (1 + p[0, 1:-1] @ middle @ q[1:-1] / (p[0] @ q))
    prediction = np.linalg.matrix_power(p, 1000//lag)
    tv = np.abs(held-held.sum(axis=1, keepdims=True)*prediction).sum() / (2*held.sum())
    ll = xlogy(held, prediction).sum()/held.sum()
    return dict(summary=np.array([xlogy(c, p).sum(), slow, passage[0], rate, duration, tv, ll]),
                counts=c, probability=p, population=pi, passage=passage, sd=sd,
                committor=q, density=rho, current=current)


def calculate(program, data):
    lines = ["6 3 250000"]
    lines.extend(" ".join(map(str, row)) for row in data)
    output = subprocess.check_output([program, "--trajectory"], input="\n".join(lines)+"\n", text=True)
    measured = {}
    for line in output.splitlines():
        lag, name, *numbers = line.split()
        measured[int(lag), name] = np.array(numbers, dtype=float)
    return measured


def validate(program, data):
    measured = calculate(program, data)
    held = counts(data[-1], 1000)
    total = 0
    print("Lag (ps)   Relax (ps)  MFPT (ns)   Path (ps)   Held TV   Block SE (ns)")
    for lag in [1, 2, 5, 10, 20, 50, 100, 200]:
        result = reference(counts(data[:2], lag), lag, held)
        segments = np.array([counts(block, lag) for block in data[:2].reshape(10, 50000)])

        def observe(c):
            return reference(c, lag, held)["summary"][[1, 2, 4]]

        pooled = segments.sum(axis=0)
        deletions = np.array([observe(pooled-block) for block in segments])
        cov = np.cov(deletions.T, bias=True) * 9
        result.update(blocks=observe(pooled), error=np.sqrt(np.diag(cov)), covariance=cov)
        for name, expected in result.items():
            np.testing.assert_allclose(measured[lag, name], expected.ravel(), rtol=5e-7, atol=2e-11,
                                       err_msg=f"{lag} ps, {name}")
            total += expected.size
        _, slow, wait, _, duration, tv, _ = result["summary"]
        print(f"{lag:6}  {slow:12.3f}  {wait/1000:9.3f}  {duration:10.3f}  {tv:9.6f}  {result['error'][1]/1000:11.3f}")
    print(f"{total} values agree with independent flux estimates and first-passage calculations.")
    return measured


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    validate(args.program.resolve(), load(args.cache, args.download))
