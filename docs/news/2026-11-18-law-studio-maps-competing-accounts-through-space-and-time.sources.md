# Editorial source record: Law Studio maps competing accounts through space and time

Prepared 18 November 2026, Asia/Tokyo.

## Scope

- Previous reviewed root: `fb6454d00f0bf9a3d16794be500008678bd085f0`, "Needs read under their terms, and a model in every part (ADR 0126)".
- Reviewed root: `f5ab1a61af809f4f5f5ef1b8cafe4fa0084ec80f`, "Theories of the case in space and time, searched for by evolution, read under the law and tested (ADR 0127)".
- One new root commit, 70 changed files, 4,607 insertions and 95 deletions.
- This package was prepared locally. No engine build, application test run, server session, live model call, data acquisition, commit, push or publication occurred.
- The worktree contains unrelated tracked and untracked changes, including an in-progress scales feature. They were neither read as source material nor modified. Because that work changed during this review, this record makes no whole-tree cleanliness claim.

## Repository evidence

Read from the reviewed root unless noted:

- Root log, status, diff/stat and section 3 of `development/release-notes/2026-11-18.md`.
- `development/decisions/0127-theories-of-the-case-in-space-and-time.md`: purpose, architecture, scenario scoring, search, burden rule, holdback procedure, invented example, caveats, reported checks and unfinished work.
- `domains/law/theory/theories-of-the-case.md`: definitions of fixes, coherence, scoring, theory standing, held-back test and limits. Its statements headed "What Is Exact" support the article's description of model-internal geometric checks; they do not validate real-world data or travel.
- `applications/law-studio/README.md`, `domains/law/README.md` and `docs/gallery.md`, section 41.1: user-facing views, fictional matter, visual states, source boundaries and gallery descriptions.
- `applications/law-studio/plugins/incident/templates/the-boathouse/matter.json`, `documents/` and `schemes/fire-ordinance.json`: the fictional ordinance, declared speed/location/credibility assumptions, source documents and held-back till roll. All people, places and materials in this example are invented.
- `api/cpp/science/theories.hpp`, targeted `theories` and `assess` functions: declared theories and proposals are parsed by the engine; withheld records are excluded from search input; per-theory tests are journalled and output alongside results. Source inspection does not constitute a new execution.
- `api/python/science/law.py`: interface routes for theory requests and model fulfilment.
- `domains/law/theories/tests/check_theories.cpp`: source-level expectations for alternatives, held-back testing, registration order, journal verification and presence classifications. Read as specification and test intent; not run.
- `applications/law-studio/tests/check_models.py`: a stand-in model receives only evidence available to the search, one model seed enters after parsing and an invalid proposal is refused. No live model was called for editorial review. Stand-in checks do not establish model reliability on real matters.
- `applications/law-studio/tests/drive-theories.mjs`, `visualization/tests/spacetime-checks.mjs` and their run-test entries were reviewed by filename and diff. No inference of a fresh successful suite run.

## External primary context

Opened live during review:

- Hägerstrand, T. (1970), "What about people in regional science?", *Papers in Regional Science*, 24(1), DOI: https://doi.org/10.1111/j.1435-5597.1970.tb01464.x — bibliographic confirmation for the article's limited time-geography context. The article does not claim that its software implements the source work completely.
- Mouret, J.-B. and Clune, J. (2015), "Illuminating search spaces by mapping elites", arXiv:1504.04909: https://arxiv.org/abs/1504.04909 — source for the broad idea of maintaining diverse high-performing candidates. The project says it uses MAP-Elites' idea of niches; no independent performance comparison or algorithmic equivalence is claimed.
- Bex, F. J. (2011), *Arguments, Stories and Criminal Evidence*, Springer: https://link.springer.com/book/10.1007/978-94-007-0140-3 — checked as background for the decision record's account of legal narratives. It is not presented as endorsement of this application or a complete statement of legal method.

## Claim checks and editorial boundaries

- The system's accounts are finite combinations of declared events, actors, locations, times and stances toward items. Coherence is assessed under the matter's declared maximum speeds, spatial/temporal errors and evidence rules. It does not decide what happened.
- The spacetime display represents possible paths under an Euclidean model. It has no streets, barriers or bridge constraints. A displayed reachable region is conditional on input assumptions and does not establish actual presence.
- "Clear", "arguable" and "untenable" apply to the declared readings or retained theories. They are not judicial findings, legal opinions, fact determinations or exhaustive characterisations of all theories.
- The Gallery shows Corrie Vane clear and Tom Ashby arguable in the invented matter. The latter turns on a declared time reading. Neither result is an alibi finding outside the model.
- Theories are ranked using declared item credibilities and specified penalties for doubting items, inventions and holes. Relative plausibility is normalized only over coherent accounts found. It is not a calibrated probability of guilt, truth or a jurisdictional proof standard.
- The search retains the best account found in each declared niche and actively searches accounts in which the accused is not the actor. It does not enumerate all accounts; a theory not found is not excluded.
- The demonstration's prosecution and defence accounts are reported as tied in the decision record. The Gallery's 20-generation state reports 679 accounts judged, 10 kept and 9 retired. The article avoids treating these project-reported results as a benchmark, independent replication or legal conclusion.
- The 0.05 reasonable-alternative threshold is an invented matter setting. The decision record expressly says no jurisdiction's standard is represented.
- The late till roll is held out of the search, and the test is registered before the item is read. The prosecution account must doubt it while a defence account admits it under this demonstration. A single held-back item cannot independently validate or falsify an account, and the method's limited random timing trials cannot prove no compatible timing exists.
- Models may seed, mutate, cross and refine accounts, and proposals are parsed and source-labelled. In the intended workflow models never receive held-back material. They do not decide results; no live-provider model claim appears in the article.
- The example is wholly fictional. The update is a research and learning instrument, not legal advice, a professional deployment, a forensic tool, a court decision or a measured improvement in legal practice.
- Article's future benefits are prospective and conditional. It does not claim comprehensive legal modelling, full evidential dependence handling, linked-data export, factual authenticity, empirical accuracy or real-world legal validity.

## Media

Visually inspected three selected gallery images. Each decodes at 1500 by 940 pixels and is byte-identical to the blob at the reviewed root:

- `assets/gallery/law-theories-01-cube.jpg`: SHA-256 `ed66b4f66fd3b3849b3bc193e06c4f492100f1d9fdabe995235c2c2c3e9b3f67`. Cover and first figure, showing the space-and-time cube and presence readings.
- `assets/gallery/law-theories-05-field.jpg`: SHA-256 `857c02592efab1ae64cc5665aa915d38156619808beb4dcf7336bcb341c232a4`. Field of retained accounts after the example search.
- `assets/gallery/law-theories-08-held-back.jpg`: SHA-256 `6d4841785d2e3b2526b8d59632a3251a6dd5af03b74a49a676508d1d69172437`. Late till roll withheld from the search and opened for the registered test.

All repository and image URLs in the article are pinned to the reviewed root. Screenshot MIT attribution is separate from claims about the invented matter.

## Package verification

Passed final checks of matching title, summary, date and visible credits; UTF-8 integrity; three figure links and the matching cover image; and existence of all four pinned repository/image targets. The article contains 1,241 whitespace-delimited words including title, summary, captions and credits.

Reviewed HEAD remains `f5ab1a61af809f4f5f5ef1b8cafe4fa0084ec80f`; the package has no staged files. Separate workspace changes were present and changing during review, so no claim is made about their state. No application suites were rerun for these editorial-only additions.
