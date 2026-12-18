"""Independent CASSCF, direct FCI densities and Schmidt entropy references."""
import os
from pathlib import Path

import numpy as np
import pyscf
from pyscf import ao2mo, fci, gto, mcscf, scf
from scipy import linalg

H2 = [(1, (0., 0., 0.)), (1, (1.4, 0., 0.))]
H4 = [(1, (0., 0., 0.)), (1, (1.41, .12, .18)),
      (1, (3.07, .65, -.03)), (1, (4.57, -.13, .22))]
LIH = [(3, (0., 0., 0.)), (1, (3.01, 0., 0.))]
WATER = [(8, (0., 0., 0.)), (1, (.26, 1.38, 1.1)), (1, (.27, -1.25, 1.4))]
CASES = [(H2, 2, 1), (H4, 2, 1), (LIH, 2, 1), (WATER, 4, 1), (H4, 2, 2), (H2, 2, 2)]


def optimized(case):
    atoms, count, roots = CASES[case]
    mol = gto.M(atom=atoms, basis="6-31g" if atoms is H2 else "sto-3g", unit="Bohr", verbose=0)
    mf = scf.RHF(mol).run(conv_tol=1e-13, conv_tol_grad=1e-10)
    assert mf.converged
    mc = mcscf.CASSCF(mf, count, count)
    if roots > 1:
        mc = mc.state_average_([1./roots]*roots)
    mc.conv_tol = 1e-11
    mc.conv_tol_grad = 2e-7
    mc.max_cycle_macro = 70
    start = mf.mo_coeff
    if case == 1:
        # Canonical RHF orbitals stall the PySCF orbital updates in this basin.
        a = np.random.default_rng(613).normal(size=(mol.nao_nr(), mol.nao_nr()))
        start = start @ linalg.expm(.1*(a-a.T))
    mc.kernel(start)
    assert mc.converged, case
    values = [mc.e_tot]
    states = mc.ci if roots > 1 else [mc.ci]
    energies = mc.e_states if roots > 1 else [mc.e_tot]
    for v, e in zip(states, energies):
        gamma = fci.direct_spin1.make_rdm1(v, count, mc.nelecas)
        values.extend([e, *np.linalg.eigvalsh(gamma)[::-1]])
    return values


def schmidt(ci, chosen):
    # PySCF reorders the orbital basis using determinants of submatrices.
    # With fixed particle counts the remaining alpha/beta block permutation
    # changes phases by local count sector only and preserves singular values.
    n = 4
    order = chosen + [p for p in range(n) if p not in chosen]
    c = fci.addons.transform_ci_for_orbital_rotation(ci, n, (2, 2), np.eye(n)[:, order])
    strings = fci.cistring.make_strings(range(n), 2)
    k = len(chosen)
    mask = (1 << k) - 1
    amplitudes = np.zeros((4**k, 4**(n-k)))
    for i, a in enumerate(strings):
        for j, b in enumerate(strings):
            local = ((a & mask) << k) | (b & mask)
            rest = ((a >> k) << (n-k)) | (b >> k)
            amplitudes[local, rest] = c[i, j]
    p = np.linalg.svd(amplitudes, compute_uv=False)**2
    return -np.sum(p[p > 0]*np.log(p[p > 0]))


def densities():
    mol = gto.M(atom=H4, basis="sto-3g", unit="Bohr", verbose=0)
    x = linalg.inv(linalg.sqrtm(mol.intor("int1e_ovlp")))
    h = x.T @ scf.hf.get_hcore(mol) @ x
    v = ao2mo.kernel(mol, x)
    _, ci = fci.direct_spin1.kernel(h, v, 4, (2, 2), tol=1e-13)
    one, two = fci.direct_spin1.make_rdm12(ci, 4, (2, 2))
    entropies = [schmidt(ci, [i] if i == j else [i, j]) for i in range(4) for j in range(i+1)]
    return [*one.ravel(), *two.ravel(), *entropies]


def main():
    lines = [f"# PySCF {pyscf.__version__} active-space optimizations then H4 reduced densities and entropies"]
    for i in range(len(CASES)):
        lines.append(" ".join(f"{x:.16g}" for x in (i, *optimized(i))))
    lines.append(" ".join(f"{x:.16g}" for x in densities()))
    cache = Path(os.environ.get("SCIENCE_CACHE", Path(__file__).resolve().parents[5] / "data/cache"))
    target = cache / "casscf/reference.txt"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(lines)+"\n")


if __name__ == "__main__":
    main()
