# Classical molecular mechanics

[`ForceField`](include/molecular_science/mechanics/force_field.hpp) evaluates
energy, analytic forces and the scalar configurational virial of a fixed
topology. Distances are in nm, energies in kJ/mol, charges in elementary
charges and angles in radians. A call takes a span of positions in particle
order and returns the [geometry](../geometry/include/molecular_science/geometry/geometry.hpp)
`Evaluation`. Pass the same callable to a minimizer or integrator. To retain
the term breakdown, use `field.detailed(x)` and read `state` and `terms`.

## Two water molecules

```cpp
#include <molecular_science/mechanics/water.hpp>

namespace mm = molecular_science::mechanics;
namespace geo = molecular_science::geometry;

geo::Evaluation water_dimer() {
  const geo::Positions x{{.10,.80,.60}, {.196,.80,.60}, {.077,.893,.60},
                         {-.18,.78,.61}, {-.084,.782,.618}, {-.204,.866,.651}};
  mm::Nonbonded o;
  o.box = geo::Box{{2.2, 2.4, 2.6}};
  o.cutoff = .95;
  o.switch_distance = .73;
  o.ewald = mm::Ewald{5.2, {18, 19, 20}};
  const mm::ForceField field(mm::flexible_tip3p(2), o);
  return field(x);
}
```

The distorted dimer has energy −9.31984407 kJ/mol with these periodic
settings and −9.08647636 kJ/mol in isolation. Both include internal strain.
Use [`flexible_tip3p`](include/molecular_science/mechanics/water.hpp)
for O,H,H triplets with the charges, oxygen dispersion and flexible
restraints of [OpenMM's tip3p.xml](https://github.com/openmm/openmm/blob/master/wrappers/python/openmm/app/data/tip3p.xml).
Rigid TIP3P would require constraints. The original water models are
described by [Jorgensen et al.](https://doi.org/10.1063/1.445869).

## Parameters and conventions

For a custom molecule populate `Parameters` explicitly. Indices start at
zero. The energy conventions follow [OpenMM standard forces](https://docs.openmm.org/latest/userguide/theory/02_standard_forces.html).

| Array and record order | Energy or use |
|---|---|
| `particles {charge, sigma, epsilon}` | Pair σ is the arithmetic mean. Pair ε is the geometric mean. Zero ε disables the Lennard-Jones term on this site. |
| `bonds {i,j,length,stiffness}` | ½ K (r − r₀)². A zero stiffness still declares the bond for exclusions. |
| `angles {i,j,k,radians,stiffness}` | ½ K (θ − θ₀)² with centre j |
| `torsions {i,j,k,l,periodicity,phase,amplitude}` | A [1 + cos(nφ − δ)]. φ is the signed rotation from the i arm to the l arm about j → k, zero for cis. Multiple terms may share four sites. |
| `exceptions {i,j,coulomb,lj}` | Explicit multipliers supersede the bond graph for that pair. |

By default the shortest bond path excludes 1–2 and 1–3 pairs. Three-bond
paths use `coulomb14` and `lj14`, both initially one. For example, set
them to 1/1.2 and 0.5 for the [asymmetric chain test](tests/check_mechanics.cpp).
Set `auto_exclusions = false` to supply all exceptions explicitly.
Exceptions, including 1–4 pairs, are evaluated at minimum-image distance
without the regular cutoff or switch. Bonded arms must fit unambiguously
within the cell. Zero-length active bonds and undefined torsion planes
are errors. This evaluator does no atom typing or parameter assignment.

Ordinary pairs contribute 4ε[(σ/r)¹² − (σ/r)⁶] and C qᵢqⱼ/r, with
C = 138.935457644382 kJ nm/(mol e²). An isolated system uses all pairs
by default. Positive `cutoff` truncates regular pairs. A positive
`switch_distance` below the cutoff tapers the Lennard-Jones term with
1 − 10z³ + 15z⁴ − 6z⁵ over the interval, including the derivative of
this factor in the forces. There is no dispersion tail correction.
Plain cutoff Coulomb and unswitched Lennard-Jones energies can jump at
the cutoff. Use Ewald for periodic charges and resolve the switching
interval for dynamics.

## Periodic interactions and pressure

A fixed orthorhombic box requires a cutoff no larger than half the
shortest side. The [Verlet list](include/molecular_science/mechanics/verlet.hpp)
uses sparse periodic bins to find candidate pairs within cutoff + skin.
Rebuild when any minimum-image displacement from its reference reaches
half the skin. This bounds the motion of an omitted pair until the next
rebuild. Every evaluation checks the inner cutoff again. Setting the skin
to zero requests a rebuild at each call. Each instance owns its cache,
so concurrent evaluations need separate instances. See
[Verlet (1967)](https://doi.org/10.1103/PhysRev.159.98).

[`Ewald`](include/molecular_science/mechanics/ewald.hpp) implements the
[real and reciprocal split](https://doi.org/10.1002/andp.19213690304) for
a neutral cell with conducting boundary conditions. The real-space factor
is erfc(αr)/r. For an exception with scale s, use [s − erf(αr)]/r to
remove the reciprocal complement of that primary pair. With k = 2π n/L
componentwise, the reciprocal term is

    U_rec = (2π C/V) Σ_{k≠0} exp(−k²/(4α²)) |Σᵢ qᵢ exp(i k·rᵢ)|² / k².

The self term is −Cα Σᵢ qᵢ²/√π. Forces differentiate the same finite sum.
Each wave contributes its energy times 1 − k²/(2α²) to the virial W.
Here W = −dU/d ln L for uniform scaling of coordinates and box at fixed
α, mode bounds and cutoff. The pressure estimator is (2K + W)/(3V) for
kinetic energy K before any constraint contribution. Angles and torsions
contribute zero to W.

Mode counts bound |n| inclusively on each axis. Refine each count and
repeat with changed α to check convergence of both parts. Direct reciprocal
summation costs O(number of particles × number of waves) and suits
reference calculations on small cells. This implementation omits a mesh
solver, charged backgrounds, slab corrections and polarizability.

## Validation

[The checks](tests/check_mechanics.cpp) use [frozen energy and force
values](tests/fixtures/openmm.hpp) from [OpenMM](https://arxiv.org/abs/2310.03121)
8.6.1 on its Reference platform. To regenerate, install `openmm==8.6.1`
in a separate Python environment and run [the generator](tests/fixtures/make_openmm.py).
The oracle reads the water XML directly. It also builds a charged chain with
two phase-shifted torsions, scaled exceptions and two extra sites.
For each system the tests cover vacuum and periodic Ewald, with the
OpenMM Ewald tolerance set to 10⁻¹⁰ and dispersion correction disabled.
Maximum differences in the GCC run were below 4 × 10⁻¹¹ kJ/mol for energy
and 4 × 10⁻⁹ kJ/(mol nm) for individual force vectors.

Other checks compare forces and virials with fourth-order energy
differences, sparse lists with exhaustive periodic pairs, and the NaCl
[Madelung constant](https://carmamaths.org/resources/jon/Preprints/Papers/Back%20Burner%20I/Salt/rec-madelung2.pdf)
with 1.747564594633182. The reference agreement checks implementation
and conventions. Experimental accuracy depends on the supplied parameters.
