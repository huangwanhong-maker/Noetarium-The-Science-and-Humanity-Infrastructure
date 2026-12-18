"""Reproduce the independent 2021 tin-bismuth DSC comparison."""

from argparse import ArgumentParser
import hashlib
import io
from pathlib import Path
import re
import subprocess
from urllib.request import urlopen

import numpy as np

URL = "https://www.ache-pub.org.rs/index.php/HemInd/en/article/download/755/1840/8434"
SHA256 = "cf41563c316cc119f08fbfffd53995c1c8fd941785de49614d8fc52bcaefa3d6"


def run_table(executable, x):
    raw = subprocess.check_output(
        [executable, "--table"], text=True, input="\n".join(map(str, x)) + "\n"
    )
    data = np.loadtxt(io.StringIO(raw), ndmin=2)
    if data.shape != (len(x), 10) or not np.isfinite(data).all():
        raise ValueError("unexpected model output")
    np.testing.assert_allclose(data[:, 0], x, rtol=1.0e-13)
    return data[:, 1:].reshape(len(x), 3, 3)


def source(path, download):
    if path.is_file():
        data = path.read_bytes()
    elif download:
        with urlopen(URL, timeout=45) as stream:
            data = stream.read(4_000_000)
    else:
        raise FileNotFoundError("provide the publisher PDF or pass --download")
    if hashlib.sha256(data).hexdigest() != SHA256:
        raise ValueError("unexpected source digest, check the publisher version")
    if not path.exists():
        path.parent.mkdir(exist_ok=True, parents=True)
        with path.open("xb") as stream:
            stream.write(data)
    print("PDF SHA256", SHA256)
    return subprocess.check_output(["pdftotext", "-layout", "-", "-"], input=data).decode("utf-8")


def table(text, title, fields):
    lines = text.split(title, 1)[1].splitlines()
    data = []
    for line in lines[:20]:
        if not re.match(r"^\s*Alloy\s+\d+\s+", line):
            continue
        _, n, *values = line.split()
        if int(n) != len(data) + 1 or len(values) != fields:
            raise ValueError("unexpected table layout")
        data.append([float(v) if v != "/" else np.nan for v in values])
    if len(data) != 7:
        raise ValueError("unexpected sample count")
    return np.array(data)


def compare(executable, text):
    nominal = table(text, "Table 1. Molar and mass compositions", 4)
    x = nominal[:, 0]
    if not np.all((x > 0) & (x < 1)) or not np.isfinite(nominal).all():
        raise ValueError("invalid composition")
    np.testing.assert_allclose(x + nominal[:, 1], 1.0, atol=1e-8)
    # The unused mass columns have a small closure discrepancy in Alloy 7.
    total = nominal[:, 2] + nominal[:, 3]
    for k in np.where(np.abs(total - 100) > 0.011)[0]:
        print(
            f"Alloy {k+1}: reported mass fractions sum to {total[k]:.2f}%. Using nominal mole fractions."
        )

    peaks = table(text, "Table 6. Phase transitions temperatures", 2) + 273.15
    onset, observed = peaks.T
    if not np.isfinite(onset).all() or np.where(np.isnan(observed))[0].tolist() != [2]:
        raise ValueError("unexpected DSC coverage")
    valid = np.isfinite(observed)
    predicted = run_table(executable, x)
    names = ["ideal", "nominal", "sensitivity"]
    print("x_Bi   liquidus (K)   ideal error   nominal error   sensitivity error (K)")
    for i in np.where(valid)[0]:
        errors = predicted[i, :, 0] - observed[i]
        print(f"{x[i]:.2f}   {observed[i]:12.2f}", *(f"{e:14.3f}" for e in errors))

    for i, name in enumerate(names):
        liquidus, invariant, heat = predicted[:, i, :].T
        errors = liquidus[valid] - observed[valid]
        mae = np.mean(np.abs(errors))
        rmse = np.sqrt(np.mean(errors**2))
        active = heat > 1.0e-6
        if not active.any():
            raise ValueError("no invariant onsets predicted")
        onset_mae = np.mean(np.abs(onset[active] - invariant[active]))
        print(f"{name}: liquidus n={valid.sum()}, MAE {mae:.5f} K, RMSE {rmse:.5f} K.")
        print(
            f"  Invariant onsets {active.sum()}/{len(onset)}, MAE {onset_mae:.5f} K on supported cases."
        )
        if not active.all():
            print("  Observed onset with no predicted latent interval at x_Bi", x[~active])


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("example")
    parser.add_argument("pdf", type=Path)
    parser.add_argument("--download", action="store_true", help="fetch the source if missing")
    args = parser.parse_args()
    compare(args.example, source(args.pdf, args.download))
