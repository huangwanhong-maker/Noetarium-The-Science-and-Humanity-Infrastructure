"""How opaque the matter of a star is, in one small file: OPAL's opacities where matter is hot, Ferguson and his colleagues' where it is cool, and the
conduction by electrons, for the mixture of metals of Grevesse and Sauval (1998).

From MESA's archive of tables (data/registry/stellar-opacities.json), the two sets of Rosseland means are carried by bicubic splines onto one grid and joined
between log T = 3.95 and 4.10, where in the mixtures of most stars they differ by 0.01 dex in the median and 0.05 at most; OPAL's own points are kept above.

    data/cache/products/stellar-opacities/gs98.opacity

The form, noetarium.opacity/1: lines of text, each a key and its numbers, ended by a line "end"; then little-endian 4-byte floats: first the radiative
log10 κ (cm²/g) in the order Z, X, log T, log R, the last fastest; then the conductive log10 of the conductivity (erg/(cm s K)) in the order of the ion's charge
(log10 Z_i), log T, log ρ (g/cm³). Where X + Z would pass one the table of the greatest X is repeated.

    python data/products/stellar_opacities.py
"""

from __future__ import annotations

import io
import sys
import tarfile
from pathlib import Path

import numpy as np
from scipy.interpolate import RectBivariateSpline

ROOT = Path(__file__).resolve().parents[2]
ARCHIVE = ROOT / "data" / "cache" / "stellar-opacities" / "kap_data.tar.xz"
OUT = ROOT / "data" / "cache" / "products" / "stellar-opacities"
ZS = ["0.0", "0.0001", "0.0003", "0.001", "0.002", "0.004", "0.01", "0.02", "0.03", "0.04"]
XS = [0.0, 0.1, 0.2, 0.35, 0.5, 0.7, 0.8, 0.9, 0.95]


def table(text: str):
    lines = text.splitlines()
    log_r = np.array(lines[5].split(), float)
    rows = np.array([line.split() for line in lines[7:] if line.strip()], float)
    return rows[:, 0], log_r, rows[:, 1:]


def conduction(text: str):
    rows = [line.split() for line in text.splitlines()[1:] if line.strip()]
    heads = [i for i, r in enumerate(rows) if r[1] == "3.000" and float(r[0]) >= 1 and r[2] == "3.250"]
    charges, blocks = [], []
    for a, b in zip(heads, heads[1:] + [len(rows)]):
        charges.append(np.log10(float(rows[a][0])))
        log_t = np.array(rows[a][1:], float)
        block = np.array(rows[a + 1:b], float)
        blocks.append(block[:, 1:].T)
        log_rho = block[:, 0]
    return np.array(charges), log_t, log_rho, np.array(blocks)


def main() -> int:
    if not ARCHIVE.exists():
        print("the archive is not in the cache: python data/acquisition/fetch.py stellar-opacities", file=sys.stderr)
        return 1
    texts = {}
    with tarfile.open(ARCHIVE, "r:xz") as archive:
        for member in archive:
            name = member.name.split("/")[-1]
            if name.startswith(("gs98_z", "lowT_fa05_gs98_z")) or name == "condtabl.data":
                texts[name] = archive.extractfile(member).read().decode("ascii")
    hot_t, log_r, _ = table(texts["gs98_z0.02_x0.7.data"])
    log_t = np.concatenate([np.arange(3.0, 3.94, 0.025), hot_t[hot_t > 3.94]])
    weight = np.clip((log_t - 3.95) / 0.15, 0, 1)
    weight = weight * weight * (3 - 2 * weight)
    out = np.zeros((len(ZS), len(XS), len(log_t), len(log_r)), "<f4")
    apart = []
    for i, z in enumerate(ZS):
        for j, x in enumerate(XS):
            while f"gs98_z{z}_x{x}.data" not in texts:  # X + Z past one
                x = XS[XS.index(x) - 1]
            parts = []
            for kind in ("lowT_fa05_gs98", "gs98"):
                t, r, k = table(texts[f"{kind}_z{z}_x{x}.data"])
                inside = (log_t >= t[0] - 1e-9) & (log_t <= t[-1] + 1e-9)
                full = np.zeros((len(log_t), len(log_r)))
                full[inside] = RectBivariateSpline(t, r, k, kx=3, ky=3, s=0)(log_t[inside], log_r)
                parts.append(full)
            joint = (weight > 0) & (weight < 1)
            if 0.001 <= float(z) and 0.35 <= float(x) <= 0.8:
                apart.append(np.abs(parts[0] - parts[1])[joint][:, 8:29].ravel())
            out[i, j] = (1 - weight)[:, None] * parts[0] + weight[:, None] * parts[1]
    charges, cond_t, cond_rho, cond = conduction(texts["condtabl.data"])
    OUT.mkdir(parents=True, exist_ok=True)
    head = io.StringIO()
    print("noetarium.opacity/1", file=head)
    print("mixture Grevesse and Sauval 1998", file=head)
    for key, v in (("z", [float(z) for z in ZS]), ("x", XS), ("log_t", log_t), ("log_r", log_r), ("log_charge", charges), ("conduction_log_t", cond_t), ("conduction_log_rho", cond_rho)):
        print(key, *(f"{q:.10g}" for q in v), file=head)
    print("end", file=head)
    path = OUT / "gs98.opacity"
    path.write_bytes(head.getvalue().encode() + out.tobytes() + cond.astype("<f4").tobytes())
    print(f"{path.relative_to(ROOT)}: {path.stat().st_size / 1e6:.1f} MB; where the two sets join, for X from 0.35 to 0.8, Z from 0.001 and log R from -6 to -1, "
          f"they differ by {np.median(np.concatenate(apart)):.3f} dex in the median and {np.concatenate(apart).max():.3f} at most")
    return 0


if __name__ == "__main__":
    sys.exit(main())
