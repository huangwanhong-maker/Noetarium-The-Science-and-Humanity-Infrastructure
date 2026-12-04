# Scrutiny of Laws: Readings, Regimes and Results in Declared Spaces

*Status: draft (2026-12-04), proposed; [ADR 0211](../../../development/decisions/0211-scrutiny-of-laws.md). Activity: research.* The theory of the legislation domain's module `scrutiny`, of hermeneia's `evaluation` ([decision 0002](../../../foundations/hermeneia/development/decisions/0002-evaluation-in-declared-spaces.md)) beneath it, and of nomos's several populations ([decision 0022](../../../foundations/nomos/development/decisions/0022-several-populations.md)).

## 1. Purpose

A law does not act by its words alone. What it does depends on three things:

- which of its readings prevails;
- what the people it governs then do, which depends on what they did before;
- by what one judges the result, and in what kind of space that judgement lives.

An evaluator of laws that is to ground an evolutionary legislation must keep all three open.

- **Every admissible reading.** It reports what each reading gives, and names the open terms on which a conclusion turns.
- **Every regime.** It reports every regime conduct may settle to, and says when a conclusion turns on history.
- **Results in their own spaces.** It leaves each result in the space its declarer chose, compares results only as that space licenses, and never sums criteria that different people declared.

Such an evaluator yields no score. It yields a preorder on the variants of a law, with every incomparability kept and explained. That preorder is the basis on which a search over laws can select (§8).

## 2. Scrutiny as a Composite

**Definition 2.1 (law, terms, readings).** A *law* $L$ has open terms $t_1, \dots, t_m$. Each term has a finite nonempty set of readings $R_j$. An *interpretation* is $\iota \in I(L) = \prod_j R_j$. A *rule* names a kind of actor $k$, an action $a$ and a condition $\iota_{j} = r$ on some terms. Where its condition holds it sets the action's legal effects: lawful or prohibited, a transfer $\tau$, a sanction $s$, and quantities (an amount of relief, say).

**Definition 2.2 (effects).** Under $\iota$, the effects $E_\iota(k, a)$ combine the rules whose conditions hold:

- $(k, a)$ is prohibited if any applicable rule prohibits it;
- transfers and quantities add;
- the sanction is the largest.

**Definition 2.3 (world and game).** A *world* $W$ declares kinds $k$ with masses $n_k$, finite action sets $A_k$, base payoffs $b_{ka}$, a scruple $\sigma_k$ (the cost of acting unlawfully at all), revision protocols and rates. It also declares interactions $w_{ka,k'a'}$ and an enforcement capacity $c$ with a floor $f$. A state is $x = (x^k)_k \in \prod_k \Delta(A_k)$. Under $\iota$, the unlawful mass is $m_\iota(x) = \sum_{(k,a)\ \text{unlawful}} n_k x^k_a$, and detection is

$$
d_\iota(x) = \min\bigl(1, \max(f, c / m_\iota(x))\bigr) \quad (d_\iota = 1 \text{ when } m_\iota = 0),
$$

one authority's capacity spread over every unlawful act (Sah 1991; Kleiman 2009). The payoff of $(k, a)$ is

$$
F^\iota_{ka}(x) = b_{ka} + \sum_{(k', a')} w_{ka,k'a'}\, x^{k'}_{a'} + \tau_\iota(k,a) - [\,(k,a) \text{ unlawful}\,]\bigl(\sigma_k + s_\iota(k,a)\, d_\iota(x)\bigr).
$$

**Lemma 2.4 (breach is a strategic complement).** Where $c/m_\iota(x) \in (f, 1)$, the payoff of an unlawful action is non-decreasing in the share of any unlawful action of any kind.

*Proof.* There $d_\iota = c/m_\iota$, which is decreasing in $m_\iota$. $m_\iota$ is increasing in every unlawful share, and $F^\iota_{ka}$ depends on $d_\iota$ only through $-s\,d_\iota$ with $s \ge 0$. ∎

*Remark.* Lemma 2.4 is why a law with a fixed text can have two regimes: one where few breach and detection deters, one where many breach and detection is too thin. Which prevails is decided by history (David 1985), so the evaluator must say when a conclusion turns on it.

**Definition 2.5 (strategies of emergence).**

- An *interpretive strategy* maps a law to a finite nonempty set of interpretations, $\mathcal{I}: L \mapsto \mathcal{I}(L) \subseteq I(L)$, each possibly with a share.
- A *conduct strategy* maps a game to a finite nonempty set of regimes $\mathcal{C}(F^\iota) \subseteq \prod_k \Delta(A_k)$. Each regime carries the declared histories that reach it, its share of the draws, whether it is stable and whether it is a Nash equilibrium.
- A *measure* $\mu_c$ maps a situation $(W, L, \iota, E_\iota, x)$ to a value in a declared space $V_c$.

**Definition 2.6 (scrutiny).** For a variant $\alpha$ (the law $L_\alpha$ obtained by applying amendments to $L$), the outcomes are

$$
O(\alpha) = \{(\iota, x) : \iota \in \mathcal{I}(L_\alpha),\ x \in \mathcal{C}(F^\iota)\},
$$

and criterion $c$'s values are $O_c(\alpha) = \{\mu_c(W, L_\alpha, \iota, E_\iota, x) : (\iota, x) \in O(\alpha)\} \subseteq V_c$.

*Remark.* Definition 2.6 is the Kleisli composite $\mu_c \circ \mathcal{C} \circ G \circ \mathcal{I}$ in the monad $\mathcal{P}^+_{\text{fin}}$ of finite nonempty sets, where $G: \iota \mapsto F^\iota$ is a function. Shares and histories annotate the elements; no comparison reads them (they are reported). Any stage may therefore be replaced by another Kleisli arrow without touching the rest. That is how the module takes new strategies (§7).

**Definition 2.7 (amendments).** An amendment is an endomorphism of laws. *fix* a term to one reading; *add a reading*; *drop* a rule; *add* a rule; *set* a rule's transfer, sanction or quantity. A variant is a finite word of amendments, applied in order.

## 3. Regimes

The conduct strategy *dynamics* integrates nomos's mean dynamic for several populations,

$$
\dot x^k = \lambda_k\, V_k\bigl(F^{\iota,k}(x), x^k\bigr),
$$

where $V_k$ is the kind's revision protocol (Sandholm 2010, Table 13.1; logit by default, with noise $\eta$). It integrates from each declared history and from keyed uniform draws, and groups the ends within a distance. A regime is a rest point (the path's speed falls below a tolerance) or a recurrent regime (time average and spread over the end of the path). It is stable when each of a declared number of perturbations returns to it. Regimes reached only by draws are kept when their share reaches a declared minimum; regimes reached by a declared history are always kept.

The strategy *equilibria* enumerates pure profiles and keeps the Nash equilibria. It is exact for pure equilibria and blind to mixed ones.

*Caveat.* Regimes are found from starts, not enumerated. A regime whose basin no start enters is missed. The report therefore states its starts, and the experiment checks the boundary between regimes against an independent integration (`research/experiments/2026-12-04-scrutiny-of-a-law`, §3.3).

## 4. Measures and Their Spaces

| Measure | Value | Space | Theories the space establishes |
|---|---|---|---|
| amount | $\sum_k n_k \sum_a x^k_a q_{ka}$ of a declared quantity | reals, ratio scale, with a unit | total order; ordered commutative monoid |
| share | mass in the named conduct over the mass of its kinds | reals in $[0, 1]$, ratio scale | total order; no addition |
| reached | the kinds receiving more than a threshold of a quantity, outside the declared ones | subsets of the kinds | Boolean algebra |
| alike | $L \wedge T$: the partition of kinds that are alike (declared) met with the partition of kinds treated alike (within a tolerance) | partitions of the kinds | bounded lattice, not distributive |
| breach | the share of conduct the rules forbid, cut into declared levels | a chain of levels | total order |
| payoffs | each kind's mean payoff | product of the kinds' reals | lattice (Pareto's order); not total |

A measure of one's own is a callback into any space (`Custom`). Values are rounded at a declared resolution before they are compared, so that a difference smaller than the declarer cares about is not reported as one.

*Rationale.* *alike* is a partition and not a number because like treatment is a relation among kinds, after Aristotle's "treat like cases alike". The lattice of partitions is not distributive (it contains $M_3$ once there are three kinds), so it has no valuation that is additive over joins and meets. A mean of partitions is therefore not defined, and the evaluator never forms one.

## 5. Evaluation and Its Propositions

Fix a criterion $c$ with space $V_c$, a direction (greater or lesser is better) and a set order $\sqsubseteq \in \{\text{H}, \text{S}, \text{EM}, \text{every}\}$:

- $A \sqsubseteq_H B$ iff every $a \in A$ lies below some $b \in B$;
- $A \sqsubseteq_S B$ iff every $b \in B$ lies above some $a \in A$;
- $\text{EM}$ is their conjunction;
- *every* asks $a \le b$ for all pairs.

**Definition 5.1 (relations).** $\alpha \preceq_c \beta$ iff $O_c(\alpha) \sqsubseteq O_c(\beta)$, oriented by the direction. For tiers $T_0, T_1, \dots$ of compared criteria, $\alpha \preceq_\tau \beta$ iff $\alpha \preceq_c \beta$ for every $c \in T_\tau$. The overall relation decides at the first tier where the two variants are not equivalent:

$$
\alpha \preceq \beta \iff \bigl(\forall \tau.\ \alpha \equiv_\tau \beta\bigr) \ \lor\ \exists \tau.\ \bigl(\forall \sigma < \tau.\ \alpha \equiv_\sigma \beta\bigr) \land \alpha \prec_\tau \beta .
$$

The *frontier* is the set of variants nothing is strictly above. The *covers* are the pairs $\alpha \prec \beta$ with nothing strictly between.

**Definition 5.2 (standing, pivots, history).** Given a threshold $\theta \in V_c$:

- the standing of $(\alpha, c)$ is *clear* if every value in $O_c(\alpha)$ is at least as good as $\theta$, *untenable* if none is, and *arguable* otherwise;
- a term $t_j$ is a *pivot* if restricting $O(\alpha)$ to interpretations with $\iota_j = r$ changes the standing for some $r$;
- the result *turns on history* if two regimes of one interpretation give different values.

**Proposition 1 (invariance).** Let $\varphi: V_c \to V'_c$ be an order-isomorphism, applied to every value and to the threshold. Every relation, standing, pivot, the frontier and the covers are unchanged.

*Proof.* Each is defined by a first-order formula in $\le$ over the finite sets $O_c(\alpha)$ and $\theta$. An isomorphism preserves every first-order formula of its signature. ∎

*Caveat.* Under *every*, two distinct variants with the same outcomes, not all equivalent, are reported incomparable rather than equivalent. That order asks that every outcome of one be at least every outcome of the other, which is the declarer's choice; the other three orders have no such case.

*Remark.* On an ordinal scale, then, nothing depends on the numbers chosen to label its levels. The check carries costs by $x \mapsto x^3 - 10$ and finds the report unchanged.

**Proposition 2 (preorder).** If each $V_c$ is preordered, $\preceq$ is a preorder on the variants.

*Proof.* Each of $\sqsubseteq_H$, $\sqsubseteq_S$, $\sqsubseteq_{EM}$ is a preorder on finite nonempty subsets of a preorder:

- reflexivity: take $b = a$;
- transitivity: compose the witnesses.

*every* is transitive on nonempty sets, through any element of the middle set. It is not reflexive on a set whose values are not all equivalent. The relation on variants is therefore taken as $\alpha \preceq_c \beta$ iff $\alpha = \beta$ or $O_c(\alpha) \sqsubseteq O_c(\beta)$, which is reflexive by definition and transitive as its set order is. So each $\preceq_c$ is a preorder, and each $\preceq_\tau$ is one, as an intersection of preorders.

The overall relation is the lexicographic product of the $\preceq_\tau$, pulled back along the diagonal $\alpha \mapsto (\alpha, \alpha, \dots)$. A lexicographic product of preorders is a preorder. Take $\alpha \preceq \beta \preceq \gamma$, decided at tiers $\tau$ and $\tau'$ (or never), and let $\tau'' = \min(\tau, \tau')$. Below $\tau''$ all three are equivalent. At $\tau''$, one step is strict and the other weak, or both are strict. The composite is weak at $\tau''$, and strict there unless $\gamma \preceq_{\tau''} \alpha$. But that, with $\alpha \preceq_{\tau''} \beta \preceq_{\tau''} \gamma$, makes all three equivalent at $\tau''$, contradicting a strict step. The case in which neither is decided is reflexive. ∎

**Proposition 3 (fixing a term).** Let $\alpha'$ be $\alpha$ with term $t_j$ fixed to $r \in R_j$. Assume the interpretive strategy is *declared* and the conduct strategy is a function of the game (keyed draws). Then:

- $O_c(\alpha') \subseteq O_c(\alpha)$;
- hence $\alpha' \preceq_c \alpha$ in the Hoare order and $\alpha \preceq_c \alpha'$ in the Smyth order;
- an envelope never widens, and a standing never becomes less clear: arguable may become clear or untenable, and clear or untenable stays as it is.

*Proof.* Under *declared*, $\mathcal{I}(L_{\alpha'}) = \{\iota \in \mathcal{I}(L_\alpha) : \iota_j = r\}$. For such $\iota$, the rules that apply, hence $E_\iota$ and $F^\iota$, are the same in both laws. A rule conditioned on a removed reading applied under no remaining interpretation anyway. So $\mathcal{C}(F^\iota)$ is the same set, and $O(\alpha') \subseteq O(\alpha)$, which gives the inclusion of values.

For the set orders, take each element as its own witness. A subset's envelope lies within the set's. If every value meets $\theta$, so does every value of a subset; if none does, none of a subset does. ∎

*Remark.* Under *argued* the inclusion still holds when arguments bear only on their own term, as here. Under *conventional* it does not: shares are renormalised, and a convention may lose its rival. Proposition 3 is stated for the declared strategy only. Note also that a cover such as enacted ≺ "no service charges" is not implied by Proposition 3. It comes from the cost criterion's both-ends order, where the fixed variant's highest cost is lower.

## 6. Loopholes by Counterfactual Closing

**Definition 6.1.** Let $\alpha$ be a variant, $\iota$ an interpretation and $(k, a)$ a conduct with three properties:

- it is lawful under $\iota$;
- it is *paid*: it receives a transfer or a quantity;
- it is *chosen*: its share is at least a declared level in some regime.

Its *closing* $E^{-}_\iota$ withdraws that conduct's transfer and quantities and leaves every other effect as it was. Conduct then settles again from the same histories and draws. $(k, a)$ is a *loophole* under $\iota$ if, for the criteria declared *of the law's purpose*, closing makes at least one better and none worse or incomparable, each compared by its own set order.

*Remark.* A loophole is relative to the purposes declared. In the example, staff holding their earnings below the threshold are lawful, paid and chosen. Closing that conduct would deny the relief to the kind it is meant for, so it is examined and is not a loophole. A conduct unlawful under $\iota$ is never a loophole under $\iota$: it is a breach, and the question passes to enforcement. That is why ranking the canons (§7), which makes the narrow reading prevail, leaves no loophole and only breach.

*Caveat.* Closing withdraws what the law pays to one conduct; it does not prohibit it. Displacement is captured only insofar as conduct settles elsewhere in the declared world.

## 7. Strategies as a Registry

The interpretive and conduct strategies are named, registered and chosen by declaration, each with settings. A new strategy is a class with `readings(law)` or `regimes(world, effects, histories)`: a new Kleisli arrow (Remark after Definition 2.6).

- **declared.** Every interpretation in $I(L)$.
- **argued.** The interpretations whose readings are admissible under the declared interpretive arguments, by apodeixis's grounded semantics (Dung 1995). Arguments for rival readings of a term attack one another. A declared ranking of canons (text, purpose, system, …) lets the stronger defeat the weaker, and declared undercuts remove arguments. With the canons unranked, no argument is decisive and every reading stays admissible. An argument for a reading that an amendment removed bears on nothing.
- **conventional.** For each term, the interpreters form a population choosing among its readings. A reading's worth is its fit (the summed weights of the canons arguing for it) plus *conformity* times its share. The term's conventions are the stable rest points of logit revision from a grid of starts, each with its share; a saddle is reached only from its separatrix and is left out. Terms are taken to settle independently, so an interpretation's share is the product of its terms' shares (Lewis 1969; Young 1993).
- **dynamics** and **equilibria** (§3).

*Caveat.* A convention per term ignores interpreters who read terms together. A model of a court, a precedent system or a doctrine (the law domain's `doctrine`) is a further strategy, not a change to this one.

## 8. Toward an Evolutionary Legislation

An evolutionary legislation has variation, selection and retention. Scrutiny supplies the second without collapsing it to a score.

- **Variation.** Amendments (Definition 2.7) are the operators. A variant is a word in the free monoid of amendments, acting on laws by `apply`, and two words that give the same law are the same variant for scrutiny.
- **Selection.** The frontier and the covering relation of §5 form a preorder, not a ranking. An archive keyed by each variant's profile of standings (clear, arguable, untenable on each criterion) keeps the best of each kind: quality-diversity in heuresis's sense (ADR 0073), with the profile as its descriptor.
- **Retention.** Each report's digest (archeion's SHA-256 of a canonical text of what was declared and found) can be sealed in a journal, as the needs search and theories of the case are, so that a search's selections can be replayed and audited.
- **People decide.** A variant on the frontier is a candidate for deliberation, not an enactment. The report names who declared each criterion and its threshold. When a choice between frontier variants is made, it is made by someone, on a record.

Not built: the search itself, its archive, and its sealed journal.

## 9. What Is Not Claimed

- A scrutiny is computed from its declarations: the world, the law's rules, the criteria and the strategies. Its conclusions are about them. Every report says that it is evidence for deliberation, not a verdict.
- The payoff law is a stylised model of compliance (Becker 1968, with Sah's dilution of detection). Its parameters are declared, never estimated here.
- Regimes are found from starts (§3), and a convention per term assumes independence (§7).
- No uncertainty over the world is represented. A credal set of worlds, with the envelope over worlds as well as readings and regimes, is the natural extension.

## 10. References

- Becker, G. S. (1968). Crime and punishment: an economic approach. *Journal of Political Economy* 76(2), 169–217.
- David, P. A. (1985). Clio and the economics of QWERTY. *American Economic Review* 75(2), 332–337.
- Davey, B. A. and Priestley, H. A. (2002). *Introduction to Lattices and Order*, 2nd ed. Cambridge University Press.
- Dung, P. M. (1995). On the acceptability of arguments and its fundamental role in nonmonotonic reasoning, logic programming and n-person games. *Artificial Intelligence* 77(2), 321–357.
- Egli, H. (1975). A mathematical model for nondeterministic computations. Technical report, ETH Zürich.
- Kleiman, M. A. R. (2009). *When Brute Force Fails: How to Have Less Crime and Less Punishment*. Princeton University Press.
- Lewis, D. K. (1969). *Convention: A Philosophical Study*. Harvard University Press.
- MacCormick, D. N. and Summers, R. S., eds. (1991). *Interpreting Statutes: A Comparative Study*. Dartmouth.
- Moggi, E. (1991). Notions of computation and monads. *Information and Computation* 93(1), 55–92.
- Sah, R. K. (1991). Social osmosis and patterns of crime. *Journal of Political Economy* 99(6), 1272–1295.
- Sandholm, W. H. (2010). *Population Games and Evolutionary Dynamics*. MIT Press.
- Smyth, M. B. (1978). Power domains. *Journal of Computer and System Sciences* 16(1), 23–36.
- Young, H. P. (1993). The evolution of conventions. *Econometrica* 61(1), 57–84.
