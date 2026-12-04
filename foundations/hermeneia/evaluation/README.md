# hermeneia::evaluation

*Status: draft (2026-12-04), proposed; [decision 0002](../development/decisions/0002-evaluation-in-declared-spaces.md).*

Spaces of evaluation, declared by their signatures, the theories they are checked to hold, the operations those theories license, and assessments of alternatives under criteria, each criterion in its own space. Nothing here assumes that a result is a number, that two results have a distance, or that a set of results has a mean.

## 1. Concepts

1. **A space is a signature and its interpretation.** A space declares the operations it has (`le`, `meet`, `join`, `top`, `bottom`, `comp`, `plus`, `zero`, …), each with its arity. It interprets them on its values, and it can enumerate or sample its elements. It also says which theories it claims by construction. The library's spaces are:
   - finite spaces given by a table (a ladder of levels, a nominal set, M₃, N₅);
   - the reals at a declared scale (ordinal, interval, ratio, absolute), with a unit and with addition only where it is declared;
   - the subsets of a finite set;
   - the partitions of a finite set under refinement;
   - products, lexicographic products and opposites.

   A space of one's own is a subclass of `Space`.
2. **A theory is a set of first-order laws.** Each law is written as text and read by apodeixis's grammar. The theories are preorder, partial order, total order, meet- and join-semilattice, lattice, bounded lattice, distributive lattice, Boolean algebra and ordered commutative monoid; a registry takes more. A theory's laws are those of the theories it extends, each counted once.
3. **A theory is checked, not assumed.** A law is evaluated by Tarski's definition over the space's elements:
   - exhaustively where they are listed;
   - on every assignment from a sample where they are not, the last variable running fastest so that the first counterexample is the least.

   The standing is one of: verified, by construction (claimed and never contradicted in the sample), sampled, refuted (with its counterexample), or undeclared (an operation it needs is missing). A claim by construction that a counterexample refutes is reported false.
4. **Operations are licensed by theories.** Each operation names the theory it needs and refuses with that theory's name where the profile does not establish it:
   - `compare` needs a preorder;
   - `envelope` is an interval on a total order, bounds on a lattice, and the set itself otherwise;
   - `compare_sets` needs a preorder: best (Hoare), worst (Smyth), both (Egli–Milner) or every (all pairs);
   - `sum` needs an ordered commutative monoid.

   A sum of ordinal scores is refused. The partitions are a bounded lattice and not a distributive one, so a mean of partitions is never offered.
5. **An assessment is alternatives × readings × regimes × criteria.** Each cell holds one criterion's value for one alternative, under one reading of the open terms, in one regime. The report gives, for each alternative and criterion:
   - the envelope;
   - the standing against a declared threshold: clear (every cell meets it), arguable (some do), untenable (none do);
   - the open terms that are pivots (fixing one changes the standing);
   - whether the result turns on history (the regimes differ).

   Between alternatives it gives:
   - the relation per criterion and overall, by lexicographic tiers of criteria, never summed;
   - what each pair is better or incomparable in;
   - the frontier and the covering relation.
6. **Three propositions** hold of the report and are checked (proofs in the legislation domain's [theory note](../../../domains/legislation/theory/scrutiny.md), §5):
   - (P1) every relation, the frontier and the covers are invariant under an order-isomorphism of a criterion's space;
   - (P2) the overall relation is a preorder;
   - (P3) fixing an open term to one of its readings gives a subset of the outcomes, so an envelope never widens and a standing never becomes less clear.

## 2. Content

| Header | Holds |
|---|---|
| `value.hpp` | `Value`: a symbol, a real, a set, a partition or a tuple, with equality and an order for keeping sets canonical |
| `spaces.hpp` | `Space` (`signature`, `holds`, `apply`, `elements`, `sample`, `claims`, `parse`, `print`), `FiniteSpace`, `RealSpace` with `Scale`, `SubsetSpace`, `PartitionSpace`, `ProductSpace`, `LexicographicSpace`, `OppositeSpace` |
| `theories.hpp` | `Theory`, `Registry::standard()`, `Standing`, `check(space, theory)` → `TheoryCheck`, `check_law`, `profile(space)` → `Profile`, `verdict(profile, theory)` (as kernel's `Verdict`) |
| `licence.hpp` | `Relation`, `SetOrder`, `compare`, `envelope` → `Envelope{kind, licence, values, minimal, maximal, meet, join}`, `compare_sets`, `sum` |
| `assessment.hpp` | `Reading`, `Regime`, `Alternative`, `Better`, `Criterion{space, better, order, threshold, tier, compared}`, `Cell`, `Assessment`, `evaluate(A)` → `Report{profiles, summaries, pairs, frontier, covers, notes, refused}` |
| `admission.hpp` | `admit(space, profile)`: a space with its profile admitted through `hermeneia::spaces` as an order, a discrete or a sampled space |

## 3. Checks

`check_hermeneia_evaluation`, 38:

- **The registry.** Ten theories; a Boolean algebra entails a partial order; a lattice's seven laws are each counted once; a law that is not a formula is refused.
- **Finite spaces.** A chain is a bounded distributive lattice, verified on every assignment. A nominal space declares no order. A relation that is not transitive is refuted at its least counterexample. A false claim by construction is reported. M₃ and N₅ are lattices and not distributive, with the counterexample named. On M₃ the checker agrees with apodeixis's Tarski evaluation.
- **Reals.** Additive money is an ordered commutative monoid. An ordinal score declares no addition. An ordinal quantity declared additive is refused.
- **Subsets and partitions.** The subsets of four points are a Boolean algebra (16 elements). Partitions of four and of five have 15 and 52 elements (Bell's numbers), a bounded lattice that is not distributive, with joins and meets as expected.
- **Products and opposites.** Levels × subsets is a lattice and not a total order; the lexicographic product of chains is a total order; the opposite of a chain is a chain reversed.
- **Licences.** A comparison on a nominal space is refused. Envelopes are an interval, bounds, or the set itself. The three set orders disagree on {low, high} against {medium}. A sum of ordinal scores is refused.
- **Assessments.** Standings, pivots and history; equivalence at tier 0 with domination decided at tier 1; incomparability under Egli–Milner; the frontier and the covers; a nominal criterion declared compared is refused as a ranking; the effect of changing which criterion comes first.
- **Propositions.** P1 under x ↦ x³ − 10. P2 and P3 on 150 random assessments over a chain, a Boolean algebra and M₃, with random set orders and tiers.
- **Admission.** A space and its profile are admitted through `hermeneia::spaces`.

## 4. Dependencies

`hermeneia::spaces` (and through it `kategoria`), `apodeixis::semantics` (formulas and Tarski's evaluation), `calx::random` (keyed samples). No metric, no domain.

## 5. References

- Davey, B. A. and Priestley, H. A. (2002). *Introduction to Lattices and Order*, 2nd ed. Cambridge University Press.
- Egli, H. (1975). A mathematical model for nondeterministic computations. Technical report, ETH Zürich.
- Krantz, D. H., Luce, R. D., Suppes, P. and Tversky, A. (1971). *Foundations of Measurement*, vol. I. Academic Press.
- Plotkin, G. D. (1976). A powerdomain construction. *SIAM Journal on Computing* 5(3), 452–487.
- Smyth, M. B. (1978). Power domains. *Journal of Computer and System Sciences* 16(1), 23–36.
- Stevens, S. S. (1946). On the theory of scales of measurement. *Science* 103(2684), 677–680.
