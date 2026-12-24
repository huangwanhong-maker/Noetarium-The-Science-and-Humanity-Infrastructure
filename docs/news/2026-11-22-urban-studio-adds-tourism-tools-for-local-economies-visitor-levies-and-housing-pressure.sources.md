# Editorial source record: Urban Studio adds tourism tools for local economies, visitor levies and housing pressure

Prepared 22 November 2026, Asia/Tokyo. One article covers the eight new commits after the preceding household-risk, housing and service-access package. Demonstrations were reviewed from committed sources; no application, scientific engine or test suite was run for this article. Cached-product inspection and simple editorial arithmetic are identified separately below.

## Review boundary

- Previous reviewed root: `8020d6f0648f187f410ce6721c8df2292cbc8276`.
- Reviewed root: `82b5b425e3836fe4a708cab5a8fec1a95541c186`.
- Range: eight commits, 73 files changed, 4,703 insertions and nine deletions; 12 new gallery images.
- `fdc6414f41a03480a2fe26528d7f1f5e46d0e937`, 22 November 2026, 16:17:08 +09:00: visitor stock, ADR 0156.
- `54798d014a8a236d4d3986196d87bbcc92e9dd0a`, 16:44:43 +09:00: tourism accounts and levies, ADR 0157.
- `1fe1cde7575edf9bb353193d0e69f41511284b0d`, 17:08:10 +09:00: recovery and inoperability, ADR 0158.
- `967c6e4f6ae92ce61be465f3ef31a08c05ec446d`, 17:28:30 +09:00: regional tables, ADR 0159.
- `04fe0fa0ad6c23e73f6efd299f054f8c64229664`, 17:43:51 +09:00: two regions, ADR 0160.
- `603f8ede16f32508c678d0f18eaec6b2c5fd48e0`, 17:55:17 +09:00: employment, ADR 0161.
- `674ddd08ffdbd4670fda8ed651348978df8867d7`, 18:07:56 +09:00: levy design, ADR 0162.
- `82b5b425e3836fe4a708cab5a8fec1a95541c186`, 18:26:53 +09:00: rental housing pressure, ADR 0163.
- Initial tracked worktree clean; existing untracked categories were `docs/news/`, `docs/reports/` and `docs/[DONT COMMIT]TEMPERARY_NOTE.md`. Existing files were preserved. This task writes only its new three-file news package.
- All article repository links refer to the reviewed root. Later additions within this range supersede earlier ADR remaining-work lists: regionalisation, two-region accounts, employment, banded levies, caps and dual prices are present by the final pin.

## Material finding: overlapping accommodation series

Eurostat's platform-accommodation metadata, sections 15.3 and 19, explicitly say that platform data (`tour_ce`) cannot be added to registered-accommodation occupancy data (`tour_occ`) to calculate market size, because coverage overlaps. Official source: <https://ec.europa.eu/eurostat/cache/metadata/en/tour_ce_esms.htm>, browsed 22 November 2026; metadata updated 2 October 2026.

The reviewed implementation currently adds these series without overlap adjustment:

- `api/python/science/visitors.py`, `readings()`: the second through fourth readings include both `registered` and `platform` sources.
- `domains/urban-science/visitors/include/urban/visitors/visitors.hpp`, `stock()`: sums selected source nights into overnight presence, with no deduplication term.
- `applications/urban-studio/plugins/visitors/tools/spending.py`, line 57 at the pin: adds registered and platform nights by origin; for places requiring allocation, lines 59–62 add allocated platform nights. The spending then feeds regional accounts and shock examples.
- `applications/urban-studio/plugins/visitors/templates/european-cities.json`: the spending, levy, design and shock steps use the combined demonstration inputs.

The article therefore does not present the release's combined 146/47 visitors-per-thousand figures, platform shares or 24-million-night Prague total as established market measurements. It instead uses a registered-only visitor comparison computed from the inspected cache. Quoted economic totals are explicitly conditional prototype outputs with the unreconciled input limitation beside the figures. The levy chart's caption and publishing cover credit also qualify absolute sidebar totals. Neither passing accounting identities nor hand-worked checks resolve this statistical coverage issue.

No implementation or upstream documentation was edited as part of this editorial task. No corrected combined total or corrected economic result is claimed.

## Committed design and implementation evidence

All paths below were read at `82b5b425e3836fe4a708cab5a8fec1a95541c186`, using Git objects. All eight ADRs and the new release-note sections were read in full. Implementation/check sources were read in full or in the selected portions identified here; none was executed.

### Visitor presence: ADR 0156

- `development/decisions/0156-the-visitor-stock.md`: nights/day stock, domestic/foreign origin, monthly intensity and seasonality, explicit rates for unregistered stays and same-day visitors, wider-region platform allocation and remaining needs.
- `data/products/visitor_stock.py`, full source: Eurostat `tour_occ_nin2m`, `tour_ce_omn12`, `tour_occ_arn2`, `tour_occ_nin2`, population `demo_r_pjanaggr3` and area `reg_area3`; six NUTS geographies, withheld values retained as null. Venice's platform source is Veneto and requires allocation; it is not a direct city observation.
- `api/python/science/visitors.py`, full source: product loading, place transformation, declared readings and allocation, spending basket, regional compositions, employment coefficients and rental cache loading.
- The article defines presence as average overnight accommodation-based presence. It does not equate monthly averages with real-time headcounts, the total number of distinct annual visitors or the population present by hour. Unregistered and day-visit rates are declarations, not observations.

### Tourism accounts and regionalisation: ADRs 0157, 0159 and 0160

- `development/decisions/0157-tourism-accounts-and-levies.md`: spending by product, conversion to basic prices, direct versus supply-chain value added, imports, taxes, accounting identity and constant-elasticity levy incidence. A full Tourism Satellite Account remains unbuilt.
- `development/decisions/0159-a-regions-own-table.md`: SLQ, CILQ, FLQ and AFLQ options; declared FLQ delta; purchases from the rest of the country; national productivity assumption. Employment is in ten broad groups mapped to 65 products, not surveyed regional product-level production.
- `development/decisions/0160-two-regions.md`: city/rest construction, interregional feedback, national aggregation identity, and example totals. Preserving a national total is a property of the construction, not evidence validating its inferred spatial split.
- `domains/economics/regional/include/economics/regional/regional.hpp`, selected interfaces/comments: scaling national coefficients by location quotients, residual domestic purchases and two-region construction.
- `applications/urban-studio/plugins/visitors/templates/european-cities.json`, full source: 2024 accommodation inputs, Czechia's 2022 table, foreign spending EUR 130 per guest night, domestic EUR 80, declared basket and basic-price share 0.85; national, FLQ city-only and two-region modes. These are scenario inputs, not a city expenditure survey.
- `applications/urban-studio/plugins/visitors/tools/spending.py`, selected calculation/output lines: input addition, model calls and accounts reporting.
- Article values EUR 1,829 million national value added, EUR 1,498 million in Prague and EUR 331 million elsewhere are from ADR 0160, rounded to EUR 1.83/1.50/0.33 billion and labelled conditional. Total value added includes direct value added and is not added to it again.
- ADR 0159's city-only loss of EUR 423 million is not confused with the two-region city's EUR 430 million: the latter includes feedback from the rest of Czechia. The article uses the final two-region case.

### Recovery and employment: ADRs 0158 and 0161

- `development/decisions/0158-recovery-and-inoperability.md`: linear static/dynamic interdependency model, declared sector recovery, unbounded-horizon loss, demand versus initial capacity loss, different sector rankings and missing full ARIO features. Its statement that lost demand has a recovery-rate-independent unbounded total is a property of this model, not a universal economic conclusion.
- `development/decisions/0161-jobs-supported-and-lost.md`: persons employed per output unit, jobs supported directly and throughout supply chains, and job-years lost; broad-group coefficients, national productivity and lack of hours/occupations/wages.
- `applications/urban-studio/plugins/visitors/tools/shock.py`, selected lines: separate demand fall and initial capacity closure, recovery periods, horizon and employment-equivalent output.
- The template's `v-shock` step includes a 30% initial lodging/food capacity closure and produces about EUR 731 million of output loss. This is distinct from its `v-two` demand-only step with `lodging_closed: 0`, which the article and selected figure use: a 50% spending fall for 90 days, sector-alone recovery to 1% in 60 days, 365-day horizon, approximately EUR 543.9 million output loss, EUR 430.0 million in Prague and EUR 113.9 million elsewhere. ADR 0160 rounds these to 544/430/114.
- ADR 0161 and the selected two-region screenshot give approximately 5,700 job-years (screenshot 5,714). The article explicitly avoids interpreting this as observed or forecast layoffs, newly created jobs or full-time equivalents.
- `domains/economics/recovery/tests/check_inoperability.cpp`, selected source expectations: static Leontief equivalence, dynamic convergence, declared standalone recovery, indirect loss and long-horizon closed-form comparison. These are software/mathematical checks, not empirical shock validation.

### Levies: ADR 0162

- `development/decisions/0162-the-design-of-levies.md`: class-specific flat and percentage charges, cap-equivalent levy and scarcity rent, resident/visitor prices and conditional margin calculations. Ramsey pricing, budget constraints and use of levy proceeds remain unbuilt.
- `applications/urban-studio/plugins/visitors/tools/design.py`, selected model/output lines, and the full template: guest-night prices EUR 90/50/25/60 for hotels/holiday lodging/camping/platform rentals; flat EUR 2; rate 3%; demand elasticity -0.6 and supply elasticity 2; cap 90%; fully declared attraction inputs.
- Article charge-to-base-price examples are simple editorial arithmetic: 2/25 = 8%; 2/90 = 2.222...%. These proportions do not measure final economic incidence, and the article states that pass-through depends on price responses.
- Absolute revenue comparisons EUR 47.4 million/EUR 56.6 million, cap-equivalent EUR 19.54 and EUR 422 million scarcity rent were reviewed but not reused numerically in the article because of the unresolved accommodation input and unestimated local behavioural parameters. They remain visible as conditional outputs in the screenshot sidebar, explicitly qualified in its caption/cover credit.
- No existing tax law, current municipal rate, optimal local policy or legal administrative application is claimed.
- `domains/economics/tourism/tests/check_tourism.cpp`, selected expectations: jobs arithmetic, finite/full pass-through, burdens summing to revenue, revenue maxima versus search bounds, banded charge shares, cap-equivalent calculation and dual-price surplus. Source inspected only.

### Short-term rentals: ADR 0163

- `development/decisions/0163-short-term-rentals-and-housing-pressure.md`: review-based booked nights, stay length, review-rate alternatives, 70% cap, night and host-size classification, area totals and concentration. Dwelling-stock denominators, rents, causal effects, other platforms and listing entries/exits are unbuilt.
- `data/products/platform_rentals.py`, full source: Inside Airbnb detailed listing snapshot; area, room type, reviews over twelve months, minimum nights, price, host, host listing count, availability and anonymised location; date and CC BY 4.0 credit.
- `applications/urban-studio/plugins/visitors/tools/rentals.py`, full source: 2026 listing snapshot, Eurostat 2024 facility nights/stays for mean stay, alternative review rates 0.3/0.5/0.7, threshold more than 90 estimated booked nights, additional multi-listing-host criterion, areas and concentration. Calendar availability is read but not equated with bookings.
- The use of facility nights (`LSTY`) divided by stays (`STY`) avoids substituting guest nights (`NGT_SP`) in stay length; these units are explicitly distinct in Eurostat's metadata.
- Committed example: 11,804 listings, 9,865 entire-home listings, mean stay 3.15, central classification 4,882, review-rate range 4,075–5,856 and central Praha 1 share 41%. An additional host-size reading gives 8,312; omitted from the article for length.
- The article reports threshold-qualified entire-home listings. It does not establish 4,882 distinct residential dwellings withdrawn, prior residential availability, causal rent effects or the proportion of the dwelling stock affected.
- The 2026 snapshot and last-twelve-month reviews are not contemporaneous with the 2024 platform benchmark/mean stay. Therefore the release's 63% benchmark ratio is not reproduced as validation. Coverage and dates differ.
- `domains/urban-science/rentals/tests/check_rentals.cpp`, selected expectations: review conversion, minimum stay, occupancy cap, threshold and host rules, host concentration, area addition, review-rate monotonicity and invalid inputs. Tests were read, not run.

### API check source

`api/tests/check_visitors.py` was read: hand-specified visitor stock and allocation, accounting balance, levy equilibrium, finite versus unbounded recovery totals, regional and two-region aggregation, employment equivalents, cap-equivalent levy, rental conversion and malformed-month rejection. Those expectations support understanding the intended software interfaces. They are not independently rerun results, external peer review or empirical policy validation.

## Cached-data inspection and arithmetic

These products are ignored cache files, not blobs pinned by the article's repository links. Their content was read without modification or reacquisition and is identified by hash. Provider-level data were not freshly downloaded or reconciled during this task.

| Local file under `data/cache/products/` | SHA-256 |
| --- | --- |
| `visitors/european-cities-2024.json` | `d8790d72a2e919f2c9debcd7a1ce7cad7fd0dc10c2a3e51f5c3b6edb541762b9` |
| `platform-rentals/prague-2026-09-20.json` | `56cc753794307ddad52bc550dbb0f58b942c0cf39916fbe509fa5dd95ab199bf` |
| `input-output/CZ-2022.json` | `8078be7d508e74d5989c7b03cb72b33c3bee6a45da969455f96d0efa359789c7` |
| `regional-employment/CZ01-2022.json` | `8fb38c172762235d3b93ef24dc9a12926842449a01e582d9148968a2e4cdcfe9` |

- Visitor product fetched stamp `2026-11-22T09:18:09Z`. All 12 registered months by domestic and foreign origin are present for all six places. Platform values are kept separate for the editorial visitor comparison.
- Metropolitan City of Venice (`ITH35`): 38,843,565 registered guest nights, population 835,405. `38,843,565 / 366 / 835,405 * 1000 = 127.0401`, rounded to 127. The geography includes the wider metropolitan territory, not only Venice's historic centre.
- Prague (`CZ01`): 18,279,256 registered guest nights, population 1,384,732. `18,279,256 / 366 / 1,384,732 * 1000 = 36.0671`, rounded to 36.
- These calculations merely sum cached records and divide by days/population; no visitor engine was called. They differ intentionally from the release's combined registered-plus-platform readings. They do not purport to be complete visitor population estimates or live occupancy counts.
- Listing product fetched stamp `2026-11-22T09:09:53Z`: 11,804 rows, 9,865 with type `entire`, counted directly. The booked-night classification results come from the pinned demonstration, not a rerun of the rental model.
- Czechia's input–output product has 65 products, reference year 2022, fetched stamp `2026-11-22T07:23:32Z`; regional-employment product reference year 2022, fetched `2026-11-22T08:45:40Z`.

## External primary sources

Browsed 22 November 2026:

- Eurostat, *Accommodation offered via online platforms*: <https://ec.europa.eu/eurostat/cache/metadata/en/tour_ce_esms.htm>. Source concepts, facility nights versus guest nights, coverage, sections 15.3/19 on overlap, and updated metadata date read. The article paraphrases the statistical restriction and does not use the data for administrative identification of properties or owners. The record's historical 2024 four-platform coverage is distinct from the current three-platform description after Tripadvisor's exit.
- Eurostat, *Occupancy of tourist accommodation establishments*: <https://ec.europa.eu/eurostat/cache/metadata/en/tour_occ_esms.htm>. Coverage and monthly accommodation reporting read for the registered-only comparison. No claim is made that accommodation statistics capture all same-day or private-home visitors.
- Eurostat, *ESA supply, use and input-output tables: Methodology*: <https://ec.europa.eu/eurostat/en/web/esa-supply-use-input-tables/methodology>. Domestic production, product transactions, imports and supply/use identities read. Supports method context, not validation of this regionalisation or its economic forecasts.
- Inside Airbnb, *Data Assumptions*: <https://insideairbnb.com/data-assumptions/>. Read for snapshots, calendar ambiguity, review-rate model, minimum-stay adjustment, occupancy cap and anonymised locations. The provider's assumptions motivate a model, not a measurement of actual dwellings removed from residential use. No review-rate constant is represented as locally estimated in Prague.
- Inside Airbnb and Eurostat data credits are retained visibly in the article and cover metadata. No outside person or institution is quoted as endorsing Noetarium.

## Gallery evidence

Three images were visually inspected, their dimensions read, and local bytes compared with the exact reviewed-commit blobs. No screenshot was generated, edited or rerun during this task.

| Image under `assets/gallery/` | Bytes | Dimensions | SHA-256 |
| --- | ---: | --- | --- |
| `city-tourism-04-design.jpg` | 244,976 | 1600 × 960 | `774599ec490eb1955fa43285febcea2c89e97810e1ca2f71be7803b881292b6b` |
| `city-regional-02-two.jpg` | 262,986 | 1600 × 960 | `3ac7356524fd5e05a216c04c1d27621de7843f5526907f01bbc383200f43cf10` |
| `city-rentals-01-areas.jpg` | 250,021 | 1600 × 960 | `b7bb25625619009f4115eedff91991d95a2ca16c308a236284592d42cb13aea2` |

- Cover: levy-design comparison. Main bars are charge/declared-base-price ratios. Caption and publishing credit distinguish these from economic incidence and qualify sidebar absolute totals.
- Two-region figure: demand-only shock, not the separate 30% capacity-closure case. Caption notes declared spending/recovery and the shared input limitation.
- Rental figure: caption explicitly interprets the interface's withdrawal label as a classification rule, not established residential displacement.
- `docs/gallery.md`, sections 54–54.3, 55 and 56: descriptions, sources and capture method reviewed. Gallery credits: Noetarium screenshots MIT; Eurostat reused with acknowledgement; Inside Airbnb CC BY 4.0. Images were originally captured on 22 November through `applications/urban-studio/tests/drive-city.mjs`, isolated server store, template projects and page tool calls. That original capture is distinct from this editorial review.

## Editorial validation

Passed editorial checks: title, date, summary, slug, cover and review pins agree between the article and publishing JSON; author/editor/contact are visible at the end; all three files decode as UTF-8, have final newlines and contain no trailing whitespace. All 12 distinct repository URL targets resolve to blobs at the reviewed commit. The three images match their pinned bytes and are 1600 × 960 pixels. Eight commits and 12 newly added gallery images were recounted from Git. All four cache hashes still match this record. Registered-only visitor arithmetic was checked again at 127.0401 and 36.0671 per thousand. The article contains 1,570 words including summary, captions and credits after removing link destinations.

Final tracked-worktree diff is empty, and the initial untracked news, reports and temporary-note categories remain. This validation concerns the news files and their provenance. No engine, solver, simulation, scientific test suite, model call, build, acquisition pipeline, figure generator, repository commit, push or publication was performed for this article.
