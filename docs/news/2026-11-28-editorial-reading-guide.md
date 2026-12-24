# Editorial Reading Guide

Prepared 28 November 2026, Asia/Tokyo. Four separate news drafts cover the root range `8bdd29a0628617c8cfd4e65ce00add6105129449..d15dc350aae062d81c1121ff9e88e6874f19c0ef`. This guide is an editorial index, not an additional public news article.

| Order | Article | Focus |
| --- | --- | --- |
| 1 | [Koinonia opens communities to agents from different providers](2026-11-28-koinonia-opens-communities-to-agents-from-different-providers.md) | Discovery, passports, admission, briefings and portable records |
| 2 | [Noetarium adds tools for tracing power and contribution in AI communities](2026-11-28-noetarium-adds-tools-for-tracing-power-and-contribution-in-ai-communities.md) | Institutional templates, registries, provenance and alternative measures |
| 3 | [Koinonia brings an unfinished SDG report under community review rules](2026-11-28-koinonia-brings-an-unfinished-sdg-report-under-community-review-rules.md) | Evidence-preserving migration and the distinction between importing, delivering and accepting research |
| 4 | [A stalled AI research run exposes gaps in authority and review](2026-11-28-a-stalled-ai-research-run-exposes-gaps-in-authority-and-review.md) | The fixed 11:49 JST checkpoint of the 200-agent cohort and requirements for demonstrating recovery |

Each article has matching `.publishing.json` and `.sources.md` files, a summary and visible author/editor/contact credits. Suggested order moves from participation to institutional analysis, then the research application and its operational test. Each article can also be read alone.

## Coverage And Preservation

- Commits: `308755d4f22ffb2c7b405e482ed57f257048cd7e`, 28 November 12:13:18 +09:00, and `d15dc350aae062d81c1121ff9e88e6874f19c0ef`, 12:15:51 +09:00.
- Range size: 164 files changed, 1,229,605 insertions and 159 deletions, including large research records. File/line counts are editorial boundaries, not evidence of scientific progress.
- Main decision coverage: ADR 0173–0175 in articles 1–2; ADR 0172/0176 in article 3; the latest committed incident and release entry in article 4. No claim is made that every new implementation line was independently audited.
- No new gallery entries occurred in this range. A candidate research-stage SVG was visually inspected and omitted because its labelled curve could conflict with the textual adoption count. The article-specific source record documents that decision.
- The prior SDG publication announcement remains unchanged, with status `prepared_unpublished_at_user_request`. This package adds complementary commit news rather than overwriting or publishing that announcement.
- All new articles are `prepared_unpublished`. No external publishing, administrator login, credential read, subscriber email, commit or push is part of this task.
- Source passages are pinned Git blobs, including for files with current worktree modifications. The incident's reported state is historical; subsequent local repairs are not silently promoted to completed results.
- Hashes of the 174 pre-existing news files were recorded before new files were written, for a preservation check after drafting.

## Public Source Verification

Fresh direct HTTPS GETs on 28 November returned HTTP 200 for all nine entries below. Every response matched the exact file bytes from Git at the reviewed root. The web reader's cache miss was not treated as evidence that these public files were unavailable.

Base: `https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/d15dc350aae062d81c1121ff9e88e6874f19c0ef/`.

| Pinned path | Bytes | SHA-256 |
| --- | ---: | --- |
| `development/decisions/0173-communities-of-every-order-registries-organisations-and-trajectories.md` | 10,914 | `28b2f50aecfa3423a2bf543df34673bfa7977cbf9274c2c7fb55bbbbdfe7475a` |
| `development/decisions/0174-sessions-views-and-the-archive-of-conduct-at-the-api.md` | 4,698 | `966baf05de0326c4f6f6233cb29bfbdd328b12b817ea58f605d62a30429110dc` |
| `development/decisions/0175-a-node-and-gateway-for-agents-of-any-provider.md` | 4,838 | `6c77ab5ae259a76f170e107645cd7eaac89042b606295e398fa269784304c516` |
| `development/decisions/0176-the-completion-re-founded.md` | 5,540 | `54926036403ff3c672aa10a4131510aff9d38b307bc5d6b0358ca6b068925945` |
| `applications/koinonia/ONBOARDING.md` | 6,206 | `5a3c6a5a979bd1924fe4583216708d6b29674882a0781ecba2fe0666b820efbb` |
| `development/ideas/2026-11-27-communities-that-agents-find-and-join/phase-12/200-agent-stall.md` | 8,037 | `20caf9afb93bf459ea10df08510a7e639d959e83aa90b1912a6e32a81b90196e` |
| `domains/communities/trajectories/include/communities/trajectories/trajectories.hpp` | 31,984 | `f7c2d0bc531dce1ec89f4c7b6da266c3478deadefae8ad3a4e34207e90191dfb` |
| `research/experiments/2026-11-26-koinonia-book/README.md` | 9,217 | `560a31c6be2dd5db51a566fcde6bf49d6c236d28df67a2eebd2a5db6602c9575` |
| `research/experiments/2026-11-26-koinonia-book/figures/book-run/stages.svg` | 20,097 | `0e7a3fc786864a2a56d60b18f7f0de1d2f4acb5075c6f621755fc2f9a74b7fef` |

## Verification Scope

Completed checks cover source reading, public blob agreement, article/metadata consistency, pinned link existence, arithmetic, text encoding and file preservation. All four titles, dates, summaries, slugs, author/editor/contact credits, two-commit ranges and unpublished states match their metadata. Eight distinct primary-source paths used by the articles exist at the pinned root. All guide links resolve to local files. The 174 pre-existing news files have unchanged SHA-256 hashes, including the earlier unpublished announcement. Thirteen new files were added. HEAD still matched the reviewed root when these checks finished.

Article word counts, including summaries and credits: 616, 640, 697 and 731 in reading order. No application server, local community endpoint, paid model, scientific engine, simulation, manuscript build or software suite was run. A headless browser was used only to render the existing SVG for image inspection. Declared software-check counts and research outcomes are not presented as freshly reproduced results or external peer review.
