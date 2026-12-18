"""Fit paired liquid compositions from the NIST archive and check the stable branches."""
import argparse
import io
import json
from pathlib import Path
import shutil
import subprocess
from urllib.request import urlopen

import numpy as np
from scipy.optimize import least_squares

URL = "https://trc.nist.gov/ThermoML/10.1016/j.fluid.2016.11.004.json"
ROOT = Path(__file__).resolve().parents[4]


def extract(path, download):
    if not path.exists():
        if not download:
            raise FileNotFoundError(f"Use --download to fetch {URL}")
        if shutil.which("curl"):
            raw = subprocess.check_output(["curl", "--fail", "--location", "--silent", "--show-error",
                                           "--max-time", "90", URL])
        else:
            with urlopen(URL, timeout=90) as response:
                raw = response.read()
    else:
        raw = path.read_bytes()
    doc = json.loads(raw)
    if doc["THERMOML_MD5_CHECKSUM"] != "b73cee1c34eff3261f0cb98c01050e5b":
        raise ValueError("ThermoML record changed. Review before using this comparison.")
    tables = {}
    for table in doc["PureOrMixtureData"]:
        prop, = table["Property"]
        meta = prop["Property-MethodID"]
        p = meta["PropertyGroup"]["CompositionAtPhaseEquilibrium"]
        method = p.get("sMethodName", p.get("eMethodName"))
        side = prop["PropPhaseID"]["ePropPhase"]
        if meta["RegNum"]["nOrgNum"] != 1 or p["ePropName"] != "Mole fraction":
            raise ValueError("expected component-one mole fractions")
        rows = {}
        for row in table["NumValues"]:
            values = {v["nVarNumber"]: v["nVarValue"] for v in row["VariableValue"]}
            key = values[1], values[2]  # kelvin, kPa
            if key in rows:
                raise ValueError("duplicate state")
            rows[key] = row["PropertyValue"][0]["nPropValue"]
        tables[method, side] = rows

    def pair(first, second):
        low = tables[first, "Liquid mixture 2"]
        high = tables[second, "Liquid mixture 1"]
        if low.keys() != high.keys() or len(low) != 6:
            raise ValueError("incomplete set of pairs")
        return np.array([[*k, low[k], high[k]] for k in sorted(low)])

    training = pair("Raman spectroscopy", "FTIR spectroscopy")
    held = pair("Chromatography", "Chromatography")
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
    return training, held


def activities(x, temp, pars, alpha):
    # Independent closed expressions for a binary NRTL model.
    a, b, c, d = pars
    t, s = a + b / temp, c + d / temp
    g, h = np.exp(-alpha * t), np.exp(-alpha * s)
    y = 1 - x
    return np.array([np.log(x) + y*y*(s*h*h/(x+h*y)**2 + t*g/(y+g*x)**2),
                     np.log(y) + x*x*(t*g*g/(y+g*x)**2 + s*h/(x+h*y)**2)])


def fit(data, alpha):
    temp, _, lean, rich = data.T

    def difference(p):
        return (activities(lean, temp, p, alpha) - activities(rich, temp, p, alpha)).ravel()

    result = least_squares(difference, [1, 0, 3, 0], x_scale="jac",
                           ftol=1e-14, xtol=1e-14, gtol=1e-13)
    if not result.success:
        raise RuntimeError(result.message)
    return result.x


def main(args):
    training, held = extract(args.cache / "liquid.json", args.download)
    alpha = args.alpha
    query = np.unique(np.r_[training[:, 0], held[:, 0]])
    buf = io.StringIO()
    print(len(training), alpha, file=buf)
    np.savetxt(buf, training[:, [0, 2, 3]])
    np.savetxt(buf, query)
    text = subprocess.check_output([args.executable, "--observations"], input=buf.getvalue(), text=True)
    rows = np.loadtxt(io.StringIO(text))
    params = rows[0, :4]
    np.testing.assert_allclose(params, fit(training, alpha), rtol=5e-5, atol=1e-5)
    np.testing.assert_array_equal(rows[1:, 0], query)
    for temp, lean, rich, mismatch, energy in rows[1:]:
        def residual(x):
            return activities(x[0], temp, params, alpha) - activities(x[1], temp, params, alpha)

        solution = least_squares(residual, [.02, .8], bounds=([1e-6, .6], [.2, .999]),
                                 ftol=1e-14, xtol=1e-14, gtol=1e-14)
        np.testing.assert_allclose([lean, rich], solution.x, rtol=1e-9, atol=1e-10)
        grid = np.linspace(.00001, .99999, 10001)
        a, b = activities(grid, temp, params, alpha)
        u, v = activities(lean, temp, params, alpha)
        gap = grid * (a - u) + (1 - grid) * (b - v)
        if np.min(gap) < -1e-10 or mismatch > 1e-9 or energy >= 0:
            raise ArithmeticError("failed common tangent check")
        np.testing.assert_allclose(energy, -gap[5000] * 8.31446261815324 * temp, atol=1e-9)
    print("a01, b01/K, a10, b10/K and weighted RMS", rows[0])
    results = []
    for i, (label, dataset) in enumerate([("spectroscopy", training), ("chromatography", held)]):
        aligned = rows[1:][np.searchsorted(query, dataset[:, 0])]
        error = abs(aligned[:, 1:3] - dataset[:, 2:4])
        print(label, "MAE by branch", error.mean(axis=0), "maximum", error.max(axis=0))
        results.append(np.column_stack([np.full(len(dataset), i), dataset, aligned[:, 1:3]]))
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        np.savetxt(args.output, np.vstack(results), delimiter=",", comments="",
                   header="held,T,kPa,lean,rich,lean_model,rich_model")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, default=ROOT / "build/liquid-mixtures")
    parser.add_argument("--download", action="store_true")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--alpha", type=float, choices=[.15, .2, .3], default=.3)
    main(parser.parse_args())
