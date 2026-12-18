# Molecular quantum dynamics

The C++20 target `molecular_science::quantum_dynamics` offers two descriptions of nuclear motion.

- [Coupled nuclear wavepackets](wavepackets.md) propagate complex amplitudes on one or more supplied diabatic surfaces in atomic units. The guide covers conical intersections, energy-resolved scattering, tunneling and vibronic absorption.
- [Born–Oppenheimer molecular dynamics](include/molecular_science/quantum_dynamics/born_oppenheimer.hpp) calculates a single electronic surface and its forces on demand for a classical trajectory in nm and ps.

## Born–Oppenheimer molecular dynamics

`BornOppenheimer` turns a molecular electronic calculation into a force callback for [geometry](../geometry/README.md) and [dynamics](../dynamics/README.md). In [Born–Oppenheimer dynamics](https://pyscf.org/user/md.html) classical nuclei move on an electronic potential energy surface. This implementation recomputes the electronic state at each geometry. It is intended for small isolated molecules.

## From a bond minimum to a trajectory

```cpp
#include <molecular_science/quantum_dynamics/born_oppenheimer.hpp>
#include <molecular_science/geometry/stationary.hpp>
#include <molecular_science/dynamics/integrate.hpp>

void hydrogen() {
  using namespace molecular_science;
  geometry::Structure h2{{1,1},{{0,0,0},{0.085,0,0}}};
  quantum_dynamics::BornOppenheimer surface(h2.elements);
  auto minimum = geometry::minimise(surface,h2.positions,1e-4,100,0.0005);
  if (!minimum.converged) throw std::runtime_error("H2 minimisation failed");
  auto spectrum = geometry::vibrations(surface,minimum.positions,h2.masses(),1e-5);

  dynamics::State state{minimum.positions,geometry::Positions(2),h2.masses()};
  state.x[1].x += 0.003;  // stretch by 3 pm
  auto energy = dynamics::verlet(state,surface,{0.00005},160);  // 8 fs
}
```

The [constructor](include/molecular_science/quantum_dynamics/born_oppenheimer.hpp) takes atomic numbers in coordinate order, a method, a total molecular charge and optional settings. Include every hydrogen explicitly. `surface.hartree(x)` returns a single total energy in hartree, including nuclear repulsion. `surface.energy(x)` returns the same energy in kJ/mol. `surface(x)` also evaluates forces in kJ mol⁻¹ nm⁻¹ and the isolated molecular virial in kJ/mol. All three take positions in **nm**. The [CODATA 2022](https://physics.nist.gov/cuu/pdf/factors_2022.pdf) conversions used by geometry give 0.0529177210544 nm per bohr and 2625.49963948 kJ/mol per hartree.

| Method | Surface |
|---|---|
| `Method::rhf` | [Restricted Hartree–Fock](../electronic/README.md), the default |
| `Method::mp2` | RHF plus restricted MP2 correlation. `Options::frozen` counts frozen occupied spatial orbitals |
| `Method::ci` | Full singlet configuration interaction in the finite basis for exactly two electrons |
| `Method::rks` | [Restricted Kohn–Sham LDA](../dft/README.md), with `Options::grid` and `Options::correlation` |

## Force estimates and failure handling

The callback uses STO-3G for H through Ne. At each nuclear displacement the basis functions move with the atoms. The code rebuilds all integrals and, for DFT, the molecular quadrature. The density at the undisplaced geometry seeds each displaced SCF independently. No guesses carry over between force evaluations.

For each Cartesian coordinate define D(h) = [E(x+h) − E(x−h)]/(2h). The force is −D(h) for order 2 and −[4D(h) − D(2h)]/3 for order 4. Differences are taken in hartree before conversion to molar energy. The default `Options::step_nm` is 0.00005 and `order` is 4. One force call for N ≥ 2 takes 6N + 1 or 12N + 1 electronic calculations respectively. The virial is Σ (rᵢ − r₀) · Fᵢ, with the first nucleus as origin. The callback leaves any net force or torque from numerical errors visible.

A failed SCF, unresolved displacement or collision at a stencil point aborts the calculation. The default SCF limits on changes in energy and density are 10⁻¹² hartree and 10⁻¹¹ per matrix element. Tighten them for difficult derivatives. Compare displacement sizes, DFT grid resolutions, nuclear time steps and conserved quantities separately. Very small differences amplify roundoff, incomplete SCF convergence and integration noise. A converged iteration may follow the wrong electronic state. The `BornOppenheimer` force callback excludes state crossings, open shells, nonadiabatic transitions and nuclear quantum dynamics. A near-degenerate reference can invalidate MP2.

## Checks

The [wavepacket checks](tests/check_wavepackets.cpp) cover full quantum propagation, scattering amplitudes, conical intersections and vibrational line strengths. The [guide](wavepackets.md) details the reference models and reproduces the calculations.

[The Born–Oppenheimer tests](tests/check_quantum_dynamics.cpp) use [analytic PySCF gradients](https://pyscf.org/pyscf_api_docs/pyscf.grad.html) for H₂ and distorted water at RHF, water at MP2, HeH⁺ with a complete two-electron active space, and H₂ using LDA with grid response enabled. The largest atomic force difference in the wave-function cases was 5.93 × 10⁻⁶ kJ mol⁻¹ nm⁻¹. For LDA the difference was 0.00371 kJ mol⁻¹ nm⁻¹ with the default grid. The tests also measure finite-difference order, net force and torque, the virial under coordinate scaling and failed calculations.

For RHF/STO-3G H₂ with 1.008 Da per atom, a root of the analytic radial gradient gives 1.34591936 bohr. The [PySCF analytic Hessian](https://pyscf.org/pyscf_api_docs/pyscf.hessian.html) gives a harmonic stretch of 5480.7682 cm⁻¹. The computed stretch differs by 0.0002 cm⁻¹. These are finite-basis calculations, so agreement with the numerical reference does not imply spectroscopic accuracy.

The displaced dimer in the example has a maximum total energy excursion of 0.00147 kJ/mol at a 0.05 fs time step. Halving the step from 0.1 fs reduces the excursion by a factor of about four. The 8 fs bond length differs by 2.50 × 10⁻⁶ nm from an independent [DOP853](https://docs.scipy.org/doc/scipy/reference/generated/scipy.integrate.solve_ivp.html) integration of the radial equation driven by analytic PySCF gradients. A velocity reversal checks the return trajectory.

The tests read local text fixtures. To recreate them with PySCF 2.15.1 and SciPy, run `python tests/fixtures/make_fixtures.py` from this directory. The [generator](tests/fixtures/make_fixtures.py) records all geometries, methods and units.
