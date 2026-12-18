# A trainable conservative potential

[The C++20 header](include/molecular_science/learned/potential.hpp) fits a
linear combination of invariant energy features to energies and atomic
forces. Forces are exact negative gradients of the fitted energy. The
result can be used with the domain's geometry and dynamics routines.
This implementation is intended for small, isolated systems.

## Fit and use

A `Frame` contains integer species identifiers, positions in nm, an
optional energy in kJ/mol and forces in kJ/(mol nm). Supply an empty
force vector for an energy-only frame or `std::nullopt` for a force-only
frame. Use the same reference for all energy labels. Each frame can have
a different atom count.

```cpp
#include <molecular_science/learned/potential.hpp>

namespace ml = molecular_science::learned;

ml::Evaluation predict_water(std::span<const ml::Frame> training,
                             std::span<const ml::Vec3> positions) {
  ml::Basis basis{.24, {1,8}, {}, {}};
  for (double r : {.05,.065,.08,.095,.11,.125,.14}) basis.pairs.push_back({1,8,r,.020});
  for (double r : {.11,.14,.17,.20}) basis.pairs.push_back({1,1,r,.03});
  for (double r : {.07,.095,.12})
    for (int l = 0; l <= 4; ++l) basis.angles.push_back({8,1,1,r,.05,l});
  const auto model = ml::fit(basis, training, {1, 150, 1e-10});
  const auto water = model.bind({8,1,1});
  return water(positions);  // O,H,H
}
```

The bound callable owns the species and model. For varying compositions
use `model(species, positions)` directly. Save the ordered `basis()` and
`weights()` together to construct a `Potential` later.

## Features and training

The design follows the symmetry requirements of
[atom-centred descriptors](https://doi.org/10.1063/1.3553717).
Define a Gaussian centred at μ with width s and a cosine cutoff R.

    g(r) = exp[−(r−μ)²/(2s²)] [1 + cos(πr/R)] / 2     for r < R
         = 0                                           otherwise.

The ordered columns are species counts, pair sums and centred triplet sums.

* A pair channel `{a,b,peak,width}` sums g over all matching unordered pairs.
* A triplet channel `{centre,a,b,peak,width,degree}` sums
  g(rᵢⱼ) g(rᵢₖ) Pₗ(cos θⱼᵢₖ) over matching centres i and unordered
  neighbours j,k. Both arms share μ and s. The code differentiates the
  Legendre recurrence directly, including for collinear arms.

These features preserve energy under translations, rotations, reflections
and exchange of equivalent sites. The force vectors rotate with the input.
The cosine cutoff gives continuous energy and force at R. Zero pair
distances are rejected. All channels are local, and the additive form
allows separate distant molecules to contribute independently.

`fit` minimizes

    Σ (ΔE / energy_scale)² + Σ (ΔF / force_scale)² + ridge × ‖weights‖².

Every supplied scalar label contributes one residual. Energy and force
scales set their relative weights. Large systems supply more force rows
per structure. The positive ridge penalty acts on all coefficients,
including species offsets. Calx pivoted QR solves the augmented design
with a scaled identity appended. A forces-only dataset cannot establish
an absolute energy zero. At fixed composition, the individual element
offsets cannot be inferred separately. For broader discussions see
[training-set design](https://arxiv.org/abs/2207.11828) and
[regularization of linear potentials](https://arxiv.org/abs/2601.15072).

## Held-out water calculations

[The generator](tests/fixtures/water.py) uses PySCF 2.15.1 restricted
Hartree–Fock with a 6-31G* basis and [analytic nuclear
gradients](https://pyscf.org/pyscf_api_docs/pyscf.grad.html).
[The frozen labels](tests/fixtures/water.txt) use the energy of the geometry
with both O–H lengths 0.096 nm and angle 105° as zero. The molecular
plane is xy. Out-of-plane force components are zero by symmetry.

[The check](tests/check_learned.cpp) fits 64 geometries with the 28-column
basis above. Independently seeded training and test draws have O–H lengths
from 0.088 to 0.104 nm and angles from 93° to 117°. A separate set extends
one O–H distance from 0.114 to 0.132 nm. Only the training set enters the
fit. The force statistic averages over all nine Cartesian components per
geometry, including the three zero components.

| Model and evaluation set | Frames | Energy RMSE (kJ/mol) | Force component RMSE (kJ/mol/nm) |
|---|---:|---:|---:|
| Pair features and offsets, held out | 24 | 2.86 | 395 |
| Pairs, angles and offsets, held out | 24 | 0.0270 | 6.76 |
| Pairs, angles and offsets, stretched | 10 | 30.94 | 2081 |

Tests also exercise a closed-form pair, independent numerical gradients,
the dilation virial, permutation, rigid motion, total force and torque.
The comparison measures interpolation of one electronic-structure method
for one isolated molecule. It cannot establish accuracy against experiment,
accuracy on other compositions, or stability in a long trajectory.

## Committee disagreement and limitations

`bootstrap(basis, training, options, members, seed)` samples entire frames
with replacement and fits one model per sample. Call the resulting
committee with species and positions to get the mean evaluation and
sample standard deviations of energy, each force component and virial.
Averaging the potentials preserves the gradient relationship.
In the seeded eight-member test, mean energy disagreement grew from
0.0093 kJ/mol on the held-out geometries to 26.5 kJ/mol on stretched ones.

Disagreement is a diagnostic. Members share the same representation and
can agree on a large error, particularly outside the cutoff or when a
chemical environment has no training examples. These standard deviations
are uncalibrated. Compare [committee-based sampling](https://arxiv.org/abs/2006.01541)
and [limitations of uncertainty estimates](https://arxiv.org/abs/2605.00640).
The model lacks a short-range repulsive prior, long-range electrostatics,
explicit charge or spin states and periodic images. The dense fit and
direct neighbour enumeration target small datasets.
