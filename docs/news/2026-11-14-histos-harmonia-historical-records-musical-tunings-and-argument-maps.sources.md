# Editorial source record: Histos Harmonia

Prepared 14 November 2026, Asia/Tokyo.

## Scope

- Previous covered root: `e0e7cf6abfac75b68b10227cccbbd4a685e373f3`, Urban Studio materials, emissions and water article.
- Reviewed root: `66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf`, “A loom of history: historical objects, Histos Harmonia, musicology and philosophy (ADR 0110, ADR 0111)”.
- Pinned dependencies: kategoria `a925f1c9c119d53daad56d1e09afc58d6d5d6967`; morphe `eb3c6a81c18d02fc07c5378b763efec7491d57cb`.
- Initial status contained only untracked temporary notes and docs/news; no tracked source changes. Evidence was read from pinned Git objects.
- Deliverables: article, publishing JSON and this source record. No implementation edits, application rerun, commit, push or publication.

## Sources reviewed

- `development/release-notes/2026-11-14.md`: release scope, historical objects, new application and domain additions.
- `development/decisions/0110-historical-objects-and-histos-harmonia.md`: design, record structure, evidence standing, applications and stated limits.
- `development/decisions/0111-musicology-and-philosophy-founded.md`: mathematical tuning representations, argumentation semantics, checks and exclusions.
- `applications/histos-harmonia/README.md`: views, activities, archival desk, exhibit paths, default layer, draft and single-machine limits.
- `domains/history/theory/historical-objects.md`: evidence rules, dependencies, schema and distinction between record structure and historical interpretation.
- `domains/history/records/README.md`: model-memory origin and unconfirmed status of the first record.
- `domains/history/records/tuning-and-temperament.jsonl`: parsed pinned JSONL; 1 record, 6 kinds, 8 sources, 102 objects, 137 relations, 3 emergence rows. Application/documentation state 245 proposed statements; JSONL rows are not interchangeable with statement counts.
- `applications/histos-harmonia/serve.py`, source-assertion handling: grade B requires a quotation; a supplied holding permits normalised substring checking. Confirmation and documentary status are entered by the keeper. Passage occurrence does not establish semantic support or authenticity.
- `applications/histos-harmonia/plugins/music/activities.js`: browser AudioContext synthesis with six partials; scale, fifth and third playback controls.
- `docs/gallery.md`, sections 37 and 38: demonstrations, captions and MIT screenshot credit.

## External primary context

Phan Minh Dung (1995), “On the acceptability of arguments and its fundamental role in nonmonotonic reasoning, logic programming and n-person games”, Artificial Intelligence 77, 321–357. Author-hosted original PDF opened: https://www.cs.ait.ac.th/~dung/Site/Publications_files/n-games.pdf. Used only for the provenance and general purpose of abstract argumentation. Publisher page returned HTTP 403. No historical tuning attribution was independently sourced or asserted as a new verified finding.

## Numerical and image checks

A small independent arithmetic check evaluated the specified quarter-comma fifth q = (3/2)/(81/80)^(1/4):
- q^4/4 = 1.25 within floating-point rounding, matching the exact 5:4 construction.
- Ordinary fifth deviation = -5.376572399 cents.
- Closing wolf fifth deviation = +35.682286006 cents.
- Eight pure thirds is reported by the pinned gallery and visible screenshot; the entire domain suite was not rerun.
This checks arithmetic of the construction, not historic practice or audio delivery.

Three article images were visually inspected, decoded with Pillow at 1600 × 1000 and verified byte-identical to the reviewed commit:
- `histos-harmonia-02-the-loom.jpg`: SHA-256 `3b4f074870b91a3964ceb2f79626378adf96f614407da32fdb31d85b92fb462d`.
- `histos-harmonia-05-practise.jpg`: SHA-256 `0397199babe1088ec0b05ac3d5e3c7669fb4bfa7f9f918e7245919954fb084d3`.
- `histos-harmonia-08-a-path.jpg`: SHA-256 `9ce285aad5a754ea43e916ec7651f6d520599ca29ac833aec0f907ed386532f9`.

The desk screenshot `histos-harmonia-07-the-desk.jpg` was also inspected and hash-checked but not selected: its desk count shows 248 proposed while the header shows the base record's 245. The article uses the documented base count and makes no claim explaining the screenshot discrepancy.

## Editorial boundaries

- News reports implemented software and a demonstration, not a newly verified historical account.
- All first-record statements remain grade C proposals; default established view is empty. Reference titles appearing in the record do not by themselves substantiate its claims.
- Established/attested/proposed/disputed are application workflow states derived from recorded assertions, not certification of truth or scholarly consensus.
- Category-theoretic verification concerns structure. Chronology and cycle checks do not prove dates, influence or causation.
- Dependency paths and absent paths are properties of the entered record, not historical counterfactuals or proof of independent invention.
- Musical frequencies and deviations are mathematical results. Synthesised playback capability was checked in source and screenshots; listening or browser playback was not tested this turn.
- Argument status depends on the formal map and semantics; it does not decide philosophical truth or validate natural-language reasoning.
- Educational and research benefits are prospective editorial interpretation, not measured outcomes, institutional adoption or external validation.
- The application is draft, local and single-institution. No certified preservation or existing collection-system replacement is claimed.
- Image captions explicitly retain proposed status for historical content.

## Final editorial verification

- Article title, summary, date, cover and visible author/editor/contact details agree with publishing metadata.
- UTF-8 decoding and replacement-character checks passed for all three deliverables.
- All eight repository and image links in the article resolve to existing Git objects at the full reviewed commit; the three selected image files match those objects.
- HEAD remained at the reviewed commit. Final status also showed a tracked modification to `applications/histos-harmonia/index.html` that was absent at the initial check. This editorial task did not edit that file; it was left untouched and was not used as release evidence.
- No application or domain suite was rerun for this editorial task. Files are prepared locally and have not been published.

