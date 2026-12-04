# Scrutiny of an Invented Act: Readings, Regimes and Results in Spaces Without Distance

- **Status:** draft (2026-12-04), awaiting the author's review; nothing here is committed.
- **Activity:** research.
- **Decisions:** [ADR 0211](../../../development/decisions/0211-scrutiny-of-laws.md) (proposed); hermeneia's [decision 0002](../../../foundations/hermeneia/development/decisions/0002-evaluation-in-declared-spaces.md) (proposed); nomos's [decision 0022](../../../foundations/nomos/development/decisions/0022-several-populations.md) (proposed).
- **Theory:** [domains/legislation/theory/scrutiny.md](../../../domains/legislation/theory/scrutiny.md).

> **The act is invented.** The Gratuities Relief Act is stylised after public debate about exempting tips from income tax. It is no jurisdiction's statute. Its terms, rules, kinds of actor, numbers and arguments are declared in `domains/legislation/scrutiny/include/legislation/scrutiny/examples.hpp`, and nothing here describes any real law or its effects.

## 1. Question

Two questions are asked of a law and its variants, together.

- **What does each variant do?** Answered under every admissible reading of its open terms, and in every regime that conduct settles to once the actors it governs respond.
- **How do the variants compare?** Answered under criteria that different people declare. Each criterion lives in a space its declarer chooses (amounts, shares, subsets, partitions, ladders, Pareto's order), so the answer cannot be one number.

This is the evaluator the author asked for as the ground of an evolutionary legislation: a law and the strategies by which its meaning and its effects emerge go in, and results come out in whatever algebraic space they belong to, metric or not. The experiment runs the domain's example through the API, varies the declared strategies, and sweeps the one parameter on which the example's main finding turns.

## 2. The Act and the Pipeline

The act relieves "qualified tips" received in "an occupation that customarily received tips". The relief ends entirely above an earnings threshold, a cliff.

**Open terms.** Two terms are open:

- *tip*: voluntary only, or service charges too;
- *occupation*: listed by the agency, or any tipped occupation.

**Kinds.** Three kinds of actor respond:

- tipped staff near the threshold, who work longer or hold their earnings below it;
- restaurants, which leave tips voluntary or turn part of wages into a service charge (cheaper the more restaurants do it);
- other employers, who pay wages or pay part of them as "tips".

**Enforcement.** Relabelled pay that a reading makes unlawful is detected with probability d = min(1, max(floor, capacity / unlawful mass)). One authority's capacity is spread over every unlawful claim, so widespread breach dilutes detection (Sah 1991; Kleiman 2009).

**The pipeline.** Scrutiny is a composite (theory note §2):

```
law ──readings──▶ interpretations ──games──▶ a population game per reading ──conduct──▶ regimes ──measures──▶ values in declared spaces
```

Each stage has a strategy chosen by name, with settings:

- **Readings.** *declared* takes every reading; *argued* takes the readings the grounded semantics of the declared arguments admits (apodeixis); *conventional* takes the conventions interpreters settle on (nomos).
- **Conduct.** *dynamics* takes the regimes each kind's revision protocol settles to from the declared histories and 64 draws (nomos's several populations); *equilibria* takes the pure Nash equilibria.
- **Results.** These go to hermeneia's evaluation, with the operations each criterion's space licenses. The output is each criterion's envelope over readings and regimes, its standing against a declared threshold, the open terms it turns on, whether it turns on history, the relation between every pair of variants, the frontier and the covering relation.
- **Loopholes.** Found by closing one lawful, paid conduct (theory note §6).

**Criteria and their spaces.** Each space comes with the theories hermeneia established on its elements (`scrutiny.json`, `criteria[].theories`):

| Criterion | Declared by | Space | Theories established |
|---|---|---|---|
| cost | the treasury | reals, ratio scale, additive | total order, lattice, ordered commutative monoid |
| unintended | the act's sponsors | subsets of the kinds | Boolean algebra |
| intended | the act's sponsors | subsets of the kinds | Boolean algebra |
| alike | an equity analyst | partitions of the kinds (L ∧ T) | bounded lattice, **not distributive** (Π₃ contains M₃) |
| breach | the agency | a ladder: widespread < some < none | total order |
| work | a labour economist | reals, ratio scale, a share | total order, **no monoid** (shares are not added) |
| welfare | reported for deliberation | product of the kinds' payoffs | distributive lattice; not compared |

No criterion's values are mapped into the reals. A mean of partitions is not defined, and nothing in the evaluator asks for one.

## 3. Results

`scrutiny.json` holds every value. Its digest is `fe57c854…` (archeion's SHA-256 of the canonical text of what was computed).

### 3.1 The Example

The act and its six variants give 18 outcomes (variant × admissible reading) and 35 regimes.

**A closed text moves the problem from interpretation to enforcement.**

- **As enacted.** Relief reaching unintended kinds is *arguable*. It turns on both open terms and on history.
- **With both terms fixed and a taper ("closed").** It is still arguable, turning on history alone. After a lax first year, relabelling is unlawful but so widespread that detection is too thin to deter it: the same law is obeyed after a careful first year and broken after a lax one.
- **With doubled penalties ("closed, heavier").** It is clear, with one regime.

**A third regime that no history declared.** Under the narrow readings of the act as enacted, three regimes are found.

- From the history in place, everyone keeps to the law (share 0.53 of the draws).
- From the history of relabelling, everyone relabels (0.28).
- From draws alone (0.19), restaurants keep to the law while other employers relabel. Their mass (2.0) is enough to swamp enforcement by themselves.

**Ten loopholes, all relabelling.** Each loophole is a lawful, paid conduct whose closing makes the law's purpose better and none of it worse: other employers' pay as tips under [occupation = any tipped], or restaurants' service charges under [tip = service charges too].

- Staff holding their earnings below the threshold is examined 8 times and is never a loophole. Closing it would deny the relief to the kind it is meant for.

**Like treatment is untenable under every variant of the relief.** It is clear only under the credit. Conversely, unintended relief is untenable under the credit, which reaches every low earner by design: the credit changes the purpose the sponsors declared.

**The frontier and the covers.**

- **Frontier:** {no service charges, listed, closed heavier, credit}.
- **Covers:** enacted < no service charges, enacted < listed, taper < closed, closed < closed heavier.
- **Incomparable:** "closed, heavier" and "credit". The first is better by cost and unintended, the second by alike, and nothing sums them (figure 2).

### 3.2 What the Declared Choices Change

| Variation | What changes | Frontier |
|---|---|---|
| as declared | (the example) | no service charges, listed, closed heavier, credit |
| alike judged by its worst (Smyth) | (no service charges, taper) and (listed, taper) become covers | **closed heavier, credit** |
| argued, kinds of argument unranked | no argument is decisive, so every reading stays admissible | as declared |
| argued, text below purpose and system | one reading per variant, [voluntary only, listed]; **no loophole is left**: relabelling becomes breach, not a loophole | enacted, no service charges, listed, closed heavier, credit |
| conventional | each term's two conventions equally likely (9/19 each; the saddle 1/19 left out) | as declared |
| equilibria | the cover enacted < no service charges disappears | enacted, no service charges, listed, closed heavier, credit |

Three of these deserve a word.

- **Ranking the canons settles the loophole question, not the law's effect.** With text ranked below purpose and system, the act as enacted already reads narrowly. Relabelling is then a breach, and the question passes to enforcement (still arguable, turning on history). The ranking of canons is itself a declaration, open to dispute, and the report names it.
- **A set order is a substantive choice.** The equity analyst who judges a variant by its worst outcome rather than by both ends halves the frontier.
- **The cover enacted < no service charges is small.** It rests on a cost difference of 0.008 at the swamped regime (3.7784 against 3.7706). Making service charges unlawful deters a few restaurants even when enforcement is swamped. The difference exceeds the declared resolution of 10⁻⁴, so it counts. At pure equilibria, where everyone either breaches or does not, it vanishes, and with a coarser resolution it would vanish too. Resolution is a declaration like any other.

### 3.3 Where Enforcement Is Swamped

The variant "closed" was swept over capacities of enforcement from 0.1 to 1.0 and penalties for relief not due from 1 to 6 (figure 4).

- **Two regimes where s·c is small.** Breach is arguable, turning on history, with two regimes, exactly where s·c is small (s the penalty, c the capacity). Elsewhere it is clear, with one regime.
- **The boundary lies near s·c ≈ 1.1, not at the 1.5 a first-order argument gives.** If everyone relabelled, the unlawful mass would be 2.5 and breach would pay while 0.6 > s·c/2.5. Logit revision keeps the breaching share below one, which lowers the unlawful mass and raises detection, so the swamped regime needs a lighter penalty than the bound.
- **An independent check agrees in all 60 cells.** `figures.py` integrates the two unlawful conducts afresh from the example's declarations, as ẋ = σ(Δ/η) − x with Δ_r = 0.2 + 0.5 x_r − s d and Δ_o = 0.6 − s d. It agrees with the engine in all 60 cells, both in where the history of relabelling settles and in how many regimes there are.

## 4. Figures

| Figure | Shows |
|---|---|
| `assets/gallery/scrutiny-01-standings.jpg` | every variant under every criterion: its envelope in its space's notation, its standing, the terms and history it turns on |
| `assets/gallery/scrutiny-02-orders.jpg` | the covering relation among the variants, under the declared set orders and with like treatment judged by its worst |
| `assets/gallery/scrutiny-03-spaces.jpg` | the values reached, drawn in their own spaces: the partition lattice Π₃, the subsets of the kinds not intended, the ladder of breach |
| `assets/gallery/scrutiny-04-enforcement.jpg` | the enforcement sweep against the independent integration |

## 5. What This Does Not Show

- **The world is declared.** Kinds, payoffs, masses, revision protocols, the law of detection and the histories are all declared. Scrutiny says what follows from them, never whether they are true of anything. The report says so in its notes.
- **No uncertainty over parameters.** Each declaration is one point. A credal set over the world (Walley 1991) is the natural extension: the envelope would then range over worlds as well as readings and regimes.
- **Small finite games.** Each kind has two actions. The machinery takes any finite number, but the regimes are found by integration from starts, not enumerated, and recurrent regimes (cycles) are reported as such without a proof that every attractor was found.
- **No search over laws.** The variants are written by hand. A search over amendments (heuresis, ADR 0073) that keeps the frontier is the next step. Its fitness would be this report, never a scalar.
- **No people.** No person or language model reads the act. The *argued* and *conventional* strategies stand in for interpreters by declared rules.

## 6. Reproducing

```sh
bash research/experiments/2026-12-04-scrutiny-of-a-law/run.sh
```

`run.py` builds the API's legislation engine when it is stale, then writes `scrutiny.json`: the example, five variations and the sweep, in about 30 s. A second run reproduces it byte for byte. `figures.py` then draws the four figures and prints the agreement with the integration.

## 7. References

- Egli, H. (1975). A mathematical model for nondeterministic computations. Technical report, ETH Zürich.
- Kleiman, M. A. R. (2009). *When Brute Force Fails: How to Have Less Crime and Less Punishment*. Princeton University Press.
- Sah, R. K. (1991). Social osmosis and patterns of crime. *Journal of Political Economy* 99(6), 1272–1295.
- Sandholm, W. H. (2010). *Population Games and Evolutionary Dynamics*. MIT Press.
- Smyth, M. B. (1978). Power domains. *Journal of Computer and System Sciences* 16(1), 23–36.
- Walley, P. (1991). *Statistical Reasoning with Imprecise Probabilities*. Chapman and Hall.
