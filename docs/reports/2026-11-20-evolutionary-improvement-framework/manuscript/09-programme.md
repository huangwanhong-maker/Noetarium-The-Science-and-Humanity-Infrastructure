# Programme of Evaluation {#sec:programme}

## Stages {#sec:stages}

The framework is to be tested in stages of increasing scope, each contained in the next (Figure~\ref{fig:membrane}b). A stage is left once its questions are answered, and the results of any stage may end the work. The first stage, the *jar*, is a simulation with synthetic agents, a synthetic infrastructure with hidden faults and an order of dependence, a synthetic environment with a hidden state and signals of chosen accuracy, and the ground exactly as specified, and it runs at negligible cost. The second, the *terrarium*, places a handful of real lineages on a small part of the infrastructure, with needs of classes A and B, a small source and no arbitration, and rebases the bedrock at each harvest. The third, the *garden*, extends to several parts of the infrastructure, needs of class C, arbitration, lineages of more than one family of models, several sources, several witnesses and several kinds of feed. The fourth joins several gardens, with different parameters of the ground, by migration.

![The membrane, the steward and the stages. (a) A garden: lineages, each with genome, memory and world, over a common store and the ground, within a membrane. Sources supply demand and witnesses supply records; the steward harvests by review into the bedrock, from which the garden is rebased, and may halt the garden. An observatory reads the record for observation alone. The lineage drawn with a broken outline is newly born. (b) The stages, each contained in the next: a synthetic jar, a terrarium of a few lineages, a garden with several sources, and several gardens joined by migration.](figures/fig-15-membrane-and-stages.svg){#fig:membrane width=100%}

## The Jar: A Simulation Stage {#sec:jar}

The jar is the proposed starting point, for a reason beyond its cost: a design that claims to dispense with an evaluator must be shown to remain free of one.

In the jar the infrastructure is a set of units in an acyclic order of dependence, each with a hidden quality and hidden faults that checks of limited strength may reveal. An agent is a vector of strategy parameters: its expenditure on making, on checking before it carries, on challenging and on reading; the boldness of its warranties; and the timing of its division and the extent of its variation. The environment has a hidden state that changes at a chosen rate, a demand that follows that state, and feeds of chosen accuracy, some of them popular and uninformative. The feeds are produced by synthetic witnesses, each of which observes the hidden state through a map of chosen coarseness and error; some witnesses repeat others, and one feed is computed from the garden's own harvest. The ground is implemented exactly as specified in Section~\ref{sec:ground}, being the part of the framework that carries over unchanged to real agents.

The jar is designed to determine the parameters of the ground for which heredity persists; whether reliance concentrates and whether it dissolves; which cheating strategies invade, such as rings that circulate energy, empty warranties and floods of offspring; the branching ratio of cascades; and whether lineages learn to read informative feeds and to ignore uninformative ones, mix their effort when feeds are uninformative, herd, or anticipate demand. It also compares a garden fed by one witness with a garden fed by several witnesses of different positions, and follows the fate of lineages that rely on the feed derived from the garden's own harvest.

The same synthetic work is also given, as a control, to a classical evolutionary algorithm with a fixed judge, in two versions: a judge that measures the hidden quality faithfully, and a judge whose measure can be gamed. The jar is required to show where the ecology performs better and where it performs worse.

The jar has a definite scope. Synthetic agents act as their parameters dictate, so the honesty of language-model agents in warranting, their skill in challenging and their fidelity in reproduction lie beyond a simulation of strategies. The jar tests the ground and its economics; the terrarium tests the agents.

## Hypotheses {#sec:hypotheses}

Table~\ref{tab:hypotheses} states the expected outcomes, the conditions of refutation, and the first stage at which each hypothesis can be tested.

::: {#tab:hypotheses first="0.13" size="footnotesize"}
| Hypothesis | Expectation | Refutation | Stage |
|---|---|---|---|
| Heredity | Offspring resemble their parents in measured conduct, and the resemblance persists | Resemblance indistinguishable from chance after a stated number of generations | 2 |
| Rotation | The longest reign of any lineage remains below a stated share of the turns | A longest reign approaching that under reinforcement alone | 1 |
| Resistance to capture | Under a gameable measure, the fixed judge is captured while the ecology retains its yield | Capture of the ecology at the same rate | 1 |
| Matching | The rate of variation that gives the greatest yield rises with the environment's rate of change | Yield insensitive to the rate of variation, or monotone in it | 1 |
| Evolvability | The mean rate of variation moves towards the rate the environment requires, through the selection term of the Price equation | A selection term for the rate of variation indistinguishable from zero | 1 |
| Perception | Lineages come to read feeds in proportion to what the feeds reveal of later demand | Reading unrelated to information | 1 |
| Plural observation | A garden fed by witnesses of different positions follows changes that a garden fed by one witness of equal total accuracy misses | Equal tracking under one witness and under several | 1 |
| Closure | Lineages that rely on a feed derived from the garden's own harvest gain nothing from it and are displaced by lineages that read records originating outside | A persistent gain from the derived feed | 1 |
| Standing of reconstructions | Staked predictions of later records are calibrated, and reliance moves towards the lineages and witnesses whose predictions held | Calibration at the level of chance, or reliance unrelated to past standing | 2 |
| Cost | Where a check decides, the ecology costs more per accepted change than a fixed judge; where values are plural or the measure can be gamed, it yields more | A yield at most equal to that of the judge in every case | 1 |
| Cascades | Under the founders' parameters, the branching ratio remains below one | Cascades that continue indefinitely | 1 |
| Transfer | A genome selected in one garden retains most of its advantage in another | Loss of the advantage | 4 |

: Hypotheses of the programme, with their expectations, conditions of refutation and the first stage at which each can be tested (1 the jar, 2 the terrarium, 3 the garden, 4 several gardens).
:::

The hypothesis on cost deserves emphasis. Where a check decides a need, a fixed check is an adequate evaluator and an ecology around it is overhead, so the framework is expected to cost more there. Its cost is justified where value is plural or unknown and a single measure would be gamed. The control arm of the jar is designed to locate this boundary, and a finding that the boundary is absent would end the programme.

## Measures and Reporting {#sec:reporting}

Every stage reports the readings of Table~\ref{tab:readings}, each with its null model and rate of false alarm, together with cost, held-out transfer and negative results, all of which the literature on self-improving agents has shown to be necessary (Section~\ref{sec:agents}). Cost is the energy emitted, in the units in which it was purchased, per harvested change; reports of self-improving systems that omit cost resist comparison. Held-out transfer is the retention of advantage in another setting, in another garden for genomes and against references unseen by any lineage for artefacts. Negative results comprise the conditions under which heredity failed, reliance entrenched, cartels formed or cascades persisted, since a design of this kind is characterised largely by its failures. The acts of the steward belong to the record and are reported with the rest: the demands made, the feeds and witnesses admitted, the amendments and contests entered, and the harvests taken and refused.
