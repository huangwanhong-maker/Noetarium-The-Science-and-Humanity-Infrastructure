# Editorial source record: Dynamics Lab

Prepared 13 November 2026, Asia/Tokyo.

## Scope and pins

- Previous reviewed root: `133ed24dc007809943bad8acd60ef3f6081ca245`, time/care/provision article.
- Reviewed root: `2628b64b45fe992414571ea0355adfc0c3d7d8ab`, kinesis and Dynamics Lab (ADR 0103).
- kinesis gitlink: `4b59ecf20ef404b4373b24b7860fafcc69a6f935`.
- morphe gitlink: `c604ac6acffbc6b48320f69084e9be9d57386dba`.
- physis gitlink: `a340e05c13ad9f90e5833c6a6f01452a82d5a91b`.
- Uncommitted industrial-ecology/materials code, data registrations and dirty calx/tyche excluded.
- Evidence read from pinned Git objects. Only the article, publishing JSON and this record were created; no implementation edits, application test run, commit, push or publication.

## Sources reviewed

- Root `development/decisions/0103-kinesis-and-the-dynamics-lab.md`: language, layers, modules, tools, checks, four case studies, limitations and draft provenance. Original trajectory manuscript itself was not reviewed; no claim of independent theorem verification or peer review.
- `development/release-notes/2026-11-13.md`, opening section: committed release scope.
- `applications/dynamics-lab/README.md`: project workflow, 19 tools, 16 examples, 30 catalogue models, limits.
- `applications/dynamics-lab/examples/10-braids.dyn`: turning record, dense/coarse sampling, supplied speed and separation assumptions.
- `applications/dynamics-lab/examples/12-from-a-record-to-a-model.dyn`: simulated Lorenz record, polynomial degree 2, seven-term recovery, unknown parameters, candidate fitting and matching.
- `applications/dynamics-lab/examples/15-a-sea-with-life-in-it.dyn`: exact declared feedback connections; continuous and generation-map variants; conceptual scope.
- `research/experiments/2026-11-13-turbulence-and-co-evolution/README.md`: four studies, methods, outputs, comparison of coupling mechanisms, finite-run limits.
- Committed `results/sea.json` and `results/turbulence.json` in that experiment directory: numerical values used in reporting.
- `docs/gallery.md`, section 34: selected captions and screenshot provenance.
- kinesis `docs/theory.md` at its gitlink, sections 7 and 8: conditional braid certificate, admissible pair windings, sparse fitting, candidate ranking and caveats. Sections were read from the foundation repository, not assumed from its current working state.

## External primary context

Read abstracts live:
- Brunton, Proctor and Kutz, *Discovering governing equations from data: Sparse identification of nonlinear dynamical systems*, https://arxiv.org/abs/1509.03580. Links to the 2016 PNAS paper. Supports prior sparse-identification methodology; no first-in-field claim.
- L'vov, Podivilov, Pomyalov, Procaccia and Vandembroucq, *An optimal shell model of turbulence*, https://arxiv.org/abs/chao-dyn/9803025, linked to *Improved shell model of turbulence*, Physical Review E 58, 1811 (1998). Supports the Sabra model's provenance; its published validation is not attributed to Noetarium.

## Numerical checks

Independent arithmetic from committed `results/sea.json`:
- Plankton mean with fish: 0.4166583281043286; without: 1.8320157867942914. Ratio 4.39692588200365.
- Overturning mean with fish: 55.81448868338958; without: 85.52087884067444. Ratio 1.5322343867699983 (53.2% higher).
- These are model outputs. No ecosystem inference beyond the conceptual example.

Committed low-viscosity turbulence run:
- Input 4.96210275838667; dissipation 4.949253275171271; flux3 4.964060328159377; flux6 4.949756096201229.
- Finite averages described as closely matching, not exact numerical equality.
- Fitted exponent -0.776057838194037 with fit error 0.019478280195157127 was reviewed but omitted: that fit error is not total uncertainty, and the limited range/ripple precludes a universal-exponent claim.
- Gallery turbulence screenshot has slightly different run averages from the committed experiment. Article uses the experiment JSON, not an invented combination.

Lorenz reconstruction was checked against the committed example and screenshot, not independently rerun. Seven polynomial terms and parameters near 10, 28, 8/3 are reported as recovery of a known generating law.

## Media

All three images were visually inspected, decoded with Pillow at 1560 x 1000, and matched byte-for-byte to their pinned Git blobs:
- `dynamics-lab-16-from-a-record-to-a-model.jpg`: SHA-256 `2b727e1f17d88f8effa9049b93a2d134dd0a40411eab5a00ff4274aeb59b6506`.
- `dynamics-lab-14-what-a-record-certifies.jpg`: SHA-256 `c50e20a519c86fd3cd2d0d73354c4d6394f75622f7269ff75a9667c2f855f346`.
- `dynamics-lab-22-a-sea-with-life-in-it.jpg`: SHA-256 `f46b23de03c9615c76b95d68d06976cb68b77db3d83b834ef6c3cd9608e6f582`.

All selected figures show synthetic mathematical/model results. Screenshot licence follows the repository's gallery MIT statement.

## Editorial boundaries

- A common notation and reusable implementation are described; no claim of being the first universal dynamics language or covering all systems.
- Discovery searches a chosen term library. Residuals and held-aside performance do not prove the true governing law; rankings are conditional on candidates and fitting choices.
- The braid certificate depends on speed, observation error, point identity and relevant separation assumptions. A failed sufficient certificate does not alone prove ambiguity; the pair-winding analysis separately lists compatible windings. No claim that observed samples alone establish a continuous path.
- Action derivation applies to small supported systems. No general claim that every reciprocal coupling has an ordinary action or that all one-way interactions are impossible in extended action form.
- The sea example is a low-dimensional conceptual ODE, not real marine evidence, spatial flow, evolutionary biology, or validation of fisheries policy.
- Shell turbulence has no spatial fields, vortices or boundaries. No claim of solving fluid PDEs or disproving Kolmogorov theory.
- Readable syntax is distinguished from execution; fields, reverse stochastic processes and unknown-function learning remain incomplete. No neural-learning implementation is claimed.
- Project numerical checks are not empirical validation, peer review or independent mathematical certification. Societal and educational benefits remain prospective.

