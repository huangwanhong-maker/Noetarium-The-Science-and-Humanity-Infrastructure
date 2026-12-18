"""Optional CCSD(T), orbital density and spin-conserving EOM-EE reference."""
import os
from pathlib import Path

import numpy as np
import pyscf
from pyscf import cc, gto, scf

WATER = [(8, (0., 0., 0.)), (1, (.26, 1.38, 1.1)), (1, (.27, -1.25, 1.4))]
CASES = [
    ([(1, (0., 0., 0.)), (1, (1.4, 0., 0.))], 0),
    ([(1, (0., 0., 0.)), (1, (1.41, .12, .18)),
      (1, (3.07, .65, -.03)), (1, (4.57, -.13, .22))], 0),
    ([(3, (0., 0., 0.)), (1, (3.01, 0., 0.))], 0),
    (WATER, 1), (WATER, 0),
]


def projected_eom(mf, frozen, singles, doubles):
    # Use PySCF's spin-orbital EOM matrix-vector product on every unit
    # vector that preserves M_s. Exclude spin-flip rows and columns.
    gcc = cc.GCCSD(mf.to_ghf(), frozen=2*frozen)
    spin = gcc.mo_coeff.orbspin[gcc.get_frozen_mask()]
    assert np.all(spin == np.arange(len(spin)) % 2)
    gcc.t1 = singles
    gcc.t2 = doubles
    solver = gcc.EOMEE()
    imds = solver.make_imds()
    so, sv = spin[:gcc.nocc], spin[gcc.nocc:]
    single = so[:, None] == sv[None, :]
    double = (so[:, None, None, None]+so[None, :, None, None] ==
              sv[None, None, :, None]+sv[None, None, None, :])
    mask = solver.amplitudes_to_vector(single.astype(float), double.astype(float)).astype(bool)
    unit = np.eye(mask.size)
    matrix = np.column_stack([solver.matvec(e, imds)[mask] for e in unit[mask]])
    return np.sort_complex(np.linalg.eigvals(matrix))


def run(atoms, frozen):
    mol = gto.M(atom=atoms, basis="sto-3g", unit="Bohr", verbose=0)
    mf = scf.RHF(mol).run(conv_tol=1e-13, conv_tol_grad=1e-10)
    assert mf.converged
    cluster = cc.CCSD(mf, frozen=frozen)
    cluster.max_cycle = 200
    cluster.conv_tol = 1e-13
    cluster.conv_tol_normt = 1e-11
    eris = cluster.ao2mo()
    # Residual at the MP2 guess, from PySCF's independent Jacobi update.
    emp2, t1, t2 = cluster.init_amps(eris)
    t1.fill(0)
    new1, new2 = cluster.update_amps(t1, t2, eris)
    nocc = t1.shape[0]
    d1 = eris.mo_energy[:nocc, None] - eris.mo_energy[None, nocc:]
    d2 = d1[:, None, :, None] + d1[None, :, None, :]
    r1 = cc.addons.spatial2spin((new1-t1)*d1)
    r2 = cc.addons.spatial2spin((new2-t2)*d2)
    residual = np.hypot(np.linalg.norm(r1), .5*np.linalg.norm(r2))
    cluster.kernel(eris=eris)
    assert cluster.converged
    triples = cluster.ccsd_t(eris=eris)
    cluster.solve_lambda(eris=eris)
    assert cluster.converged_lambda
    rho = cluster.make_rdm1(ao_repr=True)
    singles = cc.addons.spatial2spin(cluster.t1)
    doubles = cc.addons.spatial2spin(cluster.t2)
    roots = projected_eom(mf, frozen, singles, doubles)
    return [emp2, residual, cluster.e_corr, triples, np.linalg.norm(singles),
            .5*np.linalg.norm(doubles), *rho.ravel(), len(roots),
            *np.column_stack((roots.real, roots.imag)).ravel()]


def main():
    lines = [f"# PySCF {pyscf.__version__} case MP2 residual CCSD_corr (T) norms AO_density count EOM_pairs"]
    for i, case in enumerate(CASES):
        values = run(*case)
        lines.append(" ".join(f"{x:.16g}" for x in (i, *values)))
    cache = Path(os.environ.get("SCIENCE_CACHE", Path(__file__).resolve().parents[5] / "data/cache"))
    target = cache / "coupled_cluster/reference.txt"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(lines)+"\n")


if __name__ == "__main__":
    main()
