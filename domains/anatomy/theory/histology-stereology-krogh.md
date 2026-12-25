# Quantitative Tissue Stereology, Krogh Cylinder Diffusion, and Weibel Barrier Morphometry

*Companion note to `anatomy::histology` ([ADR 0290](../../../development/decisions/0290-geodesy-rotation-seafloor-histology-and-aspic-logic-wave7.md)). Machine-checked theorems `G11`–`G14` live in [`RotationSeafloorKroghAndLogicLaws.lean`](../../../formal/lean/Noetarium/GeodesyHistologyLogic/RotationSeafloorKroghAndLogicLaws.lean).*

## 1. Delesse–Weibel Unbiased Stereology

On isotropic uniform random (IUR) histological sections, integral geometry guarantees three assumption-free estimators requiring no shape model of cells or organelles:
- **Delesse's Principle (Volume Density):** $V_V = A_A = L_L = P_P = P_{\mathrm{hit}} / P_{\mathrm{total}} \in [0, 1]$, with exact complement conservation $V_V + (1 - V_V) = 1$.
- **Buffon–Weibel Surface Density:** Counting intersections $I$ between random test lines of total length $L_{\mathrm{test}}$ and membrane contours yields $S_V = 2 I / L_{\mathrm{test}}\ [\mathrm{m}^{-1}]$.
- **Cauchy–Crofton Mean Chord Length:** $\bar{L} = 4 V_V / S_V$, satisfying the exact identity $\bar{L}\,S_V = 4 V_V$.

## 2. Krogh (1919) Tissue Cylinder Exact Radial Oxygen PDE

In an axially uniform capillary of radius $r_c$ supplying a coaxial tissue cylinder of outer radius $R_t > r_c$ with constant metabolic oxygen consumption $M_0$ and Krogh diffusion coefficient $K = D\alpha$, steady-state radial diffusion obeys the cylindrical Poisson equation:
$$\frac{K}{r}\frac{\mathrm{d}}{\mathrm{d}r}\!\left(r\frac{\mathrm{d}P}{\mathrm{d}r}\right) = M_0, \qquad P(r_c) = P_c, \qquad \left.\frac{\mathrm{d}P}{\mathrm{d}r}\right|_{r = R_t} = 0.$$
Integrating twice gives the exact Krogh–Erlang profile:
$$P(r) = P_c + \frac{M_0}{4K}\left[(r^2 - r_c^2) - 2 R_t^2 \ln\!\left(\frac{r}{r_c}\right)\right], \qquad \frac{\mathrm{d}P}{\mathrm{d}r} = \frac{M_0}{2K}\left(r - \frac{R_t^2}{r}\right) \le 0.$$
Because $r \le R_t$, $\mathrm{d}P/\mathrm{d}r \le 0$ everywhere on $[r_c, R_t]$ and vanishes identically at $r = R_t$ (the symmetry boundary between neighboring capillaries), where $P(R_t)$ attains its minimum and predicts onset of tissue hypoxia when $P(R_t) \le 0$.

## 3. Weibel (1970) Pulmonary Morphometric Diffusing Capacity

Across the alveolar air–blood barrier of total surface area $S_A$ and harmonic mean thickness $\tau_{hb}$, Fick's law yields the morphometric membrane diffusing capacity:
$$D_t = \frac{K_{\mathrm{tissue}}\,S_A}{\tau_{hb}}.$$
Using harmonic rather than arithmetic mean thickness is exact for parallel diffusion pathways of varying thickness (and strictly weights thin gas-exchange regions over thicker structural pillars).

## 4. Epistemic Grades

- **Grade A (exact):** Integral-geometry stereological identities, exact closed-form Krogh–Erlang PDE solution and boundary conditions, and Fick planar-barrier conductance.
- **Grade B (physiological tissue parameters):** Skeletal muscle Krogh constant $K_{\mathrm{O}_2} \approx 3.0\times 10^{-10}\ \mathrm{mL\,O_2/(cm\cdot s\cdot mmHg)}$ and Weibel human alveolar barrier morphometry ($S_A \approx 130\ \mathrm{m}^2$, $\tau_{hb} \approx 0.6\ \mu\mathrm{m}$).
