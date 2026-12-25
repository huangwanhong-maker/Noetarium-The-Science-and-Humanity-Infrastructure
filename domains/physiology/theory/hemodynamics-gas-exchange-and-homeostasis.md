# Organismal Physiology: Vascular Hemodynamics, Gas Exchange, Homeostasis & Plant Hydraulics

*Theory note for [`domains/physiology`](../README.md). Completes ADR 0070's coupling onto [`domains/anatomy/vessels`](../../anatomy/README.md). Verified numerically by four C++20 suites and algebraically in [`formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean`](../../../formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean) (`B20`–`B27`).*

## 1. Vascular Hemodynamics on `anatomy::vessels::Tree` (`physiology::circulation`)

- **Pries–Secomb (1992) Fåhræus–Lindqvist Microvascular Rheology:** Empirical in-vivo/in-vitro viscosity law capturing the reduction in apparent blood viscosity $\mu_{\text{app}}(D, H)$ as vessel diameter $D$ narrows from millimeter arteries ($\sim 3.5\ \mathrm{mPa\cdot s}$) to $30\ \mu\mathrm{m}$ arterioles.
- **Exact Poiseuille–Kirchhoff Tree Solver:** Given any `anatomy::vessels::Tree` rooted via `anatomy::vessels::root_at`, each segment has hydraulic resistance $R_e = 8 \mu_e L_e / (\pi r_e^4)$. Bottom-up series–parallel reduction computes exact equivalent subtree resistances, followed by top-down flow and nodal pressure propagation achieving machine-precision Kirchhoff mass conservation ($< 10^{-18}$) and exact Tellegen hydraulic power conservation $P_{\text{hyd}} = \sum_e Q_e \Delta P_e = Q_{\text{tot}}(P_{\text{in}} - P_{\text{out}})$ (Lean theorem `B22`).
- **Murray's Law Constant-Shear Optimality:** Under Poiseuille flow, wall shear stress $\tau_w = 4\mu Q / (\pi r^3)$ is strictly uniform across every generation of a bifurcating tree ($\mathrm{CV}(\tau_w) = 0$) if and only if radii obey Murray's cube law $r_p^3 = r_1^3 + r_2^3$ (Lean theorem `B20`). Area-preserving trees ($\gamma = 2$) violate constant shear ($\mathrm{CV} > 0.25$).
- **3-Element Arterial Windkessel & Pulse Wave Velocity:** Westerhof's $(Z_0, R_p, C)$ lumped-parameter aortic model reproduces physiological $122/74\ \mathrm{mmHg}$ waveforms satisfying the exact cycle-averaged identity $\mathrm{MAP} = \mathrm{CO}\cdot(Z_0 + R_p)$, paired with Moens–Korteweg pulse-wave velocity $c = \sqrt{Eh/(2\rho r)}$ and Womersley number $\alpha = r\sqrt{\omega\rho/\mu}$.

## 2. Respiratory Gas Exchange & Acid–Base Equilibrium (`physiology::respiration`)

- **Alveolar Gas Equation & Cooperative $\mathrm{Hb}\text{--}\mathrm{O}_2$ Binding:** Computes $P_A\mathrm{O}_2 = F_i\mathrm{O}_2(P_{\text{atm}} - P_{\mathrm{H}_2\mathrm{O}}) - P_a\mathrm{CO}_2/R_Q$, Hill and 4-site Adair–Klotz cooperative hemoglobin dissociation curves with Bohr pH/temperature shift on $P_{50}$, Fick oxygen delivery $D\mathrm{O}_2$ vs. consumption $V\mathrm{O}_2$ (`B27`), and Henderson–Hasselbalch plasma $\mathrm{pH}$.

## 3. Homeostatic Regulation & Metabolic Allometry (`physiology::regulation`)

- **Bergman (1979) Minimal Glucose–Insulin Model:** Coupled $(G, X, I)$ ODEs simulating intravenous glucose tolerance tests (IVGTT), distinguishing rapid healthy clearance from insulin-resistant hyperglycemia ($S_I = p_3 / p_2$).
- **Baroreflex Attenuation & Kleiber–WBE Allometry:** Linearized negative-feedback baroreflex loop attenuates pressure disturbances by $1/(1+G)$ (`B23`). West–Brown–Enquist / Kleiber scaling ($B \propto M^{3/4}$, $f_{\text{hr}} \propto M^{-1/4}$, $T_{\text{life}} \propto M^{+1/4}$) yields the exact mass-exponent cancellation $M^0$ of $\sim 1.5 \times 10^9$ lifetime heartbeats across mammalian species (`B24`–`B25`).

## 4. Plant Photosynthesis & Xylem Hydraulics (`physiology::plants`)

- **Coupled Farquhar–von Caemmerer–Berry (1980) $C_3$ Photosynthesis & Ball–Berry Stomatal Conductance:** Solves the coupled fixed point between Rubisco/RuBP-regeneration assimilation $A_{\text{net}} = \min(W_c, W_j) - R_d$ (with Bernacchi 2001 Arrhenius kinetics) and stomatal conductance $g_s = g_0 + m \frac{A_{\text{net}}\,\mathrm{RH}}{C_a}$, producing net assimilation $A_{\text{net}}$ in the exact same $\mu\mathrm{mol\,CO_2\,m^{-2}\,s^{-1}}$ flux units as `air_sea::fluxes::air_sea_co2_flux` for direct biosphere–ocean comparison.
- **Soil–Plant–Atmosphere Continuum (SPAC):** Evaluates leaf xylem water potential drop $\Psi_{\text{leaf}} = \Psi_{\text{soil}} - E / K_{\text{plant}}$ and Weibull vulnerability curve percent loss of conductivity (PLC).
