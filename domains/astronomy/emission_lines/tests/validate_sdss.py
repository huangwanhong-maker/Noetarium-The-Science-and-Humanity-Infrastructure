"""Optional blind SDSS DR17 fits and independent NumPy/SciPy verification."""

import argparse
from collections import defaultdict
import hashlib
import io
from pathlib import Path
import subprocess
import sys

import numpy as np
from scipy import optimize, special

sys.path.insert(0, str(Path(__file__).resolve().parents[4]))
from data.formats import fits


URL = ("https://dr17.sdss.org/sas/dr17/sdss/spectro/redux/26/"
       "spectra/lite/0266/spec-0266-51602-")
SHA256 = {
    "0015": "3266d109cf3d4de946366a75e3a40dbe140e48f9dda002e3c42e94fc0bd6ede8",
    "0001": "2cc165705a3eddbd68bc3daca83fdea2fbec0aab3708fea26284c137230fbf42",
}
C = 299792.458  # km/s throughout this reference calculation
STEP = C * np.log(10) * 1.e-4
REST = np.array([486.2683, 496.0295, 500.8240, 656.4614, 654.9859, 658.5268, 671.8294, 673.2678])
LINES = ("H_beta", "[O_III] 4959", "[O_III] 5007", "H_alpha",
         "[N_II] 6548", "[N_II] 6583", "[S_II] 6716", "[S_II] 6730")


def read_product(cache, fiber):
    path = cache / f"spec-{fiber}.fits"
    if path.exists():
        data = path.read_bytes()
    else:
        data = subprocess.check_output([
            "curl", "-fsSL", "--connect-timeout", "24", "--max-time", "90",
            "--retry", "4", "--retry-all-errors", f"{URL}{fiber}.fits",
        ])
    if hashlib.sha256(data).hexdigest() != SHA256[fiber]:
        raise ValueError(f"unexpected SDSS release or digest for {path}")
    hdus = fits.read(data)
    if [hdus[0].header[k] for k in ("PLATEID", "MJD", "FIBERID")] != [266, 51602, int(fiber)]:
        raise ValueError("unexpected observation")
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return hdus


def pixels(coadd, remove_pixel=False):
    # Reconstruct the native 10^-4 log10 Angstrom spacing. Individual
    # spectra have trimmed edges, so the plate origin can be misleading.
    loglam = coadd.values("LOGLAM")
    indices = np.rint(loglam * 1.e4)
    np.testing.assert_allclose(loglam, indices / 1.e4, atol=2.e-7, rtol=0)
    take = (indices >= 36721) & (indices < 38881)
    np.testing.assert_array_equal(indices[take], np.arange(36721, 38881))
    edges = .1 * 10 ** ((np.arange(36721, 38882) - .5) / 1.e4)
    density = 10 * coadd.values("FLUX")[take]
    ivar = coadd.values("IVAR")[take]
    sigma = coadd.values("WDISP")[take]
    bad = (coadd.column("AND_MASK")[take] != 0) | ~np.isfinite(density) | ~np.isfinite(ivar) | (ivar <= 0)
    if remove_pixel:
        sigma = np.sqrt(sigma**2 - 1 / 12)
    if np.any(~np.isfinite(sigma) | (sigma <= 0)):
        raise ValueError("invalid instrumental width")
    return np.column_stack((edges[:-1], edges[1:], np.where(bad, 0, density),
                            10 / np.sqrt(np.where(bad, 1, ivar)), 1000 * STEP * sigma, bad))


def run(binary, bins, group=0):
    src = io.StringIO()
    print(group, len(bins), file=src)
    np.savetxt(src, bins, fmt="%.17g %.17g %.17g %.17g %.17g %d")
    output = subprocess.check_output([str(binary.resolve()), "--sdss"], input=src.getvalue(), text=True)
    rows = defaultdict(list)
    for row in output.splitlines():
        name, *values = row.split()
        rows[name].append(list(map(float, values)))
    return {name: np.array(values) for name, values in rows.items()}


class Reference:
    """Separate solver working in detector pixel coordinates with a
    block projector, SciPy NNLS and two-dimensional simplex refinement.
    """

    def __init__(self, bins):
        lo, hi, y, error, inst, masked = bins.T.reshape(6, 18, 120)
        self.active = ~masked.astype(bool)
        self.weight = self.active / error
        self.width = hi - lo
        self.inst = inst / (1000 * STEP)
        start = np.arange(18)[:, None] * 120
        self.rest = (np.log10(10 * REST) * 10000 - 36721)[None, :] - start
        self.ix = np.arange(18)[:, None]
        # Any quadratic basis spans the same nuisance subspace. Use
        # bin-integrated monomials about the first edge, in nm.
        a = lo - lo[:, :1]
        b = hi - lo[:, :1]
        basis = np.stack((np.ones_like(a), (a+b)/2, (a*a+a*b+b*b)/3), axis=-1)
        self.q = np.linalg.qr(self.weight[:, :, None] * basis, mode="reduced")[0]
        self.y = self.project((self.weight * y)[..., None]).ravel()
        self.null = self.y @ self.y

    def project(self, a):
        residual = a - self.q @ (self.q.transpose(0, 2, 1) @ a)
        return residual[self.active]

    def templates(self, q, sigma):
        pos = self.rest + q / STEP
        clipped = np.clip(pos, 0, 119)
        left = np.minimum(clipped.astype(int), 118)
        frac = clipped - left
        width = ((1 - frac)*self.inst[self.ix, left] + frac*self.inst[self.ix, left+1])
        scale = np.hypot(width, sigma / STEP)
        edges = np.arange(121)[None, :, None] - .5
        cdf = special.ndtr((edges - pos[:, None, :]) / scale[:, None, :])
        line = np.diff(cdf, axis=1)
        raw = np.stack((line[:, :, 0], .25*line[:, :, 1]+.75*line[:, :, 2],
                        line[:, :, 3], .25*line[:, :, 4]+.75*line[:, :, 5],
                        line[:, :, 6], line[:, :, 7]), axis=-1)
        captured = raw[self.active].sum(axis=0)
        return self.project((self.weight/self.width)[:, :, None] * raw), captured

    def profile(self, qs):
        a, captured = self.templates(*qs)
        if min(captured) < .1:
            return np.inf, None
        flux, residual = optimize.nnls(a, self.y)
        return residual**2, flux

    def covariance(self, qs, flux):
        # Differentiate model columns numerically in km/s and (km/s)^2.
        # Include the positive fluxes, then restore the C++ units.
        q, s = qs
        a = self.templates(q, s)[0]
        d_q = (self.templates(q+.01, s)[0] - self.templates(q-.01, s)[0]) / .02
        d_v = (self.templates(q, np.sqrt(s*s+1))[0] - self.templates(q, np.sqrt(s*s-1))[0]) / 2
        design = np.column_stack((d_q @ flux, d_v @ flux, a[:, flux > 0]))
        convert = np.r_[1000., 1.e6, np.ones(np.count_nonzero(flux))]
        inverse = np.linalg.pinv(design)
        return (inverse @ inverse.T) * np.outer(convert, convert)

    def check(self, output):
        cells, rejected, rank, peak_gain, null = output["grid"][0]
        np.testing.assert_allclose(null, self.null, rtol=1.e-10)
        # Recompute every cell and independently choose the winning seed.
        qmax = C*np.log1p(.13)
        shifts = np.linspace(0, qmax, int(np.ceil(qmax/40))+1)
        widths = np.arange(0, 301, 60)
        grid = np.asarray([[self.profile((q, s))[0] for s in widths] for q in shifts])
        np.testing.assert_equal([cells, rejected, rank], [grid.size, np.isinf(grid).sum(), 0])
        np.testing.assert_allclose(peak_gain, self.null-grid.min(), atol=1.e-6, rtol=0)
        i, j = np.unravel_index(grid.argmin(), grid.shape)
        seed = np.array([shifts[i], widths[j]])
        simplex = seed + np.array([[0, 0], [12, 0], [0, 20]])
        objective = lambda x: self.profile(x)[0]
        solution = optimize.minimize(objective, seed, method="Nelder-Mead",
                                     bounds=((0, qmax), (0, 300)),
                                     options={"initial_simplex": simplex, "xatol": 1.e-5, "fatol": 1.e-8})
        if not solution.success:
            raise RuntimeError(solution.message)
        chi2, flux = self.profile(solution.x)
        np.testing.assert_allclose(output["fit"][0], [self.active.sum(), 54, chi2], rtol=1.e-9)
        np.testing.assert_allclose(output["flux"][:, 0], flux, atol=.0001, rtol=0)
        z, sigma, gain = output["peak"][0]
        delta = 1000*(np.array([C*np.log1p(z), sigma/1000]) - solution.x)
        np.testing.assert_allclose(delta, 0, atol=.08)
        for z_i, sigma_i, gain_i in output["peak"]:
            expected = self.null - objective((C*np.log1p(z_i), sigma_i/1000))
            np.testing.assert_allclose(gain_i, expected, atol=1.e-6, rtol=0)
        ref = self.covariance(solution.x, flux)
        error = np.sqrt(np.diag(ref))
        discrepancy = (output["covariance"].reshape(ref.shape)-ref) / np.outer(error, error)
        np.testing.assert_allclose(discrepancy, 0, atol=3.e-6)
        # Remove each feature in turn. Independently solve for all remaining
        # nonnegative family fluxes at both limits and at zero.
        columns = self.templates(C*np.log1p(z), sigma/1000)[0]
        for j, (lo, hi, penalty) in enumerate(output["conditional"]):
            others = np.delete(columns, j, axis=1)
            for value, expected in [(0, penalty), (lo, 1), (hi, 1)]:
                resid = optimize.nnls(others, self.y - value * columns[:, j])[1]
                np.testing.assert_allclose(resid**2 - chi2, expected, rtol=0, atol=1.e-6)
        # Re-profile every reported endpoint using SciPy's scalar minimizer.
        for k, (value, kind) in enumerate(output["limit"]):
            np.testing.assert_equal(kind, 0)
            if k < 2:
                fixed = C*np.log1p(value)
                fn = lambda x: objective((fixed, x))
                bounds = (0., 300.)
            else:
                fn = lambda x: objective((x, value/1000))
                bounds = (solution.x[0]-250, solution.x[0]+250)
            edge = optimize.minimize_scalar(fn, bounds=bounds, method="bounded")
            np.testing.assert_allclose(edge.fun-chi2, 1., atol=.0001)
        print(f"  SciPy offset {delta[0]:+.4g}, {delta[1]:+.4g} m/s, "
              f"max normalized covariance difference {np.max(np.abs(discrepancy)):.3g}")


def validate(args, fiber):
    hdus = read_product(args.cache, fiber)
    bins = pixels(fits.named(hdus, "COADD"))
    result = run(args.binary, bins)
    z, sigma, gain = result["peak"][0]
    alias_gap = gain - result["peak"][1, 2]
    print(f"SDSS 0266-51602-{fiber}  z={z:.9f}  sigma={sigma/1000:.3f} km/s  "
          f"chi2={result['fit'][0,2]:.3f}  gap={alias_gap:.3f}")
    if not args.no_scipy_grid:
        Reference(bins).check(result)
    # Open the pipeline references only after the independent fits.
    obj = fits.named(hdus, "SPECOBJ")
    obs = fits.named(hdus, "SPZLINE")
    zref = obj.values("Z")[0]
    dv = C * (np.log1p(z) - np.log1p(zref))
    print(f"  SDSS Z={zref:.9f}, offset {dv:+.3f} km/s")
    if obj.column("ZWARNING")[0] != 0 or abs(dv) > 10:
        raise AssertionError("catalog comparison failed")
    names = list(obs.column("LINENAME"))
    indices = [names.index(name) for name in LINES]
    np.testing.assert_allclose(obs.values("LINEWAVE")[indices]/10, REST, atol=.00006, rtol=0)
    fluxes = obs.values("LINEAREA")[indices]
    catalog = np.array([fluxes[0], fluxes[1:3].sum(), fluxes[3], fluxes[4:6].sum(), *fluxes[6:]])
    print("  local family fluxes ", result["flux"][:, 0].round(2))
    print("  SDSS family fluxes  ", catalog.round(2))
    if fiber == "0015":
        blue, red = (run(args.binary, bins, group=k)["peak"][0, 0] for k in (1, 2))
        print(f"  split identifications   blue z={blue:.9f}, red z={red:.9f}")
        if abs(C * (np.log1p(red)-np.log1p(blue))) > 12:
            raise AssertionError("blue and red identifications disagree")
        corrected = run(args.binary, pixels(fits.named(hdus, "COADD"), remove_pixel=True))
        print(f"  remove pixel variance   sigma={corrected['peak'][0, 1]/1000:.3f} km/s")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--no-scipy-grid", action="store_true", help="only compare C++ results and SDSS products")
    args = parser.parse_args()
    for fiber in SHA256:
        validate(args, fiber)


if __name__ == "__main__":
    main()
