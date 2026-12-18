# Coupled cluster from finite determinant exponentials

Link `molecular_science::coupled_cluster` and include
`<molecular_science/coupled_cluster/exponential.hpp>`. This small-space
reference computes canonical restricted-reference spin-orbital CCSD,
a perturbative triples correction, the left-state response density and
neutral equation-of-motion excitation energies. Energies are in hartree
and molecular coordinates in bohr.

```cpp
#include <molecular_science/coupled_cluster/exponential.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace molecular_science;
  const auto mol = electronic::sto3g({{1,{}},{1,{1.41,.12,.18}},
                                     {1,{3.07,.65,-.03}},{1,{4.57,-.13,.22}}});
  const coupled_cluster::CCSD cc(mol,electronic::rhf(mol));
  const auto r = cc.solve();
  const auto left = cc.left(r.amplitudes);
  const auto roots = cc.eom(r.amplitudes);
  std::cout << std::setprecision(12) << r.energy << ' ' << r.triples
            << ' ' << r.energy+r.triples << '\n';
  std::cout << left.overlap << ' ' << roots.front() << '\n';
}
```

This four-hydrogen example gives approximately −2.18278737122 hartree
for CCSD and a triples correction of −0.0000245607751 hartree. The
CCSD(T) total is their sum. The lowest neutral EOM-CCSD gap is about
0.352319 hartree. The spectrum includes several total-spin sectors
at fixed spin projection, so the lowest root need not be bright.

## Representation and amplitude equations

`CCSD(mol,hf,frozen,limit)` uses canonical, real restricted Hartree–Fock
(RHF) orbitals. Alternatively pass an `electronic::OrbitalBasis` with the
same ordering. The Fock matrix and orbital energies are recomputed in
that frame. `frozen` defaults to zero and keeps the lowest occupied
spatial orbitals doubly occupied. They contribute to the mean field,
energy and density.

The solver enumerates all determinants at $M_S=0$ satisfying the frozen
constraint, using the [CI module](../multireference/multireference.md)
bit convention. Here the masks include the frozen core. It applies the
one- and two-body creation and annihilation operators directly in this
sector. `shifted_hamiltonian()` exposes $H-E_{\rm RHF}I$ in the order
returned by `determinants()`. The first determinant is the RHF reference.

Following [Purvis and Bartlett](https://doi.org/10.1063/1.443164),
$T=T_1+T_2$ contains spin-conserving single and double replacements.
`excitations()` gives the matching amplitude order, hole and particle
masks, excitation rank, determinant row and positive orbital-energy
gap. Each substitution occurs once and its phase is chosen so
$\tau_\mu|0\rangle=|\mu\rangle$ in the ordered determinant basis.
This absorbs the permutation factors of a redundant spin tensor.
`wavefunction(t)` gives $e^T|0\rangle$ with reference coefficient one.

Each operation by $T$ raises excitation rank, so the exponential acting
on any vector terminates after at most
$2\min(n_{\rm active\ occ},n_{\rm vir})$ powers. Retaining the entire
sector includes disconnected higher excitations such as $T_2^2/2$.
With $\bar H=e^{-T}(H-E_{\rm RHF}I)e^T$ the equations are

$$
E_{\rm corr}=\langle0|\bar H|0\rangle,\qquad
r_\nu=\langle\nu|\bar H|0\rangle=0,\qquad
J_{\nu\mu}=\langle\nu|[\bar H,\tau_\mu]|0\rangle .
$$

The Jacobian is exact even away from a solution because pure excitation
operators commute. `evaluate(t)` returns the projected residual vector,
its Euclidean norm, total and correlation energies. `jacobian(t)`
evaluates these commutators. `solve(options,start)` uses an MP2 guess
unless given an initial amplitude vector. A Newton step with a norm cap
and backtracking reduces the residual. Convergence uses a default
$10^{-10}$ hartree residual threshold, a step cap of one and at most
25 updates. Singular denominators, stalled updates or exhaustion throw.
Inspect `history` for accepted energies, residual norms and step lengths.
CCSD energies have no variational upper-bound guarantee. A small residual
does not identify a unique root of the nonlinear equations.

## Triples, adjoint and excitation spectrum

* `Result.mp2` and `Result.triples` are additive correlation corrections
  to RHF and CCSD respectively. For canonical orbitals, the
  [CCSD(T) correction](https://doi.org/10.1016/S0009-2614(89)87395-6)
  uses connected triples
  $W_a=\langle a|[H,T_2]|0\rangle$ and
  $V_a=\langle a|H(T_1+T_2)|0\rangle$. Sum
  $-W_aV_a/\Delta_a$ once per unique triple determinant with positive
  orbital gap $\Delta_a$. This is a noniterative correction. No
  triples amplitudes feed back into the CCSD equations.
* `left(t)` solves $J^T\lambda=-\partial E/\partial t$.
  The bra $(\langle0|+\sum_\mu\lambda_\mu\langle\mu|)e^{-T}$ and ket
  $e^T|0\rangle$ have overlap one. Their spin-summed, symmetrized
  single-particle density is the CCSD energy derivative for a real
  symmetric one-body perturbation at fixed orbitals. It includes frozen
  shells. The AO density is $C\gamma C^T$. Orbital relaxation, nuclear
  gradients and derivatives of the triples correction are outside this
  calculation.
* `eom(t)` returns the complex eigenvalues of $J$ sorted by real and then
  imaginary part, following the [biorthogonal EOM formulation](https://doi.org/10.1063/1.464746).
  These are excitation energies relative to CCSD. This calculation
  preserves charge and $M_S$. It retains negative or complex eigenvalues
  for diagnosis. Close to a defective eigenvalue, a non-Hermitian
  spectrum can be highly sensitive to rounding and to small changes in
  amplitudes. Both `left` and `eom` require stationarity to a configurable
  tolerance, defaulting to $10^{-8}$ hartree.

## Validation

`tests/check_coupled_cluster.cpp` verifies exact two-electron energies,
normalized coefficients, density and all three neutral gaps against
full configuration interaction. For two independent copies of a
two-orbital molecule the test sets every interfragment coupling to
zero, measures the disconnected quadruple and checks additive energies.
The same projected singles-and-doubles CI space omits this quadruple.
Finite differences test every Jacobian entry away from a solution and
the left-state density against re-solved CCSD energies under diagonal
one-body perturbations. Additional checks exercise failed convergence,
invalid amplitudes and a completely frozen system.

`python tests/fixtures/reference.py` builds an optional local
`data/cache/coupled_cluster/reference.txt` with [PySCF 2.15.1](https://pyscf.org/user/cc.html).
Both generator and tests honor `SCIENCE_CACHE` as the cache root.
Missing data skips the external comparison only. Malformed data fails.
The five tests are H₂, distorted H₄, LiH and distorted H₂O with and
without a frozen oxygen core, all in STO-3G.

The generator uses restricted tensor equations, obtains the initial
residual by undoing the denominators in a Jacobi update and forms the
spin-conserving EOM matrix from PySCF generalized-spin matrix-vector
products. The measurements compare the MP2 guess residual, single and
double amplitude norms, correlation energies, triples corrections,
all AO density entries and 353 excitation energies. The largest absolute
differences were below $6\times10^{-13}$ hartree in CCSD correlation,
$10^{-14}$ hartree in triples and $7\times10^{-11}$ hartree in excitation
energies. AO densities agreed within $2\times10^{-11}$.

## Scope and current research

The determinant representation costs combinatorial storage. With $D$
determinants and $K$ excitation amplitudes the shifted Hamiltonian uses
$D^2$ entries, the Jacobian $K^2$, and each Jacobian evaluation applies
the similarity transform to $K+1$ columns. The default guard is 512
determinants, checked before enumeration. There are at most 32 spatial
orbitals. This design favors transparent tests of connected and
disconnected terms in tiny systems. Strong static correlation,
dissociation and small excitation denominators can require a
[multireference calculation](../casscf/casscf.md).

Production CCSD uses tensor contractions to avoid the complete
determinant space. [Local natural orbital full triples (2025)](https://doi.org/10.1021/acs.jctc.4c01716)
restrict expensive high-rank work to local orbital domains. A
[2026 stochastic-contraction preprint](https://arxiv.org/abs/2602.17158)
studies sampling within tensor contractions. Another
[2026 study](https://arxiv.org/abs/2610.12315) explores extrapolating
finite-basis correlation energies across coupled-cluster ranks. These
methods have separate approximation and validation requirements.
