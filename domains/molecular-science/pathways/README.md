# Minimum-energy paths and first-order saddles

[`neb.hpp`](include/molecular_science/pathways/neb.hpp) relaxes a sequence
of Cartesian configurations with the nudged elastic band (NEB) method.
Each configuration is an image. The two endpoints stay fixed. By default,
one climbing image seeks the highest saddle on the current path. The
separate `verify_saddle` function tests the physical force and curvature
at a candidate.

## Usage

```cpp
#include <molecular_science/pathways/neb.hpp>

namespace paths = molecular_science::pathways;
namespace geo = molecular_science::geometry;

template<class Potential>
double barrier(Potential&& potential, const geo::Positions& start,
               const geo::Positions& end, std::span<const double> masses) {
  auto images = paths::interpolate(start, end, 15);
  auto band = paths::neb(potential, std::move(images));
  if (!band.converged() || !band.climbing)
    throw std::runtime_error("unresolved climbing image");
  const auto test = paths::verify_saddle(potential, band.images[*band.climbing], masses);
  if (!test.verified) throw std::runtime_error("unverified saddle");
  return band.forward_barrier();
}
```

Supply a potential returning [`geometry::Evaluation`](../geometry/include/molecular_science/geometry/geometry.hpp)
with energy in kJ/mol and forces in kJ/(mol nm). The same potential must apply
to every image. The initial and final structures must contain the same atoms
in the same order, in nm. For an isolated system, first minimize both endpoints
and align their rigid frames. Linear interpolation includes both endpoints
in the image count. A custom `Path` can avoid overlaps or supply a different
initial route. Use unwrapped coordinates throughout.

## Relaxation

The [improved tangent](https://henkelmanlab.org/pubs/henkelman00_9978.pdf)
uses the segment towards the higher-energy neighbour on a monotone slope.
At an extremum, it blends the adjacent segments, assigning the larger
absolute energy difference to the segment toward the higher neighbour.
Equal neighbouring energies give a centred tangent. Normalize the resulting
vector τ in the full 3N-dimensional Cartesian space.

Let F be the physical force, k the spring constant and d₊, d₋ the distances
from the current image to its neighbours. The ordinary and
[climbing-image](https://henkelmanlab.org/pubs/henkelman00_9901.pdf) forces are

    F_NEB = F − (F·τ)τ + k(d₊ − d₋)τ
    F_CI  = F − 2(F·τ)τ.

The highest internal image above both endpoints begins climbing after
`climb_after` steps or as soon as ordinary NEB converges. A change of
climbing image resets the velocities. Set `climb = false` for ordinary
NEB. The projected forces need not derive from one scalar energy.
A [FIRE relaxation](https://doi.org/10.1103/PhysRevLett.97.170201)
mixes fictitious velocities towards the band force, shrinks the step on
nonpositive power and caps the largest atom displacement. All fictitious
masses are one. These updates have no physical time interpretation.

Convergence uses the maximum atom norm of the projected forces over
interior images. `Band` includes all energies, cumulative path distances,
per-image residuals, the highest sampled index, and the climbing index
when active. Endpoints have zero residual by construction. Both barriers
subtract the corresponding endpoint energy from the largest sampled energy.
Always inspect `stop` before using them. The solver returns the last
evaluated band on `iteration_limit`, `stalled` or `no_interior_peak`.
Malformed potentials, coincident neighbours and undefined tangents throw.

## Saddle verification

`verify_saddle` calls [the vibrational analysis](../geometry/include/molecular_science/geometry/stationary.hpp)
at two central-difference steps, h and h/2. Specify positive masses in daltons.
It tests the unmodified physical force, Hessian symmetry, frequency stability,
exactly one negative mode and absence of unresolved near-zero internal modes.
`SaddleOptions` sets these thresholds. The negative signed wavenumber denotes
an imaginary frequency. The first displacement in `spectrum.modes` gives
the unstable direction for a verified saddle. Minimize after displacing in
both directions to check which basins the saddle connects.

The default removes rigid translations and rotations of an isolated molecule.
Disable `remove_rigid` for an external field or the one-particle test below.
The verification is local. It cannot establish the globally lowest barrier.
Check several image counts, initial paths and finite-difference scales.
Separate a path with multiple intermediates into individual elementary
segments when each saddle matters. This model omits periodic path unwrapping,
constraints, solvent sampling, entropy, tunnelling and kinetic prefactors.

## Benchmarks

[The test](tests/check_pathways.cpp) uses the
[Müller–Brown surface](https://doi.org/10.1007/BF00547608) in reduced
units with a positive quadratic z term. A separate [mpmath calculation](tests/fixtures/muller_brown.py)
locates all five stationary points and differentiates the scalar potential
at 45-digit precision. Starting from straight segments between adjacent
minima, the C++ test finds both saddles and checks the negative curvature
and the minima reached by displacements along the unstable mode.

| Segment | Images | Saddle (x, y) | Forward barrier | Reverse barrier |
|---|---:|---|---:|---:|
| Left minimum to intermediate | 11 and 21 | (−0.82200156, 0.62431280) | 106.03467370 | 40.10297462 |
| Intermediate to right minimum | 13 | (0.21248658, 0.29298833) | 8.51887802 | 35.91778400 |

An independent two-site radial double well has minima at 0.10 and 0.20 nm
and a 6 kJ/mol barrier. With eight equally spaced images the ordinary band
has vanishing projected forces yet underestimates the barrier. Climbing
finds the stationary separation of 0.15 nm. Verification removes five
rigid modes and finds one unstable stretch. Further tests cover tangent
weights, early stopping, a monotone path, a second-order saddle, flat
modes and an asymmetric force Jacobian.
