# Appendix A. Proofs {.unnumbered}

**Proposition 1.** The chain is irreducible, so $\pi$ exists, is unique and is positive. The current $J$ is antisymmetric, and stationarity is the condition $\sum_j J_{ij} = 0$ for each $i$.

(1) If detailed balance holds, $J = 0$, so $k_{ij}/k_{ji} = \pi_j/\pi_i$ and $a = d\varphi$ with $\varphi = \ln\pi$; the sum of an exact flow round a cycle telescopes to zero. Conversely, if $a$ sums to zero round every cycle, integrating $a$ along a spanning tree from a root defines $\varphi$, and the vanishing sums make $d\varphi$ agree with $a$ on the remaining edges. Then $p_i \propto e^{\varphi_i}$ satisfies $p_i k_{ij} = p_j k_{ji}$, so $p$ is stationary and reversible, and $p = \pi$ by uniqueness.

(2) Write $\ln\big(\pi_i k_{ij}/(\pi_j k_{ji})\big) = \ln\pi_i - \ln\pi_j + a_{ij}$. Since $\sum_{i,j} J_{ij}\ln\pi_i = \sum_i \ln\pi_i \sum_j J_{ij} = 0$, and likewise for $\ln\pi_j$ by antisymmetry, $\sigma = \tfrac12\sum_{i,j} J_{ij}\,a_{ij}$. For any function $\varphi$, $\tfrac12\sum_{i,j} J_{ij}(\varphi_j - \varphi_i) = -\sum_i \varphi_i \sum_j J_{ij} = 0$. Hence for any decomposition $a = d\varphi + r$, $\sigma = \tfrac12\sum_{i,j} J_{ij}\,r_{ij}$.

(3) Each term of the first expression for $\sigma$ has the form $(u - v)\ln(u/v) \ge 0$ with $u = \pi_i k_{ij}$ and $v = \pi_j k_{ji}$, and vanishes exactly when $u = v$. So $\sigma \ge 0$, with equality exactly when $J = 0$, which by (1) holds exactly when $a$ is exact. If $a$ is exact, the remainder of its orthogonal decomposition vanishes; conversely $r = 0$ makes $a$ exact. $\square$

**Proposition 2.** The size of type $i$ after $T$ turns is $N_0\,K^{-1}\prod_t w_i(t)$, with $w_i(t)$ the realised factors. The whole population is the sum of these and is at least its largest term. Taking logarithms and dividing by $T$ gives the result. $\square$

**Proposition 3.** Follow the mass that is of type $i_t$ in turn $t$ for every $t$. It starts as $N_0/K$. In turn $t$ it is multiplied by $w_{i_t}(t)$. Between turns $t$ and $t+1$ a share at least $1 - \mu$ of it remains if $i_{t+1} = i_t$, and a share $\mu/(K-1)$ of it becomes type $i_{t+1}$ otherwise. There are $T - 1$ such steps, of which $S$ are changes. Variation conserves the whole, so $N_T$ is at least the mass followed:
$$N_T \;\ge\; \frac{N_0}{K}\,\prod_{t=1}^{T} w_{i_t}(t)\;(1-\mu)^{T-1-S}\Big(\frac{\mu}{K-1}\Big)^{S}.$$
Taking logarithms and dividing by $T$ gives the result. $\square$

**Corollary 1.** The derivative of $S\ln\big((K-1)/\mu\big) + (T-1-S)\ln\big(1/(1-\mu)\big)$ with respect to $\mu$ is $-S/\mu + (T-1-S)/(1-\mu)$, which vanishes at $\mu = S/(T-1)$ and changes sign from negative to positive there. $\square$

**Corollary 2.** Write $\mu^{*} = S/(T-1)$, so that $1/(T-1) \le \mu^{*} \le 1$, and let $m^{*} = \max\big(1, \lceil \log_2(1/\mu^{*}) \rceil\big)$. Then $m^{*} \le M$ and $\mu^{*}/2 \le 2^{-m^{*}} \le \mu^{*}$. The part that varies at the rate $\mu' = 2^{-m^{*}}$ starts with $N_0/M$, and the parts exchange no members, so by the proof of Proposition 3
$$N_T \;\ge\; \frac{N_0}{MK}\,\prod_{t=1}^{T} w_{i_t}(t)\;(1-\mu')^{T-1-S}\Big(\frac{\mu'}{K-1}\Big)^{S}.$$
Since $\mu' \le \mu^{*}$, $(1-\mu')^{T-1-S} \ge (1-\mu^{*})^{T-1-S}$, and since $\mu' \ge \mu^{*}/2$, $(\mu')^{S} \ge (\mu^{*})^{S}\,2^{-S}$. Taking logarithms and dividing by $T$, the right-hand side becomes that of Equation~\ref{eq:tracking} at $\mu = \mu^{*}$, less $(S\ln 2 + \ln M)/T$. $\square$

**Proposition 4.** (1) $G(b) - G(p) = \sum_e p(e)\ln\big(b(e)/p(e)\big) \le 0$ by Gibbs's inequality. (2) Apply (1) for each value $y$ of the signal. The terms in $o$ cancel between the two optima, whose difference is
$$\sum_y p(y)\sum_e p(e \mid y)\ln p(e \mid y) \;-\; \sum_e p(e)\ln p(e) \;=\; H(E) - H(E \mid Y) \;=\; I(E; Y). \qquad\square$$

**Corollary 3.** The best rate attainable with the signal in turn $t$ exceeds the best rate attainable without it by $I(E_t; Y_t)$, and every strategy attains at most the best. Summing over turns gives the result. $\square$

**Proposition 5.** The first statement is Proposition 4 with the signal $Y_i$. For a Markov chain $A \to B \to C$, expanding $I(A; B, C)$ by the chain rule in both orders gives $I(A; B) + I(A; C \mid B) = I(A; C) + I(A; B \mid C)$. The Markov property makes $I(A; C \mid B) = 0$, so $I(A; C) = I(A; B) - I(A; B \mid C) \le I(A; B)$, with equality exactly when $I(A; B \mid C) = 0$, that is, when $A \to C \to B$ is also a Markov chain and $C$ is sufficient for $B$ with respect to $A$. Applying this to $E \to Z \to Y$ and to $E \to Y \to Y_i$ gives the first two inequalities, and $I(E; Z) = H(E) - H(E \mid Z) \le H(E)$ gives the third. $\square$

**Corollary 4.** Apply Proposition 4 conditionally on each value $g$ of $G$. The best rate attainable with $G$ and $Y$ exceeds the best rate attainable with $G$ alone by $H(E \mid G) - H(E \mid G, Y) = I(E; Y \mid G)$, which vanishes when $E$ and $Y$ are conditionally independent given $G$. $\square$

**Proposition 6.** (1) Two states yield the same records from every witness of $S$ exactly when each map $M_s$, $s \in S$, takes one value on both, that is, when they lie in one block of every partition into level sets and hence in one block of the common refinement $\Pi_S$. Adding $s'$ replaces $\Pi_S$ by its common refinement with the partition of $M_{s'}$, which equals $\Pi_S$ exactly when $M_{s'}$ is constant on each block. (2) A rule is a function of the records, and the records of $e_1$ and $e_2$ coincide, so the rule returns one response $a$ in both states. Since $A(e_1) \cap A(e_2) = \emptyset$, $a$ lies outside at least one of the two sets. For a rule that chooses at random, the law of the response is the same in both states, and the probabilities that it falls in $A(e_1)$ and in $A(e_2)$ sum to at most one, so one of them is at most one half. With $M_{s'}(e_1) \ne M_{s'}(e_2)$ the two states lie in different blocks of $\Pi_{S \cup \{s'\}}$, and a rule may return a response of $A(e_1)$ on one block and of $A(e_2)$ on the other. (3) This is the chain rule for mutual information; the second term is non-negative and vanishes exactly when $E$ and $Z_{s'}$ are conditionally independent given $Z_S$. $\square$

**Proposition 7.** Let $P$ be the kernel and $\nu_t$ the law at turn $t$, and suppose $P(\rho x, \rho A) = P(x, A)$ for every renaming $\rho$. If $\nu_t$ is invariant, then $\nu_{t+1}(\rho A) = \int P(x, \rho A)\,\nu_t(dx) = \int P(\rho^{-1}x, A)\,\nu_t(dx) = \int P(y, A)\,\nu_t(dy) = \nu_{t+1}(A)$. $\square$

**Proposition 8.** The absence of gain from splitting is the inequality $W(h_1 + h_2) \ge W(h_1) + W(h_2)$, and the absence of gain from pooling is the reverse inequality. Together they give Cauchy's equation, whose monotone solutions are linear. $\square$

**Proposition 9.** By induction on $t$, dropping $c_t$. With $u = c = 0$, $e_t = (1-\delta)^t e_0$. $\square$

# Appendix B. Specification of the Minimal Models {.unnumbered}

**The first model (Section~\ref{sec:e1}).** The environment $s_t \in \{0, 1\}$ changes state with probability $q$ in each turn, from a seeded generator. Two types have sizes $n_0, n_1$. In each turn, $n_i$ is multiplied by 2 if $i = s_t$ and by 0.4 otherwise; then $n_0 \leftarrow (1-\mu)n_0 + \mu n_1$ and $n_1 \leftarrow (1-\mu)n_1 + \mu n_0$, computed from the values after growth. The rate of growth is the mean over 400,000 turns of the logarithm of the factor by which $n_0 + n_1$ grows. The optimal rate of variation is found by golden-section search on the logarithm of $\mu$ between $10^{-6}$ and 0.5. A single sequence of the environment is used for all values of $\mu$ at a given $q$. The bound of Table~\ref{tab:growth} is the right-hand side of Equation~\ref{eq:tracking} with $K = 2$, for the sequence of types that matches the environment in every turn, with $S$ the number of changes of state that occurred.

**The second model (Section~\ref{sec:e2}).** There are 20 lineages with stocks $r_i$, all initially zero. In each turn:

1. one unit is added to the stock of lineage $i$, chosen with probability proportional to $(r_i + 1) f_i$, where $f_i = 1$ unless the shifting environment is enabled, in which case $f_i = 1$ for the half of the lineages favoured by the current state and 0.25 for the others, the state changing with probability 0.0005 in each turn;
2. with upkeep enabled, every stock is multiplied by $0.998$;
3. with scrutiny enabled, with probability 0.002 a lineage is chosen with probability proportional to its stock, and its stock is set to zero;
4. with a term enabled, the age of each lineage increases by one, and at age 8,000 the lineage is replaced by a successor with a new identity and an empty stock; initial ages are spread uniformly.

Runs last 60,000 turns, of which the first 10,000 are discarded. Each condition is run with 25 seeds. Both models are implemented in `experiments/models.mjs`, and `experiments/run.mjs` writes the results from which the figures and tables are made.

# Appendix C. Glossary and Notation {.unnumbered}

Table~\ref{tab:glossary} lists the terms of the framework with the natural counterparts from which they take their names and the limit of each correspondence. Table~\ref{tab:notation} gives the notation.

::: {#tab:glossary widths="0.14,x,0.2,x" size="footnotesize" long="true"}
| Term | Role in the framework | Natural counterpart | Limit of the correspondence |
|---|---|---|---|
| garden | An instance of the framework: ground, lineages, store and membrane | An ecosystem | Built, bounded and subject to halting |
| ground | The invariant program that advances the state | Physics | Written by a person and revisable from outside |
| energy | A metered, conserved claim on computation | Free energy | An accounting unit whose conservation is enforced by design |
| lineage | A genome with memory, world and energy | An organism | A single process, ending at an externally set term |
| genome | The bounded text from which a lineage acts | A genome | Read by an interpreter that the lineage cannot alter and that evolved apart from it |
| organ | A part of the genome that governs one kind of conduct | An organ, or a gene | A division into parts set by convention of the founders |
| world | The patches that a lineage carries | An extended phenotype; a niche | A set of files |
| testament | What a parent chooses to transmit to its offspring | Cultural transmission | Written deliberately |
| endowment | Energy given at division | Parental provision | Bounded by a rule |
| term | The age at which a lineage ends | Senescence | Imposed by the ground |
| carrying | Taking another's artefact into one's world | Adoption of a cultural variant | Recorded and reversible |
| warranty | A claim with a stake in escrow | A costly signal | Enforced by the ground |
| premium | Payment for cover on a warranty | Mutualistic exchange, loosely | Modelled on insurance |
| decomposer | A lineage that lives on abandoned artefacts | A decomposer | A kind of conduct, independent of lineage |
| scout | A lineage that reads the outside for others | A scout bee | A kind of conduct, independent of lineage |
| source | A party outside the garden that posts needs with energy | A patch of resource | A party with purposes |
| witness | A party outside the garden whose observation, estimation, classification or reading stands behind a record | A signaller; an organism whose conduct serves others as a cue | A named party, with standing to amend and contest |
| evidential chain | The transformations between the world and a record: collection, estimation, representation, interpretation and presentation | The path from a stimulus through receptors to a percept | The work of parties with positions, recorded stage by stage |
| reconstruction | The account of the environment that a lineage forms from what it reads | An *Umwelt*; an internal model | Stated as claims and exposed to refutation |
| membrane | The boundary of confinement | A cell membrane | Crossed only with a person's consent |
| steward | The person at the membrane | The Sun and the seasons; a gardener | A person with purposes |
| bedrock | The infrastructure as people maintain it | Soil | Changed only by review |
| feed | A dated record of the outside, entering with the record of its chain | A cue | Admitted by a person |
| harvest | What is taken from a garden into the bedrock | A harvest | Taken by review |

: Terms of the framework, their natural counterparts, and the limit of each correspondence.
:::

::: {#tab:notation first="0.2" long="true"}
| Symbol | Meaning |
|---|---|
| $t$, $T$ | A turn; a number of turns |
| $\varepsilon_t$, $y_t$, $d_t$, $h_t$ | The state of the environment; the record of it that reaches the garden; the demand; the harvest |
| $S$, $M_s$, $z_{s,t}$ | The set of witnesses; the observation map of witness $s$; what it observes (Section~\ref{sec:problem}) |
| $P_t$, $R_i$, $\rho_{i,t}$ | The map of representation, interpretation and presentation; the map of reconstruction of lineage $i$; its reconstruction |
| $C$, $\mathcal L$, $E$, $J$ | The store; the living lineages; the escrows; the journal (Section~\ref{sec:state}) |
| $g$, $m$, $W$, $e$, $a$ | The genome, memory, world, energy and age of a lineage |
| $c_0$, $\delta$, $c_b$ | The base of upkeep; its proportional share; the cost of a birth |
| $L$, $\beta$, $\eta$, $\Lambda$ | The bounds on genome, testament and endowment; the term |
| $k_{ij}$, $a_{ij}$, $\pi$, $J_{ij}$ | A rate of transition among types; an advantage; the stationary law; a stationary current (Section~\ref{sec:fitness}) |
| $\varphi$, $r$, $\sigma$ | A potential on types; the cyclic remainder; the rate of entropy production |
| $K$, $w_i(t)$, $N_t$ | The number of types; a growth factor; the size of the population |
| $\mu$, $q$, $S$ | The rate of variation; the environment's rate of change; a number of changes |
| $I(E; Y)$ | The mutual information of the state of the environment and a signal |
| $Z$, $Y$, $Y_i$, $G$ | What the witnesses collect; the record presented; the part a lineage reads; what the garden already holds (Section~\ref{sec:chainbound}) |
| $\Pi_S$, $A(e)$ | The partition of the states that the witnesses of $S$ distinguish; the responses viable in the state $e$ |
| $\varrho$ | The branching ratio of cascades of refutation |

: Notation.
:::

# Appendix D. Parameters of the Ground {.unnumbered}

Table~\ref{tab:parameters} lists the parameters of the ground (Section~\ref{sec:ground}) with their functions.

::: {#tab:parameters first="0.14" long="true"}
| Parameter | Definition | Function | Failure at the extremes |
|---|---|---|---|
| $c_0$ | Base upkeep, paid by every living lineage in each turn | Idle lineages end, and the population is bounded by the source | Too low, the garden fills with the idle; too high, only the quick survive |
| $\delta$ | Proportional upkeep, a share of holdings in each turn | Holdings are bounded and decay (Proposition 9) | Too low, entrenchment; too high, saving for an offspring or a long task becomes impossible |
| $c_b$ | The cost of a birth | Offspring carry a cost, and floods of offspring incur a loss | Too low, identities are manufactured; too high, division ceases to supply variation |
| $L$ | The bound on the genome | Heredity within the error threshold, and legibility | Too small, insufficient room for skill; too large, copying degrades it |
| $\beta$ | The bound on the testament | A bottleneck on what is transmitted | Too small, each generation starts afresh; too large, accumulation without compression |
| $\eta$ | The greatest share of a parent's energy given to an offspring | Position remains untransmissible through wealth | Too small, offspring fail to reach their first income; too large, dynasties |
| $\Lambda$ | The term | Every holder of reliance ends | Too short, long work remains incomplete; too long or infinite, entrenchment is checked by upkeep and scrutiny alone |

: The parameters of the ground. Their values are unknown, and charting the region in which a garden is viable is the first task of the jar.
:::

# Appendix E. Comparison with Existing Systems {.unnumbered}

Tables~\ref{tab:systems-a}, \ref{tab:systems-b} and \ref{tab:systems-c} compare the thirty-six systems discussed in Section~\ref{sec:background}. The entries state what each work's paper or abstract reports, as read in November 2026 by a search agent and reviewed for this paper; the source record describes the procedure. The narrow columns answer, with *yes*, *no* or *part*, whether the objective is fixed in advance (Obj.), whether the system is coupled to a changing environment outside it (Env.), and whether the machinery of improvement itself changes (Mach.). The notes accompanying each table explain the entries marked *part*.

::: {#tab:systems-a widths="0.15,0.17,x,c0.045,c0.045,c0.05,0.15" size="scriptsize" sep="4" long="true"}
| System | What evolves | Evaluation and selection | Obj. | Env. | Mach. | Diversity mechanism |
|---|---|---|---|---|---|---|
| AutoML-Zero [@real2020] | Learning algorithms as programs of basic operations | Accuracy on proxy tasks; evolution with ageing | yes | no | no | Ageing of the population |
| ELM [@lehman2022] | Programs | A simulator's fitness; niches | yes | no | part | Niches |
| FunSearch [@romera2024] | One function in a fixed skeleton | A user's evaluation function; sampling within islands | yes | no | no | Islands, the weakest reseeded |
| OPRO [@yang2024] | Solutions or instructions | Accuracy on a training set; the best kept in the prompt | yes | no | no | Several samples per step |
| Promptbreeder [@fernando2024] | Task prompts and mutation prompts | Fitness on a training set | yes | no | part | A population |
| EvoPrompt [@guo2024] | Prompts | Score on a development set; selection of a genetic algorithm | yes | no | no | A population |
| Eureka [@ma2024] | Reward functions | Outcome of training in fixed simulators | yes | no | no | Batches of samples |
| EoH, ReEvo, LLaMEA [@liu2024; @ye2024; @vanstein2024] | Heuristics as code, with thoughts or reflections | Performance on benchmark instances | yes | no | no | A population |
| AlphaEvolve [@novikov2025] | Programs, as edits to marked regions | A user's evaluation function returning measures; sampling from a database | yes | part | part | Niches and islands |
| OpenEvolve [@sharma2025] | Programs | A user's evaluator; niches | yes | no | no | Niches; islands with migration |
| ShinkaEvolve [@lange2025] | Programs | A user's evaluator; sampling of parents | yes | no | part | Rejection of near-duplicates |
| GEPA [@agrawal2026] | Prompts of a system of models | A task measure with textual feedback; a Pareto front by instance | yes | no | no | The front retains specialists |

: Evolution of programs, heuristics and prompts. Notes. ELM: its outputs train a further model. Promptbreeder: the mutation prompts evolve. AlphaEvolve: its results are deployed, though scored by fixed proxies, and it tuned a kernel used in training the model on which it runs. ShinkaEvolve: a bandit re-weights the proposing models.
:::

::: {#tab:systems-b widths="0.15,0.17,x,c0.045,c0.045,c0.05,0.15" size="scriptsize" sep="4" long="true"}
| System | What evolves | Evaluation and selection | Obj. | Env. | Mach. | Diversity mechanism |
|---|---|---|---|---|---|---|
| ERA [@aygun2025] | Scientific software for scorable tasks | A quality measure; tree search | yes | part | no | Exploration in the tree |
| AI co-scientist [@gottweis2025; @gottweis2026] | Research hypotheses | A tournament of debates between models; experts and experiments outside the loop | part | part | part | Clustering; removal of duplicates |
| The AI Scientist [@lu2024; @yamada2025; @lu2026] | Papers, from idea to text | An automated reviewer; tree search | part | no | no | A check of novelty |
| AIDE [@jiang2025aide] | Machine-learning solution scripts | A validation measure; tree search | yes | no | no | New drafts |
| Red Queen Gödel Machine [@iacob2026rqgm] | Agents and their evaluators | Learned evaluators that co-evolve; a fixed anchor at each epoch | no | no | yes | An adversarial term; change of objective |
| Digital Red Queen [@kumar2026] | Programs for Core War | Battles against every earlier program | part | no | no | A history of opponents |
| Voyager [@wang2023voyager] | A library of skills and a curriculum | Verification by the model itself | part | part | no | A curriculum towards novelty |
| OMNI-EPIC [@faldor2024] | Tasks as code, and agents | A model as judge of what is interesting | part | no | no | An archive of tasks |
| TerraLingua [@paolo2026] | Agents and their lasting artefacts | Unstated; resources and finite lives | no | no | part | Limits on resources |
| Project Sid [@altera2024] | Societies of up to a thousand agents | Benchmarks, for measurement only | no | part | no | Untreated |
| Virtual Agent Economies [@tomasev2025] | Markets of agents (a proposal) | Prices and auctions | part | part | no | Untreated |

: Research agents, co-evolving evaluators, and ecologies and economies of agents. Notes. ERA: real data, static benchmarks. AI co-scientist: a scientist sets the goal and gives feedback, and critiques are added to prompts. The AI Scientist: an area or template is given. Red Queen Gödel Machine: the environment is internal, consisting of adversaries made by the system. Digital Red Queen: fitness is relative, in a closed game, and behaviour still converges. Voyager: a simulated, partly observed world. OMNI-EPIC: an open set of tasks with a fixed judge; the environment is generated. TerraLingua: a closed simulated world in which norms and artefacts change. Project Sid: a simulated world with people. Virtual Agent Economies: designed goals in some cases, and a boundary permeable to the human economy is proposed.
:::

::: {#tab:systems-c widths="0.15,0.17,x,c0.045,c0.045,c0.05,0.15" size="scriptsize" sep="4" long="true"}
| System | What evolves | Evaluation and selection | Obj. | Env. | Mach. | Diversity mechanism |
|---|---|---|---|---|---|---|
| Gödel machine [@schmidhuber2003] | A whole solver, its proof searcher included | A proof that a rewrite raises utility | yes | no | yes | A single machine |
| STOP [@zelikman2024] | A scaffold that improves programs | A meta-utility over tasks | yes | no | yes | Untreated |
| ADAS [@hu2025adas] | Agents as code | Performance on benchmarks; an archive conditions the meta-agent | yes | no | no | An archive |
| Gödel Agent [@yin2025] | The running agent's own logic | Performance under a stated objective | yes | no | yes | Untreated |
| SICA [@robeyns2025] | A coding agent's codebase | Utility on benchmarks | yes | no | yes | An archive |
| Darwin Gödel Machine [@zhang2025dgm] | Coding agents, their self-modification included | A benchmark; sampling from an archive | yes | no | yes | An open-ended archive |
| Huxley–Gödel Machine [@wang2025hgm] | Coding agents | Benchmark scores aggregated over an agent's descendants | yes | no | yes | Estimates by clade |
| Hyperagents [@zhang2026hyperagents] | A task agent and a meta-agent in one program | Benchmarks; an archive | yes | no | yes | An archive |
| Group-Evolving Agents [@weng2026] | A group of agents | Benchmarks | yes | no | yes | Experience shared across branches |
| ELITE [@ren2026elite] | A coding agent | Deterministic checks of validity in place of task outcomes; integration by a model | part | no | yes | Several edits explored, then integrated |
| EvolveNet [@nie2026] | A shared harness | Clients' workloads; aggregation by a server | yes | part | yes | Composition in place of a single specialist |
| Self-Improvement Memory [@yu2026] | A harness and the optimiser's memory | Benchmark tests and frozen verifiers | part | part | yes | Untreated |
| Dream-RSI [@zheng2026] | Policies of exploration of discovery agents | Fixed task evaluators; simulators built from history | yes | no | yes | A growing pool of simulators |

: Self-referential agents. Notes. Gödel machine: the environment enters formally, within the utility. STOP: the scaffold changes while the model is fixed. ELITE: task scores are replaced by validity checks within a fixed domain. EvolveNet: the objective is fixed for each client, and workloads differ among clients. Self-Improvement Memory: benchmarks and models are changed by stages on a schedule set by the experimenters.
:::

Each system compared fixes its objective, closes its environment or fixes its machinery of improvement. The proposed framework is designed to leave all three open, to distribute evaluation over its population, and to make explicit the evidential chain through which its environment is known.
