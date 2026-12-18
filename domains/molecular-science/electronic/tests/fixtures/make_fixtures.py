"""Reference molecular data from PySCF 2.15.1. Run this file to refresh both text fixtures."""
import os
from pathlib import Path

for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[key] = "1"

import numpy as np
import pyscf
from pyscf import fci, gto, mp, scf

DEST = Path(__file__).parent
# Coordinates in bohr. These are fixed numerical test geometries, not fitted bond lengths.
CASES = [
    ("H2", 0, [(1, 0, 0, 0), (1, 1.4, 0, 0)]),
    ("H2_stretched", 0, [(1, 0, 0, 0), (1, 8, 0, 0)]),
    ("H2_split", 0, [(1, 0, 0, 0), (1, 1.4, 0, 0)]),
    ("He", 0, [(2, 0, 0, 0)]),
    ("HeH+", 1, [(2, 0, 0, 0), (1, 1.5, 0, 0)]),
    ("LiH", 0, [(3, 0, 0, 0), (1, 3.01, 0, 0)]),
    ("Be", 0, [(4, 0, 0, 0)]),
    ("BH3", 0, [(5, 0, 0, 0), (1, 0, 2.24, 0), (1, 1.94, -1.12, 0), (1, -1.94, -1.12, 0)]),
    ("CH4", 0, [(6, 0, 0, 0), (1, 1.19, 1.19, 1.19), (1, 1.19, -1.19, -1.19),
                (1, -1.19, 1.19, -1.19), (1, -1.19, -1.19, 1.19)]),
    ("NH3", 0, [(7, 0, 0, 0), (1, 0, 1.78, 0.72), (1, 1.54, -0.89, 0.72), (1, -1.54, -0.89, 0.72)]),
    ("H2O", 0, [(8, 0, 0, 0), (1, 0, 1.43, 1.10), (1, 0, -1.43, 1.10)]),
    ("HF", 0, [(9, 0, 0, 0), (1, 0, 0, 1.73)]),
    ("Ne", 0, [(10, 0, 0, 0)]),
    ("N2", 0, [(7, 0, 0, 0), (7, 0, 0, 2.07)]),
    ("CO", 0, [(6, -0.15, 0.3, -0.20), (8, 0.76, -0.91, 1.31)]),
]


def integrals(mol):
    """Lower triangles and eightfold-symmetric two-electron integrals in PySCF's AO order."""
    with (DEST / "co_integrals.txt").open("w") as out:
        print("# CO  STO-3G  S  T  V  x  y  z  (ij|kl)  atomic units", file=out)
        tri = np.tril_indices(mol.nao)
        for op in ("int1e_ovlp", "int1e_kin", "int1e_nuc", "int1e_r"):
            for matrix in mol.intor(op).reshape(-1, mol.nao, mol.nao):
                np.savetxt(out, matrix[tri], fmt="%.16g")
        np.savetxt(out, mol.intor("int2e", aosym="s8"), fmt="%.16g")


def main():
    with (DEST / "molecules.txt").open("w") as out:
        print(f"# PySCF {pyscf.__version__} name basis charge natoms (Z x y z)... E_nuc E_RHF E_corr_MP2 "
              "E_corr_MP2_frozen1 E_FCI_if_nelec2 dipole[3] density_at_probe charges... orbital_energies...", file=out)
        for name, charge, atoms in CASES:
            basis = "6-31g" if name == "H2_split" else "sto-3g"
            mol = gto.M(atom=[(z, xyz) for z, *xyz in atoms], basis=basis, unit="Bohr",
                        charge=charge, spin=0, symmetry=False, verbose=0)
            ref = scf.RHF(mol)
            ref.conv_tol = 1e-13
            ref.conv_tol_grad = 1e-10
            ref.kernel()
            if not ref.converged:
                raise RuntimeError(f"SCF failed for {name}")
            print(name, ref.e_tot)
            values = [mol.energy_nuc(), ref.e_tot]
            for frozen in (0, 1):
                active = frozen < mol.nelectron // 2 < mol.nao
                values.append(mp.MP2(ref, frozen=frozen).kernel()[0] if active else 0.)
            if mol.nelectron == 2:
                values.append(fci.FCI(ref, singlet=True).kernel()[0])
            values.extend(ref.dip_moment(unit="AU", verbose=0))
            ao = mol.eval_gto("GTOval_sph", np.array([[0.33, -0.51, 0.72]]))[0]
            values.append(ao @ ref.make_rdm1() @ ao)
            values.extend(ref.mulliken_pop(verbose=0)[1])
            values.extend(ref.mo_energy)
            print(name, basis, charge, len(atoms), *(v for atom in atoms for v in atom),
                  *(f"{v:.16g}" for v in values), file=out)
            if name == "CO":
                integrals(mol)


if __name__ == "__main__":
    main()
