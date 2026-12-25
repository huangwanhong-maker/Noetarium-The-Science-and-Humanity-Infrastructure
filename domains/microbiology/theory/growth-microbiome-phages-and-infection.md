# Microbial Growth Laws, Compositional Geometry, Phage Switches & Within-Host Infection

*Theory note for [`domains/microbiology`](../README.md). Verified numerically by four C++20 check suites and algebraically in [`formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean`](../../../formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean) (`B13`–`B19`).*

## 1. Growth Economy, Persistence & Fluctuations (`microbiology::growth`)

- **Monod (1949) Chemostat & Washout:** With specific growth rate $\mu(s) = \mu_{\max} s / (K_s + s)$ and dilution rate $D$, the chemostat sustains biomass iff $D < D_c = \mu(s_{\text{in}})$ (Lean theorem `B13`), settling at $s^* = K_s D / (\mu_{\max} - D)$ and $x^* = Y(s_{\text{in}} - s^*)$. Biomass productivity $D x^*(D)$ is uniquely maximized at $D_{\text{opt}} = \mu_{\max}(1 - \sqrt{K_s/(K_s + s_{\text{in}})})$.
- **Scott–Hwa (2010) Proteome Allocation Growth Laws:** Partitioning the bacterial proteome into ribosomal ($\phi_R$), metabolic ($\phi_P$), and invariant housekeeping ($\phi_Q$) sectors with $\phi_R + \phi_P + \phi_Q = 1$ (`B14`) yields exact harmonic dual limitation (`B15`):
  $$\lambda = \frac{\kappa_t \kappa_n}{\kappa_t + \kappa_n} \phi_{\max}, \qquad \phi_R = \phi_R^0 + \frac{\lambda}{\kappa_t}, \qquad \phi_P = \frac{\lambda}{\kappa_n}.$$
  Varying nutrient quality $\kappa_n$ traces a positive linear slope $+1/\kappa_t$, whereas translational inhibition (chloramphenicol lowering $\kappa_t$) traces the orthogonal negative slope $-1/\kappa_n$.
- **Balaban et al. (2004) Biphasic Persistence:** Exact Sylvester matrix exponential of the 2-state normal/persister switching ODE under bactericidal killing ($k_N \gg k_P$) yields an initial rapid kill phase followed by a persistent tail dominated by dormant cells.
- **Luria–Delbrück (1943) / Ma–Sandri–Sarkar (1992) Fluctuation Distribution:** Exact recursive probabilities for $k$ resistant mutants given expected pre-selection mutation events $m$:
  $$p_0(m) = e^{-m}, \qquad p_k(m) = \frac{m}{k}\sum_{i=0}^{k-1} \frac{p_i(m)}{k - i + 1},$$
  exhibiting heavy jackpot tails ($\mathrm{Var}/\mathrm{Mean} \gg 1$ vs. Poisson $= 1$).

## 2. Compositional Microbiomes & Cross-Feeding (`microbiology::communities`)

- **Aitchison (1986) Simplex Geometry $\Delta^{D-1}$:** Microbiome sequencing yields relative abundances constrained to the simplex. Under closure $\mathcal{C}$, perturbation $x \oplus y = \mathcal{C}(x_i y_i)$, and powering $\alpha \odot x = \mathcal{C}(x_i^\alpha)$, the centered log-ratio $\mathrm{clr}_i(x) = \ln x_i - \frac{1}{D}\sum_j \ln x_j$ satisfies exact zero-sum (`B16`) and scale invariance (`B17`), while the orthonormal Helmert isometric log-ratio (`ilr`) maps $(\Delta^{D-1}, d_A)$ isometrically onto $\mathbb{R}^{D-1}$.
- **MacArthur–Marsland Cross-Feeding Dynamics:** With zero metabolic leakage ($l = 0$), a single externally supplied resource enforces competitive exclusion; introducing stoichiometric leakage ($l > 0$) stably supports a secondary cross-feeder on secreted metabolic byproducts.

## 3. Phage–Host Predation, Lambda Switch & CRISPR (`microbiology::phages`)

- **Levin–Stewart–Chao (1977) Chemostat Dynamics:** Virulent phage invades a chemostat host equilibrium $S^*$ iff $R_0^{\text{phage}} = \beta \frac{\phi S^*}{\phi S^* + D + \omega_P}\frac{\lambda_{\text{lys}}}{\lambda_{\text{lys}} + D} > 1$, driving large boom–bust predator–prey cycles.
- **Phage $\lambda$ CI–Cro Switch (Bridge to `cell_biology::regulation`):** Cooperative CII-driven CI establishment scales superlinearly with multiplicity of infection (MOI), directly driving `cell_biology::regulation::simulate_toggle_switch` from lysis ($\mathrm{MOI} = 1$, Cro-dominant) into lysogeny ($\mathrm{MOI} \ge 3$, CI-dominant).
- **CRISPR Herd Immunity:** Cleavage efficacy $\eta$ on immune fraction $f_{\text{imm}}$ reduces $R_0^{\text{eff}} = R_0(1 - \eta f_{\text{imm}})$, yielding exact herd-immunity threshold $f_c = (1 - 1/R_0)/\eta$ (`B19`).

## 4. Within-Host Infection & Mutant Selection Window (`microbiology::infection`)

- **Nowak & May (2000) $T$–$I$–$V$ Viral Dynamics:** Basic reproduction number $R_0 = \frac{\beta p T_0}{\delta c}$ defines exact endemic setpoint $(T^*, I^*, V^*)$ for $R_0 > 1$ and antiviral eradication threshold $\epsilon_c = 1 - 1/R_0$ (`B18`).
- **Regoes et al. (2004) Hill Pharmacodynamics & Gullberg (2011) Sub-MIC Selection:** Exact net growth curve $\psi(a)$ satisfies $\psi(0) = \psi_{\max}$, $\psi(\mathrm{MIC}) = 0$, and $\psi(\infty) = \psi_{\min} < 0$. Comparing wild-type and a fitness-costly resistant mutant determines the exact **Mutant Selection Window $[\mathrm{MSC}, \mathrm{MPC}]$**, proving that resistance is selectively enriched even at sub-inhibitory antibiotic concentrations $\mathrm{MSC} < \mathrm{MIC}_{\text{wt}}$.
