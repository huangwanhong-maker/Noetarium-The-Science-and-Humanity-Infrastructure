# Vibrational spectra from molecular trajectories

For the fine structure of an electronic transition, see [vibronic bands](vibronic.md). These use two sets of harmonic modes and electronic dipole data.

Use `molecular_science::spectra` to connect a [classical trajectory](../dynamics/README.md) to vibrational bands. The velocity spectrum describes motion of the atoms. The infrared (IR) spectrum describes motion that changes the **total electric dipole**. Relative line strengths can differ greatly between the two.

## An isolated flexible water molecule

[water.cpp](water.cpp) prints CSV with wavenumber and unit-area velocity and dipole-derivative spectra. Compile it with C++20 and the `molecular_science::spectra` target. The [trajectory](examples/water.hpp) starts one flexible TIP3P molecule with slightly displaced bonds and angle, zero velocities and no thermostat. Velocity Verlet integrates at 0.1 fs and saves every fifth frame. The 16,384 samples give a nominal 8.192 ps record. This is a small-displacement force-field test.

| H₂O mode | Velocity and IR peaks, cm⁻¹ | Independent OpenMM harmonic modes, cm⁻¹ | Experimental gas fundamentals, cm⁻¹ |
|---|---:|---:|---:|
| Bend | 2341.30 | 2340.83 | 1594.59 |
| Symmetric stretch | 3685.00 | 3685.17 | 3656.65 |
| Antisymmetric stretch | 3735.90 | 3736.14 | 3755.79 |

The trajectory reproduces the force field's frequencies. The predicted bend is about 747 cm⁻¹ above the gas-phase fundamental compiled in the [NIST Chemistry WebBook](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=1A8F&Units=CAL). The example uses the flexible terms of [OpenMM tip3p.xml](../mechanics/include/molecular_science/mechanics/water.hpp). Its harmonic parameters, fixed charges and classical dynamics limit comparisons to measured spectra. The reported peak bins are spaced by 2.04 cm⁻¹, with a native frequency scale of 4.07 cm⁻¹ before taper broadening. The table gives bin locations, with no sub-bin precision claim. An isolated, selectively excited molecule has no bulk temperature or volume here, so only relative intensity is shown.

## Using saved frames

```cpp
#include <molecular_science/spectra/vibrational.hpp>
#include <iostream>

void analyse(std::span<const molecular_science::dynamics::State> frames,
             std::vector<double> charges) {
  using namespace molecular_science::spectra;
  FixedChargeTrajectory trace(std::move(charges));  // elementary charges
  for (const auto& state : frames) trace.append(state);
  const Sampling options{trace.dt_ps(), 4096, 2048, Taper::hann, true, 4500};
  const auto v = velocity_spectrum(trace.velocities(), trace.masses(), options, true);
  const auto dos = v.normalized_density();
  const auto ir = charge_current_spectrum(trace.velocities(), trace.charges(), options);
  const auto mu = dipole_spectrum(trace.dipoles(), options);
  for (std::size_t k = 0; k < dos.size(); ++k)
    std::cout << v.wavenumber[k] << ' ' << dos[k] << ' '
              << ir.current_density[k] << ' ' << mu.current_density[k] << '\n';
}
```

The example needs at least 4,096 frames. `FixedChargeTrajectory::append` can also be called by the integration observer. It checks the time grid and masses and keeps velocities and cell dipoles. For fixed charges give a neutral cell, constant atom order and **unwrapped** positions in nm with velocities in nm/ps. Wrapping a single charge across a boundary introduces a false dipole jump. Stored velocities and externally computed dipoles can also go directly to the functions below without a recorder.

- `velocity_spectrum(v,masses,settings,remove_translation)` sums the autocorrelations of √mᵢ times each Cartesian velocity. With masses in Da, lag zero is a weighted estimate of twice the kinetic energy in kJ/mol. The last argument optionally subtracts the instantaneous centre-of-mass velocity and defaults to false. `normalized_density()` returns a unit-area shape. Pass an area such as the number of active modes to scale a vibrational density of states. The interpretation as mode counts assumes adequate thermal sampling and approximately equal energy per mode. Translational diffusion, rotations, constraints and unequally populated modes affect this interpretation.
- `dipole_spectrum(m,settings)` takes the total dipole vector in e nm at each time. `current_spectrum(j,settings)` accepts its time derivative in e nm/ps. `charge_current_spectrum(v,q,settings)` constructs that derivative as Σ qᵢvᵢ. Summing **before** correlation keeps cancellation and all cross terms. For time-dependent charges there are additional derivatives. Supply the complete dipole or its derivative in that case.
- Each IR result has `signal`, the spectrum of the supplied observable, and `current_density` in (e nm/ps)² per cm⁻¹. For dipoles this multiplies each spectral density by (2πc ν̃)² with c in cm/ps. Direct and differentiated estimates can differ because of finite windows, sampled trajectories, high-frequency noise and integrator error. Prefer velocities if the charges are fixed.
- `ir.alpha_times_index(kelvin,volume_nm3)` returns n(ω)α(ω) in cm⁻¹ under the equilibrium, isotropic classical approximation below. Divide by an independently known real refractive index to obtain the absorption coefficient. This requires a stationary representative sample at fixed volume with physical intensity units.

## Sampling, correlation and normalization

`Sampling{dt_ps,segment,hop,taper,demean,required_cm}` specifies the interval **between saved frames**, segment length L, stride between segments, taper, mean removal and highest required wavenumber. Zero lengths default to the entire record for L and floor(L/2) for the stride. Each segment has at least four samples. Complete segments contribute equally. `segments`, `hop` and `unused` report the resulting count, stride and trailing samples.

The Nyquist wavenumber is 1/(2c Δt) with c = 0.0299792458 cm/ps. A positive `required_cm` enforces a strict margin above that value of interest. The default zero leaves frequency selection to the caller. Undersampling a 4,000 cm⁻¹ oscillation at a sampling wavenumber of 6,000 cm⁻¹ produces a false 2,000 cm⁻¹ line. Recording slowly can fold modes above the desired band into it. Resolve those modes or low-pass filter before subsampling. The guard cannot detect aliases already present in supplied samples.

The estimator uses [Welch's averaging](https://doi.org/10.1109/TAU.1967.1161901), Calx FFTs and a periodic Hann taper by default. The rectangular taper gives narrower main lobes but more remote leakage. Demeaning each channel of every segment suppresses static offsets and can attenuate real low-frequency power. Overlapping periodograms are correlated. Shorter segments average more estimates at the cost of spectral resolution. Check convergence with trajectory length, taper, sampling rate and segment length. Strong thermostats can themselves alter the dynamics.

For each real scalar channel x after optional demeaning, define yⱼ = wⱼ xⱼ and W = Σ wⱼ². The autocorrelation at lag ℓ is Σ yⱼ yⱼ₊ℓ / W, summed only over valid pairs. It is tapered and biased toward zero at long lags. Sum over channels and average over segments. An inverse FFT of squared transform magnitudes returns these linear lags after zero-padding to 2L. The same magnitudes yield the one-sided density

```text
ν̃ₖ = k / (2 L c Δt)                 k = 0, …, L
Pₖ = mₖ c Δt |FFT(y)ₖ|² / W          mₖ = 2 interior, 1 at DC and Nyquist
```

`correlation[i]` is at i Δt ps. Summing `density[k] * spacing_cm` over the entire grid gives `correlation[0]`, with no extra endpoint weighting. Padding refines the plotted grid while the segment duration and taper determine resolving power. `normalized_density` rejects zero integrated power.

For absorption, take the classical correlation as an approximation to the Kubo-transformed dipole-derivative correlation. In [Benson, Trenins and Althorpe, equations 2 and 7](https://api.repository.cam.ac.uk/server/api/core/bitstreams/994ec9ef-2a77-4346-9079-0a8860ea7820/content#page=3), the transform includes 1/(2π). In the two-sided per-Hz convention without that prefactor,

```text
S(f) = ∫ ⟨J(0) · J(t)⟩ exp(−2π i f t) dt
n α [m⁻¹] = S(f) / (6 ε₀ c V kB T)
```

J is the total dipole derivative in C m/s. The code divides by the one-sided multiplicity and c in cm/s to convert density per cm⁻¹ to density per Hz, converts the current unit, then uses SI quantities and returns cm⁻¹. The vacuum permittivity is from [CODATA 2022](https://physics.nist.gov/cuu/pdf/JPCRD2022CODATA.pdf). An absolute scale alone does not resolve quantum nuclear effects, missing polarization or limited sampling.

## Evidence and developments

[check_spectra.cpp](tests/check_spectra.cpp) checks every lag against direct NumPy correlation and every bin against a two-sided SciPy Welch calculation in SI units. It exercises mass and charge weighting, translation removal, a known alias, endpoint multiplicities, overlap and discarded tails. For water it checks energy stability, all three velocity and IR bands and agreement between dipole and direct-current intensities. [make_reference.py](tests/fixtures/make_reference.py) regenerates the compact fixture with NumPy, SciPy 1.15.3 and OpenMM 8.6.1. The water reference diagonalizes a mass-weighted Hessian from independent finite differences of OpenMM Reference forces. The C++ checks run offline.

A [mass-weighted velocity autocorrelation](https://doi.org/10.1021/acs.jctc.9b00703) provides a motion spectrum. Inferring experimental line strengths also requires a good model of the changing dipole. Recent options include [equivariant atomic polar tensors learned from clusters](https://doi.org/10.1021/acs.jctc.5c00420) and [multivalued polarization for periodic systems](https://arxiv.org/abs/2502.02413) in 2025. A [2026 multiscale approach](https://doi.org/10.1021/acs.jctc.5c01959) models environmental configurations, forces and dipoles for solvated molecules. Such models could supply the time series here. Training those models, path-integral dynamics, Raman polarizability spectra, and instrument response are outside this module.
