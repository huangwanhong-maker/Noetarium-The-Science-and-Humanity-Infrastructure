# Editorial source record: Noetarium models how grant money circulates through local economies

Prepared 21 November 2026, Asia/Tokyo. Implementation statements refer to the pinned Git objects below. Numerical results are attributed to the committed release record and checked against the design of the committed checks; no application or scientific check was rerun for this article.

## Review boundary

- **Previous news root:** `2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0`, covered by the preceding Urban Studio evolutionary-search article.
- **Reviewed root:** `2a977ad5f192b0efb186b04c244d9cf899be3fbd`, committed 21 November 2026 at 02:57:49 +09:00.
- **Range:** three root commits, 131 files changed, 19,533 insertions and 30 deletions, including six foundation-pin updates:
  - `c21a3ece8c97a48da0a4f9b7e3a2b055b29ef65d`, project-evolution designs and prototypes, 00:53:26 +09:00;
  - `6decfb68594d63110a0169a0958cf239cc95bfdf`, economic evaluators, ADR 0139, 01:23:21 +09:00;
  - `2a977ad5f192b0efb186b04c244d9cf899be3fbd`, research tracks, ADR 0140, 02:57:49 +09:00.
- **Scope:** the implemented economic evaluators and the research tools around their use, with a short, separately qualified account of the project-evolution proposal. The set-aside foundation-only news draft is not revived.
- **Existing work:** modified development-idea files and untracked case studies, prototype 5 and publication figure 9 are outside this review. Existing news, reports and the temporary note are preserved. The committed four-prototype description is used, rather than later uncommitted additions.
- **Actions:** read-only Git, source and web inspection, followed by creation and verification of this editorial package. No engine, solver, simulation, application, test suite, language-model call, build, data acquisition, repository commit, push or publication was performed.

## Root evidence inspected

Paths in this section are at `2a977ad5f192b0efb186b04c244d9cf899be3fbd`.

- `development/decisions/0139-economic-evaluators-of-allocations.md`: accepted provisionally; ledger, regional economy, behaviour provenance, densities, learned-law support and remaining integration. Reports about 4% order-dependent local re-spending in the constructed economy and a negligible effect when spending does not depend on cash position. Records 41 ledger checks and, at this stage, 18 allocation-evaluator checks.
- `development/decisions/0140-research-tracks-of-evolutionary-allocation.md`: accepted provisionally; calibrated surrogates, reusable policies versus per-instance sequences, question-order tests and latent positions. Reports the 76% held-out coverage, two-of-sixty screening result, policy percentages and explicit remaining work.
- `development/release-notes/2026-11-21.md`: all three changes, including the design status and four small project-evolution prototypes.
- `domains/allocation/evaluators/README.md`: all four evaluator components and the caveat that habits, laws and timing are declarations; learned-law limits.
- `domains/allocation/evaluators/include/allocation/evaluators/economy.hpp`: full source. Grants scheduled in allocation order; per-place and total local re-spending; weighted LM3, leakage and unpaid-payment readings; accounting audit as a constraint. Defaults and example configurations are model specifications.
- `domains/economics/ledger/include/economics/ledger/regions.hpp`: full source. Declared households' cash-dependent spending, firms' wage and supply shares, trade weights, outside economy and labelled grants. Each example place contains four households and two firms; these are constructed agents, not survey respondents or Census areas.
- `domains/economics/ledger/include/economics/ledger/accounts.hpp`: selected type, posting and audit excerpts, including integer minor units and refusal before applying an invalid posting.
- `domains/economics/ledger/tests/check_ledger.cpp`: opening accounting checks and the later tracing, random-exchange, queued-wage and order-effect examples. The LM3 fixture uses 80% local household spending and 60% local wage return, yielding 2.28. The separate payment-delay fixture settles a wage after a customer's payment. These checks were read, not executed.
- `domains/allocation/evaluators/tests/check_evaluators.cpp`: full source. Two-place order/control experiment; three-place allocation search; surrogate training/calibration/check partitions of 60/150/300 runs; a new sixty-candidate pool; full-pool verification of the screened winner; density mass and mean checks; illustrative ensemble ranking and refusal outside variable ranges. Latest domain-evaluator count is 21, as reported in ADR 0140.
- `domains/allocation/evaluators/include/allocation/evaluators/surrogate.hpp`: full source. Features are allocation amounts and grant positions; separate fit, calibration and held-out sets; held-out coverage is explicitly counted; screening delegates to heuresis. The preparation requires 510 simulator calls before candidate screening, and the check also evaluates the candidate pool to verify its known winner.
- `domains/allocation/evaluators/include/allocation/evaluators/laws.hpp`: selected reading and comparison source. Estimates are the weighted ensemble mean; the support flags are constraints, and the comparison delegates to the foundation's ensemble ranking.
- `domains/economics/README.md`: reviewed for the ledger's context in the existing economics domain; unrelated older theory and modules are not presented as new.
- `development/ideas/2026-11-20-a-generative-ecology-of-projects.md` and its `prototypes/README.md`: selected status, summary, human roles and prototype descriptions. The proposal is a seed design with four small prototypes at this pin. Its bounded checks do not establish a deployed population, general autonomous scientific discovery or long-run improvement of a real project. No numerical prototype success claim is made in the article.

## Foundation evidence inspected

Each foundation was read at the pin recorded in the reviewed root, using its own Git object database.

- **heuresis** `a1332b914510ae8c071a61c0e2596a44cb4c49e5`:
  - `assessment/include/heuresis/assessment/conformal.hpp`, calibration and screening source: prediction intervals, exchangeability condition, screening threshold and full evaluator calls for retained candidates. Marginal interval coverage is not simultaneous coverage of every screened candidate.
  - `sequential/tests/check_policies.cpp`, full source: thirty training and thirty held-out synthetic eight-item knapsacks; grant prices rise by 12% each step; exact best order from 40,320 permutations; linear and program training; separate sequence-search budgets. The reported percentages are ratios of mean values to the mean exact optimum, not a guarantee of at least 95% on every individual instance. Training has a separate computational cost.
- **kinesis** `02245ba25043d02792150c2f4c8d3fdb9854b717`:
  - `induction/README.md`, evaluator and caveat sections: forecasts compared with naive baselines, ensemble rankings, support as a box of recorded variable ranges and the limits of a fitted law. Staying inside that box does not by itself validate the law.
- **nomos** `998eb8f2dc61592735386c2bcf0ffc57200e56db`:
  - `development/decisions/0016-behaviours-of-three-origins.md`: written, learned and model-proposed behaviours; declared observations and actions; run tallies. The regional example uses written illustrative rules; it is not an empirically validated population of language-model households.
- **tyche** `d34a36a07d5ae28889579b6d79b74e47fd803e10`:
  - `development/decisions/0032-the-order-of-two-questions.md`: nested classical and projective fits, QQ tests and equivalence within a margin. A shared equality is not specific evidence for quantum-like cognition, and non-rejection is distinct from demonstrated equivalence.
  - `development/decisions/0033-latent-positions-with-their-group.md`, selected context and implementation: identifiability of connection probabilities and the possible ambiguity of distances. The article makes no empirical network claim or general guarantee that a finite invariance check is a proof.
- Root pins also advance **calx** to `6c46b1674c85da06bf93ea438f93345e1394909d` and **peira** to `30ae2a71c68bc974b4113c8a079792f4fb0fe54d`. Their new internals were not separately inspected; their roles in numerical band matrices and survey design are recorded in ADRs 0139 and 0140. No independent implementation-validation claim is made for them.

## External primary sources

All three sources were opened during preparation on 21 November 2026.

- Justin Sacks, *The Money Trail: Measuring your impact on the local economy using LM3*, New Economics Foundation, 2002: <https://neweconomics.org/2002/12/the-money-trail>. The publisher's landing page was read for the established local spending/re-spending context. The article's 2.28 example comes from Noetarium's committed fixture, not an extracted empirical finding from the handbook. No claim to have read the complete handbook is made.
- Anastasios N. Angelopoulos and Stephen Bates, *A Gentle Introduction to Conformal Prediction and Distribution-Free Uncertainty Quantification*, arXiv:2107.07511v6: <https://arxiv.org/abs/2107.07511v6>; HTML <https://arxiv.org/html/2107.07511v6>. Abstract and relevant marginal coverage and validation excerpts were consulted. Supports the distinction between marginal coverage under appropriate sampling and coverage for every individual or selected set. No verbatim passage is reproduced.
- Rina Foygel Barber, Emmanuel J. Candes, Aaditya Ramdas and Ryan J. Tibshirani, *Conformal prediction beyond exchangeability*, arXiv:2202.13415: <https://arxiv.org/abs/2202.13415>. Abstract read for the exchangeability assumption and how distribution drift can violate it. The article does not claim Noetarium implements this paper's extensions beyond exchangeability.

## Scientific boundaries

- Economic examples are declared or synthetic. The two-place construction is separate from the earlier Melbourne Census demonstration. No calibration to observed residents, actual grant programme, municipal adoption or measured public benefit is claimed.
- The reported approximately 4% effect is conditional on habits, initial holdings, grant spacing and the finite horizon. It is not a measured policy multiplier or estimated causal effect in a real place.
- Balanced accounts are an internal mathematical constraint. They do not validate behaviour, welfare, prices, service outcomes or regulatory compliance. Real stocks and revaluations remain outside the ledger release.
- LM3 counts use across rounds. Higher local turnover alone does not establish additional wealth, welfare, service access or the best use of public resources.
- Learned-law support checks use observed coordinate ranges; they are not a general density estimate of where data are informative. Estimates and undecided rankings are described as such.
- Conformal coverage concerns the simulator's answers, not the validity of the simulator as a model of a community. The 76% figure is a finite held-out result at nominal 80%; the source's acceptance of sampling variability is attributed to the project.
- The two-of-sixty screen is a result on one candidate pool after fitting, calibration and checking. It is not an end-to-end thirtyfold speedup, a guarantee of retaining the best for all future pools or an implementation inside the evolutionary generation loop. The test's full-pool comparison is disclosed in the article.
- Policy percentages are aggregate benchmark results within one synthetic instance family. They do not establish performance on every case, transfer to cities or a cost-free replacement for planning.
- Question-order work uses constructed examples. No allocation-choice experiment, survey of residents, proof of quantum cognition or quantum-computing claim is reported.
- Risk-management and urban-development applications are prospective editorial implications. Real use would require calibration, appropriate objectives, participation and outcome evidence.

## Gallery and publication

No `assets/gallery`, `docs/gallery.md`, application or API files changed in this review range. The committed publication figures belong to the separate project-evolution designs. The article uses no screenshot or cover, avoiding any implication that the newly released economic evaluators are already exposed by the Urban Studio interface. The optional cover URL and credit are empty in the publishing JSON.

## Package verification

- Headline, date, summary, author, editor, email and previous/current review pins match across the article and publishing JSON; the previous pin matches the preceding article's reviewed root.
- JSON parses, and all three files pass strict UTF-8, replacement-character and trailing-whitespace checks.
- All five article repository links are pinned to the reviewed root and name existing Git objects. The optional cover fields are empty, matching the article's absence of images.
- The preceding news package and unrelated working files were preserved. Prepared locally; not published.

