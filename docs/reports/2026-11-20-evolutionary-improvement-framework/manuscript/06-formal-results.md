# Formal Results {#sec:results}

This section states the formal results, which are proved in Appendix A. A *type* denotes any entity that can be compared and can spread: a variant of an artefact, a way of working, a genome. The results draw on mathematics established in other settings, each cited with its source; the contribution lies in their reading for populations of agents and in their implications for design.

## Equilibrium and the Existence of a Fitness Function {#sec:fitness}

Let $V$ be a finite set of types, and suppose that the type in use, by one lineage or by the population as a whole, moves among them as a continuous-time Markov chain with rates $k_{ij} > 0$ on the edges of a connected graph. The *advantage* of $j$ over $i$ is $a_{ij} = \ln(k_{ij}/k_{ji})$. Let $\pi$ denote the stationary law and $J_{ij} = \pi_i k_{ij} - \pi_j k_{ji}$ the stationary current.

**Proposition 1 (a fitness function is an equilibrium).**

1. A function $\varphi$ on types with $a_{ij} = \varphi_j - \varphi_i$ on every edge exists if and only if the sum of $a$ round every cycle vanishes, and if and only if the chain satisfies detailed balance. In that case $\pi_i \propto e^{\varphi_i}$ and every current vanishes.
2. In general write $a = d\varphi + r$, where $(d\varphi)_{ij} = \varphi_j - \varphi_i$ and $r$ is the remainder. The stationary rate of entropy production is

\begin{equation}
\sigma \;=\; \tfrac12 \sum_{i,j} J_{ij}\,\ln\frac{\pi_i k_{ij}}{\pi_j k_{ji}} \;=\; \tfrac12 \sum_{i,j} J_{ij}\, r_{ij} \;\ge\; 0 .
\label{eq:entropy}
\end{equation}

3. $\sigma = 0$ if and only if $r = 0$.

The first part is Kolmogorov's criterion [@kolmogorov1936]. The second is Schnakenberg's decomposition of entropy production into cycles, whose affinities are the sums of $a$ round them [@schnakenberg1976]; currents of this kind characterise a steady state away from equilibrium [@zia2007]. The decomposition of $a$ into a gradient and a remainder is that used to rank items from pairwise comparisons [@jiang2011] and to evaluate agents [@balduzzi2018], and for games it separates a potential part from a harmonic part [@candogan2011]. Figure~\ref{fig:decomposition} gives an example.

![A flow of pairwise advantages as a gradient part and a cyclic part. Left: a flow $a$ on four types, in which an arrow from $i$ to $j$ with value $v$ states that $j$ has advantage $v$ over $i$. Middle: its gradient part $d\varphi$, with the potential $\varphi$ written in each node. Right: its remainder $r$, which circulates round the cycle of types 1, 2 and 3. The squared norms add, $14 = 11 + 3$. A fitness function exists exactly when the remainder vanishes.](figures/fig-8-decomposition.svg){#fig:decomposition width=100%}

*Interpretation.* A fitness function, that is, a ranking of types that determines which displaces which independently of context, exists exactly when the dynamics among types is an equilibrium in the thermodynamic sense: reversible, free of currents and producing zero entropy. The long-run distribution is then a Boltzmann law over types, concentrated on the best under strong selection. This is the case in which evolution under a fixed fitness function has been written as equilibrium statistical mechanics [@sella2005]. It is also the precise form of a history that has ended, since the stationary state is invariant under the reversal of time.

Where the advantages have a cyclic part, as when three types defeat one another in a ring [@kerr2002], a fitness function fails to exist and the stationary state carries a current. For a ring of three types with rates $e^{c/2}$ in one direction and $e^{-c/2}$ in the other, the stationary law is uniform, each edge carries the current $(e^{c/2} - e^{-c/2})/3$, and $\sigma = 2c\,\sinh(c/2)$, which vanishes only at $c = 0$. Cyclic competition has been analysed in these terms for populations [@andrae2010].

The proposition connects with the rest of the paper in two ways. The same theorem appears in economics, where a price system exists exactly when every loop of exchanges yields zero gain; a fitness function is a price system for types. And a steady state with $\sigma > 0$ requires a throughput to sustain it. A garden supplies one in the flow of energy from source to dissipation, together with a source of cyclic advantage in the pursuit of makers by challengers.

## Selection under Ignorance of the Environment {#sec:mixture}

Let there be $K$ types, present initially in equal shares, and let type $i$ be multiplied in turn $t$ by a factor $w_i(t) > 0$. The factors may form any sequence and may depend on the state of an unobserved environment and on the composition of the population itself.

**Proposition 2 (selection matches the best type in hindsight).** If $N_t$ denotes the size of the whole population, then for every $T$

\begin{equation}
\frac1T \ln\frac{N_T}{N_0} \;\ge\; \max_i \frac1T \sum_{t=1}^{T} \ln w_i(t) \;-\; \frac{\ln K}{T}.
\label{eq:mixture}
\end{equation}

*Interpretation.* A population under selection grows, without knowledge of the environment on the part of any member, as fast as its best member in hindsight, less a term that vanishes with time and grows only as the logarithm of the number of types kept alive. This is the bound of the weighted mixture of experts [@littlestone1994; @freund1997] and of the universal portfolio [@cover1991], read for a population; the identity of selection with such updating is established [@shalizi2009; @chastain2014]. The proposition makes precise the observation that natural evolution proceeds independently of what individuals know of their environment, and it shows the cost of diversity to be small.

*Caveat.* Where the environment responds to the population, the bound concerns the realised history. It is silent on the counterfactual population of a single type, which would have induced a different environment.

The bound compares the population with a single type. In a changing environment the best single type changes, and tracking it requires variation.

## Variation as the Condition of Tracking {#sec:tracking}

Suppose that after growth in each turn a share $\mu$ of every type becomes other types, spread equally over the $K - 1$ others.

**Proposition 3 (the price of tracking).** For every sequence of types $i_1, \dots, i_T$ that changes $S$ times,

\begin{equation}
\frac1T \ln\frac{N_T}{N_0} \;\ge\; \frac1T \sum_{t=1}^{T} \ln w_{i_t}(t) \;-\; \frac{1}{T}\Big[\ln K + S\,\ln\frac{K-1}{\mu} + (T - 1 - S)\,\ln\frac{1}{1-\mu}\Big].
\label{eq:tracking}
\end{equation}

**Corollary 1 (the matching of rates).** The bracket in Equation~\ref{eq:tracking} is least at $\mu = S/(T-1)$: the optimal rate of variation equals the rate at which the best type changes.

*Interpretation.* The population can follow a best type that changes, at a price consisting of a term for each change and a term for each turn. Insufficient variation makes each change costly, by $\ln(1/\mu)$; excessive variation makes every turn costly, by about $\mu$. The optimal rate is the environment's own rate of change. The same was found for populations that switch among types at random, whose optimal rates of switching mimic the statistics of the environment's changes [@kussell2005]. The bound is of the kind obtained for the fixed-share method of tracking the best expert [@herbster1998], with variation in the role of sharing.

The bound has consequences for design through an asymmetry and a discontinuity. The cost of insufficient variation grows only with the logarithm of its smallness, whereas the cost of excess grows in proportion, so that a little variation goes far. At $\mu = 0$ the cost of a single change is unbounded: a population lacking variation loses the ability to follow, and Proposition 2 is the most it can attain. This is the lock-in of the relation stated as a theorem. It also locates the requirement for disturbance in environmental change; in a stationary world, equilibrium would be the appropriate state.

The optimal rate depends on $S$, which is unknown, and the next result shows that selection can find it.

**Corollary 2 (the rate of variation can itself be selected).** Let $T \ge 3$ and $M = \lceil \log_2 (T-1) \rceil$. Let the population consist initially of $M$ equal parts, the $m$-th varying at the rate $2^{-m}$ and passing that rate to its descendants. Then for every sequence of types that changes $S \ge 1$ times, the bound of Equation~\ref{eq:tracking} holds for the whole population with $\mu = S/(T-1)$, at an additional cost of at most $(S\ln 2 + \ln M)/T$.

*Interpretation.* A population whose members differ in the boldness of their variation finds the rate its environment requires, by selection among its parts, at a cost logarithmic in the number of rates tried. This is selection of the second order, on evolvability, and it is the formal counterpart of placing the machinery of variation inside the individual (Section~\ref{sec:machinery}): the rate emerges from selection, independently of any design decision. The corollary idealises the inheritance of the rate as exact, whereas an organ that varies itself also varies the rate.

## Value of a Signal {#sec:signal}

Let the environment take the state $e$ with probability $p(e)$, independently in each turn. Let a lineage divide its effort among types, assigning a share $b(e)$ to the type suited to $e$; the share placed on the state that occurs is multiplied by $o(e) > 0$, and the remainder is lost. Its long-run rate of growth is $G(b) = \sum_e p(e)\,\ln\big(b(e)\,o(e)\big)$.

**Proposition 4 (a signal is worth its information).**

1. $G$ is greatest at $b = p$.
2. If the lineage reads a signal $Y$ before each turn, the greatest rate is attained at $b(e \mid y) = p(e \mid y)$, and it exceeds the greatest rate attainable without the signal by exactly the mutual information $I(E; Y)$.

This is Kelly's result [@kelly1956]. For populations in varying environments the information is in general an upper bound on the value of a signal, attained in cases such as this one [@donaldson2010; @rivoire2011].

**Corollary 3 (improvement is paced by disclosure).** In the model of Proposition 4, the expected gain of a lineage over $T$ turns from signals $Y_1, \dots, Y_T$, measured in the logarithm of its size, is at most $\sum_t I(E_t; Y_t)$.

*Interpretation.* The proposition bears directly on the inputs supplied to agents. A feed is valuable to a lineage exactly in proportion to what it reveals about what the outside will reward, whatever the breadth of its subject. A signal repays reading when its cost is below its information, and selection on the organ of perception will find such signals. In the absence of any signal, the best strategy spreads effort as the environment is spread, so that ignorance of the outside prescribes a mixture and still permits growth. Figure~\ref{fig:signal} gives an example.

![Rank indexed by the environment, and the value of a signal. (a) Schematic growth rates of three types across states of the environment; their order reverses, so that every ranking is relative to an environment. (b) The logarithm of size over 60 turns in an environment that takes one of two states at random. A type alone is multiplied by 2 in its own state and by 0.4 in the other, and declines. An even mixture is multiplied by 1.2 in every turn. A mixture that follows a signal correct four times in five grows faster, and the difference between the mean slopes of the two mixtures is the mutual information of signal and state, 0.193. The sequence drawn is one in which each state occurs 30 times and the signal is correct 48 times.](figures/fig-9-signal.svg){#fig:signal width=100%}

The corollary bears on the concern that a system improving itself in a closed loop accelerates without bound. In an open recursion the rate-limiting step is the information the world yields about what it will reward, a property of the environment and of the feeds that additional computation leaves unchanged. The result agrees with what is known of closed loops, in which a model gains by its own judgement only what it already knows (Section~\ref{sec:rsi}), and it has a precedent in population genetics, where the rate at which selection accumulates information was computed long ago [@kimura1961].

## Information along the Evidential Chain {#sec:chainbound}

Proposition 4 takes the signal as given. In the setting of Section~\ref{sec:problem} the signal is the last term of a chain, and the following results state what the chain permits. Let $E$ denote the state of the environment in a turn, $Z$ the observations that the witnesses collect, $Y$ the record presented at the membrane, and $Y_i$ the part of it that lineage $i$ reads and processes. Each term depends on the environment through the term before it, so that $E \to Z \to Y \to Y_i$ is a Markov chain.

**Proposition 5 (information is bounded by collection).** In the model of Proposition 4, the greatest gain in the rate of growth that lineage $i$ can obtain from its reading is $I(E; Y_i)$, and

\begin{equation}
I(E; Y_i) \;\le\; I(E; Y) \;\le\; I(E; Z) \;\le\; H(E).
\label{eq:chainbound}
\end{equation}

Equality holds at a stage if and only if the output of that stage is a sufficient statistic of its input with respect to $E$.

The inequalities are the data-processing inequality [@cover2006]. The ordering holds beyond the model of growth: a record obtained from another by further processing is worth at most as much as the other in every problem of decision [@blackwell1953].

**Corollary 4 (a closed evidential loop discloses nothing).** Let $G$ denote what the garden already holds. If a feed $Y$ is conditionally independent of the state $E$ given $G$, then $I(E; Y \mid G) = 0$, and the feed adds nothing to the rate of growth attainable from $G$.

**Proposition 6 (plural observation).** Let the environment take its states in a finite set $\mathcal{E}$, and let each witness $s$ of a set $S$ observe the state through a map $M_s$ on $\mathcal{E}$.

1. The records of $S$ identify the state up to the common refinement $\Pi_S$ of the partitions of $\mathcal{E}$ into the level sets of the maps $M_s$, $s \in S$. A further witness $s'$ refines $\Pi_S$ strictly unless $M_{s'}$ is constant on every block of $\Pi_S$.
2. Let $A(e)$ denote the set of responses viable in the state $e$. If two states $e_1$ and $e_2$ lie in one block of $\Pi_S$ and $A(e_1) \cap A(e_2) = \emptyset$, then every rule that chooses a response from the records of $S$ fails in at least one of the two states, and a rule that chooses at random fails in one of them with probability at least one half. A witness $s'$ with $M_{s'}(e_1) \ne M_{s'}(e_2)$ removes the obstruction for this pair.
3. For observations with error, $I(E; Z_S, Z_{s'}) = I(E; Z_S) + I(E; Z_{s'} \mid Z_S)$. A further witness adds information exactly when its record depends on the state given the records already held.

The second part restates for the present setting a result on the insufficiency of a representation for decision [@huang2026humanist].

*Interpretation.* Proposition 5 locates the ceiling of an open recursion at collection. A phenomenon that went unobserved is beyond recovery by any later stage and by any quantity of computation within the garden, so the decisions of greatest consequence in the chain are those about what is observed, where and of whom. Estimation, representation, interpretation and presentation add nothing about the environment. Their effect lies in what they preserve: a classification that merges two states calling for different responses removes the difference for every reader downstream, and a presentation that omits a record removes it likewise. These stages settle what counts as the world for the garden, and the capability of the agents, which lies downstream of all of them, operates within that bound.

Corollary 4 gives the condition under which the recursion remains open. A feed informs a garden to the extent that it holds something that came from outside since the garden last looked. A record of the world composed from the garden's own products, or from accounts derived from them, is conditionally independent of the world given those products, and its value is zero whatever its volume or apparent novelty. Populations of models trained on their own output show the degenerate form of this closure [@shumailov2024]. The corollary concerns records that never passed through the world; the harvest changes the world, and later observations of the changed world do carry information. The chain therefore requires an anchor outside the garden, in observation by instruments and by people who stand in the situations recorded, and this requirement holds on informational grounds independently of the ethical grounds for human oversight.

Proposition 6 gives plurality in the chain the same footing. A single authoritative representation fixes a partition of the states of the world, and every reader downstream is confined to its blocks. Witnesses whose positions distinguish different things identify together what each leaves merged, and a witness that repeats another adds nothing, which is the ground of the rule that reports sharing an origin count once (Section~\ref{sec:evidence}). The parties who live in a situation commonly hold distinctions that the categories of institutions merge [@fricker2007; @scott1998], so their admission as witnesses raises the bound of Proposition 5 for everyone who reads the record.

## Symmetric Rules and Asymmetric States {#sec:asymmetry}

The following results concern what is ordinarily called power.

**Proposition 7 (a symmetric law).** Let the garden advance by a Markov kernel that commutes with every renaming of the lineages. If the initial law is invariant under renaming, so is the law at every later turn.

*Interpretation.* The hypothesis holds when the ground is anonymous, the conduct of a lineage depends on its genome, memory and view independently of its name, and the steward's inputs refer to lineages only through their acts. Names are then neutral before the fact, and any dominance that appears is a property of a realised history of genomes, acts and chance.

**Proposition 8 (weights immune to splitting and pooling are linear).** Let a rule give a participant holding $h \ge 0$ of some quantity a weight $W(h)$, nondecreasing. If no participant gains weight by dividing its holding among identities it creates, and no two gain by pooling, then $W(h) = W(1)\,h$.

*Interpretation.* Allocating one vote per agent violates the first condition wherever agents can be created, which is the Sybil problem [@douceur2002]. A count immune to manipulation must be linear in a conserved quantity, and it therefore counts holdings and is blind to minds. The ground accordingly omits votes and juries, and collective judgement, where lineages want it, is formed by consent through nomination.

**Proposition 9 (a stock that pays upkeep is bounded and forgets).** If $e_{t+1} = (1-\delta)\,e_t + u_t - c_t$ with $0 \le u_t \le U$ and $c_t \ge 0$, then $e_t \le (1-\delta)^t e_0 + (U/\delta)\big(1 - (1-\delta)^t\big)$, and in the absence of inflow the stock halves every $\ln 2/(-\ln(1-\delta))$ turns.

*Interpretation.* An asymmetry in holdings lasts only through continued inflow, that is, through acts for which others continue to pay. The same holds for the cover on a warranty, which is paid turn by turn.

## Distribution of Cascade Sizes {#sec:cascades}

A refuted claim calls in the warranties that rested on it. Suppose that a refutation leads on average to $\varrho$ further refutations among what rested on the refuted claim, independently and with a Poisson number each time. The size $S$ of the cascade then follows Borel's law, $P(S = s) = e^{-\varrho s}(\varrho s)^{s-1}/s!$, with mean $1/(1-\varrho)$ for $\varrho < 1$ [@dwass1969; @harris1963]. At $\varrho = 1$, Stirling's formula gives $P(S = s) \sim s^{-3/2}/\sqrt{2\pi}$, a distribution lacking a typical size. For $\varrho > 1$ a cascade has a positive probability of continuing indefinitely. The branching ratio $\varrho$ therefore indicates the regime of a garden (Figure~\ref{fig:cascades}b).

The ratio is the product of two quantities that a design can influence: the number of warranted claims resting on a given claim, set by the structure of dependence, and the probability that each falls when its support falls, set by the care with which lineages check before they build.

## Observables of Selection {#sec:readselection}

The realised fitness of a lineage over an interval is the number of its descendants alive at the end, itself included if it survives. The *carried share* of an artefact is the share of living lineages whose world contains it. Both are read from the journal and serve observation alone. With them the Price equation (Equation~\ref{eq:price}) separates selection from transmission for any trait, such as the size of a genome, the boldness of its claims or the share of its turns spent challenging. Taking as the trait the rate at which a lineage's organ of reproduction varies its offspring yields a direct observation of whether evolvability is under selection, which is the content of Corollary 2.
