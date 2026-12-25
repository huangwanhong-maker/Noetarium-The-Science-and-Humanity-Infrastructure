# Multiscale Earth–Life Workbench (`applications/biosphere-earth-lab`)

Interactive zero-CDN scholarly instrument backed by the native C++20 engine (`build/biosphere-earth-lab/multiscale_engine`), uniting four newly founded natural-science domains with existing Noetarium foundations and bridges:

1. **Cell Biology & 5' Bridge** (`domains/cell-biology` + `domains/genomics/regulation` ADR 0279): Huang–Ferrell 3-tier MAPK ultrasensitivity, Hodgkin–Huxley (1952) action potentials & CODATA Nernst/GHK potentials, Tyson–Novák (2001) eukaryotic cell-cycle homeostasis vs. DNA-damage checkpoint arrest, core bioenergetics FBA ($\ker S^T$ moiety laws), and live DHODH inhibition $\to$ UTP depletion $\to$ cotranscriptional 5' expansion rescue.
2. **Microbiology & Evolution** (`domains/microbiology`): Monod chemostat washout & optimal productivity, Scott–Hwa (2010) dual linear proteome allocation laws, exact Ma–Sandri–Sarkar (1992) Luria–Delbrück fluctuation distribution vs. Poisson, Balaban (2004) biphasic persistence, phage $\lambda$ MOI lysis–lysogeny switch (on `cell_biology::regulation`), Nowak–May within-host viral eradication, and Regoes Mutant Selection Window `[MSC, MPC]`.
3. **Physiology & Vascular Tree** (`domains/physiology` + `domains/anatomy/vessels` ADR 0070): live interactive `anatomy::vessels::Tree` Poiseuille–Kirchhoff hemodynamic solver with Murray bifurcation exponent $\gamma$ sweep (exact zero wall-shear CV at $\gamma = 3.000$), 3-element arterial Windkessel pulse wave, Hb–$\text{O}_2$ Bohr effect, Bergman IVGTT, and Kleiber/WBE $M^{3/4}$/$M^0$ allometry.
4. **Air–Sea Interface & Waves** (`domains/air-sea`): COARE 3.5 Monin–Obukhov bulk fluxes & Charnock drag, Weiss (1974) + Wanninkhof (2014) air–sea $\text{CO}_2$ exchange, JONSWAP vs. Pierson–Moskowitz wave spectra, Stokes drift & Langmuir number, and exact finite-depth linear dispersion/shoaling.
5. **Coupled Carbon & Rosetta Atlas** (`air-sea::fluxes` + `physiology::plants` + `kategoria::rosetta` ADR 0282): direct side-by-side ocean $\text{CO}_2$ uptake vs. terrestrial $C_3$ leaf photosynthesis under warming, plus a 10-fiber Rosetta structural atlas across 34 scientific systems.
6. **Planetary Climate & Atmosphere** (`meteorology::moist`, `meteorology::boundary_layer`, `climate::coupled` on `air_sea::fluxes`, `climate::variability`, `climate::orbital_forcing` — ADR 0285): 3-box ocean–atmosphere carbon & energy dynamics with Takahashi thermal feedback, Jin (1997) ENSO recharge–discharge Hopf bifurcation & Wyrtki lead, 400-kyr Milankovitch $65^\circ\text{N}$ summer insolation, moist sounding CAPE/CIN, and Ekman $45^\circ$ spiral hodograph.
7. **Emergence, Ocean & Ecology** (`developmental-biology`, `oceanography`, `geophysics::gravity`, `ecology` — ADR 0286): Gierer–Meinhardt 1D Turing morphogenesis vs. equal-diffusivity flat control, Roy–Mucci marine ocean acidification ($\mathrm{pH}_T$, $\Omega_{\text{aragonite}}$, Revelle factor), Mackenzie SOFAR deep sound channel & Airy–Heiskanen crustal isostasy, and Ricker period-doubling bifurcation diagram to chaos + Schaefer MSY + Charnov MVT + Hawk–Dove ESS.
8. **Demography & Planetary Worlds** (`demography::{mortality, decomposition, migration}`, `planetary-science::{interiors, atmospheres}` — ADR 0287): Gompertz–Makeham survival & modal senescence + Keyfitz entropy & Lee–Carter SVD, Rogers–Castro 9-parameter migration schedule + Kitagawa Simpson's-paradox decomposition, two-layer differentiated planetary Moment-of-Inertia factor & core inversion + Io tidal heating, and comparative Eddington two-stream gray greenhouse & Jeans thermal escape.
9. **Mechanics & Precision Spine** (`cell-biology::mechanics`, `industrial-ecology::{energy, circularity}`, `disaster-risk::warning`, `civil-engineering::structures`, `meteorology::radiation_budget`, `navigation::charts`, `metrology::astronomical_constants` — ADRs 0288–0289): Kinesin-1 Brownian-ratchet load–velocity & zeptowatt power curve, Second-Law exergy efficiency (95% furnace vs. heat pump) & closed-loop geometric circularity multiplier, Fukuzono–Voight inverse-velocity failure forecast, 2D Direct Stiffness Method truss equilibrium & Clapeyron energy, $N$-layer radiative greenhouse stack, Tokyo–San Francisco great-circle vs. rhumb-line optimality, and WGS84/IAU 2012–2015 precision constants.
10. **Rotation, Seafloor, Histology & ASPIC+ Logic** (`geodesy::rotation`, `oceanography::seafloor`, `anatomy::histology`, `philosophy::logic` — ADR 0290): Earth's Euler free precession & elastic Chandler wobble lengthening, exact axial angular-momentum LOD conservation, lunisolar precession, oceanic lithospheric half-space $\sqrt{t}$ vs. cooling-plate Fourier series abyssal flattening, Delesse–Weibel stereology & Krogh (1919) tissue-cylinder radial $\mathrm{O}_2$ PDE with zero outer flux, and interactive ASPIC+ structured argumentation attack graph (Rebuttal, Undercut, Undermine) evaluated via `apodeixis::argumentation::grounded`.

## Running

```bash
python3 applications/biosphere-earth-lab/serve.py --port 9300
# open http://127.0.0.1:9300
```

## Verification

```bash
python3 applications/biosphere-earth-lab/tests/check_server.py
```
