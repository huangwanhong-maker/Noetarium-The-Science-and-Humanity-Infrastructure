"""Refresh the small PySCF and Libxc reference tables for the RKS checks."""
import os
from pathlib import Path

for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[key] = "1"

import numpy as np
import pyscf
from pyscf import dft, gto

DEST = Path(__file__).parent
XC = ["LDA_X,LDA_C_PW_MOD", "LDA_X,LDA_C_PZ", "LDA_X,"]
CASES = [
    ("He", 0, [(2, 0, 0, 0)]),
    ("H2", 0, [(1, 0, 0, 0), (1, 1.4, 0, 0)]),
    ("HeH+", 1, [(2, 0, 0, 0), (1, 1.5, 0, 0)]),
    ("LiH", 0, [(3, 0, 0, 0), (1, 3.01, 0, 0)]),
    ("H2O", 0, [(8, 0, 0, 0), (1, 0, 1.43, 1.10), (1, 0, -1.43, 1.10)]),
    ("CO", 0, [(6, -0.15, 0.3, -0.20), (8, 0.76, -0.91, 1.31)]),
]


def main():
    version = f"PySCF {pyscf.__version__} Libxc {dft.libxc.libxc_version()}"
    with (DEST / "lda.txt").open("w") as out:
        print(f"# {version} functional_index density exc_per_particle vxc", file=out)
        densities = np.array([1e-10, 1e-6, 1e-3, 0.1, 0.2387, 0.2388, 0.5, 1., 10., 1000.])
        for j, xc in enumerate(XC):
            exc, vxc, *_ = dft.libxc.eval_xc(xc, densities, deriv=1)
            for rho, e, potential in zip(densities, exc, vxc[0]):
                print(j, rho, e, potential, file=out)
    with (DEST / "rks.txt").open("w") as out:
        print(f"# {version} STO-3G Bohr name functional_index charge natoms (Z x y z)... E_tot Exc dipole[3] eps_HOMO", file=out)
        for name, charge, atoms in CASES:
            mol = gto.M(atom=[(z, xyz) for z, *xyz in atoms], basis="sto-3g", unit="Bohr",
                        charge=charge, spin=0, symmetry=False, verbose=0)
            for j, xc in enumerate(XC if name == "H2O" else XC[:1]):
                ref = dft.RKS(mol)
                ref.xc = xc
                ref.conv_tol = 1e-12
                # Use equally sized cells. PySCF's default radii adjustment gives
                # poorly converged HeH+ values even at its highest preset.
                ref.grids.level = 7
                ref.grids.radii_adjust = None
                ref.grids.prune = None
                ref.small_rho_cutoff = 0.0
                ref.kernel()
                if not ref.converged:
                    raise RuntimeError(f"SCF failed for {name}")
                values = [ref.e_tot, ref.scf_summary["exc"], *ref.dip_moment(unit="AU", verbose=0),
                          ref.mo_energy[mol.nelectron // 2 - 1]]
                print(name, j, charge, len(atoms), *(v for atom in atoms for v in atom),
                      *(f"{v:.16g}" for v in values), file=out)
                print(name, xc, ref.e_tot)


if __name__ == "__main__":
    main()
