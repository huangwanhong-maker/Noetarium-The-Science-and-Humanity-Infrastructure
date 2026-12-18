"""Optional reference for fixed-orbital active-space configuration interaction."""
import os
from pathlib import Path

import numpy as np
import pyscf
from pyscf import gto, mcscf, scf

CHAIN = [(1, (0., 0., 0.)), (1, (1.41, .12, .18)),
         (1, (3.07, .65, -.03)), (1, (4.57, -.13, .22))]
# atoms, charge, twice spin projection, number of core and active orbitals, roots
CASES = [
    ([(1, (0., 0., 0.)), (1, (1.4, 0., 0.))], 0, 0, 0, 2, 4),
    ([(1, (0., 0., 0.)), (1, (6., 0., 0.))], 0, 0, 0, 2, 4),
    (CHAIN, 0, 0, 0, 4, 4),
    (CHAIN, 0, 2, 0, 4, 3),
    ([(3, (0., 0., 0.)), (1, (3.01, 0., 0.))], 0, 0, 1, 5, 2),
    ([(8, (0., 0., 0.)), (1, (.26, 1.38, 1.1)), (1, (.27, -1.25, 1.4))], 0, 0, 3, 4, 3),
    (CHAIN[:3], 0, 1, 0, 3, 3),
]


def main():
    text = [f"# PySCF {pyscf.__version__} case root E spin2 f_from_ground occupations..."]
    for index, (atoms, charge, spin, core, count, roots) in enumerate(CASES):
        mol = gto.M(atom=atoms, charge=charge, spin=spin, basis="sto-3g", unit="Bohr", verbose=0)
        mf = scf.RHF(mol).run(conv_tol=1e-13, conv_tol_grad=1e-8 if spin else 1e-10)
        if not mf.converged:
            mf = mf.newton().run(conv_tol=1e-11, conv_tol_grad=1e-7)
        assert mf.converged, index
        sector = tuple(n-core for n in mol.nelec)
        mc = mcscf.CASCI(mf, count, sector, ncore=core)
        mc.fcisolver.nroots = roots
        mc.fcisolver.conv_tol = 1e-13
        mc.canonicalization = False
        energy, _, ci = mc.kernel()[:3]
        assert mc.converged
        coeff = mf.mo_coeff[:, core:core+count]
        position = np.einsum("pi,xpq,qj->xij", coeff, mol.intor_symmetric("int1e_r", comp=3), coeff)
        for root in range(roots):
            solver = mc.fcisolver
            spin2 = solver.spin_square(ci[root], count, sector)[0]
            gamma = solver.make_rdm1(ci[root], count, sector)
            occ = np.linalg.eigvalsh(gamma)[::-1]
            tr = solver.trans_rdm1(ci[0], ci[root], count, sector)
            dipole = np.einsum("xij,ji->x", position, tr)
            f = (2/3)*(energy[root]-energy[0])*dipole.dot(dipole)
            values = (index, root, energy[root], spin2, f, *occ)
            text.append(" ".join(f"{x:.16g}" for x in values))
    cache = Path(os.environ.get("SCIENCE_CACHE", Path(__file__).resolve().parents[5] / "data/cache"))
    target = cache / "multireference/reference.txt"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(text)+"\n")


if __name__ == "__main__":
    main()
