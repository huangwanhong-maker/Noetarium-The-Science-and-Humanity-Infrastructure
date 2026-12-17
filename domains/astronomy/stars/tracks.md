# Stellar tracks, isochrones and circular binary interactions

The C++20 target `astronomy::stars` supplies [tracks](include/astronomy/stars/tracks.hpp), [binary interactions](include/astronomy/stars/binaries.hpp) and [oscillation diagnostics](pulsations.md). Ages are Julian years. Stellar masses, luminosities and radii use the nominal solar scales from [solar.hpp](include/astronomy/stars/solar.hpp). Temperatures are kelvin.

## Tracks and interpolation

`evolve_track` advances an existing star to a specified age, retaining the input state and every accepted time step. A step limit or failure to advance raises an error. The input star remains at the latest accepted step if the budget runs out. The tracked mass is the birth mass. The present single-star calculation neglects winds. A track can also be built directly from ordered `TrackPoint{age, radius, luminosity, central_hydrogen}` values.

```cpp
#include <astronomy/stars/tracks.hpp>

astronomy::stars::TrackGrid make_grid(const std::string& opacity_file) {
  using namespace astronomy::stars;
  calx::scheduler::ThreadPool pool(2);
  TrackGrid grid;
  for (double z : {0.0142857, 0.017}) {
    auto table = std::make_shared<const Opacity>(opacity_file, z);
    for (double mass : {0.8, 1.0, 1.2}) {
      auto options = solar_track_options();
      options.mass = mass;
      options.metals = z;
      Star star(options, table, pool);
      grid.insert(evolve_track(star, 4.57e9));
    }
  }
  return grid;
}
```

Use `grid.at(0.95, 0.016, 1e9)` or `grid.isochrone(masses, 0.016, 1e9)` for predictions. Radius and luminosity interpolate logarithmically, central hydrogen linearly. The independent axes are age, log initial mass and initial metal mass fraction Z. Temperature follows from luminosity and radius so the interpolated point obeys the Stefan–Boltzmann law. Extrapolation and duplicate mass–metallicity pairs are rejected.

Use one composition prescription, mixing prescription and age origin per grid. The native clock starts from a contracting seed with a specified central temperature. Grids from independent stellar codes can use different starting conditions. Avoid interpolating across discontinuous evolutionary phases or around sparsely sampled turns in the track. [Dotter's equivalent evolutionary points](https://arxiv.org/abs/1601.05144) are an alternative for aligning such phases. The MIST benchmark samples the main sequence between EEP 202 and 454 and interpolates in age within that segment.

## Solar calibration and benchmarks

The two-parameter fit in `solar_track_options()` uses Z = 0.017, initial hydrogen X = 0.6989 and mixing length α = 1.936 at the default mesh and time-step settings. Holding Z fixed, separate changes to X and α around (0.71, 1.9) estimated the local response of radius and luminosity. Solving the two linearized equations and rounding the parameters gave the adopted point. No central abundance or frequency entered the fit. The code does not calibrate diffusion, abundances and radius simultaneously. See [solar-model sensitivity to chemical transport](https://arxiv.org/abs/2507.12335).

| Model at 4.57 Gyr | R/R☉ | L/L☉ | Central X | Radial fundamental, μHz |
|---|---:|---:|---:|---:|
| Original options, X = 0.71, α = 1.9 | 0.98137 | 0.90768 | 0.41139 | 265.565 |
| X = 0.70 at α = 1.9 | 1.00112 | 0.99019 | 0.38063 | 260.690 |
| X = 0.71 at α = 2.0 | 0.97220 | 0.90947 | 0.41084 | 268.193 |
| Fitted at the default resolution | 0.99997 | 1.00075 | 0.37666 | 261.085 |
| Same fit, fineness 0.75 and time-step factor 0.5 | 1.00536 | 1.02073 | 0.35989 | 259.691 |

Refinement changes luminosity by about 2% and central hydrogen by 0.017 absolute. The fit depends on resolution. Matching radius and luminosity at a single age does not establish predictive accuracy at that precision.

The [ASTEC solar results](https://users-phys.au.dk/jcd/ASTEC_results/) provide two distinct checks. Model 03c has no diffusion, age 4.60 Gyr, a GN93 mixture and different input microphysics. Its X at the centre is 0.36024 and its fundamental is 260.026 μHz. The native calibrated track differs by 0.0164 in central hydrogen and 0.41% in fundamental frequency. Separately, running the radial solver on a decimated version of the **same** ASTEC profile gives a largest relative error of 0.0162% among the first ten radial frequencies. This isolates oscillation numerics and boundary choices from the structural differences between the stars.

The [MIST v1.2 nonrotating grid](https://mist.science/model_grids.html) supplies an independent MESA comparison. See the [MIST references including Dotter and Choi et al. (2016)](https://mist.science/references.html) for the model physics and interpolation conventions. Withholding the 1 M☉ track and using its 0.9 and 1.1 M☉ neighbours at 1 Gyr yields 1.01% radius and 0.67% luminosity errors. A second comparison fixes the initial helium and metal fractions to 0.2703 and 0.0142857, retains α = 1.936 and evolves native stars at three masses.

| Birth mass, M☉ | Native R at 4.57 Gyr | MIST R | Native L | MIST L | Native central X | MIST central X |
|---:|---:|---:|---:|---:|---:|---:|
| 0.8 | 0.7395 | 0.7508 | 0.2962 | 0.3191 | 0.5706 | 0.5541 |
| 1.0 | 0.9997 | 1.0248 | 1.0125 | 1.1066 | 0.3856 | 0.3278 |
| 1.2 | 1.6316 | 1.6709 | 3.5848 | 3.7236 | 0.0007 | 0.0219 |

The largest luminosity discrepancy is about 8.5%. The 1.2 M☉ case shows sensitivity to the age of core exhaustion. These comparisons include differences in mixing physics, diffusion, atmosphere, mixture and age conventions. They test broad consistency across masses. They cannot identify individual sources of model error.

## Binary evolution recipes

```cpp
#include <astronomy/stars/binaries.hpp>

void inspect(const astronomy::stars::EvolutionTrack& donor) {
  using namespace astronomy::stars;
  CircularBinary binary{donor.initial_mass(), 0.8, 6};  // solar masses and radii
  auto age = first_overflow_age(binary, donor);
  if (!age) return;
  TransferLaw law{0.6, 1.2};
  auto response = lobe_response(binary, law);
  auto final_orbit = transfer_mass(binary, 0.05 * binary.donor, law);
}
```

- [Eggleton's Roche-lobe fit](https://adsabs.harvard.edu/pdf/1983ApJ...268..368E) assumes a synchronous circular binary. `first_overflow_age` finds the earliest contact in the track interval before mass exchange or orbital evolution. A system overflowing at the first sample returns that sample's age. Unresolved excursions between samples can be missed.
- The caller sets the mass lost by the donor, the retained fraction β and the escaping specific angular momentum γJ/M. With constant β and γ, the orbital angular momentum ratio is (M′/M)ᵞ. The new separation follows from the circular-orbit angular momentum. `lobe_response` gives d ln Rᴸ/d ln Mᵈ. If a stellar response on a chosen timescale exceeds this value, mass loss reduces the overfill locally. This diagnostic leaves the transfer rate and donor's adiabatic or thermal response to the caller. See the [binary evolution treatment of Dorozsmai and Toonen](https://doi.org/10.1093/mnras/stae152).
- `envelope_binding` integrates Gm dm/r outside a specified core mass using the [pulsation profile](pulsations.md). Alternatively `parameterized_envelope` uses GMᵈ(Mᵈ − Mᶜ)/(λRᵈ). `common_envelope` equates the positive binding energy to α times the released orbital energy with 0 < α ≤ 1. It returns the formal final orbit and whether the core and companion both fit their final lobes. A failed fit invalidates a detached outcome under these assumptions. It alone cannot predict a merger. The model omits recombination, spin, accretor growth and envelope hydrodynamics. [Recent envelope calculations](https://arxiv.org/abs/2609.24010) discuss sensitivity to the retained layers and core definition.

[Binary checks](tests/check_binaries.cpp) integrate the equal-mass L1 equipotential volume, independently differentiate the lobe response, test conservative and lossy orbital budgets, and compare envelope binding with the uniform-sphere integral.

## Reproducing the benchmarks

The [track checks](tests/check_tracks.cpp) read compact reference data in [fixtures](tests/fixtures). The Python [extractor](tests/make_track_fixtures.py) recreates them from checksummed public archives with `python3 domains/astronomy/stars/tests/make_track_fixtures.py /tmp/stellar-references`. The archive cache uses about 100 MB. The tests themselves never download data.

The default check runs the calibrated track if `products/stellar-opacities/gs98.opacity` exists beneath the data cache. Pass `--extended` to the compiled track check for four more integrations covering mesh refinement and the three MIST masses. The opacity product is prepared by [stellar_opacities.py](../../../data/products/stellar_opacities.py). Without it, the ASTEC structure and MIST interpolation tests still run.
