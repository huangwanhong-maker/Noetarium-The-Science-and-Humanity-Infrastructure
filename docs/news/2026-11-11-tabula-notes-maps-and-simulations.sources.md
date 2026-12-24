# Editorial source record — Tabula

## Scope

- Previous reviewed root: 82506ded3b1045e3adc4abf5e5182cda8d344e2f, the architecture article.
- Reviewed root: b1d099724944705b52bb434048e5a9f4a077fdc7.
- One new commit: A board for thought: Tabula, and subjects as its plug-ins (ADR 0090), 11 November 2026, 15:59:52 +09:00.
- Existing uncommitted changes include an AI-agent plug-in and ADR 0091, plus changes to Tabula's README, page, server, scripts, styles and tests. They are outside the reviewed commit and are not reported as released capabilities. All application reads for the article used Git objects rather than these modified working files.
- Existing news packages and the unrelated temporary note were left untouched. This task creates a local draft only; no commit, push or publication.

## Repository evidence

Root sources read at the reviewed revision:
- development/decisions/0090-a-board-for-thought.md
- development/release-notes/2026-11-11.md
- applications/tabula/README.md
- applications/tabula/plugins/market-analysis/modules/potential.py
- applications/tabula/plugins/market-analysis/modules/economies.py
- applications/tabula/plugins/market-analysis/modules/segments.py
- applications/tabula/plugins/market-analysis/modules/places.py (targeted data filtering and returned source)
- applications/tabula/plugins/agents/modules/diffusion.py
- applications/tabula/plugins/history/modules/canon.py (targeted date parsing and source warning)
- applications/tabula/plugins/research/plugin.js
- visualization/js/board/quantities.js (targeted grammar, interval arithmetic, units and dependencies)
- visualization/js/board/cards.js (targeted explicit Run/Run again controls)
- docs/gallery.md (section 26 and credits)

## External primary sources

- Bass, F. M. (1969), A New Product Growth for Model Consumer Durables, Management Science 15(5), 215–227. https://pubsonline.informs.org/doi/10.1287/mnsc.15.5.215
  - Publisher abstract and bibliographic record opened. Supports attribution of the established adoption model and its innovation/imitation interpretation. The original paper's empirical results do not validate Tabula's illustrative simulation. Implementation details are sourced to the committed diffusion module.
- World Bank, metadata for GDP per capita, current US dollars (NY.GDP.PCAP.CD). https://data360files.worldbank.org/data360-data/metadata/WB_WDI/WB_WDI_NY_GDP_PCAP_CD.pdf
  - Official search result identifies the economy-wide aggregate divided by population and its current-price basis. The web tool could not open this file because it returned application/octet-stream. A separate legacy DataBank glossary URL returned 404. No full metadata-file inspection is claimed.
  - The article's numerical economic coverage and market formula come from repository records and implementation. It avoids repeating the repository's loose description of GDP per capita as personal income: this is not measured household spending or demand.

## Gallery inspection

Opened and visually inspected:
- assets/gallery/board-01-market-size.jpg: cover and first article image. Six notes, including quantities and a question, beside three formula figures. Explicit text says the numbers are placeholders. Inputs include buyers 120k [100k, 140k], need 30% [20%, 40%], spend 240 [180, 320]. Displayed first total is 8.64M annually, with 3.6M–17.9M range. No currency is specified in this illustration; article does not invent one. The pen annotation circles the result.
- assets/gallery/board-05-how-fast-it-would-spread.jpg: second image. Shows two parameter notes, a module, a 40-by-40 lattice (1,600 simulated buyers), playback and comparison curves. Parameters are explicitly placeholders. No real customer observations or validated adoption forecast are claimed.

All eight gallery captions were reviewed. The geographic, research and history screenshots are described from captions and documentation, not claimed as individually visually inspected. The embedded images' local bytes are checked against their Git objects below. Public image HTTP availability is not established by local validation.

## Editorial boundaries

- This is a new software workspace, not a newly discovered empirical law or proof that reasoning quality improves. Benefits to teaching, research and discussion are expressed as potential uses.
- Supports/contradicts links encode user judgement. Neither note type nor link label establishes evidential truth or automated causal inference.
- Formula quantities update through the board's evaluation system. Python modules run explicitly and must be rerun to update their outputs after input changes. Do not imply that every model is automatically live or dependency-triggered.
- Interval bounds are scenario ranges, not posterior distributions, prediction intervals or confidence intervals. Repeated use of a quantity can widen an interval; units are labels, not dimensionally checked quantities.
- Template values are placeholders. The illustrative 8.64M result is not measured market size; no currency is assigned by the article.
- The potential module computes population (or urban population) times adoption share times GDP per capita times a spending share. It cannot establish disposable income, product-specific expenditure, demand, revenue or profit. No investment recommendation is made.
- 204 economies in 2023 and 1,677 Melbourne cafés/restaurants in 2024 are project-reported cached demonstrations, not current live catalogue counts. The City of Melbourne administrative area is not all metropolitan Melbourne. The separate 3D example is restricted to the central city (969 establishments in the development record); article does not claim all 1,677 are shown in 3D.
- K-means groups rows by selected scaled variables. No claim that these are validated buyer segments or that the reported explained spread establishes predictive performance. The article omits that statistic.
- Diffusion is a stochastic lattice demonstration with eight-neighbour or population-wide influence, alongside a discrete-time Bass reference recursion. Its run range is the minimum and maximum of simulated replicates, not a confidence band. Reference curves at parameter endpoints are separate from that run variation. No fit to observed adoption is claimed.
- History canons are unchecked language-model drafts. The date parser and timeline do not establish historical accuracy or perform the source-calendar conversions. Do not repeat a universal ten-to-thirteen-day offset across all history.
- Research templates organise hypotheses, readings and plans. The uncommitted AI-agent feature is excluded entirely.
- The first committed release has no simultaneous multi-user editing. A board file is portable, but it is not a self-contained executable environment with every dependency and dataset bundled.
- Physical stylus behaviour remains untested in the development record; mouse drawing was exercised. Automated test counts and headless-browser assertions are project-reported software checks, not independent scientific validation.
- No application server, scientific simulation, test suite or browser session was run for this editorial task. The work reviewed source and gallery evidence and performed structural/provenance checks on the draft package.

## Editorial validation

Results appended after checking the saved package.

- Publishing JSON parsed; title, summary, date, cover and visible end credits match the article.
- Root HEAD remains at the reviewed revision; one new commit since the architecture article.
- All 13 listed repository sources and every GitHub article source link resolve to existing pinned Git objects.
- Both selected images decode and match pinned Git objects byte for byte:
- board-01-market-size.jpg: 1500 x 950; SHA-256 62c5bf480e4def14dd745bad88a453192dedc5f61a0a06c3058198a769374ae6.
- board-05-how-fast-it-would-spread.jpg: 1500 x 950; SHA-256 ff1be6fe4aff522a6f22682bfc54f43ba0489b461d3123f2e123217f1193cb05.
- Placeholder arithmetic checked: 120,000 x 0.30 x 240 = 8.64M, endpoint products 3.6M and 17.92M. A 40 x 40 lattice has 1,600 agents. These checks do not validate market inputs or the diffusion model against observations.
- Article including title, summary, captions and credits: approximately 1142 whitespace-delimited words; summary: 51 words.
- Validation was editorial and structural; no scientific or application test suite was rerun.
