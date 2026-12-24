# Editorial Source Record

Prepared for *Noetarium Tests the Effects of Partial Sky Coverage and Missed Photons*, 18 December 2026, Asia/Tokyo.

## Review boundary

The 18 December article on molecular spectra ends at `204990792da5f3cf936688304b1da08ef869b34c`. The GitHub branch `chemistry-waves` advanced to `0ced44fff90990d090bfb9687d3e1435d7541b4b`. The 29 additional commits run from 20:19 to 20:51 JST. The story draws on the project survey in `docs/computational-mathematics-and-fields.md`, the 18 December release notes and selected experiments in the draft scientific software.

| Commit | Change |
| --- | --- |
| `cb5858b1b897116fb267f27447bf13844209eac6` | Evolve scalar fields on discrete spacetimes |
| `7e00690e2ad734f49401d4f1cd88d8a0092a96c9` | Measure gauge energy and charge under Wilson flow |
| `ef747c65f68337e98bf5a7f567cfa52c77d1eeb4` | Add exact polynomial systems and ideal certificates |
| `fa0ee9433bacc4cec307082864586b5252d9ccb0` | Recover operator algebras and counts in open quantum systems |
| `f28cb667f30fe11fb39d25bfac55c6675e23b9f8` | Compute persistent cycles and Steenrod images after Morse reduction |
| `970e9560cb3c98df69ccc97134df55854a856b04` | Fit pulsar timing correlations and compressed NANOGrav spectra |
| `067b8fc756aac16a594fa5e6c8a4fccb08cd2413` | Evaluate arithmetic tensor geometry at finite precision |
| `3892846bb1d6a8891694ed70414998b064624828` | Count roots and compute conformal maps on the projective line |
| `65d90f93f20022a58ef5b62e707906ede00e8ddd` | Compute molecular polarization energies, forces and response |
| `7ebd54739c082fd11c3b03f8096a1ef0a6c65580` | Compare versioned reference coordinate layouts |
| `16ede79b7d3afe0bb35a8171613c199baaaeb2c6` | Simulate interacting scalar fields and check exact free limits |
| `b9ff4e08d554e820a410bdfae579eb926dc3e5cb` | Compute covariant derivatives and conformal changes of tensor fields |
| `51c26e545749de02ead9e59a727936ae24c74b4a` | Test algebraic quartet models from aggregate binary frequencies |
| `87be2f5e21654995604563f81f42709c2e2c27e3` | Check finite algebra, tensor and topology identities in Lean |
| `2c514b3c5fa65dc9645d6781a13072367744ccc4` | Compute exact Lie algebra structure and cohomology |
| `3f40893754164612f3a60367e9ea678cfc4e08a5` | Measure full-sky spin correlations and masked E and B power |
| `f0f81ee655b4d55c8f2bb0471dda290fd1f4d5f7` | Evaluate Kähler geometry on complex charts |
| `ae4b451f67a8e56541a07f584f8924fee273df46` | Use stabilizer chains for large permutation groups |
| `05de482ecf6c1403cca2dd50256fd2e83494f1cb` | Reject inconsistent ideal certificates and preserve wide integer coefficients |
| `ca227e3ae904d3d30d61ac40a40ea5493c372bb3` | Compress molecular Hamiltonians and evaluate correlated energies |
| `b069d582ee179a99aace57337f938d0659718247` | Reject unresolved timing posterior intervals |
| `ffc55732f501036cf06344040029d34934d776b7` | Recover Hilbert functions, syzygies and radical membership |
| `b2c7832b5cbe147b6771b4fc2fd7f24742e95738` | Control Hamiltonian cancellation and soft scalar modes |
| `fee0aa5c99f8fdde2c5b9664650dee06a8554596` | Protect rare-category resampling in quartet summaries |
| `76679e2e034102c46b68386be0fbdab6b78ca1a0` | Verify polynomial bases before reading geometric invariants |
| `90b34efdb222f053fb1d95f561de7b5783d616f8` | Stabilize long-time open quantum calculations |
| `abd4987bd95fc15bab9cd636931dfec10804b020` | Illustrate tensor costs, photon counts, induced dipoles and sky masks |
| `d0d1af1f46a04400d5e08fd07e4157da409c08ba` | Run the field methods checks with local or empty caches |
| `0ced44fff90990d090bfb9687d3e1435d7541b4b` | Survey computational mathematics, fields and applications across six areas |

## Observations and calculations

### Sky coverage and photon counts

The four figures use synthetic inputs. The numerical definitions are in `docs/gallery-experiments/fields.cpp` and the plots in `docs/gallery-experiments/fields.py`. The reproduction commands appear in `docs/gallery-experiments/README.md`. The first plot shows expectations computed from spectra. Its apparent B signal comes from the observation mask.

* `domains/astronomy/cosmology/spin_spectra.md` explains the response of polarisation spectra to a mask and beam. The input has E power 1 and B power 0 at multipoles 2 through 35. The two caps have weights 0.75 and 1. The observed B power is about 0.09223 at multipole 2. The corrected expectations in `mask.csv` are within 1.4 × 10⁻¹⁶ of zero in the bands 2–5, 6–12, 13–23 and 24–35. A single realisation retains sampling variance.
* `foundations/physis` at `b7635a3eb47a707929138b4fb82e464bd8ee3004`, `quantum/open_algebra.md`, describes the open quantum model. The pump and emission rates are 0.6 and 1.3 per model time unit. The normalised intensity correlation is 1 − exp(−1.9τ). The last row of `counts.csv` gives a variance-to-mean ratio of 0.57014 for full efficiency and 0.84955 for 35% efficiency at 100 time units. The left panel shows a conditional rate relative to its steady value. The right panel varies detection efficiency.

### Public data and selection

* `domains/astronomy/gravitational_waves/pulsar_timing.md` and its test use the NANOGrav Collaboration’s corrected 15-year free spectra, DOI 10.5281/zenodo.21844115, CC BY 4.0. The extraction script reproduced the cached Hellings–Downs table byte for byte. The fit assumes this spatial correlation and multiplies marginal densities, dropping covariance between frequency bins. The [original collaboration analysis](https://arxiv.org/abs/2306.16213) supplies the observational evidence. For a fixed slope of 13/3, the minimum supported amplitude rises from 1.03 × 10⁻¹⁵ for the first 14 bins to 5.37 × 10⁻¹⁵ for all 30. The 14-bin fit gives a median of 2.31 × 10⁻¹⁵ at one cycle per year. The finite support of the tables explains the conflict.
* `domains/genomics/comparative/reference_archive.md` and `data/registry/ucsc-reference-sizes.json` identify the UCSC Genome Browser chromosome-size tables. Independent sums of the cached rows give the following spans. The full hg38 total exceeds hs1 by 91,994,035 positions. Across the 25 shared names, hs1 exceeds hg38 by 29,005,669. These are reference coordinates. The tables give lengths and names only.

| Selection | hg38 | hs1 |
| --- | ---: | ---: |
| All names | 3,209,286,105 (455 rows) | 3,117,292,070 (25 rows) |
| Shared names | 3,088,286,401 | 3,117,292,070 |

### Interacting dipoles

`domains/molecular-science/polarization/polarization.md` defines the response to an applied field. The sites carry charges of +0.5e and −0.5e and each has a polarisability volume of 0.0013 nm³. At 0.20 nm the responses in `dipoles.csv` are 1.23362 and 0.87126 times the isolated sum along and across the pair. The induction energies are −23.33 kJ/mol for direct induction and −28.78 kJ/mol with mutual coupling. Equilibrium separation also depends on other interactions.

### Algebra and tensor geometry

`foundations/morphe` is pinned to `327dae9dd6684c944981c62239a0bc5bcdda83a3`. Its `algebra/tests/check_ideals.cpp` eliminates x from the example equations and checks rejection of a corrupted certificate. The identity y³ − 1 = (xy − 1) + y(y² − x) is the theorem `elimination` in `formal/lean/Noetarium/Mathematics/FiniteCertificates.lean`.

In `algebra/arithmetic_tensor.md`, each matrix obtained by separating one vertex from the other two has rank d in both constructions. One tensor shares a label across all sites. The second is a sum of three terms, each fixing one index at zero and equating the others on 1 through d − 1. At d = 1,024, `labels.csv` gives 60 for the first construction and an upper bound of 59.5027271531 for the second. The article rounds the upper bound upwards. Ten bits give the first positive gap in the scan from one to twenty bits. The conclusion about conversion by local linear maps assumes Theorem 1.1 of the December 2026 [*Arithmetic Tensor Geometry* preprint](https://github.com/openai/math/blob/main/preprints/Arithmetic-tensor-geometry-December-11-2026/README.md). This assumption falls outside the Lean checks.

The closing examples draw on the field calculations in `foundations/physis`, the three possible pairings of four taxa in `domains/evolution/phylogeny/quartet_algebra.md` and the molecular Hamiltonian factorisation tests. The tree example uses aggregate frequencies of 16 binary patterns.

## Verification and image delivery

The verification used a temporary export of the reviewed commit and its pinned foundation revisions. Node.js was unavailable, so a temporary Python script read the six project groups and 21 targets from `development/tools/check-field-methods.mjs` and invoked CMake, CTest and Lean directly. The JavaScript runner itself remains untested. Each C++ program passed with an empty cache and with the available local data. Counts below refer to individual checks within each run. The two columns overlap.

| Project | Programs | Empty cache | Local data |
| --- | ---: | ---: | ---: |
| morphe | 8 | 316 | 316 |
| physis | 7 | 303 | 303 |
| Astronomy | 2 | 53 | 67 |
| Genomics | 1 | 16 | 23 |
| Evolution | 1 | 38 | 38 |
| Molecular science | 2 | 179 | 295 |
| Total | 21 | 905 | 1,042 |

The ten cached inputs listed in the NANOGrav, UCSC and Planck registries matched their SHA-256 hashes. The molecular tests reused the existing OpenMM, PySCF and LAPACK comparison tables. Lean checked the finite statements and `formal/lean/Tests/FiniteCertificates.lean` reported the axioms for all twelve. The audit covers the stated identities and implications. The C++ implementations have separate numerical and algebraic tests.

The published gallery PNGs, the copies in `docs/news/assets` and the figures reproduced from the exported source match byte for byte. Each image was fetched without credentials over HTTPS from `raw.githubusercontent.com` at the reviewed revision and returned HTTP 200 with type `image/png`. The article links directly to those files.

| News copy | Committed original |
| --- | --- |
| `assets/2026-12-18-matter-mask.png` | `assets/gallery/matter-mask.png` |
| `assets/2026-12-18-matter-counts.png` | `assets/gallery/matter-counts.png` |
| `assets/2026-12-18-matter-dipoles.png` | `assets/gallery/matter-dipoles.png` |
| `assets/2026-12-18-matter-labels.png` | `assets/gallery/matter-labels.png` |

The sky mask is the cover image. The publishing JSON records the public URLs, image dimensions, captions, alternative text and hashes. The article is prepared for editorial review.
