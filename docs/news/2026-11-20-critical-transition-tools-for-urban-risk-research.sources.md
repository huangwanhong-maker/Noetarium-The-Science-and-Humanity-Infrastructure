# Editorial source record: Noetarium adds critical transition tools for urban risk research

Prepared 20 November 2026, Asia/Tokyo.

## Coverage and scope

- **Previous reviewed root:** `259bf8af9c58e35f9a30e3d6a7cce982dc43062d`, the boundary of the preceding Law Studio article.
- **Reviewed root:** `d082a809485571a37cf208af2b39135e1ecd778c`, “Detectors of critical transitions, for every kind of system and of state (ADR 0135)”, committed 20 November 2026 at 07:32:37 +09:00. ADR 0135 and the underlying module are dated 19 November; the release notes are dated 20 November.
- **Range:** two root commits, 92 files changed, 12,029 insertions and 104 deletions:
  - `de3206b27e928861d8c47e3067cb02029612ec5e`, the multilateral affairs work, ADR 0134, committed 19 November 2026. This article does not cover that work; it remains a separate possible story.
  - `d082a809485571a37cf208af2b39135e1ecd778c`, the critical transition tools, ADR 0135. This commit changes 46 files, with 5,077 insertions and 41 deletions.
- **Focus:** the user's requested urban development science and risk management angle. The toolkit is general; the article centres its implemented treatment of structured populations, geographic hierarchies, connected variables and conditional warning tests.
- **Foundation pin:** `foundations/kinesis` moves from `084652492d3686d06a0b70bfa4e7a8ffdc432d59` to `10ccdb4a3e853e716e53e5750e653abc16f62d97`. The local checkout matched the latter before inspection.
- **Preparation:** source and image review, metadata verification and live browsing. No application build, test suite, model run, server session, external data acquisition, commit, push or publication was performed for this package. Check results below are described from committed records and assertions.
- **Existing work:** modified and untracked development ideas, the temporary note, existing news packages and `docs/reports/` were left untouched. Only this package's three files were added.

## Committed evidence inspected

At root `d082a809485571a37cf208af2b39135e1ecd778c`:

- `development/decisions/0135-detectors-of-critical-transitions.md`: the implementation, scientific assumptions, examples, provisional defaults and planned work. In particular, observed-city demonstrations and a dedicated Urban Studio workspace are explicitly not built.
- `development/release-notes/2026-11-20.md`: the released tools and recorded component checks: 77 in kinesis, 31 in the climate domain, 23 at the API, 29 in the visualization and 7 added in Dynamics Lab. The article does not turn these counts into independent validation.
- `applications/dynamics-lab/README.md`, critical-transition tool entries: assessment on a model run and assessment on an imported record; the GUI record tool exposes identity and composition charts. Broader neighbourhood and hierarchy declarations are available through the API and foundation.
- `applications/dynamics-lab/examples/17-critical-transitions.dyn`: six constructed systems. The fold is driven towards a loss of stability; the reddening-noise example keeps the restoring rate at 0.5; the ring contains four coupled variables. None is calibrated to an actual city.
- `api/python/science/transitions.py`: structured state and record helpers, including units, parts, compositions with total, neighbourhood edges and hierarchy declarations; the assessment is executed by the Dynamics Lab engine.
- `api/tests/check_transitions.py`: the constructed three-part population, labelled young, working and old; a network with slowing concentrated at one unit; API outputs and refusals. These assertions were inspected, not rerun.
- `applications/dynamics-lab/src/tools.js`, selected excerpts: rendering of assessment cards, individual findings, assumptions, reasons, operating characteristics and detector blind spots; GUI tools for runs and records.
- `docs/gallery.md`, section 34.1: captions for the four new transition illustrations. Selected images were checked directly against their contents; the article does not reproduce unsupported visual detail from a caption.
- `research/literature/reports/Critical transitions in structured systems.md`, selected synthesis, hierarchy and Part V excerpts: motivation for urban applications and the distinction between design inferences and demonstrated performance. Its broad literature claims, novelty claims, literature counts and field-wide numerical performance summaries are not repeated as established findings in the article.

At kinesis `10ccdb4a3e853e716e53e5750e653abc16f62d97`:

- `transitions/README.md` and `development/decisions/0008-critical-transitions-in-structured-states.md`: charts, totals and contrasts, null and alternative, error estimates, detector assumptions and the limitations of the fitted linear Gaussian null.
- `transitions/include/kinesis/transitions/detect.hpp`, selected implementation excerpts: three verdicts; model-based power and the additional small-change criterion for no signal; changes across analysis windows and null models; noise-related undecidable results; hierarchy totals and within-group contrasts. The hierarchy path uses a reduced robustness calculation and disables its full grid; the article does not claim an identical full robustness grid for every channel.
- `transitions/tests/check_transitions.cpp`, selected assertions and constructed examples:
  - composition with log total compared with proportions alone;
  - eight positive simulated block quantities in two districts, with common district fluctuations whose restoring rates decline, and stationary block-specific fluctuations;
  - a signal verdict in district totals and no signal verdict in the selected within-district share measure; the check does not require the latter to be classified specifically as no signal rather than undecidable;
  - network mode localisation where one unit's rate is reduced;
  - changing noise with fixed system rate;
  - refusal of irregular sampling and a 20-state record, with a minimum of 40 stated for assessment.

## External primary context

- **IPCC (2022), Working Group II, Chapter 6, Cities, settlements and key infrastructure:** https://www.ipcc.ch/report/ar6/wg2/chapter/chapter-6/
  - The official chapter's indexed text explicitly describes cascading impacts when damage in one system affects another, with energy infrastructure and blackouts as an example. Only that narrow contextual point is used, in fewer than 60 words.
  - Direct retrieval of the chapter, its final PDF and the headline-statements page returned 403 in the browsing tool. The official indexed excerpts were inspected; full chapter review is not claimed. The chapter supplies context, not validation of Noetarium.
- **Boettiger, C. and Hastings, A. (2012), Quantifying Limits to Detection of Early Warning for Critical Transitions:** https://arxiv.org/abs/1204.6231
  - The authors' abstract was opened live. It reports potentially severe error rates in common indicators and describes quantifying the trade-off between false alarms and sensitivity. The page states acceptance in Journal of the Royal Society Interface.
  - Used for the need to estimate error rates, not as evidence of this implementation's accuracy.
- **Boettiger, C. and Hastings, A., Early Warning Signals and the Prosecutor's Fallacy:** https://arxiv.org/abs/1210.1204
  - The authors' abstract was opened for editorial context on selecting records after an observed transition. It supports the caution about retrospective evaluation; the article makes no claim that a real-data evaluation has already been conducted.

## Scientific boundaries

- **Urban focus is a research use, not a city warning product.** The tools exist in Dynamics Lab and the API; application to observed city records and an Urban Studio work remain planned. The article states this explicitly.
- **Critical slowing is one mechanism.** Abrupt changes, structural breaks, shifts caused by forcing rates, random switching and cascading failures are not all preceded by the same warning. A stability signal is not a diagnosis of catastrophe or a complete model of urban risk.
- **The population and hierarchy examples are constructed.** No empirical age, migration, employment, housing or neighbourhood result is claimed.
- **The eight-block check and four-variable picture are separate models.** The ring illustration is explicitly labelled as a separate demonstration and never presented as an image of the eight-block test or of four real neighbourhoods.
- **Noise guard:** the gallery's reddening-noise run reports overall undecidable although several underlying change tests have small p values. The article follows that verdict and its explanation; it does not claim that every change of noise can be identified or corrected.
- **Error estimates are conditional.** The fitted null, declared alternative, record length, sampling, transformations and processing choices determine the simulated false-alarm and detection rates. These are neither empirical urban forecast accuracy nor the probability of an impending disaster.
- **Data limits:** regularly sampled, sufficiently long records and adequate observations for the number of analysed coordinates are required. The article distinguishes refused inputs from an undecidable assessment.
- **Practical value remains prospective.** Observed transitions and periods without transitions, lead time, a defined adverse outcome and action costs matter to evaluation. No risk reduction, municipal adoption, policy recommendation, causal identification or real-city prediction is claimed.

## Images

Three images were visually inspected and their local Git hashes matched the reviewed root's blobs. SHA-256 digests were also recorded:

- `assets/gallery/dynamics-lab-26-a-fold-approached-slowly.jpg`: blob `f61eee39141ce113bf7d3d0a941106e0fffc1c02`; SHA-256 `d96662d60c764ef980d2a81ea5374f3e7ab05ec3cefd2f0a9f408bcaff7c10dc`. Figure 1 and cover: the simulated fold, indicators and test operating characteristics.
- `assets/gallery/dynamics-lab-29-a-ring-slowing-together.jpg`: blob `9b03d6f8e162e21bf30b8db4f82963a64d90993e`; SHA-256 `3a16b6fbdc914c0b7fe0d22abf390c02a9931cc01af1b1b42fd686ac185e4de0`. Figure 2: four coupled simulated variables in night mode. The mode display visibly contains one unit bar; the article does not repeat the gallery caption's claim that the picture shows four loadings bars.
- `assets/gallery/dynamics-lab-27-noise-that-reddens-is-not-slowing.jpg`: blob `86bd8254711f86144ac8c1f121bbf249fb577f95`; SHA-256 `ac97561e8c26df41a10fc362d5be8e0720ae0914837263a1610c03113f4ec5b1`. Figure 3: the reddening-noise example and overall undecidable verdict.

Article repository links and media URLs are pinned to the reviewed root. Images are credited as Noetarium screenshots under MIT; all depicted systems are labelled simulations.

## Package checks

- JSON parsing, title, date, summary, author, editor, email and commit boundaries checked against the article and preceding package.
- Three figure URLs and the cover checked against committed objects, with Figure 1 used as cover.
- UTF-8 decoding, whitespace and link targets checked for the package.
- Article length: 1,236 whitespace-delimited words, including title, summary, captions and credits.
