# Editorial source record — Tabula AI agent

## Scope

- Previous reviewed root: b1d099724944705b52bb434048e5a9f4a077fdc7, the Tabula introduction.
- Reviewed root: 13c3e0335214ad64a8900050f9f8cb2f61c8f204.
- One new root commit, 11 November 2026: An agent on the board (ADR 0091).
- Initial status contained untracked Agora, markets-domain, market-place data-product and map-plane work. Those additions are outside the committed review and were not used as new article features. Existing news packages and the temporary note were left untouched.
- Local news draft only. No commit, push, publication, provider request, credential access or application-server launch.

## Repository evidence

Sources read at the reviewed revision, with targeted reads where indicated:
- development/decisions/0091-an-agent-on-the-board.md
- development/release-notes/2026-11-11.md (new section)
- applications/tabula/README.md (agent sections and related limitations)
- applications/tabula/plugins/ai-agent/tools.js (tool definitions, prompt, capability filtering, executor, schedule validation, module calls)
- applications/tabula/plugins/ai-agent/agent.js
- applications/tabula/plugins/ai-agent/server.py (provider implementation and settings handling)
- applications/tabula/tests/agent-checks.mjs (targeted permissions, scripted conversation and failure cases)
- applications/tabula/tests/check_agent_server.py (test design and mock-provider description)
- docs/gallery.md (new agent captions)

The plug-in has no separate README at this commit; its application README and ADR supply the feature documentation. A failed attempt to read a nonexistent plug-in README was followed by those sources.

## External primary source

- Anthropic, How tool use works: https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works
- Official documentation found through web search explains client-side tool calls: the model returns structured arguments, the application executes the operation, and a tool result is sent back. Article uses this only to contextualise the architecture and attributes Tabula's specific implementation to the repository.
- No live availability or performance claims are made for the model-version names hard-coded in the project. The article states only that the committed provider integration is Claude through Anthropic.

## Visual inspection

All three new images were opened locally:
- assets/gallery/board-09-an-agent-sizes-a-market.jpg: cover and first article image. Six assumption notes, one figure with buyers/market-sales/cafe-sales formulas, an installed places module and a map. The response explicitly labels all six assumptions as made-up placeholders. The returned table is 1,677 establishments in the City of Melbourne's 2024 CLUE record.
- assets/gallery/board-10-what-the-agent-may-use.jpg: second article image. Settings show provider/key/model/effort, plug-in selections, separate module-execution toggle, and text explaining that board content goes to the provider. The key field is a placeholder, not a disclosed credential.
- assets/gallery/board-11-a-plan-drawn-by-the-agent.jpg: supporting demonstration, described but not embedded. Existing brainstorm beside a Gantt plan, a drawn underline and a linked risk note. The user asks for a six-week plan; screenshot dates are 16 November to about 23 December 2026. The article does not assert an exact six-calendar-week duration or validate practical feasibility.

The ADR describes a separate earlier market demonstration with five assumptions, a 236k annual result and different token counts. The published gallery shows six assumptions and a 788k cafe-sales result. These are not merged. The article avoids treating either run's sales outputs or token counts as a benchmark.

Public image URLs use the reviewed root. Local decoding and byte identity checks do not establish public HTTP accessibility.

## Claim boundaries

- This adds natural-language operation of existing board objects and installed plug-ins. It does not introduce a new scientific estimator, establish an empirical discovery or demonstrate improved research quality.
- The cafe example distinguishes generated placeholders from module-returned census records. Neither those records nor the model's arithmetic validates product demand, revenue or profit. No numerical sales estimate is presented as evidence or financial advice.
- The agent has fourteen declared tools. Their scope is board editing and existing modules; no general-purpose arbitrary-code tool is offered. This is not a claim that all installed modules are harmless or sandboxed; they run with the server user's authority.
- Permissions govern templates, cards and module use. Basic board operations remain available, and these controls are not per-note data-confidentiality rules. The agent reads structured board content, which is sent to its configured provider.
- Tool descriptions, execution checks and software tests support permission enforcement for the implemented paths. The article does not claim a comprehensive security audit.
- Board mutations enter undo history. A whole agent turn is not one undo step, and a module call can create or update a card before returning its result. The article does not promise one history entry per tool call, global atomicity of every call, or reversal of external computation/API activity through board undo.
- Schedule syntax is checked before adding the schedule. The article distinguishes syntactic validity from feasibility or scientific validity. Failed module runs can leave a module card and an error; no blanket assertion that every failed action leaves all state unchanged.
- Generated assumptions and sources are requested by the prompt, not independently verified. Labelled facts, supporting links and model-provided citations can still be wrong.
- The agent does not receive rendered pictures of the board's images/charts/strokes; it receives structured descriptions and can read table values. No visual chart interpretation capability is claimed.
- Only one provider integration is implemented. Extension hooks are not working integrations with additional providers. No OpenAI support is claimed.
- The saved key is stored outside the served data cache and is not returned in full by the settings response. The article does not claim encryption at rest or that the browser never handles a key when the user types it.
- Conversation continuity is held in the page for the visit, not persisted as a durable conversation archive. Board saving is distinct from conversation saving; a complete reproducibility package is not claimed.
- The reported 108 automated checks include 65 new checks; scripted models and test providers make no real model calls. The 32 assertions in two live browser drives are project-reported and not part of the automated suite. No new tests or live demonstrations were executed for this article.
- Uncommitted Agora/markets work remains outside scope.

## Editorial validation

Results appended after checking the saved article package.

- Publishing JSON parsed; title, summary, date, cover and visible credits match the article.
- Root HEAD remains at the reviewed revision; one new commit since the Tabula introduction.
- All nine listed source paths and every GitHub article citation resolve to existing pinned Git objects.
- Fourteen declared tools confirmed in the committed tools.js.
- All three inspected images decode and match their pinned Git objects byte for byte:
- board-09-an-agent-sizes-a-market.jpg: 1600 x 1000; SHA-256 6f4c64f3482bb4ea4f2f8987c2087b5ab30975c93ed315cb54ad255c33bb272d.
- board-10-what-the-agent-may-use.jpg: 1600 x 1000; SHA-256 c663b1ef006cb02eeced69ee48126c58de2aae2f6ca644cea7fabf9fbb34a073.
- board-11-a-plan-drawn-by-the-agent.jpg: 1600 x 1000; SHA-256 fcc62c5171df1e5681dc05344e498c34b9a64c774bba106c769d5be5425e1de0.
- Article including title, summary, captions and credits: approximately 1139 whitespace-delimited words; summary: 52 words.
- Checks were editorial and structural. No live provider call or scientific/application test suite was run.
