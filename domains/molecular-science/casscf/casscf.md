# Active-space densities, orbital correlations and CASSCF

`<molecular_science/casscf/reduced.hpp>` computes particle and orbital
reduced density matrices (RDMs) from a [determinant CI state](../multireference/multireference.md).
`<molecular_science/casscf/orbitals.hpp>` additionally optimizes the orbital
frame by complete active-space self-consistent field (CASSCF). Link
`molecular_science::casscf`. Energies are in hartree. Orbitals are real
spatial functions in a fixed nuclear geometry.

## A two-electron active space in four-hydrogen STO-3G

```cpp
#include <molecular_science/casscf/orbitals.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace molecular_science;
  const auto mol = electronic::sto3g({{1,{}},{1,{1.41,.12,.18}},
                                    {1,{3.07,.65,-.03}},{1,{4.57,-.13,.22}}});
  const auto start = electronic::rhf(mol).coefficients;
  const electronic::OrbitalBasis mo(mol,start);
  const auto space = multireference::contiguous(mo,1,2);
  const casscf::Optimizer solver(mol,space);
  const auto run = solver.optimize(start);
  const auto& ci = run.optimized.ci;
  const auto particles = casscf::density_matrices(space,ci);
  const auto info = casscf::entanglement(space,ci);
  std::cout << std::setprecision(11) << run.history.front().energy << ' '
            << run.optimized.energy << ' ' << particles.one(0,0) << ' '
            << info.mutual(0,1) << '\n';
}
```

The first orbital remains doubly occupied, two orbitals contain two
active electrons and the final orbital is empty. Their shapes can all
change. Starting from canonical RHF orbitals, the fixed-orbital CASCI
energy of −2.1512561201 falls to approximately −2.1606590013. The last
two values describe the optimized active orbitals. Such orbital-resolved
quantities depend on rotations inside the active space even when the
energy is invariant.

## Particle reductions

`density_matrices(space,solution,root)` reads only the determinant labels
and normalized coefficients of a single state. It works for complete
and selected spaces. The default `root` is zero. Indices follow the
order of `space.active`. The spin-summed convention is

$$
\gamma_{pq}=\sum_\sigma\langle a^\dagger_{p\sigma}a_{q\sigma}\rangle,
\quad
\Gamma_{pqrs}=\sum_{\sigma\tau}
\langle a^\dagger_{p\sigma}a^\dagger_{r\tau}a_{s\tau}a_{q\sigma}\rangle .
$$

`one(p,q)` and `gamma(p,q,r,s)` expose these elements. `two` stores the
four indices with $s$ varying fastest. For $N$ active electrons,
$\mathrm{tr}\,\gamma=N$ and
$\sum_r\Gamma_{pqrr}=(N-1)\gamma_{pq}$.
The two-body energy is $\tfrac12\sum_{pqrs}(pq|rs)\Gamma_{pqrs}$ in
chemists' notation. Applying the fermion operators to every determinant
also retains off-diagonal coherence. A determinant outside the supplied
state has zero coefficient.

## Orbital reductions

`orbital_density(space,solution,{i,j},root)` instead traces out every
other orbital. The result has trace one. Each retained spatial orbital
contributes four states, empty, alpha, beta and doubly occupied. Matrix
rows and columns use bit order $i_\alpha,i_\beta,j_\alpha,j_\beta$
with $i_\alpha$ the low bit. For a single orbital, use `{i}`.
The trace first moves these modes to the front, including the fermionic
sign of each occupied-mode crossing, then sums amplitude outer products
over identical environments. Two orbital modes can depend on more
information than the two-particle RDM supplies.

`entanglement` returns single-orbital entropy, joint entropy and mutual
information in nats,

$$
S_i=-\mathrm{tr}(\rho_i\log\rho_i),\qquad
I_{ij}=S_i+S_j-S_{ij}\quad (i\ne j).
$$

The `pair` diagonal contains $S_i$ and the `mutual` diagonal is zero.
This is the full mutual information. Compare conventions before using
literature thresholds, which sometimes include a factor of one half.
It measures both classical and quantum correlations. It depends on the
chosen modes and on the pure state being analyzed. Number or parity
superselection can restrict accessible entanglement. See
[orbital entanglement in quantum chemistry](https://doi.org/10.1002/qua.24832)
and [fermionic superselection](https://arxiv.org/abs/2303.04559).

## Optimizing the orbitals

`Optimizer(mol,space,options)` uses the same `Space` convention as CASCI.
`rotate(C,step)` applies the orthogonal Cayley transform
$C(I-K/2)^{-1}(I+K/2)$ to the AO coefficient columns. For each
`Rotation{i,j}` set $K_{ji}=s$ and $K_{ij}=-s$. Rotations inside the
inactive, active or empty subspaces are redundant for complete CI.
`rotations()` lists the remaining parameters.

`evaluate(C)` solves complete CI in the current frame and returns the
energy, analytic gradient and CI states. With `Options.weights={1}`
the objective is the lowest eigenvalue at the selected spin projection.
Positive, nonincreasing weights on the lowest roots give a state average,
normalized internally. For example, `.weights={1,1}` gives equal weights
to the two lowest states in that projection. They can have different
total spin. Inspect each `spin_squared`. States follow energy order.
There is no overlap tracking through crossings, and a gradient can become
ill-defined at a degeneracy between unequally weighted states.

The CI amplitudes are stationary, so the first derivative only requires
the state-weighted RDMs. Restore the inactive closed shells by writing
the full one-body density as $\gamma=D+A$, where $D$ has entries two
on the inactive diagonal and $A$ embeds the active one-body density.
The full two-body density adds
$P_{pqrs}-P_{psrq}/2$ to the embedded active tensor, with
$P_{pqrs}=D_{pq}\gamma_{rs}+A_{pq}D_{rs}$. The code checks the contracted
energy against CI and forms

$$
G_{tp}=2\sum_q h_{tq}\gamma_{pq}
       +2\sum_{qrs}(tq|rs)\Gamma_{pqrs},\qquad
g_{ij}=G_{ji}-G_{ij}.
$$

`optimize(C)` estimates the relaxed orbital Hessian by central differences
of these gradients, solving a new CI problem at each displaced frame.
Symmetrization removes the antisymmetric frame contribution. The
quadratic model is minimized in a trust region in the Hessian eigenbasis.
The solver adjusts a diagonal shift by bisection. At stationary points
with negative curvature it can move along the softest eigenvector,
including the case of zero gradient. Trial steps are checked against the
actual energy reduction. Near roundoff the solver also accepts a large
gradient reduction when the energy change is numerically unresolved.

| Control | Default |
|---|---|
| `max_determinants` | 512 per complete CI |
| `max_iterations` | 30 accepted orbital updates |
| `gradient_tolerance` | $10^{-7}$ for the Euclidean orbital gradient norm |
| `curvature_tolerance` | $10^{-5}$ for the allowed magnitude of negative curvature |
| `difference_step` | $2\times10^{-4}$ per local rotation parameter |
| `initial_radius` and `maximum_radius` | 0.2 and 0.6 |

Convergence requires both the gradient and curvature criteria. The
history records all accepted frames including the initial one. The
evaluation count also includes differences and rejected trials. Failures
raise exceptions. Local stability does not guarantee the global minimum.
Try other starting orbitals and compare optimized sectors, especially for
symmetry-restricted or nearly degenerate states.

## Checks and scope

`tests/check_casscf.cpp` exercises an explicit two-determinant phase
change under mode reordering, maximally mixed and product orbitals,
Schmidt complement identities, particle traces, Hermiticity and
RDM reconstruction of complete and selected CI energies. Independent
fourth-order differences of total energies agree with the analytic
orbital gradients to within $4\times10^{-10}$ hartree per parameter
in the tested examples. A doubly occupied antibonding H₂ determinant
is stationary but unstable. The test verifies escape to the lower
restricted solution. A full active space has no orbital steps.

The optional generator `python tests/fixtures/reference.py` uses
[PySCF CASSCF](https://pyscf.org/pyscf_api_docs/pyscf.mcscf.html)
and direct FCI in PySCF 2.15.1. The default local output is
`data/cache/casscf/reference.txt`. Set `SCIENCE_CACHE` to change the
cache root for generation and tests. The comparison skips an absent file
and fails on malformed data. The four single-state cases are H₂ in
6-31G, distorted H₄ and LiH in STO-3G with CAS(2,2), and distorted
water in STO-3G with CAS(4,4). Two equal-weight calculations average
the lowest singlet and triplet for H₂ and H₄. PySCF uses a seeded
starting orbital rotation for ground-state H₄ because its canonical
start stalled. No reference output is used to initialize the C++ solver.

The largest observed differences were $2.3\times10^{-12}$ hartree for
weighted energies, $2.4\times10^{-9}$ hartree for individual roots and
$2.9\times10^{-7}$ for optimized natural occupations. Separately, in a
common symmetric Löwdin frame for H₄, all 272 particle RDM entries agree
within $3\times10^{-14}$. Independent basis permutations and singular
value decompositions agree on all ten single and pair entropies within
$5\times10^{-14}$ nats. These comparisons assess the implementation
within the chosen active spaces and bases.

Each Hessian requires twice the number of rotation parameters in
additional complete CI and integral transformations. This is a small
reference solver. The transform defaults to 40 input orbitals, and
determinant masks hold at most 32 active spatial orbitals. Complete CI
grows combinatorially. Dynamic correlation outside the active space,
spin–orbit coupling, nuclear forces and excited-state tracking are
outside the implementation.

## Broader methods

[Second-order CASSCF](https://www.sciencedirect.com/science/article/pii/S0009261417302166)
and [combined first- and second-order MCSCF](https://doi.org/10.1063/1.5142241)
use orbital and CI updates designed for much larger calculations.
[Entanglement-guided active-space selection](https://reiher.ethz.ch/software/autoCAS.html)
uses information from larger preliminary wavefunctions to choose an
orbital subset. An omitted orbital cannot be assessed for correlation
from the active density alone. A [2026 preprint on orthogonally
constrained CASSCF](https://arxiv.org/abs/2601.19699) treats separate
orbital frames for orthogonal states. Another [2026 preprint on
relativistic orbital optimization](https://arxiv.org/abs/2603.03013)
uses perturbative super-CI with two-component spinors.
