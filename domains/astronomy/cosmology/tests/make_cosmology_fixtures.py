"""Extracts of published spectra for the checks of cosmology.

    python -I make_cosmology_fixtures.py <Planck's theory file> <HMcode-python's tests/benchmarks>

1. The spectra of Planck's best fit, lensed, computed with CAMB by the Planck collaboration (Planck Legacy Archive, served
   by IRSA): COM_PowerSpect_CMB-base-plikHM-TTTEEE-lowl-lowE-lensing-minimum-theory_R3.01.txt, D_l in uK^2 and
   [L(L + 1)]^2 C_pp/2pi. Retrieved 2026-12-17 from
   https://irsa.ipac.caltech.edu/data/Planck/release_3/ancillary-data/cosmoparams/
2. One of the 25 universes by which HMcode-python is tested (A. Mead, MIT licence,
   https://github.com/alexander-mead/HMcode-python, tests/benchmarks/cosmology_15.dat, blob c4d1892, and the row of
   cosmologies.txt): CAMB's linear spectrum clumped by HMcode of 2020. Retrieved 2026-12-17.
"""

import pathlib
import sys

planck, bench = map(pathlib.Path, sys.argv[1:3])
here = pathlib.Path(__file__).parent / "fixtures"
here.mkdir(exist_ok=True)

rows = [r.split() for r in planck.read_text().splitlines() if r.strip() and not r.startswith("#")]
keep = [*range(2, 11), 15, 20, *range(30, 101, 10), *range(120, 301, 20), *range(340, 2501, 40)]
with open(here / "planck-2018-best-fit.txt", "w", encoding="utf-8", newline="\n") as f:
    f.write("# Planck 2018's best fit (plikHM TTTEEE lowl lowE lensing, R3.01), some multipoles; IRSA, 2026-12-17\n# l TT TE EE BB (D_l, uK^2) PP ([L(L+1)]^2 C/2pi)\n")
    for r in rows:
        if int(float(r[0])) in keep:
            f.write(" ".join([str(int(float(r[0]))), *(f"{float(v):.6g}" for v in r[1:6])]) + "\n")

universe = [r for r in (bench / "cosmologies.txt").read_text().splitlines() if not r.startswith("#")][15].split()
table = [list(map(float, r.split())) for r in (bench / "cosmology_15.dat").read_text().splitlines() if not r.startswith("#")]
with open(here / "hmcode-universe-15.txt", "w", encoding="utf-8", newline="\n") as f:
    f.write("# HMcode-python (MIT, A. Mead), tests/benchmarks/cosmology_15.dat, every seventh wavenumber; 2026-12-17\n# Om_c Om_b Om_k h ns sigma8 w0 wa m_nu[eV]\n")
    f.write(" ".join(f"{float(v):.12g}" for v in universe) + "\n# k [h/Mpc], P [(Mpc/h)^3] at z = 3 2 1 0.5 0\n")
    for j in range(0, len(table[0]), 7):
        f.write(" ".join(f"{row[j]:.7g}" for row in table) + "\n")
