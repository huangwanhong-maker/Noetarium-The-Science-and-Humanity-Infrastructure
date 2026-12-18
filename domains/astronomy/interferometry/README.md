# Radio interferometry

The C++20 target `astronomy::interferometry` includes a direct forward model, simultaneous scalar closure measurements, Fourier synthesis and point-source deconvolution. Baselines are in wavelengths. Sky coordinates are direction cosines east and north of the phase centre. Flux density is in Jy. Phases are radians, positive for a counterclockwise rotation of the complex visibility.

## Complex measurements

[visibility.hpp](include/astronomy/interferometry/visibility.hpp) uses a negative phase −2π[ul + vm + w(√(1 − l² − m²) − 1)] for a point source. The last term is rationalized for small angles. A Gaussian has a Gaussian transform. A thin circular ring transforms to J₀(2πρR), with radial baseline ρ and angular radius R. Combining the two convolves the ring with an elliptical blur. Position angle runs east of north. Analytic extended sources require w = 0. Represent a wide field with discrete points and include any primary beam in their fluxes.

For station gains gᵢ, the observed visibility on baseline ij is gᵢ gⱼ* Vᵢⱼ. Reversing a pair reverses its baseline and conjugates its visibility. `Snapshot` enforces one sample per unordered pair. Combine measurements only at the same time, frequency and polarization. Two quantities cancel the station gains.

- `triangle(a,b,c)` returns arg(Vab Vbc Vca).
- `log_amplitude(a,b,c,d)` returns ln |Vab Vcd / (Vac Vbd)|.

Both uncertainties assume high signal-to-noise and independent, circular thermal errors on the individual visibilities. They propagate the standard deviation of each quadrature divided by the amplitude. Shared baselines correlate closures. The library does not assign independent likelihoods to redundant triangles or correct amplitude bias at low signal. See [Chael et al. (2018)](https://doi.org/10.3847/1538-4357/aab6a8).

## A real observation of M87

From the repository root, fetch the [EHT 2017 release](https://github.com/eventhorizontelescope/2019-D01-01) and extract one member. The optional NumPy comparison is independent of the C++ parser and uses direct phase differences.

```sh
python data/acquisition/fetch.py eht-m87
python domains/astronomy/interferometry/tests/prepare.py --compare
cmake -S domains/astronomy -B build/astronomy -DCMAKE_BUILD_TYPE=Release
cmake --build build/astronomy --target check_astronomy_interferometry
ctest --test-dir build/astronomy -R interferometry -V
```

The [test](tests/check_interferometry.cpp) reads 8,058 Stokes I measurements in the 229.0707 GHz band on 11 April 2017. For AA → AZ → LM → AA (ALMA, SMT, LMT), 395 simultaneous triples have measured amplitude at least seven times the thermal error on every baseline. The unweighted circular mean is 0.91951 rad with resultant length 0.94507. This describes selected samples across a changing projected triangle. It is neither an uncertainty on a fixed phase nor an estimate of black-hole spin. The median measured amplitude in the 3.4–3.6 Gλ bin is 0.07789 Jy. The [EHT calibration paper](https://doi.org/10.3847/2041-8213/ab0c57) describes the release and systematic errors. The archive remains in the local data cache under [ODC-PDDL](https://opendatacommons.org/licenses/pddl/1-0/).

## Imaging a calibrated field

[imaging.hpp](include/astronomy/interferometry/imaging.hpp) operates on **phase-calibrated** complex data. The EHT closure example above does not have the required absolute phases.

```cpp
#include <astronomy/interferometry/imaging.hpp>

int main() {
  using namespace astronomy::interferometry;
  Grid grid{21, .001};
  Component sky{{.002, -.001}, 1};
  std::vector<Datum> data;
  for (int i = 1; i <= 100; ++i) {
    UVW b{4*i*std::cos(2.4*i), 4*i*std::sin(2.4*i), 0};
    data.push_back({b, sky.visibility(b), .01});
  }
  Synthesis plan(grid, data);
  auto dirty = plan.dirty();
  auto model = plan.clean({.2, 3*plan.thermal_noise(), 500, true});
  auto restored = plan.restore(model.components, .003);
  return model.converged ? 0 : 1;
}
```

Each visibility contributes its inverse-variance weighted real adjoint to the image, normalized to unit peak for a point at the phase centre. Supply a measured sample once. The code caches the complex response of every pixel. One Högbom CLEAN iteration finds the largest allowed residual, subtracts a fraction of its point response from the **visibilities**, and forms the residual image again. This handles a noncoplanar field without shifting a single beam everywhere. Set a window, a positive-only policy, a thermal threshold and an iteration budget as appropriate. Inspect convergence, dirty beam sidelobes, residuals and stability to the window. `restore` returns the convolved model alone. Adding residuals requires accounting for the difference between dirty and restoring beams.

Memory is O(pixels × measurements). This small reference calculation lacks gridding, primary-beam correction, station self-calibration and regularization of extended emission. [Hierarchical Bayesian imaging (2026)](https://doi.org/10.3847/1538-4357/ae2749) addresses reconstruction uncertainty. A [2026 independent imaging study](https://arxiv.org/abs/2608.19675) illustrates the need to test how image priors and calibration affect inferred features.
