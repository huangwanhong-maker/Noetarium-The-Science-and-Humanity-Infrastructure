# 0002. Evaluation in Declared Spaces

- **Status:** Proposed (2026-12-04), awaiting the author's review.
- **Date:** 2026-12-04
- **Decided by:** the infrastructure's legislation domain ([ADR 0211](../../../../development/decisions/0211-scrutiny-of-laws.md), proposed). Its author asked for an evaluator of laws whose results are "not limite[d] in which algebraic space such evaluation result represent. Even c[a]n be in non-metric space", as "the fundamentals of meta framework of future evolutionary legislation".

## 1. Context

Decision 0001 admits semantic spaces without a metric, through kategoria's categorical check. Admission says a space is well formed. It does not say what may be done with values in it.

An evaluation needs to know which operations its spaces license:

- whether two results may be compared;
- whether a set of results has a least upper bound;
- whether results may be added.

These depend on the laws the space satisfies, not on what it is called. A space declared "ordinal" has no addition. The partitions of a set form a lattice that is not distributive, so no mean of partitions is defined. A sum or an average taken where the space does not license it is the most common silent error in the evaluation of policy (Stevens 1946; Krantz et al. 1971).

The laws must therefore be stated and checked, and every operation must name the law it needs.

## 2. Decision

A module `evaluation` (`hermeneia::evaluation`), described in its [README](../../evaluation/README.md).

- **Spaces declared by signatures.** A space declares its operations and interprets them on its values. It may claim theories by construction. The library gives finite, real (at a declared scale), subset, partition, product, lexicographic and opposite spaces.
- **Theories as first-order laws, checked by Tarski's definition.** Laws are read by apodeixis's grammar and evaluated over the space's elements: exhaustively where they are listed, on samples where they are not. Each theory's standing is verified, by construction, sampled, refuted (with the least counterexample) or undeclared. Only verified and by-construction standings establish a theory.
- **Licensed operations.** `compare`, `envelope`, `compare_sets` (best, worst, both, every) and `sum` each name the theory they need and refuse without it.
- **Assessments.** Alternatives × readings × regimes × criteria give, per alternative and criterion:
  - an envelope;
  - a standing (clear, arguable, untenable) against a declared threshold;
  - the pivots and whether it turns on history.

  Between alternatives they give relations by lexicographic tiers of criteria, the frontier and the covering relation. Criteria are never summed.
- **Admission.** A space with its profile is admitted through decision 0001's `spaces`, so the two decisions meet.

## 3. Alternatives Considered

- **Scalarise every criterion.** Map each result into the reals and weight it. This is what most evaluations do. It assumes the space licenses addition and that the declarers agree on weights; neither holds for the criteria a law is judged by. Rejected; a criterion whose space is the reals with addition can still be summed, by `sum`, where it says so.
- **Admit only metric spaces.** Rejected by decision 0001's invariant 2.
- **Trust declared theories.** Rejected. A claim by construction is checked against a sample, and a false one is reported (a check holds this). A declaration is a hypothesis, not a fact.
- **Put evaluation in kategoria.** kategoria decides claims about categories. The operations a space of results licenses are about its order and algebra, and they are needed where interpretation is evaluated, which is hermeneia's subject. A later move is possible if another library needs them.

## 4. Consequences

- **Checks.** `check_hermeneia_evaluation` holds 38 checks (the module's README, §3). Three propositions are among them:
  - invariance under order-isomorphism;
  - the overall relation is a preorder;
  - fixing an open term never widens an envelope or makes a standing less clear.

  hermeneia now holds 99 checks in six modules.
- **What hermeneia now declares.** apodeixis's `semantics` (Tarski's evaluation) and calx's `random` (keyed samples) are used, both within hermeneia's declared dependencies.
- **Who uses it.** The legislation domain's `scrutiny` uses it to report what a law does under every reading and regime (ADR 0211). Any work whose results are orders, sets or structures can use it: policy appraisal, allocation's principles, the communities domain's readings.
- **Not written:**
  - spaces of probability distributions (credal sets with their stochastic orders);
  - quotient spaces;
  - Heyting algebras and residuated lattices (for graded truth);
  - the categorical statement of a licence as a functor from theories to operations, for kategoria to decide.

## 5. References

- Krantz, D. H., Luce, R. D., Suppes, P. and Tversky, A. (1971). *Foundations of Measurement*, vol. I. Academic Press.
- Smyth, M. B. (1978). Power domains. *Journal of Computer and System Sciences* 16(1), 23–36.
- Stevens, S. S. (1946). On the theory of scales of measurement. *Science* 103(2684), 677–680.
