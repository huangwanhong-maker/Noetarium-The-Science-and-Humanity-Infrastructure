"""Generate the optional factorization cache via LAPACK, symmetric S^-1/2 and PySCF."""
from pathlib import Path

import numpy as np
import pyscf
from pyscf import ao2mo, gto, mp, scf
from scipy import linalg


def calculate(atoms, charge, chol, cutoff):
    molecule = gto.M(atom=atoms, charge=charge, basis="sto-3g", unit="Bohr", verbose=0)
    n = molecule.nao_nr()
    overlap = molecule.intor("int1e_ovlp")
    # LAPACK's complete-pivoting Cholesky returns a permuted packed-pair matrix.
    pair = molecule.intor("int2e", aosym="s4")
    factor, pivots, rank, info = linalg.lapack.dpstrf(pair, tol=chol, lower=True)
    assert info >= 0
    columns = np.tril(factor[:, :rank])[np.argsort(pivots)]
    l = np.zeros((rank, n, n))
    i, j = np.tril_indices(n)
    l[:, i, j] = l[:, j, i] = columns.T
    # The factor eigenspectrum is invariant under orthogonal rotations.
    # Use a symmetric Lowdin basis independent of the C++ canonical basis.
    s = linalg.sqrtm(overlap)
    x = linalg.inv(s)
    w, u = np.linalg.eigh(x @ l @ x)
    w[np.abs(w) <= cutoff] = 0
    b = (u * w[:, None, :]) @ u.transpose(0, 2, 1)
    ao = s @ b @ s
    approx = np.einsum("apq,ars->pqrs", ao, ao)
    exact = ao2mo.restore(1, pair, n)
    mf = scf.RHF(molecule)
    mf._eri = ao2mo.restore(8, approx, n)
    mf.direct_scf = False
    mf.conv_tol = 1e-13
    mf.conv_tol_grad = 1e-10
    energy = mf.kernel()
    assert mf.converged
    correlation = mp.MP2(mf).kernel()[0]
    two = np.einsum("apq,ars->pqrs", b, b)
    t = x @ mf.get_hcore() @ x + np.einsum("llij->ij", two) - .5*np.einsum("illj->ij", two)
    one_norm = np.abs(np.linalg.eigvalsh(t)).sum()
    two_norm = .25 * (np.abs(w).sum(axis=1)**2).sum()
    return (rank, np.count_nonzero(w), np.abs(exact-approx).max(),
            np.linalg.norm(exact-approx), energy, correlation, one_norm, two_norm)


def main():
    systems = [
        ([(2, (0., 0., 0.)), (1, (1.5, 0., 0.))], 1),
        ([(1, (0., 0., 0.)), (1, (1.41, .12, .18)),
          (1, (3.07, .65, -.03)), (1, (4.57, -.13, .22))], 0),
        ([(8, (0., 0., 0.)), (1, (.26, 1.38, 1.1)), (1, (.27, -1.25, 1.4))], 0),
    ]
    text = [f"# PySCF {pyscf.__version__} case chol cutoff rank modes max_entry frobenius RHF MP2 lambda1 lambda2"]
    for system, (atoms, charge) in enumerate(systems):
        for chol, cutoff in [(1e-10, 1e-8), (1e-5, .001), (.001, .03)]:
            values = calculate(atoms, charge, chol, cutoff)
            text.append(" ".join(f"{x:.16g}" for x in (system, chol, cutoff, *values)))
    target = Path(__file__).resolve().parents[5] / "data/cache/factorization/reference.txt"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(text)+"\n")


if __name__ == "__main__":
    main()
