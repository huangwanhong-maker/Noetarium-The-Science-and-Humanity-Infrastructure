# Editorial source record: Archive Studio

Prepared 15 November 2026, Asia/Tokyo.

## Coverage

- Previous reviewed root: `258ba897af49c53732bee2b88d29497694ccfc09`, evidence, policy and linked-data libraries.
- Reviewed root: `d3899a626da91efc2d0c9442b71875c1ac2b2f75`, Archive Studio (ADR 0119).
- Range also includes `6b50c7d7126010d7f4c4a95b127b6519dc66e3a1`, announcing five existing applications online and revising the README gallery.
- Initial status: untracked temporary notes and docs/news only; no tracked modifications.
- Evidence read from pinned Git objects. Existing source, galleries and older news files were not edited. No commit, push, publication, remote mutation, data import or application test rerun.

## Project sources reviewed

- Commit log and range diff.
- `development/release-notes/2026-11-15.md`, new sections 3 and 4.
- `development/decisions/0119-the-archive-studio.md`: implementation, shared host/page extensions, linked-data descriptions and remaining work.
- `applications/archive-studio/README.md`: views, example, scope and limitations.
- `applications/archive-studio/archive.py`, targeted holding, digest, example, catalogue, study_turtle and route code: SHA-256 sidecars, structured descriptions, synthetic sound, annotations, local metadata searching and DISCO import.
- `applications/archive-studio/src/archive.js`, targeted description editing, undo and browser SHA-256 verification code.
- `applications/archive-studio/src/catalogue.js`: cached study descriptions, source-archive links and metadata import.
- `applications/archive-studio/src/app.js`: three custom views hosted by the shared studio.
- `applications/archive-studio/examples/reading-room/linked/people.ttl`: explicitly invented people and record set.
- `applications/archive-studio/examples/reading-room/linked/shapes.ttl`: required title and creator, numeric date pattern and SHA-256 identifier pattern.
- `applications/archive-studio/tests/run-tests.mjs`: source inspected for example expectations, independent digests, syntax refusals, edit undo, query, two shape failures, inferred Record type, catalogue and cross-origin write refusal. Engine-dependent checks may skip if the engine is not built. No suite was rerun.
- `docs/gallery.md`, section 39 and screenshot licence context: ten Archive Studio pictures.

## External primary context and online-access check

- W3C Web Annotation Data Model, https://www.w3.org/TR/annotation-model/, opened live. Supports the purpose and structure of annotations on resources and selected parts. Does not establish full implementation conformance or cross-application interoperability.
- W3C Shapes Constraint Language, https://www.w3.org/TR/shacl/, opened live. Supports validation against declared graph conditions, not content truth.
- Attempted read-only verification of the five announced application addresses, ports 9203–9207 at 173.212.213.207. Web-tool opens returned invalid-reference errors; direct Python HTTP GET attempts failed at local socket access with WinError 10013. No endpoint response was obtained, and no service was changed.
- Article therefore attributes online availability to the committed announcement and links its access notes. It does not claim independently verified current uptime or remote computation. Archive Studio is not represented as one of the five hosted applications.
- These were tool/network limitations, not an automatic approval-review rejection. No permission or escalation was needed to finish the source-bounded article.

## Media checks

Visually inspected, decoded with Pillow at 1500 × 940, and verified byte-identical to the reviewed commit:
- `archive-studio-01-wall.jpg`: SHA-256 `41caf84ec5a9c5d105dc6a6aa104fe7fa0fa6c7911d29bea534a741c97124fe2`.
- `archive-studio-02-plan.jpg`: SHA-256 `bf289b3111c8bad1dfad5fd0ce6806ceb2a922e296905ac251f634eb7ff85c22`.
- `archive-studio-07-shapes.jpg`: SHA-256 `bc4ba54254657f6b165fa53cf6659b54e47cc5ae091473c3911759d45630bc13`.

All selected images concern the invented collection and are credited under the project's MIT licence. The catalogue screenshot containing external study descriptions was not needed for this article.

## Editorial boundaries

- The application is new; symploke itself was covered by the preceding article.
- Papers of the reading room is wholly constructed, including its people, committee, records and reader table. The sound is synthesised. No historical collection discovery or digitisation is claimed.
- Hash comparison establishes equality to a stored byte reference; it does not establish authentic provenance or factual accuracy. Archeion custody/arrangement/packages are not yet integrated.
- Date validation uses a regular expression and an example description convention, not historical judgement or full calendar validation. Missing creator is a failure under that example's rule.
- Annotation vocabulary reuse does not imply support for the whole Web Annotation ecosystem, JSON-LD or demonstrated interchange.
- Queries, inference and shapes use symploke's supported subsets. Inferred statements are consequences of supplied data and rules, not new empirical observations.
- Local CESSDA cache search and study-description import are distinct from a live complete-catalogue search or downloading underlying datasets.
- Shared table/chart/board interfaces do not mean zetesis, tyche and nomos are already integrated as Archive Studio tools. The article identifies specialised analysis and harmonisation as planned.
- The public-studio announcement is reported with its read-only/local-work qualifications. Direct service availability remains unverified due to network restrictions.
- The source includes automated checks and a browser gallery driver; the editorial task reviewed source and committed images rather than rerunning the application or listening to audio.
- Potential scientific and institutional benefits are prospective, not demonstrated adoption, scalability or empirical evaluation.

## Final verification

- Article title, summary, date, cover and author/editor/contact match publishing metadata; UTF-8 checks passed.
- Nine project-source and image links resolve to Git objects at the reviewed commit; the three selected image files match their pinned hashes.
- HEAD remained at `d3899a626da91efc2d0c9442b71875c1ac2b2f75`. Final status contained only the same untracked temporary note and docs/news; no tracked source modifications were introduced.
- Article, publishing JSON and source record are prepared locally and have not been published.

