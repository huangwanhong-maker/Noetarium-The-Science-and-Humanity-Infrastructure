"""Digest-checked NIST/TRC vanillin case with an independent SciPy oracle.

python3 vanillin.py PATH_TO_example_chemistry_thermonet --cache SCRATCH
Add --download for the first run. The only downloaded file is stored in SCRATCH.
"""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess

import numpy as np
from scipy.integrate import quad
from scipy.linalg import cholesky, pinv, solve_triangular
from scipy.optimize import brentq
from scipy.stats import norm

DOI = "10.1016/j.jct.2018.07.023"
URL = "https://trc.nist.gov/ThermoML/" + DOI + ".json"
SHA256 = "d3d2eaf13daac4b4276682177cae5c145be515bede12ac279d3a3d9969c4d688"
R = 8.31446261815324
COLUMNS = ("degree rho only_pressures rows rank dof chi2 temperature sd_T "
           "enthalpy sd_H cov_T_H T_static T_effusion chi2_effusion nll_effusion "
           "proposed_sd_T measured_T measured_H").split()
SCENARIOS = [(0, 0, False), (0, 0, True), (0, 0.25, False),
             (1, 0, False), (2, 0, False)]


def read_records(cache, download):
    path = cache / "vanillin.json"
    if path.exists():
        raw = path.read_bytes()
    elif download:
        raw = subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                              "--retry", "2", "--max-time", "60", URL],
                             capture_output=True, check=True).stdout
    else:
        raise FileNotFoundError(f"Provide {path} or run once with --download")
    if hashlib.sha256(raw).hexdigest() != SHA256:
        raise ValueError("unexpected ThermoML file digest, check data revision before use")
    if not path.exists():
        cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
    doc = json.loads(raw)
    if doc["Citation"]["sDOI"] != DOI:
        raise ValueError("wrong article")
    rows = []
    for table in doc["PureOrMixtureData"]:
        key = table["nPureOrMixtureDataNumber"]
        uncertainty = table["Property"][0]["CombinedUncertainty"]
        if uncertainty["nCombUncertLevOfConfid"] != 95:
            raise ValueError("expected 95% expanded uncertainties")
        for obs in table["NumValues"]:
            prop, = obs["PropertyValue"]
            temp = obs["VariableValue"][0]["nVarValue"] if obs["VariableValue"] else 0
            rows.append((key, temp, prop["nPropValue"],
                         prop["CombinedUncertainty"]["nCombExpandUncertValue"]))
    return rows


def reference(rows, degree, rho, only_pressures):
    # Choose independent sublimation and vaporization parameters. Each
    # consists of H/350, S, and Cp coefficients referred to *350* K.
    # Numerically integrate each basis for H, S instead of using recurrence.
    t0 = 350.
    n = 3 + degree
    coverage = norm.ppf(.975)

    def row(t, prop, series):
        h = np.zeros(n)
        s = np.zeros(n)
        h[0], s[1] = t0, 1
        for k in range(1 + degree):
            def cp(z):
                return ((z - t0) / t0) ** k
            h[2 + k] = quad(cp, t0, t)[0]
            s[2 + k] = quad(lambda z: cp(z) / z, t0, t)[0]
        x = {"h": h, "g": h - t*s, "logK": (s - h/t)/R}[prop]
        pair = {3: [1, 0], 4: [0, 1], 5: [1, 0], 6: [0, 1], 7: [1, 0], 0: [1, -1]}
        return np.kron(pair[series], x)

    x, y, source, private, knudsen = [], [], [], [], []
    truth = {}
    for key, t, value, expanded in rows:
        if key in (1, 2):
            truth[key] = value
            continue
        if key < 5 and only_pressures:
            continue
        if key < 5:
            x.append(row(t, "h", key))
            y.append(1000*value)
            sd = 1000*expanded/coverage
        else:
            x.append(row(t, "logK", key))
            y.append(np.log(value/100))
            sd = expanded/(coverage*value)
        source.append(sd * np.sqrt(rho) * np.array([key in (5, 6), key == 7]))
        private.append(sd**2 - np.dot(source[-1], source[-1]))
        knudsen.append(key == 7)
    x, y, source, knudsen = map(np.asarray, (x, y, source, knudsen))
    cov = np.diag(private) + source @ source.T

    def solve(x, y, covariance):
        # Explicit covariance whitening followed by LAPACK SVD.
        scale = cholesky(covariance, lower=True)
        white = solve_triangular(scale, np.eye(len(y)), lower=True)
        inverse = pinv(white @ x)
        gain = inverse @ white
        w = gain @ y
        chi2 = np.linalg.norm(white @ (x @ w - y))**2
        return w, inverse @ inverse.T, gain, chi2

    w, c, gain, chi2 = solve(x, y, cov)

    def melt(beta):
        temp = brentq(lambda t: row(t, "g", 0) @ beta, 345, 365)
        return np.array([temp, row(temp, "h", 0) @ beta])

    # Differentiate the entire two-output root calculation by refitting
    # both directions of each coefficient. The C++ code is analytic.
    grads = []
    for i in range(len(w)):
        delta = np.zeros_like(w)
        step = delta[i] = max(0.002, abs(w[i])*1e-5)

        def central(h):
            return (melt(w + h*delta) - melt(w - h*delta)) / (2*h*step)

        grads.append((4*central(.5) - central(1))/3)
    gradients = np.array(grads).T
    tm, hm = melt(w)
    pred = gradients @ c @ gradients.T
    st, sh = np.sqrt(np.diag(pred))
    static, effusion = gradients[0] @ gain @ source
    # The held-out effusion method shares no loadings with the static
    # method. Correlation within the held-out block remains important.
    train = ~knudsen
    wt, ct, _, _ = solve(x[train], y[train], cov[train][:, train])
    residual = y[knudsen] - x[knudsen] @ wt
    potential = cov[knudsen][:, knudsen] + x[knudsen] @ ct @ x[knudsen].T
    ch = residual @ np.linalg.solve(potential, residual)
    nll = (ch + np.linalg.slogdet(potential)[1] + np.sum(knudsen)*np.log(2*np.pi))/2
    # Refit after appending a hypothetical independent reading at its
    # predicted mean. This leaves the central estimate unchanged.
    added = row(355, "logK", 6)
    larger = np.pad(cov, ((0, 1), (0, 1)))
    larger[-1, -1] = .01**2
    _, after, _, _ = solve(np.vstack([x, added]), np.append(y, added @ w), larger)
    designed = np.sqrt(gradients[0] @ after @ gradients[0])
    return np.array([degree, rho, only_pressures, len(x), len(w), len(x)-len(w),
                     chi2, tm, st, hm, sh, pred[0, 1], static, effusion,
                     ch, nll, designed, truth[1], 1000*truth[2]])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    records = read_records(args.cache, args.download)
    data = "".join(" ".join(map(str, r)) + "\n" for r in records)
    out = subprocess.run([str(args.executable.resolve())], input=data, text=True,
                         stdout=subprocess.PIPE, check=True).stdout
    actual = np.array([list(map(float, line.split())) for line in out.splitlines()])
    expected = np.array([reference(records, *s) for s in SCENARIOS])
    print(" ".join(COLUMNS))
    for line in actual:
        print(" ".join(f"{x:.9g}" for x in line))
    # Finite differencing of the fitted thermal functions is less precise
    # than direct comparisons of linear coefficients and central values.
    np.testing.assert_allclose(actual, expected, rtol=3e-6, atol=1e-8)
    exact = [0, 1, 2, 3, 4, 5, 6, 7, 9, 14, 15, 17, 18]
    np.testing.assert_allclose(actual[:, exact], expected[:, exact], rtol=1e-8, atol=1e-9)
    print(f"Checked {actual.size} outputs against the SciPy reference.")


if __name__ == "__main__":
    main()
