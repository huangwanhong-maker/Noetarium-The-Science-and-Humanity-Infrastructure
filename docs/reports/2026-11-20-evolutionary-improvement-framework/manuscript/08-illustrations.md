# Numerical Illustrations {#sec:illustrations}

Two minimal models of synthetic populations illustrate Sections~\ref{sec:tracking} and \ref{sec:sources}. Their bearing on language-model agents is indirect, and their purpose is to show the propositions at work in the simplest systems to which they apply. Appendix B defines the models, and their source accompanies the paper.

## Variation and the Rate of Environmental Change {#sec:e1}

Two types live in an environment with two states. In each turn the environment changes state with probability $q$. A type is multiplied by 2 in its own state and by 0.4 in the other, after which a share $\mu$ of each type becomes the other. The long-run rate of growth is measured over 400,000 turns.

Figure~\ref{fig:variation}a plots the rate of growth against $\mu$ for five values of $q$. At $\mu = 0$ the population declines, at about $-0.11$ per turn for every $q$, which is the rate of a single type and the most that Proposition 2 permits. Any positive variation restores growth: with $q = 0.01$, a rate of variation of one in a million already yields 0.58 per turn, against 0.64 at the optimal rate. Excessive variation is costly, since at $\mu = 0.5$ the population is an even mixture regardless of the environment and grows at $\ln 1.2 = 0.18$.

Figure~\ref{fig:variation}b plots the optimal rate of variation against $q$. For slow environments it follows $\mu = q$ closely: at $q = 0.002$ the optimal rate is 0.0020, and at $q = 0.01$ it is 0.0093. For fast environments it falls below $q$, and for a memoryless environment ($q = 0.5$) it jumps to the even mixture. The matching of rates of Corollary 1 is thus exact in the bound and close in the model when the environment is slow.

![Growth against the rate of variation, and the optimal rate against the rate of environmental change. (a) The long-run rate of growth of two types in an environment that changes state with probability $q$ in each turn, against the share $\mu$ of each type that becomes the other. The horizontal axis is logarithmic, with the case $\mu = 0$ set apart at the left, where every environment gives the same decline (filled circle). Open circles mark the greatest growth on each curve. (b) The rate of variation $\mu^{*}$ at which growth is greatest, against $q$, for thirteen environments; the dashed line is $\mu = q$.](figures/fig-13-variation-and-change.svg){#fig:variation width=100%}

Table~\ref{tab:growth} sets the growth attained at the optimal rate beside the bound of Proposition 3, evaluated for the sequence of types that follows the environment exactly. The bound is nearly attained when the environment is slow and loosens as the environment quickens, as must a bound valid for every sequence.

::: {#tab:growth first="0.22"}
| Rate of change $q$ | Optimal rate of variation | Growth at the optimal rate | Bound of Proposition 3 | Growth at $\mu = 0$ |
|---|---|---|---|---|
| 0.002 | 0.0020 | 0.6794 | 0.6784 | $-0.1166$ |
| 0.01 | 0.0093 | 0.6425 | 0.6362 | $-0.1131$ |
| 0.05 | 0.039 | 0.5308 | 0.4928 | $-0.1105$ |
| 0.2 | 0.12 | 0.3259 | 0.1663 | $-0.1081$ |
| 0.5 | 0.50 | 0.1823 | 0.0000 | $-0.1104$ |

: Growth in the first model: the optimal rate of variation, the rate of growth it yields, the lower bound of Proposition 3 at that rate, and the growth at $\mu = 0$. A type matched to the environment in every turn would grow at $\ln 2 = 0.693$.
:::

## Rotation of Reliance {#sec:e2}

Twenty lineages compete for reliance. In each turn one unit of reliance goes to a lineage with probability proportional to its existing holding plus a constant, a reinforcement of the kind that produces lock-in [@arthur1989; @polya1923]. The model includes switchable mechanisms: upkeep, by which every stock loses a share in each turn; a shifting environment, in which half of the lineages are favoured at a time; scrutiny, by which a refutation falls on a lineage with probability proportional to its stock and removes it; and a term, at the end of which a lineage is replaced by a successor with an empty stock. The model records which lineage is most relied upon in each of 50,000 turns.

::: {#tab:rotation first="0.36"}
| Condition | Longest reign | Effective leaders | Leader's share |
|---|---|---|---|
| Attachment alone | 1.00 | 1.0 | 0.16 |
| Upkeep | 0.38 | 5.3 | 0.15 |
| Upkeep, shifting environment | 0.26 | 8.1 | 0.21 |
| Upkeep, scrutiny | 0.17 | 12.5 | 0.23 |
| Upkeep, term | 0.08 | 32.5 | 0.23 |
| All four | 0.07 | 39.5 | 0.37 |

: Rotation of reliance under six conditions: medians of 25 runs. The longest reign is the largest share of turns for which one lineage led. The effective number of leaders is the exponential of the entropy of the shares of turns led; it can exceed twenty because each successor counts as a new lineage. The leader's share is the mean share of all reliance held by the leading lineage.
:::

Table~\ref{tab:rotation} and Figure~\ref{fig:rotation} report the results. Reinforcement alone produces lock-in: in every run a single lineage led throughout the observed period, its identity settled in the first turns. Upkeep alone already induces rotation by giving the stock a finite memory, of roughly the reciprocal of the rate of upkeep, and with it a drift in leadership; the rotation is slow at low upkeep, a quarter of the rate used here leaving one lineage in the lead for 92 per cent of the turns. Scrutiny and the term rotate leadership further, the term reducing the longest reign to 8 per cent of the turns.

Rotation, however, differs from equality. The mechanisms that rotate the leader leave the leader's momentary share of reliance undiminished; with all four enabled it rises from 0.16 to 0.37, because fewer lineages hold a stock at any one time.

This finding corrects an initial expectation. The mechanisms of Section~\ref{sec:sources} prevent the permanence of an asymmetry and leave asymmetry itself in place. A design seeking an even spread of reliance at every moment would require further mechanisms. An asymmetry that must be re-earned in every period is, however, the form of power described in Section~\ref{sec:power}, and the design accepts it.

![The lineage most relied upon, turn by turn, under six conditions. Each strip is one run of 50,000 turns. A tone marks a lineage, tones recurring after twenty lineages, and a change of tone is a change of leading lineage. The columns give the longest reign, as a share of the turns, and the effective number of leaders, as medians of 25 runs. Under attachment alone one lineage leads throughout, and each further mechanism shortens the reigns.](figures/fig-14-rotation.svg){#fig:rotation width=100%}

## Scope of the Illustrations {#sec:notshown}

The models comprise two types or twenty lineages, with fixed payoffs and fixed strategies. They show that the propositions describe the behaviour of the simplest systems to which they apply, and they revealed one expectation to be mistaken. The conduct of language-model agents in warranting, challenging, carrying and reproducing is a separate question, addressed by the programme of Section~\ref{sec:programme}.
