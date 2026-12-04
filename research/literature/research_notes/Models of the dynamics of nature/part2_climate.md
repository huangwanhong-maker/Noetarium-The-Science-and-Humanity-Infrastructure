# Part 2. Climate Dynamics, from Conceptual Models to Earth System Models

*Remark.* This Part was written on 2026-12-04 for planning only. Each bibliographic record was checked, where marked [V], against Crossref's REST API (query by bibliographic string, top hits compared by authors, year, title, venue, volume and pages) or against the DOI resolver; software repositories and their licences were checked against GitHub's API or the project's own page. [S] marks a record confirmed only through a secondary source (another paper's reference list, a data provider's citation page). [M] marks a record from memory, given without a DOI. The markers attest the bibliographic record, not the claim. After each claim a content code says how the claim itself is known: {txt} read in full text this session, {abs} read from the abstract or the provider's page, {mem} from memory. Almost all claims here are {abs} or {mem}: full texts were not read, so every number below should be compared once with the source before it enters a theory note or a check. Equations given from memory are flagged (eq. M); equations taken from the infrastructure's own headers, which cite their sources, are flagged (eq. code). Derivations made here are marked "derived here".

The infrastructure's own holdings were read for this Part: `domains/climate/` (README, `module.json` and the header comments of its eleven C++ modules), ADRs 0135, 0195, 0197 and 0201, the READMEs of `domains/meteorology`, `domains/oceanography`, `foundations/klimax` and the module table of `foundations/kinesis`, and the data library's registry (`data/registry/`).

---

### 1. Energy Balance Models Are Exactly Solvable, and the Two-Layer Model Is the Common Core of Every Reduced Climate Model

#### Takeaway

Three families of energy balance model (EBM) matter for the infrastructure. The zero-dimensional Budyko–Sellers model gives the planet's two climates and their folds. North's diffusive model on the sphere, written in Legendre polynomials, gives the ice edge and the small-ice-cap instability. The two-layer (two-box) ocean model of Held et al. and Geoffroy et al. gives the fast and slow responses of global mean temperature to forcing, with closed-form time constants. The last of these is the energy module inside FaIR, the RCMIP emulators and the infrastructure's own `climate::memory_lag`. All three have exact answers, so they are first-rate test cases. The infrastructure holds the first (`climate::energy_balance`) and a variant of the third. It lacks the second, which is the bridge between a global mean and a latitude-resolved climate, and the only EBM that can tell a city's latitude anything.

#### Cited Findings

- Budyko and Sellers independently built global energy balance models in which an ice–albedo feedback gives two stable climates (the present one and a snowball) for the same insolation, and a reduction of a few per cent in the solar constant can glaciate the Earth. {abs} [Budyko 1969, Tellus 21:611–619 [V]](https://doi.org/10.1111/j.2153-3490.1969.tb00466.x); [Sellers 1969, J. Appl. Meteor. 8:392–400 [V]](https://doi.org/10.1175/1520-0450%281969%29008%3C0392:AGCMBO%3E2.0.CO%3B2)
- The zero-dimensional form the infrastructure implements is C dT/dt = Q(1 − α(T)) − (A + BT), with a ramp or tanh albedo (eq. code, `climate/energy_balance/energy_balance.hpp`). On a branch with constant albedo the equilibrium is T* = (Q(1 − α) − A)/B and the restoring rate is B/C exactly; the ramp's folds are non-smooth, the tanh's smooth. {txt} (the header was read). The values A = 203.3 W m⁻², B = 2.09 W m⁻² K⁻¹ are recorded in the header as taken "from memory, to be checked against the paper"; they are the values of North et al. (1981) as commonly quoted {mem} [North, Cahalan and Coakley 1981, Rev. Geophys. 19:91–121 [V]](https://doi.org/10.1029/RG019i001p00091).
- North's diffusive EBM writes the zonal mean surface temperature T(x, t), x = sin φ, as C ∂T/∂t = ∂/∂x[D(1 − x²) ∂T/∂x] − (A + BT) + Q S(x) a(x, x_s), with annual-mean insolation distribution S(x) ≈ 1 + S₂P₂(x), S₂ ≈ −0.482, and co-albedo a jumping at the ice edge x_s (eq. M). With constant D and no ice edge, the Legendre modes decouple and T_n = Q a_n S_n/(B + n(n + 1)D) (eq. M); the ice-edge latitude then follows from an algebraic equation in hypergeometric functions. {mem} [North 1975, J. Atmos. Sci. 32:2033–2043 [V]](https://doi.org/10.1175/1520-0469%281975%29032%3C2033:TOEBCM%3E2.0.CO%3B2); the review [North, Cahalan and Coakley 1981, Rev. Geophys. 19:91–121 [V]](https://doi.org/10.1029/RG019i001p00091) gives the solution methods and the seasonal model. {abs}
- Ghil found the multiple equilibria of a Sellers-type model on the sphere by bifurcation theory: the S-shaped curve of temperature against solar constant. {abs} [Ghil 1976, J. Atmos. Sci. 33:3–20 [V]](https://doi.org/10.1175/1520-0469%281976%29033%3C0003:CSFAST%3E2.0.CO%3B2)
- The "small ice cap instability": in diffusive EBMs an ice cap smaller than a length set by the diffusive scale √(D/B) cannot be stable, so the climate jumps from ice-free to a finite cap. {abs} [North 1984, J. Atmos. Sci. 41:3390–3395 [V]](https://doi.org/10.1175/1520-0469%281984%29041%3C3390:TSICII%3E2.0.CO%3B2); Held and Suarez studied the same feedback in simple albedo models. {abs} [Held and Suarez 1974, Tellus 26:613–629 [V]](https://doi.org/10.1111/j.2153-3490.1974.tb01641.x)
- Wagner and Eisenman built an EBM with a sea-ice thermodynamic layer and showed that the bistability of sea ice (and the small-ice-cap instability) disappears when meridional heat transport and the seasonal cycle are both represented; whether a model shows a tipping point in Arctic sea ice depends on model structure. {abs} [Wagner and Eisenman 2015, J. Climate 28:3998–4014 [V]](https://doi.org/10.1175/JCLI-D-14-00654.1)
- The two-layer model: C dT/dt = F − λT − εγ(T − T_D), C_D dT_D/dt = γ(T − T_D), with T the upper layer (mixed layer plus atmosphere) anomaly, T_D the deep ocean anomaly, λ the feedback parameter, γ the heat-exchange coefficient and ε the efficacy of deep-ocean heat uptake. Held et al. used it to split GFDL CM2.1's warming into a fast component (a few years) and a slow "recalcitrant" component (centuries), by returning the model abruptly to preindustrial forcing. {abs} [Held et al. 2010, J. Climate 23:2418–2427 [V]](https://doi.org/10.1175/2009JCLI3466.1)
- Geoffroy et al. gave the analytic solution: the time constants are τ_f, τ_s = (C C_D/(2λεγ))(b ∓ √δ), with b = (λ + εγ)/C + εγ/C_D and δ = b² − 4λεγ/(C C_D), and the mode amplitudes a_f = φ_s τ_f λ/(C(φ_s − φ_f)), a_s = −φ_f τ_s λ/(C(φ_s − φ_f)), φ_{f,s} = (C/(2εγ))(b* ∓ √δ), b* = (λ + εγ)/C − εγ/C_D (eq. M; consistency a_f + a_s = 1 checked numerically, derived here). They calibrated it on 16 CMIP5 models from abrupt-4×CO₂ runs (Part I) and added the efficacy ε to represent the curvature of the Gregory plot (Part II). {abs} [Geoffroy et al. 2013a, J. Climate 26:1841–1857 [V]](https://doi.org/10.1175/JCLI-D-12-00195.1), [Geoffroy et al. 2013b, J. Climate 26:1859–1876 [V]](https://doi.org/10.1175/JCLI-D-12-00196.1)
- Gregory's two-box analysis of ocean heat uptake and Winton et al.'s ocean heat uptake efficacy are the sources of the "efficacy" term and of the observation that deep-ocean heat uptake is less effective at cooling the surface than radiative damping. {abs} [Gregory 2000, Clim. Dyn. 16:501–515 [V]](https://doi.org/10.1007/s003820000059); [Winton, Takahashi and Held 2010, J. Climate 23:2333–2344 [V]](https://doi.org/10.1175/2009JCLI3139.1)
- climlab is an open Python toolkit (MIT licence, verified on GitHub) with zero- and one-dimensional EBMs (including the diffusive model with an ice edge), radiative–convective models and process coupling; it is the most convenient reference implementation for cross-checking an EBM. {abs} [Rose 2018, J. Open Source Softw. 3:659 [V]](https://doi.org/10.21105/joss.00659) ([github.com/climlab/climlab](https://github.com/climlab/climlab), MIT [V]).

#### Inferences

- **A diffusive EBM on the sphere belongs in `climate::energy_balance` next to the zero-dimensional model** (derived here). It needs: a Legendre (spectral) solver in x = sin φ with the exact steady state for constant D; a finite-volume solver for an ice edge, with the conservative cos φ-weighted Laplacian that `climate::geochem_sphere::ZonalBandOperator` already provides (its header claims conservation to 10⁻¹³; that operator should be moved down, or the energy balance should call it); the seasonal insolation from §9's orbital module; and an optional sea-ice layer after Wagner and Eisenman. Order: steady state with constant D (closed form) → ice edge (algebraic) → seasonal cycle → sea-ice layer.
- **The two-layer model should be a module of its own** (`climate::two_layer`, or a part of `energy_balance`), not only an internal of `memory_lag`. Its analytic step and ramp responses are a fixture: with C = 7.3 W yr m⁻² K⁻¹, C_D = 106 W yr m⁻² K⁻¹, λ = 1.13 W m⁻² K⁻¹, γ = 0.73 W m⁻² K⁻¹, ε = 1 and F₂ₓ = 3.7 W m⁻² (values of the order of Geoffroy et al.'s CMIP5 mean, {mem}), one has τ_f = 3.88 yr, τ_s = 241.6 yr, a_f = 0.594, a_s = 0.406, ECS = 3.27 K and TCR = 2.014 K at year 70 of a 1 % yr⁻¹ ramp, the last confirmed by numerical integration to four digits (derived here). It should also offer the stochastic three-layer form of Cummins et al. (§2) for fitting.

#### Gaps

- The diffusive EBM's diffusivity D is a fitted parameter, not a derived one; moist EBMs that diffuse moist static energy improve the pattern of transport but not its theory. {mem}
- North's 1975 Legendre solution, the value of S₂ and the hypergeometric ice-edge formula were not re-read; the forms above are (eq. M).
- The efficacy ε is a fitting device for the pattern effect of §12, not a physical constant; whether two layers or three are needed depends on the model and the forcing (see Cummins et al., §2).

---

### 2. Simple Climate Models Emulate Earth System Models Through Impulse Responses, and Their Value Lies in Calibrated Ensembles, Not in New Physics

#### Takeaway

FaIR, MAGICC, Hector and their relatives are reduced-complexity climate models (RCMs): a few boxes of carbon (and other gases), a forcing law per agent, and a two- or three-layer energy balance. They run in milliseconds, so they are used for probabilistic projections, scenario assessment (IPCC WG1 and WG3 both use them) and integrated assessment. Their skill comes from calibration to ESMs and to observed warming, organised by RCMIP. FaIR (Apache-2.0) and Hector (GPL-3.0, C++) are open; MAGICC moved to open development on GitLab with versions 7.6 onward, but the licence was not stated on the page read. For the infrastructure, the right move is to implement one RCM natively (FaIR's equations are short and fully published) and hold it to FaIR's published outputs, rather than to bind to an external code.

#### Cited Findings

- FaIR v1 combines the four-pool carbon impulse response of Joos et al. with a state-dependent time scaling α, so that the 100-year integrated airborne fraction iIRF₁₀₀ = r₀ + r_C C_acc + r_T T rises with cumulative uptake and warming (eq. M), and a two-time-scale temperature response. {abs} [Millar et al. 2017, Atmos. Chem. Phys. 17:7213–7228 [V]](https://doi.org/10.5194/acp-17-7213-2017); FaIR v1.3 adds forcing from all major agents and a large-ensemble mode. {abs} [Smith et al. 2018, Geosci. Model Dev. 11:2273–2297 [V]](https://doi.org/10.5194/gmd-11-2273-2018)
- FaIRv2.0.0 generalises the impulse response to every gas, each with its own pools and state-dependent lifetime, in about six equations, and is calibrated to CMIP6 and observed warming; it is offered as the minimal model for uncertainty exploration. {abs} [Leach et al. 2021, Geosci. Model Dev. 14:3007–3036 [V]](https://doi.org/10.5194/gmd-14-3007-2021) The code is at [github.com/OMS-NetZero/FAIR](https://github.com/OMS-NetZero/FAIR) (Apache-2.0 [V]); version 2.1 and later use a three-layer stochastic energy balance (Cummins et al.) {mem}.
- Cummins et al. fit a k-layer stochastic energy balance model, with internal variability as noise in the upper layer, to abrupt-4×CO₂ runs by maximum likelihood via a Kalman filter, and argue that three layers are needed for most CMIP models. {abs} [Cummins, Stephenson and Stott 2020, J. Climate 33:7909–7926 [V]](https://doi.org/10.1175/JCLI-D-19-0589.1)
- MAGICC6 emulates 19 CMIP3 AOGCMs and 10 C4MIP carbon-cycle models with an upwelling–diffusion ocean, hemispheric land–ocean boxes and a carbon cycle with temperature feedbacks; it has been the IPCC's standard emulator for two decades. {abs} [Meinshausen, Raper and Wigley 2011, Atmos. Chem. Phys. 11:1417–1456 [V]](https://doi.org/10.5194/acp-11-1417-2011) Its site states that development of 7.6 and later is open on GitLab ([gitlab.com/magicc/magicc](https://gitlab.com/magicc/magicc)); the page shows "© 2026 MAGICC7 Plus IP Co Ltd. All rights reserved" and does not name a licence. {abs} ([magicc.org](https://magicc.org/) [V])
- Hector is an object-oriented C++ RCM with an R interface: a land carbon cycle with CO₂ fertilisation and temperature-dependent respiration, an ocean with four boxes and explicit carbonate chemistry, and (from v2) the DOECLIM energy balance. {abs} [Hartin et al. 2015, Geosci. Model Dev. 8:939–955 [V]](https://doi.org/10.5194/gmd-8-939-2015); v3.2 adds permafrost carbon and recalibration against CMIP6 and observations. {abs} [Dorheim et al. 2024, Geosci. Model Dev. 17:4855–4869 [V]](https://doi.org/10.5194/gmd-17-4855-2024) The code is at [github.com/JGCRI/hector](https://github.com/JGCRI/hector) (GPL-3.0 [V]).
- BEAM (Bern–Economic–Atmosphere Model, after Glotter et al.) replaces the linear three-reservoir carbon model of DICE with one that carries the ocean's carbonate chemistry, so that ocean uptake saturates as dissolved inorganic carbon rises; DICE's linear model takes up carbon too fast at high emissions. {abs} [Glotter et al. 2014, Climatic Change 126:319–335 [V]](https://doi.org/10.1007/s10584-014-1224-y)
- RCMIP compared about fifteen RCMs on a common protocol; Phase 1 found most could reproduce ESM global-mean temperature under idealised and scenario runs within tenths of a kelvin when calibrated; Phase 2 calibrated them probabilistically to an assessed range of ECS, TCR, ocean heat uptake and historical warming, and showed that projections differ when the constraints differ even if each model fits its own. {abs} [Nicholls et al. 2020, Geosci. Model Dev. 13:5175–5190 [V]](https://doi.org/10.5194/gmd-13-5175-2020), [Nicholls et al. 2021, Earth's Future 9:e2020EF001900 [V]](https://doi.org/10.1029/2020EF001900)
- Effective radiative forcing of CO₂ by Myhre et al.'s fit: ΔF = 5.35 ln(C/C₀) W m⁻², giving 3.71 W m⁻² for a doubling (eq. M) {abs} [Myhre et al. 1998, Geophys. Res. Lett. 25:2715–2718 [V]](https://doi.org/10.1029/98GL01908); Etminan et al. revised the CO₂, CH₄ and N₂O expressions, raising methane's forcing by about a quarter (eq. not reproduced) {abs} [Etminan et al. 2016, Geophys. Res. Lett. 43 [V]](https://doi.org/10.1002/2016GL071930). AR6 assesses the ERF of doubled CO₂ at 3.93 ± 0.47 W m⁻² {mem} [Forster et al. 2021 (IPCC AR6 WG1 Ch. 7), Cambridge Univ. Press, pp. 923–1054 [V]](https://doi.org/10.1017/9781009157896.009).
- Historical and SSP concentrations of 43 greenhouse gases, with extensions to 2500, are the standard forcing inputs for CMIP6-era RCMs. {abs} [Meinshausen et al. 2020, Geosci. Model Dev. 13:3571–3605 [V]](https://doi.org/10.5194/gmd-13-3571-2020)

#### Inferences

- **Implement FaIR v2-style equations natively** (derived here), as a climate-domain module `climate::emulator` (or `simple`): gas cycles (impulse response with state-dependent lifetimes), forcing laws (logarithmic CO₂, square-root CH₄/N₂O, linear aerosols as declared), and the k-layer energy balance of §1. Hold the module to (i) the closed-form step and ramp responses of §1; (ii) FaIR's own published outputs for a declared parameter set (Apache-2.0 allows copying test vectors with attribution); (iii) RCMIP's protocol data, if their licence allows redistribution (not checked).
- **The stochastic layer belongs in tyche, the deterministic one in the climate domain** (derived here). Cummins et al.'s Kalman-filter likelihood is a linear Gaussian state-space model; tyche already holds filters and Gaussian conditioning, so the fit is tyche's and the layer structure the climate domain's.
- **Ensembles are the product**: a calibrated parameter ensemble (FaIR's posterior, if licensed) carried as data and propagated with tyche's `uncertainty`, so that every downstream number carries an interval.
- **Hector (GPL-3.0) is a cross-check run as a separate program, never linked** into the MIT libraries (derived here).

#### Gaps

- RCMs inherit their parameters from ESMs and observations; they do not resolve regional patterns, precipitation or extremes, which need pattern scaling or emulators (§14).
- Non-CO₂ forcings (aerosols in particular) dominate the uncertainty of historical calibration; aerosol ERF remains uncertain by a factor of about two (AR6, {mem}).
- MAGICC's current licence could not be read from the page; the earlier binary distribution was under a restrictive licence {mem}. Check GitLab before any use.

---

### 3. Carbon-Cycle Boxes Are Fixed by an Impulse Response with a Permanent Fraction, by Carbonate Chemistry and by a Logarithmic Land Sink

#### Takeaway

The atmospheric response to a pulse of CO₂ is well fitted by a sum of exponentials plus a constant: about a fifth of a pulse stays airborne for millennia, because ocean carbonate chemistry saturates and only sediment dissolution and weathering remove it. The Joos et al. multi-model fit is the standard. Process boxes (an atmosphere, a mixed layer with carbonate equilibria, a deep ocean, a land biosphere with CO₂ fertilisation and temperature-dependent respiration) reproduce it and are what Hector and BEAM carry. Cumulative emissions map nearly linearly to warming (the TCRE), which is the most useful single relation for policy, and which an urban carbon budget would use. The infrastructure's `memory_lag` module contains the Joos impulse response; it has no carbonate chemistry and no land sink.

#### Cited Findings

- Joos et al. compared 15 carbon-cycle models of different complexity on a 100 Gt C pulse added to present-day conditions and fitted the multi-model mean airborne fraction as IRF(t) = a₀ + Σᵢ aᵢ exp(−t/τᵢ) with a₀ = 0.2173, a₁ = 0.2240, a₂ = 0.2824, a₃ = 0.2763 and τ = 394.4, 36.54, 4.304 yr (eq. M). These give airborne fractions of 0.60 after 20 yr, 0.41 after 100 yr and 0.24 after 1000 yr, and an integral over 100 yr of 52.4 yr (derived here from the coefficients). {abs} [Joos et al. 2013, Atmos. Chem. Phys. 13:2793–2825 [V]](https://doi.org/10.5194/acp-13-2793-2013)
- Archer et al. compared models of the long tail: 20–35 % of a fossil-fuel pulse remains in the atmosphere after the ocean equilibrates (2–20 kyr), the rest removed by CaCO₃ neutralisation and silicate weathering over 10⁴–10⁵ yr. {abs} [Archer et al. 2009, Annu. Rev. Earth Planet. Sci. 37:117–134 [V]](https://doi.org/10.1146/annurev.earth.031208.100206)
- Matthews et al. showed that warming is nearly proportional to cumulative carbon emissions, independent of the emission path, a carbon–climate response of about 1–2.5 K per 1000 Gt C. {abs} [Matthews et al. 2009, Nature 459:829–832 [V]](https://doi.org/10.1038/nature08047)
- C4MIP and its CMIP6 successor quantify the land and ocean carbon–concentration (β) and carbon–climate (γ) feedbacks; land β and γ differ across models by factors of several, ocean less so. {abs} [Friedlingstein et al. 2006, J. Climate 19:3337–3353 [V]](https://doi.org/10.1175/JCLI3800.1), [Arora et al. 2020, Biogeosciences 17:4173–4222 [V]](https://doi.org/10.5194/bg-17-4173-2020)
- Ocean carbonate chemistry: DIC = [CO₂*] + [HCO₃⁻] + [CO₃²⁻], with equilibrium constants K₀ (Henry), K₁, K₂ depending on temperature, salinity and pressure; the Revelle factor R = (Δp_CO₂/p_CO₂)/(ΔDIC/DIC) ≈ 8–15 rises as DIC rises, which is why ocean uptake weakens (eq. M; the standard text is Zeebe and Wolf-Gladrow 2001, *CO₂ in Seawater* [M]). PyCO2SYS is an open Python implementation of the full marine carbonate system, with the constant sets of CO2SYS. {abs} [Humphreys et al. 2022, Geosci. Model Dev. 15:15–43 [V]](https://doi.org/10.5194/gmd-15-15-2022)
- The land sink in box models is usually NPP = NPP₀(1 + β ln(C/C₀)) with heterotrophic respiration scaled by Q₁₀^{ΔT/10} (eq. M), as in Hector {abs} [Hartin et al. 2015, Geosci. Model Dev. 8:939–955 [V]](https://doi.org/10.5194/gmd-8-939-2015) and MAGICC {abs} [Meinshausen, Raper and Wigley 2011, Atmos. Chem. Phys. 11:1417–1456 [V]](https://doi.org/10.5194/acp-11-1417-2011).

#### Inferences

- **Carbonate chemistry belongs in oceanography's planned `biogeochemistry`, on a TEOS-10 `seawater`** (derived here): the equilibria are chemistry (physis's `chemistry` holds kinetics and equilibria in general), the constants (Lueker, Millero) name seawater. Order: TEOS-10 density and the constants → the carbonate system solved for any two of DIC, alkalinity, pH, p_CO₂, held to PyCO2SYS on a table of cases → a mixed layer–deep ocean box that takes up CO₂ → a land box. Each is small; together they give a BEAM- or Hector-class carbon cycle with mechanistic saturation.
- **The Joos IRF is a fixture, not a model**: its coefficients give exact airborne fractions (above) against which any box carbon cycle can be checked at 20, 100 and 1000 years.
- **The TCRE is the interface to cities** (derived here): an inventory (industrial ecology's `emissions`) times the TCRE's distribution gives a share of warming with its interval.

#### Gaps

- Land carbon is the most uncertain term of the global budget and the one most coupled to vegetation dynamics (Part 1); box models compress it into β and Q₁₀ that are not observable as such.
- The permanent fraction a₀ depends on pulse size and background state; the Joos fit is for a 100 Gt C pulse on a present-day background and should not be applied to very large pulses. {mem}
- Permafrost carbon and its response (the "compost bomb" in `climate::rtipping`) are absent from most RCMs or represented by tuned boxes.
- PyCO2SYS's licence was not checked (GitHub's API limit was reached in this session).

---

### 4. Ocean Box Models Reduce the Atlantic Overturning to a Fold Whose Existence Is Robust and Whose Position Is Not

#### Takeaway

Stommel's two boxes show that a circulation driven by temperature and opposed by salinity has two stable states and a saddle-node in the freshwater forcing; every later box model (Welander's oscillator, Rahmstorf's Atlantic boxes, Cessi's stochastic form, Gnanadesikan's pycnocline, Wood et al.'s five boxes fitted to a GCM) keeps the fold and changes its position, its width and what controls it. Comprehensive models show the hysteresis too, but its width varies from almost nothing to large, and many CMIP models sit on the monostable side because their freshwater transport at 34° S has the wrong sign. Observation-based estimates of when the AMOC might tip span decades to "not this century", and the uncertainty is dominated by model structure, not by data. The infrastructure holds Stommel–Cessi in Berglund and Gentz's form (`climate::overturning`) and an AMOC rate ramp (`climate::rtipping`); it lacks the classic Stommel form with its exact fold at f = 1/4, Welander's oscillator, Rahmstorf's diagnostic of bistability, and any model with geography.

#### Cited Findings

- Stommel's model: two well-mixed boxes exchanging water at a rate proportional to their density difference, q = k(αΔT − βΔS), with temperature and salinity relaxed or forced at the surface; two stable steady states (thermally driven, salinity driven) coexist over a range of forcing. {abs} [Stommel 1961, Tellus 13:224–230 [V]](https://doi.org/10.1111/j.2153-3490.1961.tb00079.x)
- In the limit of fast temperature relaxation (ΔT fixed), with x = βΔS/(αΔT), f = βF/(k(αΔT)²) and time in units of 1/(kαΔT), the salinity equation is dx/dt = f − |1 − x| x (eq. M). The thermal branch (x < 1) satisfies f = x(1 − x) and exists only for f ≤ 1/4, with the stable root x = (1 − √(1 − 4f))/2; the haline branch (x > 1) satisfies f = x(x − 1) and exists for every f > 0. The system is bistable for 0 < f < 1/4, with a saddle-node at f = 1/4, x = 1/2, where the overturning is half its value without freshwater forcing (derived here).
- The infrastructure's form is Cessi's: exchange Q(Δρ) = 1/τ_d + (q/V)Δρ², reduced on its slow manifold to y' = p − y[1 + η²(y − 1)²], with folds y± = 2/3 ± √(η² − 3)/(3η), bistable for η² > 3, and, at Cessi's η² ≈ 7.5, the freshwater interval [0.964, 1.480] (eq. code, `climate/overturning/overturning.hpp`, citing Berglund and Gentz) {txt}. Cessi's original: {abs} [Cessi 1994, J. Phys. Oceanogr. 24:1911–1920 [V]](https://doi.org/10.1175/1520-0485%281994%29024%3C1911:ASBMOS%3E2.0.CO%3B2).
- Welander's heat–salt model with convective mixing switched on when the upper box becomes denser than the lower gives self-sustained relaxation oscillations ("flip-flops") between convecting and non-convecting states. {abs} [Welander 1982, Dyn. Atmos. Oceans 6:233–242 [V]](https://doi.org/10.1016/0377-0265%2882%2990030-6)
- Rahmstorf's Atlantic box model gives the critical freshwater forcing explicitly and identifies the freshwater transport by the overturning across the Atlantic's southern boundary as the sign that separates monostable from bistable regimes; when the overturning exports freshwater from the Atlantic, the basin is bistable. {abs} [Rahmstorf 1996, Clim. Dyn. 12:799–811 [V]](https://doi.org/10.1007/s003820050144)
- An intercomparison of eleven models of intermediate complexity found hysteresis in all of them, but with widths and positions of the present climate relative to the folds that differ widely. {abs} [Rahmstorf et al. 2005, Geophys. Res. Lett. 32 [V]](https://doi.org/10.1029/2005GL023655)
- Gnanadesikan's model sets the pycnocline depth by a balance of Southern Ocean Ekman transport, eddy return flow, low-latitude diapycnal upwelling and northern sinking, so that the overturning depends on Southern Ocean winds as well as on buoyancy forcing. {abs} [Gnanadesikan 1999, Science 283:2077–2079 [V]](https://doi.org/10.1126/science.283.5410.2077)
- Wood et al. fitted a five-box model to a GCM (FAMOUS) and used it to map the freshwater-forcing thresholds in terms of observable quantities. {abs} [Wood et al. 2019, Clim. Dyn. 53:6815–6834 [V]](https://doi.org/10.1007/s00382-019-04956-1)
- The review of Weijer et al. synthesises the evidence: AMOC bistability exists in models from boxes to GCMs; the freshwater transport indicator suggests bistability in observations; many CMIP models have biased salinity that makes them too stable. {abs} [Weijer et al. 2019, J. Geophys. Res. Oceans 124:5336–5375 [V]](https://doi.org/10.1029/2019JC015083)
- From an SST fingerprint, Caesar et al. inferred a weakening of about 15 % since the mid-twentieth century {abs} [Caesar et al. 2018, Nature 556:191–196 [V]](https://doi.org/10.1038/s41586-018-0006-5); Boers found early-warning signals (rising variance and restoring-rate estimates) in eight AMOC indices {abs} [Boers 2021, Nat. Clim. Change 11:680–688 [V]](https://doi.org/10.1038/s41558-021-01097-4); Ditlevsen and Ditlevsen fitted a stochastic fold normal form to an SST index and estimated a collapse window centred in mid-century {abs} [Ditlevsen and Ditlevsen 2023, Nat. Commun. 14 [V]](https://doi.org/10.1038/s41467-023-39810-w); van Westen et al. found a collapse in CESM under slowly increasing freshwater forcing and proposed the minimum of the overturning's freshwater transport as a physics-based early-warning signal {abs} [van Westen, Kliphuis and Dijkstra 2024, Sci. Adv. 10:eadk1189 [V]](https://doi.org/10.1126/sciadv.adk1189). Ben-Yami et al. showed that uncertainties in the data, the model assumptions and the fingerprints are too large for tipping times to be predicted from historical data {abs} [Ben-Yami et al. 2024, Sci. Adv. 10:eadl4841 [V]](https://doi.org/10.1126/sciadv.adl4841).

#### Inferences

- **Add Stommel's original and its fixed-temperature limit to `climate::overturning`** (derived here), with the exact fold f = 1/4, the half-strength overturning at the fold, and the haline branch, as the first-taught case beside Cessi's. Then Welander's oscillator (a hybrid system with a switch: kinesis's systems with events already hold this class), then Rahmstorf's four-box Atlantic with its freshwater-transport diagnostic.
- **Every AMOC tipping claim should pass through kinesis's three-valued `transitions` verdicts**, which already make Ben-Yami et al.'s point.

#### Gaps

- No box model can say where the real AMOC sits relative to its fold; that depends on salinity biases that GCMs have not resolved. {abs} [Weijer et al. 2019, J. Geophys. Res. Oceans 124:5336–5375 [V]](https://doi.org/10.1029/2019JC015083)
- Box models omit wind-driven gyres, eddies and Southern Ocean dynamics except as parameters; Gnanadesikan's adds the last only as a closure.
- Collapse timing from statistics on short records is contested; the fingerprints themselves (SST in the subpolar gyre) respond to other processes.
- Stommel's fixed-temperature nondimensional form above was derived here from the model's structure, not checked against the 1961 paper's notation.

---

### 5. ENSO Is Captured by Low-Order Oscillators with Closed-Form Periods, While Its Diversity and Irregularity Need Noise, Seasonality and Intermediate Models

#### Takeaway

Two conceptual mechanisms explain the El Niño–Southern Oscillation's few-year period: the recharge and discharge of equatorial heat content (Jin's recharge oscillator) and the delayed negative feedback of reflected Rossby waves (the Suarez–Schopf and Battisti–Hirst delayed oscillators). Both are two-variable or delay models whose linear periods are closed-form. Irregularity comes from noise and from the annual cycle (frequency locking, the "devil's staircase"); diversity of events (central versus eastern Pacific) needs spatial structure. The Zebiak–Cane intermediate model made the first dynamical ENSO forecasts. The infrastructure has the Suarez–Schopf delayed oscillator inside `climate::memory_lag`, on klimax's delay solver; it lacks the recharge oscillator, any linear inverse model, and any model with spatial structure.

#### Cited Findings

- Jin's recharge oscillator couples eastern Pacific SST anomaly T and western Pacific thermocline depth anomaly h: dT/dt = RT + γh, dh/dt = −rh − αbT, with R = γb − c the Bjerknes growth rate minus damping (eq. M). {abs} [Jin 1997a, J. Atmos. Sci. 54:811–829 [V]](https://doi.org/10.1175/1520-0469%281997%29054%3C0811:AEORPF%3E2.0.CO%3B2), [Jin 1997b, J. Atmos. Sci. 54:830–847 [V]](https://doi.org/10.1175/1520-0469%281997%29054%3C0830:AEORPF%3E2.0.CO%3B2)
- Its eigenvalues are (R − r)/2 ± √((R + r)²/4 − αbγ), so it oscillates when αbγ > (R + r)²/4, with frequency √(αbγ − (R + r)²/4), and is neutral when R = r (derived here). With the commonly used nondimensional parameters c = 1, γ = 0.75, r = 0.25, α = 0.125, b = 2.5μ and time unit two months (eq. M; {mem}), neutrality falls at μ = 2/3 and the period is about 41 months (derived here).
- Burgers et al. fitted the recharge oscillator to observed SST and warm-water volume: a damped oscillator with a period of about four years. {mem} [Burgers, Jin and van Oldenborgh 2005, Geophys. Res. Lett. 32 [V]](https://doi.org/10.1029/2005GL022951)
- The delayed oscillator: dT/dt = T − T³ − αT(t − δ) (Suarez and Schopf, nondimensional, α < 1) {abs} [Suarez and Schopf 1988, J. Atmos. Sci. 45:3283–3287 [V]](https://doi.org/10.1175/1520-0469%281988%29045%3C3283:ADAOFE%3E2.0.CO%3B2); Battisti and Hirst derived a dimensional analogue from a coupled model and showed how the basic state and ocean geometry set the period {abs} [Battisti and Hirst 1989, J. Atmos. Sci. 46:1687–1712 [V]](https://doi.org/10.1175/1520-0469%281989%29046%3C1687:IVIATA%3E2.0.CO%3B2).
- The linear delay equation x' = ax − bx(t − τ) with b > |a| loses stability by a Hopf bifurcation at τ_c = arccos(a/b)/√(b² − a²), with angular frequency √(b² − a²) (standard; derived here). Linearising Suarez–Schopf about T* = √(1 − α) gives a = 3α − 2, b = α; for α = 0.75 the onset is at δ_c = 1.741 with period 8.89 nondimensional units (derived here). `climate::memory_lag` states that it finds "the exact delay-Hopf threshold" for this oscillator {txt}, so these numbers are a direct check.
- The Zebiak–Cane model (shallow-water ocean and Gill-type atmosphere for anomalies on an equatorial β-plane, with a thermocline feedback on SST) produced self-sustained ENSO-like oscillations and was the basis of the first successful ENSO forecasts. {abs} [Zebiak and Cane 1987, Mon. Weather Rev. 115:2262–2278 [V]](https://doi.org/10.1175/1520-0493%281987%29115%3C2262:AMENO%3E2.0.CO%3B2)
- Jin, Neelin and Ghil showed that a coupled model forced by the annual cycle locks to subharmonics in a devil's staircase and becomes chaotic by overlapping resonances, an explanation of ENSO's irregularity without noise. {abs} [Jin, Neelin and Ghil 1994, Science 264:70–72 [V]](https://doi.org/10.1126/science.264.5155.70)
- A linear inverse model (dx/dt = Lx + ξ, L estimated from lagged covariances) reproduces tropical SST anomaly growth by non-normal transient amplification and remains a competitive ENSO forecast baseline. {abs} [Penland and Sardeshmukh 1995, J. Climate 8:1999–2024 [V]](https://doi.org/10.1175/1520-0442%281995%29008%3C1999:TOGOTS%3E2.0.CO%3B2)
- Timmermann et al. review ENSO's complexity: diversity of spatial patterns, asymmetry of El Niño and La Niña, decadal modulation, and the open question of ENSO's response to warming. {abs} [Timmermann et al. 2018, Nature 559:535–545 [V]](https://doi.org/10.1038/s41586-018-0252-6)

#### Inferences

- **A recharge oscillator module** (`climate::variability`, planned in the README) should hold the two-variable linear and nonlinear forms, with the closed-form eigenvalues as a check, and a stochastic version driven by red or multiplicative noise (state-dependent noise, westerly wind bursts) through kinesis's stochastic differentials (Euler–Maruyama and Milstein are there).
- **The delayed oscillator should move from `memory_lag` into `variability`**, on klimax's delay solver.
- **A linear inverse model is general and belongs in tyche** (derived here): it is a continuous-time vector autoregression estimated from lag-0 and lag-τ covariances, L = τ⁻¹ log(C(τ)C(0)⁻¹), whose noise covariance follows from the fluctuation–dissipation relation; tyche holds VARs, kinesis holds linear operators in `induction`. The climate domain would supply the EOF truncation of SST.
- **Zebiak–Cane later**: it needs an equatorial β-plane shallow-water solver and climatologies from the already registered OISST and NCEP-R1 products.

#### Gaps

- Conceptual ENSO models are tuned to observed periods; none predicts ENSO's response to warming, where CMIP models disagree. {abs} [Timmermann et al. 2018, Nature 559:535–545 [V]](https://doi.org/10.1038/s41586-018-0252-6)
- The recharge-oscillator parameter set above is from memory and should be checked against Jin (1997a) before it becomes a fixture.
- The relative roles of noise, nonlinearity and seasonal locking in ENSO's irregularity are not settled.

---

### 6. Hasselmann's Stochastic Model Is the Null Hypothesis of Climate Variability, and Low-Order Models of the Atmosphere and the Monsoon Show Thresholds That Comprehensive Models May Lack

#### Takeaway

Hasselmann's model, a slow variable integrating fast weather noise, explains red spectra in SST and is the null against which signals and early warnings are tested; it is an Ornstein–Uhlenbeck process with exact moments. Lorenz's 1984 model is the standard three-variable caricature of the mid-latitude jet and eddies, used to test coupled atmosphere–ocean toy systems and data assimilation. Conceptual monsoon models with a moisture–advection feedback have a saddle-node threshold; a GCM study found the monsoon's response to forcing nearly linear instead, which makes the monsoon the clearest case where a conceptual threshold may be an artefact. The infrastructure has the OU process implicitly (kinesis's `transitions` fits stationary linear nulls) and Lorenz-63 in kinesis's catalogue; it lacks Lorenz-84 and any monsoon model.

#### Cited Findings

- Hasselmann proposed that slow climate components integrate short-time-scale weather forcing as a random walk limited by feedback, giving red spectra; in its linear form dT/dt = −λT + ξ(t) with white ξ of spectral density Q, the spectrum is S(ω) = Q/(λ² + ω²) and the stationary variance Q/(2λ) (eq. M). {abs} [Hasselmann 1976, Tellus 28:473–485 [V]](https://doi.org/10.1111/j.2153-3490.1976.tb00696.x)
- Frankignoul and Hasselmann reproduced mid-latitude SST spectra with it, with damping times of months. {abs} [Frankignoul and Hasselmann 1977, Tellus 29:289–305 [V]](https://doi.org/10.1111/j.2153-3490.1977.tb00740.x)
- Lorenz's 1984 model: dx/dt = −y² − z² − ax + aF, dy/dt = xy − bxz − y + G, dz/dt = bxy + xz − z, with the standard chaotic parameters a = 0.25, b = 4, F = 8, G = 1 (eq. M); x is the strength of the westerly jet, y and z the amplitudes of a travelling eddy. {abs} [Lorenz 1984, Tellus A 36:98–110 [V]](https://doi.org/10.3402/tellusa.v36i2.11473)
- Zickfeld et al.'s box model of the Indian monsoon, with a moisture–advection feedback, has a saddle-node: below a threshold in planetary albedo or insolation the monsoon circulation cannot be sustained. {abs} [Zickfeld et al. 2005, Geophys. Res. Lett. 32 [V]](https://doi.org/10.1029/2005GL022771) Levermann et al. reduced it to a single equation showing the threshold's origin {abs} [Levermann et al. 2009, Proc. Natl. Acad. Sci. 106:20572–20577 [V]](https://doi.org/10.1073/pnas.0901414106).
- Boos and Storelvmo found the mean monsoon strength in a GCM responds nearly linearly to a wide range of radiative forcings, with no threshold, arguing that the box models' threshold arises from omitted terms of the energy budget. {abs} [Boos and Storelvmo 2016, PNAS 113:1510–1515 [V]](https://doi.org/10.1073/pnas.1517143113)
- Ghil and Lucarini review climate variability as a problem of nonequilibrium statistical mechanics and dynamical systems (response theory, pullback attractors, the hierarchy of models). {abs} [Ghil and Lucarini 2020, Rev. Mod. Phys. 92 [V]](https://doi.org/10.1103/RevModPhys.92.035002)

#### Inferences

- **Add Lorenz-84 to kinesis's catalogue** (it is a three-component flow, the catalogue's own category), with its source; a coupled Lorenz-84–ocean box toy (an atmosphere driving a slow Stommel ocean) is the smallest test of `kinesis::coupling` across time scales (derived here).
- **Hasselmann's model is already the null of `kinesis::transitions` and of `climate::attribution`'s AR(1) noise**; the climate domain should state that identity in its theory note, with the exact spectrum as a check of any spectral estimator (tyche's multitaper spectra, calx's `signal`).
- **The monsoon is a negative control** (derived here): a conceptual model with a threshold (Zickfeld) and a GCM without one (Boos and Storelvmo) is exactly the case where `kinesis::transitions` must not report a fold from a record that does not show slowing. A monsoon box model belongs in `climate::variability`, labelled with the dispute.

#### Gaps

- Whether monsoons have thresholds in nature is disputed; palaeorecords of abrupt monsoon shifts are read both ways {abs} [Boos and Storelvmo 2016, PNAS 113:1510–1515 [V]](https://doi.org/10.1073/pnas.1517143113), [Levermann et al. 2009, Proc. Natl. Acad. Sci. 106:20572–20577 [V]](https://doi.org/10.1073/pnas.0901414106).
- Hasselmann's model assumes white forcing and linear damping; multiplicative (state-dependent) noise changes skewness and extremes, and the fluctuation–dissipation relation it implies fails for some modes.
- Lorenz-84's parameter set and equations are given from memory (eq. M) and should be checked against the paper.

---


### 7. Sea-Ice Models Run from a Seasonally Forced Column with a Disputed Bifurcation to a Thickness Distribution Advected by Ice Dynamics, and the Infrastructure Holds None of Them

#### Takeaway

Sea ice matters through a growth rate that falls with thickness (stabilising), an albedo that amplifies loss, and a thickness distribution, moved and ridged by the wind, that sets the open water. Conceptual models resolve the first two in a seasonally forced column and ask whether summer Arctic ice has a tipping point. The answer is model-dependent, and the weight of evidence is now that summer loss is reversible and closely proportional to cumulative emissions. Comprehensive models resolve all three with a thickness distribution. The infrastructure has no sea ice at all: the README places it in a planned cryosphere domain (field, on geodesy, priority 3.4).

#### Cited Findings

- Maykut and Untersteiner built the first one-dimensional thermodynamic model of perennial Arctic ice, with brine pockets storing latent heat, snow and seasonal forcing; it gave an equilibrium thickness of about 3 m and a strong sensitivity to the ocean heat flux and to albedo. {abs} [Maykut and Untersteiner 1971, J. Geophys. Res. 76:1550–1575 [V]](https://doi.org/10.1029/JC076i006p01550)
- Semtner reduced it to a "zero-layer" and a three-layer model cheap enough for climate models; the zero-layer model, with a linear temperature profile and no heat capacity, is still the default in many reduced models. {abs} [Semtner 1976, J. Phys. Oceanogr. 6:379–389 [V]](https://doi.org/10.1175/1520-0485%281976%29006%3C0379:AMFTTG%3E2.0.CO%3B2)
- Thorndike et al. introduced the ice thickness distribution g(h), the fraction of area with thickness in (h, h + dh), obeying ∂g/∂t = −∇·(g**u**) − ∂(fg)/∂h + ψ, with f(h) the thermodynamic growth rate and ψ the redistribution by ridging and opening (eq. M). {abs} [Thorndike et al. 1975, J. Geophys. Res. 80:4501–4513 [V]](https://doi.org/10.1029/JC080i033p04501)
- Thorndike's toy model links the growth rate to the longwave balance and gives an equilibrium thickness and its sensitivity in closed form, the simplest model with a thickness–growth feedback. {abs} [Thorndike 1992, J. Geophys. Res. Oceans 97:9401–9410 [V]](https://doi.org/10.1029/92JC00695)
- Eisenman and Wettlaufer wrote a column model in one variable, the energy per unit area E (sensible heat of the mixed layer when E > 0, latent deficit of the ice, h = −E/L_i, when E < 0), seasonally forced. In it the loss of perennial ice is smooth, and a bifurcation appears only at the loss of winter ice, where the ice–albedo feedback is no longer opposed by the thickness–growth feedback. {abs} [Eisenman and Wettlaufer 2009, Proc. Natl. Acad. Sci. 106:28–32 [V]](https://doi.org/10.1073/pnas.0806887106)
- Eisenman showed that the bifurcation structure of such models depends on how the albedo is smoothed across the ice edge and on the representation of the seasonal cycle. {abs} [Eisenman 2012, J. Geophys. Res. Atmos. 117 [V]](https://doi.org/10.1029/2011JD016164); Wagner and Eisenman (§1) found that the bistability vanishes when meridional transport and the seasons are both resolved. {abs} [Wagner and Eisenman 2015, J. Climate 28:3998–4014 [V]](https://doi.org/10.1175/JCLI-D-14-00654.1)
- Notz argued from models and physics that summer Arctic sea-ice loss has no tipping point, while the loss of winter ice and of ice sheets may. {abs} [Notz 2009, Proc. Natl. Acad. Sci. 106:20590–20595 [V]](https://doi.org/10.1073/pnas.0902356106)
- Notz and Stroeve found that September Arctic sea-ice area has fallen linearly with cumulative CO₂ emissions, about 3 m² per tonne, which implies reversibility and makes the remaining budget to an ice-free September a matter of emissions, not of a threshold. {abs} [Notz and Stroeve 2016, Science 354:747–750 [V]](https://doi.org/10.1126/science.aag2345)
- The SIMIP community found that CMIP6 models simulate the observed loss better than CMIP5 but still struggle to match area and sensitivity together; most project practically ice-free Septembers (below 10⁶ km²) before 2050 in many scenarios. {mem} [SIMIP Community (Notz et al.) 2020, Geophys. Res. Lett. 47 [V]](https://doi.org/10.1029/2019GL086749)
- Eisenman, Untersteiner and Wettlaufer showed that GCMs simulated plausible Arctic ice while carrying longwave cloud biases far larger than the forcing that would melt it, compensated by tuning; a good present-day sea-ice simulation is therefore no evidence of a good sensitivity. {abs} [Eisenman, Untersteiner and Wettlaufer 2007, Geophys. Res. Lett. 34 [V]](https://doi.org/10.1029/2007GL029914)
- The CICE Consortium's CICE and Icepack (github.com/CICE-Consortium) are the community sea-ice models with thickness categories, mushy-layer thermodynamics and elastic–viscous–plastic dynamics; GitHub reports their licence as unrecognised (NOASSERTION), and it was not read. [S]

#### Inferences

- **Stefan's law is the smallest fixture** (derived here): for ice of conductivity k_i growing on water at the freezing point under a surface held at T_s, h² = h₀² + (2k_i/(ρ_i L_f)) ∫(T_f − T_s) dt. With k_i = 2.03 W m⁻¹ K⁻¹, ρ_i = 917 kg m⁻³, L_f = 3.34 × 10⁵ J kg⁻¹ and 4000 freezing degree-days, h = 2.14 m from h₀ = 0. Lebedev's empirical law h = 1.33 FDD^0.58 cm (eq. M) gives 1.63 m for the same winter. The difference (snow insulation, ocean heat) is what the Maykut–Untersteiner model adds.
- **The Eisenman–Wettlaufer column belongs in kinesis's catalogue** as a periodically forced flow (`kinesis` holds Floquet multipliers through physis). Its annual Poincaré map and the fold of its periodic orbit are a direct test of `kinesis::transitions` on a non-autonomous system with a seasonal cycle, which no present check covers (derived here).
- **The proportionality of ice area to cumulative emissions is a check for `climate::memory_lag`**: any reduced model claiming to carry the cryosphere should reproduce about 3 m² t⁻¹ over 1953–2015 when driven by historical emissions. As it is, `memory_lag`'s cryosphere is a single relaxing anomaly I, not sea ice (derived here).
- **Placement.** Sea-ice thermodynamics names the Earth's ice and belongs to the planned cryosphere domain; the thickness distribution is a transport equation in a non-spatial coordinate (h) and needs only physis's conservative transport (`continuum`'s kinematic waves) and kinesis's `balance`; the elastic–viscous–plastic rheology is continuum mechanics and belongs in physis.

#### Gaps

- Whether the loss of winter Arctic ice has a bifurcation remains model-dependent; observations cannot test it before it happens.
- Snow on sea ice, melt ponds and floe-size distributions are the main structural uncertainties of the column models and are absent from the conceptual ones.
- Antarctic sea ice, which grew until 2015 and then fell sharply, is not explained by any conceptual model surveyed here.
- The SIMIP projection is from memory.

---

### 8. Ice-Sheet Dynamics Rests on Glen's Law and the Shallow-Ice Approximation, Whose Exact Solutions Make Verification Possible, While the Marine Instability Makes Projections Depend on the Grounding Line

#### Takeaway

An ice sheet is a shear-thinning fluid on a deformable bed. Under the shallow-ice approximation (SIA) the thickness obeys a degenerate nonlinear diffusion equation with exact similarity solutions (Halfar) and exact manufactured solutions with thermocoupling (Bueler et al.), so that a solver can be verified, not only compared. Fast ice streams and floating shelves need membrane stresses (the shallow-shelf approximation, SSA). Where the bed deepens inland, the grounding-line flux grows steeply with depth (Schoof), so the grounding line has no stable position on a retrograde bed: the marine ice-sheet instability. The infrastructure holds no ice-sheet model; `climate::memory_lag` has a scalar cryosphere anomaly with a millennial time constant.

#### Cited Findings

- Glen established from laboratory creep tests that ice deforms as ε̇ = Aτⁿ, n ≈ 3, with A depending on temperature; it is the constitutive law of every ice-sheet model. {abs} [Glen 1955, Proc. R. Soc. Lond. A 228:519–538 [V]](https://doi.org/10.1098/rspa.1955.0066)
- Under the SIA the thickness H obeys ∂H/∂t = ∇·(D∇s) + M, with surface s = b + H, accumulation M and D = 2A(ρg)ⁿ H^{n+2} |∇s|^{n−1}/(n + 2) (eq. M); the equation degenerates where H → 0 and where ∇s → 0.
- Halfar found the similarity solution for a dome on a flat bed without accumulation: for n = 3, H(r, t) = H₀ (t₀/t)^{1/9} [1 − ((t₀/t)^{1/18} r/R₀)^{4/3}]^{3/7} (eq. M; the exponents 1/9, 1/18, 4/3 and 3/7 re-derived here from the scaling of the equation). {abs} [Halfar 1981, J. Geophys. Res. Oceans 86:11065–11072 [V]](https://doi.org/10.1029/JC086iC11p11065)
- Bueler et al. gave exact solutions of the isothermal SIA (including Halfar's as a test) and then of the thermocoupled SIA, with which a model's error can be measured against the truth and its convergence rate found. {abs} [Bueler et al. 2005, J. Glaciol. 51:291–306 [V]](https://doi.org/10.3189/172756505781829449); [Bueler et al. 2007, J. Glaciol. 53:499–516 [V]](https://doi.org/10.3189/002214307783258396)
- The EISMINT intercomparison set benchmark experiments for three-dimensional thermomechanical ice-sheet models; models agreed on geometry and differed in basal temperature and in the "spokes" of cold ice that thermomechanical coupling can produce. {abs} [Huybrechts et al. 1996, Ann. Glaciol. 23:1–12 [V]](https://doi.org/10.3189/S0260305500013197)
- Weertman argued that a marine ice sheet on a bed sloping down inland cannot be stable. {abs} [Weertman 1974, J. Glaciol. 13:3–11 [V]](https://doi.org/10.3189/S0022143000023327); Schoof proved by boundary-layer analysis that the grounding-line flux is q = [A(ρ_i g)^{n+1}(1 − ρ_i/ρ_w)ⁿ/(4ⁿC)]^{1/(m+1)} h_g^{(m+n+3)/(m+1)} for a sliding law with exponent m and coefficient C (eq. M), so that steady grounding lines on retrograde beds are unstable and hysteresis follows. {abs} [Schoof 2007, J. Geophys. Res. Earth Surf. 112 [V]](https://doi.org/10.1029/2006JF000664) With m = 1/3, n = 3 the exponent of h_g is 4.75 (derived here).
- MISMIP showed that models with coarse grids or without membrane stresses at the grounding line did not reproduce the analytic reversibility; resolution of a few hundred metres near the grounding line, or sub-grid interpolation, is needed. {abs} [Pattyn et al. 2012, The Cryosphere 6:573–588 [V]](https://doi.org/10.5194/tc-6-573-2012)
- Oerlemans built a vertically integrated ice-sheet model with isostatic bedrock and showed that the bedrock's delayed response can give internal oscillations of glacial length. {abs} [Oerlemans 1981, Tellus 33:1–11 [V]](https://doi.org/10.1111/j.2153-3490.1981.tb01726.x)
- PISM combines the SIA and the SSA as a hybrid ("sliding law + SIA") on a regular grid, with an enthalpy formulation; PISM-PIK adds calving, a sub-grid grounding line and a parametrisation of shelves for Antarctica. {abs} [Bueler and Brown 2009, J. Geophys. Res. Earth Surf. 114 [V]](https://doi.org/10.1029/2008JF001179); [Winkelmann et al. 2011, The Cryosphere 5:715–726 [V]](https://doi.org/10.5194/tc-5-715-2011) PISM is open source under GPL-3.0 ([github.com/pism/pism](https://github.com/pism/pism), GPL-3.0 [V]).
- Robinson, Calov and Ganopolski found the Greenland ice sheet multistable, with a threshold for its loss at a global warming of about 1.6 K (range 0.8–3.2 K). {abs} [Robinson, Calov and Ganopolski 2012, Nat. Clim. Change 2:429–432 [V]](https://doi.org/10.1038/nclimate1449)
- Garbe et al. traced the Antarctic ice sheet's hysteresis with PISM: West Antarctica is lost beyond about 2 K of sustained warming, and the loss is not reversed by cooling to preindustrial temperature. {mem} [Garbe et al. 2020, Nature 585:538–544 [V]](https://doi.org/10.1038/s41586-020-2727-5)
- DeConto and Pollard added hydrofracture and ice-cliff failure (the marine ice-cliff instability) and projected a much larger Antarctic contribution; the mechanism and its calibration are disputed. {abs} [DeConto and Pollard 2016, Nature 531:591–597 [V]](https://doi.org/10.1038/nature17145)
- ISMIP6's Antarctic projections for 2100 span both signs under high emissions, dominated by ocean melt; Greenland's are a few to about fifteen centimetres. {mem} [Seroussi et al. 2020, The Cryosphere 14:3033–3070 [V]](https://doi.org/10.5194/tc-14-3033-2020); [Goelzer et al. 2020, The Cryosphere 14:3071–3096 [V]](https://doi.org/10.5194/tc-14-3071-2020) Edwards et al. emulated them statistically. {abs} [Edwards et al. 2021, Nature 593:74–82 [V]](https://doi.org/10.1038/s41586-021-03302-y)

#### Inferences

- **Halfar's dome is the fixture for any nonlinear diffusion solver in the infrastructure**, not only for ice (derived here). Its volume is conserved exactly, its radius grows as t^{1/18}, its central thickness falls as t^{−1/9}; a finite-volume solver on kinesis's `balance` graph of cells, or physis's `continuum`, should reproduce these exponents and Bueler et al.'s convergence rates.
- **Two steady profiles give closed-form checks** (derived here). Nye's perfectly plastic profile H = √(2τ₀(L − x)/(ρ_i g)) (eq. M) with τ₀ = 100 kPa, ρ_i = 910 kg m⁻³ and L − x = 1000 km gives H = 4.73 km at the divide, the order of the East Antarctic summit. Vialov's profile for uniform accumulation, H = H₀[1 − (r/L)^{(n+1)/n}]^{n/(2n+2)} (eq. M), has exponents 4/3 and 3/8 for n = 3.
- **Schoof's flux makes a one-dimensional marine ice-sheet model a fold problem.** A flowline model with Schoof's grounding-line condition reduces to an algebraic balance of accumulation and flux, whose folds on an overdeepened bed are exact; it is the natural fourth canonical example for `kinesis::transitions` beside the energy balance, the overturning and the compost bomb (derived here).
- **Placement.** Glen's law, the SIA and the SSA are continuum mechanics of a power-law fluid and belong in physis (`continuum`); the beds, the climate forcing, calving and the ice sheets themselves name the Earth and belong in the planned cryosphere domain. PISM's GPL-3.0 licence forbids linking it into the MIT libraries; it could run as a separate program behind a file interface.

#### Gaps

- Basal sliding laws (Weertman, Coulomb, regularised Coulomb) and ocean-induced melting are the largest uncertainties and are not constrained by theory.
- The marine ice-cliff instability is neither confirmed nor excluded by observations.
- Garbe et al.'s thresholds and the ISMIP6 ranges are from memory.
- The coupling of ice sheets to the solid Earth (glacial isostatic adjustment, which the geophysics domain's PREM could support) is not surveyed here.

---

### 9. Orbital Forcing Is Computable to Myr from Published Series, and Glacial Cycles Are Modelled as Forced Relaxation Oscillators Whose Phase Is Paced, Not Determined, by Insolation

#### Takeaway

Eccentricity (about 100 and 400 kyr), obliquity (41 kyr) and precession (19–23 kyr) vary predictably. Berger's trigonometric series give them to about a million years; Laskar's numerical solutions give them to about 50 Myr, beyond which the chaos of the inner Solar System forbids a deterministic solution. From them, daily insolation at any latitude and day follows from spherical trigonometry. The late Pleistocene's 100-kyr glacial cycles are not a linear response to insolation, which has little power at 100 kyr. Conceptual models make them a relaxation oscillation, or a sequence of threshold transitions, whose timing insolation paces. The infrastructure has no orbital elements beyond DE440's 1849–2150, and no insolation function.

#### Cited Findings

- Hays, Imbrie and Shackleton found spectral peaks near 23, 42 and 100 kyr in deep-sea δ¹⁸O and radiolarian records, the "pacemaker" evidence for Milankovitch forcing. {abs} [Hays, Imbrie and Shackleton 1976, Science 194:1121–1132 [V]](https://doi.org/10.1126/science.194.4270.1121)
- Berger gave trigonometric series for eccentricity, obliquity and the longitude of perihelion, with insolation over the last million years. {abs} [Berger 1978, J. Atmos. Sci. 35:2362–2367 [V]](https://doi.org/10.1175/1520-0469%281978%29035%3C2362:LTVODI%3E2.0.CO%3B2) Berger and Loutre extended them over 10 Myr. {abs} [Berger and Loutre 1991, Quat. Sci. Rev. 10:297–317 [V]](https://doi.org/10.1016/0277-3791%2891%2990033-Q)
- Laskar et al.'s La2004 solution is accurate to about 40–50 Myr {abs} [Laskar et al. 2004, Astron. Astrophys. 428:261–285 [V]](https://doi.org/10.1051/0004-6361:20041335); chaos in the inner Solar System limits any solution to about 50–60 Myr (La2010). {abs} [Laskar et al. 2011, Astron. Astrophys. 532:A89 [V]](https://doi.org/10.1051/0004-6361/201116836)
- Daily mean insolation at the top of the atmosphere is Q̄ = (S₀/π)(1 + e cos(λ − ϖ))²/(1 − e²)² [h₀ sin φ sin δ + cos φ cos δ sin h₀], with cos h₀ = −tan φ tan δ (h₀ = π in polar day, 0 in polar night) and sin δ = sin ε sin λ, λ the true solar longitude and ϖ the longitude of perihelion measured from the moving equinox (eq. M).
- Imbrie and Imbrie modelled ice volume as dV/dt = (x − V)/T_m with T_m = T_mean(1 ∓ b) for growth and decay, b = 0.6, T_mean = 17 kyr, x summer insolation; it fits the last 150 kyr well but leaves the 100-kyr power unexplained (eq. M). {abs} [Imbrie and Imbrie 1980, Science 207:943–953 [V]](https://doi.org/10.1126/science.207.4434.943)
- Saltzman and Maasch built a three-variable model of global ice, atmospheric CO₂ and deep-ocean state with a slowly declining CO₂ forcing; a Hopf bifurcation gives a free 100-kyr oscillation and reproduces the mid-Pleistocene transition from 41-kyr to 100-kyr cycles. {abs} [Saltzman and Maasch 1990, Trans. R. Soc. Edinb. Earth Sci. 81:315–325 [V]](https://doi.org/10.1017/S0263593300020824); [Saltzman and Maasch 1991, Clim. Dyn. 5:201–210 [V]](https://doi.org/10.1007/BF00210005)
- Paillard's model of three regimes (interglacial, mild glacial, full glacial) with threshold transitions on insolation and ice volume reproduces the timing of the last million years' terminations. {abs} [Paillard 1998, Nature 391:378–381 [V]](https://doi.org/10.1038/34891) Paillard and Parrenin made the thresholds physical through Antarctic ice and deep-water formation. {abs} [Paillard and Parrenin 2004, Earth Planet. Sci. Lett. 227:263–271 [V]](https://doi.org/10.1016/j.epsl.2004.08.023)
- Crucifix reviewed the conceptual models as oscillators, relaxation oscillators and excitable systems; insolation can synchronise or pace them, and models of quite different physics give similar fits, so that the fit of a conceptual model is weak evidence for its mechanism. {abs} [Crucifix 2012, Phil. Trans. R. Soc. A 370:1140–1165 [V]](https://doi.org/10.1098/rsta.2011.0315)
- Ganopolski and Calov reproduced the 100-kyr cycles in CLIMBER-2 with ice sheets, the terminations needing CO₂ feedback and dust on snow. {abs} [Ganopolski and Calov 2011, Clim. Past 7:1415–1425 [V]](https://doi.org/10.5194/cp-7-1415-2011) Ganopolski, Winkelmann and Schellnhuber found a critical relation between summer insolation and CO₂ for glacial inception, from which they argued the next inception is postponed by at least 50 kyr under natural CO₂ and by far longer under anthropogenic emissions. {abs} [Ganopolski, Winkelmann and Schellnhuber 2016, Nature 529:200–203 [V]](https://doi.org/10.1038/nature16494)
- The LR04 stack averages 57 benthic δ¹⁸O records over 5.3 Myr on an age model tuned to a simple ice model. {abs} [Lisiecki and Raymo 2005, Paleoceanography 20 [V]](https://doi.org/10.1029/2004PA001071) Westerhold et al.'s CENOGRID gives an astronomically dated benthic record over 66 Myr. {abs} [Westerhold et al. 2020, Science 369:1383–1387 [V]](https://doi.org/10.1126/science.aba6853)
- The EPICA Dome C core gave eight glacial cycles (740 kyr), later 800 kyr of temperature and of CO₂; Bereiter et al. revised the CO₂ composite. {abs} [EPICA community members 2004, Nature 429:623–628 [V]](https://doi.org/10.1038/nature02599); [Jouzel et al. 2007, Science 317:793–796 [V]](https://doi.org/10.1126/science.1141038); [Lüthi et al. 2008, Nature 453:379–382 [V]](https://doi.org/10.1038/nature06949); [Bereiter et al. 2015, Geophys. Res. Lett. 42:542–549 [V]](https://doi.org/10.1002/2014GL061957)

#### Inferences

- **Insolation has exact fixtures** (derived here). For a circular orbit (e = 0) at an equinox (δ = 0), the equator receives S₀/π = 433.2 W m⁻² for S₀ = 1361 W m⁻². At a pole at the solstice (δ = ε = 23.44°, polar day, h₀ = π) it receives S₀ sin ε = 541.4 W m⁻², more than the equator. Averaging max(sin ε sin λ, 0) over a circular orbit gives the pole's annual mean S₀ sin ε/π = 172.3 W m⁻², exactly. Cases with e > 0 are checked best numerically against climlab's implementation (MIT), which follows Berger 1978.
- **An orbital module is the single most-needed piece of palaeoclimate in the infrastructure.** It needs Berger's 1978 series (coefficients printed in the paper, so implementable without a licence question) for ±1 Myr; Laskar's La2004 or La2010 tables for longer spans (downloadable from IMCCE, terms of reuse not stated: flag before fetching); and the insolation formula with a choice of calendar (true longitude or fixed-day, which differ by days at high eccentricity). The series and tables are the Earth's orbit and belong in the astronomy domain; the insolation at the top of the atmosphere names the climate's forcing and belongs in the climate domain (derived here).
- **Imbrie and Imbrie, Saltzman and Paillard are kinesis declarations with a forcing input.** The first is a linear relaxation with switching rate, solvable by quadrature; the second a three-variable flow with a Hopf point under slow forcing, a test of `kinesis::transitions` on a Hopf rather than a fold; the third a hybrid system with events, which kinesis already supports.
- **The LR04 stack is a small record (about 2,100 rows, 5.3 Myr) that every conceptual model should be scored against, with the tuning caveat stated**: its age model was tuned to an ice model, so fitting a model to it is partly circular (derived here).

#### Gaps

- No model explains from first principles why the dominant period changed near 1 Myr; regolith removal, CO₂ decline and ice-sheet dynamics each have advocates.
- Whether terminations follow obliquity, precession or both is debated, and the answer depends on the age models of the records used.
- The insolation formula above and Imbrie and Imbrie's parameters are given from memory (eq. M).
- Laskar's tables' terms of reuse and the IMCCE distribution were not checked.

---

### 10. Models of Intermediate Complexity Fill the Gap Between Boxes and GCMs, and the Long-Term Commitments They Compute Are Their Distinctive Product

#### Takeaway

An Earth system model of intermediate complexity (EMIC) resolves the components of a GCM, coarsely: a statistical-dynamical or energy–moisture atmosphere, a zonally averaged or frictional-geostrophic ocean, and dynamic vegetation, carbon and ice sheets. It does so cheaply enough to run for tens of thousands of years or in large ensembles. EMICs computed the long tail of the airborne fraction, the millennial commitment of sea level and the zero-emissions commitment (ZEC). They also run the glacial cycles (§9). The infrastructure has nothing between its boxes and the GCM forecasts it reads. The closest it comes is `climate::geochem_sphere`, which couples a diffusive zonal-band climate to chemistry on the sphere: a speculative, ungraded construction, not a calibrated EMIC.

#### Cited Findings

- Claussen et al. defined EMICs by their place in a spectrum of integration (how many components interact), number of processes and detail of description, between conceptual models and GCMs. {abs} [Claussen et al. 2002, Clim. Dyn. 18:579–586 [V]](https://doi.org/10.1007/s00382-001-0200-1)
- CLIMBER-2 couples a 2.5-dimensional statistical-dynamical atmosphere to a zonally averaged ocean in three basins, at about 10° × 51° resolution, fast enough for glacial cycles. {abs} [Petoukhov et al. 2000, Clim. Dyn. 16:1–17 [V]](https://doi.org/10.1007/PL00007919) Its successor CLIMBER-X v1.0 has a 5° × 5° grid, a frictional-geostrophic three-dimensional ocean, sea ice, land and vegetation, simulating about 10,000 years a day. {abs} [Willeit et al. 2022, Geosci. Model Dev. 15:5905–5948 [V]](https://doi.org/10.5194/gmd-15-5905-2022) CLIMBER-X is open source under GPL-3.0 ([github.com/cxesmc/climber-x](https://github.com/cxesmc/climber-x), GPL-3.0 [V]).
- LOVECLIM 1.2 couples a quasi-geostrophic atmosphere (ECBilt), an ocean GCM with sea ice (CLIO), vegetation, carbon and ice sheets. {abs} [Goosse et al. 2010, Geosci. Model Dev. 3:603–633 [V]](https://doi.org/10.5194/gmd-3-603-2010) Its licence was not checked.
- The UVic Earth System Climate Model couples an energy–moisture balance atmosphere to a full ocean GCM, sea ice and land carbon {abs} [Weaver et al. 2001, Atmos.-Ocean 39:361–428 [V]](https://doi.org/10.1080/07055900.2001.9649686); version 2.10 added permafrost carbon and an updated ocean biogeochemistry {abs} [Mengis et al. 2020, Geosci. Model Dev. 13:4183–4204 [V]](https://doi.org/10.5194/gmd-13-4183-2020).
- GENIE's C-GOLDSTEIN ocean is frictional-geostrophic with an energy–moisture atmosphere {abs} [Edwards and Marsh 2005, Clim. Dyn. 24:415–433 [V]](https://doi.org/10.1007/s00382-004-0508-8); cGENIE adds ocean carbonate chemistry and sediments for long-timescale carbon cycling. {abs} [Ridgwell et al. 2007, Biogeosciences 4:87–104 [V]](https://doi.org/10.5194/bg-4-87-2007) The "muffin" release is open source under MIT ([github.com/derpycode/cgenie.muffin](https://github.com/derpycode/cgenie.muffin), MIT [V]).
- In an intercomparison of EMICs on millennial time scales, 15–40 % of emitted CO₂ remained airborne after 1,000 years, warming persisted with little decline after emissions stopped, and sea-level rise from thermal expansion continued for centuries. {mem} [Eby et al. 2013, Clim. Past 9:1111–1140 [V]](https://doi.org/10.5194/cp-9-1111-2013)
- ZECMIP found the zero-emissions commitment 50 years after a 1,000 PgC pulse to lie between about −0.36 and +0.29 K across models (EMICs and ESMs), with a mean near zero, so that warming stops roughly when CO₂ emissions stop. {mem} [MacDougall et al. 2020, Biogeosciences 17:2987–3016 [V]](https://doi.org/10.5194/bg-17-2987-2020)

#### Inferences

- **An EMIC is not the infrastructure's task; a reduced zonal model is** (derived here). North's diffusive EBM (§1) per hemisphere, coupled to a Stommel–Cessi overturning (`climate::overturning`) through the meridional temperature gradient, and to Joos's carbon IRF (§3), would be a "conceptual EMIC" of perhaps three hundred lines. It would have exact sub-cases (each component's closed forms) for verification, and could reproduce the qualitative ZEC and TCRE results as checks against Eby et al. and MacDougall et al.
- **ZEC ≈ 0 and the TCRE are emergent checks for `climate::memory_lag`**: its header claims ZEC and committed warming. A pulse of 1,000 PgC should give a ZEC within ZECMIP's range, and a 1 % yr⁻¹ ramp a TCRE in AR6's likely range of 1.0–2.3 K per 1,000 PgC (the range given from memory; checked in AR6 Ch. 5 before use).
- **Licences decide how an EMIC is used** (derived here). CLIMBER-X (GPL-3.0) can be run as a separate program fed through files, never linked into an MIT library. cGENIE (MIT) could in principle be wrapped, though it is Fortran and large. Neither belongs in the core: both belong at the edge, as a work's engine.

#### Gaps

- EMICs are calibrated and evaluated against GCMs and the observed record; their structural differences (zonal ocean versus three-dimensional) are not systematically tested.
- The ZECMIP and Eby et al. ranges above are given from memory.
- The coupling of EMICs to ice sheets and permafrost is where their projections diverge most, and those components are least constrained.

---

### 11. Comprehensive Climate Models Are Coordinated Through CMIP, and Their Spread in Sensitivity, Not Their Resolution, Is What a Reduced Model Must Carry

#### Takeaway

GCMs and ESMs solve the primitive equations with parametrised clouds, convection, turbulence and radiation, and ESMs add interactive carbon. CMIP coordinates their experiments; CMIP7's design makes the assessment runs continuous. In CMIP6, a subset of models had equilibrium sensitivities above 5 K that the observed warming does not support: the "hot model" problem. Using the ensemble as a democracy of models is therefore wrong. The ensemble should be weighted, or its members screened, by observational constraints. Held's hierarchy argument sets the infrastructure's role. Understanding comes from a ladder of models, from boxes through dry dynamical cores and aquaplanets to ESMs. The infrastructure can hold the lower rungs and read the upper ones; it should not try to build a GCM.

#### Cited Findings

- Held argued that the gap between simulation and understanding in climate science must be closed by a hierarchy of models, each linked to the next, as in biology's model organisms. {abs} [Held 2005, Bull. Amer. Meteor. Soc. 86:1609–1614 [V]](https://doi.org/10.1175/BAMS-86-11-1609)
- Held and Suarez's benchmark replaces all physics in a dry dynamical core by Newtonian relaxation to T_eq(φ, p) = max{200 K, [315 K − ΔT_y sin²φ − Δθ_z ln(p/p₀) cos²φ](p/p₀)^κ}, with ΔT_y = 60 K and Δθ_z = 10 K, and Rayleigh friction below σ = 0.7 (eq. M), so that dynamical cores can be compared by their climates. {abs} [Held and Suarez 1994, Bull. Amer. Meteor. Soc. 75:1825–1830 [V]](https://doi.org/10.1175/1520-0477%281994%29075%3C1825:APFTIO%3E2.0.CO%3B2)
- Isca is a framework for building idealised models of the hierarchy (dry, moist, aquaplanet, other planets) on GFDL's spectral core. {abs} [Vallis et al. 2018, Geosci. Model Dev. 11:843–859 [V]](https://doi.org/10.5194/gmd-11-843-2018) It is open source under GPL-3.0 ([github.com/ExeClim/Isca](https://github.com/ExeClim/Isca), GPL-3.0 [V]).
- CMIP6's design: the DECK (pre-industrial control, abrupt quadrupling of CO₂, a 1 % yr⁻¹ CO₂ ramp, AMIP), historical simulations, and endorsed MIPs. {abs} [Eyring et al. 2016, Geosci. Model Dev. 9:1937–1958 [V]](https://doi.org/10.5194/gmd-9-1937-2016) ScenarioMIP's SSP–RCP scenarios {abs} [O'Neill et al. 2016, Geosci. Model Dev. 9:3461–3482 [V]](https://doi.org/10.5194/gmd-9-3461-2016) and their projections, warmer than CMIP5's for the same forcing because of higher sensitivity in some models {abs} [Tebaldi et al. 2021, Earth Syst. Dynam. 12:253–293 [V]](https://doi.org/10.5194/esd-12-253-2021).
- CMIP7's design adds an Assessment Fast Track and runs the evaluation continuously. {abs} [Dunne et al. 2025, Geosci. Model Dev. 18:6671–6700 [V]](https://doi.org/10.5194/gmd-18-6671-2025)
- CMIP6 models' effective sensitivities span about 1.8–5.6 K, with more models above 4.5 K than in CMIP5, mostly from stronger extratropical low-cloud feedbacks. {abs} [Zelinka et al. 2020, Geophys. Res. Lett. 47:e2019GL085782 [V]](https://doi.org/10.1029/2019GL085782); [Meehl et al. 2020, Sci. Adv. 6:eaba1981 [V]](https://doi.org/10.1126/sciadv.aba1981)
- Tokarska et al. found that models with high sensitivity overestimate the warming since the 1980s, and constrained future warming by past warming. {abs} [Tokarska et al. 2020, Sci. Adv. 6:eaaz9549 [V]](https://doi.org/10.1126/sciadv.aaz9549) Hausfather et al. warned against averaging the "hot models" with the rest. {abs} [Hausfather et al. 2022, Nature 605:26–29 [V]](https://doi.org/10.1038/d41586-022-01192-2)
- Model tuning (choosing uncertain parameters to match the top-of-atmosphere balance, the historical warming or other targets) is widespread and seldom documented. {abs} [Hourdin et al. 2017, Bull. Amer. Meteor. Soc. 98:589–602 [V]](https://doi.org/10.1175/BAMS-D-15-00135.1)
- Large ensembles of single models separate internal variability from the forced response: CESM-LE's 40 members {abs} [Kay et al. 2015, Bull. Amer. Meteor. Soc. 96:1333–1349 [V]](https://doi.org/10.1175/BAMS-D-13-00255.1) and the multi-model collection of large ensembles {abs} [Deser et al. 2020, Nat. Clim. Change 10:277–286 [V]](https://doi.org/10.1038/s41558-020-0731-2).
- DYAMOND compared global storm-resolving models at kilometre scale over 40 days. {abs} [Stevens et al. 2019, Prog. Earth Planet. Sci. 6 [V]](https://doi.org/10.1186/s40645-019-0304-z) CPMIP defined measures of models' computational performance (simulated years per day, core-hours per simulated year, data intensity). {abs} [Balaji et al. 2017, Geosci. Model Dev. 10:19–34 [V]](https://doi.org/10.5194/gmd-10-19-2017)
- Licences of the models (checked on their repositories or pages): E3SM BSD-3-Clause with separable exceptions; CESM under UCAR's terms (BSD-like); MOM6 Apache-2.0; WRF public domain. [V]

#### Inferences

- **The infrastructure's rungs** (derived here). Rung 0 is boxes (held: `energy_balance`, `overturning`, part of `memory_lag`). Rung 1 is zonal and two-dimensional models (missing: §1, §10). Rung 2 is single-layer flows on the sphere: the meteorology domain's provisional JavaScript barotropic and shallow-water models (ADR 0019), and physis's two-layer quasi-geostrophic flow. Rung 3, a dry dynamical core with Held–Suarez forcing, is absent; a spectral transform on the sphere is planned in physis only as a JavaScript stand-in. The next useful step up the ladder is a C++ spectral shallow-water model on the sphere with Williamson's standard tests, before any primitive-equation core.
- **CMIP6 data are the missing input.** The data library holds GFS, IFS, AIFS and Pangu forecasts and ERA5 through Open-Meteo, but no CMIP6 access (ESGF). An acquisition module for a few monthly global-mean and gridded variables (tas, rsdt, rsut, rlut, pr) from the DECK experiments would feed §2's calibrations, §12's Gregory regressions and §14's emulators. The data are CC BY 4.0 with a citation required (§18).

#### Gaps

- Kilometre-scale models remove convective parametrisation but not cloud microphysics or turbulence; whether they narrow the sensitivity spread is unknown.
- How to weight models by observational constraints without double-counting the historical record used in tuning is unresolved.
- Held and Suarez's forcing parameters are given from memory (eq. M).

---

### 12. Climate Sensitivity Is Not a Constant: Feedbacks Depend on the Pattern of Warming, Which Biases Every Estimate from the Historical Record

#### Takeaway

The equilibrium climate sensitivity (ECS) is the warming from doubled CO₂ at equilibrium; the effective sensitivity is what a Gregory regression of the top-of-atmosphere imbalance N on warming T gives over a finite run. The feedback parameter λ in N = F − λT is not constant. It changes as the pattern of sea-surface warming changes, because regions of strong subsidence and low cloud warm later than others: the pattern effect. As a result, regressions over 150 years underestimate long-run sensitivity, and the historical record, with its particular pattern, implies a lower sensitivity than the forced response will. Sherwood et al.'s combination of process, historical and palaeo evidence, carried into AR6, gives a likely range of about 2.5–4 K. The infrastructure computes ECS only as F/λ inside `memory_lag`, with an efficacy term, and has no Gregory regression, no kernels and no pattern effect.

#### Cited Findings

- Gregory et al. regressed N on T in abrupt-CO₂ runs, so that the intercept is the effective forcing and the x-intercept the equilibrium warming, without running to equilibrium. {abs} [Gregory et al. 2004, Geophys. Res. Lett. 31 [V]](https://doi.org/10.1029/2003GL018747)
- Feedbacks vary in time in CMIP5 models, mostly through the evolving pattern of surface warming. {abs} [Andrews, Gregory and Webb 2015, J. Climate 28:1630–1648 [V]](https://doi.org/10.1175/JCLI-D-14-00545.1) Armour, Bitz and Roe explained the curvature of the Gregory plot by regional feedbacks of fixed strength weighted by a warming pattern that evolves. {abs} [Armour, Bitz and Roe 2013, J. Climate 26:4518–4534 [V]](https://doi.org/10.1175/JCLI-D-12-00544.1) Proistosescu and Huybers attributed it to slow modes of warming that the observed record barely samples. {abs} [Proistosescu and Huybers 2017, Sci. Adv. 3:e1602821 [V]](https://doi.org/10.1126/sciadv.1602821)
- LongRunMIP's millennial runs showed equilibrium sensitivities exceeding the 150-year regression estimates in most models. {abs} [Rugenstein et al. 2020, Geophys. Res. Lett. 47:e2019GL083898 [V]](https://doi.org/10.1029/2019GL083898)
- Zhou, Zelinka and Klein showed that the cloud feedback inferred from recent decades depends on the pattern of sea-surface temperature change and was unusually negative. {abs} [Zhou, Zelinka and Klein 2016, Nat. Geosci. 9:871–874 [V]](https://doi.org/10.1038/ngeo2828) Dong et al. attributed feedbacks to where the surface warms through a Green's function of SST patches. {abs} [Dong et al. 2019, J. Climate 32:5471–5491 [V]](https://doi.org/10.1175/JCLI-D-18-0843.1)
- Andrews et al. found that accounting for changing patterns raises historical estimates of sensitivity {abs} [Andrews et al. 2018, Geophys. Res. Lett. 45:8490–8499 [V]](https://doi.org/10.1029/2018GL078887); AMIP-piForcing experiments quantify the pattern effect across models {abs} [Andrews et al. 2022, J. Geophys. Res. Atmos. 127:e2022JD036675 [V]](https://doi.org/10.1029/2022JD036675); Armour et al. concluded that pattern effects have slowed global warming and biased low the warming-based constraints on sensitivity. {abs} [Armour et al. 2024, PNAS 121 [V]](https://doi.org/10.1073/pnas.2312093121)
- Sherwood et al. combined process, historical and palaeoclimate evidence in a Bayesian assessment: likely range 2.6–3.9 K, 5–95 % range 2.3–4.7 K. {abs} [Sherwood et al. 2020, Rev. Geophys. 58:e2019RG000678 [V]](https://doi.org/10.1029/2019RG000678) AR6 gave a best estimate of 3 K, likely 2.5–4 K, very likely 2–5 K. {mem} [Forster et al. 2021 (IPCC AR6 WG1 Ch. 7), Cambridge Univ. Press, pp. 923–1054 [V]](https://doi.org/10.1017/9781009157896.009)
- Radiative kernels split the feedback into Planck, lapse-rate, water-vapour, albedo and cloud contributions by multiplying the sensitivity of the TOA fluxes to each variable by the variable's change. {abs} [Soden et al. 2008, J. Climate 21:3504–3520 [V]](https://doi.org/10.1175/2007JCLI2110.1)
- Hansen et al. defined the efficacy of a forcing, its warming per unit forcing relative to CO₂'s. {abs} [Hansen et al. 2005, J. Geophys. Res. Atmos. 110 [V]](https://doi.org/10.1029/2005JD005776) Effective radiative forcing in CMIP6 was diagnosed by RFMIP with fixed-SST runs. {abs} [Smith et al. 2020, Atmos. Chem. Phys. 20:9591–9618 [V]](https://doi.org/10.5194/acp-20-9591-2020)
- Stevens et al. set out how the sensitivity range could be narrowed and which lines of evidence are independent. {abs} [Stevens et al. 2016, Earth's Future 4:512–522 [V]](https://doi.org/10.1002/2016EF000376) Knutti, Rugenstein and Hegerl reviewed the definitions and estimates beyond ECS. {abs} [Knutti, Rugenstein and Hegerl 2017, Nat. Geosci. 10:727–736 [V]](https://doi.org/10.1038/ngeo3017)

#### Inferences

- **The Gregory regression has an exact fixture in the two-layer model** (derived here). The TOA imbalance of §1's model is N = F − λT − (ε − 1)γ(T − T_D). With ε = 1, N = F − λT exactly, and the regression recovers λ and F to rounding. With ε = 1.28 (Geoffroy et al.'s order of magnitude, {mem}) and the other parameters of §1, an abrupt 4×CO₂ run (F = 7.4 W m⁻²) regressed over annual means of years 1–150 gives λ_app = 1.111 W m⁻² K⁻¹, F_app = 6.775 W m⁻² and an apparent equilibrium of 6.10 K against the true 6.55 K: a 7 % underestimate from efficacy alone. This was computed here by forward integration (Δt = 0.01 yr). A Gregory regression function in the climate domain should reproduce both numbers.
- **The pattern effect needs a two-dimensional model** (derived here). A reduced model can carry it only as an efficacy, a time-varying λ(t), or regional feedbacks weighted by a pattern (Armour et al.). The last can be done in a diffusive EBM with latitude-dependent λ(x), which §1's North model would make possible: a second reason to build it.
- **`memory_lag`'s "exact ECS" is exact for its parameters, not for the planet**: sensitivity should enter as Sherwood et al.'s or AR6's declared distribution, with its source.
- **Placement.** Kernels are data (fields on the sphere, from published kernel datasets) and belong to the data library; the decomposition is climate-domain code on physis's fields; the regression is tyche's least squares with a robust covariance, which exists.

#### Gaps

- The physical cause of the recent eastern Pacific cooling pattern, and so whether the pattern effect will reverse, is unknown; models do not reproduce the observed pattern.
- Cloud feedbacks remain the largest source of spread, and their low-cloud component is constrained only statistically.
- The AR6 ranges are given from memory and should be checked in Chapter 7.

---

### 13. Tipping Elements Are Identified by Expert Assessment and Conceptual Models, Their Interactions Lower Thresholds in Network Models, and Overshoot Need Not Tip if It Is Brief

#### Takeaway

Tipping elements (subsystems that can change qualitatively, often irreversibly, past a threshold) were named by expert judgement (Lenton et al., 2008) and re-assessed by literature synthesis (Armstrong McKay et al., 2022). Several have central threshold estimates near 1.5–2 K of global warming. The dynamical content is a small set of mechanisms. A fold under slow forcing gives bifurcation tipping (B), and only it slows down. A fast forcing past a moving equilibrium gives rate-induced tipping (R), and noise gives noise-induced tipping (N); neither need slow down. Coupling among elements gives cascades. Overshooting a threshold and returning in time can avoid tipping, so a threshold is a statement about duration as well as level. The infrastructure is unusually strong here. `climate::cascades` implements Wunderling et al.'s coupled cusp network; `climate::rtipping` implements rate-induced tipping with the compost bomb; `climate::overturning` and `climate::energy_balance` hold the canonical folds; and kinesis's `transitions` holds the detectors. What it lacks is the thresholds as sourced data.

#### Cited Findings

- Lenton et al. defined tipping elements and listed nine policy-relevant ones (Arctic summer sea ice, the Greenland and West Antarctic ice sheets, the AMOC, ENSO, the Indian monsoon, the West African monsoon, the Amazon and boreal forests), with thresholds and time scales by expert elicitation. {abs} [Lenton et al. 2008, Proc. Natl. Acad. Sci. 105:1786–1793 [V]](https://doi.org/10.1073/pnas.0705414105)
- Armstrong McKay et al. re-assessed 16 elements (nine global "core" elements and seven regional "impact" ones). Their central estimates put several thresholds (Greenland, West Antarctica, low-latitude coral reefs, abrupt boreal permafrost thaw, Labrador Sea convection) at or below about 2 K, and some possibly within 1.5 K. {abs} [Armstrong McKay et al. 2022, Science 377:eabn7950 [V]](https://doi.org/10.1126/science.abn7950)
- Kriegler et al. elicited imprecise probabilities of tipping from experts: a probability of at least 16 % of crossing at least one of five thresholds under medium warming (2–4 K) by 2200. {mem} [Kriegler et al. 2009, Proc. Natl. Acad. Sci. 106:5041–5046 [V]](https://doi.org/10.1073/pnas.0809117106)
- Ashwin et al. classified tipping into bifurcation-, noise- and rate-induced. {abs} [Ashwin et al. 2012, Phil. Trans. R. Soc. A 370:1166–1184 [V]](https://doi.org/10.1098/rsta.2011.0306) Wieczorek et al. found rate-induced tipping in a soil-carbon model, the "compost bomb", in which a heat-releasing reaction runs away if the atmosphere warms faster than a critical rate, with no bifurcation. {abs} [Wieczorek et al. 2011, Proc. R. Soc. A 467:1243–1269 [V]](https://doi.org/10.1098/rspa.2010.0485)
- Ritchie et al. showed that a threshold can be exceeded temporarily without tipping if the excursion is short compared with the element's time scale, the safe overshoot set by the area under the overshoot. {abs} [Ritchie et al. 2021, Nature 592:517–523 [V]](https://doi.org/10.1038/s41586-021-03263-2)
- Wunderling et al. coupled Greenland, West Antarctica, the AMOC and the Amazon as cusp systems with interactions from expert estimates; interactions were mostly destabilising and lowered effective thresholds, with Greenland and the AMOC often the initiators of cascades. {abs} [Wunderling et al. 2021, Earth Syst. Dynam. 12:601–619 [V]](https://doi.org/10.5194/esd-12-601-2021) The risk grows with the peak and duration of overshoot. {abs} [Wunderling et al. 2023, Nat. Clim. Change 13:75–82 [V]](https://doi.org/10.1038/s41558-022-01545-9) The interactions and cascades were reviewed in 2024. {abs} [Wunderling et al. 2024, Earth Syst. Dynam. 15:41–74 [V]](https://doi.org/10.5194/esd-15-41-2024)
- Lohmann and Ditlevsen found that a fast rate of meltwater input can tip the overturning before its bifurcation point is reached, and that the safe region of forcing can be fractal. {abs} [Lohmann and Ditlevsen 2021, Proc. Natl. Acad. Sci. 118:e2017989118 [V]](https://doi.org/10.1073/pnas.2017989118)
- Boulton, Lenton and Boers found a loss of resilience (rising lag-one autocorrelation in satellite vegetation optical depth) over more than three quarters of the Amazon since the early 2000s. {abs} [Boulton, Lenton and Boers 2022, Nat. Clim. Change 12:271–278 [V]](https://doi.org/10.1038/s41558-022-01287-8)
- Hirota et al. and Staver et al. found tropical tree cover bimodal (forest and savanna) over a range of rainfall, read as alternative stable states. {abs} [Hirota et al. 2011, Science 334:232–235 [V]](https://doi.org/10.1126/science.1210657); [Staver, Archibald and Levin 2011, Science 334:230–232 [V]](https://doi.org/10.1126/science.1210465)
- Lucarini and Bódai computed the edge state (the "Melancholia" saddle) between warm and snowball climates in a climate model, the object that controls noise-induced transitions between them. {abs} [Lucarini and Bódai 2017, Nonlinearity 30:R32–R66 [V]](https://doi.org/10.1088/1361-6544/aa6b11)

#### Inferences

- **The cascades module's normalisation is exact** (derived here). Its uncoupled element τ dx/dt = −x³ + x + √(4/27)(T − T_base)/(T_crit − T_base) has folds where the forcing term equals ±2/(3√3) = ±√(4/27) = ±0.3849, the extremes of x³ − x. The scaling therefore puts the fold exactly at T = T_crit, as Wunderling et al. intended; a check in `climate::cascades` should state this identity.
- **The missing piece is the thresholds as data** (derived here). Armstrong McKay et al.'s table (element, central threshold, range, time scale, impact), Kriegler et al.'s elicited probabilities and Wunderling et al.'s interaction strengths should be a versioned data file. It should carry each value's source and grade, in the style of the needs and history domains' assertions with grades. `cascades`' preset should read that file and not hard-code numbers, and should report the threshold ranges' effect as an ensemble, not a single run.
- **Each mechanism has a canonical model already in the infrastructure, and kinesis's detectors should be scored on all of them together** (derived here): B-tipping (smooth energy balance, the overturning), non-smooth B-tipping without slowing (the ramp energy balance), R-tipping (the compost bomb in `rtipping`), N-tipping (two wells under noise, held in kinesis's test models), cascades (`cascades`). A missing case is a fold reached by a Hopf (§9's Saltzman model) and a fold of a periodic orbit (§7's sea-ice column).
- **Tree-cover bimodality is a mixture-model question** that tyche's latent classes (`latent`) can answer, with the caveat that bimodality across space is not bistability in time (derived here).

#### Gaps

- Threshold estimates rest on few models and much expert judgement; their ranges are wide and not probabilistic in a strict sense.
- Interaction strengths in cascade models are elicited, not derived, and their signs are uncertain for several pairs.
- Early-warning indicators assume local bifurcation under slow forcing (Part I of the survey *Critical transitions in structured systems*); for R- and N-tipping they may give no warning.
- Kriegler et al.'s probability and the list of elements below 2 K are from memory or abstract and should be checked.

---

### 14. Machine-Learned Emulators Reproduce Forecasts Well and Climates Less Well, and Simple Pattern Scaling Remains a Hard Baseline Once Internal Variability Is Counted

#### Takeaway

Machine learning serves as forecaster (Pangu-Weather, GraphCast; hybrids such as NeuralGCM run stable climates), as emulator of climate fields from forcing (ClimateBench) and as sub-grid parametrisation (ClimSim). For climate emulation the decisive finding is negative: when internal variability is counted properly, linear pattern scaling matches or beats deep learning on ClimateBench's temperature and precipitation. Emulators must therefore be scored against variability-aware baselines. The infrastructure runs Pangu-Weather and reads AIFS and AIGEFS forecasts, and its foundations hold the tools (tyche's networks and Gaussian conditioning, heuresis's surrogates with conformal intervals, kinesis's sparse law discovery). It has no climate emulator, no pattern scaling and no benchmark data.

#### Cited Findings

- Pattern scaling approximates a local change as a fixed spatial pattern times the global mean warming. {abs} [Mitchell 2003, Climatic Change 60:217–242 [V]](https://doi.org/10.1023/A:1026035305597) It works well for temperature and less well for precipitation, at low forcing, and where aerosols dominate. {abs} [Tebaldi and Arblaster 2014, Climatic Change 122:459–471 [V]](https://doi.org/10.1007/s10584-013-1032-9)
- MESMER emulates grid-point annual temperature as pattern scaling plus spatially correlated autoregressive variability, trained on ESM runs, to produce large ensembles cheaply. {abs} [Beusch, Gudmundsson and Seneviratne 2020, Earth Syst. Dynam. 11:139–159 [V]](https://doi.org/10.5194/esd-11-139-2020) Its repository (github.com/MESMER-group/mesmer) is GPL-3.0. [V]
- ClimateBench v1.0 provides NorESM2 simulations to learn the map from emissions of CO₂, CH₄, SO₂ and black carbon to annual maps of temperature, diurnal range, precipitation and its 90th percentile, scored by normalised RMSE, with Gaussian-process, random-forest and neural baselines. {abs} [Watson-Parris et al. 2022, J. Adv. Model. Earth Syst. 14 [V]](https://doi.org/10.1029/2021MS002954) Its code repository (github.com/duncanwp/ClimateBench) is MIT. [V]
- Lütjens et al. found that, once internal variability is accounted for, linear pattern scaling outperforms deep-learning emulators on ClimateBench's temperature and precipitation, and proposed a benchmark with a large ensemble. {abs} [Lütjens et al. 2025, J. Adv. Model. Earth Syst. 17 [V]](https://doi.org/10.1029/2024MS004619)
- FaIRGP puts a Gaussian process on top of FaIR's energy balance, giving calibrated uncertainty for emulated surface temperature. {abs} [Bouabid, Sejdinovic and Watson-Parris 2024, J. Adv. Model. Earth Syst. 16 [V]](https://doi.org/10.1029/2023MS003926)
- Pangu-Weather (3D transformer) {abs} [Bi et al. 2023, Nature 619:533–538 [V]](https://doi.org/10.1038/s41586-023-06185-3) and GraphCast (graph network) {abs} [Lam et al. 2023, Science 382:1416–1421 [V]](https://doi.org/10.1126/science.adi2336) forecast global weather at 0.25° to ten days with skill rivalling or exceeding ECMWF's deterministic forecast. WeatherBench 2 is their common benchmark. {abs} [Rasp et al. 2024, J. Adv. Model. Earth Syst. 16 [V]](https://doi.org/10.1029/2023MS004019)
- NeuralGCM couples a differentiable dynamical core to learned physics and runs stable multi-decade climate simulations, with skill comparable to physical models on some climate metrics. {abs} [Kochkov et al. 2024, Nature 632:1060–1066 [V]](https://doi.org/10.1038/s41586-024-07744-y)
- Rasp, Pritchard and Gentine replaced the convection of a superparametrised model by a neural network running stably online. {abs} [Rasp, Pritchard and Gentine 2018, PNAS 115:9684–9689 [V]](https://doi.org/10.1073/pnas.1810286115) ClimSim is a large dataset from E3SM-MMF for such hybrid parametrisations. {abs} [Yu et al. 2023, NeurIPS 36:22070–22084 [V]](https://doi.org/10.52202/075280-0968)
- ACE (Ai2's climate emulator) is a learned atmospheric model run stably for decades with forced SSTs; it is a preprint (arXiv:2310.02074), not reviewed here. [S] {mem}
- Ham, Kim and Luo forecast ENSO with a convolutional network up to about one and a half years ahead, beyond dynamical models' skill, training on CMIP5 and reanalysis. {abs} [Ham, Kim and Luo 2019, Nature 573:568–572 [V]](https://doi.org/10.1038/s41586-019-1559-7)

#### Inferences

- **Pattern scaling is the first emulator to build, and the baseline every later one must beat** (derived here). It is a regression of local on global temperature per grid point, with variability as a spatially correlated AR(1) (MESMER's form). It needs only tyche's least squares and spatial Gaussian conditioning, and physis's fields for the pattern. It belongs in the climate domain as `climate::emulation`, fed by §2's reduced models for the global mean.
- **An emulator should be scored as `kinesis::induction` scores learned laws** (derived here): against naive forecasts, within the record's support, with withheld cases, and with internal variability estimated from an ensemble before any skill is claimed. That is Lütjens et al.'s lesson made a rule.
- **ClimateBench is a small enough record to hold**: four scenarios plus historical and a few idealised runs, annual maps on the 96 × 144 NorESM2 grid (data on Zenodo; its licence was not checked here and must be before registering it).
- **Weather ML stays at the edge**: Pangu, AIFS and AIGEFS are forecasts the data library fetches. NeuralGCM's pattern (a learned tendency added to a dynamical core) is for later.

#### Gaps

- Emulators extrapolate poorly outside their training forcings (aerosol-dominated or overshoot scenarios), and no benchmark measures this well.
- Learned weather models have not been shown to conserve energy or mass, which matters for climate; NeuralGCM's dynamical core is the partial answer.
- ACE's claims were not checked against a reviewed paper.

---

### 15. Downscaling and Bias Adjustment Can Correct Distributions but Not Processes, and Extremes Need Extreme-Value Statistics That the Infrastructure Does Not Yet Hold

#### Takeaway

Global output is downscaled dynamically (a regional model inside the global one, CORDEX) or statistically (regression on large-scale predictors, or quantile mapping and its trend-preserving variants). Bias adjustment can match distributions but cannot repair a wrong process, and it can corrupt trends. Extremes need their own statistics: block maxima follow the generalised extreme value (GEV) law and threshold excesses the generalised Pareto law (GPD). Record-shattering extremes depend on the rate of warming, not only its level. Attribution of single events now follows a published protocol. The infrastructure holds detection and attribution by optimal fingerprinting (`climate::attribution`), exceedance curves of losses (tyche's `descriptive`) and the AIGEFS ensemble. It lacks GEV and GPD fitting, quantile mapping and any downscaling.

#### Cited Findings

- Maraun et al. reviewed precipitation downscaling: dynamical, perfect-prognosis, model-output statistics and weather generators, and their assumptions. {abs} [Maraun et al. 2010, Rev. Geophys. 48 [V]](https://doi.org/10.1029/2009RG000314) Fowler, Blenkinsop and Tebaldi reviewed downscaling for hydrological impacts. {abs} [Fowler, Blenkinsop and Tebaldi 2007, Int. J. Climatol. 27:1547–1578 [V]](https://doi.org/10.1002/joc.1556) SDSM is a regression-based downscaling tool. {abs} [Wilby, Dawson and Barrow 2002, Environ. Model. Softw. 17:145–157 [V]](https://doi.org/10.1016/S1364-8152%2801%2900060-3)
- Maraun et al. argued that bias correction cannot fix misrepresented processes, and that it should be informed by a model's processes, not applied blindly. {abs} [Maraun et al. 2017, Nat. Clim. Change 7:764–773 [V]](https://doi.org/10.1038/nclimate3418)
- Cannon, Sobie and Murdock showed that quantile delta mapping preserves the model's projected relative changes in quantiles, which ordinary quantile mapping distorts. In its multiplicative form, x̂(t) = F_obs⁻¹(τ_t) · x(t)/F_hist⁻¹(τ_t), with τ_t = F_proj,t(x(t)) (eq. M). {abs} [Cannon, Sobie and Murdock 2015, J. Climate 28:6938–6959 [V]](https://doi.org/10.1175/JCLI-D-14-00754.1)
- ISIMIP3BASD adjusts biases while preserving trends and downscales statistically; it is the method of the ISIMIP3 impact simulations. {abs} [Lange 2019, Geosci. Model Dev. 12:3055–3070 [V]](https://doi.org/10.5194/gmd-12-3055-2019)
- NEX-GDDP-CMIP6 provides daily, 0.25° bias-corrected and downscaled projections from CMIP6 models. {abs} [Thrasher et al. 2022, Sci. Data 9 [V]](https://doi.org/10.1038/s41597-022-01393-4)
- DeepSD downscaled by stacked super-resolution networks. {abs} [Vandal et al. 2017, Proc. 23rd ACM SIGKDD:1663–1672 [V]](https://doi.org/10.1145/3097983.3098004)
- CORDEX coordinates regional climate model ensembles over continental domains as a diagnostic MIP of CMIP6. {abs} [Gutowski et al. 2016, Geosci. Model Dev. 9:4087–4095 [V]](https://doi.org/10.5194/gmd-9-4087-2016)
- Block maxima of n i.i.d. variables tend, after normalisation, to the GEV law G(z) = exp{−[1 + ξ(z − μ)/σ]^{−1/ξ}}, with ξ = 0 the Gumbel law; the T-year return level is z_T = μ − (σ/ξ)[1 − {−ln(1 − 1/T)}^{−ξ}] (eq. M). Threshold excesses tend to the GPD. Fitting is by maximum likelihood or probability-weighted moments, with non-stationary covariates (such as global temperature) in the location. {mem} [Coles 2001, An Introduction to Statistical Modeling of Extreme Values (Springer) [V]](https://doi.org/10.1007/978-1-4471-3675-0)
- Zscheischler et al. drew attention to compound events (combinations of drivers or hazards) whose risk is underestimated when hazards are treated one at a time {abs} [Zscheischler et al. 2018, Nat. Clim. Change 8:469–477 [V]](https://doi.org/10.1038/s41558-018-0156-3), and gave a typology (preconditioned, multivariate, temporally and spatially compounding) {abs} [Zscheischler et al. 2020, Nat. Rev. Earth Environ. 1:333–347 [V]](https://doi.org/10.1038/s43017-020-0060-z).
- Fischer, Sippel and Knutti found that the probability of record-shattering extremes depends on the rate of warming, so that the coming decades will see more of them than a stationary or slowly warming climate would. {abs} [Fischer, Sippel and Knutti 2021, Nat. Clim. Change 11:689–695 [V]](https://doi.org/10.1038/s41558-021-01092-9)
- Philip et al. set out a protocol for probabilistic event attribution: define the event, fit a non-stationary extreme-value distribution with global temperature as covariate, compare models with observations, and synthesise probability ratios with their uncertainty. {abs} [Philip et al. 2020, Adv. Stat. Clim. Meteorol. Oceanogr. 6:177–203 [V]](https://doi.org/10.5194/ascmo-6-177-2020) Stott, Stone and Allen's attribution of the 2003 European heatwave (risk at least doubled by human influence) was the first such study. {abs} [Stott, Stone and Allen 2004, Nature 432:610–614 [V]](https://doi.org/10.1038/nature03089)
- AR6 Chapter 11 assessed the observed and projected changes of extremes, finding hot extremes more frequent and intense and heavy precipitation increasing at about 7 % per kelvin over most regions. {mem} [Seneviratne et al. 2021 (IPCC AR6 WG1 Ch. 11), Cambridge Univ. Press, pp. 1513–1766 [V]](https://doi.org/10.1017/9781009157896.013)

#### Inferences

- **GEV and GPD belong in tyche, not in the climate domain** (derived here). They name no object in nature, and the disaster-risk domain, the urban studio's flood risk and the attribution protocol all need them. They need maximum likelihood with profile-likelihood intervals for return levels, probability-weighted moments, non-stationary location and scale, and the return-level plot. The Gumbel case is a closed-form fixture: z_100 = μ + 4.600σ, since −ln(−ln 0.99) = 4.600.
- **Quantile delta mapping is three lines on tyche's quantiles** and belongs in the climate domain as `climate::adjustment`, with the empirical CDFs from tyche. Its invariance (the model's relative change in each quantile preserved exactly) is a check (derived here).
- **The attribution protocol composes existing pieces**: tyche's GEV (missing), `climate::attribution`'s time of emergence, and model evaluation. The probability ratio and its bootstrap interval would be a function of `climate::attribution` once GEV exists.
- **Dynamical downscaling is beyond the core**; WRF (public domain) is an edge program if ever needed. Statistical downscaling (perfect prognosis by regression) is tyche's regression with physis's fields, and belongs in the climate domain once ERA5 and CMIP6 are readable.

#### Gaps

- Bias adjustment of several variables at once (multivariate quantile mapping) can break physical consistency, and no method guarantees it.
- Extreme-value fits on short records have wide return-level intervals; record-shattering events lie outside fits made before them.
- The 7 % K⁻¹ scaling and AR6's statements are given from memory.

---

### 16. The Urban Heat Island Is a Surface Energy Balance Problem Whose Magnitude Is Set by Geometry, Moisture and Background Climate, and Simple Urban Schemes Perform as Well as Complex Ones

#### Takeaway

A city alters the surface energy balance Q* + Q_F = Q_H + Q_E + ΔQ_S + ΔQ_A: canyons trap longwave radiation, the fabric stores heat, people add heat, and less water evaporates. The nocturnal canopy-layer heat island grows with canyon height-to-width ratio (Oke). Across cities, the daytime heat island is controlled by how efficiently the city convects heat compared with its rural surroundings, which depends on background rainfall (Zhao et al., 2014; Manoli et al., 2019). Urban land-surface schemes range from slabs through single-layer canyons (TEB, Kusaka's SLUCM) to multi-layer models (BEP). Two intercomparisons, the second (Urban-PLUMBER) at the same site, found the simplest schemes as good as the most complex, provided their vegetation and hydrology are good. The infrastructure has the geometry: urban science's `section` computes the sky view factor of a street, and architecture's `environment` computes sun, shade and an envelope's heat. It has no urban energy balance, no heat island and no urban land-surface scheme.

#### Cited Findings

- Oke related the maximum heat island to city population, ΔT_max ∝ log P, with different lines for North American and European cities (eq. M for the coefficients). {abs} [Oke 1973, Atmos. Environ. 7:769–779 [V]](https://doi.org/10.1016/0004-6981%2873%2990140-6)
- Oke related the maximum nocturnal heat island to canyon geometry in a scale model and in the field: ΔT_max = 7.54 + 3.97 ln(H/W), or equivalently in terms of the sky view factor ψ, ΔT_max = 15.27 − 13.88ψ (eq. M for both). {abs} [Oke 1981, J. Climatol. 1:237–254 [V]](https://doi.org/10.1002/joc.3370010304)
- Oke set out the energetic basis of the heat island: canyon radiative geometry, thermal properties of the fabric, anthropogenic heat, the greenhouse effect of a polluted boundary layer, reduced evaporation and reduced turbulent transfer. {abs} [Oke 1982, Q. J. R. Meteorol. Soc. 108:1–24 [V]](https://doi.org/10.1002/qj.49710845502)
- Grimmond, Cleugh and Oke's objective hysteresis model (OHM) gives storage heat as ΔQ_S = Σ_i f_i (a₁ᵢQ* + a₂ᵢ ∂Q*/∂t + a₃ᵢ) over surface types (eq. M). {abs} [Grimmond, Cleugh and Oke 1991, Atmos. Environ. B 25:311–326 [V]](https://doi.org/10.1016/0957-1272%2891%2990003-W) LUMPS partitions the remaining energy into sensible and latent heat by a modified Priestley–Taylor form. {abs} [Grimmond and Oke 2002, J. Appl. Meteor. 41:792–810 [V]](https://doi.org/10.1175/1520-0450%282002%29041%3C0792:THFIUA%3E2.0.CO%3B2)
- Masson's Town Energy Balance (TEB) represents the city as roofs, roads and walls of a canyon with separate energy budgets, radiation trapping and heat conduction. {abs} [Masson 2000, Boundary-Layer Meteorol. 94:357–397 [V]](https://doi.org/10.1023/A:1002463829265) Kusaka et al.'s single-layer canopy model is comparable and became WRF's SLUCM. {abs} [Kusaka et al. 2001, Boundary-Layer Meteorol. 101:329–358 [V]](https://doi.org/10.1023/A:1019207923078) Martilli, Clappier and Rotach's multi-layer scheme (BEP) distributes the urban exchanges over model levels. {abs} [Martilli, Clappier and Rotach 2002, Boundary-Layer Meteorol. 104:261–304 [V]](https://doi.org/10.1023/A:1016099921195) Chen et al. integrated these into WRF/Urban. {abs} [Chen et al. 2011, Int. J. Climatol. 31:273–288 [V]](https://doi.org/10.1002/joc.2158) Oleson et al. built CLMU, the urban parametrisation of a global climate model. {abs} [Oleson et al. 2008, J. Appl. Meteor. Climatol. 47:1038–1060 [V]](https://doi.org/10.1175/2007JAMC1597.1)
- SUEWS (Surface Urban Energy and Water Balance Scheme) combines OHM, LUMPS-type partitioning, a water balance and vegetation phenology. {abs} [Järvi, Grimmond and Christen 2011, J. Hydrol. 411:219–237 [V]](https://doi.org/10.1016/j.jhydrol.2011.10.001); [Ward et al. 2016, Urban Climate 18:1–32 [V]](https://doi.org/10.1016/j.uclim.2016.05.001) SuPy wraps it in Python. {abs} [Sun and Grimmond 2019, Geosci. Model Dev. 12:2781–2795 [V]](https://doi.org/10.5194/gmd-12-2781-2019) SUEWS is open source under MPL-2.0 ([github.com/UMEP-dev/SUEWS](https://github.com/UMEP-dev/SUEWS), MPL-2.0 [V]); TEB under CeCILL 2.1 ([github.com/teb-model/teb](https://github.com/teb-model/teb) [V]); WRF is public domain [V].
- The first international comparison of urban energy balance models found no model best for all fluxes, and simpler models as good as complex ones for net radiation and sensible heat. {abs} [Grimmond et al. 2010, J. Appl. Meteor. Climatol. 49:1268–1292 [V]](https://doi.org/10.1175/2010JAMC2354.1); [Grimmond et al. 2011, Int. J. Climatol. 31:244–272 [V]](https://doi.org/10.1002/joc.2227) Urban-PLUMBER Phase 1 evaluated 30 models at the same site: shortwave, sensible and latent heat improved over a decade, longwave and momentum did not. Simple slab schemes with good hydrology and vegetation performed well, and the most complex three-dimensional schemes did not. {abs} [Lipson et al. 2024, Q. J. R. Meteorol. Soc. 150:126–169 [V]](https://doi.org/10.1002/qj.4589) The site is Preston, Melbourne. {mem}
- Zhao et al. found that the daytime heat island across North American cities is explained mostly by the convection efficiency of urban relative to rural surfaces, which is larger in humid climates, so cities in humid regions have stronger daytime heat islands. {abs} [Zhao et al. 2014, Nature 511:216–219 [V]](https://doi.org/10.1038/nature13462) Manoli et al. found heat-island magnitude across 30,000 cities explained by population and precipitation, with greening more effective in dry cities. {abs} [Manoli et al. 2019, Nature 573:55–60 [V]](https://doi.org/10.1038/s41586-019-1512-9)
- Peng et al. found the surface heat island over 419 large cities larger by day than by night on average, the daytime one correlated with the urban–rural difference in vegetation. {abs} [Peng et al. 2012, Environ. Sci. Technol. 46:696–703 [V]](https://doi.org/10.1021/es2030438) Chakraborty and Lee mapped surface heat islands globally with a simplified urban extent. {abs} [Chakraborty and Lee 2019, Int. J. Appl. Earth Obs. Geoinf. 74:269–280 [V]](https://doi.org/10.1016/j.jag.2018.09.015)
- Heat islands intensify during heatwaves {abs} [Li and Bou-Zeid 2013, J. Appl. Meteor. Climatol. 52:2051–2064 [V]](https://doi.org/10.1175/JAMC-D-13-02.1); US urban expansion could warm cities as much as greenhouse warming by 2100 {abs} [Krayenhoff et al. 2018, Nat. Clim. Change 8:1097–1103 [V]](https://doi.org/10.1038/s41558-018-0320-9); urban warming is projected to exceed rural {abs} [Zhao et al. 2021, Nat. Clim. Change 11:152–157 [V]](https://doi.org/10.1038/s41558-020-00958-8).
- Sobstyl et al. related the nocturnal heat island to an order parameter of building positions {abs} [Sobstyl et al. 2018, Phys. Rev. Lett. 120 [V]](https://doi.org/10.1103/PhysRevLett.120.108701); Masson et al. reviewed the input data urban models need {abs} [Masson et al. 2020, Urban Climate 31:100536 [V]](https://doi.org/10.1016/j.uclim.2019.100536).

#### Inferences

- **The street-canyon geometry already in the infrastructure gives the heat-island fixture** (derived here). urban science's `section` defines the sky at a canyon's centreline as ψ = (cos β_l + cos β_r)/2, tan β = H/d (its theory note, Definition 2.2). For a symmetric canyon this is cos(arctan(2H/W)), which equals 0.707, 0.447, 0.243 and 0.164 for H/W = 0.5, 1, 2 and 3. Oke's two regressions then give ΔT_max = 4.79, 7.54, 10.29 and 11.90 K by H/W, and 5.46, 9.07, 11.90 and 12.99 K by ψ. They differ by up to 1.5 K at H/W = 1: they are separate fits, not one law, and a module must say which it uses. The canyon floor's mean sky view factor is √(1 + (H/W)²) − H/W (0.414 at H/W = 1), which differs from the centreline's; the module must say which point it means.
- **A slab-plus-OHM urban energy balance is the first urban-climate module to build** (derived here). It should take net radiation from geometry (sky view factor, albedo, emissivity), store heat by OHM with published coefficients per surface, and partition the remainder by LUMPS. Urban-PLUMBER's finding that such schemes match complex ones justifies starting there. It should be scored on the Preston, Melbourne record if its licence allows. It belongs in urban science (it names the street and the city), on physis's radiation (planned) and continuum.
- **The cross-city laws (Manoli et al., Zhao et al.) are checks**, to be reproduced by any module claiming heat islands across cities.
- **SUEWS (MPL-2.0, file-level copyleft) may be linked if its files stay under MPL; TEB (CeCILL 2.1, copyleft) should run beside the libraries as a reference program** (derived here; licences read from repository metadata only).

#### Gaps

- Anthropogenic heat is the least observed term of the urban energy balance.
- Advection between neighbourhoods (ΔQ_A) is neglected by every one-dimensional scheme.
- Oke's regression coefficients and the OHM form are given from memory, and the Preston site attribution is from memory.

---

### 17. Thermal Comfort in Streets Is Governed by Mean Radiant Temperature, Which Geometry Determines, and Local Climate Zones Give Cities a Common Vocabulary of Form

#### Takeaway

Thermal comfort indices (PET, UTCI) combine air temperature, humidity, wind and the mean radiant temperature T_mrt, and by day in summer T_mrt dominates. T_mrt depends on direct and reflected sun, on sky view and on the temperatures of the surfaces around a person. SOLWEIG, in the open UMEP toolbox, computes T_mrt over a city from a digital surface model. ENVI-met resolves the full three-dimensional flow and energy balance, but it is proprietary. Local climate zones (LCZ), ten built and seven land-cover types, classify urban form for climate, and global LCZ maps now exist. The infrastructure holds what SOLWEIG needs for its geometry: architecture's sun, shade and visible sky at a point, and urban science's sections and the city model's buildings. It has no T_mrt, no UTCI or PET, and no LCZ classification.

#### Cited Findings

- Lindberg, Holmer and Thorsson built SOLWEIG to model three-dimensional radiant fluxes and T_mrt in complex urban settings from a digital surface model, sky view factors and shadow patterns. {abs} [Lindberg, Holmer and Thorsson 2008, Int. J. Biometeorol. 52:697–713 [V]](https://doi.org/10.1007/s00484-008-0162-7) UMEP (Urban Multi-scale Environmental Predictor), a QGIS plug-in, integrates SOLWEIG, SUEWS and morphometric tools for climate services. {abs} [Lindberg et al. 2018, Environ. Model. Softw. 99:70–87 [V]](https://doi.org/10.1016/j.envsoft.2017.09.020) UMEP is open source under GPL-3.0 ([github.com/UMEP-dev/UMEP](https://github.com/UMEP-dev/UMEP), GPL-3.0 [V]).
- Bruse and Fleer built ENVI-met, a three-dimensional model of surface–plant–air interactions in cities. {abs} [Bruse and Fleer 1998, Environ. Model. Softw. 13:373–384 [V]](https://doi.org/10.1016/S1364-8152%2898%2900042-5) ENVI-met is proprietary software sold under commercial, science, PhD and student licences. [S]
- RayMan computes radiation fluxes and T_mrt for thermal indices. {abs} [Matzarakis, Rutz and Mayer 2007, Int. J. Biometeorol. 51:323–334 [V]](https://doi.org/10.1007/s00484-006-0061-8)
- Höppe's physiological equivalent temperature (PET) is the air temperature at which, in a reference indoor setting, a person's heat balance matches the outdoor one. {abs} [Höppe 1999, Int. J. Biometeorol. 43:71–75 [V]](https://doi.org/10.1007/s004840050118)
- The Universal Thermal Climate Index (UTCI) is the equivalent temperature of a multi-node thermoregulation model with an adaptive clothing model; its operational form is a sixth-order polynomial regression in air temperature, T_mrt − T_a, wind at 10 m and vapour pressure. {abs} [Bröde et al. 2012, Int. J. Biometeorol. 56:481–494 [V]](https://doi.org/10.1007/s00484-011-0454-1) It was compared with other indices by Błażejczyk et al. {abs} [Błażejczyk et al. 2012, Int. J. Biometeorol. 56:515–535 [V]](https://doi.org/10.1007/s00484-011-0453-2)
- The mean radiant temperature from six-directional fluxes is T_mrt = [(Σ_i w_i (a_k K_i + a_l L_i))/(a_l σ)]^{1/4} − 273.15, with weights w_i = 0.22 for the four lateral and 0.06 for the up and down directions for a standing person, a_k ≈ 0.7 and a_l ≈ 0.97 (eq. M).
- Stewart and Oke defined 17 local climate zones (ten built types from compact high-rise to heavy industry, seven land-cover types), each with ranges of sky view factor, aspect ratio, building and impervious fractions, height, roughness and anthropogenic heat. {abs} [Stewart and Oke 2012, Bull. Amer. Meteor. Soc. 93:1879–1900 [V]](https://doi.org/10.1175/BAMS-D-11-00019.1)
- Demuzere et al. mapped LCZs globally at 100 m {abs} [Demuzere et al. 2022, Earth Syst. Sci. Data 14:3835–3873 [V]](https://doi.org/10.5194/essd-14-3835-2022); the LCZ Generator makes a map for any city from training areas. {abs} [Demuzere, Kittner and Bechtel 2021, Front. Environ. Sci. 9 [V]](https://doi.org/10.3389/fenvs.2021.637455)

#### Inferences

- **T_mrt is the missing link between the infrastructure's geometry and people** (derived here). architecture's `panes` and `sun` already compute direct sun and the visible sky at a point among neighbours; the urban studio already places people by GHS-POP. T_mrt at pedestrian height needs, beyond them, diffuse and reflected shortwave (a sky model and surface albedos), longwave from walls and ground (surface temperatures from §16's energy balance or from air temperature), and the six-direction weighting. A SOLWEIG-like module belongs in urban science, on physis's radiation (planned). It should be checked against SOLWEIG's published cases, which is possible because UMEP is open, though GPL-3.0 code must be read as a reference and not copied into MIT files.
- **UTCI's operational polynomial is a fixture** once T_mrt exists. Its coefficients are published (Bröde et al.'s supplementary material and the reference Fortran), and its validity domain (air temperature −50 to +50 °C, T_mrt − T_a up to 70 K, wind 0.5–17 m s⁻¹) should be enforced as a refusal outside it, as the infrastructure's conventions require (derived here; ranges {mem}).
- **LCZ classification needs only geometry the infrastructure has** (derived here). The city model's buildings give height, building fraction and sky view factor per cell. Stewart and Oke's property ranges then classify each cell, as a declared scheme in the style of the urban studio's indicators, with the Demuzere map as an independent check. It belongs in urban science (`classification` already classifies streets).

#### Gaps

- Comfort indices are validated against people's reported sensation in few climates; their thresholds of "strong heat stress" are not universal.
- T_mrt models disagree most under trees and near sunlit walls.
- The T_mrt weights, absorption coefficients and UTCI validity ranges are from memory (eq. M).

---

### 18. Observational Records of Temperature, Radiation and Carbon Dioxide Agree Within Stated Ensembles, and Each Comes with Terms of Reuse That Must Be Checked Before It Is Fetched

#### Takeaway

Global temperature records now come as uncertainty ensembles (HadCRUT5's 200 members, GISTEMP's), with Berkeley Earth and ERA5 as independent checks. Satellite radiation (CERES EBAF) gives the top-of-atmosphere imbalance, which has roughly doubled since 2005. Mauna Loa and the ice cores give CO₂ over 800 kyr. Annual syntheses (Forster et al.'s indicators, the Global Carbon Budget) give consistent forcing, warming and budgets. These records are the reference values for every reduced model above. Their terms differ: the Open Government Licence (HadCRUT5), CC BY 4.0 (CMIP6, ERA5 through Copernicus), no stated licence but a requested citation (NOAA GML, LR04). The data library holds ERA5 only through Open-Meteo and none of the others.

#### Cited Findings

- HadCRUT5 blends land air and sea-surface temperature anomalies on a 5° grid, monthly since 1850, with a 200-member ensemble of measurement and bias uncertainty and a statistically infilled analysis. {abs} [Morice et al. 2021, J. Geophys. Res. Atmos. 126 [V]](https://doi.org/10.1029/2019JD032361) Its current version is 5.2.0.0 under the Open Government Licence v3. [V]
- GISTEMP's uncertainty model {abs} [Lenssen et al. 2019, J. Geophys. Res. Atmos. 124:6307–6326 [V]](https://doi.org/10.1029/2018JD029522) and its v4 ensemble {abs} [Lenssen et al. 2024, J. Geophys. Res. Atmos. 129 [V]](https://doi.org/10.1029/2023JD040179); ERSSTv5 gives the sea-surface temperatures many records use. {abs} [Huang et al. 2017, J. Climate 30:8179–8205 [V]](https://doi.org/10.1175/JCLI-D-16-0836.1)
- Berkeley Earth's land–ocean record is an independent statistical reconstruction. {abs} [Rohde and Hausfather 2020, Earth Syst. Sci. Data 12:3469–3479 [V]](https://doi.org/10.5194/essd-12-3469-2020)
- ERA5 is ECMWF's global reanalysis, hourly at about 31 km, from 1940. {abs} [Hersbach et al. 2020, Q. J. R. Meteorol. Soc. 146:1999–2049 [V]](https://doi.org/10.1002/qj.3803)
- CERES EBAF gives top-of-atmosphere fluxes adjusted to the ocean heat uptake. {abs} [Loeb et al. 2018, J. Climate 31:895–918 [V]](https://doi.org/10.1175/JCLI-D-17-0208.1) Satellite and ocean data together show Earth's heating rate approximately doubled between 2005 and 2019. {abs} [Loeb et al. 2021, Geophys. Res. Lett. 48 [V]](https://doi.org/10.1029/2021GL093047) The Earth's heat inventory places about 89 % of the energy gained since 1960 in the ocean. {abs} [von Schuckmann et al. 2023, Earth Syst. Sci. Data 15:1675–1709 [V]](https://doi.org/10.5194/essd-15-1675-2023)
- Keeling et al. reported the Mauna Loa record. {abs} [Keeling et al. 1976, Tellus 28:538–551 [V]](https://doi.org/10.1111/j.2153-3490.1976.tb00701.x) Meinshausen et al. compiled the historical greenhouse-gas concentrations used to force CMIP6. {abs} [Meinshausen et al. 2017, Geosci. Model Dev. 10:2057–2116 [V]](https://doi.org/10.5194/gmd-10-2057-2017)
- Forster et al. update the indicators of global climate change each year (forcing, warming, human-induced warming, remaining budget). {abs} [Forster et al. 2023, Earth Syst. Sci. Data 15:2295–2327 [V]](https://doi.org/10.5194/essd-15-2295-2023); [Forster et al. 2024, Earth Syst. Sci. Data 16:2625–2658 [V]](https://doi.org/10.5194/essd-16-2625-2024); [Forster et al. 2025, Earth Syst. Sci. Data 17:2641–2680 [V]](https://doi.org/10.5194/essd-17-2641-2025) The Global Carbon Budget does the same for emissions and sinks. {abs} [Friedlingstein et al. 2023, Earth Syst. Sci. Data 15:5301–5369 [V]](https://doi.org/10.5194/essd-15-5301-2023); [Friedlingstein et al. 2025, Earth Syst. Sci. Data 17:965–1039 [V]](https://doi.org/10.5194/essd-17-965-2025)

#### Inferences

- **Every reduced model in the climate domain should have a historical-run check against these records** (derived here). Its observed counterparts are the global mean temperature (HadCRUT5 with its ensemble), the imbalance (CERES), CO₂ (Mauna Loa and Meinshausen et al.) and the carbon sinks (the Global Carbon Budget). The checks should be scored against the observational ensemble, not a single series.
- **The registry entries are small** (sizes and terms in *Test Cases and Small Records*); each needs its licence recorded beside it.

#### Gaps

- Coverage bias in the Arctic and Africa before the satellite era remains the main uncertainty of the early record.
- The CERES imbalance's absolute value rests on ocean heat content, not on the satellites alone.

---

## Insufficiency in the Infrastructure

The climate domain (`domains/climate`, a bridge at height 4, status draft) holds eleven C++ modules and the JavaScript `zones`. Its README lists only `zones`, `energy_balance` and `overturning`, with `coupled`, `variability` and `orbital_forcing` planned. It does not mention the nine modules added by ADRs 0195 and 0197 (`memory_lag`, `predictability`, `renormalization`, `landscape`, `geochem_sphere`, `cascades`, `rtipping`, `attribution`, `adaptation`), so the README no longer matches the code. `module.json` declares klimax among its foundations, as the CMake file uses it.

| What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|
| `climate/energy_balance`: zero-dimensional Budyko–Sellers EBM, ramp and tanh albedo, folds in closed form; A and B "from memory" | North's diffusive EBM on the sphere (Legendre steady state, ice edge, seasonal cycle, sea-ice layer); constants checked against North et al. 1981 (§1) | first | climate; the spherical Laplacian moved to physis |
| `climate/memory_lag`: two-layer model with efficacy, Joos IRF, scalar ice anomaly, ENSO and ice–albedo DDEs on `klimax::memory`, ECS, TCR, ZEC | the two-layer model as a module with Geoffroy's analytic responses; Gregory regression; parameters as a declared, sourced distribution (FaIR's calibration); TCRE, ZEC and sea-ice-per-emission checks (§1, §2, §10, §12) | first | climate |
| `climate/overturning`: Stommel with Cessi's exchange law in Berglund and Gentz's form, folds exact | Welander's and Rahmstorf's models; a nonlinear equation of state (oceanography's `seawater`, TEOS-10, is planned only) (§4) | next | climate; seawater in oceanography |
| `climate/cascades`: Wunderling et al.'s coupled cusp network on `klimax::cycles`, overshoot | thresholds and interactions as a versioned data file with sources and grades (Armstrong McKay et al., Kriegler et al.); ensembles over their ranges (§13) | first | climate (data beside the module) |
| `climate/rtipping`: rate-induced tipping (compost bomb and three others), critical rates by bisection | joint scoring of kinesis's detectors on every canonical mechanism, including a Hopf (§9) and a periodic-orbit fold (§7) | next | kinesis's checks |
| `climate/attribution`: regularised optimal fingerprinting, time of emergence | event attribution (probability ratio with non-stationary GEV, Philip et al.'s protocol) (§15) | next, after tyche's GEV | climate |
| `climate/predictability`: ensemble skill, CRPS, Brier decomposition, error-growth fits | Lorenz-84 and Lorenz-96 as declarations (§6) | later | kinesis's catalogue |
| `climate/landscape`, `climate/geochem_sphere`, `climate/renormalization` (ADR 0195): potential landscapes with a Ruppeiner metric, chemistry–climate PDE with Turing patterns on S², renormalisation of fields and teleconnection networks | an explicit grade: these are speculative constructions with no validation against records; `geochem_sphere::ZonalBandOperator` (a conservative cos φ-weighted Laplacian) is general and should move down | next (review) | physis for the operator; the rest kept, marked seed |
| `climate/adaptation` (ADR 0197): adaptation-lag ratios, disaster ratchets, rankings with a care-ethics guardrail | review of placement: it is social, not climate dynamics | later | risk-management or the planned climate-risk bridge |
| none: physis `radiation` planned only | Planck's law, grey and band radiative transfer, radiative–convective equilibrium, the forcing of CO₂ from a line-by-line or band model; longwave exchange among urban surfaces | first | physis |
| none in tyche | GEV and GPD by maximum likelihood and probability-weighted moments, non-stationary parameters, return levels with profile intervals (§15) | first | tyche |
| none: astronomy's DE440 spans 1849–2150 | Berger 1978 series (±1 Myr), Laskar's tables (to about 50 Myr), daily insolation (§9) | first | astronomy (elements); climate (insolation, the README's planned `orbital_forcing`) |
| Joos IRF inside `memory_lag` only | carbonate chemistry (checked against PyCO2SYS), a logarithmic land sink, FaIR-type carbon pools with temperature dependence (§3) | next | oceanography's planned `biogeochemistry`; climate |
| ENSO DDE inside `memory_lag` | recharge oscillator with noise and seasonal coupling; a Zebiak–Cane-type intermediate model (§5) | next | climate `variability` (planned) |
| none | Hasselmann's model and a monsoon box model labelled with its dispute (§6) | next | climate `variability` |
| none (the README plans a cryosphere domain, priority 3.4) | Stefan's law and the Eisenman–Wettlaufer column; SIA with Halfar and Bueler tests; a flowline with Schoof's grounding line (§7, §8) | next | cryosphere domain; Glen's law and the SIA in physis `continuum` |
| none | pattern scaling with AR(1) variability, scored against ClimateBench with internal variability counted (§14) | next | climate (`emulation`) |
| none | quantile delta mapping; perfect-prognosis regression (§15) | later | climate (`adjustment`) |
| architecture `environment` (sun, shade, visible sky, daylight factor, envelope heat, Δ₃ heat of rooms and massings); urban-science `section` (sky view factor at a centreline) | urban energy balance (OHM + LUMPS slab), heat island, mean radiant temperature, UTCI and PET, LCZ classification (§16, §17) | first | urban science, on physis `radiation` |
| meteorology: `radiation_budget`, `boundary_layer`, `moist`, `chemistry` planned | an urban boundary layer for the heat island's vertical extent; radiative–convective equilibrium | later | meteorology |
| data registry: `koppen-geiger`, `ncep-r1-climatology`, `oisst`, `terraclimate-normals`, `open-meteo-hourly` (ERA5 via Open-Meteo), GFS, IFS, AIFS, Pangu, WW3 | HadCRUT5, GISTEMP, Berkeley Earth, CERES EBAF, Mauna Loa CO₂, Global Carbon Budget, Forster et al.'s indicators, CMIP6 (ESGF), RCMIP, LR04, EPICA Dome C, ClimateBench, the global LCZ map (§18) | first (the small records) | data library |
| kinesis's catalogue holds Lorenz-63, not these | Lorenz-84, the Eisenman–Wettlaufer column, Saltzman–Maasch, the recharge oscillator, Imbrie and Imbrie (§5–§9) | next | kinesis |

## Test Cases and Small Records

**Closed forms** (derived or recomputed here; the section gives each derivation and flags formulas from memory):

1. Zero-dimensional EBM: T* = (Q(1 − α) − A)/B, restoring rate B/C (§1, eq. code).
2. Two-layer model (C = 7.3, C_D = 106, λ = 1.13, γ = 0.73, ε = 1, F₂ₓ = 3.7): τ_f = 3.88 yr, τ_s = 241.6 yr, a_f = 0.594, ECS = 3.27 K, TCR = 2.014 K (§1).
3. Gregory regression on it: exact for ε = 1; for ε = 1.28 and 4×CO₂, 6.10 K apparent against 6.55 K true (§12).
4. Joos IRF airborne fraction: 0.596, 0.409, 0.235 at 20, 100, 1000 yr; 100-yr integral 52.4 yr (§3). CO₂ doubling: 5.35 ln 2 = 3.71 W m⁻² (§2).
5. Stommel at fixed temperature: fold at f = 1/4, x = 1/2; Cessi form: y± = 2/3 ± √(η² − 3)/(3η) (§4).
6. Recharge oscillator: neutral at μ = 2/3, period ≈ 41 months; delayed oscillator (a = 0.25, b = 0.75): δ_c = 1.741, period 8.89 (§5).
7. Stefan's law: 2.14 m for 4000 freezing degree-days (§7). Halfar exponents 1/9, 1/18, 4/3, 3/7; Nye 4.73 km at 1000 km; Schoof exponent 4.75 (§8).
8. Insolation (e = 0): 433.2 W m⁻² equator at equinox, 541.4 W m⁻² pole at solstice, 172.3 W m⁻² pole annual mean (§9).
9. Cusp folds at ±√(4/27) = ±0.3849 (§13). Gumbel z₁₀₀ = μ + 4.600σ (§15).
10. Canyon sky view factor 0.707, 0.447, 0.243, 0.164 for H/W = 0.5, 1, 2, 3; Oke's two fits differ by up to 1.5 K (§16).

**Small open records** (sizes approximate, {mem} unless stated; terms checked where marked [V]):

| Record | Size | Terms | Where |
|---|---|---|---|
| HadCRUT5 global annual and monthly means (v5.2.0.0) | ~175 annual, ~2,100 monthly rows; gridded 200-member ensemble several GB | Open Government Licence v3 [V] | metoffice.gov.uk/hadobs/hadcrut5 |
| NOAA GML Mauna Loa CO₂ (monthly, annual) | ~800 monthly rows from 1958 | no licence stated; credit Lan (NOAA GML) and Keeling (Scripps) requested [V] | gml.noaa.gov/webdata/ccgg/trends/co2/co2_mm_mlo.csv |
| LR04 benthic stack | ~2,100 rows, 5.3 Myr | no terms beyond a requested citation [V] | lorraine-lisiecki.com/stack.html |
| CMIP6 global means and fields (DECK, historical, ScenarioMIP) | per variable and model, MB to GB | CC BY 4.0 with data citation and acknowledgement [V] | ESGF nodes |
| GISTEMP v4 global means | ~145 annual rows | NASA data; licence not checked: flag | data.giss.nasa.gov/gistemp |
| Berkeley Earth land–ocean global means | ~175 annual rows | licence not checked (believed CC BY): flag | berkeleyearth.org/data |
| CERES EBAF TOA global means | ~300 monthly rows from 2000 | NASA open data, registration may be required: flag | ceres.larc.nasa.gov |
| Global Carbon Budget tables | a few spreadsheets | licence not checked (believed CC BY 4.0): flag | globalcarbonbudget.org |
| Forster et al.'s indicators | annual series of forcing and warming | licence not checked (believed CC BY 4.0): flag | the ESSD papers' data repositories |
| EPICA Dome C CO₂ composite and temperature | ~1,900 and ~5,800 rows | NOAA paleoclimatology archive; terms not checked: flag | ncei.noaa.gov (paleoclimatology) |
| Berger 1978 orbital series | tables in the paper | published coefficients; climlab's implementation MIT [V] | the paper; github.com/climlab/climlab |
| La2004 and La2010 orbital solutions | tables of a few MB | terms of reuse not stated: flag before fetching | IMCCE |
| ClimateBench data | a few GB of NorESM2 annual maps | Zenodo record not checked: flag; code MIT [V] | github.com/duncanwp/ClimateBench |
| Global LCZ map (100 m) | several GB GeoTIFF | believed CC BY 4.0, not checked: flag | Zenodo (Demuzere et al. 2022) |
| Urban flux-tower records (Urban-PLUMBER sites, Preston among them) | half-hourly, ~1–5 yr per site | not checked: flag | Urban-PLUMBER's data papers |

## Interfaces to Other Systems

| Model family | State | Inputs | Outputs | Connects to |
|---|---|---|---|---|
| Zero-dimensional and diffusive EBMs | T, or T(x) with an ice edge | insolation (orbital module), forcing F(t), albedo and diffusivity laws | temperature, ice edge, restoring rates, folds | kinesis transitions; FaIR-type models; the urban energy balance's background climate |
| Two- and three-layer models, FaIR-type emulators | upper and deep temperatures, carbon pools | emissions or concentrations, ERF by agent, calibrated parameter distribution | global temperature, imbalance, TCR, ECS, TCRE, ZEC | pattern scaling (§14); risk domains' scenarios; allocation's evaluators |
| Carbon boxes and chemistry | atmospheric CO₂, ocean DIC and alkalinity, land pools | emissions, temperature | concentration, sinks, airborne fraction, pH | industrial ecology's inventories (emissions in); the economics domain's carbon accounts |
| Ocean boxes (AMOC) | ΔT, ΔS or y, z | freshwater forcing p(t), temperature contrast | overturning strength, folds, hysteresis | cascades; kinesis transitions |
| ENSO oscillators | T_E, h_W (or T(t − δ)) | coupling μ, noise, seasonal modulation | Niño-3.4-like index, period, growth | variability; regional impacts; the urban studio's seasonal risk |
| Sea-ice column and thickness distribution | E or g(h) | seasonal shortwave, longwave, ocean heat, transport | thickness, area, albedo | EBMs (albedo); cryosphere; kinesis Floquet tools |
| Ice-sheet SIA and flowline | H(x, y, t), grounding line | surface mass balance, bed, ocean melt, sliding law | volume, sea-level contribution, folds | geophysics (bed, isostasy); coastal risk |
| Glacial-cycle models | V, CO₂, deep-ocean state, regime | insolation, CO₂ forcing | ice volume, terminations | LR04, EPICA records |
| Pattern scaling and emulators | fields as patterns × global mean + AR(1) noise | global temperature from a reduced model | gridded annual fields with variability | downscaling; ecology and urban studio impacts |
| Extremes and attribution | GEV/GPD parameters with covariates | annual maxima or exceedances, global temperature | return levels, probability ratios | disaster-risk vulnerability; tyche descriptive losses |
| Urban energy balance and heat island | surface and canopy temperatures, storage | radiation from geometry (sky view factor), meteorology (ERA5, forecasts), land cover, anthropogenic heat | fluxes, ΔT of the canopy layer | urban science section and city model; architecture environment |
| Mean radiant temperature and comfort | T_mrt field at pedestrian height | sun position (astronomy), DSM, albedos, surface temperatures, meteorology | T_mrt, UTCI, PET, heat-stress classes | urban studio's people (GHS-POP); risk domains (heat as hazard) |
| LCZ classification | class per cell | building heights and footprints, cover fractions | LCZ map | urban energy balance parameters; urban indicators |

## Insufficiency in the Field

- **Climate sensitivity is still uncertain by a factor of about two** (AR6's very likely 2–5 K), and its pattern dependence makes historical estimates biased in a direction that depends on whether the recent eastern Pacific cooling pattern persists, which models do not reproduce.
- **Thresholds of tipping elements rest on expert judgement and few models.** No element has a threshold derived from first principles with a quantified probability, and cascade models rely on elicited interactions.
- **Conceptual models of glacial cycles are not discriminated by the record.** Several structurally different models fit LR04 and EPICA about equally well, so the 100-kyr problem remains open.
- **Early-warning indicators are reliable only for slow bifurcation tipping**, and real forcings are fast, noisy and multiple. Rate- and noise-induced tipping may give no warning.
- **Machine-learned climate emulators extrapolate poorly** and have not beaten pattern scaling on climate (as opposed to weather) once internal variability is counted. Their conservation properties are unproven.
- **Bias adjustment can make projections look better without making them more correct**, and multivariate adjustment can break physical consistency.
- **Urban climate models have improved little in longwave radiation and momentum in a decade**, and the most complex urban schemes do not outperform the simplest. Anthropogenic heat and advection are barely observed.
- **Ice-sheet projections are dominated by poorly constrained basal and calving processes**, including whether the marine ice-cliff instability exists.
- **Observational records disagree most where coverage was poorest** (the Arctic, Africa, the early ocean), and the top-of-atmosphere imbalance's absolute value depends on ocean heat content.
