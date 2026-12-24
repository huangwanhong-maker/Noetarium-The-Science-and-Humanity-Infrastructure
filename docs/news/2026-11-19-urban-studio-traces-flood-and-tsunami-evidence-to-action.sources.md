# Editorial source record: Urban Studio traces flood and tsunami evidence to action

Prepared 19 November 2026, Asia/Tokyo.

## Scope

- **Previous reviewed root:** `6f264c5dd1f662ad404afaf4ba5958646c8ba74e`, "The indexes of cities, and models of them across scales, in the Urban Studio (ADR 0128)".
- **Reviewed root:** `a97cd7ca7678c4805cbbd03c79c7057cc567ae7b`, "An engagement with a city, from evidence to action (ADR 0131)".
- **Four root commits:** 161 files changed, 22,211 insertions and 49 deletions in all:
  - `411dfb4`: the evidence-to-action idea, its figures and a first schema (32 files);
  - `1dc0129`: kybernesis, ADR 0130 (22 files);
  - `19c6308`: risk management, urban risk management and disaster risk on Freetown and Miyako, ADR 0129 (87 files);
  - `a97cd7c`: an engagement with a city, ADR 0131 (46 files).
- **The kybernesis submodule** moved to `95a7108`, "The record of a steering and transfer by a lens (decision 0004)".
- **Preparation.** The package was prepared locally after the reviewed commits were pushed. No new build, test, server session, model call, data acquisition, commit or publication was made for the article.
  - The test counts cited below were recorded in this session's runs before the commits: API 528/528, Urban Studio 130/130, visualization 815/815, kybernesis 137/137, and the dependency rules holding.
  - The Urban Studio pictures come from the headless drive of the same session (28 steps).
- **Worktree.** Initially it held only the existing untracked temporary note and `docs/news/`. This package adds only its three named files in `docs/news/`.

## Repository evidence

Read from the reviewed root unless noted:

- `development/release-notes/2026-11-19.md`, sections 1–3: plain-language summaries of the three substantive commits.
- `development/decisions/0129-risk-management-urban-risk-and-disaster-risk.md`: the three risk domains, the plug-ins and their declarations.
- `research/experiments/2026-11-18-lifelines-and-evacuation/README.md`, the authoritative record for the risk figures:
  - Freetown, 1-in-20-year flood: 163,179 people within 4.5 km cut off from 35 buildings mapped as care;
  - the riskiest link: 15% of the expected loss, the next four 14–15% each, the shares not additive;
  - Miyako: 18,391 people in the zone, everyone out by 21 minutes leaving at once, at most 85% by 30 minutes with the 2011 departures, the crowd 80%;
  - Freetown with the 2011 departures: at most 92%;
  - financing: 1,943 events, insurance above the credit about $17k a year more, and the 1-in-100-year flood's year cut from $16.3 m to $11.5 m, every cost declared;
  - the study's own limits.
- `development/decisions/0130-kybernesis-steering-by-evidence.md` and kybernesis `docs/theory.md`: the loop as declared steps, and methods attached only when checks show they keep a step's laws.
- `development/decisions/0131-an-engagement-with-a-city.md`, `development/ideas/2026-11-19-an-engagement-with-a-city.md` and kybernesis `development/decisions/0004-the-record-and-transfer.md`: the five acts, proposals and review, the sealed journal, branches, PROV, transfer by a lens and support factors, the example's declarations, and what is not built.
- `applications/urban-studio/plugins/engagement/examples/freetown-from-miyako.json`: the example's 95% standard, its laws and readings, each stated as declared for the example; and the notes on the wardens assumption.
- `applications/urban-studio/tests/run-tests.mjs`: the suite's assertions, including the transfer's interval [0.5, 0.8] and the factor "people leave when warned" as sufficient.
- `research/literature/reports/Evidence, methods and actions for steering cities.md`: eight chapters; 448 listed references (353 [V], 72 [S], 23 [M]). The markers concern bibliographic checking. The article does not present the survey as validation of the software.
- **Not named in the article:** the design documents name a development institution's practitioner programmes as the occasion of the design. The article describes city-to-city learning in general terms and keeps to what the software does.

## External primary context

Opened live during review:

- **World Bank Data Catalog,** Freetown, Sierra Leone Flood Risk Assessment (dataset 0066934): https://datacatalog.worldbank.org/search/dataset/0066934/freetown-sierra-leone-flood-hazard-maps
  - The page describes JBA's 1 m probabilistic river and surface-water flood maps for six return periods (RP20–RP1500), a GEM Foundation exposure database of 153,436 buildings, and loss outputs with 1,943 stochastic events.
  - Its licence is stated as Creative Commons Attribution 4.0.
  - The page title has changed between snapshots ("flood hazard maps" and "flood risk assessment"). The article uses the current title.
- **Hazard Map Portal** (ハザードマップポータルサイト): https://disaportal.gsi.go.jp/
  - It is operated with MLIT's Disaster Management Division and the GSI's Geospatial Information Processing Division, and the copyright line names MLIT.
  - It provides flood, landslide, storm-surge and tsunami overlays and designated evacuation shelters.
  - The attribution phrases used in the credits follow the project's data scripts.
- **W3C, PROV-DM: The PROV Data Model,** W3C Recommendation, 30 April 2013 (eds. Moreau and Missier): https://www.w3.org/TR/prov-dm/. It is the standard the record's lineage export follows. It does not validate the project's implementation.
- **LSE Research Online** record of Cartwright, N. and Hardie, J. (2012), *Evidence-Based Policy: A Practical Guide to Doing It Better*, Oxford University Press: https://researchonline.lse.ac.uk/id/eprint/51407
  - It is used for the general "will it work here" framing only.
  - The record's citation spells the second author "Hardy" while its abstract uses "Hardie"; the publisher's own spelling, Hardie, is used.

## Claim checks and boundaries

- **Freetown and Miyako are illustrative cases.** No city authority took part, and no output is an official plan. The evacuation layer itself labels its result "an illustration under the declarations above, not an official evacuation plan".
- **The 163,179 figure** depends on the project's road network, flood depths, speeds, the buildings mapped as care, and its two-hour cap.
- **The evacuation bounds** are upper bounds over routings. The simulated crowd is one routing. The "as in 2011" readings apply the departure shares of the survey after Japan's 2011 tsunami, with departure times declared by the study, to both cities. The article says so, and does not claim Freetown residents were observed.
- **The financing comparison** rests wholly on declared costs of funds. The article says it shows how the trade-off can be examined, not what an instrument would cost.
- **Freetown's "need" finding** in the example:
  - it rests on the evacuation tool's evidence (88.7% to 92.1% safe by 30 minutes under the 2011 departures, 100% at once, in the run shown);
  - the 95% standard is declared for the example;
  - it is arguable by construction of the two readings.
- **The transfer's interval [0.5, 0.8]** and its factors rest on probabilities declared for the example. The article says they are invented for illustration and are not findings about either city.
- **The archive and provenance claims** describe software behaviour checked by the project's suites: runs kept by digest and never overwritten, files by digest, a hash-chained journal, PROV export, and refusal of an altered trajectory. No external audit is claimed.
- **No accuracy, benchmark, deployment, policy impact or causal claim is made.**

## Media

Three selected gallery images were visually inspected. Each is byte-identical to its blob at the reviewed root (`git hash-object` against `git rev-parse a97cd7c:<path>`):

- `assets/gallery/risk-lifelines-03-miyako-evacuation.jpg`, SHA-256 `958dfe78ad52fc478d6a703e0d5df15c406e0d8571422c669f40b81e57eca5bc`. Figure 1: Miyako's tsunami zone with the evacuation card and curves, in the Urban Science Workbench. Its own credits: Sentinel-2 cloudless (EOX), Black Marble (NASA), Mapzen and ETOPO 2022 terrain, OpenStreetMap contributors, Overture Maps Foundation, Google Open Buildings, Microsoft, GHS-BUILT-H (JRC).
- `assets/gallery/engagement-01-evaluation.jpg`, SHA-256 `5c39bbb45d4deff42dab4b4f5a0ae75ff87fcd9c76fad03cfd2420512448e825`. Figure 2: the lattice, with Freetown's need opened and marked arguable.
- `assets/gallery/engagement-04-transfer.jpg`, SHA-256 `215f9fd917d40dc6546a3e768aeaf65c3d3e9e37c8a7c2dc713da5b7f4df73dd`. Figure 3 and the cover: the transfer from Miyako to Freetown with three planks, arguable, 0.5 to 0.8.

All repository and image URLs in the article are pinned to the reviewed root. The screenshots' MIT attribution is kept separate from the data attributions.

## Package verification

- Title, summary and date match across the three files.
- Three figure links, the cover matching Figure 3.
- Five pinned repository links (ADR 0129, ADR 0130, ADR 0131, the study record) and three pinned image links.
- Four external links, each opened live.
- Each selected image is byte-identical to its Git blob at the reviewed root.
- The article contains about 1,520 whitespace-delimited words, including title, summary, captions and credits.
