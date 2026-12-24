# Editorial source record: Archive Studio continued

Prepared 15 November 2026, Asia/Tokyo.

## Scope

- Previous reviewed root: `d3899a626da91efc2d0c9442b71875c1ac2b2f75`, initial Archive Studio.
- New reviewed root: `03d4a4ce6e2791f555ca6d06bca67af4593dc54d`, “The Archive Studio continued: deep zoom, standards, arrangement, codebooks, tools, JSON-LD, several people (ADR 0120)”.
- Updated symploke pin: `73266a001eb9829a923036f668d533c44d5009d4`.
- Initial status contained only existing untracked temporary notes and docs/news, with no tracked modifications.
- Read pinned Git objects. Only the new article, publishing JSON and this source record were written. No application/source edits, browser sessions, engine runs, data imports, commit, push or publication.

## Sources consulted

- Root log, range diff and new section 5 of `development/release-notes/2026-11-15.md`.
- `development/decisions/0120-the-archive-studio-continued.md`: implementation across IIIF, description templates, archival arrangement/custody, codebooks, tools, JSON-LD and shared editing; limitations.
- `applications/archive-studio/README.md`: current application views, roles, examples and boundaries.
- `docs/gallery.md`, section 40 and screenshot credit context.
- `applications/archive-studio/examples/reading-room/codebooks/survey-1932.json` and `survey-1934.json`: declared purpose/reason categories, satisfaction values and missing code.
- The two pinned survey CSVs: read and counted for a lightweight editorial data audit.
- `applications/archive-studio/examples/reading-room/holdings/Reading rooms compared (illustrative).csv`: 20 fuzzy-set cases and their constructed outcome.
- `applications/archive-studio/tools/cases/qca.py`: researcher parameters, solution kinds, alternative models, consistency/coverage and omitted-case reporting.
- `applications/archive-studio/tools/measures/anonymity.py`: selected quasi-identifiers, group sizes, k threshold and optional distinct-value diversity. Does not establish safe disclosure in every setting.
- `applications/archive-studio/tests/tools_check.py`: synthetic fixtures for calibration, QCA, concepts, case comparison, tracing, coder agreement, reliability, anonymity and mixed models. Read as expectations; not executed.
- `applications/archive-studio/tests/run-tests.mjs`, targeted checks: custody break, modified journal entry, invalid satisfaction code, missing value, version differences, four common categories, DDI export and two writers' separate additions.
- `applications/archive-studio/datasets.py`, targeted common-category route: requires caller-supplied correspondences and delegates to archeion.
- `applications/archive-studio/archive.py`, merged function and file-update route: statement-set differences against the supplied base applied to current data; conflict refusal without a supplied base when stale. Re-serialization drops comments/layout.
- `api/python/science/studio_host.py`, targeted role/invitation/journal-related declarations.
- symploke `jsonld/README.md` at the new pin: reading/writing, supplied remote contexts, pyld comparison fixtures and limits.

## External primary context

Opened live:
- IIIF Image API 3.0, https://iiif.io/api/image/3.0/: image regions, sizes and transformations, interoperability purpose.
- IIIF Presentation API 3.0, https://iiif.io/api/presentation/3.0/: structure and presentation of digital objects.

Used as context for the standards' purposes, not certification that all viewers, manifests, profiles or institutional deployments work with this implementation.

## Editorial numerical audit

Read-only arithmetic on the pinned examples:
- 1932 survey: 48 records. Satisfaction value 7 occurs at data row 8 and is outside its declared codebook.
- 1934 survey: 44 records; no satisfaction values outside the declared codebook.
- The tests separately expect the 1932 missing code 9 to be counted as missing rather than a coding fault.
- Comparative table: 20 rows. For every row, `well_used = max(min(evenings, heating), min(catalogue, staffed))`; maximum discrepancy is 0.0. This confirms the stipulated construction, not a fresh QCA run or a causal finding.
- The committed screenshot shows the two combinations and reported consistency/coverage. Those statistics were not independently recomputed.
- Harmonisation is documented and checked against four target categories under the exact supplied correspondence: earlier study joins later study and teaching; family history joins genealogy; leisure and work match respectively. No substantive equivalence is inferred automatically.

## Media

Three screenshots were visually inspected, decoded with Pillow at 1500 × 940, and verified byte-identical to pinned Git blobs:
- `archive-studio-11-deep-zoom.jpg`: SHA-256 `d798361cd240dd8ded20c35076747555e918bfa2d2199d34487cb51d7940c8d8`.
- `archive-studio-19-harmonise.jpg`: SHA-256 `626e4ebe19a6754858235973e851c35004a7390d277d3bac053dbc4f73e49ee7`.
- `archive-studio-20-qca.jpg`: SHA-256 `f848d54e332372bb4b623b5c41d22b3a2a98a5784146140feccd5b8bb6b1a358`.

The register is generated, the surveys and reading-room cases are invented, and the custody/arrangement examples are constructed. Captions retain these distinctions.

## Editorial boundaries and corrections to broad release wording

- “Everything ... left undone is now built” in the release is not repeated. The application remains draft with explicitly unfinished features.
- New contributions are application integration and additions; earlier foundations' algorithms are not presented as newly invented methods.
- Deep zoom reads existing source pixels. No reconstruction, restoration, OCR accuracy or historical discovery is claimed.
- IIIF/EAD/RiC-O/CIDOC CRM/DDI support concerns implemented readers, writers and templates. Full standards conformance, unrestricted manifest compatibility and institutional adoption were not evaluated.
- Archival checks concern declared dates, custody records and file digests. A coherent record is not independent proof of provenance or authenticity.
- Common codes depend on supplied category correspondences. The mapping merges distinctions; it does not automatically establish survey comparability or produce a validated longitudinal finding.
- Coding agreement does not determine a correct interpretation. Analytical outputs depend on the researcher's definitions, thresholds and model assumptions.
- QCA demonstration patterns are built into synthetic data. No real-world causal or policy conclusion is drawn.
- k-anonymity over selected attributes is a bounded diagnostic, not a general guarantee against disclosure or a release approval.
- Collaborative merge code combines statement changes; it does not establish semantic consistency or guarantee all conflicting edits survive. The article avoids “nothing is lost” and “neither can contradict the other”. Comments and layout may be lost on merge.
- Hash-linked journals can detect inconsistencies relative to their recorded chain; no independently anchored, tamper-proof or certified audit system is claimed.
- Collaboration uses invitation keys and roles for a small group. General account management and per-holding access/retention remain incomplete.
- The roughly fourfold engine freshness-check speed claim is omitted: no independent performance benchmark was run. README wording about one process per request is older than the release's persistent-engine description.
- JSON-LD remains partial: framing/flattening and general compaction are not implemented. No universal JSON-LD compatibility is asserted.
- Application/domain suites were not rerun for this editorial task. Prospective research benefits remain conditional on evaluation with real collections and users.

## Final verification

- Title, summary, date, cover and visible author/editor/contact match publishing metadata; UTF-8 checks passed.
- All eight project-source and image URLs resolve to Git objects at the reviewed commit. The three image files match the pinned blobs and recorded hashes.
- HEAD remained at `03d4a4ce6e2791f555ca6d06bca67af4593dc54d`; final status contained only the pre-existing untracked temporary note and docs/news. No tracked source changes were introduced.
- Article, publishing JSON and source record are prepared locally and have not been published.

