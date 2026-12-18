"""Regenerate independent UHF, UMP2, spin and analytic force references."""
import os
from pathlib import Path

for variable in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[variable] = "1"

import numpy as np
import pyscf
from pyscf import fci, gto, mp, scf
from scipy.optimize import brentq

DEST = Path(__file__).parent

# name, charge, N_alpha - N_beta, localize H2, (Z, x, y, z) in bohr
CASES = [
    ("H", 0, 1, False, [(1, 0, 0, 0)]),
    ("Li", 0, 1, False, [(3, 0, 0, 0)]),
    ("N", 0, 3, False, [(7, 0, 0, 0)]),
    ("H2+", 1, 1, False, [(1, 0, 0, 0), (1, 2.0, 0, 0)]),
    ("OH", 0, 1, False, [(8, 0, 0, 0), (1, 0, 0, 1.84)]),
    ("O2", 0, 2, False, [(8, -0.2, 0.3, -0.4), (8, 0.7, -0.9, 1.32)]),
    ("NH", 0, 2, False, [(7, 0, 0, 0), (1, 0, 0, 1.96)]),
    ("water+", 1, 1, False, [(8, -0.2, 0.1, 0.18), (1, 0.4, -1.2, 1.3), (1, -0.5, 1.27, 1.46)]),
    ("water", 0, 0, False, [(8, 0, 0, 0), (1, 0, 1.43, 1.1), (1, 0, -1.43, 1.1)]),
    ("CH3", 0, 1, False, [(6, 0, 0, 0), (1, 0, 2.04, 0), (1, 1.77, -1.02, 0), (1, -1.77, -1.02, 0)]),
]
for r in (1.4, 2.0, 2.5, 3.0, 4.0, 6.0, 9.0):
    CASES.append(("mixed_H2", 0, 0, True, [(1, 0, 0, 0), (1, r, 0, 0)]))
CASES.append(("symmetric_H2", 0, 0, False, [(1, 0, 0, 0), (1, 4., 0, 0)]))


def stability(distance):
    """Numerical curvature of a spin-flipped HOMO/LUMO rotation at RHF."""
    mol = gto.M(atom=[("H", (0, 0, 0)), ("H", (distance, 0, 0))],
                unit="Bohr", basis="sto-3g", verbose=0)
    occ, virt = scf.RHF(mol).run().mo_coeff.T
    ref = scf.UHF(mol)

    def energy(t):
        a = np.cos(t)*occ + np.sin(t)*virt
        b = np.cos(t)*occ - np.sin(t)*virt
        return ref.energy_tot(dm=np.array((np.outer(a, a), np.outer(b, b))))

    h = 0.002
    return (-energy(2*h) + 16*energy(h) - 15*energy(0))/(6*h*h)


def main():
    critical = brentq(stability, 2, 2.5)
    (DEST / "critical.txt").write_text(f"# H2 STO-3G Coulson-Fischer point in bohr\n{critical:.12f}\n")
    with (DEST / "uhf.txt").open("w") as out:
        print(f"# PySCF {pyscf.__version__} STO-3G name charge spin broken natoms (Z x y z in bohr)... "
              "total_Eh S2 MP2_ss MP2_os dipole[3] charge... spin... gradient_Eh_per_bohr... [O2 or mixed H2 UMP2_gradient...] [mixed H2 FCI]", file=out)
        for name, charge, spin, broken, atoms in CASES:
            mol = gto.M(atom=[(z, xyz) for z, *xyz in atoms], unit="Bohr", basis="sto-3g",
                        spin=spin, charge=charge, symmetry=False, verbose=0)
            hf = scf.UHF(mol)
            hf.conv_tol = 1e-13
            hf.conv_tol_grad = 1e-10
            if broken:
                # Initially place one normalized 1s orbital on each H, one per spin.
                guess = np.array([np.diag([1., 0.]), np.diag([0., 1.])])
            elif name == "symmetric_H2":
                guess = np.array([0.5 * scf.RHF(mol).run().make_rdm1()] * 2)
            else:
                guess = None
            hf.kernel(dm0=guess)
            if not hf.converged:
                raise RuntimeError(f"SCF failed for {name}")
            s2 = hf.spin_square()[0]
            grad = hf.nuc_grad_method().kernel()
            ss, os_term = 0., 0.
            if mol.nelectron > 1:
                corr = mp.UMP2(hf).run()
                ss, os_term = corr.e_corr_ss, corr.e_corr_os
            print(name, hf.e_tot, s2, ss, os_term)
            values = [hf.e_tot, s2, ss, os_term, *hf.dip_moment(unit="AU", verbose=0),
                      *hf.mulliken_pop(verbose=0)[1], *hf.mulliken_spin_pop(verbose=0)[1], *grad.ravel()]
            if name == "O2" or broken:
                values.extend(corr.nuc_grad_method().kernel().ravel())
            if broken:
                values.append(fci.FCI(mol, scf.RHF(mol).run().mo_coeff).kernel()[0])
            print(name, charge, spin, int(broken), len(atoms), *(x for atom in atoms for x in atom),
                  *(f"{v:.16g}" for v in values), file=out)


if __name__ == "__main__":
    main()
