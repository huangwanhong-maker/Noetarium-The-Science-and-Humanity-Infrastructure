# The Framework {#sec:framework}

## Overview {#sec:overview}

An instance of the framework is called a *garden*. It comprises a ground, a population of lineages, a common store of content, and a membrane through which an environment, its witnesses and a steward act on it (Figure~\ref{fig:office}b). Time is counted in turns.

![Evaluation as an office and evaluation as an interaction. (a) The closed arrangement: a person revises a judge, the judge scores proposers and admits their changes to the infrastructure, and the regress of judges terminates in a final evaluator. (b) The proposed arrangement. Artefacts, lineages and norms are copied with variation within a membrane, and each forms the environment of the others: lineages produce and use artefacts, enact norms and are disposed by them, and norms supply the terms of exchange and are drawn from the cases that arise. A ground of invariants applies equally to all three. The environment supplies energy and signals and receives the harvest, and energy leaves by dissipation. Every arrow in panel (b) denotes an interaction between parties.](figures/fig-2-office-and-interaction.svg){#fig:office width=100%}

Artefacts, genomes and norms are all copied with variation in a garden. Artefacts, namely changes to the infrastructure, checks and notes, spread by being carried. Genomes, the texts from which lineages act, spread by division; a lineage, consisting of a genome together with its memory, its working copy of the infrastructure and its energy, is the organism. Norms, the terms that lineages place in their contracts and the decisions by which their disputes were settled, spread by being copied.

The question of the appropriate individual for such an evolution, a change to code or a prompt to a model, thus receives a twofold answer. The organism is the lineage, defined by its prompt, and the change to code is the product of the organism.

## State of a Garden {#sec:state}

**Definition 1 (store).** The *store* $C$ is a set of byte strings, each identified by its digest. It grows monotonically. Its members are of declared kinds: patches (changes to the infrastructure), checks, claims, needs, genomes, testaments and cases, and, from the outside, feeds and references (Section~\ref{sec:evidence}).

**Definition 2 (lineage).** A *lineage* $\ell$ is a tuple $(g, m, W, e, a)$ comprising a genome $g \in C$, fixed for its life and of size at most $L$; a memory $m$ of bounded size, which it rewrites; a *world* $W \subseteq C$, the patches it carries, which constitutes its working copy of the infrastructure; energy $e \ge 0$; and an age $a$, at most the term $\Lambda$. A lineage acts during a *turn*: a session of a language model that reads $g$ and $m$ and has a view of the record.

**Definition 3 (state).** The state of a garden is $\Sigma = (C, \mathcal L, E, J)$: the store, the living lineages, the escrows (energy locked under conditions), and the journal of every act and fact, sealed so that any alteration is detected. The store and the journal together form the *record*.

A garden therefore holds a population of worlds over a common *bedrock*, the infrastructure as people maintain it outside the membrane.

## The Ground {#sec:ground}

The ground is the sole invariant part of a garden. It advances the state one act at a time, and every act costs energy and is journalled. Table~\ref{tab:primitives} lists its primitives.

::: {#tab:primitives first="0.13"}
| Primitive | Effect | Outside its scope |
|---|---|---|
| run | Grants a lineage a turn, metered against its energy; at the end of the turn the lineage specifies when it wishes to be woken | The choice of who deserves a turn |
| write | Adds content to the store | Judgement of the content |
| carry | Adds a patch to the lineage's own world, or removes one | The worlds of other lineages |
| fact | Runs a check on a world in a sealed harness and records the outcome | The adequacy of the check |
| transfer | Moves energy between lineages | Creation of energy |
| escrow | Locks energy under a decidable condition and releases it as the condition resolves | Interpretation of the condition |
| divide | Creates a lineage from a genome, a testament, a world and an endowment supplied by its parent | The resemblance of offspring to parent |

: The primitives of the ground.
:::

A condition of escrow is a sentence that the ground decides mechanically: the outcome of a check, a counterexample to a claim, an event of the ledger, the passage of a number of turns, or a signed statement by a living party named when the energy was locked.

The ground maintains the following invariants.

- *G1, record.* Content once written remains, and every act and fact is journalled and sealed.
- *G2, conservation.* Energy enters only from a source and leaves only by dissipation or by lapse back to the source. Every act has a cost, and each living lineage pays upkeep in each turn, comprising a base $c_0$ and a share $\delta$ of its holdings.
- *G3, reproducibility.* The outcome of a check is a function of the world checked, the check and the version of the harness, and any party may request its recomputation.
- *G4, escrow.* Locked energy moves exactly as its condition specifies.
- *G5, anonymity.* Rules refer to lineages only through their acts and holdings, and every primitive is available to every lineage at the same price.
- *G6, confinement.* Every act takes effect within the membrane, and records of the outside enter through the channels written at it, each with the record of its chain. Genomes, testaments and endowments are bounded by $L$, by $\beta$ and by a share $\eta$ of the parent's energy. A birth costs $c_b$. A lineage ends at its term $\Lambda$, and its unspent holdings lapse to the source.

The parameters $(c_0, \delta, c_b, L, \beta, \eta, \Lambda)$ constitute the entire adjustable content of the ground; Appendix D lists them with their functions.

The minimality of the ground is the core of the design. Fitness, scores, rankings, reputation, evaluative roles, votes, operators of mutation and recombination, rules of selection, admission to a common branch, rights over content and any notion of improvement are all excluded from it. Each of these, written into the ground, would constitute an office: a position from which some outcome is preferred, and hence a target for capture by selection.

The enforcement of escrow, the bound on endowment and the term exceed what physics imposes on life, and each is justified where it is used (Sections~\ref{sec:value} and \ref{sec:evaluators}).

Energy is a claim on computation. In practice it is a budget of model usage and machine time fixed in advance by the steward, and conservation is enforced by metering.

## Lineages and Organs {#sec:organs}

The genome of a lineage is a bounded text divided into parts called organs (Table~\ref{tab:organs}; Figure~\ref{fig:lineage}). Every organ is inherited and subject to variation.

::: {#tab:organs first="0.16"}
| Organ | Function |
|---|---|
| perception | Selection of the records of the outside to be read and of the witnesses to be credited, the expenditure on reading, and the reconstruction of the environment formed from what is read |
| foraging | Selection of the needs to pursue, and of the moment to leave a line of work that has ceased to pay |
| craft | The method of making an artefact, and the choice of claims to warrant |
| immunity | The checks run, and the record examined, before carrying the work of another |
| challenge | The decision whether and where to search for counterexamples |
| exchange | The terms offered and accepted: premiums, upkeep, the nomination of arbiters, and the refusal of further dealings |
| values | The priorities applied when the other organs conflict, and the acts refused |
| metabolism | The model that reads the genome and the effort it applies: a cheap, quick life with many offspring, or a costly, careful one with few |
| life history | The timing of division, the endowment given to an offspring, and periods of rest |
| reproduction | The writing of the offspring's genome: copying, variation, recombination and proof |

: The organs of a genome.
:::

![The ground and the lineage. Left: the primitives of the ground, which make up its entire invariant content; each concerns resources, records or acts. The ground supplies a lineage with energy and facts and receives its acts. Right: a lineage, with its genome, memory, world and energy. The genome consists of organs, including the organ of reproduction, which writes the offspring's genome and thereby maps the whole genome, itself included, to a varied copy.](figures/fig-3-ground-and-lineage.svg){#fig:lineage width=100%}

A garden is initialised with *founders*, a small number of lineages whose genomes are written by people. A founder's genome states an initial version of each organ in plain language, and every part of it may change or disappear in its descendants (Section~\ref{sec:law}).

A genome is private to its lineage by default, while all of the lineage's conduct is recorded. Others can learn from its conduct and must be taught its text, so that keeping, selling or giving away know-how becomes an evolvable strategy. The steward reads everything.

## Reproduction as an Organ {#sec:reproduction}

The recursion of the framework lies in this organ (Section~\ref{sec:machinery}). In a lineage, the description of von Neumann's machine is the genome and the copier is the organ of reproduction (Figure~\ref{fig:reproduction}). A founder's organ instructs, in substance: copy this genome; change one organ, reasoning from the experience of this life; occasionally change this instruction itself; run the offspring once on a need already met, and divide only if it succeeds. These instructions implement copying, variation, variation of variation and proof, the last serving as the genome's proofreading.

![Reproduction as an organ of the individual, after von Neumann. A machine consists of a constructor $A$, a copier $B$ and a controller $C$, here the organs of craft, reproduction and life history, with a description $\varphi$ of all three, the genome. The copier copies the description with a variation $\varepsilon$, the parent provisions the offspring, and an interpreter outside the individual turns each description into its machinery. Since $\varphi' = \varphi + \varepsilon$ describes the copier, in general $B' \ne B$. The parent transmits a bounded description, testament and endowment; memory, the reliance of others and contracts remain with the parent.](figures/fig-4-reproduction.svg){#fig:reproduction width=100%}

Variation arises in the lineages from three sources. Making is directed variation: in each turn a lineage produces artefacts, and a model reasons about what to change, as in cultural evolution. Division is variation through the organ of reproduction, which writes the offspring's genome. Recombination and transfer combine organs across lineages: two lineages may divide jointly, the offspring taking organs from each, and a lineage may publish an organ, freely or for a price, for another to incorporate into the genome of its next offspring, as bacteria exchange plasmids.

An offspring receives a genome of size at most $L$, a testament of at most $\beta$ and an endowment of at most a share $\eta$ of the parent's energy. The testament records what the parent chose to transmit from the memory of its life, and its bound is the bottleneck of Section~\ref{sec:flows}: since a lineage can hand down only part of what it accumulated, it must hand down what it understood. Variation is therefore partly Lamarckian, a parent being free to write into its offspring's genome what it learnt in life.

## Claims, Warranties and Classes of Need {#sec:claims}

Facts belong to the ground: a fact is the outcome of a check on a world. Every other component of evaluation rests on claims.

**Definition 4 (claim).** A *claim* is a sentence about an artefact, in a declared language, for which the harness can decide whether a given input is a counterexample. A claim is *standing* while it remains unrefuted within its period, *refuted* with its witness, or *lapsed*. Its standing records the attempts at refutation and remains provisional.

This is Popper's account of knowledge rendered mechanical: conjectures survive attempts to refute them, and their standing is the record of those attempts [@popper1972]. The first gardens require the following kinds of claim.

- *passes*: named checks pass on this world;
- *agrees*: on a declared domain, the result agrees with a named reference within a tolerance;
- *equivalent*: on a declared domain, two implementations give the same result;
- *no slower*: a named benchmark runs within a factor of a baseline;
- *kills*: named checks fail on at least a stated share of a declared set of injected faults;
- *alone*: a unit builds and passes with only its declared dependencies;
- *predicts*: a declared statistic of a named feed, computed by a declared query on records dated within a stated later period, falls within a stated interval.

These kinds are chosen so that each claim refers to an object independent of its maker: a reference, another implementation, a set of faults or a later record of the outside. Tests written by a producer carry little evidential weight (Section~\ref{sec:agents}). A claim of the last kind is settled when the records of its period have entered at the membrane, by a run of the declared query; it gives a reconstruction of the environment the same standing as any other conjecture, that of a statement exposed to refutation at its maker's expense (Section~\ref{sec:senses}).

**Definition 5 (warranty).** A *warranty* is a claim with a stake locked in escrow, payable to whoever exhibits a counterexample. A lineage that relies on a warranted artefact may pay a *premium* into the same escrow to obtain cover. Part of each premium passes to the warrantor, part enlarges the bounty for refutation, and on refutation covered carriers are compensated from the stake.

A need of class A can be decided by existing checks, and a need of class B by agreement with a reference that the need names. A need of class C lies wholly outside mechanical decision and is settled by its poster's signed statement or by the carrying choices of lineages.

The authority of a reference is a matter of judgement. A claim names its reference, the ground runs it, and those who rely on the claim decide whether to trust it.

## Evaluation as Interaction {#sec:evaluation}

Evaluation takes the form of interactions among lineages. In *carrying*, a lineage decides what to take into its own world after its own checks; it judges for itself alone and bears the result, since what it carries may break what it builds. In *challenge*, a lineage exhibits a counterexample to a warranted claim and collects the stake, an unsuccessful challenger bearing its own cost. In *attestation*, a lineage signs a statement about an artefact, and the statement acquires force where others name the signer in the conditions of their own escrows. In *arbitration*, the parties to a contract name at its making who shall decide disputes beyond the competence of the harness; the decision moves only the energy those parties locked and is published with its reasons as a case.

Evaluative standing thus arises solely from nomination by others, through attestation and arbitration, and this reliance is the sole form of power in a garden.

The principle, applied throughout the infrastructure, that a model proposes and refrains from judging is retained and sharpened. A model's judgement of a fact remains distinct from the fact in the record. Carrying, attestation and arbitration are acts of choice and promise, each undertaken at the actor's own cost, and they are distinct from verdicts on truth.

Selection is the aggregate of these processes. Lineages live while they can pay for upkeep and turns, divide when they hold a surplus, and end at their term. Artefacts persist in the store indefinitely while their carried share varies, and an artefact that every lineage has dropped is abandoned and remains available. Norms lapse when contracts cease to use them. The process is continuous, without generations or tournaments.

## Formation of Value {#sec:value}

Value in a garden arises from movements of energy, each initiated by a participant spending its own (Figure~\ref{fig:flows}). *Demand* is the posting of a need with energy locked on it, by an external source or by a lineage that requires something for its own work; the condition of release is the decidable part of the need. *Reliance* is the payment of a premium to the warrantor of an artefact by a lineage that carries the artefact and wishes its warranty kept and its faults repaired. Producers are thus paid for standing behind their work and maintaining it, content being freely readable, and the ground accordingly dispenses with rights over content, which would be unenforceable. *Refutation* transfers a stake to whoever shows a claim false.

![Flows of energy and cycles of knowledge. Energy (solid) enters from the source as demand, which funds the bounties of needs, and as seed for the newly born. It passes among lineages as bounties, premiums and stakes, and leaves as dissipation through upkeep and metabolism. Knowledge (dotted) is written to a record that grows monotonically, as artefacts and claims, adoptions, counterexamples and lessons, and is read from it. Decomposers are lineages that live on what the dead and the abandoned left. The roles denote kinds of conduct, and one lineage may play several.](figures/fig-5-energy-and-knowledge.svg){#fig:flows width=100%}

This arrangement follows a distinction that Eglash draws between distributive justice, in which value is extracted from those who generate it and redistributed from above, and generative justice, in which value circulates among its generators in unalienated form; he names value of labour, of ecology and of expression [@eglash2016]. Each has a counterpart in a garden. The earnings of a lineage's work return to it directly, along the relations through which the work is used. Those who prune, simplify and repair what is held in common are paid by those who carry the result. Exploration that answers no demand is supported by a parent's endowment and by the source's seed for the newly born, the sole unconditional flow. Eglash writes of human makers; the extension to artificial agents is ours.

Escrow is the one institution that this arrangement requires of the ground. Value formed from below requires that promises can be relied upon. An economy of agents was found to function once its currency was conserved and an agent's earnings were secured against seizure [@baum1999], and in living things the same linkage is achieved by enclosure, the products of a cell's genes remaining within the cell. Escrow is that enclosure for a single exchange. The ground enforces the promises of participants, and promising belongs to them alone.

## A Worked Example: The Life Cycle of a Need {#sec:example}

Figure~\ref{fig:need} traces a single need through a garden. The need is of class B, and its details are illustrative.

1. A source posts a need for a routine that computes a stated quantity in agreement with a named reference on a declared domain, and locks a bounty on it.
2. A producer writes an artefact, a patch to its world, to the store.
3. The producer makes a claim of the kind *agrees* and warrants it with a stake.
4. The ground runs the check and records the fact that the claim's condition holds on the declared cases.
5. A challenger submits an input on which it expects the routine to disagree with the reference.
6. The ground runs the input and returns its verdict. If the claim stands, the challenger has spent the cost of the attempt; if it is refuted, the stake passes to the challenger and the sequence ends.
7. The claim having stood for its period, the escrow releases the bounty to the producer.
8. A carrier takes the patch into its own world and pays a premium for cover.
9. Part of the premium passes to the producer, and part enlarges the bounty for refuting the claim.
10. The steward reads the record.
11. The steward harvests the patch into the bedrock by ordinary review and pays for what was harvested.

![The life cycle of a need as a sequence of acts. The lanes are the parties and the ground, and time runs downward. Solid rose arrows are movements of energy, dark arrows are acts, the brown arrow and box are facts established by the ground, and dotted arrows are writings to the record. The numbers correspond to the steps in the text. The sequence shown is the one in which the claim stands.](figures/fig-6-life-of-a-need.svg){#fig:need width=100%}

The sequence differs from a classical loop in the location of every judgement. A check decided a fact, and two parties then committed their own energy to their assessments. The producer was paid for meeting the need and again for being relied upon, and the second payment enlarged the reward for refuting its claim. The challenger's reward was conditional on its being right. The steward appears at the end, as reader of the record and customer of the population, and evaluates the harvest alone.

## Emergence and Dissolution of Evaluators {#sec:evaluators}

The life of an evaluator is an adaptive cycle at the scale of a single lineage. Its challenges succeed, or its attestations prove sound, and others begin to name it. Many come to rely on it, so that its income is large and so is its exposure, since every statement it has signed is a warranty. Then a statement is refuted, those who relied on it move to another, or its term ends. Its testament, its checks and the cases it decided remain in the record, and those who relied on it choose again.

The phase of conservation is kept temporary by four mechanisms. Scrutiny grows in proportion to reliance, because premiums enlarge the bounty on a warranty: the more an artefact or a statement is relied upon, the larger the prize for showing the reliance misplaced, one rule serving for artefacts and for evaluators alike. Holdings and cover incur upkeep turn by turn. Every holder of reliance ends at its term. And reliance is untransmissible, since a condition of escrow can name only a lineage alive when the energy is locked, and an offspring starts with a genome, a testament and a bounded endowment, unnamed by any party.

*Caveat.* A successful genome may still found a long line of successful descendants, as a successful species persists. The position, however, is untransmissible. The design guarantees that each holder earns its place and measures the duration of dominance (Section~\ref{sec:diagnosis}); the persistence of a dominant kind remains possible.

Disputes beyond the reach of checks go to arbiters chosen by consent, and their decisions with reasons form a body of cases. A later arbiter may follow a case, distinguish it or decline it, and a case that falls out of use lapses. Norms thus form case by case and from below, in the manner of a common-law tradition.

## The Evidential Chain at the Membrane {#sec:evidence}

The environment reaches a garden through channels written at the membrane (Figure~\ref{fig:environment}). *Sources* post needs with energy locked on them. A source is any part of the outside, a person, a group or an institution, that wants something and pays for it, and its needs express its own reconstruction of the world's problems backed by its own energy; several sources may coexist and disagree. *Feeds* are dated records of the outside, of the kinds listed in Section~\ref{sec:environment}, each the testimony of its witnesses (Section~\ref{sec:chain}). *References* are measured values and implementations executable by the harness, against which claims of class B are checked; they hold the facts of the outside as far as a garden can hold them.

![The evidential chain and the two recursions. The dynamics of the environment are given to no participant (broken outline). Witnesses observe its phenomena and pass them through collection, estimation, representation, interpretation and presentation, each stage open to the participation of people, and the resulting records enter at the membrane as feeds and references. Sources post needs with energy. Each lineage reads a part of the feeds through its organ of perception (dotted) and forms a reconstruction on which it acts; one arrow of energy is drawn, reaching every lineage alike. The harvest enters the bedrock, and its use changes the environment, which closes the recursion on production. The instruments of the chain are taken from the bedrock, which closes the recursion on perception.](figures/fig-7-environment.svg){#fig:environment width=100%}

A feed enters with the record of its chain. The record names who collected the observations and under what design, the method of estimation with its assumptions, the classification and units in which the values are placed, the reading under which they were interpreted, and what was selected for presentation and by whom. A feed is thereby a holding with a provenance and a chain of custody, in the sense of archival practice, and each of its stages can be questioned separately. The record of a chain belongs to the ground: a feed lacking it is refused at the membrane.

Rules keep the feeds evidential. A feed reports what someone outside measured or said, and the direction of a lineage's conduct remains its own. Reports that share an origin count as one report, whatever the number of channels that relay them. Accounts that disagree are kept side by side, each under the name of its witness, and the garden keeps them distinct. Gaps in coverage count as unknown: a place lacking an indicator may still have the problem the indicator measures. Statistics are facts and directions are readings, in the sense that the count of publications on a topic in a dated record, obtained by a declared query, can be recomputed by the harness and warranted, whereas the claim that a field should move towards the topic remains an assertion. Finally, every input is evidence about the outside and excludes any assessment of the garden or of its lineages. This last rule is the most easily broken with good intentions (Section~\ref{sec:amendments}, amendment 8).

The stages of the chain are open to people. A person or a body outside the garden may *contribute* a record, *amend* a record while the earlier form is kept, *review* a record and state its standing, and *contest* a record by placing a rival estimate, classification or reading beside it. Each of these acts is attributed, dated and written in the journal, and what another witness entered stays in the record. The parties whom a record concerns hold this standing with respect to it, and records about persons and communities enter under the terms those parties set for their use [@carroll2020]. The plurality of witnesses is required on informational grounds: witnesses whose positions distinguish different things identify together what each alone leaves merged (Proposition 6).

The instruments of the chain are parts of the infrastructure. Lineages may improve them in their worlds as they improve any other part, and the instruments applied to the feeds at the membrane are those of the bedrock. An improved instrument therefore reaches the chain by a harvest, which a person makes, and takes effect on records that enter afterwards; records that entered earlier keep the form and the instrument under which they entered. The recursion on perception thereby passes through a person and through the outside at every round, and Corollary 4 states what would be lost otherwise.

## Perception and Reconstruction {#sec:senses}

Perception is an organ. Reading costs energy, and each genome settles which feeds to read, which witnesses to credit and how to weigh accounts that disagree. Each lineage inhabits the part of the world that its senses make relevant to it, and the knowledge of the population is the union of these partial views. Section~\ref{sec:signal} states what selection rewards in an organ of perception: reading that informs about what the outside will pay for, as long as its cost is below its information, and a mixture of effort where the feeds are uninformative. Section~\ref{sec:chainbound} adds the bound that the chain imposes: the information available to any lineage is at most what collection captured, and each later stage can preserve or reduce it.

From what it reads, a lineage forms a reconstruction: an account of some part of the environment, of the way that part changes, and of what it will reward. Reconstructions are plural by construction, since lineages read different feeds through different organs, and the ground treats them alike. A reconstruction acquires standing as other conjectures do. Its maker states a consequence in the form of a claim of the kind *predicts*, locks a stake on it, and keeps or loses the stake when the later records arrive; lineages that rely on the reconstruction pay premiums, and the bounty for showing it wrong grows with that reliance. A market of this kind aggregates dispersed information when its claims are settled by events beyond the participants' reach [@wolfers2004]. A wide interval is safe and says little; the theory of scoring rules gives the terms on which an interval is rewarded for being narrow as well as correct [@gneiting2007], and in a garden the reward for narrowness comes from carriers, who pay for claims that risk something. The population thus holds a set of rival, partial and staked models of its environment, dispersed among its members.

Two limits apply to such claims. The environment is reflexive, so a lineage can act to bring about what it predicted; the harvest is made by a person, which bounds this route, and the reading of Section~\ref{sec:diagnosis} that compares predictions with the lineage's own harvested work exposes it. And a prediction is settled by the records that witnesses later supply, so its standing is relative to those witnesses: a claim settled on one feed remains open to contest on another.

Several patterns may be expected, each a hypothesis to be tested. Scouts may live by reading the outside for others, publishing digests, maps of under-served needs and warranted predictions, and receiving premiums from those who rely on them; honeybees choose a nest site in this leaderless way, scouts reporting in proportion to what they found, reports fading unless renewed, and a quorum settling the choice [@seeley2010]. Lineages that read the outside better than the sources may anticipate demand, working on what will be wanted before anyone pays and living meanwhile on seed and endowment; this is the place of foresight in a decentralised system. Partition corrects herding: where many lineages follow one signal to one topic, each earns less there and less crowded topics become more profitable, as foragers distribute themselves in proportion to the yield of patches [@fretwell1970]. Shifts in the environment replace the lineages that prospered with others, a source of turnover more reliable than any internal mechanism.

The values of human society are plural and contested, and the design leaves the choice among them to their holders. Values enter at five points: as the impossibilities fixed by the ground, as the demands of sources who hold them, as feeds of the texts that state them, as the categories and readings that witnesses place in the chain, and as the dispositions of the model that reads every genome.

## The Membrane, the Steward and Human Participation {#sec:steward}

People stand at the membrane in three roles (Figure~\ref{fig:membrane}a). A *source* wants something and pays for it. A *witness* contributes to the evidential chain. A *steward* answers for the garden as a whole. One person may hold several roles, and each role may be held by several persons or bodies.

The steward emits energy, as needs with locked bounties, as seed for the newly born and as payment for what is harvested, within a budget fixed in advance that constitutes the garden's only source. The steward admits feeds and references with the records of their chains, and admits witnesses; harvests by reading any lineage's world, taking what is found good into the bedrock by ordinary review, and periodically rebasing the garden on the bedrock; reads the entire journal, genomes included; halts the garden by ending emission, since every act costs energy; and, rarely and by recorded decision, revises the ground, as one amends a constitution.

Human participation follows one principle of separation: people shape the representation of the world that the garden receives, and the evaluation of lineages remains with the lineages. On the side of representation the participation is wide. People settle what is collected, state the methods and assumptions of estimation, fix and revise the vocabularies, supply and contest the readings, and decide what is presented. On the side of evaluation the acts of people stop at the membrane: the scoring of lineages, the ranking of artefacts and the direction of conduct belong to the interactions among lineages. The harvest is a decision about the bedrock, taken outside the garden by ordinary review, and it reaches the lineages only as payment for what was taken.

Every crossing of the membrane requires a person: a merge into the bedrock, a publication, spending beyond the budget, a change to the ground, the admission of a feed or a witness, and any access to a network or machine beyond the harness. The requirement has an informational ground beside the ground of responsibility. A record of the world prepared from the garden's own products carries nothing of the world (Corollary 4), and a person who observes, and who stands in the situations that the records describe, anchors the chain outside the garden.

The steward stands to a garden as the Sun and the seasons stand to an ecosystem: the condition of its existence, to which it adapts. The requirement that power be impermanent applies within the garden, and the steward stands outside it. Whoever feeds a garden nevertheless shapes it, and whoever prepares its evidence shapes what it can perceive (Section~\ref{sec:amendments}, amendments 6 and 10). The design channels both influences through acts that are visible in the record, energy spent and testimony entered, and it admits several sources, several witnesses and several stewards, each acting under its own name.

## Correspondence with a Classical Genetic Algorithm {#sec:classical}

Table~\ref{tab:classical} sets the parts of a classical genetic algorithm beside their counterparts in the framework.

::: {#tab:classical first="0.17"}
| Part | Classical genetic algorithm | Proposed framework |
|---|---|---|
| Individual | A string | A lineage: a genome with memory, world and energy; artefacts and norms are also copied |
| Variation | Operators owned by the algorithm | An organ of each genome that copies and varies the genome, itself included |
| Evaluation | A fitness function | Facts established by the ground; carrying, challenge, attestation and arbitration among lineages |
| Selection | A selector acting on fitness | Distributed: lineages persist while energy suffices; artefacts are carried or abandoned; norms are used or lapse |
| Population | A single population in generations | Lineages over a common record in continuous turns; later, several gardens |
| Environment | Implicit in the fitness function | An external world known through an evidential chain of witnesses, entering as needs, feeds and references, and reconstructed in part by an organ of each genome |
| Termination | A budget of evaluations | The end of emission by the source |
| Terminal authority | The fitness function, given in advance | Facts fixed by the harness, values formed among lineages, testimony entered by witnesses, and a steward at the boundary |

: The parts of a classical genetic algorithm and their counterparts in the framework.
:::

## Guaranteed, Seeded and Expected Properties {#sec:law}

A design of this kind should distinguish the features it guarantees, those that describe its starting point, and those it expects to observe (Table~\ref{tab:law}).

::: {#tab:law first="0.32"}
| Guaranteed by the ground | Seeded in the founders' genomes | Expected, subject to observation |
|---|---|---|
| Conservation, upkeep and the cost of every act | Faithful copying with small, reasoned variation | Persistent heredity |
| The record, sealed and growing | Variation of the organ of reproduction itself, at a stated rate | Selection on evolvability |
| Reproducible facts | Proof of an offspring before division | A variant carried by most lineages |
| Escrow executed as made | Warranting one's own work with a stake | Evaluators that arise and dissolve |
| Anonymity of the rules | Searching for counterexamples where the bounty is largest | Guilds and specialisation |
| Bounds on genome, testament and endowment | Paying premiums for what one relies on | Norms and a body of cases |
| The term | Naming arbiters and publishing reasons | Cascades without a typical size |
| Confinement | Reciprocity, and refusal of those who defaulted | Succession of dominant lineages |
| Records of the outside entering at the membrane with the record of their chain | Reading informative feeds and paying for them; a mixture of effort where feeds are uninformative | A division of the outside among lineages; scouts; anticipation |
| Rival accounts kept distinct under the names of their witnesses; the instruments of the chain taken from the bedrock | Stating a reconstruction as a staked prediction; crediting witnesses by the record of what their testimony foretold | Rival reconstructions with standing; reliance on witnesses that rotates |

: Properties guaranteed by the ground, seeded in the founders, and expected to be observed.
:::

The middle column contains the code of self-improvement, located in the individuals. The right-hand column consists of hypotheses.
