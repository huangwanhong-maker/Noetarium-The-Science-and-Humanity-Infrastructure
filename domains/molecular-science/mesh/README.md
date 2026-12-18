# Smooth particle mesh Ewald

Use `molecular_science::mesh` for neutral, fixed point charges in a three-dimensional orthorhombic periodic cell with conducting boundaries. `ParticleMesh` combines the existing [mechanics force field](../mechanics/README.md) with a reciprocal-space grid and the Calx real multidimensional FFT. It returns total potential energy in kJ/mol, Cartesian forces in kJ/(mol nm), and the scalar configurational virial in kJ/mol.

```cpp
#include <molecular_science/mesh/particle_mesh.hpp>
#include <iostream>

int main() {
  using namespace molecular_science;
  mechanics::Parameters p;
  p.particles = {{.5, .30, .4}, {-.5, .34, .7}}; // charge in e, sigma in nm, epsilon in kJ/mol
  mechanics::Nonbonded o;
  o.box = geometry::Box{{2.4, 2.4, 2.4}};
  o.cutoff = 1.0;
  o.switch_distance = .8;
  mesh::ParticleMesh field(p, o, {4.0, {32, 32, 32}, 8, false});
  geometry::Positions x{{0,0,0}, {.42,.08,.12}};
  const auto state = field(x);
  std::cout << state.energy << ' ' << state.forces[0].x << ' ' << state.virial << '\n';
}
```

`Grid{alpha, dimensions, order, interlace}` specifies the Ewald split in inverse nm, the three point counts (default 32³), cardinal B-spline order (4 through 10, default 6), and optional averaging of two meshes (default off). Each axis must fit the stencil, and the last axis must be even. The box and a positive cutoff of at most half its shortest side are required. Leave `o.ewald` empty or give it the same alpha as the mesh. Its direct-sum mode limits apply only to `mechanics::ForceField`.

`field.detailed(x)` also exposes the individual energy terms. `field.neighbour_builds()` counts reconstructions of the cached Verlet list. Reuse one instance per trajectory and construct a new field when changing the box. Real space uses the same bonded potentials, quintic LJ switch, bond-path exclusions, 1–4 scaling and explicit pair overrides as direct Ewald. In particular an exception of Coulomb scale s contributes `C q_i q_j [s − erf(αr)] / r` even outside the ordinary cutoff. This subtracts the reciprocal contribution of the primary pair before applying the desired scaling. The analytic self correction is `−C α Σ q_i² / √π`. LJ dispersion is truncated or switched in real space.

## Method and choices

[Darden, York and Pedersen](https://doi.org/10.1063/1.464397) accelerated reciprocal-space convolution using a grid and FFTs. This implementation follows the [smooth PME approach of Essmann et al.](https://doi.org/10.1063/1.470117) with a Gaussian split, tensor-product cardinal splines and analytic differentiation. At order p each charged particle touches p³ sites. For M total grid points the reciprocal work is O(N p³ + M log M), with O(M + N p) auxiliary storage.

1. Spread the charges with weights W to get grid charges ρ and compute their unnormalized forward transform Q. For each direction let B be the discrete Fourier response of the spline sampled at integer knots, with its common phase removed. Odd orders use a half-grid origin convention. Their response vanishes on even-length axes at Nyquist frequency, so those planes are omitted.
2. For each nonzero wavevector k with components 2πn/L use `G = (2π C / V) exp(−|k|² / (4α²)) / (|k|² Bx² By² Bz²)`. The zero mode vanishes. The energy sums `G |Q|²` over the full spectrum. In the stored half spectrum, interior z planes count twice.
3. The derivative with respect to ρ is `φ = 2 M IFFT(G Q)`. The normalized inverse real transform already restores conjugate modes. Forces are `−q_i Σ φ ∇ᵢ W`, using the analytic derivatives of the very same assignment weights. For an isotropic dilation at fixed fractional positions, α, cutoff and grid counts, the scalar virial `−dU/d ln L` multiplies each reciprocal mode energy by `1 − |k|² / (2α²)`. The self term is independent of L.
4. With `interlace = true`, average the reciprocal energy, force and virial on the original grid and one displaced by half a mesh spacing along **all three** axes together. This [staggered-mesh technique](https://pmc.ncbi.nlm.nih.gov/articles/PMC2822383/) cancels some aliases at roughly double the reciprocal cost.

Finite-grid energy varies slightly under a continuous common translation. Its exact gradient may therefore have a residual net force. Subtracting that force would change the gradient. [Deserno and Holm](https://arxiv.org/abs/cond-mat/9807099) compare assignment, differentiation and influence-function choices including P3M. For improved precision, refine the grid, increase p or try interlacing. Test the cutoff and α together since grid refinement alone leaves the real-space truncation error. The hard truncation of erfc can produce a small discontinuity at cutoff. The implementation does not provide automatic tolerance selection, a stress tensor, charge neutralization by a background, slab corrections, polarization or mesh dispersion.

Further options in the literature include [optimized interpolation bases](https://arxiv.org/abs/1706.08741) tuned to a charge distribution. A [2026 preprint by Jiang, Liang and Lu](https://arxiv.org/abs/2611.23737) studies cutoff-smooth splits and new spreading kernels. Its charge and dipole conservation criterion for analytic force convergence motivates explicit moment and derivative checks here. The code keeps the classic B-splines and Gaussian split.

## Independent checks

[check_mesh.cpp](tests/check_mesh.cpp) uses an asymmetric bonded six-site system and two flexible TIP3P waters. A [fixture generator](tests/fixtures/make_reference.py) calls [OpenMM Reference PME](https://docs.openmm.org/latest/userguide/theory/02_standard_forces.html) on both systems. To regenerate, run it with Python and `openmm==8.6.1`. Tests use the checked-in results and require no Python. The split is 5.2 nm⁻¹, box 2.2 × 2.4 × 2.6 nm, cutoff 0.95 nm and LJ switch onset 0.73 nm.

- On a 64³ order-five mesh, agreement with OpenMM PME in one GCC build was within 3 × 10⁻¹² in energy and maximum force-vector norm. The virial agreed to 8 × 10⁻⁹ with a fourth-order numerical derivative of **OpenMM** energies under cell dilation. These measure implementation agreement at identical discretization.
- Against independent [OpenMM direct Ewald](../mechanics/tests/fixtures/openmm.hpp) the order-ten 64³ mesh gave maximum force-vector errors of 3.36 × 10⁻⁷ and 1.50 × 10⁻⁶ kJ/(mol nm) on the chain and waters respectively. At order six the water errors against the local direct sum were 23.39, 0.142 and 0.00357 as each dimension increased from 16 to 32 to 64. On the 32³ grid interlacing reduced the water net force from 0.202 to 0.00462 kJ/(mol nm) for this configuration.
- Fourth-order energy differences on coarse 16 × 16 × 32 and interlaced 19 × 20 × 22 meshes check all Cartesian components and cell dilation. Additional checks cover periodic remapping, exceptions beyond cutoff, charge neutrality, invalid grids and overflow.

## Timing experiment

Build [benchmark.cpp](benchmark.cpp) with C++20, optimization and the same libraries as `check_mesh`. It prints CSV measuring complete energy, force and virial evaluations. A sample run with GCC 14.2, `-O3 -DNDEBUG`, one Intel i7-11370H CPU thread, gave the following medians in milliseconds. Force errors are RMS vector differences in kJ/(mol nm) from a larger direct sum with index limits ±15.

| Sites | Direct ±10 | Mesh 32³ order 8 | Direct RMS | Mesh RMS |
|---:|---:|---:|---:|---:|
| 4 | 0.61 | 0.80 | 0.000034 | 0.000477 |
| 8 | 1.19 | 0.86 | 0.000032 | 0.000446 |
| 64 | 8.99 | 1.17 | 0.000113 | 0.000449 |
| 512 | 73.94 | 5.35 | 0.000458 | 0.000735 |

Each sample uses five warmed evaluations of the same coordinates, excluding construction and neighbour rebuilds. Alternating ±0.5 e charges occupy a jittered lattice in a fixed 2.4 nm cube with α = 4 nm⁻¹, cutoff 1 nm and no LJ interactions. The first faster mesh sample here was at eight sites. The two solvers have different achieved errors and density varies with site count. Machine, accuracy, box, charge distribution and rebuild frequency all affect the crossover. Timing is excluded from pass/fail checks.
