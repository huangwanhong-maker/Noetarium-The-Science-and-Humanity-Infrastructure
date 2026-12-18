"""Check the LVK O1-O4a isotropic background spectra in LIGO-G2502630-v1.

NumPy and SciPy references are independent of the C++ fit. See ../README.md
for data credits, masking conventions, units and interpretation.
"""
import argparse
import hashlib
import io
from pathlib import Path
import shutil
import subprocess
import tempfile

import numpy as np
from scipy.integrate import quad
from scipy.optimize import brentq, minimize_scalar
from scipy.special import roots_hermitenorm, roots_legendre

ROOT = "https://dcc.ligo.org/public/0204/G2502630/001/"
FILES = {
    "C_O1.txt": "ab4549d4ba81faad0f2f95143ee74800ee6dc179cd3bbad5a978cf61e5aab219",
    "C_O2.txt": "3ac77a9e28941113a32d338cc2321d3ced69f5e50efdae2d81700dfbc0f0a1fe",
    "C_O3_HL.txt": "53b480dd9f3e499ef8cf2800735fc99887907c07bb32269d0a19a76425d23a8f",
    "C_O3_HV.txt": "0c30ad6870cffa8c18414ecd949f90b54f5f168a3a483bfedea4f1047a90bd5c",
    "C_O3_LV.txt": "a46cdf3e4c80a3834ec01ca08aa2bf76b5eebc24acf7c831ab43ff8fb19b65c5",
    "C_O4a_HL.txt": "b4f75870d391a2c144800ef062c7a8ae30460ab76a2cc09e16d99f94f859412a",
    "UL_array_O4a_final.txt": "03b94c218a17325b3330c4831d6d8cb886fb73464b004ab09be8690c4068fa67",
}


def verify(stream, digest):
    if hashlib.sha256(stream.read()).hexdigest() != digest:
        raise ValueError("Expected LIGO-G2502630-v1, check the archive version")


def inputs(folder, fetch):
    for name, digest in FILES.items():
        p = folder/name
        if fetch and not p.exists():
            folder.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryFile(dir=folder) as tmp:
                subprocess.run(["curl", "--show-error", "--silent", "--location", "--fail",
                                "--max-time", "120", "--max-filesize", "5000000",
                                ROOT+name], stdout=tmp, check=True)
                tmp.seek(0)
                verify(tmp, digest)
                tmp.seek(0)
                with p.open("xb") as f:
                    shutil.copyfileobj(tmp, f)
        with p.open("rb") as f:
            verify(f, digest)
        yield np.loadtxt(p)


def tables(files):
    f = 20.+np.arange(54593)/32
    values, errors = [], []
    for i, a in enumerate(files):
        # Text releases round some frequencies. All share this index grid.
        np.testing.assert_allclose(a[:, 0], f, atol=.000501, rtol=0)
        value, sigma = a[:, 1:3].T
        if not (np.all(np.isfinite(value)) and np.all(sigma > 0)):
            raise ValueError("Invalid cross spectrum")
        if i == 5:
            if not np.all(np.isin(a[:, 3], [0., 1.])):
                raise ValueError("Unexpected O4a mask")
            sigma = np.where(a[:, 3] == 1, sigma, np.inf)
        values.append(value)
        errors.append(sigma)
    return f, np.stack(values), np.stack(errors)


def run(exe, f, c, sigma, released):
    text = io.StringIO()
    print(len(f), file=text)
    rows = np.stack([c, np.where(np.isfinite(sigma), sigma, 0.)], axis=-1)
    np.savetxt(text, np.column_stack([f, rows.transpose(1, 0, 2).reshape(len(f), -1)]),
               fmt="%.17g")
    print(len(released), file=text)
    np.savetxt(text, released[:, 0], fmt="%.17g")
    result = subprocess.check_output([exe.resolve()], text=True, input=text.getvalue())
    lines = [line.split() for line in result.splitlines()]
    return {tag: [row[1:] for row in lines if row[0] == tag]
            for tag in ("stat", "limit", "slope", "joint", "residual", "sensitivity")}


def statistics(f, c, sigma, rows):
    shared = np.where(np.isfinite(sigma[-1, :]), sigma, np.inf)
    choices = {f"run{i}": (c[i:i+1], sigma[i:i+1]) for i in range(6)}
    choices.update({"native": (c, sigma), "shared": (c, shared), "O1-O3": (c[:-1], sigma[:-1])})
    if len(rows) != 3*len(choices):
        raise ValueError("Missing spectral summaries")
    # Central values and sigmas in 10^-9. LVK O3, Table I, and
    # O4a, Table II. The O3 upper edge uses cumulative SNR.
    papers = {"O1-O3": [[1.1, 7.5, 76.6], [-.2, 5.6, 90.6], [-.6, .8, 291.6]],
              "shared": [[-1.3, 4.7], [-1.2, 3.5], [-.3, .6]]}
    for name, alpha, *actual in rows:
        y, sd = choices[name]
        shape = (f/25.)**float(alpha)
        information = ((shape/sd)**2).sum(axis=0)
        total = information.sum()
        cdf = np.cumsum(information)/total
        edge = f[np.searchsorted(cdf, [.99, .99**2])]
        estimate = (shape*y/sd**2).sum()/total
        np.testing.assert_allclose(np.array(actual, float), np.r_[estimate, total**-.5, edge],
                                   rtol=2.e-11, atol=0)
        if name in papers:
            published = papers[name][[0., 2./3., 3.].index(float(alpha))]
            table = np.r_[1.e9*np.array(actual[:2], float), float(actual[3])]
            np.testing.assert_allclose(table[:len(published)], published, rtol=0, atol=.05001)
        if name in ("O1-O3", "run5", "native", "shared"):
            print(name, "slope", float(alpha), "Omega x 1e9, sigma x 1e9, f99(info), f99(SNR)",
                  np.round(np.r_[1.e9*estimate, 1.e9/np.sqrt(total), edge], 5))
    return shared


def posterior(score, info, prior, weight):
    # Integrate over gain by direct normal quadrature, then amplitude
    # with adaptive integration. At 8.1% gain uncertainty, excluded
    # negative gains have negligible prior probability.
    nodes, w = roots_hermitenorm(40)
    gains = 1.+.081*nodes
    if gains.min() <= 0:
        raise ValueError("Gain rule out of domain")
    w = w/w.sum()
    r = score[:, None]*gains
    q = info[:, None]*gains**2
    lo, hi = np.log([1.e-13, 1.e-6])

    def density(x):
        a = np.exp(x)
        jac = 1./(hi-lo) if prior == "log" else a/(1.e-6-1.e-13)
        return jac*(weight@np.exp(a*r-.5*a*a*q)@w)

    def integrate(x):
        return quad(density, lo, x, epsabs=1.e-14, epsrel=1.e-10, limit=200)[0]

    z = integrate(hi)
    q95 = np.exp(brentq(lambda x: integrate(x)-.95*z, lo, hi, xtol=2.e-11))
    return q95, np.log(z)


def reference(f, c, shared, released, result):
    # Algebraic compression of the independent measurements.
    keep = np.any(np.isfinite(shared), axis=0)
    precision = 1./shared[:, keep]**2
    info = precision.sum(axis=0)
    score = (c[:, keep]*precision).sum(axis=0)
    estimate = score/info
    residual = ((c[:, keep]-estimate)**2*precision).sum()
    dof = np.isfinite(shared).sum()-keep.sum()
    np.testing.assert_allclose(np.array(result["residual"][0], float), [keep.sum(), dof, residual], rtol=1.e-11)
    print("per-run usable bins", (precision > 0).sum(axis=1), "common retained frequencies", keep.sum())
    print("residual chi2, dof", residual, dof)
    f = f[keep]
    h = np.column_stack([np.ones_like(f), (f/25)**(2./3.)])*np.sqrt(info[:, None])
    y = estimate*np.sqrt(info)
    optimum, chisq, _, _ = np.linalg.lstsq(h, y, rcond=None)
    sd = np.sqrt(np.diag(np.linalg.inv(h.T@h)))
    corr = (h[:, 0]@h[:, 1])/np.prod(np.linalg.norm(h, axis=0))
    np.testing.assert_allclose(np.array(result["joint"][0], float), np.r_[optimum, sd, corr, chisq],
                               rtol=1.e-10, atol=0)
    print("joint amplitudes, sigmas x 1e9, correlation", optimum*1.e9, sd*1.e9, corr)

    for name, prior, upper, log_b, _ in result["limit"]:
        if name == "mixture":
            nodes, weights = roots_legendre(96)
            slope = 7*nodes
            weights *= np.exp(-2*nodes**2)
            weights /= weights.sum()
        else:
            slope = np.array([{"0": 0., "2/3": 2./3., "3": 3.}[name]])
            weights = np.ones(1)
        shapes = (f/25.)**slope[:, None]
        expected = posterior(shapes@score, shapes**2@info, prior, weights)
        np.testing.assert_allclose([float(upper), float(log_b)], expected, atol=0, rtol=3.e-7)
        print("95% upper, log BF", name, prior, float(upper), float(log_b))

    rows = np.array(result["slope"], float)
    np.testing.assert_array_equal(rows[:, 0], released[:, 0])
    archive_error = abs(rows[:, 1]/released[:, 1]-1.)
    independent = []
    for a in rows[:, 0]:
        shape = (f/25.)**a
        bound, _ = posterior(np.array([shape@score]), np.array([(shape**2)@info]),
                             "log", np.ones(1))
        independent.append(bound)
    np.testing.assert_allclose(rows[:, 1], independent, rtol=2.e-8, atol=0)
    print("max fractional error versus independent numerical limits",
          np.max(np.abs(rows[:, 1]/independent-1.)))
    print("fractional discrepancy with published slope limits (median, max)",
          np.median(archive_error), archive_error.max())

    for freq, omega, slope in np.array(result["sensitivity"], float):
        def neg_log_curve(a):
            return .5*np.log(info@((f/freq)**(2.*a)))
        opt = minimize_scalar(neg_log_curve, bounds=(-20., 20.), method="bounded")
        expected = np.exp(-min(opt.fun, neg_log_curve(-20), neg_log_curve(20)))
        np.testing.assert_allclose(omega, expected, rtol=1.e-10, atol=0)
        print("envelope frequency, Omega, touching slope", freq, omega, slope)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    *files, released = inputs(args.folder, args.fetch)
    f, c, sigma = tables(files)
    print("bins passing native masks", np.isfinite(sigma).sum(axis=1))
    result = run(args.exe, f, c, sigma, released)
    shared = statistics(f, c, sigma, result["stat"])
    reference(f, c, shared, released, result)


if __name__ == "__main__":
    main()
