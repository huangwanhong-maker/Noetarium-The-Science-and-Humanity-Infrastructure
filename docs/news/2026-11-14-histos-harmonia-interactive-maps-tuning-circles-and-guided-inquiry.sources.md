# Editorial source record: Histos Harmonia interface redesign

Prepared 14 November 2026, Asia/Tokyo.

## Scope and provenance

- Previous article reviewed root `66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf`, introducing Histos Harmonia and the musicology/philosophy domains.
- New reviewed root: `5c2b56964983a3c4c93ed10fcef7273a9a1ac035`, “Histos Harmonia redrawn: the record as the page, a ring of actions, rooms of their own”.
- Only this later commit is reported as new. The domain mathematics, argumentation engine and historical dataset were already covered; the news centres on their redesigned interface.
- Initial status showed modified application JavaScript/CSS and all ten current gallery images, plus untracked notes and docs/news. Those changes were excluded from release evidence and left untouched.
- All evidence was read using pinned Git objects. Three committed images were extracted for inspection because the working copies differ.
- A live open of the pinned GitHub README returned “Cache miss”. Repository and raw-image URLs are constructed at the exact revision and verified against local Git objects; public HTTP availability was not confirmed.
- No new historical or educational efficacy claim depends on external sources.

## Reviewed sources

- Commit diff and `development/release-notes/2026-11-14.md`, section 2: map-first interface, selection actions, dedicated rooms, associated locations, search and browser driver.
- `applications/histos-harmonia/README.md`: interaction descriptions, current limits, original-record standing and documented checks.
- `applications/histos-harmonia/src/app.js`, targeted selection, map, comparison and room logic: location association, map framing, comparison links, dedicated activity pages.
- `applications/histos-harmonia/plugins/core/rooms.js`: one-question inquiry, optional response, reveal, status/inheritance on cards, sessionStorage retention, concluding comparison, presentation and archive image rights.
- `applications/histos-harmonia/plugins/music/rooms.js`: circle of fifths/thirds, selectable notes and arcs, generated sound, relative string lengths, equal-degree-count comparisons and calculated beat envelope.
- `applications/histos-harmonia/tests/drive.mjs`: scripted browser interactions. Reviewed source and documentation; did not rerun the driver or claim its assertions independently passed.
- `docs/gallery.md`, sections 37 and 38: ten replacement screenshots, demonstrations and MIT credit.
- Previous article's publishing JSON: establishes coverage boundary and maintains credit/metadata conventions.

## Images

Selected images were extracted from the reviewed commit, visually inspected, decoded with Pillow at 1600 × 1000, and hashed:
- `histos-harmonia-02-the-map.jpg`: SHA-256 `84ef7f633587dcebddea607692f426e99ede3eb9a42823324b82501c6fa63774`.
- `histos-harmonia-05-a-tuning.jpg`: SHA-256 `9f8f2a4ccfbf61a49220729a1078e18ab95dac8e45e94350ae5c2696a20e2769`.
- `histos-harmonia-06-an-inquiry.jpg`: SHA-256 `1ad21ff35df98c8000cc1e35ba888f1edc7e09d4806f79d4f76be82bbac6c42e`.

All three differ from their current working-tree counterparts. Article URLs therefore name the full reviewed commit. Temporary workspace preview copies are removed after inspection; the existing gallery is not edited.

## Evidence boundaries

- The 245 first-record statements remain model-generated proposals; no establishment of historical facts is attributed to the redesign.
- Same-problem comparison with no encoded dependence path is not proof of historical independence. Map locations associated through a work or maker are disclosed associations, not new geographical evidence.
- Mathematical tuning properties predate this interface commit. Eight pure thirds and the +35.68-cent wolf are visible in the pinned screenshot and documented gallery; no new engine validation is claimed.
- The beat visual is a calculated absolute-cosine envelope based on a harmonic-frequency difference, not a microphone signal, complete waveform or empirical acoustic measurement. Audio playback was not listened to or tested this turn.
- Inquiry responses are optional and stored in browser sessionStorage, not deposited automatically in the archive. The reveal button is not an assessment or automatic grading system.
- Presentation supports images already held by the archive; no new digitised collection or institutional deployment is claimed.
- Browser checks concern software interactions, not historical validity, hearing quality, accessibility certification or learning efficacy.
- Future educational and research benefits are prospective editorial interpretation.
- Only the three new editorial deliverables are retained; no source edits, scientific reruns, commit, push or publication.

## Final verification

- Title, summary, date, cover and author/editor/contact agree between article and publishing JSON. UTF-8 checks passed.
- Seven article source/image URLs reference existing Git objects at the reviewed commit; all three inspected image copies matched their pinned blobs and recorded hashes.
- Temporary workspace preview images were removed. HEAD remained at the reviewed commit.
- Final status retained the pre-existing application/gallery changes and additionally showed modifications to the two release-note files. This task did not edit any of those files; all article evidence remains pinned to the commit.
- The article, metadata and source record are local drafts and have not been published.

