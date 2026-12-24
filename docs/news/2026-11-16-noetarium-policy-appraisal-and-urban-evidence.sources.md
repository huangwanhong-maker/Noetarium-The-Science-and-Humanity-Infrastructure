# Editorial source record: Policy Studio and urban evidence

Prepared 16 November 2026, Asia/Tokyo.

## Scope

- Previous coverage: Law Studio, root `6f43074f676181f9cccd95a36803e69ae82b531d`.
- New commits: `5fed2e05f1739aec45869ad7e2b23fae056f303d`, Policy Studio (ADR 0122); `46454a0d196d5befafda716f74e8e7daf4fbf702`, evidence in space and time in Urban Studio (ADR 0123).
- Reviewed root: `46454a0d196d5befafda716f74e8e7daf4fbf702`. Combined diff: 112 files, 7,959 insertions, 42 deletions.
- Initial status: existing untracked temporary note and docs/news; no tracked modifications. No AGENTS.md found by repository file search.
- Read pinned repository objects and existing cached demonstration data. No source edits, data acquisition, application server, engine build, engine evaluation, live model request, commit, push or publication. Only this article's three editorial files were written.

## Repository sources

- Root history and range diff; `development/release-notes/2026-11-16.md`.
- `development/decisions/0122-the-policy-studio.md`: whole-question composition, five views, examples, model proposals, capabilities and limits. It explicitly describes application integration rather than a new policy method.
- `development/decisions/0123-evidence-in-space-and-time.md`: located and dependent reports, declared event models, custody, budgeted information gathering, example results and unimplemented features.
- `applications/policy-studio/README.md`; `applications/urban-studio/plugins/evidence/README.md`.
- `applications/policy-studio/plugins/health/templates/bcg-vaccination/question.json`: 13 historical study records, invented district and costs, missing programme-delivery evidence and declared local support factors. It cites metadat's BCG dataset.
- `applications/policy-studio/plugins/schooling/templates/free-school-meals/question.json`: entirely invented studies, theory, costs and values. The 18,504-pupil study result is reported by ADR 0122 and the committed gallery; it was not rerun.
- `api/python/science/policy.py`, draft schema and conversion: model output restricted to states, links, assumptions, support factors and signs; no evidence, effect or grade supplied by the draft. `applications/policy-studio/tests/check_draft.py`, targeted source inspection of draft checks; not executed.
- `data/products/urban_evidence.py`: exact acquisition filters, selected descriptors, quarters, address-based origins, spatial grid, calibration, later outcomes, source accuracy assumptions and decision parameters.
- `applications/urban-studio/plugins/evidence/tools/fared.py`: predictions of at least one positive inspection within an area, conditional on the observed number of later inspections and declared source/area parameters; Brier/log-loss scoring against any positive result. It does not score an unconditional forecast of future inspection activity.
- `api/tests/check_spacetime_evidence.py`, targeted expectations for location overlap, grouped origins, altered holdings, posterior thresholds and budget selection versus enumeration. Read as implementation checks, not executed.
- `research/experiments/2026-11-16-evidence-in-space-and-time/README.md`: project-reported thresholds, classifications, repeated-report comparison, survey selection, alteration exercise and retrospective scoring. This is a draft project experiment, not independent validation.
- `docs/gallery.md`, sections 42–44, including image descriptions and credits.
- Updated foundation pointers observed: calx `5f64d5a42c5ac96e5d2b59116dc6f1bf34aa2eed`, tekmerion `f292b2688ee8482163967aa6ffc4ad7172ec946e`, tyche `0dc4a5983d7451011c3215bcdb5e4e71c6678eba`. Their complete suites were not rerun for this editorial task.

## External primary sources

Opened live:

- https://wviechtb.github.io/metadat/reference/dat.colditz1994.html — dataset author documentation: 13 historical studies, published counts, allocation methods, source attribution and a worked meta-analysis. The article treats the historical dataset as evidence used by the demonstration, not a new medical finding or a current clinical recommendation.
- https://www.nyc.gov/site/doh/health/health-topics/rat-inspections.page — NYC Health's definition of initial inspections: complaint-driven or proactive. Supports the selection caveat; no assumption that inspections form a random citywide sample.

## Read-only numerical audit

Existing files under `data/cache/products/urban-evidence/nyc-rodents` were read without modification. They are cached data, not committed Git blobs. Counts agree with the pinned experiment record:

- Archive: 1,461 inspection items and 105 complaint items, 1,566 in total; 399 claims.
- Calibration: 26 complaints among 213 lots with rat activity; 22 among 1,217 passed lots. Their ratio is 6.752454, rounding to the project's 6.8. This was not needed in the article's narrative.
- Outcome table: 227 claim areas with at least one later inspection.
- Both holding files match their archive-recorded SHA-256 values.
- SHA-256, inspections: `c05688adc85a1a802702586627b87d3135784d110c5de41b4cc42b6a28a2269b`.
- SHA-256, complaints: `0c7a0c7d4f0859697287ff815a30a979e9e5226d47b56e82b7a4ede18c3a99c7`.
- SHA-256, cached archive: `04d359c256da9e7ab7f2d7651e17e1a9bff9ffd65dd4dab5df1b04613b124018`.
- SHA-256, calibration: `d9342a54e6c845a66d14248bdcf85cd7ddf821df198f70975bd48be9477583ac`.
- SHA-256, outcome: `7b8027566920350fd2ad95333a56423a3cc581c389974992d95554c308fc859d`.

No fresh likelihood aggregation, policy appraisal, optimisation or retrospective scoring was run. The classifications, 37 surveys, changed-file result and Brier scores remain explicitly project-reported results, corroborated by committed images and source logic where described.

## Media

Three selected images were visually inspected, decoded and verified byte-identical to their blobs at the reviewed root:

- `policy-studio-01-theory.jpg`, 1560 × 980: SHA-256 `66a53e6ba6b8a859ad608aeb8024bc95a1eab7fba0b8264d011d6d79d2f3cf06`.
- `urban-evidence-01-place.jpg`, 1560 × 1000: SHA-256 `2a0a124afb3700cc3f66224345d413228954fcb70b7ece92a508360ddf763873`.
- `urban-evidence-11-studio-map.jpg`, 1560 × 1000: SHA-256 `66323bb15fed3ca666815a17a9f1d72eaf601fc21d87acfbc03c107f96dcb29e`.

The decision and close-up images (04 and 05) were also viewed but not selected. Selected dimensions were decoded rather than copied from the gallery's generic capture description. All article image URLs are commit-pinned.

Credits distinguish Noetarium screenshots from underlying study, NYC and map data. The map image retains its embedded OpenStreetMap/Overture/Google/Microsoft attribution; the article does not describe all underlying data as MIT-licensed. The map capture contains a host warning about unbuilt plug-in engines, while the evidence view displays its results; it is used as a committed interface illustration, not proof that every engine is ready or that a fresh run passed.

## Editorial boundaries

- Do not confuse absence of evidence attached to an invented programme-delivery link with evidence that vaccination fails or a real programme does not reach children.
- The example grading scheme is not official GRADE text or certified compliance. Historical study synthesis is not presented as a new discovery.
- Policy value calculations depend on declared costs, rates, populations and valuations. A favourable computed option does not independently establish the intervention's causal chain or local feasibility.
- The school-meals studies and the suggested study size are wholly illustrative.
- Urban complaint grouping uses address, not verified household identity or complete dependence modelling. It may group distinct reporters.
- Spatial/time overlap is part of a declared uncertainty model, not measured precision for every observation. Relations among neighbouring areas remain unmodelled.
- “Established” and “refuted” are threshold-based model labels. They do not establish municipal findings or ground truth.
- Source fingerprints check consistency with recorded bytes; they do not certify source truth, authenticity or independent custody.
- Optimisation is within the declared finite model, values and budget. No city deployment, adopted survey plan, cost saving or improved public-health outcome is claimed.
- Retrospective scores use later inspection counts and assumed source accuracy. Time separation is not independent prospective validation. Seasonality and inspection selection limit interpretation.
- The experiment's proposed explanation of overconfidence is not repeated as an established cause. Correcting repeated complaints did not improve aggregate scores to the reported three decimals.
- Research, accountability and public-service benefits are prospective, not measured outcomes.

## Package verification

Passed final editorial checks of matching title, date, summary and credits; UTF-8 integrity; three image links and the cover image; six commit-pinned repository/image links; and existence of each linked Git object. Article length is 1,307 whitespace-delimited words including summary, captions and credits.

Reviewed HEAD remains `46454a0d196d5befafda716f74e8e7daf4fbf702`, with no staged or unstaged tracked modifications. Status still lists the existing untracked temporary note and docs/news directory. Application suites were not rerun for this editorial-only addition.
