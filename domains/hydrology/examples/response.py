"""Verify the five-second outlet comparison against quadrature and SciPy."""
import argparse
import io
from pathlib import Path
import subprocess

import numpy as np
from scipy.linalg import convolution_matrix
from scipy.optimize import minimize
from scipy.special import gammainc

N, K, DT = 120, 48, 5.
STORMS = (30, 50, 80)


def read(cache, nominal, spacing):
    data = np.loadtxt(cache/f"series-{nominal}-{spacing}-0.016-1.0.tsv")
    if data.shape != (N, 22) or not np.all(np.isfinite(data)):
        raise ValueError("Expected the checked street.py time series")
    np.testing.assert_array_equal(data[:, 0], DT*np.arange(1, N+1))
    return np.column_stack((1000/DT*data[:, 3:6].sum(axis=1), data[:, 15]))


def cascade():
    # Integrate over the unknown injection time inside the first bin.
    t, weights = np.polynomial.legendre.leggauss(24)
    z = DT*(np.arange(1, N+1)[:, None]-(1+t)/2)
    for a in range(1, 5):
        for b in DT*np.arange(1, 31):
            cdf = gammainc(a, z/b)@(weights/2)
            yield (a, b), np.diff(cdf, prepend=0.)


def solve(x, y, penalty):
    a = convolution_matrix(x, K)[:N]
    d = np.diff(np.eye(K), axis=0)
    gram = a.T@a + penalty*d.T@d
    linear = y@a

    def objective(w):
        return .5*(np.sum((a@w-y)**2)+penalty*np.sum((d@w)**2))

    opt = minimize(objective, np.full(K, 1/K), method="SLSQP", jac=lambda w: gram@w-linear,
                   bounds=[(0, 1)]*K, constraints=[{"type": "eq", "fun": lambda w: w.sum()-1,
                                                    "jac": lambda w: np.ones(K)}],
                   options={"ftol": 1.e-14, "maxiter": 2000})
    if not opt.success:
        raise ArithmeticError(opt.message)
    # Use SLSQP's positive support to solve an independent bordered system.
    keep = np.flatnonzero(opt.x > 1.e-7)
    p = len(keep)
    system = np.ones((p+1, p+1))
    system[:p, :p] = gram[np.ix_(keep, keep)]
    system[-1, -1] = 0
    w = np.zeros(K)
    w[keep] = np.linalg.solve(system, np.r_[linear[keep], 1])[:p]
    np.testing.assert_allclose(w, opt.x, atol=2.e-6, rtol=0)
    gradient = gram@w-linear
    if w.min() < -1.e-10 or w@gradient-gradient.min() > 1.e-9:
        raise ArithmeticError("invalid simplex optimum")
    return w


def run(cache, binary, spacing, save):
    cases = [read(cache, n, spacing) for n in STORMS]
    buf = io.StringIO()
    np.savetxt(buf, np.vstack(cases), fmt="%.17g")
    raw = subprocess.check_output([binary.resolve()], input=buf.getvalue(), text=True)
    lines = [np.fromstring(line, sep=" ") for line in raw.splitlines()]
    lag, shape, scale, penalty, rank, gap, error, rough = lines[0]
    kernel = lines[1]
    lo, hi, *deriv = lines[2]
    routed = np.array(lines[3:]).reshape(4, 3, N+2)
    train, y = cases[1].T
    np.testing.assert_allclose(penalty, .05*(train@train))
    ref = solve(train, y, penalty)
    np.testing.assert_allclose(kernel, ref, rtol=0, atol=2.e-10)
    np.testing.assert_allclose(rough, penalty*np.sum(np.diff(ref)**2))
    np.testing.assert_allclose(error, np.sum((np.convolve(train, ref)[:N]-y)**2))
    for offset in (.5*lo, .5*hi):
        np.testing.assert_allclose(kernel+offset*np.array(deriv), solve(train, y+offset, penalty),
                                   rtol=0, atol=2.e-9)

    def score(w):
        return np.linalg.norm(y-np.convolve(train, w)[:N])

    shift = min(range(K), key=lambda j: score(np.eye(K)[j]))
    candidate, nash = min(cascade(), key=lambda ab: score(ab[1]))
    if (shape, scale) != candidate or lag != DT*shift or gap > 1.e-9:
        raise ArithmeticError("calibration grid or gap mismatch")
    print("delay (s), reservoirs, scale (s), penalty, rank, gap", lines[0][:6])
    print("lag mean (s), bias interval (L/s), support, weight error",
          DT*(np.arange(K)@kernel), lo, hi, np.count_nonzero(kernel), np.max(np.abs(kernel-ref)))
    print("storm, measured and raw litres, MAEs, RMSEs, late litres")
    for i, (nominal, data) in enumerate(zip(STORMS, cases)):
        x, observed = data.T
        for m, w in enumerate(([1.], np.eye(K)[shift], nash, ref)):
            expected = np.convolve(x, w)
            after, tail, *out = routed[m, i]
            np.testing.assert_allclose(out, expected[:N], atol=1.e-10, rtol=0)
            np.testing.assert_allclose(after, DT*sum(expected[N:]), atol=2.e-9, rtol=0)
            np.testing.assert_allclose(DT*sum(x), after+tail+DT*sum(out), atol=2.e-9, rtol=0)
        pred = routed[:, i, 2:]
        dev = pred-observed
        print(nominal, DT*observed.sum(), DT*x.sum(), np.abs(dev).mean(axis=1),
              np.sqrt(np.mean(dev**2, axis=1)), routed[:, i, :2].sum(axis=1))
        if save:
            np.savetxt(cache/f"responses-{nominal}-{spacing}.tsv",
                       np.column_stack((DT*np.arange(1, N+1), observed, pred.T)), delimiter="\t",
                       header="seconds measured_Ls direct_Ls delay_Ls cascade_Ls empirical_Ls")
    return np.array(cases), routed, kernel


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--spacing", type=float, choices=(.1, .05), default=.1)
    parser.add_argument("--save", action="store_true")
    args = parser.parse_args()
    run(args.cache, args.exe, args.spacing, args.save)
