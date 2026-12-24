# Editorial source record: Law Studio traces how legal interpretations change a case

Prepared 19 November 2026, Asia/Tokyo.

## Scope

- **Previous reviewed root:** `7799daba0074d1656d97ca582edae252d3fce797`, “Multilateral Phronimos and the diplomacy domain (ADR 0132)”, as recorded in the preceding news package.
- **Reviewed root:** `259bf8af9c58e35f9a30e3d6a7cce982dc43062d`, “Theories of the law: doctrines searched for, judged by fit and justification, and tested (ADR 0133)”.
- **Range:** one root commit; 50 files changed, 4,098 insertions and 97 deletions. The story covers the new doctrine module and Law Studio view.
- **Preparation:** editorial inspection of committed files, check assertions and gallery images, with live primary-source browsing. No application build, test suite, server, model call, data acquisition, commit, push or publication was performed for this article.
- **Worktree:** initially held the existing untracked temporary note and `docs/news/`. This task adds only this package's three named files there.

## Repository evidence

Inspected from the reviewed root, with selected implementation and test excerpts where specified:

- `development/decisions/0133-theories-of-the-law.md`: the design, scope, reported example, provisional weights, implementation record and unfinished work.
- `development/release-notes/2026-11-19.md`, section 6: the release summary and recorded component check counts.
- `applications/law-studio/README.md`: the new Doctrine view in the work's stated draft status and its use of declared schemes, facts and interpretations.
- `domains/law/theory/theories-of-the-law.md`: definitions of doctrine, fit, declared worth, score, kind and tolerance; exhaustive comparison on small spaces; the search, withheld-decision procedure and explicit limitations.
- `domains/law/doctrine/include/law/doctrine/doctrine.hpp`, assessment, authority, standing and prediction excerpts: the weighted score actually combines authority penalties, disagreement with decided cases, conflicting precedent reasons and declared worth. It is not a strict sequence of first maximising fit and then computing moral justification.
- `domains/law/doctrine/include/law/doctrine/search.hpp`, selected excerpts: candidate generation, archive by kind, model proposal roles and separation of test results from selection.
- `domains/law/authority/include/law/authority/authority.hpp`, `force_for`: court force is determined from the forum's declared binding orders and the court's declared authority over the instrument. The article reports this as a declared model, not a full model of any jurisdiction's court hierarchy.
- `api/cpp/science/doctrine.hpp`, selected excerpts: later or listed decisions are marked withheld; the model-facing problem excludes their substantive records; exact comparison is returned for sufficiently small spaces. The API uses a 20,000-doctrine limit, whereas ADR 0133 describes the domain's 200,000 limit. The article gives no general limit and uses only the 162-doctrine demonstration.
- `applications/law-studio/plugins/park/templates/the-dash/matter.json`: the invented facts, matter date 2026-06-01, forum, purposes, weights and tolerance 0.5.
- `applications/law-studio/plugins/park/schemes/park-bylaw-cases.json`, selected case and precedent fields: the statement that the bylaw and case law are invented; the fictional earlier courts and rulings; Moreau and the jogger dated in 2027.
- `domains/law/doctrine/tests/check_doctrine.cpp`, selected assertions: all 162 combinations compared with separately worked formulas; exhaustive best scores by kind; the effect of changing tolerance; search comparison with enumeration; one test per retained doctrine; test journal ordering; identical archives over twelve generations after withheld outcomes are changed; model prompts omit withheld cases.
- `applications/law-studio/tests/run-tests.mjs`, selected doctrine assertions: 162 doctrines, the two withheld decisions, binding and persuasive cases, score -0.4 for a best narrow reading, emergency readings that differ, and comparison of the archive against exact scores.
- `applications/law-studio/tests/check_models.py`, selected assertions: stand-in proposals parsed by the engine, grade C labels and omission of withheld decisions in prompts. These are source inspections, not tests rerun in this editorial session.
- `applications/law-studio/tests/drive-doctrine.mjs`: the gallery workflow, including the field, factor board, journal, written doctrine and optional model proposals.
- `docs/gallery.md`, section 41.2: image descriptions, fictional-case labels and the recorded screenshot procedure.

## External primary context

- **Bench-Capon, T. and Sartor, G. (2003), “A model of legal reasoning with cases incorporating theories and values,” Artificial Intelligence 150, 97–143:** https://doi.org/10.1016/S0004-3702(03)00108-5
  - The publisher's abstract was available in live search. It describes constructing, evaluating and applying theories, with relationships among cases, rules and social values. Direct opening of ScienceDirect returned 403; the university publication record confirmed the bibliographic identity and DOI: https://pure.qub.ac.uk/en/publications/a-model-of-legal-reasoning-with-cases-incorporating-theories-and-/
- **Horty, J. F. (2011), “Rules and reasons in the theory of precedent,” Legal Theory 17, 1–33:** https://doi.org/10.1017/S1352325211000036
  - The author's paper was indexed in live search with its introduction on how precedents constrain later cases. Direct PDF retrieval timed out; the DOI resolved to the Cambridge publisher record. Used only for the general research context, not to validate the new implementation.
- **Mouret, J.-B. and Clune, J. (2015), “Illuminating search spaces by mapping elites”:** https://arxiv.org/abs/1504.04909
  - The authors' arXiv abstract was opened live. It describes preserving diverse high-performing solutions across user-chosen dimensions. The article attributes the general idea; it does not claim a new benchmark against MAP-Elites or transfer the original paper's performance claims to law.
- **Dworkin, R., Law's Empire:** the publisher-supplied book description was opened at https://books.google.com/books/about/Law_s_Empire.html?id=WcfmEAAAQBAJ (1988 edition). Harvard University Press's current page returned a JavaScript verification screen. The article attributes the inspiration to the project's theory note and states its narrower numerical definition; no direct examination of the book's full argument is claimed.

## Claim checks and boundaries

- The bylaw, matter, people, courts, decisions, dates and documents are invented. The 2027 decisions are dates inside that fictional record, not current or future real rulings.
- Misfit 0.3 versus 1 reflects declared persuasive and binding weights for the fictional forum. The purposes and tolerance 0.5 are also declarations; none is presented as a legal standard.
- The best narrow reading has declared worth 0.70, no conflict penalty and score 0.3 - 0.7 = -0.4. The article avoids describing this as a probability, moral measurement or observed legal merit.
- The 162 doctrines and five kinds belong to the constructed problem. Enumeration can establish an optimum only within that declared space and score. For larger searches, alternatives not found remain possible.
- ADR 0133 reports the example search reaching the best of each kind in twelve generations; the field screenshot shows generation 10. These are distinct committed artifacts. The article does not report a generation count or imply that the screenshot documents a twelve-generation run.
- The withheld decisions are excluded from search scoring and selection. Tests occur when a doctrine is retained and do not feed outcomes back into optimisation. People can see later decisions in the interface; this is a programmatic partition, not an independent blinded legal evaluation.
- A journal entry before an outcome records the program's sequence. It is not an external preregistration, third-party audit or proof of predictive accuracy.
- A later judgment can depart from earlier doctrine; agreement is not treated as ground truth. The article makes the limitation explicit.
- Model proposals can enter the candidate search with source labels and grade C. The article does not claim a separate human-acceptance gate for all doctrine proposals, nor equate parser acceptance with legal correctness.
- The committed release records 210 law-domain, 34 API law, 856 visualization and 86 Law Studio checks. They were not rerun for the news. No independent validation, deployment benefit or performance on actual disputes is claimed.

## Media

The three selected images were visually inspected. Their local bytes match the committed blobs at the reviewed root (`git hash-object --no-filters` compared with `git rev-parse <root>:<path>`):

- `assets/gallery/law-doctrine-01-field.jpg`: blob `ac57106d5057e9904c1ee7f9173ec40594c4be81`; SHA-256 `1a9a3a1486afbab2c1b95efabd29016f21370cc462e4606bd690378ea64db337`. Figure 1 and cover: the doctrine field, outcome standing and a candidate's score components.
- `assets/gallery/law-doctrine-05-board.jpg`: blob `72a5f1adc31887e427081a20e4e1bc28796a552e`; SHA-256 `0d72045deea7eb3a4ce1bf8fc91ae2fad613c4734c2337904a48a4b44b979785`. Figure 2: the emergency precedent factors and the selected reasons, with the matter left open.
- `assets/gallery/law-doctrine-09-ledger.jpg`: blob `77feee88ce1283e28bb7c72363bf440cd9eca318`; SHA-256 `27410e672585e25f90b87fb0b57e7b8c881c3e5e97bbd2a7f894a718f3f76c95`. Figure 3: the test ledger and a person's assessed doctrine above it.

All article repository links and image URLs are pinned to `259bf8af9c58e35f9a30e3d6a7cce982dc43062d`. Image credits state Noetarium, MIT licence, and label the demonstration material as invented.

## Package verification

- Publishing metadata is parseable JSON; its title, date, summary and visible credits match the article.
- Previous and current coverage commits match the preceding package and the inspected range.
- Three figure URLs and the cover reference the reviewed image blobs; the cover is Figure 1.
- Git targets, UTF-8 decoding and Markdown whitespace were checked for this package.
- The article is approximately 1,290 whitespace-delimited words, including title, summary, captions and credits.
