# Editorial source record: Noetarium adds models of economic evolution and revises tourism estimates

Prepared 23 November 2026, Asia/Tokyo. One news package covers five root commits since the tourism article, including two foundation updates. The article distinguishes implemented libraries, existing application changes and planned integrations. Sources and figures were reviewed without running scientific engines or suites.

## Review boundary

- Previous reviewed root: `82b5b425e3836fe4a708cab5a8fec1a95541c186`.
- Reviewed root: `d2d4f659a2716ada20b8deb5a342bd9788dd61f1`.
- Root range: five commits; 52 files changed, 4,214 insertions and 86 deletions, including foundation gitlink changes. Eleven existing gallery images changed; no new gallery filename was added.
- `98b9661fb73571e6607af0ca0a7f866b2df13d51`, 23 November 2026, 00:01:25 +09:00: accommodation overlap, ADR 0164.
- `3e4bde4956429fffa3c2707e74009a81da630f37`, 00:21:27 +09:00: evolutionary-economics design survey and notes.
- `676212077cd9af56e1adadfb07bce727faa6fba4`, 00:37:42 +09:00: tyche census/Price decomposition, decision 0035.
- `99057aeec08d250d4575287609ca889d892243b6`, 00:42:56 +09:00: economics selection module, ADR 0165.
- `d2d4f659a2716ada20b8deb5a342bd9788dd61f1`, 00:48:57 +09:00: nomos population games, decision 0017.
- Foundation pins at the reviewed root: tyche `2e293c28f174dcb8f54524e9aa9f31685482bacf`; nomos `cbda915426f14ef22abe28f0e24858743bd0b46c`. Decisions and check sources were read at these exact commits in their own repositories. Root submodule status and gitlinks agree.
- Initial tracked worktree clean. Existing untracked items: `development/ideas/2026-11-23-grammars-as-genomes.md`, its companion directory, `docs/[DONT COMMIT]TEMPERARY_NOTE.md`, `docs/news/` and `docs/reports/`. They were preserved. The grammar idea and its uncommitted materials are outside this article's scope.
- This task creates only the three new files in this news package. Earlier news articles and source records retain their original review boundaries and statements. The tourism limitation identified in the prior article is described here as a subsequent implementation revision, without claiming that its unknown overlap is now observed.

## Productivity accounting: committed evidence

All root paths below refer to `d2d4f659a2716ada20b8deb5a342bd9788dd61f1`.

- `development/release-notes/2026-11-23.md`, full source: all five stages, example results and planned next modules.
- `development/decisions/0165-the-economics-of-evolution-and-selection-among-firms.md`, full source: module placement, composition on tyche, five decompositions, mathematical checks and unbuilt reader/API/tool. The late nomos update implements the revision protocols that this earlier ADR still names as next; that chronological item is not repeated as an outstanding absence.
- `domains/economics/theory/selection-among-firms.md`, full source: weights, levels/logs, survivors/entrants/exiters, the five methods, the entry-reference example, constant-shift invariance, group selection and the distinction between accounting and causes. Its use of revenue productivity is not treated as proof of technical efficiency.
- `domains/economics/selection/include/economics/selection/productivity.hpp`, selected interfaces and calls: `Method`, panel-to-tyche record construction, method-specific reference forms and log conversion. The module is implemented code, not only a design proposal.
- `domains/economics/selection/tests/check_selection.cpp`, full source: hand-worked panel, common-growth example, level shifts, static Olley–Pakes, random panel identities and refusal cases. The file contains 18 check/require calls as described in ADR 0165; no check was executed in this editorial task.

### Article table arithmetic

The table is a rescaling of the committed common-growth fixture, not a new firm dataset:

- Every firm's productivity is 2 before and `2 + 1/4` after. Before weights: survivors 3 and 2, exiter 1. After weights: survivors 4 and 2, entrant 2. Entrant share is `2 / (4 + 2 + 2) = 1/4`.
- Total aggregate change is `gamma = 1/4` because every firm has the same productivity at each date.
- Dynamic Olley–Pakes entry: 0; Griliches–Regev entry: `s_E * gamma / 2 = 1/32`; Foster–Haltiwanger–Krizan entry: `s_E * gamma = 1/16`.
- Dividing each by `gamma` gives 0%, 12.5% and 25%, respectively. These are shares of the total measured growth, not entrant market shares, a causal effect of entry or a percentage increase in productivity itself.
- Every complete method still sums to the same change; other terms compensate for the different attribution. The article does not conflate a decomposition labelled learning with evidence of a learning mechanism.

## General census record: tyche

Read at `2e293c28f174dcb8f54524e9aa9f31685482bacf`:

- `development/decisions/0035-census-records-and-the-price-decomposition.md`, full source.
- `census/README.md`, full source: weighted populations at two dates, transmission links, arrivals by source, operators, exit reasons; reference forms; multilevel selection; second moments; composition of steps; records keyed by identity; exact rational checks and remaining gaps.
- `census/include/tyche/census/price.hpp` exists in the pinned tree and is the documented implementation target. This editorial task did not independently audit its entire implementation.
- The decision/README report 30 checks, including exact identities over 200 random records, source credits and interval composition. Those are committed reports and check descriptions, not fresh executions or empirical validation.
- The shared data structure is present. Reading heuresis search runs through the API and establishing causal contributions by counterfactuals remain future work. The article states that boundary and makes no novelty claim that Noetarium invented Price's equation or productivity decomposition.

## Population games: nomos

Read at `cbda915426f14ef22abe28f0e24858743bd0b46c`:

- `development/decisions/0017-population-games-and-evolutionary-dynamics.md`, full source: five revision protocols, their mean dynamics, Maynard Smith replicator, trajectory integration, incentive properties, Lyapunov functions and finite-population process.
- `games/include/nomos/games/dynamics.hpp`, selected signatures and adjacent implementation: protocol enum and matrix, closed-form field, trajectories, state-specific incentive checks and finite-population interface. Best-response ties use a selected rule; numerical trajectories are not an exact set-valued solution method.
- `games/tests/check_dynamics.cpp`, source read: protocol/field agreement on random games, Rock–Paper–Scissors cases, incentive properties, coordination, slow BNN convergence, Hawk–Dove, a dominated twin, logit fixed point and finite-population comparison. Some tool output was truncated; specific article claims are supported by the visible relevant assertions and the complete decision.
- The dominated-twin test uses a four-strategy bad Rock–Paper–Scissors game, a twin payoff lower by 0.1, Smith dynamics, initial shares 0.3/0.3/0.2/0.2, 300 time units and a check of recurrent share exceeding 0.10 after time 150. The article reports persistence qualitatively, without interpreting a finite trajectory as a fresh proof of indefinite survival or repeating the release's approximate one-fifth share as a universal bound.
- The decision reports 22 checks and a recorded finite-population deviation below 0.005; the source test accepts 0.02 for its 20,000-agent comparison. The article makes neither a new measured-accuracy claim nor a general finite-population error guarantee.
- Positive correlation at a state is not a theorem that aggregate payoffs always increase in every game. The article avoids that stronger interpretation. These dynamics do not yet provide an empirically estimated behavioural model of a city, industry or institution.

## Survey and implementation boundaries

- `research/literature/reports/Evolutionary economics models and methods.md`, selected sections: opening scope and provenance, headings of the five parts, distinction between identities/theorems/model propositions/simulation findings, §7.5 build order and §7.7–7.8 reporting/causal boundaries. The 2,128-line report and five companion parts were not independently audited in full.
- The report is explicitly a draft for design. Its provenance states that five research agents produced the parts; it is not presented as an external systematic review or peer-reviewed synthesis. Markers distinguish inspected evidence, records/abstracts and material resting on memory. The article only describes its role and coverage and does not adopt broad claims about the whole field's validation quality.
- The survey's 55 proposed known-answer checks are a roadmap catalogue, not 55 checks newly executed or passed by this release.
- At the reviewed pin the economics `selection` module, tyche census and nomos dynamics are implemented. `industry`, `diversification` and `adaptive`, the selection API/tool, a selected empirical firm-panel reader and the search-run accounting bridge remain unbuilt. The general nomos dynamics update supersedes the survey's earlier absence of revision protocols.
- Future relevance to regional/urban transitions and policy sensitivity is an editorial inference from the available objects and roadmap, explicitly framed as possible work requiring empirical records. No policy effectiveness or new measured productivity trend is claimed.

## Accommodation overlap revision

- `development/decisions/0164-platform-and-registered-nights-overlap.md`, full source: overlap rationale, formula, category proxies, five readings, propagated economics setting and revised figures.
- `api/python/science/visitors.py`, pinned diff: annual holiday-accommodation share, proxy monthly `registered_short`, `paid_nights` low/high calculations, engine-based origin totals, and five readings. `data/products/visitor_stock.py` now includes wider-region classes for cases needing them.
- `domains/urban-science/visitors/include/urban/visitors/visitors.hpp`, pinned diff: removal of a declared fraction in [0,1] of `min(platform, registered_short)` for each month, allocated over platform origins proportionally; no matched individual booking records.
- Selected lines of `applications/urban-studio/plugins/visitors/tools/{spending,levy,design,shock}.py`: overlap parameter defaults to 1 and revised nights enter spending, levy, class design and shock calculations. Regional value added and employment depend on that spending. Stock reports a lower and upper reading.
- **Conditional bounds:** actual monthly short-stay nights are not held in the product. A year's short-stay share is applied to all monthly registered nights, and Venice uses Veneto's share. Therefore the constructed interval depends on monthly/category and spatial proxies. It is not a measured deduplication result, a certified distribution-free bound on the true population, a sampling confidence interval or a complete tourism count. The article preserves this limitation rather than repeating the interface's stronger claim that no night is counted twice.
- Prague numbers are from ADR 0164 and the committed release, not recalculated through an engine: 22.6 million default versus 24.0 million upper-scenario nights; EUR 1,725 million total value added versus 1,829; approximately 43,700 persons employed supported versus 46,300; hypothetical flat EUR 2 levy revenue 44.6 million versus 47.2.
- These figures retain declared spending, baskets, price responses and model relationships. They are conditional outcomes, not observed declines in output, actual employment counts attributed causally to tourism, layoffs or actual municipal levy receipts.
- The old no-overlap setting is preserved for comparison. Prior ADRs 0156–0162 retain old figures with amendment links; the earlier news article also retains its own dated assessment. Rental classification in ADR 0163 is unaffected, since it did not add platform nights to establishment nights.

## External primary sources

Consulted on 23 November 2026:

- Melitz and Polanec (2015), *Dynamic Olley–Pakes productivity decomposition with entry and exit*, RAND Journal of Economics 46:362–375, DOI `10.1111/1756-2171.12088`: Harvard repository record <https://dash.harvard.edu/entities/publication/73120378-da22-6bd4-e053-0100007fdf3b> and publisher record located through search. Search supplied the authors, publication and abstract. Opening the author/repository PDFs timed out, and a later record request returned 429. This task did not independently read the full article. The news table's exact expectations are grounded in the fully read committed theory and check source, not a claim of a new full-paper audit.
- William H. Sandholm (2015), *Population Games and Deterministic Evolutionary Dynamics*, Handbook of Game Theory, chapter 13: <https://users.ssc.wisc.edu/~whs/research/2015_Handbook.pdf>. Despite the browser's misleading page title, the PDF title page identifies the chapter correctly. Abstract, contents and §13.9.2 example 13.30 were inspected for revision protocols, nonconvergence and the dominated-twin example. These support method context; the complete 76-page chapter was not audited against every implementation branch.
- Sandholm's book page, *Population Games and Evolutionary Dynamics*: <https://users.ssc.wisc.edu/~whs/book/index.html>. Author/publisher context and chapter structure consulted; the article links the more specific 2015 chapter for its example.
- Eurostat, *Accommodation offered via online platforms*: <https://ec.europa.eu/eurostat/cache/metadata/en/tour_ce_esms.htm>. Coverage of NACE 55.2 excluding hotels/camping, guest-night concept and §§15.3/19 overlap restriction checked. The metadata support the statistical problem, not Eurostat endorsement of Noetarium's proxy construction.

## Gallery inspection

The range modifies eleven existing tourism images and adds none for the new evolutionary-economics libraries. One updated image is included as a supporting figure; the cover fields are left empty so the article does not imply an interactive firm-productivity interface already exists.

- Image: `assets/gallery/city-visitors-02-readings.jpg` at the reviewed root.
- Dimensions: 1600 × 960; 265,130 bytes.
- SHA-256: `96b2fb49be7fe466703e7e6af20579be0245b4d90e585c78f37f10adc78adb62`.
- Visually inspected locally; exact equality with the reviewed Git blob verified. The picture shows five series: registered, platform low, platform high, unregistered and same-day additions. Its note reports Venice's revised default 127 per thousand and upper 146, with assumed additions separately identified.
- `docs/gallery.md` changed captions were reviewed. Some alt text still describes earlier figures/readings, so the article's description is based on the actual revised image and ADR 0164, not copied from stale alt text.
- Screenshot credit: Noetarium/Urban Studio, MIT. Source records: Eurostat accommodation, population and geography, reused with acknowledgement. Article caption retains the distinction between conditional overlap scenarios and uncertainty intervals.
- No image was created, modified or recaptured in this task.

## Editorial validation

Passed editorial checks: title, date, summary, slug, review pins and intentionally empty cover fields agree with the publishing JSON; author/editor/contact are visible at the article's end. All three files decode as UTF-8, have final newlines and contain no trailing whitespace. Eight distinct pinned repository URL targets resolve to blobs: six in the root repository and one in each foundation. Root gitlinks match both foundation pins. The figure's bytes and 1600 × 960 dimensions match this record. Git confirms five reviewed commits and eleven modified gallery images. Exact fraction arithmetic verifies the table's entry-contribution percentages as 0%, 12.5% and 25%. The article contains 1,341 words including summary, captions, credits and table after removing link destinations.

Final tracked-worktree diff is empty; the initial untracked idea, companion directory, notes, news and reports remain. No scientific engine, solver, simulation, scientific suite, model call, build, acquisition pipeline, figure generator, commit, push or publication was run for this editorial task.
