"""Audit full-pattern powder fits against IUCr CPD weighed test mixtures."""
import argparse
from hashlib import sha256
from io import BytesIO
from itertools import product
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import nnls

# Mirrored IUCr CPD two-column files. Use the measured intensities only.
BASE = ("https://raw.githubusercontent.com/yue-here/rietx/"
        "318b7f101fc6f91cdb6bafe7795f9e9e326cc2e8/tests/data/qarr/")
SHA256 = {
    "corundum": "3526b31527aa8cc38870334dd6abaae10aa79d71ed9949e476fb2b2023dd580e",
    "zincite": "3e9ba9f10e35d2722ebd21a975b681242e4648180d08254b084b03464c435e60",
    "fluorite": "a2ceef66ae255e1fe5537f62d042c47c6a65443f3c02e9efecb2adafee08df9c",
    "cpd-1a": "8b296af7874080e0d6e4680e4a6fc2f57f1fe6af4d46cb53c1f164dfd56d9d64",
    "cpd-1b": "3784e42f8ff9d7e144a1203cf4b4d74ce884609efd9884ea845c883cc651cfe1",
    "cpd-1c": "d8161bd98e3de02e6c8c3ac9d5238c55a6e785756c65a7dee84c2faaac763bcf",
    "cpd-1d": "4ecaa5dbb56240f2d2880ca7a4509228e193ff63d7e1ea42c3f0508924576d41",
    "cpd-1e": "fd6945c72f492f8810c1f1d3aaba6af3b62e46907457f470279ddd2919a39400",
    "cpd-1f": "74f19cbdfb75ffdecacdce2cc7a365d85cc0301acc9a5864bc3c3fb9da548ee7",
    "cpd-1g": "afd16d03c8742abf315ab5f94585a6e540ab5c2e2c6df6917ac8dbf6be69d990",
    "cpd-1h": "0c36af18d7a341f03f4d8f24972608791351c45c951c431dd93fb54eb8e56da3",
    "cpd-2": "d50103d2a5efa2ace2652f2797af3db7fcc002dd3d2bef6b17a41b03b4b165ed",
}
# IUCr results.htm table, weighed wt% as printed (two rows sum to 99.99).
WEIGHED = np.array([[1.15, 4.04, 94.81], [94.31, 1.36, 4.33], [5.04, 93.59, 1.36],
                    [13.53, 32.89, 53.58], [55.12, 15.25, 29.62], [27.06, 55.22, 17.72],
                    [31.37, 34.21, 34.42], [35.12, 30.19, 34.69]])
TEST = [0, 1, 2, 3, 4, 5, 7]
ANGLE = np.linspace(5, 150, 7251)
WINDOW = np.arange(500, 4751)


def load(folder, fetch=False):
    """Columns are the three pure patterns, CPD 1a to 1h and CPD 2."""
    columns = []
    for name, expected in SHA256.items():
        file = folder / (name + ".prn")
        if file.is_file():
            raw = file.read_bytes()
        elif fetch:
            raw = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--max-time", "60",
                                           "--retry", "2", "--max-filesize", "500000", BASE + file.name])
        else:
            raise FileNotFoundError(f"Supply {file} or use --fetch")
        if sha256(raw).hexdigest() != expected:
            raise ValueError(f"unexpected contents in {file}")
        angle, y = np.loadtxt(BytesIO(raw)).T
        np.testing.assert_allclose(angle, ANGLE, atol=1.1e-5, rtol=0, equal_nan=False)
        if not np.all(np.isfinite(y) & (y >= 0)):
            raise ValueError("invalid intensity")
        if not file.exists():
            folder.mkdir(parents=True, exist_ok=True)
            file.write_bytes(raw)
        columns.append(y)
    return np.column_stack(columns)


def run(binary, scans):
    source = BytesIO()
    np.savetxt(source, scans, fmt="%.17g")
    raw = subprocess.check_output([binary.resolve()], input=source.getvalue())
    results = {}
    for line in raw.decode().splitlines():
        label, radius, i, values = line.split(maxsplit=3)
        key = label, int(radius), int(i)
        if key in results:
            raise ValueError("duplicate result")
        results[key] = np.array(values.split(), dtype=float)
    if len(results) != 50:
        raise ValueError("wrong output coverage")
    return results


def reference(scans, radius):
    # Project onto the orthogonal complement of a cubic background.
    # Use raw phase columns and SciPy NNLS on each shift rectangle.
    t = np.linspace(-1, 1, len(WINDOW))
    poly = np.polynomial.chebyshev.chebvander(t, 3)
    basis, _ = np.linalg.qr(poly)
    offsets = np.repeat(np.arange(-radius, radius + 1), 3)
    phases = np.tile(np.arange(3), 2*radius + 1)
    grid = scans[WINDOW[:, None]-offsets, phases]
    y = scans[WINDOW, 3:]
    q, r = np.linalg.qr(grid - basis @ (basis.T @ grid))
    target = q.T @ (y - basis @ (basis.T @ y))
    fits = []
    for j, obs in enumerate(y.T):
        best = np.inf
        for cell in product(range(max(2*radius, 1)), repeat=3):
            columns = np.arange(3) + 3*np.array(cell)
            if radius:
                columns = np.r_[columns, columns+3]
            x, loss = nnls(r[:, columns], target[:, j])
            if loss < best:
                best = loss
                keep = columns[x > 0]
        # Reconstruct on the selected face by SVD in observation space.
        design = np.column_stack((grid[:, keep], poly))
        inverse = np.linalg.pinv(design)
        solution = inverse @ obs
        predicted = design @ solution
        residual = obs - predicted
        project = np.eye(3)[phases[keep]].T
        amplitude = project @ solution[:-4]
        shift = project @ (offsets[keep] * solution[:-4]) / amplitude
        relative = np.linalg.norm(residual) / np.linalg.norm(obs)
        stats = np.r_[relative, amplitude, shift, solution[-4:]]
        gradient = project @ inverse[:-4]
        fits.append((stats, predicted, residual, gradient, len(keep) < 6 and radius > 0))
    return fits


def composition(scans, fits, i):
    # Delta method on the joint vector of sample and standard amplitudes.
    actual, standard = fits[i], fits[6]
    a, b = actual[0][1:4], standard[0][1:4]
    raw = a * WEIGHED[6] / b
    mass = raw / raw.sum()
    closure = np.diag(mass) - np.outer(mass, mass)
    g = closure @ np.diag(1/a) @ actual[3]
    h = -closure @ np.diag(1/b) @ standard[3]
    independent = (g * np.maximum(scans[WINDOW, i+3], 1)) @ g.T
    independent += (h * np.maximum(scans[WINDOW, 9], 1)) @ h.T
    scores = g * actual[2] + h * standard[2]
    blocks = np.add.reduceat(scores, np.arange(0, len(WINDOW), 100), axis=1)
    grouped = blocks @ blocks.T * blocks.shape[1] / (blocks.shape[1]-1)
    return np.r_[actual[4] or standard[4], mass, independent.ravel(), grouped.ravel()]


def verify(scans, results):
    compared = 0
    for radius in [0, 5]:
        fits = reference(scans, radius)
        errors = []
        print("radius sample mass_pct error_pp count_sd_pp block_sd_pp knot")
        for i, (stats, predicted, _, _, _) in enumerate(fits):
            for label, expected in (("fit", stats), ("pattern", predicted)):
                np.testing.assert_allclose(results[label, radius, i], expected, atol=1e-7, rtol=1e-9, equal_nan=False)
                compared += len(expected)
            if i not in TEST:
                continue
            calculated = results["mass", radius, i]
            np.testing.assert_allclose(calculated, composition(scans, fits, i), atol=2e-13, rtol=1e-8,
                                       equal_nan=False)
            compared += len(calculated)
            mass = calculated[1:4] * 100
            errors.append(mass-WEIGHED[i])
            sd = 100 * np.sqrt(np.diagonal(calculated[4:].reshape(2, 3, 3), axis1=1, axis2=2))
            print(radius, "1"+"abcdefgh"[i], mass.round(4), errors[-1].round(4), *sd.round(4), int(calculated[0]))
        error = np.abs(errors)
        print(f"Radius {radius} bins, held-out MAE {error.mean():.6f} pp, maximum {error.max():.6f} pp")
        main = np.array([results["fit", radius, i][0] for i in TEST])
        print("Profile residuals, min/median/max", main.min(), np.median(main), main.max())
        remainder = scans[WINDOW, -1] - results["pattern", radius, 8]
        print("CPD 2 relative residual, largest excess and angle", results["fit", radius, 8][0],
              remainder.max(), ANGLE[WINDOW[remainder.argmax()]])
    print(f"Checked {compared} scalars against SciPy and NumPy")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("folder", type=Path)
    cli.add_argument("--fetch", action="store_true", help="download missing IUCr patterns from the pinned mirror")
    args = cli.parse_args()
    data = load(args.folder, args.fetch)
    verify(data, run(args.binary, data))
