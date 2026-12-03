# Norms as Constraints, and the Charter as One of Their Carriers

*Status: draft (2026-12-04), proposed, awaiting the author's review; nothing in it is committed. [ADR 0210](../../../development/decisions/0210-norms-read-from-the-record.md); nomos's [decision 0021](../../../foundations/nomos/development/decisions/0021-norms-as-constraints.md) and its module [`norms`](../../../foundations/nomos/norms/README.md); the domain's module `norms` ([norms.hpp](../norms/include/communities/norms/norms.hpp), [check_norms.cpp](../norms/tests/check_norms.cpp)); the experiment [The Regimes of a Norm](../../../research/experiments/2026-12-04-norms-as-constraints/README.md). It reads the author's formalism, Huang (2026), [A Three-Register Operator Formalism for Initial Manifesture Norm Formation](../../../docs/discussion/2026-12-01-initial-manifesture-norm-formation/), into what a record of conduct can show.*

## 1. The Problem

The communities domain and thesmos beneath it represent a group's order by its charter. The charter's choice rules say who may do what, and its norms of access say who may reach which holdings. The fold decides every act by them. An act the charter permits is admitted; any other is refused. On this representation a norm is a clause of a charter, and nothing else counts as one.

The author found this strange. We had carried a concept of human societies, the charter, into a society of heterogeneous subjects, and it had become hard to ask from a meta level how norms form. Their proposal:

> "I think charter should only as one of norm/nomo model? I think in metaphysics aspect, norm just some contrainst for agents' dynamics. But some stable recognized constrains, we symbolized and define it in nature language space, we may call it 'law', 'charter', etc..."

This note makes that proposal exact and builds it. In outline:

- A **norm** is a constraint on agents' conduct, kept in place by that conduct.
- A **charter** is one family of **carriers**: symbolic statements of constraints, in force over a span.
- **The relation between them is open.** A constraint may have no carrier; a carrier may state a constraint no one keeps; and the two may come apart and together again over time.

The author's formalism describes this relation in three registers. Section 3 reads those registers off a record. Section 4 proves what a record can and cannot show. Section 5 names the regimes of the formalism as paths through the registers, and §6 produces each in a model. Section 8 reads a commons founded on the domain's own preset.

The note also explains why the charter-centred design hid norm formation. The fold enforces every clause. Read from admitted acts, every clause is then followed perfectly, whatever the agents would have done (Proposition 1). The relational register, where norms proper live, shows only in two places: refused requests, and conduct the charter leaves free.

Carriers enter such a society only through its founding and its bills. The upward channel of the formalism (its Theorem 3: the seed $\eta$ that conduct gives to articulation) therefore runs only through a member who chooses to propose a bill. Nothing in the record reads a norm from conduct and offers it as a carrier. The design gave no means to see a norm before someone proposed it. Without such a seed the formalism's symbolic system stays in its vacuum.

## 2. Records, Constraints and Carriers

**Definition 2.1 (Record).** A *record* is a finite sequence of *events* $e_1, \dots, e_n$. Each event $e$ has:

- an actor $a(e)$;
- a time $t(e)$;
- an outcome $o(e) \in \{\text{done}, \text{refused}, \text{observed}\}$;
- a set of targets $T(e)$;
- features $F_e$, a map from feature names to finite *sets* of values.

An *attempt* is an event that is done or refused. A feature may hold several values: an actor may hold several positions at once. So no value of a feature is ever taken to imply the absence of another.

**Definition 2.2 (Constraint).** A *literal* is $f \ni v$ or $f \not\ni v$. A *situation* $S$ is a finite conjunction of literals. A *requirement* $Q$ is either $f \cap V \neq \emptyset$ (the feature takes a value in $V$) or $f \cap V = \emptyset$ (it takes none). A *constraint* is a pair $c = (S, Q)$. For an attempt $e$:

- $c$ *applies* to $e$ when $S(e)$ holds;
- $e$ *complies* with $c$ when $c$ applies and $Q(e)$ holds;
- $e$ *violates* $c$ when $c$ applies and $Q(e)$ fails.

**Definition 2.3 (Implication).** $c \le c'$ ($c$ is *narrower* than $c'$) when every event that $c$ applies to, $c'$ applies to, and every event that complies with $c$ complies with $c'$. This is decided syntactically: $S$ entails $S'$, and $Q$ entails $Q'$ on the features they share. It gives each pair of constraints one of four relations: the same, narrower, broader, or unrelated.

**Definition 2.4 (Carrier).** A *carrier* $\kappa = (\text{text}, R_\kappa, [s_\kappa, u_\kappa))$ consists of:

- a symbolic text;
- its *readings* $R_\kappa$, a set of constraints, so that an open text may be read several ways;
- a span of the record in which it is in force.

**Definition 2.5 (Charter).** A *charter* of a group is a finite family of carriers. Each version of the charter contributes one carrier per constraint its rules state, with span from the event after the act that adopted the version to the act that replaced it. Other carriers are possible:

- a posted rule;
- a precedent;
- a scribe's summary of what is done;
- a text a model proposes.

None of these has a privileged status as *the* norm.

*Remark.* A carrier is the formalism's manifesture: "publicly inspectable, communicable, and reproducible" (the formalism's Definition 3.1). That a text exists does not make it in force. Its span records only when it was public and citable. Whether conduct keeps it is a separate question, answered by §3.

## 3. Three Registers of a Constraint

The formalism represents a community at a cut $t$ by a triple $(o_t, \rho_t, m_t)$ in three registers that do not reduce to one another:

- **ontological ($O$):** substrates, capacities, environmental affordances;
- **relational ($R$):** couplings, expectations, habits;
- **manifest ($M$):** carriers.

A record gives no access to the triple itself. It does give, for each constraint $c$ and each window $W$ of the record, three facts that answer to the three registers.

**Definition 3.1 (Register reading).** Fix thresholds:

- $\theta_r \in (0,1)$ for regularity (default 0.8);
- $\theta_e \in (0,1)$ for enforcement (default 0.9);
- $\theta_p \in (0,1)$ for pressure (default 0.1);
- a confidence $1-\alpha$ (default 0.95).

In a window $W$, with $A$ the attempts to which $c$ applies:

- $O_c(W) = 1$ when attempts that violate $c$ are refused: among the violating attempts in $A$, the refused share is at least $\theta_e$. The constraint is then an impossibility of the ground, so far as the record shows: conduct cannot break it.
- $R_c(W) = 1$ when two things hold. The acts done in $A$ are *regular*: the lower Wilson bound of their compliance is at least $\theta_r$. And the attempts are not *pressed* against $c$: the share of attempts in $A$ that are refused is below $\theta_p$. Conduct keeps the constraint: what agents do meets it, and what they try to do does not push against it.
- $M_c(W) = 1$ when some carrier in force in $W$ has a reading equal to $c$, broader or narrower.

The *register word* of $c$ is the sequence of $\chi_c(W) = (O_c, R_c, M_c)(W) \in \{0,1\}^3$ over successive windows.

$R$ asks about refused attempts as well as acts done. That is what lets the relational register be seen through enforcement (Proposition 1).

Two further facts qualify the $R$ register without being registers themselves.

- **Specific.** Compliance is higher where $c$ applies than among acts elsewhere that carry the required feature (Newcombe's interval for a difference of proportions).
- **Answered.** Violations draw a declared response more often than compliant acts do. A response is an event of a declared kind, directed at the violator, within a window. These are Bicchieri's sanctions, or Axelrod's vengefulness.

**Definition 3.2 (Norm, convention, custom).** A constraint that is in $R$, violable (some attempt violates it) and specific is a *convention* in the record. A convention whose violations are answered is a *tacit norm* if no carrier states it, and a *written norm* if one does. A convention whose violations are not answered, and which no carrier states, is a *custom*.

*Rationale.* Each register is a projection of the formalism's triple onto one constraint and one window, and each is decided by a test on the record.

- $O$ is what cannot be done.
- $R$ is what is done and could have been otherwise.
- $M$ is what is said.

Ostrom's distinction between rules-in-form and rules-in-use is the distinction between $M$ and $R$. Hindriks and Guala's rules as equilibria with their symbolic descriptions, and Aoki's "summary representations" of equilibria, are the case $R \wedge M$. Lessig's "code is law" is the case $O \wedge \neg M$: a constraint the ground enforces that no carrier states.

Definition 3.2's convention is Lewis's (1969) regularity sustained by expectations, read from conduct alone. Ullmann-Margalit's (1977) norms of coordination are its answered case. Hart's (1961) rule of recognition is a carrier about carriers: it says which texts are in force. Here that is taken as given by the chronicle's replay (Definition 2.5), which is why a charter's versions, and not any text a member writes, are the carriers read.

The eight cells of $\{0,1\}^3$ are all inhabited:

| $O$ | $R$ | $M$ | Name in the record | Example |
|---|---|---|---|---|
| 0 | 0 | 0 | no constraint | |
| 0 | 1 | 0 | custom, or tacit norm if answered | acknowledgement by reviewers (§8) |
| 0 | 0 | 1 | dead letter | a carrier imposed on contrary conduct, unenforced (§6) |
| 0 | 1 | 1 | written and followed | bottom-up crystallisation (§6) |
| 1 | 0 | 0 | unwritten code | a platform default no text states |
| 1 | 0 | 1 | enforced and pressed against conduct | who may report, under the first charter (§8) |
| 1 | 1 | 0 | enforced, unwritten, kept anyway | a physical limit no one tries to pass |
| 1 | 1 | 1 | enforced and written, conduct agreeing | the stable institution |

## 4. What a Record Can Show

**Proposition 1 (Enforcement masks acceptance).** Suppose every attempt that violates $c$ in $W$ is refused. Then every act *done* in $W$ to which $c$ applies complies with $c$, whatever the agents' dispositions. The compliance of acts done carries no information about those dispositions. The information is in the refused attempts alone: $R_c(W)$ is decided by whether the share of attempts refused is below $\theta_p$.

*Proof.* A done act that violated $c$ would be a violating attempt that was not refused. Under the hypothesis there is none, so the compliance of done acts is 1 for every population of agents. Regularity then holds whenever any act is done, so $R_c(W)$ reduces to the condition on pressure. The share of attempts refused is the share that would have violated $c$, and the dispositions enter only there. ∎

**Corollary 1 (A charter enforced by the fold).** In a group whose fold admits only the acts its charter permits, every admitted act complies with every carrier of the charter in force. Read from admitted acts, every rule of the charter is in $M$ with compliance 1. Whether it is also in $R$ can be read only from refused requests.

So a record that keeps no refusals shows no relational register for any written rule, and norms proper can be seen only in what the charter leaves free: acts it permits but does not require.

The society's record of ADR 0207 keeps refused requests as events, so the domain can read $R$ for the charter's rules. Section 8 shows both halves:

- 44 constraints are profiled with no act done violating any of them;
- the visitor's 20 refused reports are the only trace of a disposition the first charter forbade.

**Proposition 2 (A constraint never broken cannot be told from a preference).** Let a generating process give, at each step, a law of the next event conditional on the history. Suppose two processes agree on that law at every history containing no violation of $c$. They may differ in how violations of $c$ are answered, and in what agents would expect after one. Then the two processes give every violation-free record the same probability.

*Proof.* The probability of a record is the product of the conditional laws along it. A violation-free record passes only through histories containing no violation, where the two laws agree. ∎

So the profile reports a constraint that is never broken as *never broken*, and asserts no norm. This is the discrete form of the formalism's hidden-mode equivalence (its Proposition 9(a)). The disposition to answer a breach lies in the kernel of what a violation-free record shows. The custom and the tacit norm of §6 make the point from the other side: their acts are drawn alike, and only answers to breaches, which occur, separate them.

**Proposition 3 (A carrier coupled to no one changes no act).** In nomos's model of formation (§7.1), suppose that for every kind of agent the belief in carriers $w$ and the worth of compliance $\lambda$ are both 0, and that no carrier is enforced. Then the sequence of acts is the same function of the random streams for every sequence of carriers, every scribe and every vote.

*Proof.* An act depends on four things: the agent's sample of the memory, the payoffs, the partner drawn, and the draw of error. Each draw comes from a calx stream keyed by its purpose, period and agent. Carriers enter an act only through $w$, $\lambda$ and enforcement, all of them null. Scribes and votes draw from streams of their own and change no other key. ∎

Proposition 3 is a guarantee of the realisation, not a theorem about societies. It is what lets the experiment compare two scribes over *the same conduct*, act for act (§6.2). The manifest register then moves while the relational one stays exactly fixed: the formalism's horizon shift, at constant $\rho$.

**Proposition 4 (A valued carrier moves stochastic stability).** Take one situation, a symmetric $2 \times 2$ coordination game, and agents of one kind reading $k$ of the last $m \ge 2k$ acts with error $\varepsilon$. By Young (1993) the chain on memories is regular, and as $\varepsilon \to 0$ its stationary law concentrates on the convention of least stochastic potential.

A carrier stating act $x$, valued at $\lambda$ by every agent, adds $\lambda$ to the payoff of playing $x$, whoever the partner. This changes the share of $x$ in a sample at which $x$ becomes a best response, and with it the resistances.

In the stag hunt with payoffs $\bigl(\begin{smallmatrix}4 & 0\\ 3 & 3\end{smallmatrix}\bigr)$, $k = 3$ and $m = 8$:

- stag is a best response when at least three quarters of the sample is stag, so leaving stag takes one mistake and leaving hare takes three, and hare is stochastically stable;
- with a carrier of stag valued at $\lambda = 2$, stag is a best response from a quarter, so the resistances become 3 and 1, and stag is stable.

*Proof.* The thresholds follow from comparing the payoffs $4p + \lambda$ and $3$, where $p$ is the share of stag in the sample, with $\lambda \in \{0, 2\}$. The resistance from convention $y$ to $x$ is the least number of mistakes after which some sample of $k$ makes $x$ a best response. Here it is the least $j$ such that a sample holding $j$ of $x$ makes $x$ a best response, as in Young's (1993) analysis of $2 \times 2$ games with $k \le m/2$. The exact stationary laws, computed by GTH elimination for $\varepsilon$ from 0.2 to $10^{-4}$, follow the slope $\pm 2$ that the resistances' difference predicts (the experiment, §4). ∎

This is the discrete form of the formalism's downward coupling $\gamma_{M \to R}$. A carrier that agents value changes which convention a population keeps in the long run; one they do not value changes nothing (Proposition 3).

## 5. Regimes as Paths Through the Registers

The formalism's regimes are statements about trajectories of $(o, \rho, m)$. Read onto one constraint, each becomes a pattern in its register word, together with the facts of §3. The profile's marks are names for those patterns.

| Regime of the formalism | Path of $\chi_c$ | Mark | Further condition |
|---|---|---|---|
| pre-symbolic tacit equilibrium (its Theorem 4) | $R$ throughout | custom | violable, unanswered |
| the same, maintained by peers | $R$ throughout | tacit norm | violable, answered |
| bottom-up crystallisation (Theorem 4) | $R \to R \wedge M$ | written and followed | |
| dead-letter norm (Theorem 5(a)) | $M$ throughout, never $R$ | dead letter | in no window regular |
| top-down directive capture (Theorem 5(a)) | $O \wedge M$, refusals falling, then $R$ | captured | refused share falls below the pressed level while compliance stays regular |
| retentive (zombie) norm (Theorem 5(b)) | $R \wedge M \to M$ | zombie | some early window regular, the last not |
| non-gradient contestation (Theorem 6) | $R, M, R, M, \dots$: kept while unwritten, written once left | contested | trend swinging |
| horizon-shift manifesture (Theorem 7) | $R \to R \wedge M$, with $R$ fixed | written and followed | read against a run with the same conduct (Proposition 3) |
| interpretive capture (Theorem 8(a)) | $R \wedge M \to M$ for the old carrier; $R$ unwritten for the new conduct | zombie | after a change of the ground |
| attuned breakthrough (Theorem 8(b)) | $R \wedge M \to R' \wedge M'$ | written and followed on the new carrier's span | |

*Remark.* The table reads regimes; it does not identify causes. Directive capture and bottom-up crystallisation both end in $R \wedge M$, and only the path tells them apart: refusals falling in the first case, a carrier written after the conduct in the second. A pattern can also arise from a cause other than the formalism's. Section 8 gives an example: a rule-in-use whose refusals fell because a bill relaxed the rule above it is also marked "captured". To avoid this, the domain profiles rules-in-form on each carrier's own span. Profiling rules-in-use the same way is open (§9).

## 6. The Regimes Produced

The experiment runs each regime in nomos's model of formation and reads the record of each run with the profile's default thresholds. The profile is not told the setting. Every regime is named by its record alone.

| Run | Compliance | Refused | Breaches answered | Registers by window | Marked |
|---|---|---|---|---|---|
| custom | 0.970 | 0 | 0 of 120 | R R R R | custom |
| tacit norm | 0.970 | 0 | 117 of 120 | R R R R | tacit norm |
| written and followed | 0.987 | 0 | 0 of 38 | RM RM RM RM | written and followed |
| dead letter | 0.030 | 0 | 0 of 3,880 | M M M M | dead letter |
| captured | 1.000 | 283 | none | OM ORM ORM ORM | enforced, written and followed, captured |
| zombie | 0.498 | 283 | 0 of 3,874 | OM ORM M M | zombie |
| internalised ($\lambda = 2$) | 0.989 | 155 | 0 of 85 | ORM ORM RM RM | written and followed |
| interpretive capture | 0.342 | 0 | 0 of 5,919 | RM RM M M M M | zombie |
| attuned rewriting | 0.984 | 0 | 0 of 92 | RM RM RM RM RM RM | written and followed |
| contested | 0.504 | 0 | 0 of 2,976 | ∅ R M R M … R (30 windows) | contested |

The register words are those of §5, read by nomos's profile (Definition 3.1, at its defaults).

- **Capture followed by release.** The zombie run is a capture, then its release: OM, ORM, M, M.
- **Internalisation.** In the internalised run the constraint leaves $O$ and stays in $R \wedge M$.
- **Contestation.** For the constraint "the first act", contestation alternates $R$ and $M$ and never reaches $R \wedge M$: the carrier states the act exactly when conduct has left it.
- **Crystallisation in coarse windows.** The crystallisation shows $RM$ from its first window, because the scribe writes at period 100, inside the first of four windows. Finer windows would show $R$ before $RM$.

![Ten regimes](../../../assets/gallery/norms-01-regimes.jpg)

### 6.1 What the Runs Show

- **The custom and the tacit norm are told apart only by answers.** Their acts are drawn alike, with compliance 0.970 in every window. The tacit norm's five vengeful elders answer 117 of 120 breaches; the custom's breaches go unanswered (Proposition 2, from the side where breaches occur).
- **Capture is enforcement, and holds only as long as enforcement lasts or the carrier is valued.** While the carrier is enforced, 283 attempts are refused: 22% in the first window and 3% in the last, as the memory fills with stag.
  - When enforcement ends at period 4001, conduct returns to hare within a window. The carrier stays and is marked a zombie.
  - When agents value the carrier at 2, conduct stays (0.989).
  - This is Proposition 4 at work. Hare is left by one mistake, stag only by three, unless the carrier is valued. The formalism's capture, which forces $r_1$ across its separatrix, corresponds here to a captured convention that is stochastically unstable. Without back-action it lasts only as long as the enforcement.
- **The interpreter decides what a change of the ground does to the carrier.** After the ground changes, a scribe anchored on its archive keeps the old carrier, conduct leaves it, and the carrier is marked a zombie. An attuned scribe rewrites it at period 3100, and the new carrier is followed (0.984 on its span).
- **Contestation arises from antagonistic coupling.** The attuned scribe writes what is done ($\gamma_{R \to M} > 0$). Agents who value defying the carrier at $-2$ leave what is written ($\gamma_{M \to R} < 0$).
  - The scribe wrote 30 carriers, alternating between the two acts.
  - Compliance with the carrier in force is about 0.03 from the start of each span, in its first fifth (0.026) and its last (0.028), over 29 spans.
  - The scribe acts at discrete moments, so the result is a stochastic sawtooth, not the limit cycle of the formalism's Theorem 6. That theorem's point stands: no gradient system produces such a cycle, and none of the nine runs without antagonistic coupling swung.

### 6.2 Manifestation at Constant Conduct

Agents are coupled to no carrier. Two scribes differ only in their threshold (0.95 against 0.8); both read 60 acts every 100 periods, and $\varepsilon = 0.3$.

- The 3,000 acts are identical in the two runs, actor by actor (Proposition 3).
- The loose scribe writes at period 100; the strict one only at period 3,000, the last.

The manifest register moved at a fixed relational state, by a difference in the interpreter alone.

*Caveat.* The formalism's Theorem 7 rotates one interpreter continuously toward the relational state. The experiment compares two fixed interpreters. It shows the conclusion, not the rotation.

### 6.3 Stochastic Stability

![Stochastic stability](../../../assets/gallery/norms-02-stochastic-stability.jpg)

## 7. The Realisation

The framework is written in three layers, each in its place in the order.

### 7.1 nomos: Norms in General

nomos holds the module `norms` (its decision 0021), which names no society. Its four headers:

- **`record.hpp`.** Features holding several values; events, constraints, implication, carriers, responses.
- **`levels.hpp`.** The profile of a constraint:
  - its counts, and compliance with Wilson's interval;
  - specificity by Newcombe's interval;
  - enforcement and pressure, answers, links to carriers;
  - the course over windows, and the marks.
- **`discovery.hpp`.** Constraints no carrier states, found by a holdout search:
  - conjunctions of at most two literals in the situation;
  - found on the first part of the record and confirmed on the rest by an intersection–union test: an exact binomial test of compliance above the level, and a one-sided test of lift;
  - adjusted by Holm over every candidate;
  - a candidate accounted for by a more general one dropped.

  The checks found 6 false confirmations in 200 null records at 0.05.
- **`formation.hpp`.** The model of §6:
  - a ground of games that may change;
  - a memory of acts, each marked if it was sanctioned;
  - carriers imposed, or proposed by scribes and adopted by vote;
  - agents of declared kinds: sample, error, belief in carriers $w$, worth of compliance $\lambda$, vengefulness;
  - scribes attuned or anchored;
  - enforcement that may be switched on and off;
  - keyed streams, and the exact chain with resistances.

44 checks (22 and 22). Each window of a profile carries its reading in the three registers of Definition 3.1, so that a constraint's course is its register word.

The model maps onto the formalism's operators as follows.

| Formalism | Model |
|---|---|
| upward operator $\Pi$, gain $\gamma_{R \to M}$ | a scribe's reading of the memory: attuned when it reads conduct alone, anchored when it weighs its archive; also discovery, which is $\Pi$ performed by an observer |
| downward operator $\Psi$, gain $\gamma_{M \to R}$ | $w$, which makes conduct predicted from the carrier, and $\lambda$, the carrier's worth as payoff |
| exogenous promotion $h_M$ | a carrier imposed |
| an ontological reconfiguration by a manifest artefact | enforcement, which moves a carrier into $O$ |
| the interpreter's state $z_\alpha$ | a scribe's archive and anchoring |
| a change in the relational drift | a change of the ground |

### 7.2 The Communities Domain: A Society Read as a Record

The domain's module `norms` composes nomos with the society's record of ADR 0207 and with thesmos's charters.

- **The record.** Each event of the society becomes an event of nomos's record. Its features are:
  - the group;
  - the act's kind;
  - the author's kind;
  - the author's positions just before the act, replayed from the chronicle: its own, and those of the party that answers for it where the author is an operative;
  - membership;
  - force;
  - the holding, object or type the act names;
  - the provider.

  Refused requests are kept as refused attempts, with their author's positions. An act's targets are the attendants it names or affects.
- **Carriers of a charter.** Each version of a charter is found by replaying its chronicle, and is identified by the SHA-256 of its statements' texts. It is in force from the event after the act that adopted it. Each version gives carriers:
  - a choice rule permitting a kind of act to some positions gives "where the group is $g$ and the kind $k$, the position is one of these";
  - a rule of the form "must never" gives the negated requirement;
  - a norm of access gives a carrier when its attribute is a position, a kind or any position. The carrier is grouped by aim and holding.

  The rest is listed as unread with its reason: duties called for by other acts, norms naming roles or parties, mixed attributes, prohibitions decided by specificity, and conditions.
- **Rules-in-form and rules-in-use.** Each carrier is profiled on the record cut to its span. Rules-in-use are discovered group by group. Each is given a standing against the carriers in force:
  - written as such;
  - inside a rule (a carrier allows more);
  - broader than a rule;
  - unwritten.
- **The events record.** It now also keeps the holding and the item an episode names, so that a refused consult carries what it tried to reach. These are fields of the reading only; no seal covers them.

17 checks.

At the edge, the API answers `communities.norms` from the sessions of a society's groups. The reply carries each version, the rules-in-form with their profiles and register words, the rules found in use with their standing, and what was not read (`api/tests/check_norms.py`, 11 checks).

On a square founded from the community form, the reading also found something no one designed: every reporter still holds the visitor's position, since admission adds "member" and does not take "visitor" away. No attempt breaks that regularity, and it is marked never broken: no norm is asserted (Proposition 2).

### 7.3 thesmos: Unchanged

thesmos is not changed. Its fold remains an enforcer: it takes its charters' carriers from $M$ into $O$. That is a design choice of the foundation, and §9 proposes to revisit it. It is not a fact about norms.

### 7.4 Beside klimax

The infrastructure's foundation klimax (ADR 0193, ADR 0194) already holds two related things.

- **`klimax::registers`** implements the formalism's ten results in its own continuous terms:
  - the vacuum trap and coformation;
  - the fold thresholds of crystallisation, dead letters, capture and zombies;
  - the Hopf cycle with its first Lyapunov coefficient;
  - kernel rotation and interpretive capture;
  - the sheaf frustration and procedural holonomy;
  - the recognition gate.

  Each is held to the paper's numbers.
- **`klimax::induce`** induces norms from *continuous* trajectories:
  - slow modes and restoring forces by Koopman fits;
  - maximum entropy, with its Fisher non-identifiability;
  - episodes of deviation and peer response given as intensities;
  - a verdict among regularity, exogenous constraint, living norm and coerced compliance.

The present framework is the discrete counterpart of both.

- **Data.** It reads records of acts with symbolic features, refused attempts and answers. That is the form a society's record and a thesmos chronicle take, and neither klimax module reads it.
- **Model.** Its model of formation is a population of agents, not a reduced ODE.
- **Results.** Propositions 1 and 2 are the record-level forms of what `induce` reports as the risk of observational equivalence and as the need for evidence from sanctions or perturbation.

The two meet in two places, neither built:

- a mean-field limit of the discrete model, which should recover `registers`' reductions;
- a reading of a thesmos record into `induce`'s continuous summaries.

## 8. A Commons, Worked

The check founds a commons on the domain's preset `commons.json`. Its parties:

- a steward (sam);
- two reviewers (rae and ivo);
- four contributors (ana, ben, cy and dee);
- a visitor (vic);
- an outsider holding no position (out).

It lives for 44 turns:

- **Throughout.** Reviewers acknowledge every turn, which the charter lets anyone do. Three contributors acknowledge once each, at turns 5, 12 and 30 (ana, ben and cy). At the next turn a reviewer files a claim against each of them.
- **Turns 1 to 20.** Contributors report and consult the shelf; the steward, who may report, never does. The visitor's reports are refused, and so are the outsider's consults on even turns.
- **Turns 21 to 24.** A bill, a JSON Patch letting visitors report, is proposed, voted on and adopted.
- **Turns 25 to 44.** The visitor reports every fourth turn.

What the reading finds:

- **The fold enforces every rule.** 44 constraints from the two versions are profiled, and no act done violates any of them (Corollary 1).
- **Who may report.** The first version's rule is "where the group is the commons and the kind report, the position is contributor or steward". It has 80 acts done, all complying, and the visitor's 20 attempts refused. It is marked enforced, pressed against conduct, and written and followed.
- **The bill's version.** Under the second version the visitor's reports are done, and nothing is refused. Read alone, its compliance cannot tell the visitor's change of conduct from the change of rule. Only the earlier refusals showed the visitor's disposition (Proposition 1).
- **The shelf.** The rule on consulting the shelf refuses the outsider's ten attempts and is marked enforced.
- **A rule-in-use inside a rule.** A rule no one declared is confirmed on the second half: reports are made by contributors. It stands inside the charter's rule, which also allows the steward. It is the steward's restraint, which the charter does not require.
  - It is also marked "captured", which misreads it: its refusals fell because the bill relaxed the rule, not because conduct came to comply (§5, Remark).
- **Acknowledgement by reviewers.** This is unwritten, and the charter lets anyone acknowledge. It is broken three times.
  - Read with no response declared, it is a custom.
  - With claims declared as the response to a breach, it is a tacit norm: each of the three breaches is answered by a claim against its maker, and no compliant act is.

  A norm formed within the charter's discretion, kept by peers, written nowhere.
- **Operatives.** An operative's act carries the positions of the party that answers for it.
- **A bare charter.** A charter read without its founding is read as it stands at the end, as one version, and the reading says so.

## 9. What Is Proposed, and What Is Open

The framework changes what the communities domain takes a norm to be. It changes nothing a group already does. The following would carry it further. Each needs the author's agreement, and the first changes an invariant of thesmos.

1. **Carriers that are not enforced.** A charter could declare some of its parts advisory: in $M$, read and cited, but not decided by the fold. Only then can a thesmos society have dead letters, zombies, crystallisation and contestation of its own written rules. As things stand, every written rule is in $O$ by construction.
2. **Answers as conduct.** A tacit norm shows only through answers to breaches. Claims are acts; other answers are not, such as a refusal to cooperate, a remark or a withdrawal of trust. They would be recorded in the behaviour journal (thesmos's decisions 0008 and 0010) under a declared response, so that they can be read. Answers that are not acts are where sanctions by withdrawal (nomos's open question) would enter.
3. **Rules-in-use put forward as bills.** An office could be shown the rules-in-use of its group with their profiles, and propose them by the group's own procedure. This would be bottom-up crystallisation through procedural justice, with discovery as the society's $\Pi$, and the profile as the bill's evidence.
4. **Scribes by models.** The formalism predicts that an interpreter conditioned mainly on manifest traces is captured: a language model, or a closed classifier (its §4.2 and Theorem 8). Koinonia could set scribes by Claude against scribes by rule, attuned and anchored, and read the regimes from the record.
5. **The continuous reductions and the discrete model.** klimax's `registers` holds the formalism's reduced dynamics (§7.4). What is missing is the bridge: a mean-field limit of the discrete model as the number of agents grows, in which the scribes' threshold and the agents' $w$ and $\lambda$ would become the formalism's gains, and the discrete regimes would fall where its thresholds say. Where the continuous and discrete views of norms should live is also open. klimax holds the continuous view, and nomos and this domain the view from records; the author may prefer them nearer one another.
6. **Procedural holonomy on the record.** The formalism's 2-cells compare alternative orderings of procedure (its Proposition 1), and `klimax::registers` computes their holonomy and the sheaf frustration on a complex given to it. The society's record of ADR 0207 is already a worldline complex whose faces carry spins. Handing it to `registers` would make the frustration computable on a real record. A spin could also carry whether an act was answered or refused.
7. **The marks.**
   - "Captured" should be read within one carrier's span for rules-in-use as well as rules-in-form (§8).
   - The marks are given here under declared thresholds, on one seed per regime. Their stability over thresholds and seeds is not measured.
   - Carriers with exceptions and open terms would be read through apodeixis's derivability under interpretation.
   - Several carriers that disagree in one situation are not handled.

## 10. References

- Aoki, M. (2001). *Toward a Comparative Institutional Analysis*. MIT Press.
- Axelrod, R. (1986). An evolutionary approach to norms. *American Political Science Review* 80(4), 1095–1111.
- Berger, R. L. (1982). Multiparameter hypothesis testing and acceptance sampling. *Technometrics* 24(4), 295–300.
- Bicchieri, C. (2006). *The Grammar of Society: The Nature and Dynamics of Social Norms*. Cambridge University Press.
- Crawford, S. E. S. and Ostrom, E. (1995). A grammar of institutions. *American Political Science Review* 89(3), 582–600.
- Grassmann, W. K., Taksar, M. I. and Heyman, D. P. (1985). Regenerative analysis and steady state distributions for Markov chains. *Operations Research* 33(5), 1107–1116.
- Hart, H. L. A. (1961). *The Concept of Law*. Clarendon Press.
- Hindriks, F. and Guala, F. (2015). Institutions, rules, and equilibria: a unified theory. *Journal of Institutional Economics* 11(3), 459–480.
- Holm, S. (1979). A simple sequentially rejective multiple test procedure. *Scandinavian Journal of Statistics* 6(2), 65–70.
- Huang, W. (2026). *A Three-Register Operator Formalism for Initial Manifesture Norm Formation*. Manuscript.
- Kandori, M., Mailath, G. J. and Rob, R. (1993). Learning, mutation, and long run equilibria in games. *Econometrica* 61(1), 29–56.
- Lessig, L. (1999). *Code and Other Laws of Cyberspace*. Basic Books.
- Lewis, D. (1969). *Convention: A Philosophical Study*. Harvard University Press.
- Newcombe, R. G. (1998). Interval estimation for the difference between independent proportions. *Statistics in Medicine* 17(8), 873–890.
- Ostrom, E. (2005). *Understanding Institutional Diversity*. Princeton University Press.
- Ullmann-Margalit, E. (1977). *The Emergence of Norms*. Clarendon Press.
- Wilson, E. B. (1927). Probable inference, the law of succession, and statistical inference. *Journal of the American Statistical Association* 22(158), 209–212.
- Young, H. P. (1993). The evolution of conventions. *Econometrica* 61(1), 57–84.

*Caveat.* The references were written from memory and have not yet been checked against the sources. Volume and page numbers in particular should be verified before the note is cited.
