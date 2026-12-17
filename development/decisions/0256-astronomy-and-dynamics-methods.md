# 0256. Astronomy, dynamics and survey observables

- **Status** Proposed
- **Date** 2026-12-18
- **Scope** An implementation in the existing astronomy field and navigation bridge, following [0254](0254-astrodynamics.md). The user requested an infrastructure audit, a method survey and staged implementation. The selection and ordering of the waves are implementation decisions.

## 1. Context

The [inventory and literature survey](../../domains/astronomy/theory/methods-survey.md) records what was present in the working tree. The astronomy README and the CMake targets described different scopes. Several targets, data products and foundation headers already existed as local edits. In particular, the underlying three-body, particle mesh and Boltzmann solvers were usable. The initial stellar-evolution header could neither share a translation unit with the neutron-star header nor produce its default star with the available opacity tables.

The number 0255 is already referenced by the local astronomy build for earlier cosmology, lensing, nuclear and gravitational-wave work. This record leaves that number available.

## 2. Decision

Keep the existing domain dependency order. Maintain the public C++20 header-only target convention and use the numerical libraries already in the down-set. No new dependency between domains is required.

- `astronomy::astrometry` calibrates identified positions and fits motion, orbits and distance-dependent kinematics.
- `astronomy::celestial_dynamics` characterizes resonances and frequencies and evolves hierarchical triples.
- `astronomy::stellar_dynamics` treats stars as tracers in an external field and as a finite self-gravitating system.
- `astronomy::large_scale_structure` links distances and matter spectra to pair statistics, redshift-space observables, mock covariance and cosmic shear.
- `astronomy::stars` now makes the stellar structure headers usable together and supplies radial modes. `astronomy::gravitational_waves` gains network timing and strain projections.
- `navigation::cislunar` and `navigation::interplanetary` own feedback around an ephemeris reference and a segmented powered trajectory. The bridge tests the path from measured stellar motion to a Galactic orbit.

For the initial star the solver continues the gradient from its adiabatic value to the full radiative or convective transport law at fixed initial heating. A failed increment restores the last converged state and halves the increment. Subsequent physical time steps use full transport. The nominal solar gravitational parameter and the common value of G define one solar mass throughout `stars`.

## 3. Alternatives considered

A separate domain would duplicate the clocks, frames and ephemeris interfaces. A foundation-wide change would couple the work to already modified nested repositories. Here the new fields depend only on public foundation interfaces. ESA PyKEP, Astropy, Gaia processing, stellar and survey codes serve as references for method choice or cross-checks. The new C++ components do not need them at runtime.

## 4. Consequences

The [wave table](../../domains/astronomy/theory/methods-survey.md#2-implementation-waves) maps model assumptions and independent checks to the code. The library accepts artificial inputs to keep the principal checks runnable without downloads. Some observational and trajectory comparisons require the data cache. Test output records skipped comparisons.

The results support research and teaching. A controlled orbit under perfect state feedback is an idealization. Stellar models lack full evolutionary calibration. Survey kernels need masks, selection, noise and independent survey comparisons before use for population or cosmological claims. The proposed extensions in the survey remain open.
