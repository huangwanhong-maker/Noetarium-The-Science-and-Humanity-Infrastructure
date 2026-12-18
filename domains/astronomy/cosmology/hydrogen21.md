# Neutral hydrogen in the dark ages

[`hydrogen21.hpp`](include/astronomy/cosmology/hydrogen21.hpp) predicts
the spin temperature, optical depth and differential 21 cm brightness of
a homogeneous patch. The default is the dark ages before luminous sources.
It also accepts prescribed gas and radiation histories, averages rectangular
frequency channels and predicts a restricted linear power spectrum.

## Observational context

The [standard 21 cm review](https://arxiv.org/abs/astro-ph/0608032)
explains how the ground-state hyperfine populations approach the gas
temperature through collisions and Lyα scattering. [Lewis and Challinor](https://arxiv.org/abs/astro-ph/0702600)
develop the dark-ages perturbation treatment. Recent [dark-ages model
comparisons](https://arxiv.org/abs/2510.21633) use the roughly 40 mK
absorption feature near z = 86 as a baseline. A [2026 study of sparse
frequency coverage](https://arxiv.org/abs/2602.01263) examines how band
sampling and foreground assumptions affect distinguishability.

[HERA Phase II](https://arxiv.org/abs/2511.21289) reports upper limits on
fluctuation power during cosmic dawn and reionization. Those limits probe
different redshifts and a different statistic from the dark-ages global
trough. Interpreting them requires source histories and instrument windows.
The example below is a physical prediction with no claim of a detection.

## Example

Link `astronomy::cosmology`. Construct the recombination history once.

```cpp
#include <iostream>
#include <astronomy/cosmology/hydrogen21.hpp>

int main() {
  using namespace astronomy::cosmology;
  const Recombination history(planck_2018());
  const auto line = hydrogen21(history, 86);
  std::cout << line.frequency_mhz << " MHz, " << line.brightness_mk << " mK\n";
  std::cout << channel21(history, 16., 18.) << " mK in the band\n";

  Gas21 patch;
  patch.gas_temperature = 8.;      // K
  patch.neutral_fraction = 1.;
  patch.lyman_scattering = 1e-9;   // scatterings per atom per second
  std::cout << hydrogen21(history, 17, patch).spin_temperature << " K\n";
}
```

With the library's Planck 2018 parameters, scanning z = 30 to 300 in steps
of 0.1 gives **−39.998 mK at z = 86.0**, seen at 16.3265 MHz. At this
redshift the gas is at 130.75 K, the spin temperature is 155.72 K and
the optical depth is 0.04369. At higher redshift the gas is closer to
radiative equilibrium. At lower redshift collisions become rare enough
for the CMB to control the spin populations again.

## Thermal inputs and spin balance

[The recombination solver](include/astronomy/cosmology/recombination.hpp)
provides the Hubble rate, gas temperature, hydrogen density and residual
free electrons. The default identifies these electrons with free protons,
treats helium as neutral and omits the later reionization transition.
At redshifts with astrophysical sources, supply the gas temperature and
neutral fraction explicitly. An optional electron fraction per hydrogen
nucleus can account for ionized helium. `overdensity` is the fractional
change in the number density of hydrogen nuclei. Temperatures are in K in
the gas frame. The optional radiation temperature replaces the CMB
temperature at the line. The Lyα color temperature defaults to the gas
temperature.

The collision rate C₁₀ sums the neutral-atom, electron and proton
de-excitation coefficients times their proper densities. The coefficients
are returned in m³/s using cubic splines in log temperature and log rate.
For atomic hydrogen the inputs follow [Zygelman (2005), Table 2 and the
recommended high-temperature scaling](https://doi.org/10.1086/427682),
as tabulated in [CAMB's DarkAge21cm](https://github.com/cmbant/CAMB/blob/master/fortran/DarkAge21cm.f90).
The [electron](https://arxiv.org/abs/astro-ph/0608067) and
[proton](https://arxiv.org/abs/astro-ph/0702487) inputs come from Table 1
of each calculation. The common supported interval is 1–10,000 K.
At high temperatures additional excitation and ionization can be important.

Let T★ = hν/k, ν = 1420.40575177 MHz, A = 2.869 × 10⁻¹⁵ s⁻¹,
λ = c/ν, and y(T) = 1 − exp(−T★/T). Use subscripts s, r, k and α for
spin, radiation, kinetic and Lyα color temperatures. The triplet-to-singlet
population ratio is 3(1 − yₛ). The effective Lyα downward rate P₁₀ is
4/27 of the supplied scattering rate. The two-level equilibrium is

```text
τ₀ = [3 A λ³ nHI / (8π H)] yₛ / (4 − 3 yₛ)
β  = (1 − exp(−τ₀)) / τ₀
0  = (A β / yᵣ)(yₛ − yᵣ) + C₁₀(yₛ − yₖ) + P₁₀(yₛ − yα)
```

The first term includes spontaneous and stimulated emission. The code solves
for the spin populations and the homogeneous escape probability together.
See [Venumadhav et al.](https://arxiv.org/abs/1804.02406) for finite line
optical depth and radiative feedback. The returned dimensionless couplings
are T★ C₁₀/(Tᵣ A) and T★ P₁₀/(Tᵣ A). The model takes Lyα scattering as
input. It does not evolve the source emissivity, line redistribution,
X-ray heating or heating by spin flips.

A proper peculiar velocity gradient along the ray divided by H is g.
It changes the directional depth to τ = τ₀/(1+g) while isotropic trapping
uses τ₀. The transfer assumes a monotone velocity field and requires g > −1.
Define J(T) = T★ / [exp(T★/T) − 1]. The observed contrast in mK is

```text
δTb = 1000 [J(Tₛ) − J(Tᵣ)] [1 − exp(−τ)] / (1+z).
```

`channel21(history, low_mhz, high_mhz, patch, order)` averages over
**observed frequency** at ν/(1+z). The optional `patch(z)` returns
`Gas21`. The default Gaussian quadrature order is 16. Subdivide the
band at sharp transitions. This is an ideal rectangular passband with
no foregrounds, receiver noise or beam convolution.

## Large-scale power response

`response21(history, z, gas, temperature_response)` returns two derivatives
in mK. The input patch must be homogeneous and have zero peculiar gradient.
The density derivative Bδ uses centered differences, varying the gas
temperature as (1+δ) raised to `temperature_response` (default zero,
2/3 for adiabatic gas). Ionization fractions, the external radiation
temperature and scattering rate stay fixed. If unspecified, the Lyα
color temperature follows the gas. The velocity derivative Bv is with respect
to **convergence** −g and equals δTb τ / [exp(τ) − 1].

With coherent growing-mode fluctuations, the
[velocity anisotropy](https://arxiv.org/abs/astro-ph/0409572) gives

```text
P₂₁(k, μ) = (Bδ + f μ² Bv)² Pm(k,z).
```

Pass `power21(response, matter(k), f)` the [matter power](include/astronomy/cosmology/structure.hpp)
in Mpc³ and logarithmic growth rate f at the chosen redshift. It returns
the monopole, quadrupole and hexadecapole in mK² Mpc³.
`at(mu)` reconstructs directional power and `variance_per_log(k)`
gives the monopole times k³/(2π²) in mK² for k in Mpc⁻¹. The approximation
assumes baryons trace matter on the chosen scales. It omits independent
baryon transfer functions, relative streaming velocities, radiation
fluctuations, patchy reionization and light-cone effects.

## Verification

[The C++ checks](tests/check_hydrogen21.cpp) cover equilibrium, collision
tables, dilute and optically thick limits, sign reversal, spin balance,
finite band averaging, perturbation convergence and angular moments.
The [independent table](tests/fixtures/camb-spin.txt) contains 21 redshifts
from 25 to 300. The maximum relative spin-temperature discrepancy against
CAMB 2.0.5 RECFAST is 2.52 × 10⁻⁴. The largest brightness difference is
0.0146 mK against a conversion of CAMB's spin and gas history using the
high-temperature opacity. CAMB's equilibrium approximation includes a
first-order optical-depth correction and omits the small proton term.
These comparisons measure numerical agreement under similar physical
assumptions.

[Regeneration](tests/make_hydrogen21_fixtures.py) uses the Linux x86-64
CAMB 2.0.5 Python wheel. The script accesses its GNU Fortran RECFAST
methods directly because the Python background interface does not expose
the spin temperature. Regenerate in that environment with
`OMP_NUM_THREADS=1 python3 domains/astronomy/cosmology/tests/make_hydrogen21_fixtures.py`.
The C++ tests use the stored values without requiring CAMB.
