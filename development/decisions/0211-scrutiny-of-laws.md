# 0211. Scrutiny of Laws: Readings, Regimes and Results in Declared Spaces

- **Status:** Proposed, built and awaiting the user's review; nothing in it is committed.
- **Date:** 2026-12-04
- **Amends:** [ADR 0187](0187-multi-space-reasoners-and-legislation-activation.md) (the legislation domain's modules) and [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (hermeneia's modules); it adds and changes nothing else.
- **Decided by:** Claude, at the user's request of 2026-12-04, made before sleeping:

  > "Please temporary move to legislation and law semantics analysis/reasoning domain/foundation/application. We have already have a meta law semantics and syntax reasoning infra, please improve them. And make an law evaluator or other better name(s)), for a giving laws, and semantics emergent strategies, then produce some representation of evaluation results. But similarly, not limite in which algebraic space such evaluation result represent. Even c[a]n be in non-metric space. You know this is for the fundamentals of meta framework of future evolutionary legislation. So please serious consider and implement, let it be a meta framework, extensible, future-thinking."

  Every choice here, the name "scrutiny" among them, is open to the user's revision.

## 1. Context

What the infrastructure held before this decision:

- **hermeneia (ADR 0185).** It admits semantic spaces without a metric and gives reasoners over them, but has no account of what may be done with the results: whether two can be compared, whether a set of them has bounds, whether they can be added.
- **The legislation domain (ADR 0187, ADR 0196).**
  - `treaties` reads one treaty provision, UNCLOS Article 121(3), under rival interpretation packages.
  - `drafting` analyses three protocols amending that provision on six declared dimensions.
  - `humanitarian` holds floors of capacity and a firewall against trading suffering.
  - An `evolution` module is planned, a search over amendments under plural criteria.
- **The law domain.** It reads open terms under every reading (tekmerion's `construal`) and searches doctrines (`doctrine`, ADR 0133).

What was missing is what the user asked for: an evaluator for *any* law, not one provision. It must take the strategies by which the law's meaning emerges (which reading prevails) and by which its effects emerge (what its subjects do in response, which depends on where they start). It must give results in whatever space they belong to, and compare them only as that space allows. The planned `evolution` cannot select without such an evaluator, and a scalar fitness would defeat its plural criteria.

## 2. Decision

Three parts, each in the library where it belongs.

### 2.1 hermeneia's `evaluation` (its decision 0002)

Spaces of evaluation declared by their signatures:

- finite spaces;
- reals at a declared scale, with addition only where declared;
- subsets;
- partitions under refinement;
- products, lexicographic products and opposites.

Each space carries the theories it holds, from preorder to Boolean algebra and ordered commutative monoid. These are first-order laws checked by Tarski's definition (exhaustively, or on keyed samples) with the least counterexample when refuted, never assumed.

Operations are licensed by theories:

- compare (a preorder);
- envelope (an interval, bounds, or the set);
- sets of outcomes compared by best (Hoare), worst (Smyth), both (Egli–Milner) or every;
- sum (an ordered commutative monoid).

Assessments of alternatives × readings × regimes × criteria give, per alternative and criterion:

- standings (clear, arguable, untenable) against declared thresholds;
- the open terms that are pivots;
- whether the result turns on history.

Between alternatives they give relations by lexicographic tiers of criteria, never summed, with the frontier and the covering relation. 38 checks.

### 2.2 nomos's several populations (its decision 0022)

Population games on a product of simplices, each kind of actor with its own revision protocol and rate. The regimes a dynamic settles to are found from declared starts and keyed draws, grouped, and each given its share, whether it is Nash and whether it is stable under perturbation. 13 checks.

### 2.3 The legislation domain's `scrutiny`

A scrutiny is the Kleisli composite law ↦ readings ↦ a game per reading ↦ regimes ↦ values in declared spaces (theory note `domains/legislation/theory/scrutiny.md`, §2).

**What is declared.**

- **World.** Kinds of actor, their actions and payoffs, and one authority's enforcement capacity, which widespread breach dilutes (Sah 1991). So a fixed text may have two regimes, and Lemma 2.4 says why.
- **Law.** Open terms with their readings, rules conditioned on readings, and interpretive arguments with their canons.
- **Variants.** The law with amendments: fix, add a reading, drop, add, set.
- **Histories** for conduct to start from.
- **Criteria.** Each is declared by someone for a purpose, with a measure into its space:
  - *amount*: reals, additive;
  - *share*: reals, not additive;
  - *reached*: subsets;
  - *alike*: partitions, L ∧ T;
  - *breach*: a ladder;
  - *payoffs*: Pareto's order;
  - *custom*: any space.

  Each criterion also has a direction, a set order, a threshold, a tier, and whether it is of the law's purpose.

**Strategies of emergence.** Strategies are chosen by name from a registry, with settings:

- readings: *declared*, *argued* (apodeixis's grounded semantics of the arguments under a ranking of canons), *conventional* (interpreters coordinating on a reading, by nomos's dynamics);
- conduct: *dynamics* (nomos's several populations), *equilibria*.

A new strategy is a new class.

**What is reported:**

- every outcome;
- hermeneia's evaluation;
- loopholes found by counterfactual closing: a lawful, paid, chosen conduct whose legal consequences are withdrawn, conduct then settling again, judged by the criteria of the law's purpose;
- the SHA-256 (archeion) of a canonical text of what was declared and found.

32 checks, on an invented act and on small laws built for each property.

**At the edge.**

- The API: `science/scrutiny.hpp` in the legislation engine (`scrutiny`, `scrutiny_example`, `scrutiny_strategies`), and `science.legislation.scrutinise`, `scrutiny_example` and `scrutiny_strategies`. A declaration (`noetarium.scrutiny/1`) round-trips to the same digest.
- `api/tests/check_scrutiny.py`, 10 checks.
- The experiment `research/experiments/2026-12-04-scrutiny-of-a-law/`, with four pictures in the gallery's §60.

**The example is invented.** The Gratuities Relief Act is stylised after public debate about exempting tips from income tax, and it is no jurisdiction's statute. Every number in it is declared, and the example, the API and every figure say so.

## 3. Alternatives Considered

- **A weighted score.** Every result mapped to the reals, the criteria weighted and summed: the form of most regulatory impact assessment. Rejected. It assumes every space licenses addition, which ordinal ladders and partitions do not. It assumes the declarers agree on weights, which they do not. And it hides the incomparabilities a deliberation needs to see. A space that licenses addition can still be summed, where it says so.
- **One reading and one equilibrium.** The usual economic analysis of a statute. Rejected, because the example's main finding is invisible to it. A closed text still leaves breach to history when enforcement is swamped, and which conduct counts as a loophole depends on how the canons are ranked.
- **A new foundation for evaluation, or a new domain for scrutiny.** Rejected for now. CLAUDE.md §6.5 asks for the user's agreement before adding either. Evaluation is about what interpretation's results may be, which is hermeneia's subject, and scrutiny names laws, which is the legislation domain's. Both can move if the user prefers (§4.3).
- **Strategies as an enumeration.** Rejected for a registry of classes, so that a court, a doctrine or a model of a language model's reading can be added as a strategy without changing the module.

## 4. Consequences

### 4.1 What the Experiment Shows (Invented Act)

- **Fixing the text moves the problem from interpretation to enforcement.**
  - As enacted, relief reaching unintended kinds is arguable, turning on both open terms and on history.
  - With both terms fixed and a taper, it still turns on history: after a lax first year, relabelling is unlawful but too widespread to deter.
  - With doubled penalties it is clear.
- **The boundary of swamped enforcement.** It lies near s·c ≈ 1.1, below the noiseless bound of 1.5. An independent integration agrees with the engine in all 60 cells of the sweep.
- **The frontier depends on a declared set order.** Judging like treatment by its worst outcome halves it, from four variants to two.
- **The interpretive strategy decides what counts as a loophole.** Ranking text below purpose and system leaves one narrow reading. Relabelling then becomes breach, and no loophole is left.
- **Nothing sums the incomparable.** "Closed, heavier" and "credit" are incomparable: the first is better by cost and unintended reach, the second by like treatment.

### 4.2 What Is Not Built

- The search over amendments: the planned `evolution`, its archive keyed by profiles of standing, its sealed journal.
- A credal set of worlds.
- Interpreters who read terms together: courts, precedent, the law domain's `doctrine` as a strategy.
- Stochastic stability for several populations.
- Works: a view of a scrutiny in the Law Studio or the Policy Studio.
- Readings proposed by a language model (grade C, through the API's `science.models`).

### 4.3 Open for the User

- **Names.** The name "scrutiny", and the names of the strategies.
- **Placement.** Whether evaluation should be a foundation of its own (it is general: policy appraisal, allocation's principles and the communities' readings could all use it), and whether scrutiny belongs in the legislation domain or the law domain.
- **hermeneia's invariants 5 and 6.** Invariant 5 says no space is operated on before kategoria admits it; `evaluate` checks laws itself and admits through `spaces` only on request. Invariant 6 says every conclusion carries a digest; `evaluate`'s report does not, while scrutiny's does. The user should decide whether `evaluate` should require admission and seal its report.
- **The domain's README.** It lacked a row for `humanitarian` before this decision; the row is the module's authors' to write.
- **CLAUDE.md.** It names neither the legislation domain nor hermeneia, klimax, phainein or ploke in its tables (§1, §3.1, §3.2, §5). A fix is proposed in the morning's discussion and not made here.

## 5. References

- Kleiman, M. A. R. (2009). *When Brute Force Fails: How to Have Less Crime and Less Punishment*. Princeton University Press.
- Sah, R. K. (1991). Social osmosis and patterns of crime. *Journal of Political Economy* 99(6), 1272–1295.
- Sandholm, W. H. (2010). *Population Games and Evolutionary Dynamics*. MIT Press.
- Smyth, M. B. (1978). Power domains. *Journal of Computer and System Sciences* 16(1), 23–36.
- Stevens, S. S. (1946). On the theory of scales of measurement. *Science* 103(2684), 677–680.
