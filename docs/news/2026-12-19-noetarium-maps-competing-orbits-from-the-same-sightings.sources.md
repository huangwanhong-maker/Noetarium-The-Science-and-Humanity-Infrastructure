# Editorial Source Record

Prepared for *Noetarium Maps Competing Orbits from the Same Sightings*, 19 December 2026, Asia/Tokyo.

## Review boundary

The preceding article on flower spirals ends at `88e66f26858426cd15e5748a1525444e32846c35`. The verified tip of `chemistry-waves` was `288c8105d97d29702639ad2fef37070c04523a42`. The ten additional commits span 23:25 JST on 18 December to 00:15 JST on 19 December. The article covers the astronomy work and all six figures in `docs/gallery.md` sections 63.7–63.12. The two daily release notes and `domains/astronomy/theory/methods-survey.md` describe the broader changes.

| Commit | Change |
| --- | --- |
| `260160a389bc024b82630eb402484936f82ae09e` | Isolate the external contribution to diatomic gas thermodynamics |
| `df412ca8403b3d6218c24e0773d61a772d8de2e6` | Pin compensated hyperbolic areas and the portable gravity check |
| `d21e86aa7782e23db990e01a1105dbc1cf2f454f` | Prove bilateral landmark and sign test identities |
| `eb6b8ad85d8e43769f633fb261cda92747359576` | Record reproducible checks and update the computational chemistry inventory |
| `9ba9c031555e9e05e41586cd70ce6b473daf2ccf` | Clarify matrix elements and norms in the verification guides |
| `12d0a17a9e054e78777e5bca2d8c621f8b1cab00` | Enable developmental biology checks in the repository build |
| `d36ca52905a3a77815efb57168435e0a99ef19a5` | Trace dispersed radio pulses through the cosmic electron column |
| `b2ba69fec7fc0398cd3dc6d5a2ee988e1bd18b82` | Resolve orbit branches, stellar mode assignments and acoustic displacements |
| `613dcf03099edbe4f4124e7a72efdf1fa2237a83` | Test expansion geometry with correlated acoustic distances |
| `288c8105d97d29702639ad2fef37070c04523a42` | Illustrate six astronomy experiments and extend the methods survey |

The first six commits also update the rotational and vibrational gas calculations, the Physis foundation, formal proofs for bilateral landmark data, the chemistry inventory, verification guides and the registration of developmental biology checks in the repository build. The reflection, variance and sign-test identities in `formal/lean/Noetarium/Mathematics/FiniteCertificates.lean` support the previous article’s leaf example.

## Observations and calculations

### Sky position and stellar rotation

`docs/gallery-experiments/starlight.cpp` supplies both models. The orbit example in `domains/astronomy/astrometry/orbit_determination.md` puts the observer on a circular orbit of radius 1 au and generates the sightings from an inclined circle of radius 1.55 au. The observer measures directions at days −15.69576, 0 and +15.69576. Both Kepler solutions incorporate light travel time. The day-zero ranges from the observer in `branches.csv` are 0.44442235 and 1.11926559 au. The more distant branch generated the data. The forecast positions at day 67 differ by 5.36064° on the sphere. The table contains three observations and a forecast. The comparison concerns fit quality alone.

`domains/astronomy/stars/asteroseismology.md` explains the mixed-mode model. The 62 dipole frequencies span a window of 79–124 microhertz. Ordinary period gaps in `gaps.csv` range from 54.57 to 78.57 seconds. The model’s stretching prescription restores its imposed 79.32-second spacing. The core rotates at 120 nanohertz in both versions and the envelope at 120 or 20 nanohertz. `mixed.csv` records adjacent rotational splittings. The article links [Mosser and colleagues on mixed modes observed with Kepler](https://arxiv.org/abs/1203.0689) for context. The plotted star is synthetic.

### Radio pulses and sample selection

`docs/gallery-experiments/skies.cpp` and `domains/astronomy/cosmology/dispersion.md` specify an 8 ms rectangular pulse with dispersion measure 75 pc cm⁻³ and a start of 35 ms at 1.65 GHz. The inverse-square frequency law gives a delay of 184.79 ms at 1.02 GHz relative to the highest frequency. Three of the 64 channels and two time bins are masked. Of 19,481 trial combinations in `scores.csv`, the maximum occurs at the input start and dispersion. Its local signal-to-noise ratio of 44.77 describes that template. A false-alarm calculation would require calibrating the search.

The electron-column calculation assumes a diffuse fraction of 0.84. Half of the total dispersion to redshift 12 accumulates by redshift 3.03 and half of the optical depth by 4.63. The separate population model uses a redshift of 0.65 and accepts extragalactic dispersion from 500 to 850 pc cm⁻³. `selection.csv` gives a retained fraction of 0.71729651. Its selected density integrates to one after conditioning on the cut.

### Matter distribution and the expansion test

`docs/gallery-experiments/reconstruction.cpp` and `domains/astronomy/large_scale_structure/reconstruction.md` use paired periodic simulations with the same initial phases, one with an acoustic feature at 146 Mpc. Each cube spans 512 Mpc with 64³ particles. The algorithm estimates displacements with 14 Mpc smoothing and shifts both the tracers and a uniform reference sample. Equal weighting across the 26 populated bands in `acoustic.csv` gives mean correlations of 0.77774649 and 0.98187447. The root mean square error of the oscillatory to smooth power ratio falls from 3.309 to 0.370 percentage points. The regression test uses a coarser band selection.

The final panel uses the [DESI Collaboration’s second data release, paper II](https://arxiv.org/abs/2503.14738). The cached means and 13 × 13 covariance distributed through Cobaya matched the sizes and SHA-256 digests in `data/registry/desi-dr2-bao.json`. The fit takes the paired transverse and radial measurements at redshifts 0.510, 0.706, 0.934, 1.321, 1.484 and 2.33. The isotropic measurement at 0.295 falls outside this selection. The preceding simulated fields are independent of these measurements.

`domains/astronomy/cosmology/expansion.md` defines the flat-geometry residual as the redshift derivative of the transverse comoving distance minus the Hubble distance, in units of the sound horizon. In `geometry.csv` at redshift one, the squared exponential model gives −0.36008 ± 0.63212 and the Matérn 5/2 model gives −0.21142 ± 1.64628. The standard deviations differ by a factor of 2.60. Each fit holds both residual amplitudes at 2 and the correlation length at 0.65. The uncertainty is pointwise and conditional on the chosen prior. These are Noetarium’s fits to the DESI data.

## Verification and image delivery

A temporary export of the reviewed revision used its pinned Calx, Morphe, Physis, Syntaxis and Tyche modules. The selected C++ programs passed under CTest with an empty cache and with the available local references. Both columns count checks in separate runs of the same programs. The cache enables 36 additional DESI comparisons. The tests below cover the changed areas.

| Area | Programs | Empty cache | Local data |
| --- | ---: | ---: | ---: |
| Astronomy | 6 | 430 | 466 |
| Developmental biology | 7 | 409 | 409 |
| Diatomic thermochemistry | 1 | 80 | 80 |
| Hyperbolic geometry | 1 | 45 | 45 |
| Total | 15 | 964 | 1000 |

The five Python reference scripts for orbit determination, asteroseismology, dispersion, acoustic reconstruction and expansion ran successfully. The expansion reference reproduced the two means and standard deviations quoted above. Lean checked the four mathematical certificate modules and audited 112 theorem declarations including generated lemmas.

The three figure generators and rendering scripts in `docs/gallery-experiments` reproduced all six PNGs. Unauthenticated requests to the public URLs pinned at the reviewed commit returned HTTP 200 with content type `image/png`. Each downloaded image matched the committed file, local news copy and fresh rendering byte for byte.

| News copy | Committed original |
| --- | --- |
| `assets/2026-12-19-matter-orbit-branches.png` | `assets/gallery/matter-orbit-branches.png` |
| `assets/2026-12-19-matter-mixed-modes.png` | `assets/gallery/matter-mixed-modes.png` |
| `assets/2026-12-19-matter-burst.png` | `assets/gallery/matter-burst.png` |
| `assets/2026-12-19-matter-electron-column.png` | `assets/gallery/matter-electron-column.png` |
| `assets/2026-12-19-matter-reconstruction.png` | `assets/gallery/matter-reconstruction.png` |
| `assets/2026-12-19-matter-expansion.png` | `assets/gallery/matter-expansion.png` |

The cover shows the competing orbits. The publishing JSON records the public URLs, hashes, dimensions, alternative text and captions. The article is prepared for editorial review.
