"""PySCF analytic gradients, stationary H2 geometry and harmonic frequency."""
import os
from pathlib import Path

for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[key] = "1"

import numpy as np
import pyscf
from pyscf import dft, gto, mcscf, mp, scf
from pyscf.hessian import thermo
from scipy.optimize import brentq
from scipy.integrate import solve_ivp

DEST = Path(__file__).parent
WATER = [(8, -0.2, 0.1, 0.18), (1, 0.4, -1.2, 1.3), (1, -0.5, 1.27, 1.46)]
CASES = [
    ("H2", "rhf", 0, [(1, 0, 0, 0), (1, 1.6, 0, 0)]),
    ("water", "rhf", 0, WATER),
    ("water", "mp2", 0, [(8, 0, 0, 0), (1, 0, 1.43, 1.1), (1, 0, -1.43, 1.1)]),
    ("HeH+", "ci", 1, [(2, 0, 0, 0), (1, 0.9, 1.2, 0)]),
    ("H2", "rks", 0, [(1, 0, 0, 0), (1, 1.6, 0, 0)]),
]


def reference(atoms, method, charge):
    mol = gto.M(atom=[(z, xyz) for z, *xyz in atoms], unit="Bohr", basis="sto-3g",
                spin=0, charge=charge, symmetry=False, verbose=0)
    if method == "rks":
        ref = dft.RKS(mol)
        ref.xc = "LDA_X,LDA_C_PW_MOD"
        ref.grids.level = 7
        ref.grids.radii_adjust = None
        ref.grids.prune = None
        ref.small_rho_cutoff = 0
    else:
        ref = scf.RHF(mol)
    ref.conv_tol = 1e-13
    ref.conv_tol_grad = 1e-10
    ref.kernel()
    if not ref.converged:
        raise RuntimeError("SCF failed")
    if method == "mp2":
        ref = mp.MP2(ref).run()
    if method == "ci":
        # The active space is the full two-electron, two-orbital singlet space.
        ref = mcscf.CASCI(ref, 2, 2).run()
    gradient = ref.nuc_grad_method()
    if method == "rks":
        gradient.grid_response = True
    return ref, gradient.kernel()


def main():
    with (DEST / "gradients.txt").open("w") as out:
        print(f"# PySCF {pyscf.__version__} STO-3G name method charge count (Z x y z in bohr)... total_Eh gradient_Eh_per_bohr...", file=out)
        for name, method, charge, atoms in CASES:
            ref, grad = reference(atoms, method, charge)
            print(name, method, charge, len(atoms), *(x for atom in atoms for x in atom),
                  f"{ref.e_tot:.16g}", *(f"{v:.16g}" for v in grad.ravel()), file=out)

    def pair(r):
        return reference([(1, 0, 0, 0), (1, r, 0, 0)], "rhf", 0)

    r = brentq(lambda x: pair(x)[1][1, 0], 1.2, 1.6, xtol=1e-13)
    hf, _ = pair(r)
    hessian = hf.Hessian().kernel()
    vibration = thermo.harmonic_analysis(hf.mol, hessian, mass=np.array([1.008, 1.008]))
    # The equal-mass motion reduces to one radial equation. Evolve it with
    # adaptive DOP853 and analytic gradients, independently of Cartesian Verlet.
    bohr = 5.29177210544e-11 * 1e9
    hartree = 4.3597447222060e-18 * 6.02214076e23 / 1000

    def rhs(t, state):
        _, grad = pair(state[0] / bohr)
        return [state[1], -2 * grad[1, 0] * hartree / (1.008 * bohr)]

    motion = solve_ivp(rhs, (0, 0.008), [r * bohr + 0.003, 0.], method="DOP853", rtol=1e-11, atol=1e-13)
    if not motion.success:
        raise RuntimeError(motion.message)
    with (DEST / "h2.txt").open("w") as out:
        print(f"# PySCF {pyscf.__version__} H2 RHF/STO-3G 1.008 Da dist_bohr total_Eh wavenumber_cm^-1 after_8fs_dist_nm relative_velocity_nm_ps", file=out)
        print(r, hf.e_tot, vibration["freq_wavenumber"][0].real, *motion.y[:, -1], file=out)


if __name__ == "__main__":
    main()
