# Editorial Source Record

Prepared for *Noetarium Links Chemistry and Astronomy Through Molecular Spectra*, 18 December 2026, Asia/Tokyo.

## Review boundary

The earlier 18 December article about GW150914 ends at `ee004116e2a7d771e2a1ad89f634f534178183fe`. GitHub advertised the new tip of `chemistry-waves` as `204990792da5f3cf936688304b1da08ef869b34c`. The earlier commit is its ancestor. The 27 additional commits run from 15:18 to 18:57 JST. They include seventeen chemistry stages, two astrochemistry stages, five astronomy stages and three documentation or correction commits. The branch contains draft scientific software.

| Commit | Change |
| --- | --- |
| `913048fad5eb94a1fbe24294b4f70dca78b4ba96` | Chemistry 1 · Molecular coordinates and vibrational energies |
| `e01b0330831486362e8a2b341d258749c48a5635` | Chemistry 2 · Propagate and measure molecular trajectories |
| `7b8a5f28864d884489fbb3ba0249b383ae860eac` | Chemistry 3 · Classical interactions and periodic electrostatics |
| `9bd8941551311c734a48b2c77ae68754626f5aca` | Chemistry 4 · Estimate free energies and nuclear quantum corrections |
| `f0227e609dd6f01d6fa561491c86671b2bec7a59` | Chemistry 5 · Molecular orbital energies and electron correlation |
| `861810f433ce7a8d0b858da12c1804b3b55ce373` | Chemistry 6 · Thermal corrections and reacting gas mixtures |
| `318ac96f673969630bc9bcebbeb0c0d984153628` | Chemistry 7 · Density functional and fitted potential energies |
| `5947b186fb9c001c03f3b875c33dd04029552ebb` | Chemistry 8 · Establish solution chemistry and electrochemistry |
| `d1cd00a0d3619ea8119a9c093e4114a4615231f4` | Chemistry 9 · Resolve extreme numerical scales |
| `f86c5d6c9a604a7774d9e5cbd7a0300549eb38ba` | Chemistry 10 · Link electronic forces, trajectories and saddle searches |
| `092c1122a85fc37b79fb499cf310dc6877a67a63` | Chemistry 11 · Calculate energies from XYZ files and reproduce five experiments |
| `1f6324e7cb7d6cfd44c493356ca9b0cd1f1ffd7f` | Chemistry 12 · Couple balanced molecular mechanisms to gas thermochemistry |
| `b01f56438623372de2c34fb5e4e931c93832f925` | Survey computational chemistry methods and document their validation |
| `dfe28f4918e11aff9ab93f32be173e7639961a4e` | Astrochemistry 1 · Connect rotational excitation to interstellar line brightness |
| `120f55b9813440324ddb908e7946ca4a3ade0c54` | Astronomy F · Fit late expansion with uncalibrated distance probes |
| `24be922ae815482452a473c25dbcdcabf0915efc` | Chemistry 13 · Compute periodic energies and forces with particle mesh Ewald |
| `fd56a8ee81caf4a5243c52a33952f99a044b79e7` | Chemistry 14 · Calculate open-shell energies, spin and analytic UHF forces |
| `8d14b605fd1a7ec07e92d1955a975b4387768fa7` | Astrochemistry 2 · Measure line fluxes and fit microwave cooling |
| `ae59d8ded2253a9835862e6f56545a0370a61c43` | Chemistry 15 · Couple electrode reactions to diffusion and charging |
| `a8958788b0b535fd7367ea79c42d327ef4d478ca` | Astronomy G · Infer the expansion rate with bright standard sirens |
| `63dbc9483ff7aa98f18bbceb1e18a70ddbc9946b` | Astronomy H · Measure closure quantities and reconstruct calibrated radio skies |
| `100cdc77562e10ceb986fb1f2054176b2d999c0b` | Astronomy I · Recover stellar velocities from broadened spectra |
| `6fd68e1244c77b7bb85014d28c98ff1b7022a2c4` | Chemistry 16 · Exchange replicas and resolve uncertainty across temperatures |
| `ccc9331951d0f34485dcd52d41a6840cb9ba9a12` | Astronomy J · Compute neutral hydrogen spin temperature and 21 cm brightness |
| `d71904f0eb0623e89e0a473ca8df214030e1dd9d` | Chemistry 17 · Resolve vibration and infrared spectra from molecular trajectories |
| `0dd2cb7151edc9b9f38068c3c50dcbdfb9a5144e` | Reject degenerate spectral fits, disconnected levels and energy overflow |
| `204990792da5f3cf936688304b1da08ef869b34c` | Survey the twelve extensions and publish nine reproducible gallery figures |

The [release record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/development/release-notes/2026-12-18.md), [method survey](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/docs/chemistry-and-astronomy.md) and [gallery](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/docs/gallery.md) document the update. The article selects worked examples and preserves the distinction between the first five chemistry figures and nine later figures. The survey’s twelve extensions are a subset of the new work.

## Observations and calculations

### Radio contrast and molecular thermometry

The 20 K cloud comes from `docs/gallery-experiments/gas.cpp`. It fixes the CO column at 10¹⁶ cm⁻² and the line width at 2 km/s. Each curve holds the molecular hydrogen density fixed, at 300, 3,000 or 300,000 cm⁻³. The brightness in the figure is the disk average at the source relative to the background. The three curves are positive at redshift 6.30 and negative at 6.35. Equating the background temperature to 20 K gives 20/2.7255 − 1 ≈ 6.338. The crossover depends on the assumed gas temperature. The calculation isolates the influence of the radiation field on excitation and on contrast. [Da Cunha et al.](https://arxiv.org/abs/1302.0844) discuss the role of this background in observations.

The [Leiden CO dataset](https://home.strw.leidenuniv.nl/~moldata/CO.html) supplies molecular information. Its sources include CDMS and JPL spectroscopy and Yang et al. (2010) collision rates for ortho- and para-hydrogen. The project’s `data/registry/lamda-co.json` credits Schöier et al. (2005), van der Tak et al. (2020) and Yang et al. (2010).

Two separate calculations in [the observing notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astrochemistry/lines/observing.md) address thermometry. The first fits the five excitation temperatures in Table 1 of [Noterdaeme et al.](https://arxiv.org/abs/1012.3164). The independent SciPy calculation in `domains/astrochemistry/lines/tests/fixtures/thermometry.py` gave β = −0.01995 with a Δχ² = 1 interval from −0.05149 to 0.01112. Zero corresponds to standard cooling. The fit treats the five estimates as independent and equates the excitation temperature with that of the radiation. The other calculation injects populations in a 60 K cloud at redshift 2.3. The C++ check measured a +0.308868 K bias from omitting collisions, taking the estimate from 8.99415 K to approximately 9.303 K.

### Molecular energies and bulk chemistry

The [XYZ calculator](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/chemistry/examples/README.md) reads one geometry in ångströms and returns JSON. The electronic basis and available operations depend on the selected method. The two H₂ plots compare energies for a common finite basis. The unrestricted solution’s lower energy at large separation comes with a change in spin purity. The crossover near 1.15 Å belongs to this approximation.

The [isolated water example](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/molecular-science/spectra/README.md) uses flexible TIP3P. Its 2,341.30 cm⁻¹ bending peak and the independent OpenMM harmonic result of 2,340.83 cm⁻¹ refer to the same force field. The [NIST gas-phase fundamental](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=800) is 1,594.59 cm⁻¹. The article rounds the two positions separately and the unrounded difference of 746.71 cm⁻¹ to 747. The calculation checks frequencies. Normalised panel heights describe relative spectral weight.

In `domains/chemistry/figures/experiment.cpp`, the one-bar gas mixture starts with one mole each of CO and water vapour. Equilibrium conversions from the replay were 92.13%, 54.51% and 31.85% at 500, 1,000 and 2,000 K. The separate mixture example holds methane and ethane at 220 K. The fluid, restrained double-well samples and temperature exchanges are distinct examples. The exchange sequence describes equilibrium sampling.

`docs/gallery-experiments/energy.cpp` holds the voltage scan rate at 0.1 V/s. From the sampled extrema of the replayed current, peak separations were 59, 85 and 223 mV at transfer rates of 10⁻², 10⁻⁴ and 10⁻⁵ m/s. The impedance panel adds reduced solute, series resistance and double-layer capacitance. The earlier reversible sweep and acid titration are two further calculations.

### Telescope records, distances and early hydrogen

The [Event Horizon Telescope Collaboration release](https://github.com/eventhorizontelescope/2019-D01-01) supplies the 11 April 2017 high band at 229.0707 GHz. The replay and independent NumPy extraction both give 8,058 M87 measurements and 395 simultaneous triples on ALMA → SMT → LMT → ALMA with a seven-sigma cut on each baseline. The unweighted circular mean is 0.91951 rad, or 52.68 degrees. The separate image reconstruction uses three artificial point sources and 78 simulated baselines with known phases. Both calculations are in `docs/gallery-experiments/radio.cpp`.

The [stellar velocity example](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/spectroscopy/README.md) compares HARPS spectra of HD 189733 relative to September 2006. Data credit goes to the ESO Science Archive Facility, programme 072.C-0488(E), DOI 10.18727/archive/33. The example concerns relative shifts. The [distance fit](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/cosmology/distance_likelihood.md) combines DESI DR2 and Pantheon+ in a flat cosmological model with freely fitted scales. Its joint minimum on the plotted grid occurs at a matter fraction of 0.304.

The independent [GW170817 example](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/gravitational_waves/sirens.md) uses 3,952 low-spin LIGO and Virgo distance samples from one neutron star merger, with a historical host-flow estimate of 3,017 ± 166 km/s. The plotted distribution peaks at 70.2 km/s/Mpc for the specified prior. The [21 cm calculation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/cosmology/hydrogen21.md) predicts a minimum of −39.998 mK near 16.327 MHz for the pre-stellar model. This curve is a prediction. The article treats it separately from the radio telescope observations.

## Verification and image delivery

The examples were built in a temporary snapshot exported from the reviewed Git tree and the pinned revisions of calx, morphe, physis, syntaxis and tyche. The seven input files across five data manifests matched their recorded SHA-256 values. The M87 high-band extraction and the GW170817 distance column reproduced the cached inputs. The data manifests in `data/registry/` are `lamda-co.json`, `eht-m87.json`, `desi-dr2-bao.json`, `pantheon-plus.json` and `gw170817-low-spin.json`. The latter three credit DESI Collaboration (2025), Scolnic et al. (2022), Brout et al. (2022) and Abbott et al. (2019). The news package contains the project charts and links to the data sources.

The [chemistry renderer](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/chemistry/figures/README.md) generated five images. The [cross-domain renderer](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/docs/gallery-experiments/README.md) used 13 CSV tables for the other nine. The 14 recreated PNG files matched the committed images byte for byte in this environment. Every unauthenticated public image request returned HTTP 200 with an image/png response and the same digest as the original and local copy.

The 12 selected C++ programs passed 938 checks in this replay. This includes 68 astrochemistry checks, 583 molecular-science checks, 221 astronomy checks and 66 checks of electrode kinetics. The XYZ calculator’s Python examples, numerical comparisons and invalid-input checks passed separately. The wider total of 2,538 checks in 71 programs comes from the project survey. The new replay covers the 12 selected programs and calculator checks.

| Offline copy | Source in the reviewed commit |
| --- | --- |
| `assets/2026-12-18-matter-co.png` | `assets/gallery/matter-co.png` |
| `assets/2026-12-18-matter-water.png` | `assets/gallery/matter-water.png` |
| `assets/2026-12-18-chemistry-bond.png` | `assets/gallery/chemistry-bond.png` |
| `assets/2026-12-18-matter-spin.png` | `assets/gallery/matter-spin.png` |
| `assets/2026-12-18-chemistry-phases.png` | `assets/gallery/chemistry-phases.png` |
| `assets/2026-12-18-chemistry-fluid.png` | `assets/gallery/chemistry-fluid.png` |
| `assets/2026-12-18-chemistry-umbrella.png` | `assets/gallery/chemistry-umbrella.png` |
| `assets/2026-12-18-matter-exchange.png` | `assets/gallery/matter-exchange.png` |
| `assets/2026-12-18-matter-electrode.png` | `assets/gallery/matter-electrode.png` |
| `assets/2026-12-18-chemistry-cells.png` | `assets/gallery/chemistry-cells.png` |
| `assets/2026-12-18-matter-m87.png` | `assets/gallery/matter-m87.png` |
| `assets/2026-12-18-matter-clean.png` | `assets/gallery/matter-clean.png` |
| `assets/2026-12-18-matter-distances.png` | `assets/gallery/matter-distances.png` |
| `assets/2026-12-18-matter-hydrogen.png` | `assets/gallery/matter-hydrogen.png` |

The cover is the cloud calculation. Captions, alternative text, hashes, dimensions and public URLs are in the publishing JSON. The article is prepared for editorial review.
