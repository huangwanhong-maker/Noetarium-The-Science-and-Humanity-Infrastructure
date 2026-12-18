"""Verify alchemtest's GROMACS benzene-in-water data against PyMBAR.

Use the original alchemtest 1.0.0 wheel as a read-only zip file. Do not
install or execute anything in the archive. See ../README.md for credits.
"""
import argparse
import bz2
import hashlib
import io
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile

import numpy as np
from scipy.optimize import root
from scipy.special import softmax

URL = ("https://files.pythonhosted.org/packages/b1/f2/"
       "f9c335858683379080c75dbab56ed08fdb83c3171f0dc781d1b5cab72f4a/"
       "alchemtest-1.0.0-py3-none-any.whl")
SHA256 = "a809f9c7404e31f47079c749a5c190b75db2f6f60e2484828600122465c94e19"
RT = 8.31446261815324e-3*300  # kJ/mol
WIDTHS = [1, 10, 50, 200]


def check(stream):
    dig = hashlib.sha256()
    for chunk in iter(lambda: stream.read(1 << 20), b""):
        dig.update(chunk)
    if dig.hexdigest() != SHA256:
        raise ValueError("Expected the original alchemtest 1.0.0 PyPI wheel")


def prepare(path, fetch):
    if fetch and not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryFile(dir=path.parent) as f:
            subprocess.run(["curl", "--silent", "--show-error", "--fail", "--location",
                            "--max-time", "600", "--max-filesize", "121451666", URL],
                           stdout=f, check=True)
            f.seek(0)
            check(f)
            f.seek(0)
            with path.open("xb") as out:
                shutil.copyfileobj(f, out)
    with path.open("rb") as f:
        check(f)


def data(z, leg, cut):
    prefix = "alchemtest/gmx/benzene/"+leg+"/"
    files = sorted(n for n in z.namelist() if n.startswith(prefix) and n.endswith("/dhdl.xvg.bz2"))
    sampled, windows, counts, derivatives = [], [], [], []
    grid = None
    for name in files:
        text = bz2.decompress(z.read(name)).decode("ascii")
        state = re.search(r"state (\d+): fep-lambda = ([0-9.]+)", text)
        labels = [float(x) for x in re.findall(r'legend ".*? to ([0-9.]+)"', text)]
        if state is None or "T = 300 (K)" not in text or "pV (kJ/mol)" not in text:
            raise ValueError("Unexpected GROMACS metadata")
        i, lam = int(state[1]), float(state[2])
        if labels[i] != lam or i in sampled or (grid is not None and grid != labels):
            raise ValueError("Inconsistent cross-energy labels")
        grid = labels
        x = np.loadtxt(io.StringIO(text), comments=("#", "@"))
        np.testing.assert_array_equal(x[:, 0], np.arange(0, 40001, 10))
        # Omit time, native dH/dlambda and the common pV term.
        cross = x[x[:, 0] >= cut, 2:-1]
        if cross.shape[1] != len(grid) or not np.all(np.isfinite(cross)):
            raise ValueError("Missing energy")
        np.testing.assert_allclose(cross[:, i], 0., atol=3.e-5)
        if leg == "VDW":
            # Two columns labelled 0.75. Only index 10 has a trajectory.
            np.testing.assert_allclose(cross[:, 10], cross[:, 11], rtol=0, atol=2.e-5)
        sampled.append(i)
        counts.append(len(cross))
        derivatives.append(x[x[:, 0] >= cut, 1]/RT)
        windows.append(cross)
    expected = list(range(5)) if leg == "Coulomb" else [i for i in range(17) if i != 11]
    if sampled != expected:
        raise ValueError("Unexpected set of sampled thermodynamic states")
    return (np.array(grid)[sampled], np.array(counts), np.vstack(windows)[:, sampled].T/RT,
            np.concatenate(derivatives))


def centered(x, counts):
    return np.concatenate([a-a.mean() for a in np.split(x, counts.cumsum()[:-1])])


def directional_check(u, counts, f, derivative):
    # Perturb the empirical mass in a direction conserving every state's
    # sample count. Resolve the nonlinear score equations at both signs.
    direction = centered(np.sign(derivative), counts)
    direction /= max(1., abs(direction).max())
    step = 1.e-4

    def difference(epsilon):
        weights = 1.+epsilon*direction

        def residual(x):
            v = (np.log(counts)+np.r_[0., x])[:, None]-u
            return (softmax(v, axis=0)@weights-counts)[1:]/counts[1:]

        sol = root(residual, f[1:], method="hybr", options={"xtol": 1.e-11})
        if np.max(abs(residual(sol.x))) > 1.e-10:
            raise ValueError("Perturbed MBAR fit is unresolved")
        return sol.x[-1]

    numerical = (difference(step)-difference(-step))/(2*step)
    np.testing.assert_allclose(numerical, direction@derivative, atol=1.e-7, rtol=1.e-7)
    return abs(numerical-direction@derivative)


def variances(derivative, counts, width):
    # Explicit lag products, independent of the C++ moving sum method.
    result = []
    for x in np.split(derivative, counts.cumsum()[:-1]):
        n = len(x)
        variance = x@x
        for lag in range(1, width):
            variance += 2*(1.-lag/width)*(x[lag:]@x[:-lag])
        result.append(n/(n-1)*variance)
    return np.array(result)


def solve(exe, grid, counts, u, native):
    k = len(grid)
    buf = io.StringIO()
    print(k, *counts, file=buf)
    np.savetxt(buf, u, fmt="%.17g")
    np.savetxt(buf, grid, fmt="%.17g")
    np.savetxt(buf, native, fmt="%.17g")
    output = subprocess.check_output([exe.resolve()], input=buf.getvalue(), text=True)
    return [np.fromstring(line, sep=" ") for line in output.splitlines()]


def compare(z, leg, exe, cut):
    from pymbar import MBAR
    grid, counts, u, native = data(z, leg, cut)
    k = len(grid)
    rows = solve(exe, grid, counts, u, native)
    f, diag, first, last = rows[:4]
    print(leg, "lambda", grid, "counts", counts)
    print("gap, residual, Newton steps, endpoint weight counts", diag)
    ref = MBAR(u, counts, solver_protocol="robust", relative_tolerance=1.e-12)
    np.testing.assert_allclose(f, ref.f_k, atol=5.e-9, rtol=0)
    np.testing.assert_allclose(diag[0], ref.compute_overlap()["scalar"], atol=1.e-9, rtol=0)
    np.testing.assert_allclose(diag[3:], ref.compute_effective_sample_number()[[0, -1]], rtol=1.e-9)
    for i, col in [(0, first), (-1, last)]:
        expected = np.add.reduceat(ref.W_nk[:, i], np.r_[0, counts.cumsum()[:-1]])
        np.testing.assert_allclose(col, expected, atol=1.e-10, rtol=0)
    # Solve in all states by an SVD pseudoinverse. Only differences of
    # free energies are identified. Center in each independent trajectory.
    q = ref.W_nk*counts[None, :]
    h = np.diag(counts)-q.T@q
    contrast = np.eye(k)[-1]-np.eye(k)[0]
    derivative = centered(-q@(np.linalg.pinv(h, rcond=1.e-9)@contrast), counts)
    cpp = centered(rows[-1], counts)
    np.testing.assert_allclose(cpp, derivative, atol=1.e-11, rtol=0)
    error = directional_check(u, counts, f, cpp)
    print("max PyMBAR f error, influence error, finite difference error",
          np.max(abs(f-ref.f_k)), np.max(abs(cpp-derivative)), error)
    print("decoupling free energy (kJ/mol)", RT*f[-1])
    if leg == "Coulomb" and cut == 0:
        # Full-trajectory comparison to alchemlyb's units example.
        np.testing.assert_allclose(RT*f[-1], 7.585673, atol=1.e-6, rtol=0)
    native_means = np.add.reduceat(native, np.r_[0, counts.cumsum()[:-1]])/counts
    trapezoid = np.diff(grid)@((native_means[1:]+native_means[:-1])/2.)
    np.testing.assert_allclose(rows[4], [trapezoid, f[-1]-trapezoid], atol=1.e-11, rtol=0)
    print("thermodynamic integration (kJ/mol)", RT*trapezoid)
    mass = .5*(np.r_[np.diff(grid), 0]+np.r_[0, np.diff(grid)])
    ti = np.repeat(mass/counts, counts)*centered(native, counts)
    variance = []
    for width, row in zip(WIDTHS, rows[5:-1], strict=True):
        contributions = variances(derivative, counts, width)
        total = contributions.sum()
        v_ti = variances(ti, counts, width).sum()
        v_diff = variances(derivative-ti, counts, width).sum()
        cov = .5*(total+v_ti-v_diff)
        se = np.sqrt([total, v_ti, v_diff])
        np.testing.assert_allclose(row, np.r_[width, se, cov, contributions],
                                   atol=2.e-11, rtol=1.e-8)
        i = contributions.argmax()
        print("width, SE (kJ/mol), largest variance contributor lambda and share",
              width, RT*np.sqrt(total), grid[i], contributions[i]/total)
        variance.append([total, v_ti, v_diff])
    return RT*np.r_[f[-1], trapezoid, f[-1]-trapezoid], np.array(variance)*RT**2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wheel", type=Path)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--start-ps", type=int, default=4010)
    args = parser.parse_args()
    if not 0 <= args.start_ps <= 38000 or args.start_ps % 10:
        raise ValueError("Use a saved time from 0 to 38000 ps in steps of 10")
    prepare(args.wheel, args.fetch)
    with zipfile.ZipFile(args.wheel) as z:
        a, va = compare(z, "Coulomb", args.exe, args.start_ps)
        b, vb = compare(z, "VDW", args.exe, args.start_ps)
    print("model hydration, kJ/mol (MBAR, TI, MBAR - TI)", -(a+b))
    print("SE by width assuming independent legs", np.sqrt(va+vb))


if __name__ == "__main__":
    main()
