# Configuration interaction in active orbitals

`<molecular_science/multireference/determinants.hpp>` describes several
electrons in a common set of real spatial orbitals. It supports complete
active-space configuration interaction (CASCI), full configuration
interaction (FCI) when every orbital is active, explicit determinant
subspaces and deterministic selection with an Epstein–Nesbet correction.
Link `molecular_science::multireference`. Inputs and outputs use atomic units.

## Example

```cpp
#include <molecular_science/multireference/determinants.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace molecular_science;
  using namespace multireference;
  const auto mol = electronic::sto3g({{1,{}},{1,{6.,0,0}}});
  const auto hf = electronic::rhf(mol);
  const OrbitalBasis mo(mol,hf.coefficients);
  const Hamiltonian h(mo);
  const auto exact = h.full(4);
  const auto selected = h.selected({.max_determinants=2,.batch=1});
  const auto& ground = exact.states[0];
  std::cout << std::setprecision(10) << ground.energy << ' '
            << ground.occupations[0] << ' ' << ground.occupations[1] << '\n';
  std::cout << selected.solution.states[0].energy << ' '
            << h.transition(exact,0,2).oscillator_strength << '\n';
}
```

For H₂ stretched to 6 bohr, the finite-basis ground energy is
−0.933402177 hartree. The natural occupations are about 1.053 and 0.947.
Both orbitals participate substantially. A single restricted determinant
would have occupations 2 and 0. The two selected determinants reproduce
the lowest singlet in this example.

## Choosing the sector

`electronic::OrbitalBasis(mol,C)` reuses the existing AO integral
transformation and checks $C^T S C=I$. The columns may come from RHF
or another real orthonormal spatial basis. The following choices fix the
orbitals throughout the calculation.

| Construction | Sector |
|---|---|
| `Hamiltonian(mo,twice_ms)` | Full space with $N_\alpha-N_\beta=2M_S$, default zero |
| `Hamiltonian(mo,contiguous(mo,core,count,twice_ms))` | First `core` columns doubly occupied, next `count` active, remaining columns empty |
| `Hamiltonian(mo,Space{core_indices,active_indices,alpha,beta})` | Arbitrary ordered active columns and specified numbers of active electrons of each spin |

All indices start at zero. For water in a seven-orbital basis,
`contiguous(mo,3,4)` forms a (4 electrons, 4 orbitals) model. Use the
spin projection compatible with the electron count. Different total
spins can occur at the same projection. Degenerate roots may mix spins.
The solver reports $\langle S^2\rangle$ and does not enforce a given
total spin.

For $m$ active orbitals a determinant uses a 64-bit mask. Bits
$0,\ldots,m-1$ hold alpha and bits $m,\ldots,2m-1$ hold beta.
The local bit order follows `Space.active`. The reference occupies the
first available orbitals of each spin. The sector dimension is
$\binom m{N_\alpha}\binom m{N_\beta}$, with both counts here active.

## Matrix elements and observables

The constant includes the nuclear repulsion and doubly occupied core
orbitals. For core indices $i,j$ and active indices $p,q$,

$$
E_0=E_{\mathrm{nuc}}+2\sum_i h_{ii}
  +\sum_{ij}[2(ii|jj)-(ij|ji)],\qquad
h'_{pq}=h_{pq}+\sum_i[2(pq|ii)-(pi|iq)] .
$$

The remaining Hamiltonian uses $h'$ and the active repulsion integrals
in chemists' notation. The Slater–Condon rules generate the diagonal,
single replacements and double replacements. A creation or annihilation
changes sign for every occupied lower bit. `full(roots,limit)` generates
all determinants in the sector. `project(masks,roots,limit)` accepts a
user-selected subspace. Both diagonalize a real symmetric matrix, return
the lowest requested states and check the eigenvector residuals.

* `State.energy` is the total energy including the constant. The real
  `coefficients` follow `Solution.determinants`.
* `density` is the active spin-summed one-particle density with
  $\gamma_{pq}=\sum_\sigma\langle c^\dagger_{p\sigma}c_{q\sigma}\rangle$.
  `occupations` are its descending eigenvalues. `natural_orbitals` holds
  the corresponding columns in active coordinates. Core occupations
  equal two and external occupations equal zero by construction.
* `spin_squared` evaluates $M_S(M_S+1)+\|S_+\Psi\|^2$ using the
  complete intermediate spin sector, including determinants outside
  the variational space.
* `transition(solution,lower,upper)` computes the active transition
  density, electronic dipole in e bohr, excitation energy and length-gauge
  oscillator strength. Scalar nuclear and core terms vanish between
  orthogonal states. Arbitrary state phases affect dipole signs. Only
  a sum over degenerate roots has basis-independent intensity.

## Selected determinants

`selected(options,seeds)` targets the lowest state reachable from the
initial determinants. An empty seed list starts from `reference()`.
The selection follows the perturbative idea of
[Huron, Malrieu and Rancurel](https://doi.org/10.1063/1.1679199).
At each iteration the solver diagonalizes the current subspace,
accumulates all contributions to each external coupling
$v_a=\sum_I H_{aI}c_I$ and computes

$$
r=\sqrt{\sum_a |v_a|^2},\qquad
E^{(2)}=\sum_a \frac{|v_a|^2}{E-H_{aa}} .
$$

It promotes the largest absolute individual energy contributions.
A coupled determinant with $H_{aa}-E$ at or below `denominator_floor`
is treated as an intruder. Such determinants take priority in decreasing
coupling magnitude, and the optional `correction` is absent for that
iteration. The correction is never silently added to the variational
energy. It has no variational upper-bound guarantee.

`history` records each energy, external residual, number of coupled
external determinants and intruders, and correction. The variational
energy cannot increase as the subspace grows. `converged` means that
the final residual is at most `residual_tolerance`. An exact eigenstate
in a disconnected symmetry sector also has zero residual. Include
appropriate seeds or compare sectors before drawing a ground-state
conclusion. A determinant budget reached with a larger residual leaves
`converged` false. Selection can break spin symmetry and depends on
orbital choice.

## Cost and checks

The shared transform costs $O(n^5)$ operations with $O(n^4)$ storage,
defaulting to at most 40 input spatial orbitals. Bit strings allow at
most 32 active orbitals. Variational diagonalization is dense, quadratic
in determinants for storage and cubic for work. Complete and projected
calculations default to a 512-determinant limit checked before allocation.
Selection defaults to 128 variational determinants, batches of eight,
a $10^{-8}$ hartree residual target and a 250,000-key external map.
Exceeding the external budget raises an exception. No inactive-orbital
correlation, relativistic effects or orbital optimization enter CASCI.

`tests/check_multireference.cpp` builds an independent second-quantized
Hamiltonian by applying every creation and annihilation operator. On a
four-hydrogen system it verifies the Slater–Condon eigenvectors, the
external norm and the first perturbative correction. A finite-difference
energy derivative checks the density. Full CI is invariant under an
occupied–virtual rotation and a permutation of active coordinates.
Additional tests cover the singlet solver in `electronic`, negative spin
projection, a quartet, frozen cores, intruders and selection from a
63,504-determinant sector with only 16 variational determinants.

The optional generator `python tests/fixtures/reference.py` uses the
[PySCF CASCI solver](https://pyscf.org/_modules/pyscf/mcscf/casci.html)
with PySCF 2.15.1. Both generator and test honor `SCIENCE_CACHE`, defaulting
to `data/cache`. Only the generator writes `multireference/reference.txt`.
An absent file skips this comparison. A malformed cache fails the test.
Seven STO-3G calculations cover equilibrium and stretched H₂, two spin
projections of H₄, LiH with a frozen core, water CAS(4,4) and an H₃
doublet. Across 23 roots, maximum differences were below
$2\times10^{-11}$ hartree for total energies and $2\times10^{-11}$
for natural occupations, spin squared and transition strengths.

## Method landscape

* CASCI describes every occupation pattern of a chosen orbital subset.
  [CASSCF](https://pyscf.org/pyscf_api_docs/pyscf.mcscf.html) also
  optimizes the orbitals. Dynamical correlation outside the chosen
  space is a separate challenge. The [electronic response module](../response/response.md)
  gives a lower-cost singles treatment for stable closed-shell references.
* [Heat-bath CI](https://doi.org/10.1021/acs.jctc.6b00407) screens
  determinant connections to reduce selection cost. [Density matrix
  renormalization](https://doi.org/10.1063/1.478295) compresses the
  wavefunction using a different representation sensitive to orbital
  ordering and entanglement.
* A [2026 neural selection preprint](https://arxiv.org/abs/2606.26760)
  learns which determinants to sample. A [2026 quantum-selected CI
  study](https://arxiv.org/abs/2605.23697) examines sampling bias and
  configuration recovery. `project` can evaluate supplied determinant
  lists, while the built-in selection uses deterministic Hamiltonian
  couplings and no trained model or quantum device.
