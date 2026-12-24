# Editorial source record: Time, care and provision

Prepared 13 November 2026, Asia/Tokyo.

## Scope

- Previous reviewed commit: `ea03ce3b879716d5f7113352f6c200154d258071`, Urban Studio/ecology article.
- Reviewed commit: `133ed24dc007809943bad8acd60ef3f6081ca245`, Sociology founded, and social provision: time, care and relational life (ADR 0104, ADR 0105).
- Extensive Dynamics Lab/kinesis code, screenshots and experiments were staged but uncommitted at initial review. They are excluded from this article. Evidence was read from this pinned root commit.
- Only this article, publishing JSON and source record were created. No source changes, scientific reruns, commit, push or publication.

## Evidence

- `development/release-notes/2026-11-13.md`, section 1: release scope and reported results.
- `development/decisions/0104-sociology-founded-time-and-relations.md`: sociology time/relations, tyche additions, labour flows, implementation checks, missing capabilities.
- `development/decisions/0105-social-provision.md`: households/care, demography health, seven datasets, Sullivan comparison and outstanding work.
- `applications/urban-studio/plugins/provision/README.md`: eight tools, example coverage, own-data requirements for relations and reallocation.
- `domains/social-provision/theory/time-care-and-provision.md`: unpaid-work valuation, need proxy, projection assumptions, Shapley decomposition, Sullivan comparison and planned extensions.
- `domains/sociology/theory/time-and-relations.md`: compositional days, comparison of group means, network measures and limitations.
- `applications/urban-studio/plugins/provision/tools/unpaid_work.py`: women_share = women_mean / (women_mean + men_mean), with no population weighting; means include people who did no activity; declared replacement wage.
- `applications/urban-studio/plugins/provision/tools/care_ahead.py`: 2024 versus 2050, 2023 severe limitation, no prevalence below 16, zero compression in template, explicit percent unit, EU aggregates reported apart from member countries, hours assumed.
- `applications/urban-studio/plugins/provision/tools/the_day.py`: published means closed to 1440 minutes, relative comparisons and notes. No claim of analysing individual diary sequences.
- `data/products/time_and_care.py`, opening and age-selection logic: eight activity groups, hh:mm parsing, exclusion of unspecified time before closure; overlapping population age groups excluded; source quality flags not retained in derived CSV (available in raw sources).
- Template `time-and-care-in-europe.json`: example description.
- Registry files `eurostat-time-use.json`, `eurostat-healthy-life-years.json`, `eurostat-population-projections.json`: source datasets, periods, units and Eurostat attribution.
- `docs/gallery.md`, section 35: eight committed screenshots and captions. Selected screenshots visually inspected; figure labels are interpreted with the code's definitions.

## External primary sources checked

- Eurostat, HETUS research documentation: https://ec.europa.eu/eurostat/en/web/microdata/collections-research/harmonised-european-time-use-surveys. Confirms 2010 round conducted in 2008–2015 across 18 countries and remaining cross-country methodological differences. Scientific-use microdata exist under an access process; the article only says the template uses published averages, not that diaries are universally unavailable.
- Eurostat, time-use metadata: https://ec.europa.eu/eurostat/cache/metadata/EN/tus_00_esms.htm (search result reviewed). Confirms dissemination for 18 countries in 2010 round.
- Eurostat, healthy-life-years metadata: https://ec.europa.eu/eurostat/cache/metadata/EN/hlth_hlye_esms.htm. Read live; Sullivan method and self-perceived longstanding activity limitation.
- UNECE Guide on valuing unpaid household service work (2017), UN Digital Library search record https://digitallibrary.un.org/record/3931367. Full-page retrieval returned 403. It is not quoted or used for an unsupported full-text claim in the article.

## Numerical and media checks

Existing derived CSV `data/cache/products/time-and-care/days.csv` is supplementary local evidence, not a pinned Git object. Read without modifying or regenerating:
- 36 country-sex rows for wave 2010, age TOTAL, F/M.
- Norway household/family care: F 202 minutes, M 145; 202/(202+145) = 0.5821325648414986.
- Türkiye: F 276, M 53; 276/(276+53) = approximately 0.838906.
- These are ratios of means, not shares of national total unpaid hours, and not observations about couples.
- EU figures visible in the pinned care screenshot: 28,000,393 to 34,250,543; growth 22.321650985398666%. Country sum (28 places) differs from EU27 aggregate and is not substituted for it.
- The project-reported 630-comparison healthy-life-years result was not recomputed.

Both selected images decode with Pillow at 1600 x 960, and local bytes equal the pinned Git blobs:
- `urban-studio-provision-01-the-days.jpg`: SHA-256 `513db420d50c4a43be6f5c515700b133932ef97f562cb4bfa316defe5c01fc13`.
- `urban-studio-provision-05-care-ahead.jpg`: SHA-256 `229204aab35b97bf936b01769e50c1a6f03f1b9eeb105ab493c8cad3ee4ac03f`.

## Editorial boundaries

- HETUS 2010 is a survey round, not a simultaneous survey in calendar 2010 or a description of current habits.
- The day is composed of national/sex means. No individual-level inference or causal explanation of gender differences is claimed.
- Unpaid-work monetary value depends on a chosen wage; no claim that the default is a measured local wage or a proposed entitlement.
- Care need is a severe-activity-limitation proxy, not clinical diagnosis, observed service use or unmet need. Age-specific prevalence held constant makes its future contribution zero by construction.
- No observed certainty about 2050 or causal attribution to ageing outside the model. Hours are assumed separately.
- Sullivan agreement is a project comparison using related inputs and methods, not independent clinical validation, external peer review or proof of general accuracy.
- Labour steady states are hypothetical persistence of transition rates; the article does not repeat the release note's causal-sounding lockdown claim.
- Network measures describe recorded ties, not experienced belonging, loneliness or actual supportive quality.
- Reallocation predictions are associations. No unsupported empirical results for user-supplied network/reallocation tools.
- Services, commons, household satellite accounts and dynamic care integration remain future work.

