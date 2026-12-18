"""Independent late-time distances and profile fits, using Astropy and SciPy.

Run with OPENBLAS_NUM_THREADS=1 for faster small least squares problems.
Real-data checks read existing releases without copying any observations.
"""
from pathlib import Path
import sys

import numpy as np
from astropy.cosmology import w0waCDM
from scipy.linalg import cholesky, solve_triangular
from scipy.optimize import minimize, minimize_scalar


def distances(shape, z):
    matter, curvature, w0, wa = shape
    model = w0waCDM(H0=70., Om0=matter, Ode0=1 - matter - curvature, w0=w0, wa=wa, Tcmb0=0.)
    dm = (model.comoving_transverse_distance(z) / model.hubble_distance).value
    dh = model.inv_efunc(z)
    return dm, dh, np.cbrt(z * dm**2 * dh)


def profile(residual, columns, factor):
    y = solve_triangular(factor, residual, lower=True)
    design = solve_triangular(factor, columns, lower=True)
    coeff = np.linalg.lstsq(design, y, rcond=None)[0]
    error = y - design @ coeff
    return np.array([error @ error, *coeff])


def bao(cache):
    root = cache / "desi-dr2-bao"
    z, observed, kinds = np.loadtxt(root / "mean.txt", dtype=str).T
    z, observed = z.astype(float), observed.astype(float)
    factor = cholesky(np.loadtxt(root / "covariance.txt"), lower=True)
    groups = z[:, None] == np.unique(z)[None, :]

    def evaluate(shape, split=False):
        dm, dh, dv = distances(shape, z)
        template = np.where(kinds == "DM_over_rs", dm, np.where(kinds == "DH_over_rs", dh, dv))
        return profile(observed, template[:, None] * (groups if split else 1), factor)
    return evaluate


def candles(cache):
    root = cache / "pantheon-plus"
    with (root / "pantheon-plus.dat").open() as stream:
        header = stream.readline().split()
        z, hel, mag = np.loadtxt(stream, usecols=[header.index(s) for s in ("zHD", "zHEL", "m_b_corr")]).T
    cov = np.loadtxt(root / "pantheon-plus-stat-sys.cov", skiprows=1).reshape(len(z), len(z))
    mask = z > .01
    cov = cov[np.ix_(mask, mask)]
    factor = cholesky((cov + cov.T) / 2, lower=True)
    z, hel, mag = z[mask], hel[mask], mag[mask]
    columns = np.stack([np.ones_like(z), 5*np.log10(1 + z)], axis=1)

    def evaluate(shape, drift=False):
        dm, _, _ = distances(shape, z)
        return profile(mag - 5*np.log10((1 + hel)*dm), columns[:, :2 if drift else 1], factor)
    return evaluate


def main():
    outputs = Path(__file__).parent / "fixtures"
    shapes = [(.3, 0., -1., 0.), (.33, -.12, -.79, -.92), (.22, .15, -1.2, .74)]
    rows = []
    for shape in shapes:
        for z in (.001, .39, .95, 2.33):
            rows.append([*shape, z, *distances(shape, z)])
    np.savetxt(outputs / "late-universe.txt", rows, fmt="%.16g")

    if len(sys.argv) == 1:
        return
    cache = Path(sys.argv[1])
    ruler, candle = bao(cache), candles(cache)
    rows = []
    for shape in shapes:
        rows.append([*shape, *ruler(shape), *ruler(shape, True), *candle(shape), *candle(shape, True)])
    np.savetxt(outputs / "distance-profiles.txt", rows, fmt="%.16g")

    def flat(om):
        return (om, 0., -1., 0.)
    for name, chi in [("BAO", lambda shape: ruler(shape)[0]),
                      ("AP", lambda shape: ruler(shape, True)[0]),
                      ("SN", lambda shape: candle(shape)[0]),
                      ("joint", lambda shape: ruler(shape)[0] + candle(shape)[0]),
                      ("drift", lambda shape: ruler(shape)[0] + candle(shape, True)[0])]:
        result = minimize_scalar(lambda x: chi(flat(x)), method="bounded", bounds=(.1, .6),
                                 options={"xatol": 1e-9})
        print(name, result.x, result.fun, "scales", ruler(flat(result.x)), candle(flat(result.x), True))
    for drift in (False, True):
        def joint(x):
            shape = x[0], 0., x[1], x[2]
            return ruler(shape)[0] + candle(shape, drift)[0]
        result = minimize(joint, [.3, -.8, -.7], method="Nelder-Mead",
                          options={"fatol": 1e-9, "xatol": 1e-7})
        print("flat CPL, drift =", drift, result.success, result.x, result.fun)
    for ids in [(0, 1), (0, 1, 2, 3)]:
        def curved(x):
            shape = np.array([.3, .0, -1., 0.])
            shape[list(ids)] = x
            return ruler(shape)[0] + candle(shape)[0]
        result = minimize(curved, [.3, -.05, -.8, -.7][:len(ids)], method="Nelder-Mead",
                          options={"fatol": 1e-9, "xatol": 1e-7})
        print("curved", result.success, result.x, result.fun)


if __name__ == "__main__":
    main()
