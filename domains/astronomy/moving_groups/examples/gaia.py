"""Reproduce the Pleiades case using Gaia DR3 and the candidate list of Li et al.

The optional --fetch downloads two public tables. Keep source IDs as integers.
The NumPy reference uses full covariance matrices in observed coordinates.
See ../README.md for credits, units, survey selection and interpretation.
"""

import argparse
import csv
from hashlib import sha256
import io
from pathlib import Path
import subprocess

import numpy as np


ADQL = (
    "SELECT source_id,ra,dec,parallax,parallax_error,pmra,pmdec,pmra_error,pmdec_error,"
    "parallax_pmra_corr,parallax_pmdec_corr,pmra_pmdec_corr,radial_velocity,"
    "radial_velocity_error,ruwe,phot_g_mean_mag,astrometric_params_solved "
    "FROM gaiadr3.gaia_source WHERE 1=CONTAINS(POINT('ICRS',ra,dec),"
    "CIRCLE('ICRS',56.75,24.12,5)) AND parallax BETWEEN 6.7 AND 8.2 AND ruwe<1.4 "
    "AND parallax_over_error>=30 AND pmra BETWEEN 9 AND 31 AND pmdec BETWEEN -56 AND -34 "
    "ORDER BY source_id"
)
FIELDS = ("ra", "dec", "parallax", "pmra", "pmdec", "parallax_error", "pmra_error", "pmdec_error",
          "parallax_pmra_corr", "parallax_pmdec_corr", "pmra_pmdec_corr", "radial_velocity",
          "radial_velocity_error")
TAP = "https://gea.esac.esa.int/tap-server/tap/sync"
CATALOGUE = "https://zenodo.org/records/6336049/files/Pleiades.csv"


def table(path, url, digest, fetch, args=()):
    if path.is_file():
        raw = path.read_bytes()
    elif fetch:
        raw = subprocess.check_output([
            "curl", "--fail", "--location", "--silent", "--show-error", "--proto", "=https",
            "--max-time", "180", "--retry", "2", "--get", url, *args])
    else:
        raise FileNotFoundError(f"Missing {path}. Add --fetch to obtain the public tables.")
    if sha256(raw).hexdigest() != digest:
        raise ValueError(f"SHA-256 mismatch for {path.name}. Inspect the returned data and query before reuse.")
    if not path.is_file():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
    return list(csv.DictReader(io.StringIO(raw.decode("utf-8-sig"))))


def selection(cache, fetch):
    candidates = table(cache / "Pleiades.csv", CATALOGUE,
                       "a7be3427a56369ba97753801e58edb80056e4917f1e4973750f7ffd3709d55ba", fetch)
    survey = table(cache / "GaiaDR3.csv", TAP,
                   "ab273369cc452a6f38d53ad825550bfd90c4168bf362a4a28b49881334242be7", fetch,
                   ["--data-urlencode", "REQUEST=doQuery", "--data-urlencode", "LANG=ADQL",
                    "--data-urlencode", "FORMAT=csv", "--data-urlencode", "QUERY=" + ADQL])
    members = {int(item["Gaia_ID"]): item for item in candidates}
    if len(members) != 1407 or len(survey) != 1248:
        raise ValueError("Unexpected catalogue size")
    rows, ids = [], []
    for star in survey:
        identifier = int(star["source_id"])
        if identifier not in members:
            continue
        other = members[identifier]
        for label in ("ra", "dec"):
            if abs(float(star[label]) - float(other[label])) > 1e-9:
                raise ValueError(f"Coordinates changed for source {identifier}")
        if bool(star["radial_velocity"]) != bool(star["radial_velocity_error"]):
            raise ValueError("Incomplete radial pair")
        ids.append(identifier)
        rows.append([float(star[field]) for field in FIELDS[:-2]] +
                    [float(star[field] or 0) for field in FIELDS[-2:]])
    data = np.array(rows)
    if ids != sorted(set(ids)) or len(ids) != 1127 or np.sum(data[:, -1] > 0) != 424:
        raise ValueError("Unexpected duplicate, row count or spectroscopic support")
    return ids, data


def run(executable, mode, cells, ids, data):
    text = "".join(str(key) + " " + " ".join(format(x, ".17g") for x in row) + "\n"
                   for key, row in zip(ids, data))
    out = subprocess.check_output([executable, mode, str(cells)], input=text, text=True).splitlines()
    if [int(row.split()[1]) for row in out[3:]] != ids:
        raise AssertionError("Changed identifier order")
    summary, parameters, covariance = [np.array(r.split()[1:], float) for r in out[:3]]
    posterior = np.array([line.split()[2:] for line in out[3:]], float)
    return summary, parameters, covariance.reshape(9, 9), posterior


def basis(ra, dec):
    a, d = np.deg2rad([ra, dec])
    r = np.array([np.cos(d)*np.cos(a), np.cos(d)*np.sin(a), np.sin(d)])
    e = np.array([-np.sin(a), np.cos(a), 0.])
    return r, e, np.cross(r, e)


SIGHT = basis(56.75, 24.12)[0]
CENTRE = SIGHT*(1000/7.4)


def check(mode, result, data, cells):
    """Independently integrate raw Gaussian blocks, with a direct inverse and determinant."""
    summary, theta, cov, posterior = result
    spectroscopy = mode in ("joint", "expansion")
    prior_sd = np.array([0., 0., 0., 0., .02, .02, .02, .02, .2])
    if not spectroscopy:
        prior_sd[8] = 0
    if mode == "fixed":
        prior_sd[:] = 0
    precision = np.zeros(9)
    precision[prior_sd > 0] = 1/prior_sd[prior_sd > 0]**2
    active = np.flatnonzero((np.arange(9) < 3) | (precision > 0) |
                            ((np.arange(9) == 3) & (mode == "expansion")))
    loglike = 0.
    info = np.diag(precision)
    score = -precision*theta
    grid = 5.9 + (np.arange(cells) + .5)*3/cells
    prior = np.exp(-.5*((grid - 7.4)/.3)**2)
    prior /= prior.sum()
    comparison = []
    gradients = []
    conditional = []
    for ra, dec, plx, ma, md, sp, sa, sd, ca, cd, cab, rv, sr in data:
        have_rv = bool(spectroscopy and sr > 0)
        size = 4 if have_rv else 3
        r, east, north = basis(ra, dec)
        obs = np.array([plx, ma, md, rv])[:size]
        C = np.array([[sp*sp, ca*sp*sa, cd*sp*sd, 0],
                      [ca*sp*sa, sa*sa, cab*sa*sd, 0],
                      [cd*sp*sd, cab*sa*sd, sd*sd, 0],
                      [0, 0, 0, sr*sr]])[:size, :size]
        # Product over latent depth, 3D dispersion and, if present, radial contamination.
        q = np.tile(grid, 4 if have_rv else 2)
        std = np.repeat([.55, 8.]*(2 if have_rv else 1), cells)
        extra = np.repeat([0., 0., 30., 30.] if have_rv else [0., 0.], cells)
        weights = np.tile(np.r_[.95*prior, .05*prior], 2 if have_rv else 1)
        if have_rv:
            weights *= np.where(extra == 0, .9, .1)
        scale = q*(365.25*86400)/149597870.7
        X = np.zeros((len(q), size, 9))
        X[:, 0, 4] = 1
        for j, axis in enumerate((east, north), start=1):
            X[:, j, :3] = scale[:, None]*axis
            X[:, j, 3] = -scale*(CENTRE @ axis)
            X[:, j, 5:8] = np.cross(r, axis)
        rv_design = np.zeros((len(q), 9))
        rv_design[:, :3] = r
        rv_design[:, 3] = 1000/q - r @ CENTRE
        if have_rv:
            X[:, 3] = rv_design
            X[:, 3, 8] = 1
        diff = obs[None, :] - X @ theta
        diff[:, 0] -= q
        V = np.broadcast_to(C, (len(q), size, size)).copy()
        V[:, 1, 1] += (std*scale)**2
        V[:, 2, 2] += (std*scale)**2
        if have_rv:
            V[:, 3, 3] += std**2 + extra**2
        inv = np.linalg.inv(V)
        logp = np.log(weights) - .5*(size*np.log(2*np.pi) + np.linalg.slogdet(V)[1]
                                     + np.einsum("ni,nij,nj->n", diff, inv, diff))
        normalizer = np.logaddexp.reduce(logp)
        loglike += normalizer
        w = np.exp(logp - normalizer)
        # Expected complete curvature minus covariance of the conditional scores.
        sc = np.einsum("nji,nj->ni", inv @ X, diff)
        mean_score = w @ sc
        score += mean_score
        delta = sc - mean_score
        info += (X.reshape(-1, 9).T @ ((inv @ X)*w[:, None, None]).reshape(-1, 9)
                 - delta.T @ (w[:, None]*delta))
        def moments(values, variances=0):
            center = w @ values
            return [center, np.sqrt(w @ ((values - center)**2 + variances))]
        expectation = rv_design @ theta
        slope = rv_design.copy()
        variance = std**2
        if have_rv:
            gain = std**2/V[:, 3, 3]
            expectation += gain*diff[:, 3]
            slope -= gain[:, None]*X[:, 3]
            variance = (1 - gain)*std**2
        values = np.column_stack((q, 1000/q, expectation))
        centered = values - w @ values
        within = centered.T @ (w[:, None]*centered)
        within[2, 2] += w @ variance
        conditional.append(within)
        derivative = centered.T @ (w[:, None]*delta)
        derivative[2] += w @ slope
        gradients.append(derivative[:, active])
        comparison.append(moments(q) + moments(1000/q) + [w @ (std > 1), w @ (extra > 0)]
                          + moments(expectation, variance) + list(within[np.triu_indices(3, 1)]))
    ref = info[np.ix_(active, active)]
    np.linalg.cholesky(ref)
    local = np.linalg.inv(ref)
    step = np.sqrt(score[active] @ local @ score[active])
    objective = loglike - .5*np.sum(precision*theta**2)
    np.testing.assert_allclose(summary[:2], [loglike, objective], atol=5e-8, rtol=0)
    np.testing.assert_allclose(cov[np.ix_(active, active)], local, rtol=3e-7, atol=3e-10)
    np.testing.assert_allclose(posterior[:, :11], comparison, rtol=5e-9, atol=5e-10)
    J = np.asarray(gradients)
    total = np.asarray(conditional) + (J @ local) @ np.swapaxes(J, 1, 2)
    i, j = np.triu_indices(3)
    np.testing.assert_allclose(posterior[:, 11:], total[:, i, j], rtol=5e-8, atol=5e-10)
    if not step <= 1.1e-5:
        raise AssertionError("Independent normalized score exceeds convergence threshold")
    print(f"  full-covariance check   normalized score {step:.3g}   "
          f"|log likelihood difference| {abs(summary[0] - loglike):.3g}")


def report(executable, ids, data):
    for mode in ("fixed", "sky", "depth", "dispersion", "joint", "expansion"):
        result = run(executable, mode, 320, ids, data)
        summary, theta, cov, posterior = result
        central = theta[:3] @ SIGHT
        error = np.sqrt(SIGHT @ cov[:3, :3] @ SIGHT)
        print(f"{mode:9} central radial {central:.6f} +/- {error:.6f} km/s   "
              f"offset {theta[4]:+.6f} mas   iterations {int(summary[3])}")
        if mode == "sky":
            for cutoff in (np.inf, 2.):
                mask = (data[:, -1] > 0) & (data[:, -1] <= cutoff)
                diff = data[mask, -2] - posterior[mask, 6]
                print(f"  held out {mask.sum()}   median residual {np.median(diff):+.6f}   "
                      f"median absolute residual {np.median(abs(diff)):.6f}   "
                      f"RMS {np.sqrt(np.mean(diff**2)):.6f} km/s")
            print(f"  median parallax SD   measured {np.median(data[:, 5]):.6f}   "
                  f"conditional {np.median(posterior[:, 1]):.6f}   "
                  f"with shared errors {np.median(np.sqrt(posterior[:, 11])):.6f} mas")
            refined = run(executable, mode, 640, ids, data)
            np.testing.assert_allclose(refined[1], theta, rtol=0, atol=1e-7)
            np.testing.assert_allclose(refined[2], cov, rtol=0, atol=1e-7)
            np.testing.assert_allclose(refined[3][:, :2], posterior[:, :2], rtol=0, atol=1e-6)
            print(f"  grid refinement   maximum parameter change {max(abs(theta - refined[1])):.3g}")
        if mode == "expansion":
            print(f"  H {theta[3]:+.7f} +/- {np.sqrt(cov[3, 3]):.7f} km/s/pc   "
                  f"{sum(posterior[:, 5] > .5)} radial broad probabilities above half")
        if mode in ("sky", "expansion"):
            check(mode, result, data, 320)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--fetch", action="store_true", help="Download missing tables using curl")
    args = parser.parse_args()
    report(str(args.executable.resolve()), *selection(args.cache, args.fetch))
