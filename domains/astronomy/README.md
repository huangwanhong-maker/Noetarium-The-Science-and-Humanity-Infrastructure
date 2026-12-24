# astronomy

*Status: draft. Field, height 2.* Positions, orbits, stellar physics, gravitational radiation and the large-scale universe.

Start with the [inventory, method survey and implementation waves](theory/methods-survey.md). It identifies the main libraries and data products, distinguishes existing implementations from recent work and lists the remaining research questions. Spacecraft trajectories and mission design are in [navigation](../navigation/).

Explore the [twelve gallery examples](../../docs/gallery.md#63-astronomy-and-spaceflight) or go directly to [measuring stars in images](astrometry/imaging.md), [stellar tracks](stars/tracks.md), [stellar dynamics](stellar_dynamics/), [galaxy surveys and lensing](large_scale_structure/survey.md) and [coherent gravitational-wave inference](gravitational_waves/coherent.md).

## 1. Scope

| Module | Scope | Status |
|---|---|---|
| `ephemerides` | An evaluator for the JPL DE format (SPK); the bodies of the Solar System; osculating orbits; small bodies | draft (JavaScript: `spk.js`, `bodies.js`, `kepler.js`; C++: DAF files, SPK segments of types 2 and 3 summed to the common centre of target and observer, NAIF's binary PCK of type 2; held to JPL Horizons) |
| `positional` | Apparent places, the celestial sphere, rising, transit and setting; the Sun seen from the Earth | draft (JavaScript: `sky.js`, `sun.js`) |
| `rotation` | The IAU rotation models of the Sun, the Moon and the planets (Archinal et al. 2018) | draft (JavaScript: `rotation.js`; C++: the IAU models, and the Moon's principal-axes and mean-Earth frames of DE440 from NAIF's PCK and frame kernel, held to NAIF's worked example to 0.44 m) |
| `galaxies` | The supergalactic frame, tidal indices and groups of galaxies | draft (JavaScript: `galaxies.js`) |
| `transits` | Planets crossing their stars: the geometry and the light of a transit; a light curve read and flattened; the search for periodic dips whose events agree, held to nulls made from the star's own light; what a planet would not do (nine tests, each failure with its reason); and what the search misses, measured by planets put into the light | draft (C++: `geometry.hpp`, `light.hpp`, `light_curve.hpp`, `search.hpp`, `vetting.hpp`, `injection.hpp`; [ADR 0249](../../development/decisions/0249-planets-crossing-their-stars.md), proposed) |
| [`transit_inference`](transit_inference/) | Eccentric transit fitting with finite exposures, correlated stellar noise, limb-darkening uncertainty and [Kepler observations of TrES-2b](transit_inference/kepler.md) | draft (C++) |
| `stars` | [Stellar evolution](stars/include/astronomy/stars/evolution.hpp), [tracks and binaries](stars/tracks.md), [radial pulsations](stars/pulsations.md), [mixed modes and core rotation](stars/asteroseismology.md), the grey surface of a star, its temperature and the darkening of its limb as a law that transits take; what is left of stars: white dwarfs of the degenerate electron gas, Newtonian and relativistic, with Chandrasekhar's mass and the heaviest relativistic one; neutron stars on Read et al.'s (2009) piecewise polytropes, all 34 fits of their Table III, with their heaviest stars, radii, redshifts and speeds of sound | draft (C++: `atmospheres.hpp`, `white_dwarfs.hpp`, `neutron_stars.hpp`, on physis's `radiation`, `thermodynamics` and `gravitation`; ADR 0251, proposed) |
| `black_holes` | [Thin-disc spectra](black_holes/include/astronomy/black_holes/discs.hpp) and the shadows of Kerr black holes on the sky: the angular gravitational radius, the shadow's diameter for any spin and inclination and its range (2√27 to 4(1 + √2) θ_g), and the two imaged holes, M87* and Sgr A*, against their rings | draft (C++: `shadows.hpp`, on physis's `gravitation`; ADR 0251, proposed) |
| [`emission_lines`](emission_lines/) | Joint spectroscopic redshift, gas dispersion and fluxes, blended lines, blind-search calibration and two SDSS spectra | draft (C++) |
| [`photometry`](photometry/) | Image subtraction, point source extraction and uncertainty in time series of stellar fluxes | draft (C++) |
| [`reverberation`](reverberation/) | Optical echoes, shared calibration errors, lag probabilities and held-out Hβ measurements in 13 seasons of NGC 5548 | draft (C++) |
| [`variability`](variability/) | Multiband light curves, exposure-aware harmonic fits, competing periods and search calibration, including a Stripe 82 RR Lyrae star | draft (C++) |
| [`spectroscopy`](spectroscopy/) | Stellar spectra, instrumental broadening, continuum fitting, Doppler velocities and HARPS observations | draft (C++) |
| [`interferometry`](interferometry/) | Complex visibilities, closure measurements, direct synthesis and Högbom CLEAN, including M87 observations | draft (C++) |
| [`high_energy`](high_energy/) | Joint gamma-ray spectra, control regions, energy migration and shared calibration with a five-instrument Crab study | draft (C++) |
| [`localization`](localization/) | Multi-order sky and distance probabilities, overlapping observation fields and repeated visits for GW170817 | draft (C++) |
| [`radial_velocity`](radial_velocity/) | Eccentric Keplerian signals, multiple instruments, exposure integration and correlated stellar activity, with a time split for HD 3651 | draft (C++) |
| [`moving_groups`](moving_groups/) | Stellar group motions, correlated parallaxes, perspective expansion and prediction of Gaia radial velocities in the Pleiades | draft (C++) |
| [`astrometry`](astrometry/) | Detector calibration, catalogue association, tangent plates, along-scan motion, joint orbit fits, [orbits from sky directions](astrometry/orbit_determination.md), follow-up photometry, distances and velocities | draft (C++) |
| [`celestial_dynamics`](celestial_dynamics/) | Resonant angles and coorbital orbits, frequency analysis and the secular evolution of triples | draft (C++) |
| [`stellar_dynamics`](stellar_dynamics/) | Galactic fields, orbits, action-based populations, projected Jeans moments, [phase-space distribution functions](stellar_dynamics/distribution.md), cluster mass spectra and regularized encounters | draft (C++) |
| [`symbolic`](symbolic/) | Symbolic encodings, coupled dynamics, Sitnikov and tidal benchmarks | draft (C++) |
| [`nuclear`](nuclear/include/astronomy/nuclear/) | Nuclides, reaction networks and energy release | draft (C++) |
| [`lensing`](lensing/include/astronomy/lensing/) | Time-delay distances and single and binary microlenses | draft (C++) |
| [`gravitational_waves`](gravitational_waves/network.md) | Coalescence and tidal waveforms, calibrated detector response, timing maps, coherent likelihoods, null projections, [standard sirens](gravitational_waves/sirens.md) and [pulsar timing arrays](gravitational_waves/pulsar_timing.md) | draft (C++) |
| [`stochastic_gw`](stochastic_gw/) | Terrestrial detector overlap, spectral component fits, power-law sensitivity, calibration and upper limits from LVK O1–O4a cross spectra | draft (C++) |
| [`cosmology`](cosmology/include/astronomy/cosmology/) | Expansion, nucleosynthesis, recombination, [neutral hydrogen at 21 cm](cosmology/hydrogen21.md), [fast radio bursts and electron columns](cosmology/dispersion.md), perturbations, matter and microwave spectra, [masked spin correlations](cosmology/spin_spectra.md), particle meshes, haloes, cosmological inference, [uncalibrated BAO and supernova distances](cosmology/distance_likelihood.md) and [expansion consistency tests](cosmology/expansion.md) | draft (C++) |
| [`large_scale_structure`](large_scale_structure/) | Indexed galaxy pairs, angular selection, redshift-space clustering, [acoustic reconstruction](large_scale_structure/reconstruction.md), bispectra, finite-mock likelihoods and joint galaxy and shear spectra | draft (C++) |

## 2. Dependencies

- **Domains:** metrology (time scales and frames); geodesy (the observer's place).
- **Foundations:** physis (mechanics, geometry; radiation's grey atmosphere, gravitation's equilibria and thermodynamics' cold matter for `stars`; gravitation's Kerr orbits for `black_holes`); calx (numerical methods, random streams, threads); tyche (periodic boxes in uneven series, running trends, intervals for a proportion), and morphe beneath it.

## 3. Code

`js/index.js` exports `bodies.js`, `spk.js`, `kepler.js`, `rotation.js`, `sky.js`, `sun.js` and `galaxies.js`. Reading the ephemeris kernel is the domain's part; fetching it is the application's.

The checks, against JPL Horizons, Meeus, Tully (2015) and Karachentsev et al. (2013), are run by:

```
node domains/astronomy/tests/run-tests.mjs
```

The ephemeris checks need DE440s (`python data/acquisition/fetch.py jpl-de440s`), and those of the galaxies their catalogues (`tully-2mass-groups`, `ungc`). The reference values are in `tests/fixtures/`, fetched again by `fetch_horizons.py`, `fetch_orientation.py` and `fetch_subsolar.py`.

Each C++ module exports a header-only C++20 target `astronomy::<module>`. For example, link `astronomy::astrometry` to include `<astronomy/astrometry/scans.hpp>`. [ADR 0049](../../development/decisions/0049-the-spacetime-of-the-earth-and-the-moon.md) describes the ephemeris and orientation conventions. The suite compares them against Horizons' states and orientations (`tests/fixtures/horizons.txt`, `orientation.txt`, made by `tests/cpp_fixtures.py`) and NAIF's example of the Moon's frames; the Moon's checks need NAIF's kernels (`python data/acquisition/fetch.py naif-lunar-frames`).

`transits` has 81 checks in four programs: the light lost against quadrature in thirty digits and the durations against closed forms and Kepler-10 b; the flattening on an artificial star whose spots, jumps, pauses and noise are known; the search and every test on stars made to pass it, to fail it or to leave it unasked, a swinging star with a planet and without among them; and the planets put in, near their periods and blind. Those on Kepler-10's own light need it (`python data/products/light_curves.py 11904151`, about 1 MB).

The shadow checks in `black_holes` need no data and cover the parsec, M87*'s θ_g against its paper's, the range of shadows against physis's, and both images' rings against the shadows of their stated masses and distances.

The atmosphere and remnant checks run without external downloads. The grey-atmosphere tests derive the Sun's surface temperature from its nominal effective temperature of 5,772 K, integrate the intensity over the disc and check the depth of a small planet's transit. For a planet one tenth of the stellar radius, a quadratic fit to the limb darkening reproduces the light curve within 12 parts per million. Eddington's linear law gives an error of 105 parts per million.

The white dwarf tests check Chandrasekhar's mass against its closed form, the low-mass limit of M R³ against the n = 3/2 polytrope, the relativistic maximum and the inverse relation. The neutron star tests use all 34 fits in [Table III of Read et al.](stars/tests/fixtures/read2009-table3.txt). They check the crust joins, the maximum mass, its redshift and sound speed, and the properties of a 1.4 M_☉ star for each fit.

### 3.1 Reproducing the C++ waves

Run from the repository root. For a fresh clone, initialize the foundation submodules with `git submodule update --init foundations/calx foundations/morphe foundations/physis foundations/tyche foundations/heuresis`. Building navigation with the astronomy checks enabled exercises both domains and their integration.

```sh
cmake -S domains/navigation -B build/sky -DASTRONOMY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/sky --parallel 4
ctest --test-dir build/sky --output-on-failure
```

To run just the stellar examples, append `-R 'stars_|stellar_|asteroseismology|clusters|populations|encounters'` to the CTest command. Use `ctest --test-dir build/sky -V` to see individual checks and data skips. The [wave index](theory/methods-survey.md#2-implementation-waves) gives the earlier selectors. See [waves K–P](theory/methods-survey.md#6-from-sky-positions-to-expansion-tests) for the six newest checks and their independent references.

The evolution and pulsation tests can use `data/cache/products/stellar-opacities/gs98.opacity`. Build it with `python data/products/stellar_opacities.py` after fetching `stellar-opacities`. The stellar initialization follows a sequence of temperature gradients from the adiabatic seed to full transport. Its [checks](stars/tests/check_evolution.cpp) cover a young one-solar-mass model and the surface boundary. The [track comparison](stars/tracks.md) adds calibration at 4.57 Gyr, mesh refinement and independent ASTEC and MIST benchmarks.

The inference, gravitational-wave and spacecraft tests use cached data where available. See the [registry](../../data/registry/) for `desi-dr2-bao`, `pantheon-plus`, `planck-2018-spectra`, `gwosc-gw150914` and `jpl-de440s`. The [stellar orbit example](../navigation/frames/tests/check_stellar_orbit.cpp) requires no data downloads.

## 4. Notes

- [Methods across astronomy, spaceflight and cosmology](theory/methods-survey.md)
- [Implementation decision 0256](../../development/decisions/0256-astronomy-and-dynamics-methods.md)
- [Relations between galaxies: supergalactic frame, tidal index, Hubble flow](theory/galaxy-relations.md)
- [The subsolar point, the terminator and twilight](theory/subsolar-point-and-twilight.md)
- [Planets crossing their stars](theory/transits.md)
- [The grey surface of a star and its limb](theory/grey-atmospheres.md)
- [What is left of stars](theory/stars.md)
- [The shadows of black holes](theory/black-hole-shadows.md)

## 5. Open Questions

- The Sun is computed twice: from DE440 in `sky.js`, and by the Astronomical Almanac's low-precision theory in `sun.js`, which needs no ephemeris file. `sun.js` also keeps its own sidereal time, where `sky.js` uses metrology's. One position of the Sun, at a declared accuracy, should serve both.
- Transits: the star's image followed during a dip, from the target pixel files, which would refuse an eclipse of a fainter star beside the one looked at; TESS's light curves; transits that come early and late.

## 6. Used By

the navigation bridge (its catalogue of frames); climate (orbital forcing, planned) and tides (planned); the Celestial Atlas, the Earth Atlas and Cosmopoiesis.
