# Editorial source record: Urban Studio adds regional employment and industrial diversification analysis

Prepared 23 November 2026, Asia/Tokyo. The article covers the new regional-economy implementation since the economic-evolution/tourism revision package. It reports a historical demonstration, not current regional labour-market conditions or the causal impact of development policies. No scientific engine, model or application was run for the editorial review.

## Review boundary and preservation

- Previous reviewed root: `d2d4f659a2716ada20b8deb5a342bd9788dd61f1`.
- Reviewed root: `869fe38afac257cd9b5d51ad5b498a8ff6b8e443`.
- One root commit, 23 November 2026, 02:45:24 +09:00: *The structure of regional economies (ADR 0166)*.
- Root range: 31 files changed, 974 insertions and 15 deletions, including two foundation gitlink advances; three new gallery JPEGs.
- nomos pin: `6a7c95a75056a938085a3110383af7fc32363430`, advancing from `cbda915426f14ef22abe28f0e24858743bd0b46c`, decision 0018.
- tyche pin: `6a041ac999101628d34525030f4390e2b8b4f42b`, advancing from `2e293c28f174dcb8f54524e9aa9f31685482bacf`, decision 0036.
- Initial root tracked worktree clean; foundation tracked status also clean when inspected. Existing untracked items: `development/ideas/2026-11-23-grammars-as-genomes.md`, its companion directory, `docs/[DONT COMMIT]TEMPERARY_NOTE.md`, `docs/news/` and `docs/reports/`. They were preserved and excluded from this review.
- Only the new article, publishing JSON and this source record are written. Prior news files retain their original scopes and pins. The earlier selection/productivity library is not described as newly gaining its own interface: the new Urban Studio tool concerns regional diversification.

## Committed source evidence

All root paths below refer to `869fe38afac257cd9b5d51ad5b498a8ff6b8e443`.

- `development/release-notes/2026-11-23.md`, new section 6: functions, demonstration, AUC and development fixes.
- `development/decisions/0166-the-structure-of-regional-economies.md`, full source: framework, data, implementation, historical results, reference definitions and limitations.
- `domains/economics/theory/regional-structure.md`, full source: shift-share identity; country reference assembled from included regions; entropy grouping; location-quotient threshold; proximity/density; two-date rank comparison and complexity interpretation.
- `domains/economics/diversification/include/economics/diversification/structure.hpp`, full source: paired-date missing-cell mask, incidence and density at both dates, country reference sums, per-region metrics, threshold crossings, candidate counts, later-date opportunities, rank comparisons and complexity refusal. Missing pairs are represented as zero in the analytical matrices, so neither date registers an artificial change; the masking does not recover unknown employment or eliminate its effects on shares and density.
- `data/products/regional_structure.py`, full source: Eurostat `sbs_r_nuts06_r2`, indicator V16110, two-digit NACE divisions, NUTS 2 filtering, retention of null cells, country cases and filtering for observations at both dates.
- `applications/urban-studio/plugins/economy/README.md` and `templates/regions-of-europe.json`, full source: interactive tool and Czechia/Germany demonstration steps, 2011/2019, threshold 1. The README's phrase “read as nothing” is interpreted through the actual paired-date masking, not as a claim that missing employment is truly absent.
- `applications/urban-studio/plugins/economy/tools/structure.py`, calculation/output portions and final interpretation note: whole-case assessment before display filtering; country-selected region table, shift-share chart, 24-industry chart display and historical test summary. Displaying Czechia or Germany does not refit relatedness on only those regions.
- `api/python/science/diversification.py`, full source: cached-product loading, country references, section groups and null preservation in request construction. `api/cpp/science/diversification.hpp`, selected output lines: entry/exit rank statistics, candidate/holding counts and per-region fields.

## What the measures mean

### Shift-share

The country's growth and industry growth rates come from the sum of included regions after paired-date masking, not an independent full national-employment series. For each regional industry, the national-share and industry-mix terms plus the residual equal its observed change. The residual labelled competitive is descriptive; it does not identify competitiveness, management quality, infrastructure benefits or a policy effect.

The selected gallery table provides Prague's exact displayed figures:

- Covered comparable employment: 648,234 in 2011; 781,855 in 2019; change 133,621.
- National component 53,737; industry mix 12,832; competitive residual 67,052. These add to 133,621; the article rounds the components to hundreds and says about half lies in the residual.
- Counts concern persons employed in retained local-unit activity cells. They are not all regional jobs, full-time equivalents, cumulative jobs created or a causal attribution of job creation.
- The source reports large German regional residuals and explicitly leaves economic change versus recording change unresolved. The article retains that issue without claiming the particular recording discontinuity has been diagnosed.

### Variety and relatedness

- Variety is measured by entropy, with NACE sections as the broad groups and divisions within them. Related plus unrelated variety sums to total entropy by the chain rule. The grouping is taxonomic; the tool does not observe skill overlap or knowledge transfers directly.
- nomos's `incidence()` calls `location_quotients()` on the whole regions-by-industries table and sets a holding when the quotient reaches the threshold, 1 by default. This compares an industry's regional employment share with its share across the comparison regions. It is distinct from the country-specific shift-share benchmark.
- Proximity is based on co-holding across regions; density is the proximity-weighted set of other industries held. A new holding is a threshold crossing, not necessarily an industry's first local establishment, new firm formation or first positive employment.
- The reported 620 entries among 8,323 candidates and AUC 0.659 are from the committed demonstration. The second score, 0.627, compares earlier density for retained versus lost holdings. Higher earlier density ranks retention above exit in that orientation.
- AUC is a pairwise ranking measure, ties receiving half weight. The article's roughly 66% explanation is a rounded interpretation of 0.659, not classification accuracy, an entry probability or the 620/8,323 base rate.
- The comparison uses 2011 density against 2019 holdings. It is retrospective and uses a dataset selected for coverage at both dates. Its result is not a calibrated forecast tested across additional held-out periods. The article does not call it an independently validated predictive model.
- Multiple candidates share regions and industries. The release's very small asymptotic rank-test p-value is not repeated in the article as if all observations were independent or a clustered design had been established. No empirical AUC or p-value was recomputed for this news package.
- Listed opportunities use density at the later date, while the historical test uses density at the earlier date. The article preserves that distinction and does not label later-date suggestions as prospective forecasts made in 2011.

### Complexity

- ECI is constructed from the region–industry incidence and tyche's bipartite ordering. It positions regions along a principal similarity division. Industry positions are tied to the regional positions.
- In the demonstration, mining/manufacturing and capital-service specialisations lie toward opposite ends. The chosen sign is conventional; a higher score is not a ranking of technology, welfare, desirability, policy success or sophistication.
- Disconnected incidence blocks produce an undefined index with a reason, rather than an index merely naming disconnected groups. This safeguard does not imply all remaining rankings are stable under small data/threshold changes.
- The industry screenshot displays only the 24 highest-scoring divisions of the 67, not the complete two-ended spectrum. Its caption states that restriction.

## Foundations and check sources

At nomos `6a7c95a75056a938085a3110383af7fc32363430`:

- `development/decisions/0018-the-structure-of-regional-economies.md`, full source: shift-share and Esteban-Marquillas split, entropy variety, incidence, proximity, density, complexity and fitness. Reports 19 checks; these were not run in this task.
- `measurement/include/nomos/measurement/structure.hpp`, selected incidence/proximity code: threshold definition and co-holding calculation. The entire foundation implementation was not independently audited.

At tyche `6a041ac999101628d34525030f4390e2b8b4f42b`:

- `development/decisions/0036-ranks-of-two-samples.md`, full source: Mann–Whitney U using midranks, AUC, tie-corrected asymptotic normal statistic without continuity correction, missing-value treatment and seven documented checks. No new rank-distribution simulation was run.

At the root pin:

- `domains/economics/diversification/tests/check_diversification.cpp`, full source: ten checks/requirements for the shift-share identity, reference residual sums, entropy identity and bound, missing-cell counts, density-sorted opportunities, a constructed AUC-1 entry, disconnected-index refusal and malformed inputs.
- `api/tests/check_diversification.py`, full source: product translation and four engine-dependent expectations covering constructed entry/AUC, total change, missing-cell count and disconnected complexity. These are five intended checks when the engine is built; they were inspected, not executed.
- These sources support claims about intended interfaces and mathematical/software checks. They are not external peer review, a new engine run, provider-level reconciliation or validation of a regional development intervention.

## Cached data and editorial arithmetic

Read without modification or reacquisition:

- File: `data/cache/products/regional-structure/europe-2011-2019.json`.
- SHA-256: `38b3c997a7352394cb531a451b7371e40bcf8c84d361b89dc92ac1626efa89f9`.
- Fetched stamp: `2026-11-22T17:07:52Z`.
- Indicator: persons employed in local units, V16110. Years 2011 and 2019; 188 regions, 67 industry divisions, 22 represented countries.
- Represented countries: AT, BE, BG, CZ, DE, DK, EE, EL, ES, FI, FR, HU, IT, LU, LV, NL, NO, PL, PT, RO, SE, SK. The configured case lists more countries, but the retained product does not contain all of them. It is not a complete census of all European or EU regions.
- Two matrices contain `188 × 67 × 2 = 25,192` observations, of which 2,870 are null. There are 1,939 region–industry pairs with a null at either date, including 931 missing at both. All nulls are labelled withheld by the product; raw status flags were not audited to establish that each absence specifically reflects confidentiality. The article calls them unavailable observations.
- Simple paired-cell sums independently confirm Prague's 648,234 to 781,855 change of 133,621, with five omitted industry pairs. For Severozápad, 292,104 to 280,018 gives −12,086, with nine omitted pairs. These are editorial sums of records, not calls to the economics engine.
- Source coverage is the selected historical non-financial business activities, NACE B–N excluding K. The reader's B–N division selection also omits S95, which appears in the broader historical SBS scope. The article does not extrapolate these records to finance, agriculture, public services or the entire regional workforce.
- The cache is not a pinned Git blob; this hash identifies the version inspected. The provider's underlying observations and regional-boundary histories were not freshly downloaded or reconciled during this task.

## External primary sources

Browsed 23 November 2026:

- Eurostat, *Structural business statistics — historical data*: <https://ec.europa.eu/eurostat/cache/metadata/en/sbs_h_esms.htm>. Statistical-unit and historical coverage passages read, including regional local units and possible recording breaks. Supports scope and interpretation, not validation of this exact paired-cell subset. Newer EBS coverage must not be silently applied to the 2011/2019 selection.
- Mealy, Farmer and Teytelboym (2019), *Interpreting economic complexity*, Science Advances 5, eaau1705, DOI `10.1126/sciadv.aau1705`: author-institute page <https://www.inet.ox.ac.uk/publications/interpreting-economic-complexity> and author preprint <https://arxiv.org/abs/1711.08245>, with HTML <https://arxiv.org/html/1711.08245v3>. Abstract and mathematical-interpretation context consulted. Supports similarity-grouping interpretation; no new full-paper implementation audit is claimed.
- Hidalgo et al. (2018), *The Principle of Relatedness*, author-institution repository PDF: <https://research-portal.uu.nl/ws/files/54934557/Hidalgo2018_Chapter_ThePrincipleOfRelatedness.pdf>. Publication, abstract and method context consulted. Its wider empirical literature is not represented as a causal validation of this release's 188-region exercise.
- Frenken, Van Oort and Verburg (2007), *Related variety, unrelated variety and regional economic growth*, Regional Studies 41:685–697, DOI `10.1080/00343400601120296`: publisher/institutional records located through search. A repository PDF request returned 403; its full text was not read in this task. The article's exact entropy grouping and identity rely on the committed theory and implementation, without reusing the paper's original empirical effect estimates.

## Gallery review and attribution

All three newly committed images were visually inspected and compared byte-for-byte with the reviewed blobs. Each is 1600 × 960. The article selects the first two, using shift-share as its cover.

| Image under `assets/gallery/` | Bytes | SHA-256 |
| --- | ---: | --- |
| `city-economy-01-shift-share.jpg` | 280,091 | `fc204a0e01f17bdaa1c3f8893c5e63805b216405e11f33d2d27e7e95bd29d670` |
| `city-economy-02-industries.jpg` | 284,278 | `96a6e2afffbe1ec2ea2fae08f3929beb16c173f6eff446aa77d0c593491d08ef` |
| `city-economy-03-regions.jpg` | 289,584 | `3b693f17e3b4406ff6a6b523ca4e97a1cc99fe5a7b795eb4899451239de9f0f6` |

- `docs/gallery.md`, section 55 and credit additions reviewed. Screenshots are Noetarium/Urban Studio under MIT; employment records are Eurostat, `sbs_r_nuts06_r2`, reused with acknowledgement.
- The third image's table supplies the exact displayed shift-share components; it is not included as a redundant third figure.
- The images' sidebar contains the demonstration's unadjusted p-value. Article text does not repeat it as robust inference; its focus is the reported rank discrimination and its limits.
- No screenshot, chart or other image was generated, modified or recaptured for this editorial task.

## Editorial validation

Passed editorial checks: title, date, summary, slug, cover and review pins agree with the publishing JSON; author/editor/contact are visible at the article's end. All three files decode as UTF-8, have final newlines and contain no trailing whitespace. Seven distinct root repository URL targets and both foundation decision targets resolve to blobs at the reviewed pins; root gitlinks agree with those foundation pins. Both included figures match their pinned bytes and are 1600 × 960. Git confirms one root commit and three new gallery images. Cache hash and counts were rechecked at 188 regions, 67 divisions, 22 countries and 2,870 unavailable observations. Prague's paired totals and displayed component sum both give a change of 133,621. The article contains 1,201 words including summary, captions and credits after removing link destinations.

Final tracked-worktree diff is empty; the initial untracked idea, companion directory, note, news and reports remain. Arithmetic checks were restricted to displayed totals and cached counts. No application, scientific engine, solver, simulation, scientific suite, model call, build, acquisition pipeline, figure generator, commit, push or publication was performed for this article.
