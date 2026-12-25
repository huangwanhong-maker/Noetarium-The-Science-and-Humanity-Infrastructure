# Market Competition, Concentration, Market Definition, and Cournot Oligopoly

*Companion note to `markets::competition` ([ADR 0293](../../../development/decisions/0293-market-competition-and-acoustic-phonetics-wave10.md)). Machine-checked theorems `C01`–`C10` live in [`CompetitionAndPhoneticsLaws.lean`](../../../formal/lean/Noetarium/CompetitionPhonetics/CompetitionAndPhoneticsLaws.lean).*

## 1. HHI and Exact Merger Concentration Increase

For market shares $s_1, \dots, s_n \in [0, 1]$ ($\sum_i s_i = 1$), $\mathrm{HHI} = 10{,}000 \sum_i s_i^2$. Merging firms $1$ and $2$ changes HHI by the exact algebraic identity:
$$\Delta\mathrm{HHI} = 10{,}000\big[(s_1 + s_2)^2 - s_1^2 - s_2^2\big] = 20{,}000\,s_1 s_2 > 0.$$

## 2. Market Definition and Merger Pricing Pressure

- **Elzinga–Hogarty (1973):** $\mathrm{LOFI} = L / (L + E)$ and $\mathrm{LIFO} = L / (L + I)$, passing the weak geographic market standard at $\ge 0.75$ and the strong standard at $\ge 0.90$.
- **Harris–Simons SSNIP Critical Loss:** $\mathrm{CL} = s / (s + m)$ for price rise $s$ and gross margin $m = (p - c)/p$.
- **Farrell–Shapiro (2010) UPP:** $\mathrm{UPP}_1 = D_{12}(p_2 - c_2) - e_1 c_1$, trading diversion-weighted rival margin against marginal-cost efficiency credits $e_1$.

## 3. Symmetric $n$-Firm Linear Cournot Oligopoly

Under inverse demand $P(Q) = a - bQ$ and constant marginal cost $c < a$, the unique symmetric Nash equilibrium satisfies
$$q^* = \frac{a - c}{(n + 1)b}, \qquad Q^* = \frac{n}{n + 1}\frac{a - c}{b}, \qquad P^* = \frac{a + nc}{n + 1} \xrightarrow{n \to \infty} c.$$
Entry strictly lowers price and deadweight loss while raising total output and consumer surplus.
