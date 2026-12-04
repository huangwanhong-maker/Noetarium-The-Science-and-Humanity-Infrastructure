# Language in Place and Relation

*Status: draft (2026-12-05), proposed by [ADR 0215](../../../development/decisions/0215-language-in-place-and-relation.md) and awaiting the user's review.* The theory note of the linguistics domain: what a corpus of language in place and relation is, how its relations are read, what its access rules guarantee, what its models of dynamics identify, and what a declared language is. Every definition here is the code's (`domains/linguistics/*/include/linguistics/*/*.hpp`), and every proposition is either proved here or checked by the domain's programs, as each says. The experiment record `research/experiments/2026-12-05-language-in-place-and-relation/` holds the numbers.

## 1. Concepts Before Structure

### 1.1 What a Corpus Is For

A corpus of language is usually a body of texts kept for what can be counted in it. The corpus here is kept for something else as well: for what was said, signed and written by particular people at particular places and times, to whom, about what, and under what conditions it may be seen again. Three demands shaped it, all from the request that founded the domain.

- **Place and time.** An utterance is an event. It happened somewhere and somewhen, and its place may matter to what it means ("this art" means the work beside the speaker).
- **Relation.** An utterance can attest a relation. "I love this art." says that its speaker loves a work. The corpus must keep that relation without pretending to know more than the utterance says.
- **Generation.** A corpus may hold languages that nobody spoke before someone made them, and sentences drawn from their grammars. Such items are kept so that anyone can draw them again, and they are never mistaken for testimony.

### 1.2 Three Registers

The domain reads a corpus in the three registers of the Generative Relational framework, as the law domain's schema of facts (`domains/law/schema/facts.cat`) and thesmos's taxonomy of behaviour do. They are ordered from lowest to highest: manifest < relational < ontological.

- **Manifest.** Items (an utterance, a sign, a text, a conversation) and the materials that carry them (a recording, a photograph, a film, a transcription, an RDF document). These are what the corpus holds. Each material is held by its SHA-256.
- **Relational.** The relations items attest: who is said to stand toward whom or what, by whom, on what basis, at what grade, over what time. These are read, never stored as facts.
- **Ontological.** The persons, groups, languages, places and works the items speak of. These are referred to, never established. The corpus does not say that a statue exists; it says that the City's catalogue record, an item, describes it.

*Rationale.* A corpus that stored "Ana loves the statue" as a fact would have to choose whose word to take when Chen says she does not, and would lose the difference between Ana's saying it and a model's guessing it. Keeping the relational register apart from the ontological lets the corpus hold disagreement, testimony of different grades and later revision without rewriting anything.

### 1.3 Reading Instead of Storing

What a relation's state is at an instant is a function of the attestations, a layer of evidence and the instant. Change the layer (admit grade C, or the invented items, or count only one holder's word) and the reading changes, while the corpus does not. This is the domain's central design choice, and §3 makes it precise.

## 2. The Corpus

**Definition 2.1 (Corpus).** A corpus is a tuple $C = (\Sigma, E, I, A, M, P, K, \Lambda)$:

- $\Sigma$, a schema: a kategoria ontology of kinds (things, items, materials, in three registers), axes and relations typed by the kinds of their ends (`corpus::default_schema`);
- $E$, entities: each with a kind, values on the schema's axes, possibly a place $p \in S^2 \times \mathbb{R}_{\ge 0}$ (a position on WGS 84 with an uncertainty radius), possibly a time, identifiers;
- $I$, items: each with a kind, languages (entities of kind language), text, translations, interlinear glosses, producers with roles, addressees, a time $w(i)$, possibly a place $p(i)$, mentions, anchors into materials, an origin $o(i) \in \{\text{attested}, \text{elicited}, \text{transcribed}, \text{translated}, \text{generated}, \text{invented}\}$ and a protocol;
- $A$, attestations (Definition 2.2);
- $M$, materials: each with a SHA-256, a media type, a descriptor read from its bytes, rights and how it was made;
- $P$, protocols, and $K$, consents (§4);
- $\Lambda$, declared languages (§6).

Identifiers are unique across $E \cup I \cup A \cup M \cup P \cup K$. The faults of a corpus (an identifier used twice, a reference to nothing, a mention whose range does not spell its quote, an anchor its material cannot hold, a relation the schema does not type for its ends, a structural relation attested) are named by `corpus::faults`, and the schema's word on the corpus read as a kategoria record is added to them.

**Definition 2.2 (Attestation).** An attestation is $a = (r, s, o, c, h, b, i, \tau, g)$: item $i$ attests, from holder $h$'s stance and on basis $b \in \{\text{self-report}, \text{report}, \text{observation}, \text{inference}, \text{generated}\}$, that the relation $r$ between subject $s$ and object $o$ holds ($c = \text{holds}$), began ($\text{begins}$), ended ($\text{ends}$) or does not hold ($\text{denies}$) over the valid time $\tau = [\tau^-, \tau^+)$ (an instant when $\tau^- = \tau^+$), with grade $g \in \{A, B, C\}$. When no valid time is stated, $\tau$ is the item's time $w(i)$. Its key is $k(a) = (r, s, o)$. Call $c$ positive when $c \in \{\text{holds}, \text{begins}\}$ and negative otherwise.

The grades are the infrastructure's (ADR 0110): A, a structured source or a recording; B, a text with its passage; C, a model's or an annotator's proposal. The structural relations (`produced`, `in_language`, `holds_material`, `mentions`) are read from the items and refused as attestations.

*Remark 2.3 (Two times).* An item has the time it was said, $w(i)$; an attestation has the time it speaks of, $\tau$. "I loved it as a child", said in 2026, has $w(i)$ in 2026 and $\tau$ decades earlier. The corpus is bitemporal in the sense of temporal databases (Snodgrass 1999): $w$ is the transaction time of testimony, $\tau$ the valid time of what it attests.

## 3. Reading a Relation

### 3.1 The Reading

**Definition 3.1 (Layer).** A layer is $\lambda = (g_{\min}, \gamma, \iota, H, \mathcal{H})$: the lowest grade admitted, whether items generated from a grammar ($\gamma$) and invented items ($\iota$) are admitted, a horizon $H \in (0, \infty]$, and a set of holders (empty: all). The admitted attestations of key $k$ are
$$A_\lambda(k) = \{ a \in A : k(a) = k,\ g(a) \le g_{\min},\ o(i(a)) \ne \text{generated} \text{ unless } \gamma,\ o(i(a)) \ne \text{invented} \text{ unless } \iota,\ h(a) \in \mathcal{H} \text{ if } \mathcal{H} \neq \emptyset,\ \tau(a) \text{ known} \},$$
where $g \le g_{\min}$ orders A before B before C. The default layer admits grades A and B, neither generated nor invented items, every holder, and an infinite horizon.

**Definition 3.2 (Reading).** A valid time is read half-open, $\tau = [\tau^-, \tau^+)$, so that a period that ends where another begins does not meet it; an instant, $\tau^- = \tau^+$, covers only itself. For a key $k$, an instant $t$ and a layer $\lambda$, let $D(t) = \{ a \in A_\lambda(k) : \tau(a) \text{ covers } t \}$, with $D^+(t)$ and $D^-(t)$ its positive and negative members.

1. **Direct.** If $D(t) \ne \emptyset$: the state is *contested* when $D^+(t)$ and $D^-(t)$ are both non-empty; *holds* when only $D^+(t)$ is; *denied* when only $D^-(t)$ is and it contains a denial; *ended* otherwise.
2. **Inertia.** Otherwise every attestation begun by $t$ has ended at or before it. Let $\ell(t) = \max\{\tau^+(a) : a \in A_\lambda(k),\ \tau^-(a) \le t\}$, the moment the latest evidence stops speaking. If no attestation begins at or before $t$, the state is *none*. Else let $E$ be the attestations begun by $t$ whose valid time ends at $\ell(t)$, and, when some of them are instants at $\ell(t)$, only those (a period $[\tau^-, \ell)$ speaks until just before $\ell$, an instant at $\ell$ at $\ell$ itself, so the instant is the later evidence). Let $F$ and $G$ be the positive and negative members of $E$: the state is *contested* when both are non-empty; *holds* when only $F$ is and $t - \ell(t) \le H$; *none* when only $F$ is and $t - \ell(t) > H$; *denied* or *ended* as in 1 when only $G$ is.

The reading names the attestations that decide it (`for`, `against`) and, under inertia, the instant $\ell(t)$.

*Rationale.* The inertial clause is the commonsense law of inertia of the event calculus (Kowalski and Sergot 1986; Shanahan 1999): a relation once initiated persists until something terminates it. The horizon bounds that persistence, because testimony ages. Someone who said in 2023 that they loved a fountain has not thereby said that they love it in 2040. *None* is not *denied*: the corpus's silence is not evidence that a relation does not hold.

*Remark (Why the end, not the start).* A first version took $\ell(t)$ as the latest *start*. The template showed what that does. Ana says she loves the statue throughout 2026, and Chen reports that she did not from March to May. Read by the latest start, the reading after December 2026 was *denied*: Chen's report began last, though Ana's statement outlasted it by seven months. Evidence speaks until its valid time ends, so the latest evidence is the one that ends last. The domain's checks now include that case.

*Remark (Why half-open, and why the instant decides).* An independent reading of the code found that a closed reading of valid times made every relation that ends where its successor begins read as contested at the boundary: a holding through 2025 and an ending in 2026 met on the first of January. Periods of the calendar are half-open, and so is the reading now. The same reading found the inertial counterpart: a holding through a period and an ending stated at the instant the period closes both end at $\ell$, and were read as contested after it. The ending is the later evidence, and now decides.

*Remark 3.3 (A stated interval bounds evidence, not the relation).* An attestation that a relation holds over $[\tau^-, \tau^+)$ is direct evidence inside that interval. From $\tau^+$ on the relation still holds by inertia, within the horizon from $\ell = \tau^+$, unless later evidence decides otherwise. A person who says "I loved it all through 2026" has said nothing about 2027. The reading takes that silence as persistence within the horizon, not as an ending.

### 3.2 What the Reading Guarantees

**Proposition 3.4 (Causality in valid time).** The reading of $k$ at $t$ under $\lambda$ depends only on $\{a \in A_\lambda(k) : \tau^-(a) \le t\}$. In particular, adding an attestation whose valid time begins after $t$ never changes the reading at $t$.

*Proof.* The direct clause uses $a$ only if $\tau(a)$ covers $t$, which requires $\tau^-(a) \le t$. The inertial clause uses only attestations with $\tau^-(a) \le t$, through $\ell(t)$ and those ending at it. ∎

*Caveat.* The reading is causal in valid time, not in the time of testimony. A memory said in 2026 about 2010 changes the reading at 2010. This is intended: a corpus is a record of what has been said so far about every time. Reading "what the corpus said about $t$ as of $t'$" would restrict $A$ to items with $w(i) \le t'$ before reading; the domain leaves that to the caller.

**Proposition 3.5 (Piecewise constancy; spans exact).** Let $T_k = \{\tau^-(a), \tau^+(a), \tau^+(a) + H : a \in A_\lambda(k)\}$, with elements $t_1 < \dots < t_m$. The state is constant on each of $(-\infty, t_1)$, $(t_j, t_{j+1})$ and $(t_m, \infty)$. Hence the set of instants at which $k$ holds is a finite union of intervals (points included), and `corpus::spans`, which reads the state at each $t_j$ and at one interior point of each gap, computes it exactly.

*Proof.* Membership of $a$ in $D(t)$ changes only at $\tau^-(a)$ and $\tau^+(a)$, so $D(t)$ is constant on each gap (whether a breakpoint itself belongs to the interval before or after it is decided by reading the state there, as `spans` does). When $D(t) = \emptyset$ throughout a gap, the set of attestations begun by $t$ can change only at some $\tau^-(a)$, which is not inside a gap, so $\ell(t)$ is constant on it. The test $t - \ell \le H$ can change only at $\ell + H \in T_k$. Before $t_1$ no admitted attestation begins, so the state is none. Each clause of Definition 3.2 is a function of $D(t)$, $\ell(t)$ and that test, so the state is constant on each gap. ∎

**Proposition 3.6 (Defeasibility).** The reading is not monotone in the layer. There are corpora, keys, instants and layers $\lambda \sqsubseteq \lambda'$ ($\lambda'$ admitting everything $\lambda$ does, and more) with the state *holds* under $\lambda$ and *contested*, *denied* or *ended* under $\lambda'$.

*Proof.* Take one attestation that $k$ holds at grade A and one that it is denied at grade C, over the same valid time. At grade A only, the state holds; admitting grade C, it is contested. ∎

*Remark.* This is wanted. Testimony is defeasible evidence (Pollock 1987): further evidence may defeat a reading, and a reader chooses what to admit. The reading always says which attestations decide it, so a reading under a wider layer can be compared with one under a narrower layer.

**Definition 3.7 (Standing).** Under a rule $(n, g^\ast)$, default $(2, B)$, call an attestation *strong* when its grade is at least $g^\ast$ and its item is neither generated nor invented. The standing of $k$ over all time is:

- *contested* when two strong attestations of opposite sign have valid times that meet (share an instant, read half-open);
- otherwise *established* when strong positive attestations come from at least $n$ distinct items;
- *attested* when they come from one;
- *denied* when there are strong attestations and every one is negative;
- *proposed* when $k$ is attested only by attestations that are not strong;
- *none* otherwise.

**Proposition 3.8 (Made and proposed testimony never establishes).** If every attestation of $k$ is of grade C, or belongs to a generated or invented item, the standing of $k$ is at most *proposed*. In particular, nothing a language model proposes (grade C) and nothing drawn from a grammar establishes a relation, however often it is repeated.

*Proof.* No such attestation is strong, so the set of strong positive items is empty, no strong attestation denies, and contestation is impossible. The standing is therefore proposed, or none if there are no attestations at all. ∎

*Remark.* A state at an instant and a standing over all time answer different questions. Ana's love of the Flinders statue in the template is contested at 15 April 2026, when Chen's report that she did not love it then and Ana's own word for that year meet. Over all time its standing is decided by the strong attestations alone (here, the invented items are not strong, so it is proposed).

### 3.3 Mentions and Their Referents

**Definition 3.9 (Mention).** A mention is a range $[b, e)$ of an item's text, counted in code points, with the quote $q$ it must spell. It may be resolved to an entity on a basis (a name, the speaker, the addressee, deixis, pointing, an annotator), by someone, with a grade.

**Definition 3.10 (Place deixis).** For an item $i$ with a place $p(i) = (x_i, u_i)$, a kind $\kappa$ and a radius $R$, the referents proposed are the entities $e$ of kind $\kappa$ or beneath it with a place $(x_e, u_e)$ and *margin* $d(x_i, x_e) - u_i - u_e \le R$, ordered by $d$. Here $d$ is the great-circle distance on WGS 84's mean sphere. Each referent is proposed at grade C on the basis of deixis.

*Remark.* Deixis proposes and never confirms. "This art", said at a place within reach of three works, names a set, not a work. A person confirms the referent, or the item's own words do ("the statue of Flinders").

## 4. Access by Protocol and Consent

**Definition 4.1 (Reader, protocol, consent).**

- A reader is $\rho = (\text{roles}, \text{keeper}, \text{use})$.
- A protocol has:
  - an audience (public, members in roles, keepers);
  - an embargo;
  - the months in which what it covers may be seen;
  - a precision of place (exact, an H3 cell of a resolution, hidden);
  - whether what it covers may leave the corpus;
  - the notices it carries (Local Contexts' labels among them, as a community applies them; Anderson and Christen 2013).
- A consent is a person's, given for scopes (archive, research, public, map), possibly for some of their items, and possibly withdrawn at a time (Carroll et al. 2020).

**Definition 4.2 (View).** The view $V(C, \rho, t)$ of a corpus is built in four steps.

1. **What is withheld.** An entity, item or material is withheld when its protocol closes it to $\rho$ at $t$:
   - an audience $\rho$ is not in;
   - an embargo not yet over;
   - a month not in its season.

   Keepers pass all three.
2. **Consent.** An item one of whose producers is a person is withheld when no consent of that person, in force at $t$, covers $\rho$'s use and the item. Consent binds keepers too.
3. **Cascade.** An item whose producer is withheld is withheld. A material anchored by a withheld item is withheld. An attestation whose item, end or holder is withheld is withheld. A mention's referent that is withheld is cleared.
4. **Places.** A place shown is no more precise than the stricter of its protocol's precision and, for an item, its producers' consent to the map.

Every withholding is listed with its reason.

**Proposition 4.3 (Monotonicity in the reader).** Let $\rho \sqsubseteq \rho'$ hold when the two readers have the same use, the roles of $\rho$ are among those of $\rho'$, and $\rho'$ is a keeper whenever $\rho$ is. Then everything $V(C, \rho, t)$ shows, $V(C, \rho', t)$ shows, and every place is shown to both with the same precision.

*Proof.* Each closing rule of step 1 is a predicate on (protocol, reader, $t$) that can only become false as the reader grows:

- membership is $\text{roles}(\rho) \cap \text{roles}(p) \ne \emptyset$, monotone in the roles;
- keepership bypasses every rule.

Step 2 depends on the use and $t$, not on roles or keepership. Step 3 is a conjunction of conditions "this other thing is shown", each monotone by induction on the order of the steps: entities first, then items, materials and attestations. Step 4 does not depend on the reader at all. ∎

*Checked.* On 400 random corpora with random pairs of readers ordered as in the proposition (`check_protocols`).

*Remark.* The proposition is what makes a protocol safe to compose. A family member never sees less than the public, and a keeper never less than a family member. A rule that showed something to the public and hid it from a member would break it. No such rule is expressible.

## 5. The Dynamics of Relations

### 5.1 Relational Events

**Definition 5.1 (Events of a corpus).** For a set of relations and a layer, every admitted attestation that one of them holds or begins is a relational event $(t, s, o)$ at $t = \tau^-$. Senders are its subjects and receivers its objects (two modes). When every end is an agent and one mode is asked, senders and receivers are one set and self-loops are dropped. The risk set at every event is the product of the senders and receivers that appear in the record.

*Caveat.* The events are attestations, not the relations themselves. A model of them models what was said and recorded. A visit nobody wrote down is not in the record, and nothing fitted to the record knows about it.

**Definition 5.2 (Relational event model; Butts 2008).** Given the history $\mathcal{H}_t$ of events strictly before $t$, the dyad $(s, o)$ at risk has rate $\lambda(s, o, t) = \lambda_0(t) \exp(\beta^\top x(s, o, \mathcal{H}_t))$. The statistics are those of nomos's `relational` (its decision 0023):

- inertia, $\log(1 + n_{so})$;
- popularity, $\log(1 + n_{\cdot o})$;
- activity, $\log(1 + n_{s \cdot})$;
- recency, $1/k$ when $o$ is the $k$-th most recent receiver of $s$;
- reciprocity and transitivity in one mode, closure in two (the other senders who acted toward $o$ and share with $s$ a receiver other than $o$: four-cycles);
- declared covariates.

The domain declares one covariate, nearness, $x_{\text{near}}(s, o) = -\log(1 + d(s, o)/1\,\text{km})$, from the places of $s$ and $o$ (0 when either has none).

**Proposition 5.3 (What the order of events identifies).** Given that an event occurs at $t_k$, the probability that it is $(s_k, o_k)$ is
$$\frac{\exp(\beta^\top x(s_k, o_k, \mathcal{H}_{t_k}))}{\sum_{(s, o) \in R(t_k)} \exp(\beta^\top x(s, o, \mathcal{H}_{t_k}))},$$
a conditional logit with one choice situation per event (Cox 1975; McFadden 1974).

- (i) The baseline $\lambda_0$ cancels: the order of a record identifies $\beta$, and nothing of the rate's level.
- (ii) A statistic that is constant over $R(t_k)$ at every event is not identified.

*Proof.* The rate's ratio to the total rate at $t_k$ is the displayed expression: $\lambda_0(t_k)$ is common to numerator and denominator. A statistic constant within every risk set multiplies numerator and denominator by the same factor, whatever its coefficient, so the likelihood does not depend on that coefficient. ∎

### 5.2 Who Acts First

The dyadic model chooses a pair. Many processes that generate records choose otherwise: first who acts, then toward whom. A resident decides to go out, then which work to visit.

**Definition 5.4 (Sender-first process).** At each event, a sender $s$ is drawn with probability $\pi(s \mid \mathcal{H})$, then a receiver with probability $\exp(\beta^\top x_{so}) / Z_s(\beta)$, where $Z_s(\beta) = \sum_{o'} \exp(\beta^\top x_{so'})$.

**Definition 5.5 (Receiver-choice model).** The receiver-choice model has the conditional likelihood $\prod_k \exp(\beta^\top x_{s_k o_k}) / Z_{s_k}(\beta)$, whose choice set at event $k$ is $\{s_k\} \times O$. This is the second step of Stadtfeld and Block's dynamic network actor model (2017).

**Proposition 5.6 (Consistency and its failure).**

1. Under the dyadic process and under a sender-first process with any sender law $\pi$, the receiver-choice likelihood is the true conditional law of the receiver given the sender and the history. Its maximiser is therefore consistent for $\beta$ under both, by standard conditional-logit theory.
2. Under a sender-first process, the dyadic model's likelihood implies a sender law $\pi_\beta(s) = Z_s(\beta)/\sum_{s'} Z_{s'}(\beta)$. Its pseudo-true value $\beta^\ast$ solves $\mathbb{E}_{\text{data}}[x_{so}] = \mathbb{E}_{\beta^\ast}[x_{so}]$, which differs from $\beta$ unless $\pi = \pi_\beta$.
3. In particular, when $\pi$ is uniform and the senders whose receivers lie nearer on average are also those with larger $Z_s$, the dyadic model attenuates the coefficient of nearness.

*Proof.*

1. Under the dyadic process, $P(o \mid s, \mathcal{H}) = \exp(\beta^\top x_{so}) / \sum_{o'} \exp(\beta^\top x_{so'})$, because the pair's probability factors as the sender's marginal times this conditional. Under a sender-first process the same holds by construction. The conditional likelihood is correctly specified in both cases, and the usual argument for conditional maximum likelihood with predetermined statistics applies (Andersen 1970; Lancaster 2000).
2. The dyadic score at $\beta$ is $\sum_k (x_{s_k o_k} - \mathbb{E}_\beta[x])$, where $\mathbb{E}_\beta$ weights each sender by $\pi_\beta$. Its expectation under the data vanishes exactly at the pseudo-true value.
3. With $\pi$ uniform, the data weight senders equally, while the model at the true $\beta$ over-weights senders with large $Z_s$. When these have larger conditional means of nearness, $\mathbb{E}_\beta[x_{\text{near}}] > \mathbb{E}_{\text{data}}[x_{\text{near}}]$ at the true $\beta$, so the score is negative there and the pseudo-true value is smaller. ∎

*Remark.* The receiver-choice model gives up the information about $\beta$ that is carried by who acts. That information exists only if the dyadic process is true. So the choice between the two models is not a matter of fit: it is a claim about how the record was made. The experiment record measures the attenuation on the template's residents and works over 30 replications, where the experiment's §7 gives the numbers.

### 5.3 Lives and Places of Relations

**Definition 5.7 (Life).** Each maximal run of spans over which a relation holds or is contested (Proposition 3.5), with at least one span where it holds, is a life: a contest within a life does not end it, since testimony that disagrees about a spell is no evidence that the relation stopped. A life is *ended* when the run ends at or before the record's end; otherwise it is censored there. Lives are read by Kaplan and Meier's estimator (peira's `survival`), so a median life is reported only when the estimated survival falls to one half.

*Remark.* Under an infinite horizon, a relation that is never terminated holds for ever, and every life is censored. A horizon is the declaration that turns habits into lives. It is a modelling choice and is reported with every number that depends on it.

**Definition 5.8 (Where relations stand).** At an instant, each relation that holds is placed in the H3 cell, at a chosen resolution, of the item whose attestation decides it. Counts by cell are tested for spatial autocorrelation by Moran's I under $k$-nearest-neighbour weights, with a permutation test (tyche's `spatial`).

## 6. Declared Languages

**Definition 6.1 (Declared language).** A declared language $L = (\Phi, \Omega, \Theta, \mathcal{L}, \mathcal{A}, G)$ consists of:

- phonemes $\Phi$ with their features (an IPA table supplies the common symbols; a new symbol is declared with its own features);
- an orthography $\Omega$, read by longest match;
- syllable templates $\Theta$ over the classes C and V;
- a lexicon $\mathcal{L}$, words with their categories, glosses, meanings and etymologies;
- affixes $\mathcal{A}$ with Leipzig labels;
- a weighted context-free grammar $G$ over word categories.

Its canonical text is a fixed serialisation, and its digest is the SHA-256 of that text. A documenter's account of a living language and a maker's definition of a new one are both declared languages, and the same functions read both.

**Definition 6.2 (Parsing and drawing).**

- **Parsing.** A sentence is tokenised by the orthography and its words analysed by the lexicon and affixes. It is then parsed by Earley's algorithm on morphe's grammars, with the most probable tree chosen. A sentence that does not parse is answered with the furthest token reached and the categories that could have come next.
- **Drawing.** Sentences are drawn top-down from $G$, each production chosen in proportion to its weight from a calx stream keyed by the seed. A draw that exceeds the maximum depth is redrawn, and the attempt is counted.

**Proposition 6.3 (A generated item is fixed by its digest and seed).** The sentence drawn from $L$ with seed $\sigma$ is a function of $(\text{digest}(L), \sigma)$, up to a collision of SHA-256. An item that records both can be drawn again by anyone holding $L$. Conversely, if the grammar has changed since, the digest differs and the check refuses the item.

*Proof.* The sampler reads only $L$'s canonical text (equal digests imply equal texts, barring a collision) and the stream keyed by $\sigma$, which is deterministic. ∎

*Checked.* Every one of 300 drawn sentences parses back to its own tree. Every drawn item of the template is drawn again identically from its seed, and an item whose grammar or seed is altered is refused (`check_languages`, `check_corpus`, the experiment's §8).

**Definition 6.4 (Daughters and families).**

- **Daughters.** A daughter is derived by an ordered list of sound changes $x > y / \alpha\_\beta$, applied to every inherited word, each word keeping the rules that applied to it.
- **Families.** Two languages are compared on the concepts both lexicalise. The comparison uses the Levenshtein distance normalised by the longer word (LDN), averaged. LDND divides that average by the mean LDN between words of different concepts, which corrects for chance similarity of inventories (Wichmann et al. 2010). A family is joined by UPGMA.

*Checked.* A family of six languages derived by declared changes is recovered: its two branches come back by UPGMA, and its LDN distances agree with the number of changes between the languages by an exact Mantel test (`check_languages`).

## 7. The Languages of a Place and Their Shift

**Definition 7.1 (Landscape; Landry and Bourhis 1997; Backhaus 2007).** The items of chosen kinds within a region and an interval are counted by language. A sign in two languages counts once for each, so the languages' shares of signs may sum to more than one. Diversity is reported as Hill numbers of order 0, 1 and 2, observed and estimated at the sample's coverage (Chao and Jost 2012; tyche's `classes`).

Each language's share of signs is given with Wilson's interval and set against its share at home in a census. A language is *over-visible* when the census share lies below the interval and *under-visible* when it lies above. A sign whose record does not say its language (whether it names none or names `und`) counts as undetermined, no census language is set against it, and it is left out of the classes of diversity, since a language not said is no language; the count of such items is reported beside the Hill numbers. Two places are compared at the base coverage of iNEXT's convention, the lesser of the coverages each reaches at twice its size.

**Proposition 7.2 (Undetermined signs bound, they do not lower).** Let $N$ signs be selected, $n_\ell$ of them recorded as bearing $\ell$ and $n_?$ recorded with no language. The share of signs that bear $\ell$ is identified only up to the interval $[n_\ell/N, (n_\ell + n_?)/N]$. Take Wilson's lower bound at $n_\ell$ and his upper bound at $n_\ell + n_?$.

- The reading *over-visible* is warranted only when the census share lies below the first.
- The reading *under-visible* is warranted only when it lies above the second.
- The reading *within* is warranted only when $n_? = 0$ and the census share lies inside the ordinary interval.

In every other case the reading is *undetermined*.

*Proof.* Every assignment of languages to the undetermined signs yields a share in the stated interval, and every point of it is attained by some assignment (a sign may bear several languages, so the assignments for different languages are independent). A reading holds of the true share only if it holds at every point of the identified set (Manski 2003). ∎

*Remark.* Before this was written into the code, the domain read English and Mandarin as under-visible on the City's walls. None of the City's 93 transcribed inscriptions is recorded in either language, but that is because none is recorded in any language. The reading was a fact about the catalogue's silence presented as a fact about the walls. Under Proposition 7.2 every language is undetermined there (the experiment's §4).

**Definition 7.3 (Shift; Abrams and Strogatz 2003).** For the share $x$ of a language X against Y,
$$\dot{x} = c\,x(1 - x)\,[\,s\,x^{a-1} - (1 - s)(1 - x)^{a-1}\,].$$

**Proposition 7.4 (Fixed points).** The points $0$ and $1$ are fixed. For $a \ne 1$ there is a third, $x^\ast = r/(1 + r)$ with $r = ((1 - s)/s)^{1/(a-1)}$.

- For $a > 1$, both ends are stable and $x^\ast$ is unstable. Which language prevails depends on whether $x(0)$ lies below or above $x^\ast$, and $x^\ast$ rises as the status $s$ falls.
- For $a < 1$ the stabilities are reversed: $x^\ast$ is a stable coexistence.
- For $a = 1$ there is no interior point, and X prevails exactly when $s > 1/2$.

*Proof.* The bracket vanishes when $s x^{a-1} = (1 - s)(1 - x)^{a-1}$, that is $(x/(1-x))^{a-1} = (1-s)/s$, which gives $x^\ast$. Near $0$ with $a > 1$, $\dot{x} \approx -c(1 - s)x$, so $0$ is stable; the case of $1$ is symmetric, and between two stable points of a one-dimensional flow the interior point is unstable. Differentiating $x^\ast$ in $s$ gives the monotonicity. For $a < 1$ every sign is reversed. For $a = 1$ the bracket is $2s - 1$. ∎

**Proposition 7.5 (Paths do not turn).** Every path of $\dot{x} = f(x)$ with $f$ locally Lipschitz on $[0, 1]$ is monotone, with or without a declared turnover $\mu(x_{\text{in}} - x)$. Observed shares that rise and then fall (or fall and then rise) therefore lie on no path of the model, whatever its parameters.

*Proof.* Suppose $x(t_1) = x(t_2)$ with $t_1 < t_2$. By uniqueness of solutions, the path is periodic with period $t_2 - t_1$. A periodic solution of a scalar autonomous equation is constant, since $\dot{x}$ has one sign between consecutive zeros of $f$. Hence a non-constant path takes no value twice and is strictly monotone. ∎

*Remark.* Mandarin's share against English only, over the 51 SA2s about the corpus, was 0.0529 in 2011, 0.0983 in 2016 and 0.0757 in 2021 (the experiment's §5). No parameters fit these three numbers. The fit runs to the bound $s = 1$, and the domain now says that the shares turn. What turned them lies outside the model: arrivals and departures, among them perhaps students absent in a year of closed borders (an explanation the record does not test).

*Remark (Declared terms).* A declared turnover $\mu(x_{\text{in}} - x)$, like a declared $a$, is held fixed in every trial of the fit, and reported with the fitted parameters, so that the fixed points reported belong to the model fitted. An independent reading of the code found that the first version dropped it.

*Remark (Identification).* With $a$ fixed, a fit has three free quantities: $s$, $c$ and $x$ at the first census. Three censuses leave no degree of freedom with which to test the model, and the fit is marked *not identified*. Its parameters are a declared reading of the record, not an estimate. Freeing $a$ makes this worse. The domain reports the number of observations against the number of parameters with every fit.

## 8. Linked Data

**Definition 8.1.** A corpus is written as RDF on symploke.

- Its own vocabulary is written so that it can be read back exactly, isomorphic up to blank nodes.
- An attestation is written only as a reified statement (the attestation as a node with its subject, relation, object, holder, basis, grade and valid time). It is never written as the bare triple $(s, r, o)$, which would assert in RDF what the corpus only says was attested.
- W3C Web Annotation, PROV-O, Dublin Core, schema.org and OntoLex-Lemon are written beside it for other readers.
- A reader's view is exported only where every part of it may leave the corpus.

*Rationale.* An RDF reasoner that met the bare triple would treat it as true and draw conclusions from it. Reification keeps the relational register relational on the web too.

## 9. What Is Not Claimed

- A declared language is a model of a language. A documenter's lexicon of a living language is that documenter's account, with its sources.
- Nothing in the domain writes content of any Indigenous language. The protocols are designed to carry a community's own rules; they do not supply them.
- The relational event model fitted to a corpus models attestations, not relations, and models them under the declared process. Proposition 5.6 shows that the declaration matters.
- The census counts one language per person, the main one used at home. It does not count the languages people read, nor those of visitors. Over- and under-visibility are relative to that count alone.

## 10. References

Abrams, D. M. and Strogatz, S. H. (2003), Modelling the dynamics of language death, *Nature* 424, 900. Andersen, E. B. (1970), Asymptotic properties of conditional maximum-likelihood estimators, *Journal of the Royal Statistical Society B* 32, 283–301. Anderson, J. and Christen, K. (2013), "Chuck a copyright on it", *Museum Anthropology Review* 7, 105–126. Backhaus, P. (2007), *Linguistic Landscapes*, Multilingual Matters. Butts, C. T. (2008), A relational event framework for social action, *Sociological Methodology* 38, 155–200. Carroll, S. R. et al. (2020), The CARE Principles for Indigenous Data Governance, *Data Science Journal* 19, 43. Chao, A. and Jost, L. (2012), Coverage-based rarefaction and extrapolation, *Ecology* 93, 2533–2547. Comrie, B., Haspelmath, M. and Bickel, B. (2008), *The Leipzig Glossing Rules*. Cox, D. R. (1975), Partial likelihood, *Biometrika* 62, 269–276. Kowalski, R. and Sergot, M. (1986), A logic-based calculus of events, *New Generation Computing* 4, 67–95. Lancaster, T. (2000), The incidental parameter problem since 1948, *Journal of Econometrics* 95, 391–413. Landry, R. and Bourhis, R. Y. (1997), Linguistic landscape and ethnolinguistic vitality, *Journal of Language and Social Psychology* 16, 23–49. McFadden, D. (1974), Conditional logit analysis of qualitative choice behavior, in Zarembka (ed.), *Frontiers in Econometrics*, 105–142. Manski, C. F. (2003), *Partial Identification of Probability Distributions*, Springer. Pollock, J. L. (1987), Defeasible reasoning, *Cognitive Science* 11, 481–518. Shanahan, M. (1999), The event calculus explained, in *Artificial Intelligence Today*, LNCS 1600, 409–430. Snodgrass, R. T. (1999), *Developing Time-Oriented Database Applications in SQL*, Morgan Kaufmann. Stadtfeld, C. and Block, P. (2017), Interactions, actors, and time: dynamic network actor models for relational events, *Sociological Science* 4, 318–352. W3C (2012), *Media Fragments URI 1.0*; W3C (2017), *Web Annotation Data Model*. Wichmann, S. et al. (2010), Evaluating linguistic distance measures, *Physica A* 389, 3632–3639.
