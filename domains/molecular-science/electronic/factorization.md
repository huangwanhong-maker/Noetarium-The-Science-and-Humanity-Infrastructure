# Double factorization of molecular Hamiltonians

`<molecular_science/electronic/factorization.hpp>` accepts the same real
spatial integrals as `electronic::rhf`. It constructs a sum of low-rank
factors for the Coulomb tensor, solves the resulting restricted Hartree–Fock
(RHF) and second-order Møller–Plesset (MP2) problems and estimates a
qubitization normalization and phase-estimation query count. All energies
are in hartree. Link `molecular_science::electronic`.

## Example

```cpp
#include <molecular_science/electronic/factorization.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace molecular_science::electronic;
  using namespace molecular_science::electronic::factorization;
  const auto water = sto3g({{8,{}}, {1,{.26,1.38,1.1}}, {1,{.27,-1.25,1.4}}});
  const DoubleFactorization model(water,{.cholesky_tolerance=1e-5,
                                         .eigenvalue_tolerance=1e-3});
  const auto& d = model.diagnostics();
  if (!d.cholesky_converged) return 1;
  const auto hf = model.rhf();
  const double correlation = model.mp2(hf);
  const auto q = model.resources(.001,NumberShift::median);
  std::cout << std::setprecision(11) << d.cholesky_rank << ' '
            << d.total_secondary_rank << ' ' << hf.energy << ' '
            << correlation << ' ' << q.queries << '\n';
}
```

The distorted water geometry uses bohr. The example gives 26 Cholesky
factors and 121 spectral modes. It prints energies of −74.959698875 and
−0.039142612582 hartree and a shifted estimate of 58,392 walk queries.
The two energy outputs are the
total RHF energy including nuclear repulsion and the MP2 **correction**.
The phase-estimation target applies to the retained Hamiltonian. Inspect
the integral errors independently before comparing two query counts.

## Two controlled approximations

1. Arrange the repulsion integrals in chemists' notation as the positive
   semidefinite matrix $V_{(ij),(kl)}=(ij|kl)$, one row per unique atomic
   orbital (AO) pair. Starting with $R=V$, choose the largest residual
   diagonal $R_{pp}$. Append $L^{(r)}=R_{:p}/\sqrt{R_{pp}}$ and subtract its
   outer product. The implementation computes residual columns from the
   original packed integrals and prior columns. This is
   [pivoted Cholesky for electron integrals](https://doi.org/10.1002/wcms.1692).
   Before the second approximation, positive semidefiniteness implies
   $|R_{pq}|\le\sqrt{R_{pp}R_{qq}}$.
2. Reshape each column as a symmetric matrix and transform into an
   orthonormal orbital basis $X^TSX=I$. Diagonalize
   $B_r=X^TL^{(r)}X=\sum_j w_{rj}u_{rj}u_{rj}^T$. Keep weights of either
   sign with $|w_{rj}|$ above the cutoff. `leaves()` stores only these
   weights and vectors. `orthogonalizer()` returns $X$ and `ao_factor(r)`
   returns $X^{-T}B_r X^{-1}$ for retained factor $r$. Using the overlap
   metric at this step makes the spectral cutoff and normalization
   independent of the chosen orthonormal rotation.

| `Options` field | Default | Meaning |
|---|---:|---|
| `cholesky_tolerance` | $10^{-10}$ | Maximum residual diagonal in hartree |
| `eigenvalue_tolerance` | 0 | Drop absolute factor weights at or below this value in square-root hartree |
| `max_rank` | unlimited | Cap the number of first-stage pivots, with zero dropping the entire two-electron part |
| `overlap_threshold` | $10^{-9}$ | Require the smallest overlap eigenvalue to exceed this fraction of the largest |

A pivot cap or the roundoff floor can stop Cholesky early.
`cholesky_converged` refers only to its requested diagonal threshold.
The constructor checks the dimensions, finite integrals, positive metric,
negative residual diagonals and pairwise Cauchy–Schwarz inequalities up to
roundoff. These screens assume physical input from `build_integrals`.
They cannot certify arbitrary user-supplied pair matrices as positive
semidefinite when the factorization stops early.

### Measuring the effect on energies

`maximum_error` and `frobenius_error` measure the final AO integral residual
against the input, counting all ordered indices for the latter. For fixed
electron number $N_e$, with $s_{\min}$ the least eigenvalue of the AO
overlap, the diagnostic `energy_bound` uses

$$
|\Delta E_j|\le {N_e\choose2}
\frac{\|V-\widetilde V\|_F}{s_{\min}^2}.
$$

Each transformed index costs at most $\|X\|_2=1/\sqrt{s_{\min}}$.
Rearranging the transformed four-index residual into a two-particle
operator preserves its Frobenius norm, which bounds its spectral norm.
Spin identity factors preserve the spectral norm. Sum over electron pairs
and apply the Hermitian eigenvalue perturbation bound. This estimate can
be loose, particularly near linear dependence. It concerns exact ordered
eigenvalues of the same finite-basis Hamiltonian and ignores floating-point
roundoff. It does not bound MP2 errors, changes between local SCF solutions,
basis incompleteness or phase-estimation errors.

### Classical energies

For spin-summed density $P$, the retained AO factors $L_r$ give

$$
F=h+\sum_r\left[L_r\operatorname{tr}(P L_r)-\tfrac12 L_r P L_r\right].
$$

`fock(P)` and `rhf(options,initial)` use this contraction. The latter
reuses the common SCF driver and its convergence requirements.
`mp2(hf,frozen)` checks canonical orbitals against this same model, drops
the lowest `frozen` occupied spatial orbitals and forms only the
occupied–virtual blocks $D^r_{ia}=(C^TL_r C)_{ia}$. Both direct and
exchange terms use dot products such as
$(ia|jb)=\sum_r D^r_{ia}D^r_{jb}$. A gap below the numerical threshold
raises an error. Small positive gaps can still invalidate perturbation
theory. `reconstruct()` explicitly builds packed integrals, for example
to call the existing two-electron singlet CI solver.

This is a small-system reference implementation. It consumes the original
packed ERIs at setup and scans every unique integral to audit the residual.
The resulting object stores the one-body data and spectral factors.
`leaf_doubles` counts only $\sum_r (n+1)\operatorname{rank}B_r$ real leaf
entries. Compare with `packed_doubles` before assuming storage savings.
For small systems the spectral representation can be larger. RHF caches
dense AO factors, using $O(Rn^2)$ additional doubles and $O(Rn^3)$ work
per Fock build for $R$ retained factors. MP2 contracts
$O(R n_\mathrm{occ}^2 n_\mathrm{vir}^2)$ terms after transforming the factors.
No streaming integral engine, orbital localization, active space selection
or gradient of the truncation is implemented.

## Quantum resource model

Following [von Burg et al., Eqs. 15–17](https://doi.org/10.1103/PhysRevResearch.3.033055)
and [Lee et al., Eq. 45 and Appendix C](https://doi.org/10.1103/PRXQuantum.2.030305),
`resources(phase_error)` uses the real spatial-orbital convention

$$
T=X^T hX+\sum_r\left[\operatorname{tr}(B_r)B_r-\tfrac12 B_r^2\right],
\quad \lambda_1=\|T\|_*,\quad
\lambda_2=\tfrac14\sum_r\|B_r\|_*^2,\quad
Q=\left\lceil\frac{\pi(\lambda_1+\lambda_2)}{2\epsilon}\right\rceil .
$$

The nuclear norm here is the sum of absolute eigenvalues of a symmetric
matrix. The same retained factors enter both terms. The normalization for
a linear combination of unitaries depends on the decomposition, so multiple
factorizations of the same Hamiltonian can produce different values.
`queries` estimates calls to the qubitized walk. It omits state preparation,
overlap with the desired eigenstate, repetitions, circuit synthesis,
coefficient loading and error correction. `spin_orbitals` counts the
unreduced fermionic modes. Hardware and logical qubit budgets require
a separate circuit model.

The optional `NumberShift::median` uses particle-number symmetry.
For $H'=H-\mu\hat N$, the sector of interest is recovered by adding
`sector_offset` $=\mu N_e$ to the shifted energy, in addition to any
other separately tracked scalar terms. The shift changes $T$ to
$T-\mu I$. A median of its original eigenvalues minimizes
$\sum_j |t_j-\mu|$ over scalar shifts while leaving the two-body part
unchanged. Only the resource estimate uses the shift. RHF and MP2
always use the physical one-body operator. The
[BLISS framework](https://arxiv.org/abs/2304.13772) explores larger
families of block-preserving shifts.

## Validation and current directions

`tests/check_factorization.cpp` checks a single orbital and a synthetic
signed rank-one pair tensor analytically. Further checks compare full
four-index reconstruction, arbitrary-density exchange, RHF, MP2, frozen
cores and fixed-sector shifts against direct contractions and two-electron CI.
They also cover rank exhaustion, malformed inputs and nonconvergence.

The optional independent comparison uses `python tests/fixtures/factorization.py`
with PySCF 2.15.1, NumPy 2.5.5 and SciPy 1.18.1. It generates
`data/cache/factorization/reference.txt` using LAPACK `dpstrf`, a symmetric
Löwdin basis and PySCF applied to reconstructed integrals. It explicitly
contracts the transformed four-index tensor for $T$. The comparison
skips an absent cache and fails on malformed data. Nine STO-3G cases
cover HeH⁺, a distorted four-hydrogen chain and the water example above,
each at three cutoff settings. The maximum observed differences from
PySCF were below $3\times10^{-13}$ hartree for RHF and
$2\times10^{-12}$ hartree for MP2. This compares implementations of the
same approximation. Tighten both cutoffs to assess model error.

Several recent developments address distinct costs.

* [Screened Cholesky construction](https://pubmed.ncbi.nlm.nih.gov/31117774/)
  selects pivots before forming vectors, reducing the need for stored
  four-index input.
* [Regularized compressed double factorization](https://quantum-journal.org/papers/q-2024-06-13-1371/)
  optimizes a representation over orbital rotations and more general core
  matrices. [Symmetry-compressed factorization](https://pmc.ncbi.nlm.nih.gov/articles/PMC11403611/)
  exploits conserved operators during this optimization. These approaches
  target circuit costs beyond a raw integral threshold.
* [Tensor hypercontraction](https://doi.org/10.1103/PRXQuantum.2.030305)
  uses a different shared orbital representation and its own block
  encoding. A [November 2026 preprint on mixed sparse and double
  factorization](https://arxiv.org/abs/2611.05603) studies assigning
  different Cholesky factors to different encodings. Its comparison
  illustrates why reducing normalization alone need not reduce gate cost.
