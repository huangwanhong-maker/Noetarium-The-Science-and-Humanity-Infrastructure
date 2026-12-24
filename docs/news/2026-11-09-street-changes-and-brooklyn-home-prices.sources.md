# Editorial source record — street changes and Brooklyn home prices

## Scope

- Previous reviewed root: e7dc11f9c52e8185accc7dd235cf8d0389698f71, the service-access article.
- Reviewed root: 887e4b2295b39e876b453c8a8d17ef8b139b636b.
- Two new commits, both dated 9 November 2026:
  - 74e02ace2df10465b073b440218eb14284a941d9: What a change did, and around it (ADR 0087).
  - 887e4b2295b39e876b453c8a8d17ef8b139b636b: What people pay for (ADR 0088).
- Reviewed submodule pins: peira 813c4a48fd61beb4f596a9812bf741b433a3e19a; tyche 930563699c55e5b865af05db957a708e24cea4c9; nomos 678e98a41525e2bc359c85409026b80a958a026e.
- Existing uncommitted architecture, workbench, rendering and physis work was present at the initial status check. It is outside this committed news scope and was left untouched, as were existing news files and the unrelated temporary note.
- Local draft package only: no commit, push or publication.

## Repository evidence read

All substantive reads used the reviewed root or submodule Git objects. Root paths:
- development/decisions/0087-what-a-change-did-and-around-it.md
- development/decisions/0088-what-people-pay-for.md
- research/experiments/2026-11-09-street-changes/README.md
- research/experiments/2026-11-09-street-changes/results/summary.json
- research/experiments/2026-11-09-what-homes-pay-for/README.md
- research/experiments/2026-11-09-what-homes-pay-for/results/summary.json
- applications/urban-science-workbench/plugins/changes/README.md
- applications/urban-science-workbench/plugins/demand/README.md
- domains/urban-science/demand/include/urban/demand/stated.hpp
- data/registry/nyc-property-sales.json
- data/registry/nyc-bicycle-counts.json
- docs/gallery.md (sections 23 and 24, and credits)

Foundation sources:
- peira: interference/README.md; design/README.md (targeted choice-design and check descriptions).
- tyche: spatial/README.md (targeted spatial regression API).
- nomos: econometrics/README.md (targeted conditional, nested and mixed logit implementation and check descriptions).
- nomos choice/README.md was also opened during discovery; it concerns social-choice voting methods and was not used to substantiate the new econometric models.

## External primary sources

- Kyle Butts, Difference-in-Differences Estimation with Spatial Spillovers, arXiv:2105.03737, submitted 2021, revised 2023. https://arxiv.org/abs/2105.03737
  - Opened the abstract and bibliographic record. Supports the methodological explanation that nearby comparison units can be affected by interventions and that spillovers require explicit treatment. No claim of a new statistical invention by Noetarium.
- NYC Department of Finance, Annualized Sales Update. https://www.nyc.gov/site/finance/property/property-annualized-sales-update.page
  - Opened the official page, which lists the 2025 borough sales files and describes property characteristics. The project's filtered counts and estimates come from its committed research record, not from an independent reanalysis of the live city dataset.

## Visual inspection

Opened locally:
- assets/gallery/demand-04-brooklyn.jpg: cover and first article image. Panel selects New York (Brooklyn), 1,200 of 5,473 homes and eight neighbours. The geographic view label is Lower Manhattan. Screenshot lane estimates are 20.2% least squares, 7.1% lag direct, 17.7% lag total, 3.5% error. Article caption explicitly distinguishes this 1,200-home display from the 2,000-home study results. Colours represent residuals, not estimated causal benefits or a buy/sell recommendation.
- assets/gallery/changes-01-identification.jpg: second article image. Melbourne entry counts 1 and 27, with 1 and 13 counting beforehand, and 7 never reached. New York entry counts 4, 8 and 43, with 2, 0 and 12 counting beforehand, and 1 never reached. These refer to entry rings under the main specifications.
- assets/gallery/demand-01-amenities.jpg: reviewed supporting figure, not embedded in the article. Confirms the first 2,000-home sample's distinction between lag direct and lag total estimates and the error-model interval crossing zero for protected lanes.

Public image URLs use the reviewed commit. Local Git-object identity and image decoding are checked below; public HTTP availability is not independently established.

## Claim boundaries and editorial choices

- Both studies are marked draft research. The article reports the committed analyses; it does not claim peer review or independent empirical replication.
- Street-change analysis assumes suitable counterfactual trends and an adequate exposure mapping. Distance bands do not prove that effects stop at their outer boundary. Recorded installation/completion dates may differ from effective opening dates; upgrade dates are another documented assumption.
- Melbourne main bands: 200 and 600 m. The -13% estimate and reported approximately 95% interval -36% to +17% are the two-way regression's inner-band result. Narrower bands can produce positive estimates and intervals excluding zero. Avoid the misleading blanket claim that all estimates are null or that developments do not affect walking.
- New York main bands: 100, 600 and 1,500 m. The reported +100% estimate, with interval about -5% to +320%, does not establish doubling. Inner-band staggered estimates are unavailable under the main specification; alternatives can be large and unstable. A lack of suitable comparisons is not evidence that lanes have no effect.
- The separate finding that 23 of 30 sensors began counting after a nearby lane uses a different exposure configuration. It was omitted to avoid conflating it with the main figure's 4, 8 and 43 entry counts.
- Housing cohort: 5,473 filtered one- to three-family sales, not all Brooklyn homes. Three samples of 2,000 plus two neighbour-count variants; not five independent samples. No whole-cohort dense-model fit is claimed.
- First 2,000-home sample: lane association 21.2457% OLS (14.1262–28.8093%); lag direct 7.2991% (2.1521–12.7053%); spatial error 5.4365% (-1.5886–12.9631%); lag total 21.2421%. The article preserves the direct/total distinction.
- Spatial lag and error models address dependence under their assumptions; they do not establish the causal contribution of a lane or prove that unmeasured neighbourhood characteristics account for a particular fraction. The study's wording about a bound on buyer value is not repeated: an observational coefficient is not, by itself, a formal causal bound.
- Straight-line distances, one sales year, omitted characteristics and no repeat-sales analysis limit interpretation. These are research associations, not financial advice or property forecasts.
- Survey monetary values come from assumed coefficients. The documented $10/month lane value and small respondent counts are not observations of public preferences. The article omits those numerical examples and explicitly states that no public responses have been collected for the demonstration.
- Source code computes respondent requirements from information at the priors and an asymptotic delta-method precision formula. That is not a guarantee of population representativeness or field-survey adequacy.
- Future station/environmental cases require appropriate records and substantive assumptions. Reusable interfaces do not automatically validate every domain.
- No scientific tests, data downloads, simulations or application browser sessions were rerun for this editorial task. Validation below concerns the article package and source provenance only.

## Editorial validation

Results appended after checking the saved package.

- Saved publishing JSON parsed successfully; title, summary, image URL and visible end credits are consistent.
- Root HEAD still equals the reviewed commit; scope contains two commits. All three foundation pins match root Git links.
- All 12 listed root sources and four substantive foundation sources exist at the reviewed pins. Every GitHub article citation resolves to a local Git object.
- Headline quantitative figures checked against committed study summary JSON. No scientific reanalysis implied.
- All three inspected images decode and match pinned Git objects byte for byte:
- demand-04-brooklyn.jpg: 1500 x 950; SHA-256 e4845ed9dc53ea6a817779858e75bf3a2ffda02423dda1a0575aac52a2a6b398.
- changes-01-identification.jpg: 1600 x 1000; SHA-256 75bbf0a7fbef405967a3a3ab45e202a16544b7c62fa994a27f0271f00537c0e5.
- demand-01-amenities.jpg: 1600 x 1000; SHA-256 dd819313a0cc7b3aa8cdb4834b723a0846afbbba5526f87a45c614b521be3421.
- Article length including title, summary, captions and credits: approximately 1140 whitespace-delimited words; summary: 49 words.
- Existing uncommitted project work remains outside the article review.
