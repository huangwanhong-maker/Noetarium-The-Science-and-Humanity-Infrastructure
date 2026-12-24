# Editorial source record: Noetarium adds simulation screening and revises its AI evolution evidence

Prepared 22 November 2026, Asia/Tokyo. At the user's request, this package merges the allocation and design-correction stories into one article. Their detailed source records are retained below. The date of the article is its preparation date; the allocation implementation was committed on 21 November and the design corrections on 22 November.

## Review boundary

- **Previous news root:** `26d308ff89b15c87992ecf21c6f0c2ba41a97a9f`, covered by the city-ballots and economic-records article.
- **Allocation update:** `56ad471a69f2432c44253240ef1f7e13285219b7`, 21 November 2026 at 19:34:33 +09:00, ADRs 0142 and 0143.
- **Final reviewed root:** `1325f99d486341dcf498b41fb4796b9b8533580e`, 22 November 2026 at 01:32:22 +09:00, corrections to the generative-ecology design.
- **Combined range:** two root commits, 53 files changed, 2,317 insertions and 519 deletions.
- **Scope:** adaptive screening, individual preference summaries, forecast tests and the subsequent evidence corrections. The final article's seven project links all use the final root. Its four allocation targets were also checked to be byte-identical to their originally reviewed versions at `56ad471a69f2432c44253240ef1f7e13285219b7`.
- **Consolidation:** one headline, summary, article, publishing JSON and editorial source record replace the two separate 22 November packages. The publishing metadata now spans the combined range directly rather than presenting a two-article chain. The dated correction to the earlier 21 November code-regeneration news remains in place.
- **Actions:** this merge used the already-reviewed texts and source records, checked pinned Git objects and metadata, and edited editorial files only. No additional scientific experiment, simulator, model, application, test suite, data acquisition, repository commit, push or publication was run.

## Allocation evidence

This material was inspected at the allocation update's pin and is retained with that inspection context. The later commit changes the design records, not these allocation implementations.

### Root evidence inspected

All paths refer to `56ad471a69f2432c44253240ef1f7e13285219b7`.

- `development/decisions/0142-the-stand-in-inside-the-search.md`, full source: warm-up, refitting, abstention on screened candidates, API access, ranking fix, measured coverage, the eight-place example and single-metric limitation. Accepted provisionally. It explicitly declines to claim exchangeable-data coverage for drifting search candidates.
- `development/decisions/0143-comparisons-read-person-by-person.md`, full source: pooled and individual strengths, repeated-pair agreement, no consistency weighting and no preference feedback into search. Accepted provisionally.
- `development/release-notes/2026-11-21.md`, new section 6: screening, individual comparisons and forecast tests. The article distinguishes the dates of implementation and preparation.
- `domains/allocation/evaluators/include/allocation/evaluators/surrogate.hpp`, new wrapper source: features are amounts scaled by the pool and positions in grant order; recent successful evaluations are held in a window; alternating entries fit and calibrate a Gaussian process; the lower interval bound is compared with the keep-th best value in that recent history. A screened candidate returns an abstention. All other candidates are assessed by the costly evaluator; coverage is counted only after a prior prediction and successful evaluation. Failed fits retain the previous predictor or leave screening inactive.
- `domains/allocation/evaluators/tests/check_screened.cpp`, full check source: eight fictional places, a 24-unit fund, partial claims, fixed seed 7, 40 generations, six retained allocations, warm-up 48 and refit 16. Separate full and screened searches are compared. Recorded results in ADR 0142 are 488 versus 420 and 337 full simulator calls, observed coverage 0.91 and 0.83, and equal best scores. The executable checks allow a relative best-score gap of up to 1%, so the article attributes equality to the reported run rather than treating it as a general property guaranteed by the test. Exact-repeat checks concern two identical screened runs, not all problem instances.
- `api/cpp/science/evolve.hpp`, selected changed sections: economy `screen` configuration, limits on fitting-window size, log collection and returned counts for full runs, screened candidates, refits, checked predictions and coverage.
- `api/python/science/allocation.py`, updated `economy` declaration and docstring: exposes screen settings, validates accepted keys, and states the one-selecting-metric limitation.
- `api/tests/check_allocation.py`, two new assertions read: a separate synthetic six-place example checks screening output and retained full assessments; unknown screen settings are refused. This six-place API fixture is distinct from the eight-place domain result reported in the article.
- `applications/urban-studio/plugins/allocation/views/allocation.js`, changed individual-fit and comparison sections: judgments are matched by allocation digest to the first four currently retained alternatives; pooled fit and fits by recorded participant label are separate; individual fits require at least two choices. One participant's consistency is shown on the pooled row; multiple participants with sufficient judgments receive separate rows. “I cannot say” advances the pair without storing a preference.
- `visualization/js/allocation/evolution.js`, `auditJudgements`, full function: groups by stored `who` label, using “a person” for missing labels; counts repeated unordered pairs and requires every recorded choice on a pair to favour the same allocation for agreement. This is a descriptive consistency count, not identity verification, a causal estimate of presentation-order bias or a reliability weight.
- `visualization/tests/allocation-checks.mjs`, new constructed Ada/Ben fixture: Ada's reversed pair gives the same allocation, Ben's gives the other; unnamed judgments and an empty set are checked. These are scripted inputs, not survey observations.
- `research/literature/reports/Evolutionary heterogeneous resource allocation.md`, changed summary: adds screening and its caveat. Its remaining-work list still names individual comparisons and forecast tests as unbuilt. That stale list is superseded for these features by the new decisions, code and foundation pin; it is not used as current implementation status.

### Foundation evidence

- **heuresis** at `be4867a658e8d77759cd2e22a576e510c6178570`: diff of `assessment/include/heuresis/assessment/tiers.hpp` from the prior root pin inspected. The selecting-objective count is now compared among assessed candidates rather than against a possibly abstaining/failed first candidate. This supports ranking screened searches; no engine checks were rerun here.
- **tyche** at `bfc39c94658b43c1fd30b6549b671e3a3de36dfb`: full `development/decisions/0034-nested-forecasts-and-conditional-predictive-ability.md` inspected. Records `clark_west` and `giacomini_white` in `time_series/forecasts.hpp`, their definitions, singular-matrix refusal and 12 additional constructed checks (25 forecast checks, 1,789 tyche checks overall). The article describes the routines' purposes, not an empirical forecast study or a claim that every higher-level learned-law workflow automatically invokes them.

### Quantitative interpretation

- Savings are differences in full economic-simulator calls relative to the unscreened example: `(488 − 420)/488 = 13.93%` and `(488 − 337)/488 = 30.94%`, rounded to about 14% and 31%. They are not counts of all discarded candidates, carbon savings, monetary savings or measured end-to-end speedups. Predictor fitting and search overhead still consume computation.
- The settings labelled 90% and 70% are nominal interval targets. Reported 91% and 83% are online coverage on predictions followed by full evaluations. They do not establish coverage for screened-out allocations or the probability of retaining the globally best plan.
- The threshold is based on the current rolling history: old evaluations are dropped from the predictor's window. The article uses “recent history” rather than implying a permanent archive of all best-ever values.
- Only full evaluator outputs can survive as retained results. This verifies scores under the declared simulator, not the simulator's validity as a model of actual households or the completeness of the search.
- The example uses one configuration and seed. The equal best score is a reported demonstration result; broader instance families, wall-clock comparisons and missed-candidate studies remain necessary to assess practical savings and search quality.
- Screening is intended for the costly metric that selects. Several metrics need a different exclusion rule. Melbourne's two-evaluator case is explicitly left unscreened in ADR 0142.
- Individual strengths are separate fits; the pooled fit remains available. Neither is fed into the allocation ranking, and consistency does not change a person's weight. A changed choice alone does not establish that a person is wrong or that another participant should prevail.
- Forecast tests are established statistical methods with conditions on estimation, losses and timed information. The release supplies implementations and constructed checks, not a new general theorem or an empirical claim about city forecasts.

### External primary sources

Opened during preparation on 22 November 2026:

- Rina Foygel Barber, Emmanuel J. Candes, Aaditya Ramdas and Ryan J. Tibshirani, *Conformal prediction beyond exchangeability*, arXiv:2202.13415: <https://arxiv.org/abs/2202.13415>. Abstract read for the standard exchangeability assumption and distribution drift. The article does not claim Noetarium implements the paper's extensions beyond exchangeability.
- Todd E. Clark and Kenneth D. West, *Approximately normal tests for equal predictive accuracy in nested models*, Journal of Econometrics 138 (2007), 291–311, DOI `10.1016/j.jeconom.2006.05.023`: author's hosted PDF <https://users.ssc.wisc.edu/~kdwest/publications/2000/Approximately%20Normal%20Tests%20for%20Equal%20Predictive%20Accuracy%20in%20Nested%20Models.pdf>. Abstract and opening explanation read for the estimation-noise adjustment and approximate character of inference. NBER's working-paper landing page returned 403 and was not treated as a read full source.
- Raffaella Giacomini and Halbert White, *Tests of Conditional Predictive Ability*, Econometrica 74 (2006), 1545–1578, DOI `10.1111/j.1468-0262.2006.00718.x`: full-paper PDF hosted by UC3M <https://economia.uc3m.es/jgonzalo/teaching/PhdTimeSeries/GiacominiWhite.pdf>. Abstract and opening discussion read for conditional versus average forecast evaluation. The eScholarship landing page returned only a minimal shell; it is not used as substantive evidence.

All external methods are paraphrased briefly. No long quotation is used. The forecast papers supply methodological context; Noetarium's implementation and performance claims come from the pinned project sources.

## Design correction evidence

### Sources inspected at the reviewed root

- `development/release-notes/2026-11-22.md`, full source: 33 distinct confirmed errors, 13 in the committed record, revised text measure, formal conditions, retained material, timing and 131 matched bound sentences.
- `development/ideas/2026-11-20-a-generative-ecology-of-projects/case-studies/README.md`, changed passages and section 3.6: further sessions of the same model, 18 errors per draft with three overlaps, confirmation by the drafting assistant, no miscopied numbers reported. Records the faulty measure, unavailable intermediate genomes, formal corrections, corrected contract, adaptive addition of climate and the distinct rule/name classification failures.
- The same folder's `prototypes/README.md`, revised heredity results and limits: three six-generation lower-cost-model lines retained 61–82% of founder words while seven to nine of ten numerals differed; rewriting instructions followed only partly. No selection acts in this heredity prototype. The word-order measure and numeral count each have explicit limits, and the fixed conduct battery captures only a bounded part of change.
- `prototypes/p1_heredity.py`, selected measurement and remeasurement declarations: original measure retained, ordered-word and numeral readings added, and a remeasure operation on saved genomes. Source was read, not executed. The article describes this project's changed interpretation rather than asserting that a text-similarity library is generally defective.
- `case-3-the-general-framework.md`, selected changed formal and discussion passages: joint observation law and required stability of previous marginals; distinctions between bounds and demonstrated loss; best present founder versus an absolute optimum; regeneration limit conditional on what is transmitted. These statements were inspected, not independently proved by this editorial task.
- `development/ideas/2026-11-21-the-debt-of-generativity.md`, changed passages: the proposed concept's interpretation is revised alongside the prototype reading. No claim is made of a validated debt measure or a completed published discussion paper.
- `case-studies/results/b4-later-readings.json`, new `readings_of_the_papers`: explicitly recorded by hand. Two reviews each report 18 confirmed errors, three shared; `18 + 18 − 3 = 33`. Thirteen lie in the committed design documents; zero miscopied numbers reported. This is an internal account, not independently replicated review evidence.
- `case-studies/results/b1-recompute.json`: read-only JSON inspection confirms `bound = 131`, `carried = 131`, empty mismatches. The recomputation script was not rerun; the article calls this a saved report.

### Interpretation and provenance

- The review sessions used the same underlying model. Withholding the drafting session's conclusions supplies procedural separation, not external peer review or demonstrated diversity of model errors. The article states that distinction.
- Thirty-three is the number of distinct errors across the two draft reviews; thirteen is the subset in the committed design record. They are not 33 additional design-record errors or 36 unique errors.
- Revised heredity percentages concern the lower-cost model's three six-generation rewriting lines. They do not describe all models, beneficial selection or universal instruction following. The more careful model's shorter line behaved differently.
- Ordered-word retention measures wording and order, not semantic equivalence; numeral changes miss numbers written as words. The article keeps these limitations beside the result.
- Missing genomes in the regeneration chains make their contents an inference. No new chain experiment was run to replace them.
- The corrected contract and later addition of climate are disclosed. A classification rule error and a returned-name error are distinguished; both still count as faulty functions under the stated agreement criterion.
- Reproducible numerical statements do not establish validity of the measure, a proof's hypotheses or the interpretation. The saved 131 matches are not evidence that all prose or all future claims are correct.
- Broader scientific value is prospective. The design and small experiments do not establish successful autonomous improvement of a real research project.
- Three existing design figures were relabelled in this commit. This short correction story uses no figure, avoiding reuse of a prototype chart as a direct plot of the new word-retention measure. Cover fields are empty.

### Related correction to the earlier news draft

The local 21 November code-regeneration article is corrected with a dated note to distinguish the two climate classification failures. Its original review root remains the historical one; this source records the later correction root, `1325f99d486341dcf498b41fb4796b9b8533580e`. Summary and other numerical counts remain unchanged.

## Figures and publication

No image is included. The allocation update introduced no gallery screenshots; the later commit relabelled three existing design figures, which do not directly plot the new word-retention measure. The merged article uses the screening comparison table, and its optional cover URL and credit are empty.

## Package verification

- JSON, headline, date, summary, visible credits and the combined review boundaries match. The article has approximately 1,343 words excluding link destinations.
- All three files pass strict UTF-8, replacement-character and trailing-whitespace checks.
- All seven article repository targets exist at the final root; the four allocation targets are unchanged from their original inspection pin.
- Both detailed evidence records were preserved and checked against their source sections. The two superseded draft packages were replaced by this single article, publishing JSON and source record.
- Unrelated files and the dated correction already applied to the earlier news article were preserved. Prepared locally; not published.

