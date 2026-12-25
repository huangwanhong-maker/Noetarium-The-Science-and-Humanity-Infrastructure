# Energy Balances, Second-Law Exergy, and Material Circularity

## 1. First-Law Energy Chains and Second-Law Exergy (`industrial_ecology::energy`)

A multi-stage energy conversion chain conserves total enthalpy identically at every stage ($E_{\text{in},k} = E_{\text{out},k} + L_k$) and globally ($E_{\text{primary}} = E_{\text{useful}} + \sum_k L_k$; Lean theorem `E06`). First-Law thermal efficiency $\eta_1 = E_{\text{useful}} / E_{\text{primary}}$, however, treats high-temperature chemical work and low-temperature room heat identically.

Second-Law exergy evaluates the maximum reversible work extractable relative to an ambient dead state $(T_0, P_0)$. Heat $Q$ at reservoir temperature $T > T_0$ carries thermal exergy $B_Q = Q(1 - T_0 / T)$ scaled by the Carnot quality factor $\theta_C \in (0, 1)$ (Lean `E07`), while an ideal-gas stream carries physical flow exergy $b = c_p [T - T_0 - T_0 \ln(T/T_0)] + R_{\text{spec}} T_0 \ln(P/P_0) \ge 0$ (strictly zero iff $T = T_0, P = P_0$). Irreversible conversion destroys exergy according to the Gouy–Stodola theorem $I = B_{\text{in}} - B_{\text{useful}} = T_0 S_{\text{gen}} \ge 0$ (Lean `E08`–`E09`), giving Second-Law exergy efficiency $\psi = B_{\text{useful}} / B_{\text{in}} \le 1$.

For space heating ($T_{\text{room}} = 295.15\ \mathrm{K}$ against winter $T_0 = 273.15\ \mathrm{K}$, $\theta_C = 0.0745$, $\mathrm{COP}_{\text{Carnot}} = 13.42$; Lean `E10`), a $95\%$ First-Law natural-gas furnace achieves only $\psi \approx 6.8\%$ Second-Law efficiency, whereas an electric heat pump at $\mathrm{COP} = 4.0$ attains $\psi = \mathrm{COP}/\mathrm{COP}_{\text{Carnot}} = 29.8\%$ — over four times less exergy destruction for the exact same thermal service.

## 2. Material Circularity and Multi-Cycle Retention (`industrial_ecology::circularity`)

Following the Ellen MacArthur Foundation (2015/2019) Material Circularity Indicator (MCI), virgin feedstock $V$ and unrecoverable waste $W$ define the Linear Flow Index $\mathrm{LFI} \in [0, 1]$ and $\mathrm{MCI} = \max(0, 1 - \mathrm{LFI} \cdot 0.9 / X) \in [0, 1]$, attaining unity precisely at zero virgin input and zero unrecoverable waste (Lean `R18`–`R19`).

Across repeated closed-loop recovery cycles with mass retention yield $r \in [0, 1)$, cumulative service over $N$ cycles obeys the exact geometric identity $(1 - r)\sum_{k=0}^{N-1} r^k = 1 - r^N$ (proved by induction in Lean `R16`), converging as $N \to \infty$ to $L_\infty(r) = 1 / (1 - r)$ expected service lives per unit of primary extraction ($r = 0.5 \implies 2\times$, $r = 0.9 \implies 10\times$). When open-loop reprocessing degrades technical purity geometrically ($q_k = q_0 \gamma^k$, $\gamma \in (0, 1)$; Lean `R20`), usable cycles terminate at $\lfloor \ln(q_{\min}/q_0)/\ln\gamma \rfloor + 1$, separating mass retention from functional quality retention.

## References

- Szargut, J., Morris, D. R. and Steward, F. R. (1988), *Exergy Analysis of Thermal, Chemical, and Metallurgical Processes*, Hemisphere.
- Bejan, A. (2016), *Advanced Engineering Thermodynamics*, 4th ed., Wiley.
- Ellen MacArthur Foundation & Granta Design (2019), *Circularity Indicators: An Approach to Measuring Circularity*.
