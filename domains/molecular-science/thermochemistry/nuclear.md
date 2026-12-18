# Beyond harmonic thermochemistry

Use [discrete levels](include/molecular_science/thermochemistry/nuclear.hpp)
when a harmonic mode has a known spectrum, [an internal rotor](include/molecular_science/thermochemistry/hindered_rotor.hpp)
for periodic motion, or [a diatomic radial calculation](include/molecular_science/thermochemistry/rovibration.hpp)
when rotation and stretching interact. These C++20 headers extend
`molecular_science::thermochemistry` and reuse the [ideal-gas conventions](README.md).
Energies on the potential curve and in level tables are wavenumbers in
cm⁻¹. Distances are nm, masses Da and inertias Da nm². Returned thermodynamic
quantities use K, Pa, J/mol and J/(mol K).

```cpp
#include <molecular_science/thermochemistry/hindered_rotor.hpp>
#include <molecular_science/thermochemistry/rovibration.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace molecular_science::thermochemistry;
  const Molecule example{.04, {3., 2., 1.5}, 1, {55., 500., 1500.}};
  const auto rotor = HinderedRotor::cosine(10., 900., 3, 3);
  const auto result = hindered_rotor(rotor, 298.15);
  const std::array changes{ModeReplacement{0, result.spectrum}};
  const auto corrected = replace_modes(example, 298.15, changes);
  std::cout << result.partition.ground_cm << ' '
            << corrected.entropy - ideal_gas(example, 298.15).entropy << '\n';

  constexpr double h = 1.00782503223, cl = 34.968852682, mu = h * cl / (h + cl);
  const auto well = MorseWell::from_constants(mu, .1274552, 2990.9463, 52.8186);
  const RovibrationalLevels levels(mu, well, well.depth_cm, {.04, .32, 64}, 32);
  const Molecule hcl{.001 * (h + cl), {10.593416}, 1, {2990.9463}};
  const auto gas = rovibrational_gas(hcl, levels, 298.15);
  std::cout << levels.at(1, 2).energy_cm - levels.at(0, 1).energy_cm
            << ' ' << gas.cp << '\n';
}
```

The first molecule is synthetic. Its rotor ground level is 136.418 cm⁻¹.
The second gives a ¹H³⁵Cl R(1) line at 2925.428 cm⁻¹ and a gas heat
capacity of 29.1364 J/(mol K). The spectral discrepancy is discussed below.

## Level sums and references

`nuclear_partition(spectrum, T)` shifts the lowest allowed energy to zero
before summing. For \(x_i=hc(\tilde E_i-\tilde E_0)/(kT)\), using \(c\)
in cm/s, the partition function is \(q=\sum_i g_i e^{-x_i}/\sigma\).
The ground contribution is \(N_A hc\tilde E_0\), the excitation enthalpy
is \(RT\langle x\rangle\), and \(S=R(\log q+\langle x\rangle)\).
A weighted central moment gives \(C_p=R\,\mathrm{var}(x)\) for this internal
degree of freedom. Degeneracies are positive integers. Remove forbidden
states. A uniform shift affects only the ground contribution.

`replace_modes` removes each specified zero-based vibrational index once,
then adds its discrete partition. It keeps the original translations,
external rotations, electronic levels and electronic minimum. Set each
potential zero consistently with that minimum. A shifted scan or a duplicated
conformer can otherwise change G and the equilibrium constant. Replacement
assumes separable modes. Identify the torsional mode and effective inertia
independently. A small harmonic frequency alone does not identify a rotor.

## Periodic torsion

For reduced inertia \(I\), `torsional_constant(I)` gives
\(B=h/(8\pi^2cI)\). The constant-inertia Hamiltonian is

\[
 H/(hc)=-B\partial_\phi^2+C+\sum_{k\ge1}(a_k\cos k\phi+b_k\sin k\phi).
\]

`HinderedRotor::cosine(B,V,m,sigma,phase)` uses
\(V[1-\cos(m(\phi-\mathrm{phase}))]/2\). The number of wells and number
of equivalent orientations can differ. For general profiles,
`fit_rotor(B, samples, order, sigma)` projects a full scan on
\(\phi_j=2\pi j/N\), without a duplicated endpoint, onto harmonics up to
the specified order. It requires \(N>2\,\mathrm{order}\) and complete
symmetry sectors. Inspect RMS and maximum residuals and repeat on a denser
grid to detect aliasing. Fourier interpolation can dip below sampled minima.

`rotor_levels` integrates potential matrix elements by product-to-sum in
the real Fourier basis through \(|m|=M\). Harmonics must respect the given
symmetry. The real invariant blocks join residues \(r,-r\) modulo
\(\sigma\). By default the trace is divided by \(\sigma\), a conventional
thermochemical approximation which can yield spurious negative entropy
at low temperature. To replace it with explicit statistics supply one
integer weight per conjugate block, from 0 through \(\lfloor\sigma/2\rfloor\).
A zero excludes that block. The weights apply to **each** resolved state.
For example, `rotor_levels(rotor, 48, std::array{1u, 0u})` retains only the
totally periodic sector of a threefold rotor. Overall rotation and nuclear
spin can couple to internal rotation in a real molecule.

`hindered_rotor` enlarges the basis until changes in log q, dimensionless
ground and thermal energies and Cp/R are below tolerance and a separate
thermal tail test passes. It throws on failure. Repeat at the highest
temperature of interest before reusing a finite spectrum. The solver uses
dense real Calx diagonalization, with cutoff at most 512.

## Coupled diatomic levels

`RovibrationalLevels` accepts any finite potential callable in nm returning
cm⁻¹. For one isolated electronic Σ state the reduced radial equation is

\[
 H_J/(hc)=-K\partial_r^2+V(r)+K J(J+1)/r^2,\qquad K=h/(8\pi^2c\mu).
\]

The grid excludes both Dirichlet walls. The discrete sine transform puts
the kinetic eigenvalues \(K(n\pi/L)^2\) on an interior grid of 8–512
points over length \(L\). The potential and centrifugal terms are diagonal
there. Diagonalize separately for each J up to the requested maximum
(≤2,048). Only eigenvalues below the supplied ceiling enter the sum.
`at(v,J)` also returns the mean bond length and
\(\langle K/r^2\rangle\). Line differences require appropriate selection
rules. This model omits electronic couplings, hyperfine and continuum states.

For the [Morse potential](https://doi.org/10.1103/PhysRev.34.57),
`from_constants` uses \(D=\omega_e^2/(4\omega_e x_e)\) and
\(a=\sqrt{(\omega_e x_e)/K}\) for \(V=D(1-e^{-a(r-r_e)})^2\).
The two-constant fit constrains the low vibrations. Its depth can differ
from the physical dissociation energy. `full_line_energy` gives the
analytic J=0 levels on the entire line, a useful comparison when the
physical origin is well behind the repulsive wall.

`levels.sum(T, weights)` applies degeneracy \((2J+1)g_{\rm parity}\).
`rovibrational_gas` replaces **both** external rotation and the single
stretch. It stores their combined log q in `log_q.vibration` and zero in
`log_q.rotation`. Homonuclear symmetry requires explicit weights. For
[ground-state hydrogen](https://nvlpubs.nist.gov/nistpubs/jres/041/5/v41.n05.a03.pdf)
`SpinWeights{1,3}` gives equilibrium para and ortho populations with
nuclear spin included. There is no additional symmetry divisor. Frozen
spin mixtures need separate sectors and their own mixture model. Match
the spin convention across species before using the results in reactions.

### Truncation diagnostics

Both solvers bound omitted weighted terms \((1+x^2)e^{-x}\), normalized
by the retained ground-referenced sum. This function decreases for
\(x\ge0\). The min–max principle gives two useful lower bounds.

- For the rotor, the omitted paired free levels \(Bm^2\) shift by at
  least \(C-\sum_k\sqrt{a_k^2+b_k^2}\).
- For the finite radial grid, each next J raises every ordered level by
  at least \(2(J+1)K/r_{\max}^2\). Energies past the ceiling stay excluded.

A linear lower bound from the first omitted level turns the remaining
sum into geometric moments through order three. These bounds concern
omitted levels. Variational errors of included levels, discretization
and the choice of energy ceiling require separate convergence studies.
`rovibrational_gas` rejects excessive angular tail or thermal probability
in the first and last three grid points or highest three sine functions.
The latter two are warning indicators. Enlarge the interval and increase
resolution separately. Inspect `ceiling_over_kt` and assess dissociation
when the omitted continuum is thermally accessible.

## Validation and related methods

Run `check_molecular_science_nuclear` following the [domain build](../README.md).
[The tests](tests/check_nuclear.cpp) require no datasets. The independent
numerical constants were computed with SciPy 1.15.3 and NumPy 2.1.3.

- A onefold rotor reduces to Mathieu's equation with \(q=-V/B\).
  Even-index `mathieu_a` and `mathieu_b` give the periodic energies
  \(V/2+B\lambda/4\). A separate 129-point periodic coordinate grid
  applied FFT kinetic differentiation and dense diagonalization to both
  threefold and asymmetric profiles. The latter includes sine harmonics.
- An illustrative ethane-like rotor uses a [1024 cm⁻¹ sinusoidal barrier](https://www.sciencedirect.com/topics/chemistry/internal-rotation)
  and half a [3.1549 Da Å² methyl inertia](https://mbp.science.ru.nl/publ/1984/Ozier_CanJPhys62_1844.pdf)
  estimated from CH₃CD₃. Its first two triplet centroids differ by
  287.41 cm⁻¹, near the [289 cm⁻¹ NIST ethane assignment](https://webbook.nist.gov/cgi/cbook.cgi?ID=C74840&Mask=1829).
  This compares scales. The barrier model already uses spectroscopic information.
- For ¹H³⁵Cl the inputs are [NIST diatomic constants](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7647010&Mask=1001)
  and the [H](https://physics.nist.gov/cgi-bin/Compositions/stand_alone.pl?ascii=ascii&ele=H)
  and [Cl](https://physics.nist.gov/cgi-bin/Compositions/stand_alone.pl?ascii=ascii2&ele=Cl)
  isotope masses. Independent tridiagonal second differences on
  [0.04, 0.38] nm used 1,000, 2,000 and 4,000 intervals and Richardson
  weights (1, −20, 64)/45. The lowest seven levels for J through 41
  supplied the thermal reference. At 298.15 K the nuclear Cp is
  8.35028 J/(mol K). Numerical R(1) frequencies agree within 0.000001 cm⁻¹.
  The model lies 0.47 cm⁻¹ below the [2925.89645 cm⁻¹ spectroscopic line](https://doi.org/10.5194/amt-16-1407-2023).
  Predicted entropy at 1 bar is 186.721 J/(mol K), against 186.902 for
  [bulk HCl](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7647010&Mask=1).
  The single-isotope calculation and bulk reference differ in composition.

[Pitzer and Gwinn](https://doi.org/10.1063/1.1750941) established the
thermochemical importance of internal rotation. Recent work addresses
[efficient scan generation by multifidelity Gaussian processes](https://doi.org/10.1021/acs.jctc.4c00475)
and [torsion and bending anharmonicity together](https://doi.org/10.1039/D5CP02487K).
For higher spectral accuracy [Duo](https://arxiv.org/abs/1601.06531)
treats coupled electronic states. The [2026 ExoMol rotation–vibration line lists](https://doi.org/10.1093/mnras/stag462)
and [PyExoCross 2.0](https://doi.org/10.1093/rasti/rzag094) illustrate
the larger polyatomic calculations and population models needed for
spectral applications.
