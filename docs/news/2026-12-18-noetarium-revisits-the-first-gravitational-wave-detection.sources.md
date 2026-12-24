# Editorial Source Record

Prepared on 18 December 2026 in Tokyo for *Noetarium Revisits the First Gravitational Wave Detection*.

## Pushed revisions

The 17 December article ended at `12e013f3c85d3d0abfd5753f12eacc6f5d4a5641`. The new article covers the 19 commits through `ee004116e2a7d771e2a1ad89f634f534178183fe`. During preparation, GitHub advertised the former as the tip of `main` and the latter as the tip of `astronomy-waves`. The article links to the immutable snapshot of that development branch. The research tools have draft status.

| Commit | Pushed work |
| --- | --- |
| `460a488d89a260f85afc0c3e3c9680ec4fb97c29` | W0 · Integrate stellar structure and nuclear burning |
| `0abb2af1703d0a4a21169811c5a2fedef32c0e16` | W1 · Fit tangent plates and astrometric orbits |
| `5cab3380efbca054289d48ae6175b479758efbed` | W2 · Infer distances and velocities from signed parallaxes |
| `65dc9746e362afb49cb42bb2b40c72a448822b1a` | W3 · Resolve resonances and their frequencies |
| `f241252b5a1aa452c9ef4fde18f29df1e08ae28d` | W4 · Evolve hierarchical triples |
| `101665697f3fbef6e2e08b76ab768b4a34106afc` | W5 · Track a cislunar orbit with feedback |
| `ee94d3775a4ce58b7b82841308d7d20cab62ee23` | W6 · Design variable-mass low-thrust transfers |
| `3847e1d3dbb0607dc875b1f663a99010369567ec` | W7 · Connect astrometric scans to Galactic orbits |
| `f1ad3c5de4ad1bd707a6466873046ec7c644fca7` | W8 · Sample and evolve stellar clusters |
| `b28fb9ac54ed12adbcc5c5d712db2bea928adf6c` | W9 · Compute radial stellar oscillations |
| `db8f86c70a4ef57b77a4468b9b0b1add10e2bb05` | W10 · Measure galaxy clustering in redshift space |
| `af057dd648d97d4d17e8f4692cd7bd78b2a70695` | W11 · Project matter spectra into cosmic shear |
| `5ddaf290f88973ffa5cf710242340001450f8759` | W12 · Infer a sky direction with a gravitational-wave network |
| `cec781354a10e85bcbe47ace506e095a3acdd5bc` | Map the astronomy infrastructure and illustrate co-orbital motion |
| `41abace59e5e3f8bb3ee780e31ccb6b3791005e6` | A · Measure an unlabelled field and fit a companion in three observables |
| `ee716a32c06c5c3858c4abb47550cd4aa9ac2624` | B · Infer a short arc and recover from missed manoeuvres |
| `3d5e14b3865757d855e77543d9ce5a8e68d33674` | C · Compare stellar tracks, interacting binaries and stellar populations |
| `901a9327fc460d895cfe0cd97cc26d84eec11290` | D · Connect masked galaxy catalogues to joint shear spectra |
| `ee004116e2a7d771e2a1ad89f634f534178183fe` | E · Combine relativistic templates and detector measurements |

The primary overview is [the 18 December release record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/development/release-notes/2026-12-18.md). The [methods survey](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/theory/methods-survey.md) groups 51 method families. The article follows worked examples from the push. The survey count includes earlier methods. Other additions include hierarchical triples, low-thrust transfers, short-arc orbit inference, cluster encounters, galaxy pair counts and detector calibration.

## Source and replay checks

Source references below use the reviewed commit. The six C++ gallery programs were compiled in a temporary build directory and run locally. Their CSV output provided numerical cross-checks for this article. The local checkout has additional build configuration and foundation changes. The replay checks the figures in that environment. Public image files come directly from the pinned Git objects. The examples and numerical checks cover a subset of the project’s tests.

### Two-detector timing

The [Gravitational Wave Open Science Center](https://gwosc.org/eventapi/html/GWTC-1-confident/GW150914/v3/) provides the 32-second Hanford and Livingston records. Both uncompressed input files matched the SHA-256 values in `data/registry/gwosc-gw150914.json`. Data credit goes to GWOSC (LIGO, Virgo and KAGRA), CC BY 4.0, with the filtering and visualisation by Noetarium. The [discovery paper](https://arxiv.org/abs/1602.03837) establishes the historical event and the interpretation as a binary black hole merger. The [open-data paper](https://doi.org/10.1016/j.softx.2021.100658) describes the observing runs.

`domains/astronomy/gravitational_waves/coherent.md`, `tests/event.hpp` and `figure_coherent.cpp` specify the scan. At 4,096 samples per second, the software filters the two channels with a single nonspinning template over 20 to 600 Hz. It searches a known window and retains the best joint fit for each delay. The largest score across 101 rows was 23.9021409661 at a Hanford-minus-Livingston delay of 7.00899230659 ms. This is a replay of a known signal. The score describes a fit on a grid. It provides neither a detection false-alarm probability nor a sky posterior.

### Transit follow-up and stellar positions

`domains/astronomy/astrometry/followup.md` and `tests/check_followup.cpp` document six synthetic conditions, with 1,600 null light curves per condition. The ranges use the published seeded table. The local rule flags 241 to 336 cases per condition and the global rule flags 68 to 90. Division by 1,600 gives 15.0625% to 21% and 4.25% to 5.625%, respectively. The article keeps the rounding of the source. The seven predictions are correlated. The simulation omits correlated stellar variability and instrument systematics. The results concern a separate experiment from the previous news item’s Kepler tests.

`joint_orbit.md` describes refinement of a candidate orbit from along-scan position, radial velocity and flux measurements with assumed stellar properties. `imaging.md`, `figure_imaging.cpp` and `tests/field.hpp` describe the artificial exposure. The replay yielded eleven reference matches and a separate twelfth star with offsets of −0.003365 and −0.013903 pixel. The Euclidean error was 0.01430 pixel for this one star.

### Stellar models and populations

`domains/navigation/frames/tests/check_stellar_orbit.cpp` links stellar measurements to a Galactic model. `domains/astronomy/stellar_dynamics/README.md` describes the fixed spherical field and the orbital weighting. `figure_populations.cpp` gives three distributions with the same total tracer number. The reported central concentration refers to the plotted radial range.

`domains/astronomy/stars/tracks.md` compares stars of initial masses 0.8, 1.0 and 1.2 solar masses at 4.57 billion years with MIST v1.2. For the solar-mass case, the luminosity difference relative to MIST is about 8.5% from 1.0125 and 1.1066 in solar units. The comparison includes differences in input physics and age conventions. The stellar evolution runs and transit trials are reported from the committed documentation.

### Weak lensing and mock skies

`domains/astronomy/large_scale_structure/survey.md` distinguishes a survey footprint from a prediction for the underlying sky. For the example in `figure_lensing.cpp`, including alignments lowers the model shape spectrum by about 4.0% to 5.5% and the galaxy–shape cross-spectrum by about 2.1% to 2.4%. These shifts depend on the chosen model.

The coverage test in `tests/check_joint_lensing.cpp` estimates one shared covariance amplitude from 256 independent modes of two Gaussian fields. A separate calculation used the replayed spectrum at multipole 300, `tests/fixtures/mock-spectra.txt` and chi-square quantiles with 512 degrees of freedom. Comparing the resulting intervals with `tests/fixtures/mock-reveal.txt` reproduced 488 of 512, or 95.31%. The denominator counts simulated skies. The article confines the coverage result to that experiment.

### Shared orbits and missed manoeuvres

`domains/astronomy/figures/resonance.cpp` follows three families over 96 planetary periods in a rotating frame. The quasi-satellite is in orbit around the star. `domains/navigation/cislunar/constrained.md` and `figure_constrained.cpp` specify exact state feedback, 24 correction opportunities, a four-step planning horizon and caps of 3 mm/s per burn and 12 mm/s in total.

In the replay the first checkpoint errors were 423.26 m and 543.04 m. After 11.70366 days they were 0.154 m and 0.268 m. Summed impulse magnitudes were 6.93581 and 10.43858 mm/s. A separate test in `tests/check_constrained.cpp` flags a 525 m corridor violation at a checkpoint in the missed-burn case. That diagnostic is separate from the plotted controller’s limits. These are idealised trajectories.

## Image delivery

The article embeds all six figures as public HTTPS URLs under `raw.githubusercontent.com`, pinned to the reviewed commit. Each unauthenticated download returned HTTP 200 and `image/png`. The SHA-256 digest for each matched its committed source and offline copy. Dimensions are 1,890 × 1,064 pixels. The publishing record includes the URLs, hashes, byte counts, alternative text and captions. The chart for GW150914 is the cover.

| Offline copy | Original Git path |
| --- | --- |
| `assets/2026-12-18-astronomy-coherent.png` | `assets/gallery/astronomy-coherent.png` |
| `assets/2026-12-18-astronomy-imaging.png` | `assets/gallery/astronomy-imaging.png` |
| `assets/2026-12-18-astronomy-populations.png` | `assets/gallery/astronomy-populations.png` |
| `assets/2026-12-18-astronomy-lensing.png` | `assets/gallery/astronomy-lensing.png` |
| `assets/2026-12-18-astronomy-resonance.png` | `assets/gallery/astronomy-resonance.png` |
| `assets/2026-12-18-astronomy-constrained.png` | `assets/gallery/astronomy-constrained.png` |

The [gallery instructions](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/figures/README.md) give the build commands and data requirements. The article and its publishing metadata are prepared for editorial review.
