"""Convert the corrected NANOGrav 15-year HD free spectrum, Zenodo 21844115."""

import hashlib
from io import BytesIO
from pathlib import Path
from zipfile import ZipFile

import numpy as np


def main():
    cache = Path(__file__).resolve().parents[4] / "data" / "cache" / "nanograv-15yr"
    archive = (cache / "ceffyl_data.zip").read_bytes()
    if hashlib.sha256(archive).hexdigest() != (
        "9784c9d047f437a138bb8ede41b6a93aa87d530e9557f7225617df4cb82068a5"
    ):
        raise ValueError("Expected the corrected archive from DOI 10.5281/zenodo.21844115")

    with ZipFile(BytesIO(archive)) as source:
        # The trailing space in the archive's HD directory is significant.
        def read(name):
            raw = source.read("ceffyl_data/30f_fs{hd}_ceffyl /" + name + ".npy")
            return np.load(BytesIO(raw), allow_pickle=False)

        grid = read("log10rhogrid")
        hz = read("freqs")
        log_pdf = read("density")
    if hz.shape != (30,) or grid.shape != (10000,) or log_pdf.shape != (1, 30, 10000):
        raise ValueError("Unexpected NANOGrav table dimensions")
    if not np.allclose(hz, np.arange(1, 31) * hz[0], atol=0, rtol=1e-12):
        raise ValueError("Frequency grid is not harmonic")
    if not np.all(np.diff(grid) > 0) or not np.isfinite(log_pdf).all():
        raise ValueError("Malformed density grid")
    pdf = np.exp(log_pdf[0])
    integral = ((pdf[:, :-1] + pdf[:, 1:]) * 0.5) @ np.diff(grid)
    if not np.allclose(integral, 1, atol=0.001):
        raise ValueError("Expected normalized log densities")
    output = cache / "hd.txt"
    with output.open("w", encoding="ascii") as out:
        out.write(f"{hz.size} {grid.size} {hz[0]:.17g}\n")
        np.savetxt(out, hz[None, :], fmt="%.17g")
        np.savetxt(out, grid[None, :], fmt="%.17g")
        np.savetxt(out, log_pdf[0], fmt="%.17g")
    print(f"Saved {hz.size} HD bins to {output}")


if __name__ == "__main__":
    main()
