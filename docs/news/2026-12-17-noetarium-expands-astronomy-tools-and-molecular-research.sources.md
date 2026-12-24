# Editorial Source Record

Prepared 17 December 2026, Asia/Tokyo, for the requested news article and embedded images. The article follows the repository's existing title, summary, date and author/editor/contact format. The Pages writing skill supplied editorial guidance while preserving this repository workflow.

## Review Boundary

The previous news ends at `7547ec7dcbd123276fb29cbc4f358e12fcf4462d`. This article covers the following nine commits through `12e013f3c85d3d0abfd5753f12eacc6f5d4a5641`:

| Commit | Date in JST | Addition |
| --- | --- | --- |
| `4ae60e336a377272523dd2f4fe49c678bb9a435f` | 15 December | Kepler transit search, stored trials and gallery figures |
| `70ab609e4b72271e25eade6edcabcc013f268ea8` | 15 December | Molecular graph/syntax implementation, corpora access and study |
| `e2d78f9d01c9631b085776cc48957553194cdd5d` | 15 December | Climate-computing design, survey and initial foundations |
| `448ca5ab00488512e2e1f292b7b01f001a0fbafd` | 15 December | Physical-computing scripts and stored research results |
| `0b2cf81d17ae20206c6f17539ae5dbf6e95904f0` | 15 December | Earlier ideas, surveys and prototypes |
| `f2f08e2bf81c13a79ba1cf8017b909e48f4129bc` | 15 December | Language-in-place data provenance and corpus survey |
| `b62a256b749d369ef769d1bcc68c0c55f0353c96` | 15 December | Neuroscience submodule reference for the phase-encoded quantum spiking model |
| `826cac498a6151b0e69f58eccbe263f6efcf7703` | 15 December | Compact stars, grey atmospheres and black-hole shadows |
| `12e013f3c85d3d0abfd5753f12eacc6f5d4a5641` | 17 December | Satellite, interplanetary and cislunar astrodynamics |

The worktree contains extensive unrelated changes. Substantive news claims use committed blobs at the reviewed root. The 104-page report revised earlier in this conversation remains an untracked draft; the article announces the newly committed physical-computing research record without claiming that the paper has been published. Earlier November ideas and the molecular study's December research date are distinct from their addition to Git on 15 December.

The article's GitHub links identify exact source revisions. Source path existence was checked against local Git objects. Following the image-link correction, all three embedded image URLs were additionally downloaded through unauthenticated HTTPS requests: each returned HTTP 200, the expected image content type and bytes matching the recorded SHA-256 hash.

## Transit Search and Figures

Primary sources are `development/decisions/0249-planets-crossing-their-stars.md`, `domains/astronomy/theory/transits.md`, and `research/experiments/2026-12-15-planets-crossing-their-stars/{README.md,gallery.md}` at the reviewed root. The FITS and light-curve product readers are in `data/formats/fits.py` and `data/products/light_curves.py`.

The article uses the third trial rather than combining results across method versions. Its ten fresh planet-host stars supplied 14 catalogue-confirmed planets in the searched 0.5–60 day range, all recovered and passed; one unconfirmed candidate was missed. Two systems in the companion ten-binary sample passed. These are recorded recovery and false-positive results, not new planet discoveries. Background eclipses remain ambiguous without pixel-centroid diagnostics. The first and third trials together used 20 planet-host stars, not 20 planets.

The Kepler-10 figure illustrates a development star. It is not an untouched confirmation sample. The injection figure describes recovery on that same bright, quiet star, with 50 artificial transits per cell. An aggregate detection fraction is omitted because two found injections were subsequently rejected and most searches used a shortcut near the injected period; the study compares 24 cases with the full search. Neither the chart nor the article establishes completeness across the Kepler survey.

## Astrophysics and Navigation

`development/decisions/0251-astrophysics-begun-stars-black-holes-and-the-grey-surface.md`, the astronomy theory notes and `stars/include/astronomy/stars/atmospheres.hpp` support the compact-star and grey-atmosphere scope. Matter models are declared assumptions. Grey limb darkening is an idealisation, not a star-specific passband calibration. `black_holes/include/astronomy/black_holes/shadows.hpp` separates shadow geometry from emission-ring measurements; agreement in scale is not presented as a reconstructed black-hole image or new observation.

`development/decisions/0254-astrodynamics.md`, `domains/navigation/README.md` and `domains/navigation/theory/astrodynamics.md` support orbit design, forces, visibility, close approaches, tracking fits, interplanetary transfers/flyby searches and Earth–Moon trajectories. The new functionality is supplied as libraries, without a newly implemented graphical orbit-design interface. General deep-manoeuvre tours can be evaluated, but their search remains future work. Atmospheric and tidal omissions, and the absence of operational comparison, limit flight use. The article deliberately avoids promoting tiny multiple-shooting continuity residuals into physical trajectory accuracy.

The design records report 81 transit checks, 38 star checks, 11 black-hole checks and 77 new navigation checks. These counts were not rerun or used as headline evidence during this task. The corresponding decisions remain proposed and await author review.

## Molecular Grammar Study

Sources are `development/decisions/0208-a-grammar-of-molecules-whose-letters-are-simplices.md`, `domains/molecular-science/theory/molecules-as-words.md` and the committed molecular study. The implementation adds molecular graphs and their syntax; its graph fixture contains 1,305 molecules compared with RDKit. The construction uses bounded-width graphs and connected growth. Some cages are excluded; the article avoids the README's loose aggregate wording about every molecule below a particular treewidth.

In `research/experiments/2026-12-03-grammar-of-molecules/results/ladder-moses.json`, the MOSES evaluation gives 82.07136183 bits per molecule at the context-free level and 42.88300601 with parent, span, remaining-valence and size context. The article rounds these to 82.1 and 42.9. The plotted axis is bits per atom; the caption preserves that unit. Description length concerns probabilities under the fitted grammar, not an improvement in chemical properties.

`results/judged.json` shows that every completed valence-constrained draw passed RDKit, but some attempts remained unfinished. Consequently the article does not claim unqualified 100% valid generation. The general C++ structural reader drops stereochemical descriptors. A separate RDKit-based oriented study, recorded in `results/oriented-words-zinc.json`, distinguishes configurations that share a structural word. This is described as an additional reading, without implying that all grammar features incorporate stereochemistry.

## Other Committed Records

The physical-computing study's README, `run.py`, `further.py` and stored JSON files support the account of controllers, standby power, accuracy and digital-reference dependence. The comparisons use predominantly assumed parameters and 45 nm FP32/INT8 profiles. They are model accounts with visible missing costs, not hardware measurements. The newly committed record supports the workbench announced on 11 December.

`development/ideas/2026-12-12-emerging-computing-for-the-climate.md`, its design/schedule, the associated survey and the 15 December release note distinguish the planned coupled platform from initial supporting methods. Reduced-precision arithmetic, distribution comparisons, block resampling and Lorenz-96 are committed foundation additions. The general closures module was withheld because six checks still failed. Measured baselines, complete environmental accounting and a released integrated platform are not claimed.

The additional data registries preserve provenance for ABS language tables and Melbourne public art behind previously announced analyses. The older idea records concern project grammars, external carriers of generativity, and values/norms, with surveys and prototypes where supplied. The neuroscience submodule advances to `5ac1d9aeda9d402504c3fc14cbd2bbc71c3e4551` for a phase-encoded quantum-jump neuron/network model. It is software modelling rather than quantum hardware.

## Embedded Image Provenance

All images are embedded using full, commit-pinned `raw.githubusercontent.com` URLs to their original source paths. The copies in `docs/news/assets/` remain available for offline use. The original figures were individually inspected for readability; both the local copies and the public downloads match the committed bytes. The publishing metadata records the public URLs, SHA-256 hashes, exact captions and alternative text.

| Local news asset | Committed source | Meaning |
| --- | --- | --- |
| `assets/2026-12-17-kepler-10-transits.jpg` | `assets/gallery/planets-01-kepler-10.jpg` | Observed Kepler-10 light, detrending and known-planet recovery; NASA Kepler/MAST data, Noetarium analysis |
| `assets/2026-12-17-kepler-10-injection-recovery.jpg` | `assets/gallery/planets-04-missed.jpg` | Recovery of artificial transits added to one observed star, with Wilson intervals |
| `assets/2026-12-17-molecular-grammar-context.png` | `research/experiments/2026-12-03-grammar-of-molecules/figures/ladder.png` | Held-out coding cost in bits per atom across three molecular collections |

The images are research figures, not application screenshots. No generated illustration is added. The first figure's verified HTTPS URL is assigned as `cover_image_url`, alongside its local copy path. The article's prepared status is independent of the original images' existing public availability.

The initial article linked only to the newly named local copies. Those relative paths could not deliver images when the article was copied to an HTTP publishing destination. The correction changes all three image destinations to the original public URLs and populates the cover field; article prose, captions and image contents are unchanged. The two JPEG downloads contain 201,371 and 133,037 bytes; the PNG contains 75,363 bytes. Their HTTP content types are `image/jpeg`, `image/jpeg` and `image/png`, respectively. The detailed response and hash record is `/tmp/noetarium-news-2026-12-17-image-links/http-verification.json`.

## Editorial Validation

Separate source reviews checked astronomy and the other six commits. A further independent editorial review approved the draft's scope, language and material qualifications. The article contains approximately 1,112 words including summary, captions and credits.

Checks cover article/metadata agreement, commit ordering, source-link paths, all three embedded images and captions, image decoding and byte equality, text encoding, whitespace, and preservation of the 223 pre-existing news files. This package consists of the article, its publishing metadata, this source record and three image copies. Validation records remain under `/tmp/noetarium-news-2026-12-17/` as local working aids.

The package is `prepared_unpublished`. This task does not run the scientific studies or software suites, alter the manuscripts, publish externally, commit or push changes.
