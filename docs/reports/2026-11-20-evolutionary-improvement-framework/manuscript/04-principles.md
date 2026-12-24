# Design Principles Drawn from Natural Evolution {#sec:principles}

The design draws on natural evolution, and such borrowing is sound only when checked against what biology and ecology establish. This section states the principles retained, and Section~\ref{sec:amendments} records the amendments that their transfer requires.

## Constraint and Command {#sec:physics}

Organisms receive no score. They are, however, uniformly subject to the conservation of energy and to the irreversibility of events. Selection in nature operates without a fitness function precisely because resources are conserved: an organism whose intake of free energy falls short of its expenditure ceases, and one with a surplus can produce another [@lotka1922].

The relevant distinction is between a *constraint* and a *command*. A physics constrains every participant alike and favours none, whereas an evaluator commands by ranking. The design accordingly retains a physics, which it calls the *ground*, and assigns all evaluation to the participants.

*Remark.* The ground is a single program and is therefore central in its implementation. Its content, however, confers no preference that a participant could capture. The objection to centres applies to centres that choose.

## Realised Fitness {#sec:realised}

Evolution by natural selection requires variation, heredity and differential reproduction [@lewontin1970], and fitness enters as an outcome: the number of descendants that an individual leaves in the environment it encounters, other individuals included. The Price equation [@price1970] expresses the change in the mean of any trait $z$ over an interval as

\begin{equation}
\bar w\,\Delta\bar z \;=\; \operatorname{Cov}(w, z) \;+\; \operatorname{E}(w\,\Delta z),
\label{eq:price}
\end{equation}

where $w$ is the realised number of descendants. The first term represents selection and the second transmission. The equation is an identity over a record, evaluated after the fact.

A genetic algorithm inverts this relation by assigning $w$ from a function fixed in advance, and the function becomes an office that selection attempts to satisfy by any available means. In nature, fitness depends on the other individuals present, changes as they change [@vanvalen1973], and is defined only retrospectively.

## Reproductive Machinery within the Individual {#sec:machinery}

This principle is central to the design and admits a precise statement. Von Neumann's self-reproducing machine consists of a constructor $A$, a copier $B$, a controller $C$, and a description $\varphi(A+B+C)$ of all three [@vonneumann1966]. The description is used twice: interpreted, to construct the offspring, and copied uninterpreted, to supply the offspring with a description of its own. A change in the part of $\varphi$ that describes $B$ alters the copying of the next description, so that variation of the description is variation of the copier.

Tierra demonstrated the consequences. Each of its creatures is a program containing its own copying loop, and the system supplies memory, processor time and errors. Parasites appeared that had lost the loop and used those of their neighbours; immune hosts followed, and then creatures that appropriated the reproduction of the parasites [@ray1991]. These outcomes, unwritten by the experimenter, arose because reproduction was an organ open to variation. In living organisms the polymerases, the enzymes of repair, the rate of mutation, recombination, sex and the genetic code are all products of the genomes they copy, and all of them evolved.

The principle has direct consequences for design. Operators of variation, owned by the algorithm in classical evolutionary computation, become text in a genome, and each lineage carries its own. Heredity becomes an achievement: lineages that copy themselves with sufficient fidelity persist, and the resemblance of offspring to parents is left to selection. The safeguard against degradation is selection of the second order, since a lineage whose organ of reproduction degrades loses its line of descent. Eigen's error threshold quantifies this bound: a sequence of length $L$ copied with fidelity $q$ per unit retains what selection found only while $L \lesssim \ln s/(1-q)$, where $s$ is the advantage of the best type [@eigen1971]. One component remains outside the individual, namely the language model that reads a genome and the ground that runs it. This interpreter is the chemistry of the system and evolves independently of the lineages, as chemistry in biology lies beyond the reach of organisms.

## Power as a Transient Asymmetry {#sec:power}

Power in nature takes the form of temporary asymmetries that depend on history and on relations. Several mechanisms make this precise. The laws of physics apply to all organisms alike, and when rules commute with every renaming of the participants, every asymmetry is a fact about the state and its history (Proposition 7); in the language of physics, the law is symmetric and the state breaks the symmetry. A living structure persists only by expending energy on itself, and a stock whose upkeep is proportional to its size is bounded and decays (Proposition 9). Success attracts predation: in the sea, viruses infect the most abundant bacteria most heavily, a process thought to sustain bacterial diversity [@thingstad2000]. And power over another requires that the other be unable to leave, so that where departure is always possible the remaining influence is the attraction of compatibility with the many [@hirschman1970].

The design adds a *term*, the age at which every lineage ends. Senescence in biology evolved from within. A population of a few lineages, however, offers selection too little purchase to evolve it, and the term is therefore a parameter of the ground, to be studied.

## Flows of Energy and Cycles of Knowledge {#sec:flows}

An ecosystem is driven by movements of different shape. Energy passes through once and is dissipated, while matter cycles as decomposers return to the soil what the dead held. An ecosystem inherits through several channels at once, genetic, epigenetic, behavioural and symbolic [@jablonka2005], and through the environment built by earlier generations [@odlingsmee2003].

Inheritance passes through a *bottleneck*, and the bottleneck does work. A multicellular body begins again from a single cell, which exposes cheating cell lines in every generation [@grosberg2007]. A language transmitted along a chain of learners, each of whom sees part of it, becomes more regular and easier to learn [@kirby2008]. Transmission compresses, and what was merely accumulated is lost.

The design follows this arrangement. Energy flows from a source through the lineages to dissipation. Artefacts and knowledge cycle, remaining in a record that grows monotonically and is readable by every lineage. Offspring receive a bounded genome, testament and endowment. Memory, the reliance of others and contracts dissolve at the end of a life, so that each generation earns its own.

## Satisficing and Cyclic Advantage {#sec:notoptimisation}

Several bodies of work indicate that natural evolution, in general, satisfices. Varela, Thompson and Rosch read evolution as a process that discards the unviable and leaves a wide space of viable forms [@varela1991]. Much change is neutral, and many traits arose for one use and were co-opted for another. Where three types defeat one another cyclically, all persist when encounters are local [@kerr2002], and every finite game decomposes into a potential part, on which play ascends a function, and a harmonic part, on which it circulates [@candogan2011].

The cyclic case gives precise content to the observation that moral dilemmas resist computation. If advantage were always the difference of a function, evolution would ascend that function and every dilemma would have a computed answer. Proposition 1 states the condition for the existence of such a function: the flow of pairwise advantages must lack a cyclic part, and in general it has one.

The design accordingly keeps its constraints *proscriptive*, specifying what is impossible and leaving what is best to the participants, and keeps its values *plural*, with no aggregation in the ground.

## Cascades and Nested Cycles of Change {#sec:cascadesprinciple}

Ecology describes change that is episodic and structured. Holling describes ecosystems as passing through growth, conservation, release and reorganisation, with cycles at different scales joined by *revolt*, a small, fast collapse that spreads upward, and *remember*, a large, slow level that supplies the material from which the smaller level reorganises [@gunderson2002]. A structure late in conservation is efficient and brittle. In Bak and Sneppen's model the least fit species and its neighbours are replaced at each step, and the system organises itself into a state with cascades of every size [@baksneppen1993]. Coupling sets the regime: co-evolving systems coupled too loosely freeze, each on its own peak, and systems coupled too tightly lose what they find [@kauffman1991].

A body of software already possesses a coupling in its order of dependence. A change to something on which much rests disturbs everything above it, and the order of dependence is therefore the hierarchy of scales of the infrastructure, with the foundations as its slow, far-reaching level.

## Evolution within an Environment {#sec:inenvironment}

Populations evolve in environments, and this dependence has several facets. Each organism lives in the part of the world that its senses and acts make relevant to it, its *Umwelt* [@uexkull1934], and organisms select, alter and partly construct the conditions that then select them [@lewontin1983; @odlingsmee2003].

The dynamics of the environment are known to no organism. An organism responds to cues, features of its surroundings correlated with the conditions that bear on its survival, and it uses the information they carry at the cost of acquiring it [@dall2005]. Many cues are produced by other organisms, whose interests may differ from those of the receiver, and signals among them remain informative where their production is costly or their falsity is penalised [@maynardsmith2003]. What an organism holds of its world is therefore a reconstruction from phenomena, mediated in part by others. The warranty of Section~\ref{sec:claims} gives a claim among lineages the standing of a costly signal, and the evidential chain of Section~\ref{sec:chain} extends the same view to the records of the outside.

Rank is relative to the environment. The growth of a type depends on the state of the environment, and the order of types can reverse from one state to another (Figure~\ref{fig:signal}a); the so-called power of a population is a relation between the population and its conditions. Over a history of environments a type grows by the product of its growth factors [@lewontincohen1969], so that a type best on average can die out and a mixture of types can outgrow each of its members. Ignorance of the environment therefore permits evolution and makes diversity the sound response [@levins1968]. Where part of the environment can be sensed, the gain in long-run growth from a signal is at most the information that the signal carries about the state of the environment [@kelly1956; @donaldson2010].

Knowledge of the whole is dispersed. The knowledge on which a society acts exists distributed among its members [@hayek1945], and a system holds steady against only as much variety as it can itself distinguish [@ashby1956]. For a population, the relevant variety is that of its members' partial views taken together.

## Amendments to the Natural Analogy {#sec:amendments}

The principles above are retained subject to the following amendments, each a limit that the design must state.

1. Distributed power leaves room for harm. Nature abounds in parasitism, deception and waste, and evaluators with arbitrary tastes can drive the evaluated into runaway display. The design therefore retains proscriptions beyond the reach of every participant and makes false claims costly.
2. A changing memory constitutes variation, and adaptation requires more. Evaluators improve when they bear the consequences of their judgements, so every evaluation in the design places energy at risk.
3. Agents of one model share one origin. Agents that share a model share its blind spots [@kleinberg2021; @jiang2025hivemind], and agreement among them counts as one report. Independence comes from different origins: a mechanical check, another family of models, a person.
4. Natural evolution is profligate, almost every lineage having become extinct, whereas every act in a garden costs money. The design adopts nature's way of forming value, retains mechanical checks for establishing facts, and is tested first in simulation.
5. Small populations drift. With a dozen lineages, selection on genomes is weak and chance is strong, and most early adaptation will be carried by what lineages make and record, as culture carries most human adaptation.
6. The source domesticates. Whoever supplies the energy shapes what evolves, as farmers shaped their crops. This influence is permanent, and the design makes it explicit, plural and recorded.
7. Criticality cuts both ways. A critical system lacks a typical size of cascade, so rare collapses are large, and a boundary must contain them.
8. A goal supplied as a score acts as a judge. A development goal given to agents as a number to be raised becomes the fitness function that the design removed, now at the scale of the world. Goals therefore enter as records and as the demands of those who hold them.
9. Counts of publications measure attention, and attention compounds, the already cited being cited more [@merton1968]. A population that reads only what is popular herds. The defences are ecological: a crowded topic pays each lineage less, lineages differ in what they read, and seed funds work that no signal recommends.
10. Evidence has authors. A natural cue is produced by a world indifferent to its receiver or by an organism with interests of its own. A record of human society is produced by people and institutions with positions, vocabularies and mandates, and it concerns people. The parties who prepare the evidence of a garden shape what it can perceive, as the source shapes what evolves in it. The design therefore records the chain behind every record, admits several witnesses, and gives the parties whom a record concerns standing to amend and contest it.
11. Emergence carries no assurance of justice. A self-organising process reproduces exclusion and domination as readily as co-operation, and rights, sufficient provision and public justification are conditions that people supply [@huang2026humanist]. They enter the design as proscriptions of the ground, as terms on the use of records, and as the responsibility of the people at the membrane.
