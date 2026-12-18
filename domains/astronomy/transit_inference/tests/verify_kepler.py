"""Reproduce the Q0/Q1 TrES-2b experiment with MAST observations.

Credit: NASA's Kepler mission and the Mikulski Archive for Space Telescopes
at STScI, Kepler LC+SC Q0-Q17, https://doi.org/10.17909/T9488N.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys

import batman
import numpy as np
from scipy.linalg import cholesky, solve_triangular
from scipy.optimize import least_squares
from scipy.special import roots_legendre

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "data"))
from formats import fits  # noqa: E402

URL = "https://archive.stsci.edu/missions/kepler/lightcurves/0114/011446443/"
RECORDS = [
    ("kplr011446443-2009131110544_slc.fits",
     "59b07da04f518c15ac91f71504c4eaab743b996a0f45ab577a48f2c014644f61"),
    ("kplr011446443-2009166043257_llc.fits",
     "10bfca91bdd928deda2e638de7a27cdc940b879452408a96b5be6146944639e9"),
]
SEED = np.array([125.2336, 2.47061, .128, .84, 8.])


def read(cache, index):
    name, expected = RECORDS[index]
    file = cache / name
    if file.exists():
        body = file.read_bytes()
    else:
        body = subprocess.check_output(["curl", "--fail", "--silent", "--show-error",
                                        "--location", "--proto", "=https", "--retry", "2",
                                        "--connect-timeout", "10", "--max-time", "60", URL + name])
    if hashlib.sha256(body).hexdigest() != expected:
        raise ValueError(f"{name} failed SHA-256")
    hdus = fits.read(body)
    if any(h.verify()["checksum"] is not True for h in hdus):
        raise ValueError(f"{name} failed a FITS HDU checksum")
    if not file.exists():
        file.write_bytes(body)
    tab = hdus[1]
    h = tab.header
    if (hdus[0].header["KEPLERID"] != 11446443 or hdus[0].header["QUARTER"] != index
            or h["TIMESYS"] != "TDB" or h["TIMEPIXR"] != .5
            or h["BJDREFI"] + h["BJDREFF"] != 2454833):
        raise ValueError("Unexpected observation metadata")
    t, y, dy = (tab.values(key) for key in ["TIME", "PDCSAP_FLUX", "PDCSAP_FLUX_ERR"])
    good = ((tab.column("SAP_QUALITY") == 0) & np.isfinite(t) & np.isfinite(y)
            & np.isfinite(dy) & (dy > 0))
    t, y, dy = t[good], y[good], dy[good]
    # One box covering first integration start to final integration end.
    width = h["TIMEDEL"] - (h["FRAMETIM"] - h["INT_TIME"]) / 86400
    level = np.median(y)
    event = np.rint((t - SEED[0]) / SEED[1])
    selected = abs(t - (SEED[0] + event * SEED[1])) <= .18
    rows = np.column_stack((event + 1, t, np.full_like(t, width), y / level, dy / level))
    print(f"Q{index}  {len(t)} good, {selected.sum()} selected, width {width*86400:.3f} s")
    return rows[selected]


def kernels():
    for jitter in (0, 20, 50, 100):
        yield jitter, 0, 1
        for sd in (25, 50, 100, 200):
            for days in (.005, .02, .08):
                yield jitter, sd, days


class Dense:
    """Explicit dense covariance, factored independently for each segment."""

    def __init__(self, rows, params):
        jitter, amplitude, scale = params
        self.rows = rows
        self.parts = []
        self.design_logdet = self.logdet = 0.
        for segment in np.unique(rows[:, 0]):
            use = rows[:, 0] == segment
            _, t, width, y, error = rows[use].T
            x = width / scale
            # Equal box durations within this segment.
            v = 2 * (x + np.expm1(-x)) / x**2
            a = np.sinh(.5 * x) / (.5 * x)
            separation = np.abs(np.subtract.outer(t, t))
            k = np.outer(a, a) * np.exp(-separation / scale)
            np.fill_diagonal(k, v)
            covariance = k * (amplitude * 1e-6)**2 + np.diag(error**2 + (1e-6*jitter)**2)
            lower = cholesky(covariance, lower=True)
            phase = 2 * (t - t.min()) / np.ptp(t) - 1
            design = np.column_stack((np.ones(len(t)), phase))
            q, r = np.linalg.qr(solve_triangular(lower, design, lower=True))
            self.logdet += 2 * np.log(lower.diagonal()).sum()
            self.design_logdet += 2 * np.log(abs(r.diagonal())).sum()
            self.parts.append((use, lower, q))

    def project(self, mean):
        answer = []
        shifted = self.rows[:, 3] - mean
        for use, lower, q in self.parts:
            z = solve_triangular(lower, shifted[use], lower=True, check_finite=False)
            answer.append(z - q @ (q.T @ z))
        return np.concatenate(answer)

    def restricted(self):
        r = self.project(1.)
        m = len(r) - 2 * len(self.parts)
        return -.5 * (r @ r + m * np.log(2*np.pi) + self.logdet + self.design_logdet)


class Reference:
    def __init__(self, data, order, limb, dilution):
        self.limb = limb
        self.data = data
        self.dilution = dilution
        nodes, weights = roots_legendre(order)
        self.times = (data.rows[:, 1, None] + .5 * data.rows[:, 2, None] * nodes).ravel()
        self.weights = weights / 2

    def __call__(self, parameters):
        t0, period, ratio, b, axis = parameters
        p = batman.TransitParams()
        p.t0, p.per, p.rp, p.a = t0, period, ratio, axis
        p.inc = np.rad2deg(np.arccos(b / axis))
        p.ecc, p.w = 0., 90.
        p.limb_dark, p.u = "quadratic", self.limb
        model = batman.TransitModel(p, self.times)
        y = model.light_curve(p).reshape(-1, len(self.weights)) @ self.weights
        return self.data.project(self.dilution + (1-self.dilution) * y)


def derivative(function, x, steps):
    return np.array([(function(x + dx) - function(x - dx)) / (2*h)
                     for dx, h in zip(np.diag(steps), steps)]).T


def limb_reference(fixed, planet, dilution):
    # Evaluate three analytic batman curves, then integrate independently
    # over sqrt(q1),q2 with an unpartitioned tensor-product rule.
    a, b, c = [Reference(fixed, 10, limb, dilution)(planet)
               for limb in ([0., 0.], [0., 1.], [2., -1.])]
    u, v = b-a, c-a
    uv = np.column_stack((u, v))
    optimum = np.linalg.lstsq(uv, -a, rcond=None)[0]
    raw = optimum / [5/6, .5]
    raw /= raw.sum() + 1-optimum.sum()
    if np.any(raw < 0) or raw.sum() > 1:
        raise ValueError("Expected an interior limb optimum in this example")
    best = a + uv @ optimum
    chi2 = best @ best
    shape = uv.T @ uv
    nodes, weights = roots_legendre(1200)
    s, t = .5 + .5*nodes[:, None], .5 + .5*nodes[None, :]
    u1, u2 = 2*s*t, s*(1-2*t)
    total = 1-u1/3-u2/6
    db = (.5*u1+u2)*(5/6)/total - optimum[0]
    dc = .25*u1/total - optimum[1]
    delta = shape[0, 0]*db**2 + 2*shape[0, 1]*db*dc + shape[1, 1]*dc**2
    w = .5 * s * np.outer(weights, weights) * np.exp(-.5*delta)
    z = w.sum()
    w /= z
    m1, m2 = (u1*w).sum(), (u2*w).sum()
    return np.array([chi2, raw.sum()**2, raw[1]/raw.sum(), np.log(z), m1, m2,
                     ((u1-m1)**2*w).sum(), ((u1-m1)*(u2-m2)*w).sum(), ((u2-m2)**2*w).sum()])


def check(fixed, long, limb, dilution, line):
    # The Python optimization starts from the same approximation to the
    # ephemeris, using a different transit model and optimizer.
    converged, _, rank, *fit = line("fit")
    if not converged or rank != 5:
        raise ValueError("Rank deficient fit")
    observed = np.array(fit[:5])
    c = line("cov").reshape(5, 5)
    sigma = np.sqrt(c.diagonal())
    function = Reference(fixed, 10, limb, dilution)
    steps = np.array([2e-6, 2e-6, 8e-6, 4e-5, 7e-4])
    result = least_squares(function, SEED, jac=lambda x: derivative(function, x, steps),
                           bounds=([125.2236, 2.469, .10, .70, 6.],
                                   [125.2436, 2.472, .16, .96, 10.]),
                           ftol=1.e-11, xtol=1.e-13, x_scale="jac")
    if not result.success:
        raise ValueError(result.message)
    x = result.x
    reference_cov = np.linalg.inv(result.jac.T @ result.jac)
    chi2 = 2 * result.cost
    log_like = -.5 * (chi2 + len(fixed.rows)*np.log(2*np.pi) + fixed.logdet)
    error = np.max(abs((observed - x) / sigma))
    np.testing.assert_allclose(error, 0., atol=.005)
    np.testing.assert_allclose((c-reference_cov)/np.outer(sigma, sigma), 0., atol=.005)
    np.testing.assert_allclose(fit[-2:], [chi2, log_like], rtol=0, atol=.04)
    posterior = line("limb")
    reference = limb_reference(fixed, observed, dilution)
    np.testing.assert_allclose(posterior, reference, rtol=.002, atol=2e-6)
    test = line("test")
    light = Reference(long, 320, limb, dilution)
    midpoints = Reference(long, 1, limb, dilution)
    r = light(x)
    middle = midpoints(x)
    timing = np.array([1., 16., 0., 0., 0.])
    np.testing.assert_allclose(test[2:4], [r @ r, middle @ middle], rtol=.001)
    np.testing.assert_allclose(test[-1], timing @ reference_cov @ timing, rtol=.001)

    # Leave the projected baseline coordinates in observation space.
    # The directions spanned by the baseline have unit variance and zero
    # residual, so the quadratic form and log determinant are unchanged.
    pred = line("predict")
    j = derivative(light, x, .02 * np.sqrt(reference_cov.diagonal()))
    total = np.eye(len(r)) + j @ reference_cov @ j.T
    score = r @ np.linalg.solve(total, r)
    shift = -reference_cov @ j.T @ np.linalg.solve(total, r)
    revised = light(x + shift)
    np.testing.assert_allclose(pred[0], len(r)-2*len(long.parts))
    np.testing.assert_allclose(pred[1:3], [score, np.linalg.slogdet(total)[1]], rtol=.003)
    np.testing.assert_allclose((pred[3:-1]-shift)/sigma, 0, atol=.01)
    np.testing.assert_allclose(pred[-1], revised @ revised, rtol=.003)
    print(f"limb={limb}  dilution={dilution:.6f}  largest fit discrepancy={error:.6g} SD")
    print("  epoch, period, k, b, a/R*", observed)
    print("  local SD", sigma)
    print("  conditional limb means", posterior[4:6], f"log fraction {posterior[3]:.5f}")
    print(f"  Q0 chi2 {fit[-2]:.3f}  Q1 integrated {test[2]:.3f}, midpoint {test[3]:.3f}")
    print(f"  Q1 predictive {pred[1]:.3f} / {pred[0]:.0f}  "
          f"log determinant correction {pred[2]:.4f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    samples = [read(args.cache, i) for i in range(2)]
    records = [f"{i} {int(s)} {t} {w} {y} {dy}\n" for i, data in enumerate(samples)
               for s, t, w, y, dy in data]
    result = subprocess.run([args.binary.resolve(), "--kepler"], check=True, text=True,
                            input=str(len(records)) + "\n" + "".join(records),
                            stdout=subprocess.PIPE)
    stream = iter(result.stdout.splitlines())

    def line(label):
        prefix, *fields = next(stream).split()
        if prefix != label:
            raise ValueError(f"Expected {label}, got {prefix}")
        return np.asarray(fields, dtype=float)

    fits = []
    for data in samples:
        count, best, *scores = line("grid")
        quiet = data[abs(data[:, 1] - (SEED[0] + SEED[1]*(data[:, 0]-1))) > .05]
        reference = np.array([Dense(quiet, kernel).restricted() for kernel in kernels()])
        index = np.argmax(reference)
        np.testing.assert_allclose([count, best], [len(quiet), index])
        np.testing.assert_allclose(scores, reference, rtol=0, atol=2e-7)
        selected = list(kernels())[index]
        print("jitter and GP SD (ppm), timescale (days)", selected,
              f"  restricted difference {reference[index]-reference[0]:.4f}")
        fits.append(Dense(data, selected))
    for limb, dilution in (([.4, .26], 0.), ([.52, .06], 0.), ([.52, .06], 1-1/1.04246)):
        check(*fits, limb, dilution, line)
    if next(stream, None) is not None:
        raise ValueError("Unexpected trailing results")
    print("Verified noise grids, fits, covariance and the Q1 comparison.")


if __name__ == "__main__":
    main()
