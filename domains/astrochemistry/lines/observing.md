# Molecular lines against the microwave sky

[observing.hpp](include/astrochemistry/lines/observing.hpp) connects [state populations](README.md) to [cosmological distances](../../astronomy/cosmology/include/astronomy/cosmology/contents.hpp). The two effects of the background must be applied at the right stages. It enters the transition rates at the source, then it supplies the continuum against which the emergent intensity is measured. See [da Cunha et al. (2013)](https://arxiv.org/abs/1302.0844).

## A redshifted source

```cpp
#include <astrochemistry/lines/observing.hpp>
#include <iostream>

int main() {
  using namespace astrochemistry::lines;
  auto co = load_lamda("data/cache/lamda-co/co.dat");
  double z = 2;
  Cloud gas{30, {{2,3000}, {3,1000}}, 2e16, 2, cmb(z)};
  auto state = solve(co, gas);
  auto area = solid_angle(cosmos::planck_2018(), z, 300);
  auto telescope = observe(state.lines[0], z, area);
  std::cout << telescope.ghz << " " << telescope.integrated_jy_km_s << "\n";
}
```

This assumes an unlensed sphere of proper radius 300 pc. The central opacity is the diameter value. At normalized impact parameter x each chord has depth τ √(1 − x²). Area integration of the transfer solution gives (2/3) β(τ) times the unattenuated central signal, including in the line wings. A slab has constant depth across its projected face. The test independently integrates individual chords. Frequency and radiation temperature both divide by 1 + z. The specific intensity transforms as ν³, preserving the local velocity coordinate over a narrow line. Fluxes in Jy and Jy km/s include the input solid angle. No beam dilution, interferometric filtering, lens magnification or extra heating is inferred.

## Absorption columns

`Absorption({0,1,2}, log_columns, covariance)` takes log₁₀ column densities in cm⁻² with their full covariance in dex². `at(species, cloud, T)` predicts optically thin populations at an assigned background temperature and profiles out the common log column by Cholesky solves. The fitted offset and its conditional standard error assume fixed excitation. In this construction opacity does not feed back on the populations. Recompute the optical depths at the inferred column before using the approximation. Saturated lines require joint forward modelling.

The [test](tests/check_observing.cpp) injects four CO populations at z = 2.3 in 60 K gas with para/ortho H₂ densities 50/20 cm⁻³. Recovering the same excitation gives 8.99415 K. Omitting collisions overestimates the temperature by **0.309 K** in this synthetic case. [Klimenko et al.](https://arxiv.org/abs/2106.00119) discuss joint excitation constraints in actual absorbers.

## Five CO systems

[The input table](tests/fixtures/co-temperatures.csv) transcribes the five excitation estimates and asymmetric uncertainties in Table 1 of [Noterdaeme et al. (2011)](https://arxiv.org/abs/1012.3164). Under the simplifying identification of excitation temperature with radiation temperature, fit T(z) = 2.7255 K × (1 + z)^(1 − β). Use the quoted lower error for predictions below each central estimate and the upper error above. Treat the systems as independent.

For these five measurements alone `fit_cooling` gives β = −0.01995 with a Δχ² = 1 interval [−0.05149, 0.01112], χ² = 0.453 for four nominal degrees of freedom. The adiabatic case β = 0 lies inside. [SciPy reproduction](tests/fixtures/thermometry.py) uses an independent scalar minimization and root search. The fit assumes a single interior minimum and rejects boundaries that truncate its interval. This illustration excludes the other probes combined by the paper. The temperatures are inferred summaries, and the simplifications omit collider uncertainty, radiative pumping, correlated systematics and the full spectral likelihood. The β parameter only changes the radiation temperature in this exercise.
