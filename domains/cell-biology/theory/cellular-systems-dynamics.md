# Cellular Systems Dynamics: Regulation, Signalling, Bioenergetics, Excitability & Cell Cycle

*Theory note for [`domains/cell-biology`](../README.md). Verified numerically by five C++20 check suites and algebraically in [`formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean`](../../../formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean) (`B01`–`B12`).*

## 1. Gene Regulatory Networks & Thomas's Circuit Rules (`cell_biology::regulation`)

A gene regulatory network with signed Jacobian $J_{ij} = \partial f_i / \partial x_j$ induces a directed signed interaction graph $G = (V, E, \sigma)$ with $\sigma(e) \in \{+1, -1\}$. Every elementary directed cycle $C = (e_1, \dots, e_k)$ carries parity sign $\sigma(C) = \prod_{j=1}^k \sigma(e_j)$, positive iff the cycle contains an even number of repressions (Lean theorem `B12_thomas_circuit_sign_parity`).

- **Thomas's First Rule (Gouzé 1998; Soulé 2003):** The existence of at least one positive feedback circuit is a necessary condition for multistationarity. The canonical realization is the Gardner–Cantor–Collins (2000) mutual-repression toggle switch:
  $$\frac{du}{dt} = \frac{\alpha_1}{1 + v^\beta} - u, \qquad \frac{dv}{dt} = \frac{\alpha_2}{1 + u^\gamma} - v.$$
- **Thomas's Second Rule:** The existence of at least one negative feedback circuit is a necessary condition for sustained periodic oscillation, realized by the Elowitz–Leibler (2000) 3-gene repressilator (6 coupled mRNA–protein ODEs).
- **Transcriptional Bursting (Exact Telegraph Model):** A promoter switching stochastically between OFF and ON at rates $(k_{\text{on}}, k_{\text{off}})$ with transcription rate $k_{\text{tx}}$ and mRNA decay $\gamma$ satisfies exact steady-state moments:
  $$\mu = \frac{k_{\text{on}}}{k_{\text{on}} + k_{\text{off}}} \frac{k_{\text{tx}}}{\gamma}, \qquad \mathrm{FF} = \frac{\mathrm{Var}(n)}{\mu} = 1 + \frac{k_{\text{off}} k_{\text{tx}}}{(k_{\text{on}} + k_{\text{off}})(k_{\text{on}} + k_{\text{off}} + \gamma)} > 1.$$
  Our implementation verifies both exact moments and deterministic Gillespie SSA convergence.

## 2. Covalent Modification Cascades & Exact Adaptation (`cell_biology::signalling`)

- **Goldbeter–Koshland (1981) Zero-Order Ultrasensitivity:** A reversible phosphorylation cycle with kinase/phosphatase velocities $(v_1, v_2)$ and normalized Michaelis constants $(J_1, J_2)$ attains an exact closed-form steady fraction $W^* = G(v_1, v_2, J_1, J_2)$ solving the quadratic $(v_2 - v_1) W^2 + [(v_1 - v_2) + v_2 J_1 + v_1 J_2] W - v_1 J_2 = 0$. As $J_1, J_2 \to 0$, $W^*$ approaches a step function.
- **Huang–Ferrell (1996) 3-Tier MAPK Cascade:** Cascading single phosphorylation (MAPKKK) into two dual-phosphorylation tiers (MAPKK $\to$ MAPK) amplifies effective Hill steepness $n_H = \ln(81)/\ln(\mathrm{EC}_{90}/\mathrm{EC}_{10})$ from $n_H \approx 2.30$ (tier 1) to $n_H \approx 8.97$ (tier 2) to switch-like $n_H \approx 27.77$ (tier 3).
- **Barkai–Leibler (1997) Integral Feedback Adaptation:** Methylation dynamics $\dot{m} = k_R - k_B y$ enforce the exact adapted steady state $y^* = k_R / k_B$ completely independent of external ligand concentration $L$ (Lean theorem `B11_barkai_leibler_ligand_invariance`).

## 3. Stoichiometric Conservation, FBA & ADR 0279 Coupling (`cell_biology::metabolism`)

For stoichiometric matrix $S \in \mathbb{R}^{m \times r}$:

- **Moiety Conservation Laws:** Any $c \in \ker(S^T)$ defines an exact linear invariant $c^T x(t) = c^T x(0)$ across arbitrary flux trajectories (Lean theorems `B03`–`B06`).
- **Flux Balance Analysis (FBA):** At quasi-steady state $S v = 0$ subject to $l \le v \le u$, exact two-phase Simplex maximization reproduces textbook ATP yields per glucose: **32 ATP** (aerobic, $v_{\mathrm{O}_2} \le 6$), **17 ATP** (hypoxic, $v_{\mathrm{O}_2} \le 3$), and **2 ATP** (anaerobic fermentation, $v_{\mathrm{O}_2} = 0$).
- **Live Bridge to `genomics::regulation::five_prime_expansion` (ADR 0279):** Pyrimidine mass balance $v_{\text{denovo}} \cdot a_{\text{DHODH}} + v_{\text{uridine}} - k_{\text{use}}[\mathrm{UTP}] = 0$ maps DHODH inhibition and exogenous uridine salvage directly into steady-state $[\mathrm{UTP}]$ and feeds `solve_initiation_2complex`, recovering cotranscriptional 5' expansion suppression under DHODH blockade and rescue upon uridine supplementation while respecting the Barato–Seifert thermodynamic uncertainty relation ($\Sigma \cdot \mathrm{CV}^2 \ge 2$).

## 4. Membrane Biophysics & Excitability (`cell_biology::membranes`)

Using exact CODATA 2018 constants ($R = 8.31446261815324\ \mathrm{J\,mol^{-1}\,K^{-1}}$, $F = 96485.3321233100184\ \mathrm{C\,mol^{-1}}$):

- **Nernst & Goldman–Hodgkin–Katz (GHK) Equations:** Single-ion equilibrium $E_i = \frac{RT}{z_i F}\ln([i]_{\text{out}}/[i]_{\text{in}})$ and multi-ion permeability-weighted resting potential $V_{\text{GHK}}$, strictly bracketed between $\min E_i$ and $\max E_i$ (Lean theorem `B26_ghk_convex_bracket`).
- **Hodgkin–Huxley (1952) Action Potential:** Four-dimensional $(V, m, h, n)$ squid giant axon model with $Q_{10} = 3$ temperature scaling reproducing exact threshold excitability and repetitive firing above rheobase.

## 5. Eukaryotic Cell Cycle & Size Homeostasis (`cell_biology::cycle`)

The Tyson–Novák (2001) 4-variable $(X, Y, Z, M)$ CDK1–Cdh1–Cdc20 mitotic oscillator couples exponential cell mass growth $\dot{M} = \mu M$ (halving symmetrically when CDK1 drops through mitotic exit) to bistable APC/C switching, yielding exact mass homeostasis ($M_{\text{div}} \approx 0.950$) and cycle period $T = \ln(2)/\mu = 138.6\ \mathrm{min}$ to $0.05\%$, plus reversible DNA-damage checkpoint arrest ($k_{\text{chk}} \ge 1.5$). Discrete size-control recursion distinguishes **Sizer** (one-step reset, `B10`), **Adder** (geometric error halving $2^n(V_n - \Delta) = V_0 - \Delta$, `B07`–`B09`), and **Timer** (non-correcting drift).
