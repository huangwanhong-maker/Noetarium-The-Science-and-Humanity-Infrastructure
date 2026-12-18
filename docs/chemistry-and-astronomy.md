# From molecular energies to astronomical measurements

*Method survey and implementation record · 18 December 2026*

[Computational chemistry](../domains/chemistry/theory/computational-chemistry.md) and [astronomy, spaceflight and cosmology](../domains/astronomy/theory/methods-survey.md) give the preceding inventories. This extension follows three questions. Which physical quantity is being predicted? Which measurement can constrain it? Which simplification can change the interpretation even when the numerical answer is correct?

The [nine figures](gallery.md#65-from-molecules-to-the-microwave-sky) use the implementations below. The literature selections describe further methods and their tests. The arXiv links identify manuscripts, some of which also have journal versions.

[Subsequent calculations](computational-mathematics-and-fields.md) include pulsar timing, masked polarization spectra, molecular induction and low-rank electronic structure.

[Shape, response and motion](shape-response-and-motion.md) continues the electronic structure, molecular dynamics and equilibrium calculations and adds gravitational phase-space dynamics and geodesic optics.

## 1. Implementation map

These are twelve independently testable additions. The permanent wave numbers continue each domain's earlier sequence.

| Wave | Calculation and output | A discriminating test |
|---|---|---|
| Chemistry 13 | [Particle mesh Ewald](../domains/molecular-science/mesh/) computes periodic Coulomb energy, forces and the dilation virial | Compare with OpenMM at matching grid and interpolation order, then with direct Ewald as resolution increases |
| Chemistry 14 | [Open-shell electronic structure](../domains/molecular-science/open_shell/) and the [XYZ calculator](../domains/chemistry/examples/) give UHF and UMP2 energies, spin diagnostics and forces | PySCF radicals, ions and dissociation of H₂ with opposite orbital rotations |
| Chemistry 15 | [Electrode kinetics](../domains/chemistry/electrochemistry/voltammetry.md) couples charge transfer, diffusion, resistance and capacitance | Compare small harmonic forcing with complex impedance at two types of outer boundary |
| Chemistry 16 | [Replica exchange](../domains/molecular-science/exchange/) estimates temperature-dependent equilibrium populations and their uncertainty | Compare with quadrature and remove a block that provides the only overlap between states |
| Chemistry 17 | [Trajectory spectroscopy](../domains/molecular-science/spectra/) resolves vibrational power and infrared response | Compare time and frequency integrals, a separate Fourier implementation and the mechanical Hessian |
| Astrochemistry 1 | [Rotational excitation](../domains/astrochemistry/lines/) turns radiative and collision tables into populations, opacities and line profiles | Two-level limits and 36 CO line comparisons against pythonradex |
| Astrochemistry 2 | [Flux and absorption](../domains/astrochemistry/lines/observing.md) includes finite source size, cosmological dimming, correlated level columns and a microwave-temperature fit | Compare analytic disk averaging with integrated chords and recover an injected background with and without collisions |
| Astronomy F | [Expansion history](../domains/astronomy/cosmology/distance_likelihood.md) uses BAO and supernova distances with nuisance parameters fitted out | Compare DESI DR2 and Pantheon+ results with Astropy and SciPy and test coverage with correlated mocks |
| Astronomy G | [Standard sirens](../domains/astronomy/gravitational_waves/sirens.md) constrain H₀ using host velocities and gravitational-wave distances | Reweight an archived GW170817 posterior and check selected mock catalogues with common calibration uncertainty |
| Astronomy H | [Radio interferometry](../domains/astronomy/interferometry/) predicts complex visibilities, forms closures and deconvolves calibrated images | Test gain invariance on a known sky and reproduce triangle statistics on the 2017 M87 data |
| Astronomy I | [Stellar spectroscopy](../domains/astronomy/spectroscopy/) infers relative radial velocity, continuum and profile uncertainty | Compare synthetic injections with known shifts, reject featureless templates, compare two HARPS displacements with the archive pipeline |
| Astronomy J | [Neutral hydrogen](../domains/astronomy/cosmology/hydrogen21.md) computes 21 cm brightness, finite channels and the linear response of large-scale power | Compare the spin temperature with CAMB and check the power response by perturbing density and velocity |

## 2. Molecular energies, motion and thermodynamics

### Electronic state and force accuracy

For a radical, specify electron count and the difference between spin populations. A self-consistent determinant can be stationary in one class of orbital rotations and unstable in another. In the minimal-basis H₂ example, unrestricted rotations lower the energy beyond about 1.15 Å but ⟨S²⟩ subsequently approaches one. The exact singlet has zero. Retain the restricted, unrestricted and small-space full configuration interaction curves together when testing dissociation.

One route beyond these references is spin-adapted correlation in an active space. A [2026 restricted-active-space coupled-cluster proposal](https://arxiv.org/abs/2610.07440) treats open shells and multireference cases together. [Higher-order coupled-cluster implementations](https://arxiv.org/abs/2607.00981) approach a different cost regime. A useful comparison would vary active-space size, basis, symmetry and bond length separately. The current unrestricted MP2 energy can become unreliable near small denominators. Only the UHF surface in this extension has analytic forces.

### Periodicity, machine learning and sampling

Direct Ewald is useful as a small-system reference. Particle mesh methods approximate reciprocal space through charge assignment, a mesh Green function and Fourier transforms. For fixed error the grid, interpolation order, splitting parameter and real-space cutoff interact. Compare forces at the same accuracy and monitor residual force under uniform translation. A [November 2026 kernel-design study](https://arxiv.org/abs/2611.23737) investigates smoother cutoff behaviour and interpolation on coarse grids. Here the implemented options are B-splines and an optional staggered grid.

A low energy error on held-out configurations can coexist with poor long trajectories. [Reference-free checks of interatomic potentials](https://arxiv.org/abs/2610.00585) test invariances and consistency without requiring a new electronic calculation at every point. The [December 2026 MAD-SOL study](https://arxiv.org/abs/2612.26332) tests general and solution-tuned potentials across solvent and ion combinations. Together they suggest two complementary validation sets. Reserve complete compositions and thermodynamic states, then check energy–force consistency, stability, density and pair structure along trajectories. The existing [learned water example](../domains/molecular-science/learned/) remains a local model.

Temperature exchange moves configurations across barriers. It changes which configurations visit a given temperature and interrupts physical trajectories in that slot. For equilibrium estimates, inspect overlap, walker round trips, effective weights and the response to block length. For transport or line spectra, collect uninterrupted trajectories under the intended dynamics. [Generative exchange](https://doi.org/10.1021/acs.jctc.6c01119) changes proposals and requires explicit treatment of their probabilities.

### Vibrations and electrode signals

Mass-weighted velocity power reveals mechanical frequencies. The total charge current also carries interference between atom motions, so peaks have different infrared weights. [Recent multiscale spectroscopy](https://doi.org/10.1021/acs.jctc.5c01959) models environmental forces and dipoles. For the isolated flexible-water check, the predicted bend near 2,341 cm⁻¹ agrees with the same potential's Hessian while the [NIST gas fundamental](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=800) is 1,594.59 cm⁻¹. Refining the Fourier grid cannot repair this model discrepancy.

For electrodes distinguish an instantaneous sample from integrated charge. Compare scan-rate dependence, the step response and small-signal impedance for the same transport law. [Finite-diffusion staircase measurements](https://doi.org/10.1016/j.electacta.2025.146157) and [thin-film permeability models](https://doi.org/10.1016/j.electacta.2025.145666) motivate varying the observation protocol and far boundary. The implemented electrode assumes supporting electrolyte and planar transport. Ion migration, adsorption and concentration-dependent activities require additional equations.

## 3. Spectra and imaging

**Molecular gas.** In LTE the energy levels and degeneracies set the populations at a single temperature. For dilute clouds, collisional and radiative rates compete. Escape probabilities approximate reabsorption. The cloud model requires a column, line width and densities for the specified collision partners. [Leiden's CO tables](https://home.strw.leidenuniv.nl/~moldata/CO.html) distinguish para- and ortho-H₂. [EMAA](https://www.aanda.org/articles/aa/pdf/forth/aa54403-25.pdf) illustrates the continuing work on molecular data. A [2026 exoALMA disk analysis](https://arxiv.org/abs/2602.01620) fits spatial and velocity information together. That class of analysis requires radiative transfer through a structured moving medium, instrumental convolution and comparison in observed channels. A homogeneous line width alone does not identify turbulence.

**Stellar velocities.** Start from a template on a logarithmic wavelength scale, convolve to a common resolution and integrate over the detector pixels. Fit continuum coefficients alongside the Doppler displacement. The likelihood should lose velocity information for a featureless spectrum. [Recent work on joint telluric and stellar modelling](https://doi.org/10.3847/1538-3881/aea69e) treats additional changing features. The two HARPS comparisons check relative shifts of one star. They do not establish an absolute velocity zero point or a planetary detection.

**Interferometry.** Baseline sampling determines which spatial Fourier modes are available. Complex gains can rotate individual phases without affecting an ideal simultaneous closure phase. [Closure-based reconstruction](https://doi.org/10.3847/1538-4357/aab6a8) and [hierarchical Bayesian imaging](https://doi.org/10.3847/1538-4357/ae2749) address missing information and calibration in different ways. Here the real M87 result is a closure statistic. The Högbom CLEAN test has known phases and point sources. A stronger validation for extended or evolving emission would withhold scans, vary station gains and assess predictive residuals on the withheld baselines.

## 4. Cosmology from several observables

| Observable | Leading degeneracy | Sensitivity test |
|---|---|---|
| Molecular rotational temperatures | Collisions and local radiation can imitate a hotter microwave background | Vary collider densities. [Klimenko et al.](https://arxiv.org/abs/2106.00119) use additional atomic and molecular constraints. [A combined cooling-law study](https://arxiv.org/abs/2505.02909) also uses galaxy clusters. The repository example uses five CO temperatures only. |
| Supernovae and BAO | Uncalibrated distances constrain shape. The absolute luminosity, ruler and H₀ remain coupled | Profile the ruler separately per redshift, or allow magnitude drift. A [2026 supernova recalibration analysis](https://academic.oup.com/mnras/article/548/4/stag632/8653925) studies another sample. The illustrative drift term here is a sensitivity test, with no claim of detecting evolving dark energy. |
| Bright standard sirens | Distance, inclination, peculiar velocity, detection and counterpart selection | Divide out the original distance prior. Apply a consistent selection function, check the effective number of draws and marginalize shared calibration once per catalogue. [Einstein Telescope forecasts](https://arxiv.org/abs/2607.20413) explore survey design. The historical GW170817 example is one low-redshift event. |
| Redshifted 21 cm radiation | Heating, ionization, velocity gradients and spin coupling all affect contrast | Compare against pre-stellar gas first. [Lyman-alpha thermal evolution](https://arxiv.org/abs/2506.12827) affects both the spin and kinetic temperatures during cosmic dawn. The baseline here assumes no luminous sources. It does not estimate foreground removal or instrument response. |

The measurements cover different epochs, selection functions and nuisance parameters. A combined likelihood would need a joint model for shared calibration, population assumptions and covariance. The examples keep the likelihoods separate except for the explicitly independent BAO and supernova case.

## 5. Reproducing the checks

The four libraries passed **2,538 numerical checks in 71 programs** in a release build from the committed files and pinned foundation revisions, using the local observational cache. The twelve new programs account for 938 of these checks. The remaining programs exercise existing functionality and added regressions. The XYZ calculator's Python tests run separately.

| Domain | Programs | Checks |
|---|---:|---:|
| [Molecular science](../domains/molecular-science/) | 17 | 1,068 |
| [Chemistry](../domains/chemistry/) | 4 | 146 |
| [Astronomy](../domains/astronomy/) | 48 | 1,256 |
| [Astrochemistry](../domains/astrochemistry/) | 2 | 68 |

Run the commands below from the repository root. See the [gallery instructions](gallery-experiments/) for the five datasets used in the new examples and the [astronomy guide](../domains/astronomy/) for the other optional observations. With an empty cache the test programs print which comparisons were skipped and the number of checks decreases.

```sh
git submodule update --init foundations/calx foundations/morphe foundations/physis foundations/syntaxis foundations/tyche
cmake -S domains/astrochemistry -B build/lines -DCMAKE_BUILD_TYPE=Release -DASTRONOMY_CHECKS=ON -DMOLECULAR_SCIENCE_CHECKS=ON
cmake --build build/lines --parallel 3
ctest --test-dir build/lines -j 3 -V
cmake -S domains/chemistry -B build/chemistry -DCMAKE_BUILD_TYPE=Release -DMOLECULAR_SCIENCE_CHECKS=OFF
cmake --build build/chemistry --parallel 3
ctest --test-dir build/chemistry -V
python domains/chemistry/tests/check_energy.py build/chemistry/chemistry_energy
```

For a shorter rerun of the additions after building, select the twelve programs.

```sh
ctest --test-dir build/lines -V -R 'astrochemistry_|_(mesh|open_shell|exchange|spectra|distance_likelihood|sirens|interferometry|spectroscopy|hydrogen21)$'
ctest --test-dir build/chemistry -V -R voltammetry
```
