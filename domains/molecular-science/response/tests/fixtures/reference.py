"""Optional reference for real spin-adapted response, using PySCF's TD solvers."""
import os
from pathlib import Path

import numpy as np
import pyscf
from pyscf import gto, scf, tdscf

SYSTEMS = [
    ([(1, (0, 0, 0)), (1, (1.4, 0, 0))], 0, 0),
    ([(2, (0, 0, 0)), (1, (1.5, 0, 0))], 1, 0),
    ([(8, (0, 0, 0)), (1, (.26, 1.38, 1.1)), (1, (.27, -1.25, 1.4))], 0, 0),
    ([(8, (0, 0, 0)), (1, (.26, 1.38, 1.1)), (1, (.27, -1.25, 1.4))], 0, 1),
]


def main():
    rows = [f"# PySCF {pyscf.__version__} case triplet coupled count (omega f)..."]
    for case, (atoms, charge, frozen) in enumerate(SYSTEMS):
        mol = gto.M(atom=atoms, charge=charge, basis="sto-3g", unit="Bohr", verbose=0)
        mf = scf.RHF(mol).run(conv_tol=1e-13, conv_tol_grad=1e-10)
        assert mf.converged
        count = (mol.nelectron//2 - frozen)*(mol.nao_nr() - mol.nelectron//2)
        for spin in [0, 1]:
            for coupled, ctor in enumerate((tdscf.TDA, tdscf.TDHF)):
                td = ctor(mf)
                td.frozen = frozen
                td.singlet = not spin
                td.nstates = count
                td.conv_tol = 1e-11
                td.kernel()
                assert len(td.e) == count and np.all(td.converged) and np.all(td.e > 0)
                f = td.oscillator_strength(gauge="length")
                values = np.column_stack((td.e, f)).ravel()
                rows.append(" ".join(f"{x:.16g}" for x in (case, spin, coupled, count, *values)))
    cache = Path(os.environ.get("SCIENCE_CACHE", Path(__file__).resolve().parents[5] / "data/cache"))
    target = cache / "response/reference.txt"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(rows)+"\n")


if __name__ == "__main__":
    main()
