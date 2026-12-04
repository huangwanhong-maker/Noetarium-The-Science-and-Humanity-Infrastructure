# legislation::scrutiny

*Status: draft (2026-12-04), proposed; [ADR 0211](../../../development/decisions/0211-scrutiny-of-laws.md). Theory: [scrutiny.md](../theory/scrutiny.md).*

Scrutiny evaluates a law and its variants, each read under the strategies by which its meaning and its effects emerge. The results go into the spaces their declarers chose and are compared only as those spaces license. It is the evaluator on which an evolutionary legislation would select. Its result is a preorder on the variants with every incomparability explained, never a score.

## 1. Concepts

1. **A scrutiny is a composite** (theory note §2). It runs law ↦ readings ↦ a population game per reading ↦ the regimes conduct settles to ↦ values in declared spaces. Each stage is a strategy chosen by name, so a new strategy is a new class and nothing else changes.
2. **A law is declared as data.**
   - **Terms.** Its open terms come with their readings, and who holds each reading.
   - **Rules.** Each rule names a kind of actor, an action, the readings under which it applies, and what it does: prohibit, transfer, sanction, and quantities such as relief.
   - **Arguments.** Its interpretive arguments come with their canon (text, purpose, system, …), a ranking of canons and undercuts.
   - **Variants.** A variant is the law with amendments: fix a term, add a reading, drop, add or set a rule.
3. **The world is declared too.** It holds kinds of actor with their masses, actions, base payoffs, scruples, revision protocols and rates; interactions between conducts; and one authority's capacity of enforcement, spread over all unlawful conduct, so that widespread breach can swamp it (Lemma 2.4).
4. **Strategies of emergence:**
   - for readings: *declared* (every reading), *argued* (the grounded semantics of the arguments, on apodeixis), *conventional* (the conventions interpreters settle on, on nomos);
   - for conduct: *dynamics* (the regimes each kind's revision settles to, from the declared histories and keyed draws, on nomos's several populations), *equilibria* (pure Nash equilibria).
5. **Measures** put each situation into its space:
   - *amount*: reals, additive;
   - *share*: reals, not additive;
   - *reached*: subsets of the kinds;
   - *alike*: partitions of the kinds, L ∧ T;
   - *breach*: a ladder;
   - *payoffs*: Pareto's order;
   - *custom*: any space.

   Each space's theories are checked by hermeneia, never assumed.
6. **Criteria.** A criterion is a measure declared by someone for a purpose, with:
   - a direction;
   - a set order (best, worst, both, every);
   - a threshold;
   - a tier;
   - whether it is compared at all;
   - whether it is of the law's own purpose.
7. **The report** holds, for every variant:
   - every outcome (reading × regime) with its values;
   - each criterion's envelope, standing (clear, arguable, untenable), pivots and whether it turns on history;
   - the relation of every pair of variants, per criterion and overall, with what each pair is better or incomparable in;
   - the frontier and the covering relation;
   - the loopholes found by counterfactual closing (theory note §6), with every examined conduct;
   - the SHA-256 of a canonical text of what was declared and found.

## 2. Content

| Header | Holds |
|---|---|
| `law.hpp` | `Kind`, `Interaction`, `Enforcement`, `World`, `History`, `Term`, `Rule`, `Argument`, `Law` (with `check`), `Amendment` (fix, add reading, drop, add, set), `Variant`, `apply(law, variant)` |
| `semantics.hpp` | `Interpretation`, `Conduct`, `Effects`; `interpretations`, `decode`, `choices`, `words`, `applies`, `effects` (a prohibition prevails, the sanction the largest); `unlawful_mass`, `detection`, `payoffs`, `game`, `revision`, `without` (one conduct's legal consequences withdrawn) |
| `emergence.hpp` | `InterpretiveStrategy` (`Declared`, `Argued`, `Conventional`) and `ConductStrategy` (`Dynamics`, `Equilibria`), each yielding `Reading`s or `Regime`s with how they were found; `Strategies::standard()`, a registry made by name with settings |
| `measures.hpp` | `Situation`, `Measure` (`Amount`, `Share`, `Reached`, `Alike`, `Breach`, `Payoffs`, `Custom`), resolution rounding, `MeasureDecl` and `make_measure` from a registry |
| `scrutiny.hpp` | `Criterion` and `criterion(…)`, `Scrutiny`, `Outcome`, `Closure`, `Loophole`, `Report`, `scrutinise(S)` |
| `examples.hpp` | the **invented** Gratuities Relief Act: three kinds, two open terms, five rules, four arguments, two histories, seven variants, seven criteria. No jurisdiction's statute; every number declared |

## 3. Checks

`check_legislation_scrutiny`, 32, on the invented act and on small laws built for each property:

- **The law and its amendments.** Readings, rules and arguments refused where they name nothing. Fixing, adding, dropping and setting give the laws expected.
- **Semantics.** A prohibition prevails over a permission. Detection is diluted by unlawful mass and never falls below its floor. A payoff is checked by hand: 0.38.
- **Strategies.**
  - Declared readings are four.
  - Argued with the canons unranked leaves all four. With text below purpose and system it leaves one, the narrow reading.
  - Conventional shares are (18/19)² in all.
  - Dynamics finds three regimes under the narrow reading, one of them reached only by draws.
  - Equilibria finds the pure equilibria.
- **The example's findings.**
  - As enacted, unintended relief is arguable, turning on both terms and on history, while intended relief is clear.
  - Closed, it is still arguable, turning on history alone; with doubled penalties, clear.
  - Like treatment is untenable as enacted and clear under the credit.
  - The covers and the frontier are as listed, and "closed, heavier" and "credit" are incomparable.
  - Exactly the ten relabelling conducts are loopholes; staff holding below the threshold are examined and are not.
- **Propositions 1 to 3.** The frontier changes when like treatment is judged by its worst; argued with a ranking leaves one reading, still turning on history.
- **The digest and refusals.** The digest is recomputed and changes when enforcement capacity changes. Refusals: no criterion, a threshold not in its space, a criterion without a measure, an unknown measure.

At the API, `api/tests/check_scrutiny.py` (10 checks) holds the declaration's round trip to the same digest, a law declared from nothing (drivers and a limit), the spaces' theories, the equilibria strategy and refusals.

## 4. Dependencies

hermeneia's `evaluation`, nomos's `games` (several populations, decision 0022), apodeixis's `interpretation` (grounded semantics of interpretive arguments), archeion's `fixity` (SHA-256). The module is a pure function of its declarations: no I/O, no network, every draw keyed.

## 5. Open Questions

- **The world as a credal set.** A set of worlds would let the envelope range over worlds as well as readings and regimes.
- **Interpreters who read terms together.** Courts, precedent and doctrine, in the law domain's `doctrine`, as an interpretive strategy.
- **Regimes beyond pure equilibria and integration from starts.** Stochastic stability for several populations, and an exact chain for small finite populations.
- **The search over amendments.** Its archive keyed by profiles of standing (quality-diversity) and its journal sealed in archeion (theory note §8).
