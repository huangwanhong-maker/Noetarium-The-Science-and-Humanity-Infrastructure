# Air Quality

*Atmospheric photostationary and Chapman chemistry, urban street-canyon chemistry-ventilation boxes coupled to street geometry, and credal concentration-response health burden envelopes as a height-3 bridge over `meteorology`, `urban-science`, `demography`, and `industrial-ecology` ([ADR 0213](../../development/decisions/0213-natural-domains-and-canonical-reconstruction.md)).* Status: **draft**.

## Scope

- **[Receptor models and source ambiguity](receptor/README.md)** fit uncertain chemical measurements, bound contributions consistent with fixed profiles and trace exact rotations of learned profiles. A Baltimore PM₂.₅ example tests later mass reconstruction when sulfate measurements are unavailable.

- **[Satellite atmospheric retrievals](retrieval/README.md)** match gridded gas profiles to individual satellite observations, apply vertical sensitivity, propagate shared errors and solve Gaussian profile inversions. A checked Sentinel-5P overpass illustrates the effect of the assumed NO₂ profile over Athens.

- **[Monitoring and population exposure](monitoring.md)** estimates a concentration surface from noisy instruments, compares it to inverse distance weighting on held-out blocks and evaluates how a new site would improve the population mean.

- **Exact closed-form gas-phase checks (*Models of the Dynamics of Nature*, Part 3 §1):**
  - Chapman stratospheric ozone steady state;
  - Leighton photostationary state $[\mathrm{O}_3]_{\mathrm{PSS}} = \frac{J_{\mathrm{NO}_2}[\mathrm{NO}_2]}{k_1[\mathrm{NO}]}$;
  - Methane--CO--OH exact chemical feedback factor.
- **Urban Street-Canyon Chemistry--Ventilation Box (Part 3 §11):** Couples canyon height-to-width aspect ratio $H/W$, roof wind speed $U_{\mathrm{roof}}$, traffic $\mathrm{NO}_x$ emissions, and background $\mathrm{O}_3$ to compute exchange velocity $u_e$, ventilation residence time $\tau_{\mathrm{vent}}$, chemical reaction timescale $\tau_{\mathrm{chem}}$, **Damköhler number $\mathrm{Da} = \tau_{\mathrm{vent}} / \tau_{\mathrm{chem}}$** (capturing the competitive $\mathrm{Da} \approx 2$--$4$ street-canyon regime), and steady-state canyon $\mathrm{NO}_2$ / $\mathrm{O}_3$ concentrations.
- **Credal Concentration--Response Health Burden Library (Part 3 §15, ADR 0149 pattern):** Reports health-impact ranges explicitly across multiple published structural concentration-response curves (WHO log-linear, GBD Integrated Exposure-Response, GEMM) rather than masking 2x structural disagreement behind a single scalar, benchmarked against a static baseline.
