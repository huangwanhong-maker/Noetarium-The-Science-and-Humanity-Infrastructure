# Part 4. Animals, Populations, Communities and Biodiversity

*Remark.* Every bibliographic record below was checked in this session against Crossref's REST API (a bibliographic query, the record's DOI, authors, year, venue, volume and pages compared with the citation) or, for software, against the repository or the CRAN page that states its licence. A record so checked is marked [V]; one known only from a secondary source (a citing paper, a review, a provider's description of a third party) is marked [S]; one written from memory and not checked is marked [M] and given no DOI. The markers attest the bibliographic record, not the claim. After each claim a content code says how the claim itself is known: {txt} read in full text this session, {abs} from the abstract or the publisher's summary, {mem} from memory. Most claims carry {abs} or {mem}. Formulas written from memory are flagged "(eq. M)"; each is a standard form to be re-derived or checked against its source before it is implemented. Counts of markers are given at the end.

*Scope.* This Part covers the dynamics of animals (and, where the mathematics is shared, plants as populations): single populations, structured populations, communities and food webs, metapopulations and spread, individual-based models, movement, species distributions, macroecology and biodiversity scenarios, wildlife disease, fisheries, eco-evolutionary dynamics, early warnings, empirical dynamic modelling, and the animals of cities. Forests as stands of trees, soils, water and the ocean's physics are other Parts; where a population model needs them they appear under "Interfaces to Other Systems".

*What the infrastructure already holds.* This was read from `domains/ecology/README.md`, the theory note `domains/ecology/theory/the-urban-forest.md` and the root CLAUDE.md. The code was skimmed, not read in full.

- **The ecology domain.**
  - `populations` (24 checks): Lefkovitch matrices with λ, sensitivities, R₀, an affine input and demographic stochasticity.
  - `biodiversity` and `taxonomy`: Hill numbers, Chao estimators, coverage and taxonomic distinctness.
  - `connectivity`: the probability of connectivity, least-cost paths and circuits.
  - `ecosystems`: InVEST's carbon, habitat quality, water yield and soil loss, but not pollination.
  - Planned, with no code: `communities`, `behaviour`, `distributions` and `fisheries`.
- **The foundations beneath.**
  - peira: occupancy, the N-mixture model, closed capture–recapture and distance sampling.
  - tyche: Gaussian HMMs, `spatial` (point patterns; blocked cross-validation, conformal intervals and the area of applicability), `bayes`, `mixed`, `latent`, `time_series` and `census`.
  - kinesis: the catalogue (logistic, Lotka–Volterra, SIR), `balance` (Fisher's front), `induction`, `transitions` and `prisms`.
  - nomos: `agents` and population games.
  - calx: non-negative matrices.
- **Other domains.** Demography's life tables and Leslie projection; evolution's population genetics.

## Part 4.A. Populations

### 1. Unstructured Population Models Are a Small Family of Maps, Flows and Delay Equations Whose Dynamics Are Known Exactly

#### Takeaway

The single-population models are the logistic, Ricker, Beverton–Holt, Hassell, Maynard Smith–Slatkin, the delayed logistic and Nicholson's blowfly equation. Host–parasitoid systems add Nicholson–Bailey and its aggregated variants. The family is small, and its bifurcations are known in closed form. These models are building blocks, used as stock–recruitment relations, as the local map of an integrodifference equation and as the growth term of a reaction–diffusion law. They are also test cases. The hard part is fitting them to short, noisy records (Section 4), not the models themselves. kinesis's catalogue has the logistic flow and map, and its `balance` has logistic and Gompertz growth. No domain holds the Ricker, Beverton–Holt, Hassell or host–parasitoid maps, and nothing in the infrastructure solves delay differential equations.

#### Cited Findings

- **Ricker.** The map $N_{t+1} = N_t \exp[r(1 - N_t/K)]$ (eq. M) was introduced as a stock–recruitment relation for fish [Ricker 1954, J. Fish. Res. Board Can. 11:559–623 [V]](https://doi.org/10.1139/f54-039) {mem}. K is stable for $0<r<2$; the map period-doubles at $r=2$ and is chaotic beyond about 2.69 (eq. M) {mem}.
- **The logistic map.** First-order difference equations pass from stable points through cycles of period $2^n$ to chaos as the growth rate rises; the logistic map is the canonical case [May 1976, Nature 261:459–467 [V]](https://doi.org/10.1038/261459a0) {mem}.
- **Hassell and Maynard Smith–Slatkin.**
  - Hassell's map $N_{t+1} = \lambda N_t (1 + aN_t)^{-b}$ (eq. M) separates growth λ from the severity of density dependence b. Fitted to insect life tables, most field populations lay in the region of a stable point [Hassell 1975, J. Anim. Ecol. 44:283 [V]](https://doi.org/10.2307/3863) {mem}.
  - The analogue $N_{t+1} = \lambda N_t/[1 + (aN_t)^b]$ (eq. M) is [Maynard Smith and Slatkin 1973, Ecology 54:384–391 [V]](https://doi.org/10.2307/1934346) {mem}.
- **Beverton–Holt.** The map $N_{t+1} = RN_t/(1 + N_t/M)$ converges monotonically to $K=(R-1)M$ with the closed-form solution $N_t = KN_0/[N_0 + (K-N_0)R^{-t}]$ (eq. M). It comes from Beverton and Holt's 1957 monograph [M] {mem}.
- **Nicholson–Bailey.** The model $H_{t+1} = \lambda H_t e^{-aP_t}$, $P_{t+1} = cH_t(1-e^{-aP_t})$ has the equilibrium $H^* = \lambda\ln\lambda/[(\lambda-1)ac]$, $P^* = \ln\lambda/a$, which is always unstable (eq. M) [Nicholson and Bailey 1935, Proc. Zool. Soc. Lond. 105:551–598 [V]](https://doi.org/10.1111/j.1096-3642.1935.tb01680.x) {mem}. Negative-binomial escape $(1+aP/k)^{-k}$ stabilises it when $k<1$ (May 1978, [M]) {mem}.
- **Delays.**
  - Hutchinson's delayed logistic $\dot N = rN(t)[1 - N(t-\tau)/K]$ is stable for $r\tau<\pi/2$, with a Hopf bifurcation there and cycles of period about 4τ (eq. M) [Hutchinson 1948, Ann. N. Y. Acad. Sci. 50:221–246 [V]](https://doi.org/10.1111/j.1749-6632.1948.tb39854.x) {mem}.
  - Delays were carried into discrete models in [May et al. 1974, J. Anim. Ecol. 43:747 [V]](https://doi.org/10.2307/3535) {mem}.
- **Nicholson's blowflies.**
  - Cultures fed a fixed ration cycled with a period of about 35–40 days [Nicholson 1954, Aust. J. Zool. 2:9–65 [V]](https://doi.org/10.1071/ZO9540009); [Nicholson 1957, Cold Spring Harb. Symp. Quant. Biol. 22:153–173 [V]](https://doi.org/10.1101/sqb.1957.022.01.017) {mem}.
  - The cycles are explained by $\dot N = PN(t-\tau)e^{-N(t-\tau)/N_0} - \delta N(t)$ (eq. M) [Gurney, Blythe and Nisbet 1980, Nature 287:17–21 [V]](https://doi.org/10.1038/287017a0) {mem}.
  - The series is the standard test of synthetic likelihood [Wood 2010, Nature 466:1102–1104 [V]](https://doi.org/10.1038/nature09319) {mem}.
- **Tribolium.** Flour beetles moved through the bifurcations of the stage-structured LPA map when adult mortality was manipulated, including chaos [Costantino et al. 1997, Science 275:389–391 [V]](https://doi.org/10.1126/science.275.5298.389) {mem}. Transients near its saddles were detected [Cushing et al. 1998, J. Anim. Ecol. 67:298–306 [V]](https://doi.org/10.1046/j.1365-2656.1998.00194.x) {mem}.
- **Transients.** Long transients are often what is observed, not the attractor [Hastings et al. 2018, Science 361:eaat6412 [V]](https://doi.org/10.1126/science.aat6412) {mem}.

#### Inferences

- **Where.** The maps name populations, so they belong in ecology `populations`, which plans "logistic, delayed and harvested growth". Their bifurcation analysis is kinesis's. A DDE solver is missing (derived here). It needs the method of steps with Hermite interpolation of the history (Bellen and Zennaro, [M]) in calx, the declaration of a delay in kinesis's language, and the characteristic equation $\lambda + re^{-\lambda\tau}=0$ for stability.
- **Order.**
  1. The maps, each checked against its equilibrium and first bifurcation.
  2. The DDE solver, checked against Hutchinson's Hopf point and the blowfly cycle.
  3. Harvest (constant catch, effort or threshold) as an input to every map, shared with `fisheries` (Section 18).
- **Fitting.** Offer each map as a kinesis template for `induction`. Pair it with tyche's state-space machinery, since deterministic least squares on a noisy record is the wrong estimator (Section 4).

#### Gaps

- No single-species form wins on real series. Selection among Ricker, Beverton–Holt, θ-logistic and Gompertz is dominated by observation error and series length.
- Allee effects, essential for small and invading populations, are absent from the forms above, and their evidence in time series is weak (Gregory et al. 2010, [S]) {mem}.

### 2. Structured Population Models Reduce to the Spectral Theory of Positive Operators, and the Integral Projection Model Is the Continuous Case of the Matrix Model the Domain Already Holds

#### Takeaway

A population classified by age (Leslie), stage (Lefkovitch) or a continuous trait (the integral projection model, IPM) is projected by a positive linear operator.

- Its growth rate is the dominant eigenvalue.
- Its stable structure and reproductive values are the eigenvectors.
- Its sensitivities are the eigenvalue's derivatives.

The ecology domain's `populations` and the demography domain's `projection` hold the matrix case with exact sensitivities. Missing are the IPM (a kernel discretised by quadrature, with pitfalls of its own), density dependence and environment inside the operator, and readers for COMPADRE and COMADRE.

#### Cited Findings

- **Leslie and Lefkovitch.** Age-classified projection $n(t+1)=An(t)$ has its growth rate solving $1=\sum_x\lambda^{-x}l_xm_x$ (eq. M) [Leslie 1945, Biometrika 33:183–212 [V]](https://doi.org/10.1093/biomet/33.3.183) {mem}. Stages in which individuals may remain are added in [Lefkovitch 1965, Biometrics 21:1 [V]](https://doi.org/10.2307/2528348) {mem}.
- **The IPM.**
  - The model is $n(z',t+1)=\int_L^U[P(z',z)+F(z',z)]n(z,t)\,dz$ with $P = s(z)G(z'\mid z)$ (eq. M), each vital rate a regression on individuals [Easterling, Ellner and Dixon 2000, Ecology 81:694–708 [V]](https://doi.org/10.1890/0012-9658(2000)081[0694:SSSAAN]2.0.CO;2) {mem}.
  - Its general theory is in [Ellner and Rees 2006, Am. Nat. 167:410–428 [V]](https://doi.org/10.1086/499438) {mem}, and varying environments with stochastic growth rates are in [Rees and Ellner 2009, Ecol. Monogr. 79:575–594 [V]](https://doi.org/10.1890/08-1474.1) {mem}.
  - The textbook is [Ellner, Childs and Rees 2016, Springer [V]](https://doi.org/10.1007/978-3-319-28893-2).
- **Implementation hazards** are eviction beyond $[L,U]$, the mesh size needed for λ to converge, the choice of growth distribution, and parameter uncertainty [Merow et al. 2014, Methods Ecol. Evol. 5:99–110 [V]](https://doi.org/10.1111/2041-210X.12146) {mem}.
- **Databases.** COMPADRE (plants) [Salguero-Gómez et al. 2015, J. Ecol. 103:202–218 [V]](https://doi.org/10.1111/1365-2745.12334) and COMADRE (animals) [Salguero-Gómez et al. 2016, J. Anim. Ecol. 85:371–384 [V]](https://doi.org/10.1111/1365-2656.12482) hold matrices with sources and metadata. They are described as open for research and teaching; I found no licence statement [S].
- **Software (licences checked on CRAN).**
  - `popbio`, GPL-3 [Stubben and Milligan 2007, J. Stat. Softw. 22(11) [V]](https://doi.org/10.18637/jss.v022.i11).
  - `popdemo` GPL ≥ 2; `Rage` and `Rcompadre` GPL-3; `ipmr` MIT.
  - `IPMpack` [Metcalf et al. 2013, Methods Ecol. Evol. 4:195–200 [V]](https://doi.org/10.1111/2041-210x.12001) is archived.

#### Inferences

- **Exists.** `domains/ecology/populations/include/ecology/populations/stages.hpp` (on calx `nonnegative`) and the demography domain's Leslie projection share methods and differ only in subject, human or non-human (derived here).
- **Next: the IPM in `populations`.**
  - The kernel is declared from tyche's regressions and discretised by calx's quadrature.
  - Eviction is handled and its mass reported.
  - Convergence of λ in the mesh is reported.
  - The check is the linear-Gaussian kernel with closed-form λ (Ellner, Childs and Rees 2016) {mem}.
- **Density dependence and environment.** $n(t+1)=A(n,\theta_t)n$, with $\theta_t$ a Markov chain or a climate driver, links Section 3 and climate.
- **Data.** A COMPADRE/COMADRE reader gives thousands of real matrices for regression tests against `popbio`. It must keep the data in the cache only until the licence is settled.

#### Gaps

- Short studies confound parameter uncertainty with environmental variation.
- Most matrices come from one site and a few years, and their transfer to cities is untested.


### 3. Stochastic Population Models Separate Demographic from Environmental Noise, and Their Currency Is the Stochastic Growth Rate and the Distribution of Times to Extinction

#### Takeaway

Chance enters a population in two ways that scale differently:

- **demographic stochasticity**, the independent fates of individuals, gives a variance of the change in N proportional to N;
- **environmental stochasticity**, shared fluctuations in vital rates, gives a variance proportional to N².

In a random environment, a structured population's long-run growth rate is $\log\lambda_s$, which is below the log of the mean matrix's λ. The domain has demographic stochasticity for stage matrices. It lacks environmental stochasticity, $\log\lambda_s$, quasi-extinction probabilities, and the diffusion approximation on which population viability analysis rests.

#### Cited Findings

- **The stochastic growth rate.** $\log\lambda_s = \lim t^{-1}\log\lVert A_t\cdots A_1 n_0\rVert$ governs persistence (eq. M) [Tuljapurkar and Orzack 1980, Theor. Popul. Biol. 18:314–342 [V]](https://doi.org/10.1016/0040-5809(80)90057-x) {mem}. Its small-noise approximation is $\log\lambda_s \approx \log\bar\lambda - \frac{1}{2\bar\lambda^2}\sum S_{ij}S_{kl}\operatorname{Cov}(a_{ij},a_{kl})$ (eq. M) {mem}.
- **Time to extinction.** It grows nearly exponentially with carrying capacity under demographic noise alone, but only as a power under environmental noise [Lande 1993, Am. Nat. 142:911–927 [V]](https://doi.org/10.1086/285580) {mem}. WKB methods give its exponent [Ovaskainen and Meerson 2010, Trends Ecol. Evol. 25:643–652 [V]](https://doi.org/10.1016/j.tree.2010.07.009) {mem}.
- **Count-based viability analysis.** Treating $\log N$ as Brownian motion with drift gives quasi-extinction probabilities in closed form [Dennis, Munholland and Scott 1991, Ecol. Monogr. 61:115–143 [V]](https://doi.org/10.2307/1943004) {mem}.
- **Omitted sources of noise.** Demographic heterogeneity and sex ratio, absent from standard models, made laboratory extinction risk higher than predicted [Melbourne and Hastings 2008, Nature 454:100–103 [V]](https://doi.org/10.1038/nature06922) {mem}.
- **Software.** RAMAS and Vortex, the usual tools, are closed [M].

#### Inferences

- **Where.** $\log\lambda_s$ is a Lyapunov exponent of a random product, so it belongs in kinesis, which already reports finite-time exponents with their error (derived here).
- **Extinction.** Quasi-extinction is computed by simulation (calx streams, nomos Gillespie). Exact birth–death chains are solved with physis's phase-type first passage, and serve as test cases.
- **Order.**
  1. The Dennis diffusion PVA (closed forms).
  2. $\log\lambda_s$ for i.i.d. and Markov environments.
  3. Demographic and environmental noise in one stage simulator.

#### Gaps

- Quasi-extinction intervals from 20–30 years of counts span most of [0, 1] {mem}.
- There is no standard way to choose among noise models, catastrophes and Allee effects.

### 4. State-Space Models Are Necessary Because a Single Count Series Confounds Observation Error with Process Noise, and Ignoring It Manufactures Density Dependence

#### Takeaway

Almost every population record is an index observed with error. Ignoring the error inflates both the estimated strength of density dependence and the evidence for it.

The remedy is a state-space model, with two parts:

- a latent process (Gompertz, Ricker, a stage matrix, movement);
- an observation model (Poisson, negative binomial, log-normal, binomial detection).

It is fitted by the Kalman filter, by the Laplace approximation with automatic differentiation (TMB), by MCMC, or by particle filtering and iterated filtering. tyche has Gaussian conditioning, Gaussian HMMs and HMC. It has no general state-space module, no particle filter and no Laplace approximation.

#### Cited Findings

- **The GPDD.** In 627 series fitted by Gompertz models with observation error, at least 45% showed density dependence, though often weak. Ignoring observation error made both the magnitude of and the evidence for it strong [Knape and de Valpine 2012, Ecol. Lett. 15:17–23 [V]](https://doi.org/10.1111/j.1461-0248.2011.01702.x) {abs}.
- **Weak regulation.** In ARMA analyses, longer series more often showed weak regulation. Of series with 20 or more points, over 35% had return times above 6 years [Ziebarth, Abbott and Ives 2010, Ecol. Lett. 13:21–31 [V]](https://doi.org/10.1111/j.1461-0248.2009.01393.x) {abs}.
- **The Gompertz state-space model.** $x_{t+1}=a+bx_t+\varepsilon_t$, $y_t=x_t+\eta_t$ (eq. M) is fitted through the Kalman filter, but its two variances are weakly identified in short series [Dennis et al. 2006, Ecol. Monogr. 76:323–341 [V]](https://doi.org/10.1890/0012-9615(2006)76[323:EDDPNA]2.0.CO;2) {mem}. Earlier tests without observation error: [Dennis and Taper 1994, Ecol. Monogr. 64:205–224 [V]](https://doi.org/10.2307/2937041).
- **Nonlinear models** are fitted by integrating the state likelihood [de Valpine and Hastings 2002, Ecol. Monogr. 72:57–76 [V]](https://doi.org/10.1890/0012-9615(2002)072[0057:FPMIPN]2.0.CO;2) {mem}.
- **A guide.** It covers population, movement and capture–recapture models, all four estimators, and the problems of identifiability [Auger-Méthé et al. 2021, Ecol. Monogr. 91:e01470 [V]](https://doi.org/10.1002/ecm.1470) {abs}.
- **Simulation-based fitting.** Iterated filtering needs only simulations of the process [Ionides, Bretó and King 2006, PNAS 103:18438–18443 [V]](https://doi.org/10.1073/pnas.0603181103) {mem}. It is implemented in `pomp`, GPL-3 [King, Nguyen and Ionides 2016, J. Stat. Softw. 69(12) [V]](https://doi.org/10.18637/jss.v069.i12).
- **TMB** (GPL-2) underlies SAM, SPiCT and `sdmTMB` [Kristensen et al. 2016, J. Stat. Softw. 70(5) [V]](https://doi.org/10.18637/jss.v070.i05).
- **The lynx–hare cycle** is read as a delayed nonlinear autoregression of order 2–3 [Stenseth et al. 1997, PNAS 94:5147–5152 [V]](https://doi.org/10.1073/pnas.94.10.5147); [Bjørnstad and Grenfell 2001, Science 293:638–643 [V]](https://doi.org/10.1126/science.1062226) {mem}.

#### Inferences

- **First: a tyche state-space module.** A latent Markov process with any observation density, in discrete or continuous time, and three estimators:
  1. the Kalman filter and smoother for linear-Gaussian models;
  2. a bootstrap particle filter with an unbiased likelihood, and iterated filtering;
  3. the Laplace approximation, which needs reverse-mode differentiation that calx lacks (its Open Decision 4; this survey supplies a concrete user, derived here).
- **Checks.** A linear-Gaussian Gompertz model with white observation error is ARMA(1,1) (eq. M), so the Kalman likelihood must equal the ARMA likelihood. The particle filter must converge to the Kalman value (derived here).
- **kinesis.** Templates in `induction` should take their observation model from tyche, so that fitting a Ricker map to an index is never least squares on the index.

#### Gaps

- Separating process and observation variance needs replicate surveys, a design question for peira.
- The field leans on TMB and Stan, for which the infrastructure has no equivalent.
- The GPDD's heterogeneity makes cross-taxon conclusions depend on how series are screened {mem}.

## Part 4.B. Communities

### 5. Lotka–Volterra and Consumer–Resource Models Are the Core of Community Dynamics, and Coexistence Theory Gives Them a Decision Procedure

#### Takeaway

Interacting populations are modelled in two ways:

- **phenomenologically**, by generalised Lotka–Volterra, $\dot N_i = N_i(r_i + \sum_j a_{ij}N_j)$;
- **mechanistically**, by consumers depleting resources through saturating functional responses.

Their behaviour is understood: the feasibility and stability of the equilibrium, permanence, the paradox of enrichment, exclusion by $R^*$, and the split of coexistence into niche and fitness differences. All of this is the obvious content of the planned `communities` module. kinesis's catalogue holds only two-species Lotka–Volterra, and nomos's `games` holds the replicator equation, to which n-species Lotka–Volterra is equivalent.

#### Cited Findings

- **Predator and prey.**
  - The Rosenzweig–MacArthur model $\dot N = rN(1-N/K) - aNP/(1+ahN)$, $\dot P = eaNP/(1+ahN) - mP$ is stable when the predator isocline crosses to the right of the prey's hump (eq. M).
  - Enrichment destabilises it into a limit cycle by a Hopf bifurcation [Rosenzweig and MacArthur 1963, Am. Nat. 97:209–223 [V]](https://doi.org/10.1086/282272) {mem}.
- **Competition from shared resources.** Lotka–Volterra competition coefficients follow from consumers sharing resources at fast equilibrium [MacArthur 1970, Theor. Popul. Biol. 1:1–11 [V]](https://doi.org/10.1016/0040-5809(70)90039-0) {mem}.
- **Coexistence theory.**
  - Coexistence is split into stabilising niche differences and equalising fitness differences, with the storage effect and relative nonlinearity as the fluctuation-dependent mechanisms [Chesson 2000, Annu. Rev. Ecol. Syst. 31:343–366 [V]](https://doi.org/10.1146/annurev.ecolsys.31.1.343) {mem}.
  - The theory's assumptions and its calculus of invasion growth rates are reviewed in [Barabás, D'Andrea and Stump 2018, Ecol. Monogr. 88:277–303 [V]](https://doi.org/10.1002/ecm.1302) {mem}.
- **Robustness of coexistence.** The size of the feasibility domain of an interaction matrix measures how robust coexistence is [Saavedra et al. 2017, Ecol. Monogr. 87:470–486 [V]](https://doi.org/10.1002/ecm.1263) {mem}.
- **Higher-order interactions** change predictions of coexistence [Levine et al. 2017, Nature 546:56–64 [V]](https://doi.org/10.1038/nature22898), and stabilise random competitive models [Grilli et al. 2017, Nature 548:210–213 [V]](https://doi.org/10.1038/nature23273) {mem}.
- **The community matrix.** Its inverse predicts responses to press perturbations, but it is hard to estimate from data [Novak et al. 2016, Annu. Rev. Ecol. Evol. Syst. 47:409–432 [V]](https://doi.org/10.1146/annurev-ecolsys-032416-010215) {mem}.
- **Non-feeding interactions** belong in multiplex webs [Kéfi et al. 2012, Ecol. Lett. 15:291–300 [V]](https://doi.org/10.1111/j.1461-0248.2011.01732.x) {mem}.

#### Inferences

- **First content of `communities`.**
  - Generalised Lotka–Volterra: $N^* = -A^{-1}r$, its feasibility, local stability from the eigenvalues of $\operatorname{diag}(N^*)A$, and Volterra–Lyapunov stability. A diagonal $D>0$ with $DA+A^\top D$ negative definite gives global stability (eq. M).
  - The saturated equilibrium as a linear complementarity problem.
  - Holling types I–III and Beddington–DeAngelis responses.
  - $R^*$ (Tilman 1982, [M]).
  - Chesson's invasion growth rates.
- **Reuse.** The Lotka–Volterra–replicator correspondence lets nomos's population-game Lyapunov functions be reused and checked against (derived here).
- **Checks.**
  - The Rosenzweig–MacArthur Hopf point in closed form.
  - The LCP solution against brute-force enumeration of supports for n ≤ 8 (derived here).
- **Fitting.** Interaction coefficients from time series, by sparse discovery in kinesis, need an observation model (Section 4). Otherwise spurious interactions are found.

#### Gaps

- Mapping measured quantities onto model coefficients is the field's main weakness (Novak et al.).
- Coexistence theory remains largely pairwise.

### 6. Food Webs Have Simple Structural Models and Body-Size-Scaled Dynamic Models, and Both Are Testable

#### Takeaway

Who eats whom is reproduced to first order by one-dimensional ordering models parameterised by richness S and connectance C: the cascade, the niche model and the probabilistic niche model. The dynamics on that structure are bioenergetic consumer–resource models whose rates scale with body mass (Yodzis–Innes; the allometric trophic network, ATN). Both have open implementations and are the natural animal compartment between vegetation, as the basal resource, and fisheries.

#### Cited Findings

- **The niche model.**
  - Each species has a niche value $n_i\sim U(0,1)$ and a range $r_i = xn_i$, with $x\sim\mathrm{Beta}(1,\beta)$ and $\beta = 1/(2C)-1$.
  - Its centre is $c_i\sim U(r_i/2,n_i)$, and it eats every species in $[c_i-r_i/2, c_i+r_i/2]$ (eq. M).
  - With only S and C it reproduced seven empirical webs better than the cascade and random models [Williams and Martinez 2000, Nature 404:180–183 [V]](https://doi.org/10.1038/35004572) {mem}.
- **Alternatives and structure.**
  - Latent-trait generalisations: [Allesina, Alonso and Pascual 2008, Science 320:658–661 [V]](https://doi.org/10.1126/science.1156269). Inference from body-size ratios: [Gravel et al. 2013, Methods Ecol. Evol. 4:1083–1090 [V]](https://doi.org/10.1111/2041-210x.12103).
  - Network properties depend on connectance and size [Dunne, Williams and Martinez 2002, PNAS 99:12917–12922 [V]](https://doi.org/10.1073/pnas.192407699) {mem}.
- **Dynamics scaled by body mass.**
  - Rates scale as $M^{-1/4}$ by metabolic type [Yodzis and Innes 1992, Am. Nat. 139:1151–1175 [V]](https://doi.org/10.1086/285380) {mem}.
  - The ATN model is $\dot B_i = r_iG_iB_i - x_iB_i + \sum_j x_iy_{ij}F_{ij}B_i - \sum_k x_ky_{ki}F_{ki}B_k/e_{ki}$, with a Hill exponent q in $F$ (eq. M). Realistic body-mass ratios increased persistence [Brose, Williams and Martinez 2006, Ecol. Lett. 9:1228–1236 [V]](https://doi.org/10.1111/j.1461-0248.2006.00978.x) {mem}.
  - The ATN reproduced Lake Constance's plankton succession [Boit et al. 2012, Ecol. Lett. 15:594–602 [V]](https://doi.org/10.1111/j.1461-0248.2012.01777.x), and animal diversity raised functioning in dynamic webs [Schneider et al. 2016, Nat. Commun. 7:12718 [V]](https://doi.org/10.1038/ncomms12718) {mem}.
  - Generalised models need only elasticities at equilibrium [Gross et al. 2009, Science 325:747–750 [V]](https://doi.org/10.1126/science.1173536) {mem}.
- **Software and data.**
  - `ATNr`, GPL ≥ 2 [Gauzens et al. 2023, Methods Ecol. Evol. 14:2766–2773 [V]](https://doi.org/10.1111/2041-210x.14212).
  - `EcologicalNetworksDynamics.jl`, AGPL-3 (copyleft over a network).
  - `cheddar`, BSD-2, and `bipartite`, GPL (checked).
  - The mangal network database [Poisot et al. 2016, Ecography 39:384–390 [V]](https://doi.org/10.1111/ecog.00976). A methods review is [Delmas et al. 2019, Biol. Rev. 94:16–36 [V]](https://doi.org/10.1111/brv.12433).

#### Inferences

- **Generators.** The niche and cascade models as generators, with expected connectance C checked by Monte Carlo (derived here). Trophic levels by prey-averaging, a linear system.
- **Dynamics.** ATN as a kinesis declaration generated from a web and body masses, with extinctions as events. Graph algorithms come from morphe.
- **Licence.** AGPL and GPL implementations may produce reference values only; no code may enter an MIT library (derived here).

#### Gaps

- Published webs are aggregated, unevenly resolved and static.
- ATN parameters for endotherms and terrestrial webs are poorly constrained.

### 7. Random-Matrix Stability Criteria Are Exact Statements About Ensembles, Not About Real Communities, and Mutualistic and Trophic Architectures Push in Opposite Directions

#### Takeaway

- **May's criterion.** A random community matrix is stable almost surely only if $\sigma\sqrt{SC}<d$.
- **The elliptic law** (Allesina and Tang) adds correlated pairs: predator–prey pairs stabilise, while competition and mutualism destabilise.
- **The cavity method** gives exact phase diagrams of coexistence in random Lotka–Volterra systems.

Real networks are not random. Nested mutualistic and compartmentalised trophic architectures are each associated with stability in their own model families. These results are exact, which makes them ideal checks, but they say little about a particular place.

#### Cited Findings

- **May's criterion** for random community matrices: [May 1972, Nature 238:413–414 [V]](https://doi.org/10.1038/238413a0) {mem}.
- **The elliptic law.** With pair correlation ρ, eigenvalues fill an ellipse with semi-axes $\sigma\sqrt{SC}(1\pm\rho)$ (eq. M) [Allesina and Tang 2012, Nature 483:205–208 [V]](https://doi.org/10.1038/nature10832) {mem}.
- **Random Lotka–Volterra assemblages.**
  - The cavity method, with multiple attractors at strong interaction: [Bunin 2017, Phys. Rev. E 95:042414 [V]](https://doi.org/10.1103/PhysRevE.95.042414) {mem}.
  - About half the species of a random competitive pool coexist, independently of pool size [Serván et al. 2018, Nat. Ecol. Evol. 2:1237–1242 [V]](https://doi.org/10.1038/s41559-018-0603-6) {mem}.
  - Generic assembly patterns: [Barbier et al. 2018, PNAS 115:2156–2161 [V]](https://doi.org/10.1073/pnas.1710352115).
- **Mutualistic networks.**
  - Plant–animal mutualistic networks are nested [Bascompte et al. 2003, PNAS 100:9383–9387 [V]](https://doi.org/10.1073/pnas.1633576100). Nestedness reduces effective competition and raises coexistence [Bastolla et al. 2009, Nature 458:1018–1020 [V]](https://doi.org/10.1038/nature07950) {mem}.
  - The architectures that favour stability differ between trophic networks (compartmented, weakly connected) and mutualistic ones (nested, connected) [Thébault and Fontaine 2010, Science 329:853–856 [V]](https://doi.org/10.1126/science.1188321) {abs}.
  - Structural stability is maximised at intermediate nestedness [Rohr, Saavedra and Bascompte 2014, Science 345:1253497 [V]](https://doi.org/10.1126/science.1253497) {mem}.

#### Inferences

- **Checks.** Sampled spectra against May's and Allesina–Tang's limits (derived here: for S = 500, C = 0.2, the rightmost eigenvalue lies within a few per cent of $\sigma\sqrt{SC}(1+\rho)-d$).
- **Prerequisite.** A general non-symmetric eigensolver (Hessenberg QR) in calx, also needed by kinesis's `transitions`. Whether one already exists in kinesis or physis must be checked (derived here).
- **Mutualistic models in `communities`.** Bastolla's mutualistic Lotka–Volterra model, NODF, and structural stability as a cone volume. Pollination as a service is separate (Section 21).

#### Gaps

- Real community matrices have structure (body size, trophic order) that changes the spectrum, and few are measured.
- Feasibility is as restrictive as stability and is often ignored.

### 8. Community Assembly Is Described by Four Processes, but Its Operational Models Are Still Few

#### Takeaway

Communities are assembled by selection (niche differences, environmental filtering), drift, dispersal and speciation, with historical contingency through priority effects. Mechanistic assembly models are sequential invasions into Lotka–Volterra or consumer–resource systems, whose end states can be computed. The statistical side (trait-based filtering inferred from co-occurrence) is fragile. For the infrastructure, assembly is a simulation over the `communities` module plus a species pool from the distribution models, with outcomes that depend on order (which the allocation domain's machinery for orders of grants already treats in another setting).

#### Cited Findings

- Vellend's synthesis reduces community ecology to four processes: selection, drift, speciation and dispersal [Vellend 2010, Q. Rev. Biol. 85:183–206 [V]](https://doi.org/10.1086/652373) {mem}.
- Sequential invasion of Lotka–Volterra communities reaches end states that are permanent but not necessarily reachable by every order of invasion; some end states require species that later go extinct (the "Humpty Dumpty" effect) [Law and Morton 1996, Ecology 77:762–775 [V]](https://doi.org/10.2307/2265500) {mem}.
- Historical contingency (priority effects) depends on the species pool, niche pre-emption and niche modification [Fukami 2015, Annu. Rev. Ecol. Evol. Syst. 46:1–23 [V]](https://doi.org/10.1146/annurev-ecolsys-110411-160340) {mem}.
- "Environmental filtering" inferred from trait patterns in co-occurrence data cannot be separated from competitive exclusion without demographic data; the term is misused [Kraft et al. 2015, Funct. Ecol. 29:592–599 [V]](https://doi.org/10.1111/1365-2435.12345) {mem}.

#### Inferences

- An assembly simulator over generalised Lotka–Volterra: invade, integrate to the saturated equilibrium (or solve the LCP of Section 5 directly), remove species below threshold, repeat; record the order. Assembly end states versus order is a question of words over an alphabet with an independence relation (morphe's decision 0021 on traces) when two invasions commute (derived here: whether invasions commute is decidable for LV by checking whether the saturated equilibria coincide). This is research, not first priority.
- For cities, the relevant "assembly" is which species of a regional pool can establish in a designed habitat; that needs the species pool from distributions (Section 13), traits, and dispersal through connectivity (Sections 9 and 21).

#### Gaps

- Few assembly models are validated against observed assembly sequences (restorations, new ponds, green roofs).
- Trait-based assembly rules lack demographic grounding (Kraft et al. 2015).

## Part 4.C. Space, Individuals and Movement

### 9. Metapopulation Models Turn a Patch Network into a Leading Eigenvalue, Which Is What the Domain's Connectivity Indices Approximate Without Dynamics

#### Takeaway

A metapopulation is a set of local populations linked by dispersal, each going extinct and being recolonised. Levins's model gives the equilibrium fraction of occupied patches, $p^* = 1 - e/c$. Hanski's incidence function model makes extinction depend on patch area and colonisation on connectivity, and is fitted to one or a few snapshots of occupancy. The metapopulation capacity $\lambda_M$, the leading eigenvalue of a landscape matrix, says whether a network can sustain a species at all. The ecology domain's `connectivity` module computes the probability of connectivity and circuit-theoretic resistances, static indices without extinction–colonisation dynamics; metapopulation capacity is the dynamic counterpart and costs one eigenvalue.

#### Cited Findings

- Levins's model, $\dot p = c\,p(1-p) - e\,p$ (eq. M), has the equilibrium $p^* = 1 - e/c$ and persists only if $c > e$ [Levins 1969, Bull. Entomol. Soc. Am. 15:237–240 [V]](https://doi.org/10.1093/besa/15.3.237) {mem}.
- The incidence function model gives each patch a stationary occupancy probability $J_i = C_i / (C_i + E_i - C_i E_i)$ with extinction $E_i = \min(1, e/A_i^x)$ and colonisation $C_i = S_i^2 / (S_i^2 + y^2)$, connectivity $S_i = \sum_{j \ne i} p_j e^{-\alpha d_{ij}} A_j^b$ (eq. M), and is fitted by logistic-type regression on a snapshot of occupancy [Hanski 1994, J. Anim. Ecol. 63:151 [V]](https://doi.org/10.2307/5591) {mem}. A synthesis of metapopulation dynamics in fragmented landscapes, centred on the Glanville fritillary of Åland, is [Hanski 1998, Nature 396:41–49 [V]](https://doi.org/10.1038/23876) {mem}.
- The metapopulation capacity of a landscape is the leading eigenvalue $\lambda_M$ of $M_{ij} = e^{-\alpha d_{ij}} A_i A_j$ ($i \ne j$, $M_{ii} = 0$; eq. M); a species persists if $\lambda_M > e/c$, and patches can be ranked by their contribution to $\lambda_M$ [Hanski and Ovaskainen 2000, Nature 404:755–758 [V]](https://doi.org/10.1038/35008063) {mem}; the global and local theory is in [Ovaskainen and Hanski 2001, Theor. Popul. Biol. 60:281–302 [V]](https://doi.org/10.1006/tpbi.2001.1548) {mem}.

#### Inferences

- **Cheap and first.** `connectivity` already builds a patch network with distances (Euclidean, least-cost by morphe's Dijkstra, or circuit resistance by physis). Metapopulation capacity is the Perron root of a non-negative symmetric matrix (calx's `nonnegative.hpp` gives it and its eigenvector, so each patch's contribution $\lambda_M$'s sensitivity $v_i^2$ follows). Levins's model and the stochastic patch occupancy model (a Markov chain on $\{0,1\}^n$ with exact stationary law for small $n$ and simulation for large) go in a new module or in `populations`; derived here: a module `metapopulations` within ecology, because it is neither a single population nor a community.
- **Fitting.** The IFM's parameters from occupancy snapshots must account for imperfect detection: peira's single-season occupancy is there; dynamic (multi-season) occupancy with colonisation and extinction (MacKenzie et al. 2003; Section 14) is the missing link and belongs in peira.
- **Urban relevance.** For green-space networks in a city, $\lambda_M$ and each patch's share of it give a defensible "which park matters" ranking that complements the probability of connectivity (derived here).

#### Gaps

- Classic metapopulation theory assumes a binary patch–matrix landscape; real urban landscapes are gradients of quality, for which spatially continuous models or resistance surfaces are better.
- IFM parameters estimated from one snapshot assume stationarity, which a changing city violates.

### 10. Spread and Invasion Speed Have Exact Answers for Reaction–Diffusion and Integrodifference Equations, and Fat-Tailed Kernels Make Spread Accelerate

#### Takeaway

The speed at which a population spreads is, for the Fisher–KPP equation, $c^* = 2\sqrt{rD}$; for an integrodifference equation $n_{t+1}(x) = \int k(x - y) f(n_t(y))\,dy$ with a thin-tailed kernel, $c^* = \min_{s>0} s^{-1}\ln[R_0 M(s)]$, where $M$ is the kernel's moment-generating function; for kernels without one (fat tails), there is no constant speed and spread accelerates. Stage structure and Allee effects modify these formulas in known ways. kinesis's `balance` already runs Fisher's front on a strip and checks its speed against $2\sqrt{rD}$ less Bramson's delay. What is missing is the integrodifference equation, with kernels fitted to dispersal data, and the stage-structured invasion speed.

#### Cited Findings

- Fisher posed $\partial_t u = D\partial_{xx} u + r u(1-u)$ (eq. M) for the spread of an advantageous gene and found the minimal travelling-wave speed $2\sqrt{rD}$ [Fisher 1937, Ann. Eugen. 7:355–369 [V]](https://doi.org/10.1111/j.1469-1809.1937.tb02153.x) {mem}. Skellam applied diffusion with exponential growth to the spread of the muskrat in Europe, the square root of the invaded area growing linearly in time [Skellam 1951, Biometrika 38:196–218 [V]](https://doi.org/10.1093/biomet/38.1-2.196) {mem}.
- Weinberger proved the existence of asymptotic spreading speeds for a broad class of discrete-time growth–dispersal models [Weinberger 1982, SIAM J. Math. Anal. 13:353–396 [V]](https://doi.org/10.1137/0513028) {mem}; Kot and Schaffer introduced integrodifference equations to ecology [Kot and Schaffer 1986, Math. Biosci. 80:109–136 [V]](https://doi.org/10.1016/0025-5564(86)90069-6) {mem}.
- Dispersal kernels fitted to data are often fat-tailed; with such kernels integrodifference equations give accelerating invasions rather than constant-speed waves [Kot, Lewis and van den Driessche 1996, Ecology 77:2027–2042 [V]](https://doi.org/10.2307/2265698) {mem}. Rare long-distance dispersal explains the rapid post-glacial migration of trees (Reid's paradox) [Clark 1998, Am. Nat. 152:204–224 [V]](https://doi.org/10.1086/286162) {mem}.
- For a stage-structured population with stage-specific kernels, the invasion speed is $c^* = \min_s s^{-1}\ln\rho(H(s))$ with $H(s)$ the matrix of projection entries times the kernels' moment-generating functions (eq. M), and its sensitivity to each vital rate and dispersal parameter follows from eigenvector sensitivities [Neubert and Caswell 2000, Ecology 81:1613 [V]](https://doi.org/10.1890/0012-9658(2000)081[1613:DADCAS]2.0.CO;2) {mem}.
- Allee dynamics slow invasions and can stop them (pushed rather than pulled fronts) [Lewis and Kareiva 1993, Theor. Popul. Biol. 43:141–158 [V]](https://doi.org/10.1006/tpbi.1993.1007); [Taylor and Hastings 2005, Ecol. Lett. 8:895–908 [V]](https://doi.org/10.1111/j.1461-0248.2005.00787.x) {mem}.
- Persistence in a habitat patch of finite size under an integrodifference model requires the dominant eigenvalue of the kernel operator restricted to the patch to exceed one; there is a critical patch size [Van Kirk and Lewis 1997, Bull. Math. Biol. 59:107–137 [V]](https://doi.org/10.1007/bf02459473) {mem}.
- Reviews: [Hastings et al. 2005, Ecol. Lett. 8:91–101 [V]](https://doi.org/10.1111/j.1461-0248.2004.00687.x); seed dispersal kernels [Nathan and Muller-Landau 2000, Trends Ecol. Evol. 15:278–285 [V]](https://doi.org/10.1016/s0169-5347(00)01874-7).
- Spreading can evolve: cane toads at the invasion front of Australia have longer legs and move faster, accelerating the invasion [Phillips et al. 2006, Nature 439:803 [V]](https://doi.org/10.1038/439803a) {mem}.

#### Inferences

- **kinesis or ecology.** Integrodifference equations are general (they name no species): a module in kinesis beside `balance` (derived here), computing a step by FFT convolution on a grid (calx has the FFT) or by direct summation on a graph of cells, with a library of kernels (Gaussian, Laplace, exponential-power, Student-t, 2Dt, and fat-tailed ones) and their moment-generating functions; the speed formula as a one-dimensional minimisation (calx's Brent). The ecology domain then supplies kernels fitted to dispersal data and the stage-structured speed of Neubert and Caswell, which reuses `populations`' sensitivities.
- **Checks.** For a Gaussian kernel of variance $\sigma^2$ and linear growth $R_0$, $c^* = \sigma\sqrt{2\ln R_0}$ (eq. M); for a Laplace kernel the formula is transcendental but solvable; simulated fronts on a long 1-D grid must converge to these speeds (derived here). The critical patch size for a Laplace kernel has a closed form (Van Kirk and Lewis) {mem}.
- **Spread in a city** needs the integrodifference equation on a graph of cells with resistance, the carrier kinesis's `balance` already uses (derived here).

#### Gaps

- Long-distance dispersal is rarely measured; kernels' tails are extrapolated, and they decide the predicted speed.
- Human-mediated dispersal (roads, trade) dominates many invasions and is not a kernel on distance.

### 11. Individual-Based Models Are Documented by a Protocol, Calibrated by Patterns, and Implemented Mostly in Interpreted Platforms

#### Takeaway

Individual-based (agent-based) models represent organisms with their own states and rules, so that population patterns emerge from individual behaviour, physiology and space. The field has settled on a documentation standard (the ODD protocol, revised twice), a modelling strategy (pattern-oriented modelling: a model must reproduce several patterns at once), a documentation of testing (TRACE), and calibration by simulation-based inference. Implementations are mostly NetLogo (GPL-2), with a long tail of Java (Repast, MASON), Python (Mesa, Apache-2.0) and bespoke C++. inSTREAM, a model of stream trout driven by flow and temperature, is the standard example of an IBM used to set environmental flows. nomos's `agents` already provides agent-based simulation in stated schedules with reproducible draws by identity; it is the right foundation for ecological IBMs, which then need habitats on grids and physiological energy budgets.

#### Cited Findings

- The ODD protocol (Overview, Design concepts, Details) standardises the description of individual- and agent-based models [Grimm et al. 2006, Ecol. Model. 198:115–126 [V]](https://doi.org/10.1016/j.ecolmodel.2006.04.023) {mem}; its second update extends it to other simulation models and adds guidance [Grimm et al. 2020, JASSS 23(2):7 [V]](https://doi.org/10.18564/jasss.4259) {mem}.
- Pattern-oriented modelling uses multiple patterns observed at different scales to choose model structure and parameters [Grimm et al. 2005, Science 310:987 [V]](https://doi.org/10.1126/science.1116681) {mem}; TRACE documents a model's development, testing and analysis for decision support [Grimm et al. 2014, Ecol. Model. 280:129–139 [V]](https://doi.org/10.1016/j.ecolmodel.2014.01.018) {mem}.
- Stochastic simulation models can be fitted by approximate Bayesian computation, synthetic likelihood or emulators; a review gives the theory and ecological applications [Hartig et al. 2011, Ecol. Lett. 14:816–827 [V]](https://doi.org/10.1111/j.1461-0248.2011.01640.x) {mem}.
- Individual-based models in ecology after four decades: their strengths (local interactions, variation among individuals, adaptive behaviour) and the problem of generality [DeAngelis and Grimm 2014, F1000Prime Rep. 6:39 [V]](https://doi.org/10.12703/P6-39) {mem}.
- inSTREAM 7 simulates trout individuals in a stream with daily flow and temperature, habitat cells from hydraulic models, feeding and predation risk, and is used to assess instream flow management [Railsback, Ayllón and Harvey 2021, River Res. Appl. 37:1294–1302 [V]](https://doi.org/10.1002/rra.3845) {mem}; an earlier version is a U.S. Forest Service technical report [Railsback et al. 2009, PSW-GTR-218 [V]](https://doi.org/10.2737/psw-gtr-218). Its habitat-selection rules (maximising expected fitness over a horizon) were tested against observed patterns [Railsback and Harvey 2002, Ecology 83:1817 [M]] {mem}. inSTREAM's licence: [M] (distributed freely as a NetLogo model; I did not verify a licence text).
- Platforms: NetLogo, GPL-2 (repository licence file read: GNU GPL version 2); Mesa (Python), Apache-2.0 (licence file read); RangeShifter, a platform for eco-evolutionary range dynamics with individual dispersal, GPL-3 for its R package (licence file read) [Bocedi et al. 2014, Methods Ecol. Evol. 5:388 [M]] {mem}.

#### Inferences

- **The base is nomos's `agents`.** It already provides schedules, Gillespie simulation, event logs, spaces and keyed draws.
  - The ecology domain declares organisms (position, mass, stage, reserve), their rules (movement by the step-selection kernel of Section 12) and habitat fields (physis `fields`).
  - Individual energy budgets (DEB, Kooijman 2010, [M]) go to physiology when that domain is founded (derived here).
- **Documentation as data.** ODD's elements become fields of each IBM's declaration, checked for completeness (derived here).
- **Calibration.** heuresis (evolution strategies, surrogates with conformal intervals) and tyche (adaptive Metropolis) supply simulation-based inference; synthetic likelihood (Wood 2010) and ABC are missing as named methods and belong in tyche (derived here).
- **inSTREAM as a later target.** A trout IBM on civil engineering's hydraulics suits river restoration in cities.

#### Gaps

- IBMs are rarely validated out of sample; pattern-oriented calibration can overfit the patterns chosen.
- Few IBMs report seeds and platform versions.
- I did not verify Railsback and Harvey 2002, Bocedi et al. 2014 or Kooijman's DEB book through Crossref.

### 12. Movement Ecology Has Converged on Four Model Families, Each with a Mature Open Implementation in R and None in the Infrastructure

#### Takeaway

Animal tracks are analysed by (i) step-selection functions, which estimate habitat selection and movement jointly by conditional logistic regression on observed versus available steps; (ii) hidden Markov models of behavioural states with step-length and turning-angle distributions; (iii) Brownian bridges for the utilisation distribution between fixes; and (iv) continuous-time stochastic processes (Ornstein–Uhlenbeck with velocity, OUF) fitted by the Kalman filter, giving autocorrelated kernel density estimates of home ranges that correct a large negative bias of classical estimators. All four have mature R packages under GPL. The infrastructure has the pieces underneath (nomos's conditional logit, tyche's Gaussian HMMs and Gaussian conditioning, kinesis's OU process and its `prisms` of possible paths under a speed bound) but no movement module; the ecology domain plans one under `behaviour`.

#### Cited Findings

- Movement ecology's paradigm frames movement as the product of internal state, motion capacity, navigation capacity and external factors [Nathan et al. 2008, PNAS 105:19052 [V]](https://doi.org/10.1073/pnas.0800375105) {mem}; tracking makes animals sensors of the planet [Kays et al. 2015, Science 348:aaa2478 [V]](https://doi.org/10.1126/science.aaa2478) {mem}.
- Step-selection functions compare each observed step to random steps from the same start, $f(x_t \mid x_{t-1}) \propto \phi(\ell, \theta)\exp[\beta^\top w(x_t)]$ (eq. M), fitted by conditional logistic regression; the elk–wolf study in Yellowstone introduced them [Fortin et al. 2005, Ecology 86:1320–1330 [V]](https://doi.org/10.1890/04-0953) {mem}. A review of applications is [Thurfjell, Ciuti and Boyce 2014, Mov. Ecol. 2:4 [V]](https://doi.org/10.1186/2051-3933-2-4) {mem}. Integrated step selection analysis estimates the movement kernel's parameters (step length and turning angle) jointly with selection by including their sufficient statistics as covariates [Avgar et al. 2016, Methods Ecol. Evol. 7:619–630 [V]](https://doi.org/10.1111/2041-210X.12528) {mem}; a guide to interpreting the parameters is [Fieberg et al. 2021, J. Anim. Ecol. 90:1027–1043 [V]](https://doi.org/10.1111/1365-2656.13441) {mem}. Software: `amt` (GPL-3, checked) [Signer, Fieberg and Avgar 2019, Ecol. Evol. 9:880–890 [V]](https://doi.org/10.1002/ece3.4823).
- Hidden Markov and state-space models of movement: mixtures of random walks for behavioural states [Morales et al. 2004, Ecology 85:2436 [V]](https://doi.org/10.1890/03-0269); state-space models with location error [Jonsen, Flemming and Myers 2005, Ecology 86:2874–2880 [V]](https://doi.org/10.1890/04-1852); a review [Patterson et al. 2008, Trends Ecol. Evol. 23:87–94 [V]](https://doi.org/10.1016/j.tree.2007.10.009); HMMs with covariates on transition probabilities, random effects and model checking by pseudo-residuals [Langrock et al. 2012, Ecology 93:2336 [V]](https://doi.org/10.1890/11-2241.1) {mem}. Software: `moveHMM` (gamma step lengths, von Mises turning angles; GPL-3, checked) [Michelot, Langrock and Patterson 2016, Methods Ecol. Evol. 7:1308–1315 [V]](https://doi.org/10.1111/2041-210X.12578); `momentuHMM` (multivariate, with location error by multiple imputation; GPL-3, checked) [McClintock and Michelot 2018, Methods Ecol. Evol. 9:1518–1530 [V]](https://doi.org/10.1111/2041-210X.12995).
- The Brownian bridge movement model estimates the utilisation distribution between successive fixes with variance $\sigma_m^2 t(T-t)/T$ plus location error (eq. M) [Horne et al. 2007, Ecology 88:2354–2363 [V]](https://doi.org/10.1890/06-0957.1) {mem}; the dynamic version lets $\sigma_m^2$ vary along the track [Kranstauber et al. 2012, J. Anim. Ecol. 81:738 [V]](https://doi.org/10.1111/j.1365-2656.2012.01955.x) {mem}.
- Continuous-time models: a correlated random walk in continuous time fitted by the Kalman filter, handling irregular fixes [Johnson et al. 2008, Ecology 89:1208–1215 [V]](https://doi.org/10.1890/07-1032.1) {mem} (`crawl`, CC0, checked); the semivariance (variogram) approach to choosing among Brownian, OU and OUF processes [Fleming et al. 2014, Am. Nat. 183:E154 [V]](https://doi.org/10.1086/675504) {mem}; the autocorrelated kernel density estimator [Fleming et al. 2015, Ecology 96:1182 [V]](https://doi.org/10.1890/14-2010.1) {mem}; `ctmm` (GPL-3, checked) [Calabrese, Fleming and Gurarie 2016, Methods Ecol. Evol. 7:1124–1132 [V]](https://doi.org/10.1111/2041-210X.12559).
- On 369 GPS-tracked individuals of 27 species, AKDE's 95% home ranges were on average twice as large as conventional IID-based estimates, and the conventional estimates' negative bias grew as the effective sample size fell [Noonan et al. 2019, Ecol. Monogr. 89:e01344 [V]](https://doi.org/10.1002/ecm.1344) {abs}.
- Mammals' movements in areas of high human footprint were on average one half to one third of those in low-footprint areas [Tucker et al. 2018, Science 359:466 [V]](https://doi.org/10.1126/science.aam9712) {mem}; human disturbance increased mammals' nocturnality across 62 species [Gaynor et al. 2018, Science 360:1232–1235 [V]](https://doi.org/10.1126/science.aar7121) {mem}.
- Movebank stores and shares animal tracking data under study-specific terms [Kays et al. 2022, Methods Ecol. Evol. 13:419 [V]](https://doi.org/10.1111/2041-210X.13767) {mem}; `move2` reads it (GPL ≥ 3, checked).

#### Inferences

- **Order.** Each family maps onto a foundation:
  1. SSF is nomos's conditional logit. Ecology adds only the sampling of available steps and the resulting resistance surface for `connectivity` (Section 21).
  2. HMMs need tyche's `hidden_markov.hpp` generalised from Gaussian emissions to gamma, Weibull, von Mises and binomial emissions, covariate-dependent transitions and pseudo-residuals, through an emission-family interface (derived here).
  3. Brownian bridges are Gaussian densities summed on a grid (ecology).
  4. OU and OUF processes need exact discretisation at irregular times, the Kalman likelihood and AKDE (tyche).

  (1) and (2) come first, then (4), which supplies the home ranges that urban wildlife planning asks for.
- **kinesis's `prisms`** (paths under a speed bound) are a deterministic counterpart of the Brownian bridge, useful for gaps in tracks (derived here).
- **Data.** A Movebank reader respecting each study's licence, and synthetic tracks with known parameters.

#### Gaps

- SSF results depend on the sampling interval; parameters are not comparable across intervals or species without care (Fieberg et al. 2021) {mem}.
- Behavioural states from HMMs are statistical, not behaviours; their number is chosen by criteria that overfit with large data.
- Movement models for urban animals face GPS error in street canyons and sparse fixes; few studies quantify it.

## Part 4.D. Distributions and Biodiversity

### 13. A Presence-Only Species Distribution Model Is an Inhomogeneous Poisson Process, Which Identifies Relative Intensity Only and Fails Where Sampling Is Biased

#### Takeaway

The many species distribution models (SDMs) used in ecology reduce to a few statistical forms. Presence–absence data go to a GLM, GAM or boosted trees. Presence-only data go to an inhomogeneous Poisson point process (IPP) with log-intensity $\log\lambda(x) = \alpha + \beta^\top z(x)$ (eq. M). MaxEnt is that IPP up to the intercept, so presence-only data identify the relative intensity and not prevalence. Sampling bias in the records is then indistinguishable from habitat preference unless it is modelled. Evaluation must use spatially blocked folds and must state where the model extrapolates. tyche's `spatial/prediction.hpp` already does both for linear models: blocked cross-validation, conformal intervals and Meyer and Pebesma's area of applicability. The infrastructure therefore lacks the point-process likelihood and the ecology module `distributions`, not the discipline of evaluation.

#### Cited Findings

- **MaxEnt.**
  - MaxEnt estimates a species' distribution as the maximum-entropy density over the study region subject to matching feature means at presences [Phillips, Anderson and Schapire 2006, Ecol. Model. 190:231–259 [V]](https://doi.org/10.1016/j.ecolmodel.2005.03.026) {mem}.
  - Its statistical explanation for ecologists is [Elith et al. 2011, Divers. Distrib. 17:43–57 [V]](https://doi.org/10.1111/j.1472-4642.2010.00725.x) {mem}, and a practical guide is [Merow, Smith and Silander 2013, Ecography 36:1058–1069 [V]](https://doi.org/10.1111/j.1600-0587.2013.07872.x) {mem}.
  - The Java source was released under MIT [Phillips et al. 2017, Ecography 40:887–893 [V]](https://doi.org/10.1111/ecog.03049) (repository `mrmaxent/Maxent`, licence file read: MIT). Its R reimplementation `maxnet` is MIT (CRAN, checked).
- **Equivalence with point processes.**
  - Poisson point process models solve the "pseudo-absence problem" for presence-only data [Warton and Shepherd 2010, Ann. Appl. Stat. 4:1383–1402 [V]](https://doi.org/10.1214/10-AOAS331) {mem}.
  - MAXENT is equivalent to Poisson regression except for a scale-dependent intercept [Renner and Warton 2013, Biometrics 69:274–281 [V]](https://doi.org/10.1111/j.1541-0420.2012.01824.x) {abs}.
  - IPP and MaxEnt give the same density, and presence-only data identify only relative intensity [Fithian and Hastie 2013, Ann. Appl. Stat. 7:1917–1939 [V]](https://doi.org/10.1214/13-AOAS667) {abs}.
- **Sampling bias.**
  - Records are biased toward accessible and well-surveyed places. Target-group background data approximate the bias [Phillips et al. 2009, Ecol. Appl. 19:181–197 [V]](https://doi.org/10.1890/07-2153.1) {mem}.
  - Pooling survey and collection data for many species corrects the bias [Fithian et al. 2015, Methods Ecol. Evol. 6:424–438 [V]](https://doi.org/10.1111/2041-210X.12242) {mem}.
- **Comparisons of methods.**
  - In 16 methods over 226 species in 6 regions, fitted to presence-only data and evaluated on independent presence–absence data, the novel methods (boosted trees, MaxEnt) consistently outperformed established ones [Elith et al. 2006, Ecography 29:129–151 [V]](https://doi.org/10.1111/j.2006.0906-7590.04596.x) {abs}.
  - Across 33 variants of 15 SDMs, the most precise predictions were often poorly calibrated, and no method performed well for every task [Norberg et al. 2019, Ecol. Monogr. 89:e01370 [V]](https://doi.org/10.1002/ecm.1370) {abs}.
  - Reviews: [Guisan and Thuiller 2005, Ecol. Lett. 8:993–1009 [V]](https://doi.org/10.1111/j.1461-0248.2005.00792.x); [Elith and Leathwick 2009, Annu. Rev. Ecol. Evol. Syst. 40:677–697 [V]](https://doi.org/10.1146/annurev.ecolsys.110308.120159).
- **Evaluation and reporting.**
  - Random folds on spatially, temporally or phylogenetically structured data overstate skill; blocked cross-validation is needed [Roberts et al. 2017, Ecography 40:913–929 [V]](https://doi.org/10.1111/ecog.02881) {mem}. The `blockCV` package implements it [Valavi et al. 2019, Methods Ecol. Evol. 10:225–232 [V]](https://doi.org/10.1111/2041-210X.13107).
  - The area of applicability marks where the predictors are unlike the training data [Meyer and Pebesma 2021, Methods Ecol. Evol. 12:1620–1633 [V]](https://doi.org/10.1111/2041-210X.13650) {mem}.
  - The ODMAP protocol standardises reporting [Zurell et al. 2020, Ecography 43:1261–1277 [V]](https://doi.org/10.1111/ecog.04960) {mem}.
- **Correlative versus process-based models.**
  - Under climate change, process-based range models beat purely correlative SDMs in a virtual-species benchmark, with no clear winner among them [Zurell et al. 2016, Glob. Change Biol. 22:2651–2664 [V]](https://doi.org/10.1111/gcb.13251) {abs}.
  - Process-explicit models are matched to applications in [Briscoe et al. 2019, Ecol. Lett. 22:1940–1956 [V]](https://doi.org/10.1111/ele.13348).
  - The coupling of SDMs to stochastic population models is shown in [Keith et al. 2008, Biol. Lett. 4:560–563 [V]](https://doi.org/10.1098/rsbl.2008.0049) and [Pagel and Schurr 2012, Glob. Ecol. Biogeogr. 21:293–304 [V]](https://doi.org/10.1111/j.1466-8238.2011.00663.x).
- **Software (licences checked on CRAN).** `dismo`, `ENMeval` and `biomod2` are GPL; `spatstat`, `mgcv` and `inlabru` are GPL ≥ 2; `sdmTMB` is GPL-3. Only `maxnet` is permissive.

#### Inferences

- **First: an IPP likelihood in tyche.** Fit it with Berman–Turner quadrature, which turns the likelihood into a weighted Poisson GLM (Berman and Turner 1992, [M]); tyche's GLMs already provide the solver. Add a lasso path, the form of MaxEnt's regularisation, using tyche's penalised regression. Place it in `tyche/spatial` beside `point_patterns.hpp` (derived here).
- **Then: an ecology module `distributions`.**
  - It declares MaxEnt's feature classes (linear, quadratic, product, hinge, threshold) as transforms of covariates.
  - It handles bias by a covariate for observer effort, fixed at a reference value when predicting.
  - It reuses `tyche/spatial/prediction.hpp`'s blocked cross-validation, conformal intervals and area of applicability. That module is linear; derived here, its three questions should be generalised to any predictor through an interface ("fit on these units, predict at those").
- **Inputs from elsewhere.** Covariates come from the climate and geography domains as physis fields. Occurrence records come from GBIF through the data library, filtered by licence (the section "Test Cases and Small Records").
- **Checks.** A MaxEnt fit with linear features must equal the IPP up to the intercept (Renner and Warton 2013).

#### Gaps

- SDMs are correlative: they confound niche, dispersal limitation and biotic interactions, and they extrapolate badly to novel climates.
- Calibration and uncertainty are rarely reported. Predictions with high discrimination (AUC) can be wrong in absolute terms (Norberg et al. 2019).
- I did not verify Berman and Turner 1992 through Crossref.

### 14. Occupancy, Joint and Integrated Distribution Models Handle Imperfect Detection, Co-Occurrence and Several Data Types, and peira Holds Only the Single-Season Core

#### Takeaway

Three extensions of the SDM matter in practice:

- **Occupancy models** separate occurrence from detection by repeated visits, and their dynamic form adds colonisation and extinction between seasons.
- **Joint SDMs** model many species at once with latent factors for residual co-occurrence. HMSC adds traits and phylogeny.
- **Integrated SDMs** share one latent intensity between presence-only, presence–absence and count data, each with its own observation model.

peira's `detection` already holds single-season occupancy, the N-mixture model, closed capture–recapture and distance sampling, each written as Horvitz–Thompson with an estimated inclusion probability. Missing are dynamic occupancy, multi-species and spatial occupancy, open capture–recapture (Cormack–Jolly–Seber, spatial capture–recapture) and the joint and integrated likelihoods.

#### Cited Findings

- **Occupancy models.**
  - Single-season occupancy: occupancy ψ and detection p are estimated from repeated visits [MacKenzie et al. 2002, Ecology 83:2248–2255 [V]](https://doi.org/10.1890/0012-9658(2002)083[2248:ESORWD]2.0.CO;2) {mem}.
  - Dynamic occupancy adds colonisation γ and extinction ε, ψ_{t+1} = ψ_t(1−ε) + (1−ψ_t)γ (eq. M) [MacKenzie et al. 2003, Ecology 84:2200–2207 [V]](https://doi.org/10.1890/02-3090) {mem}.
  - Range dynamics can be mapped with dynamic occupancy models [Kéry, Guillera-Arroita and Lahoz-Monfort 2013, J. Biogeogr. 40:1463–1474 [V]](https://doi.org/10.1111/jbi.12087) {mem}.
- **N-mixture models and software.**
  - N-mixture models estimate abundance from spatially replicated counts [Royle 2004, Biometrics 60:108–115 [V]](https://doi.org/10.1111/j.0006-341X.2004.00142.x) {mem}.
  - `unmarked` fits these hierarchical models, GPL ≥ 3 [Fiske and Chandler 2011, J. Stat. Softw. 43(10) [V]](https://doi.org/10.18637/jss.v043.i10).
  - `spOccupancy` adds single-species, multi-species and integrated spatial occupancy with Gaussian processes, GPL ≥ 3 [Doser et al. 2022, Methods Ecol. Evol. 13:1670–1678 [V]](https://doi.org/10.1111/2041-210X.13897).
- **Joint SDMs.**
  - Joint SDMs model co-occurrence through correlated residuals [Pollock et al. 2014, Methods Ecol. Evol. 5:397–406 [V]](https://doi.org/10.1111/2041-210x.12180) {mem}.
  - A review of joint modelling in community ecology is [Warton et al. 2015, Trends Ecol. Evol. 30:766–779 [V]](https://doi.org/10.1016/j.tree.2015.09.007).
  - HMSC is a hierarchical framework with species' responses depending on traits and phylogeny and with latent factors at several spatial levels [Ovaskainen et al. 2017, Ecol. Lett. 20:561–576 [V]](https://doi.org/10.1111/ele.12757) {mem}.
  - `Hmsc` is the R package, GPL-3 [Tikhonov et al. 2020, Methods Ecol. Evol. 11:442 [V]](https://doi.org/10.1111/2041-210X.13345). Pages from memory.
  - Residual co-occurrence is not evidence of interaction; this caveat is widely stated [Warton et al. 2015] {mem}.
- **Integrated SDMs.**
  - Combining presence-only, presence–absence and count data through a shared intensity: [Dorazio 2014, Glob. Ecol. Biogeogr. 23:1472–1484 [V]](https://doi.org/10.1111/geb.12216); [Koshkina et al. 2017, Methods Ecol. Evol. 8:420–430 [V]](https://doi.org/10.1111/2041-210x.12738); [Fletcher et al. 2019, Ecology 100:e02710 [V]](https://doi.org/10.1002/ecy.2710); [Miller et al. 2019, Methods Ecol. Evol. 10:22–37 [V]](https://doi.org/10.1111/2041-210X.13110); [Isaac et al. 2020, Trends Ecol. Evol. 35:56–67 [V]](https://doi.org/10.1016/j.tree.2019.08.006).
  - `PointedSDMs` (on `inlabru`) is GPL ≥ 3 (CRAN, checked).

#### Inferences

- **First: dynamic occupancy in peira.** It is a two-state hidden Markov model whose emission is the detection history. Its forward algorithm is tyche's HMM with a binomial emission (derived here), which is a second reason for the emission-family interface proposed in Section 12. Multi-species occupancy comes next, with species random effects from tyche's `mixed`.
- **Next: open populations.**
  - The Cormack–Jolly–Seber model for survival from marked animals.
  - Spatial capture–recapture, the camera-trap standard for density: a detection function of distance to an activity centre, integrated over a state-space grid.

  Both belong in peira, beside `capture_recapture.hpp`, which says it holds closed populations only.
- **Joint SDMs** belong in tyche's `latent`, which has factor analysis and latent classes; a probit link with latent factors is the core. The ecology domain declares traits and phylogeny, the latter from the evolution domain's `phylogeny`.
- **Integrated SDMs** follow once Section 13's IPP and dynamic occupancy exist: one likelihood over a shared log-Gaussian intensity, which needs an SPDE or low-rank basis for size (derived here).

#### Gaps

- Occupancy assumes closure within a season and no false positives. False positives, common in acoustic and eDNA surveys, need their own models (Royle and Link 2006, [M]).
- Joint SDMs scale poorly beyond a few hundred species, and their latent factors are not interactions.
- Integrated models are sensitive to misspecifying the most abundant data type, usually presence-only.

### 15. Macroecological Theories Predict Abundance Distributions and Species–Area Curves, but Neutral, Maximum-Entropy and Niche Models Often Predict the Same Curves

#### Takeaway

- **Neutral theory** has closed-form sampling formulas for the species abundance distribution: the log-series in the metacommunity and Etienne's formula with dispersal limitation.
- **METE** derives abundance, body-size and spatial distributions from maximum entropy under a few state variables.
- **Species–area relations** are fitted as power laws or as many alternative curves.
- **MacArthur and Wilson's** equilibrium gives island richness from immigration and extinction.

These are cheap to implement and good test cases. Their weakness is that different mechanisms predict indistinguishable abundance distributions, so fitting a curve does not identify a mechanism. The ecology domain's `biodiversity` (Hill numbers, Chao estimators, coverage and rarefaction through tyche's `classes`) is the natural home for the sampling side.

#### Cited Findings

- **Neutral theory.**
  - Neutral theory predicts relative species abundance with an analytic form fitted to tropical forests [Volkov et al. 2003, Nature 424:1035–1037 [V]](https://doi.org/10.1038/nature01883) {mem}.
  - A sampling formula for neutral biodiversity with immigration from a metacommunity is [Etienne 2005, Ecol. Lett. 8:253–260 [V]](https://doi.org/10.1111/j.1461-0248.2004.00717.x) {mem}.
  - A review of the unified neutral theory at age ten is [Rosindell, Hubbell and Etienne 2011, Trends Ecol. Evol. 26:340–348 [V]](https://doi.org/10.1016/j.tree.2011.03.024). Hubbell's 2001 monograph has no DOI checked [M].
  - Niche and neutral models predict asymptotically equivalent species abundance distributions [Chisholm and Pacala 2010, PNAS 107:15821–15825 [V]](https://doi.org/10.1073/pnas.1009387107) {mem}.
  - More than 27 models of species abundance distributions exist, and single-prediction tests should give way to integration [McGill et al. 2007, Ecol. Lett. 10:995–1015 [V]](https://doi.org/10.1111/j.1461-0248.2007.01094.x) {mem}.
- **METE.**
  - METE: the state variables are area $A_0$, species $S_0$, individuals $N_0$ and metabolic energy $E_0$. Its predicted species abundance distribution is close to the log-series [Harte et al. 2008, Ecology 89:2700–2711 [V]](https://doi.org/10.1890/07-1369.1) {mem}; [Harte and Newman 2014, Trends Ecol. Evol. 29:384–389 [V]](https://doi.org/10.1016/j.tree.2014.04.009).
  - A strong test across 60 communities found the species abundance distribution well predicted but the individual size distribution and the size–abundance relation poorly predicted [Xiao, McGlinn and White 2015, Am. Nat. 185:E70–E80 [V]](https://doi.org/10.1086/679576) {mem}.
- **Species–area relations.**
  - Origin and form: [Arrhenius 1921, J. Ecol. 9:95 [V]](https://doi.org/10.2307/2255763); [Preston 1962, Ecology 43:185 [V]](https://doi.org/10.2307/1931976); a statistical critique in [Connor and McCoy 1979, Am. Nat. 113:791–833 [V]](https://doi.org/10.1086/283438).
  - The `sars` package fits and compares 20 species–area models, GPL-3 [Matthews et al. 2019, Ecography 42:1446–1455 [V]](https://doi.org/10.1111/ecog.04271) {mem}.
  - Fragmentation and habitat-loss extinction estimates from SARs are contested (see "Insufficiency in the Field").
- **Island biogeography.**
  - Richness at equilibrium is where immigration I(S) equals extinction E(S) [MacArthur and Wilson 1963, Evolution 17:373 [V]](https://doi.org/10.2307/2407089).
  - The equilibrium was tested experimentally by defaunating mangrove islands [Simberloff and Wilson 1969, Ecology 50:278–296 [V]](https://doi.org/10.2307/1934856).
  - A long-view review is [Whittaker et al. 2017, Science 357:eaam8326 [V]](https://doi.org/10.1126/science.aam8326).
- **Metabolic theory** scales rates as $M^{3/4} e^{-E/kT}$ (eq. M) [Brown et al. 2004, Ecology 85:1771–1789 [V]](https://doi.org/10.1890/03-9000) {mem}.
- **Software:** `untb` GPL, `meteR` GPL-2 (CRAN, checked).

#### Inferences

- **Order.** The log-series and Etienne's sampling formula need exact large-integer arithmetic (Stirling numbers of the first kind), which morphe's integers without bound and rationals provide (derived here). They belong in ecology `biodiversity`, with fitting by tyche. METE's distributions are maximum-entropy problems with Lagrange multipliers solved by calx's root finders. SARs are curve fits. All three are first-tier test cases, but next-tier priority for use.
- **Island biogeography and urban patches.** MacArthur–Wilson in urban parks connects to Section 21 and to the `connectivity` module's patches.
- **Metabolic scaling** constants also parametrise ATN food webs (Section 6) and Madingley (Section 16). They should be declared once, with their source, in the ecology domain (derived here).

#### Gaps

- The species abundance distribution is a weak test. Mechanisms are distinguished only by dynamics, space or experiments.
- SAR-based extinction forecasts ignore the extinction debt and the matrix around fragments.

### 16. Biodiversity Scenario Models Range from Pressure–Response Tables to a Mechanistic Model of All Heterotrophs, and Their Projections Disagree More than Their Inputs Do

#### Takeaway

Global and regional biodiversity scenarios use three kinds of model:

- **Pressure–response models.** GLOBIO multiplies mean species abundance (MSA) factors for land use, roads, fragmentation, nitrogen and climate. PREDICTS fits mixed models of local diversity against land use and gives the Biodiversity Intactness Index.
- **Correlative macroecological and SDM-based projections.**
- **Mechanistic general ecosystem models.** Madingley simulates cohorts of all heterotrophs by body mass, with metabolic rules.

The BES-SIM intercomparison runs them on the same land-use and climate scenarios. The spread among models exceeds the spread among scenarios for some indicators.

For the infrastructure, a GLOBIO-like pressure–response calculation is simple. It is a product of declared factors on a grid, much like `ecosystems/services.hpp`'s InVEST models. PREDICTS-style mixed models can use tyche's `mixed`. Madingley is a later project.

#### Cited Findings

- **GLOBIO.** GLOBIO3 combines pressure–impact relations from meta-analyses into MSA [Alkemade et al. 2009, Ecosystems 12:374–390 [V]](https://doi.org/10.1007/s10021-009-9229-5) {mem}. GLOBIO4 runs at 10 arc-seconds (about 300 m). It estimates global mean MSA at 0.56 in 2015, with declines by 2050 of −0.02 (SSP1), −0.06 (SSP3) and −0.05 (SSP5) [Schipper et al. 2020, Glob. Change Biol. 26:760–771 [V]](https://doi.org/10.1111/gcb.14848) {abs}. GLOBIO's code licence: [M], not verified.
- **PREDICTS.**
  - Land use reduced local species richness and abundance globally, with the largest losses in the most intensive uses [Newbold et al. 2015, Nature 520:45–50 [V]](https://doi.org/10.1038/nature14324) {mem}.
  - Using over 2 million records for nearly 40,000 terrestrial species, biotic intactness has declined beyond the proposed 10% "safe" boundary across 65% of the terrestrial surface [Newbold et al. 2016, Science 353:288–291 [V]](https://doi.org/10.1126/science.aaf2201) {abs}.
  - The database: [Hudson et al. 2014, Ecol. Evol. 4:4701 [V]](https://doi.org/10.1002/ece3.1303); [Hudson et al. 2017, Ecol. Evol. 7:145–188 [V]](https://doi.org/10.1002/ece3.2579).
  - Insect biodiversity is reshaped by the interaction of agriculture and climate warming [Outhwaite, McCann and Newbold 2022, Nature 605:97–102 [V]](https://doi.org/10.1038/s41586-022-04644-x) {mem}.
- **Madingley.**
  - Madingley simulates the cohorts of all heterotrophs worldwide from metabolic and ecological rules, and reproduces emergent structure and function without fitting to them [Harfoot et al. 2014, PLoS Biol. 12:e1001841 [V]](https://doi.org/10.1371/journal.pbio.1001841) {mem}.
  - The call to "model all life on Earth" is [Purves et al. 2013, Nature 493:295–297 [V]](https://doi.org/10.1038/493295a). The R interface is described in [Hoeks et al. 2021, Glob. Ecol. Biogeogr. 30:1922–1933 [V]](https://doi.org/10.1111/geb.13354); its licence was not verified [M].
- **Intercomparisons and indicators.**
  - BES-SIM protocol for intercomparing biodiversity and ecosystem-service models on harmonised scenarios: [Kim et al. 2018, Geosci. Model Dev. 11:4537–4562 [V]](https://doi.org/10.5194/gmd-11-4537-2018) {mem}.
  - Trends and scenarios from 1900 to 2050 estimate that biodiversity declined by 2–11% in the twentieth century [Pereira et al. 2024, Science 384:458–465 [V]](https://doi.org/10.1126/science.adn3441) {abs}.
  - Bending the curve of terrestrial biodiversity needs combined conservation and food-system action [Leclère et al. 2020, Nature 585:551–556 [V]](https://doi.org/10.1038/s41586-020-2705-y) {mem}.
  - Indicators projected under development scenarios: [Visconti et al. 2016, Conserv. Lett. 9:5–13 [V]](https://doi.org/10.1111/conl.12159).
  - BILBI, high-resolution community-level modelling of compositional turnover: [Hoskins et al. 2020, Environ. Model. Softw. 132:104806 [V]](https://doi.org/10.1016/j.envsoft.2020.104806).

#### Inferences

- **Next: a pressure–response calculator.** It would live in ecology `ecosystems` or a new `scenarios` module: MSA = ∏ MSA_i(pressure_i), with each factor table declared with its source (eq. M, GLOBIO's multiplicative form).
  - Its pressures are inputs from geography (land use), urban science (roads, built area) and climate.
  - It mirrors the existing InVEST habitat-quality model, which declares threats with weights and reach.
  - The infrastructure's rule that no coefficient is any jurisdiction's until declared carries over directly (derived here).
- **Next: PREDICTS models.** These are linear mixed models with study random effects (tyche `mixed`). The PREDICTS database is CC BY 4.0 per the NHM portal [M] and needs a data-library reader.
- **Later: Madingley.** It needs cohort dynamics, metabolic scaling and dispersal on a global grid. It is a candidate for physical-computing-style performance work, not a first task.

#### Gaps

- Pressure–response factors come from space-for-time substitution and assume equilibrium.
- MSA and BII aggregate across species in ways that hide which species are lost.
- Model disagreement is large, and few projections are tested against observed change.

## Part 4.E. Disease, Harvest, Evolution and Forecasting

### 17. Wildlife Disease Models Are Compartmental Systems Whose Threshold Depends on the Form of Transmission, and Vector and Spillover Models Need Climate and Land Use as Inputs

#### Takeaway

The core is the SIR family, $\dot S = -\beta SI/f(N) + \dots$, $\dot I = \beta SI/f(N) - (\gamma+\mu+\alpha)I$ (eq. M, Kermack and McKendrick 1927; Anderson and May 1979).

- **Transmission.** Density-dependent transmission ($f(N)=1$) implies a host threshold density. Frequency-dependent transmission ($f(N)=N$), typical of sexual or vector transmission, does not. Real wildlife rarely shows a sharp threshold.
- **Vector-borne disease.** Ross–Macdonald gives $R_0 = \frac{m a^2 b c\, e^{-g n}}{r g}$ (eq. M, Smith et al. 2012). Its thermal performance curves make it a function of temperature.
- **Computing R₀.** For any compartmental system, $R_0$ is the spectral radius of the next-generation matrix $FV^{-1}$. That is the same Perron-root calculation that the ecology domain's `stages.hpp` already performs for $R_0=\rho(FN)$ in demography (derived here: the code can be shared through calx's `nonnegative`).

The infrastructure has no epidemiology domain. CLAUDE.md plans it on demography; wildlife disease would sit in ecology or in a bridge.

#### Cited Findings

- **Foundations.**
  - The threshold theorem and final-size relation $\ln(S_\infty/S_0) = -R_0(1 - S_\infty/N)$ (eq. M) come from [Kermack and McKendrick 1927, Proc. R. Soc. Lond. A 115:700–721 [V]](https://doi.org/10.1098/rspa.1927.0118) {mem}.
  - Host–pathogen population biology with regulation by disease is in [Anderson and May 1979, Nature 280:361–367 [V]](https://doi.org/10.1038/280361a0) {mem}.
- **R₀ by the next-generation matrix.** [Diekmann, Heesterbeek and Metz 1990, J. Math. Biol. 28:365 [V]](https://doi.org/10.1007/BF00178324); [van den Driessche and Watmough 2002, Math. Biosci. 180:29–48 [V]](https://doi.org/10.1016/S0025-5564(02)00108-6) {mem}.
- **Transmission and thresholds.**
  - How transmission should be modelled, density- versus frequency-dependence: [McCallum, Barlow and Hone 2001, Trends Ecol. Evol. 16:295–300 [V]](https://doi.org/10.1016/S0169-5347(01)02144-9) {mem}.
  - Sharp population thresholds for wildlife disease should not be expected, given stochasticity, heterogeneity and the form of transmission [Lloyd-Smith et al. 2005, Trends Ecol. Evol. 20:511–519 [V]](https://doi.org/10.1016/j.tree.2005.07.004) {mem}.
  - Individual variation in infectiousness (superspreading) makes emergence rarer but more explosive [Lloyd-Smith et al. 2005, Nature 438:355–359 [V]](https://doi.org/10.1038/nature04153) {mem}.
  - Removing parasites prevented the population cycles of red grouse, an experimental demonstration of regulation by a parasite [Hudson, Dobson and Newborn 1998, Science 282:2256–2258 [V]](https://doi.org/10.1126/science.282.5397.2256) {mem}.
- **Vectors.**
  - A synthesis of Ross–Macdonald theory is [Smith et al. 2012, PLoS Pathog. 8:e1002588 [V]](https://doi.org/10.1371/journal.ppat.1002588) {mem}.
  - The thermal biology of mosquito-borne disease shows unimodal responses of transmission to temperature, with optima near 23–29 °C depending on the system [Mordecai et al. 2019, Ecol. Lett. 22:1690–1708 [V]](https://doi.org/10.1111/ele.13335) {mem}.
- **Spillover, biodiversity and cities.**
  - Spillover is a sequence of barriers from reservoir density to human susceptibility [Plowright et al. 2017, Nat. Rev. Microbiol. 15:502–510 [V]](https://doi.org/10.1038/nrmicro.2017.45) {mem}.
  - The dilution effect: biodiversity loss tends to increase transmission [Keesing et al. 2010, Nature 468:647–652 [V]](https://doi.org/10.1038/nature09575) {mem}. A meta-analysis found the biodiversity–disease relationship weak and heterogeneous [Salkeld, Padgett and Jones 2013, Ecol. Lett. 16:679–686 [V]](https://doi.org/10.1111/ele.12101) {abs}.
  - Zoonotic host diversity increases in human-dominated ecosystems [Gibb et al. 2020, Nature 584:398–402 [V]](https://doi.org/10.1038/s41586-020-2562-8) {mem}.
  - Urbanisation changes wildlife disease through resource provisioning, density and contact [Bradley and Altizer 2007, Trends Ecol. Evol. 22:95–102 [V]](https://doi.org/10.1016/j.tree.2006.11.001). The wildlife–livestock–human interface in cities is reviewed in [Hassell et al. 2017, Trends Ecol. Evol. 32:55–67 [V]](https://doi.org/10.1016/j.tree.2016.09.012).
- **Software.** `pomp` (GPL-3) fits partially observed Markov process models by iterated filtering [King, Nguyen and Ionides 2016, J. Stat. Softw. 69(12) [V]](https://doi.org/10.18637/jss.v069.i12); [Ionides, Bretó and King 2006, PNAS 103:18438–18443 [V]](https://doi.org/10.1073/pnas.0603181103).

#### Inferences

- **Next: a compartmental module.** It declares compartments and rates in kinesis's language (a flow, or a reaction network for exact stochastic simulation by Gillespie, which nomos and physis's `chemistry` already provide). It computes $R_0$ by the next-generation matrix and the final size by Brent's root. Placement: wildlife disease in ecology, a planned module `disease`; human epidemiology in the planned epidemiology domain on demography. The two share general parts, such as the next-generation matrix, which belong in kinesis (derived here).
- **Fitting.** Fitting to incidence needs the state-space machinery of Section 4: particle filtering and iterated filtering in tyche.
- **Vectors.** Vector-borne models take temperature fields from climate and meteorology, and land cover from geography. The urban-science domain's heat islands become an input (derived here).

#### Gaps

- Wildlife transmission rates are rarely measured; contact structure is assumed.
- The dilution effect is unresolved and scale-dependent; claims in either direction outrun the evidence.
- I did not verify the Mordecai optima numerically; they are {mem}.

### 18. Fisheries Science Has the Most Mature Population Models in Ecology, Run as Open Integrated Assessments, and Its Weak Point Is the Majority of Stocks That Have Only Catch Data

#### Takeaway

The ladder of fisheries models:

- **Surplus production.** Schaefer: $\dot B = rB(1-B/K) - C$, with $\text{MSY} = rK/4$ at $B_{MSY}=K/2$ and $F_{MSY}=r/2$ (eq. M). Fox and Pella–Tomlinson are the alternatives.
- **Stock–recruitment.** Beverton–Holt and Ricker.
- **The Baranov catch equation.** $C = \frac{F}{F+M} N (1-e^{-(F+M)})$ (eq. M).
- **Age-structured assessment.**
  - Integrated statistical catch-at-age: Stock Synthesis, CC0.
  - State-space models: SAM, GPL-2; SPiCT, GPL-3.
  - All are built on TMB's Laplace approximation with reverse-mode automatic differentiation.
- **Ecosystem models.** Ecopath's mass balance and Ecosim's dynamics; the size-spectrum model mizer.
- **Management strategy evaluation.** Simulates the whole loop of monitoring, assessment and harvest control rule.

The RAM Legacy database (CC BY 4.0) supplies assessed stocks. Most of the world's stocks have only catches, and catch-only methods perform poorly.

The infrastructure holds none of this. The ecology domain plans `fisheries`; calx lacks the reverse-mode differentiation that makes integrated assessments feasible.

#### Cited Findings

- **Surplus production and stock–recruitment.**
  - The exponential surplus-yield model is [Fox 1970, Trans. Am. Fish. Soc. 99:80–88 [V]](https://doi.org/10.1577/1548-8659(1970)99<80:AESMFO>2.0.CO;2). Schaefer 1954 and Pella and Tomlinson 1969 have no DOI checked [M].
  - Ricker's stock–recruitment curve: [Ricker 1954, J. Fish. Res. Board Can. 11:559–623 [V]](https://doi.org/10.1139/f54-039).
- **Integrated assessment.**
  - Statistical catch-at-age dates from [Fournier and Archibald 1982, Can. J. Fish. Aquat. Sci. 39:1195–1207 [V]](https://doi.org/10.1139/f82-157).
  - Stock Synthesis is described in [Methot and Wetzel 2013, Fish. Res. 142:86–99 [V]](https://doi.org/10.1016/j.fishres.2012.10.012) (code `nmfs-ost/ss3-source-code`, licence file read: CC0).
  - Integrated analysis is reviewed in [Maunder and Punt 2013, Fish. Res. 142:61–74 [V]](https://doi.org/10.1016/j.fishres.2012.07.025).
- **State-space assessment.**
  - SAM is a state-space age-structured model with time-varying selectivity [Nielsen and Berg 2014, Fish. Res. 158:96–101 [V]](https://doi.org/10.1016/j.fishres.2014.01.014) (`fishfollower/SAM`, GPL-2, read).
  - SPiCT is a stochastic surplus-production model in continuous time [Pedersen and Berg 2017, Fish Fish. 18:226–243 [V]](https://doi.org/10.1111/faf.12174) (`DTUAqua/spict`, GPL ≥ 3, read).
  - TMB provides the Laplace approximation with automatic differentiation [Kristensen et al. 2016, J. Stat. Softw. 70(5) [V]](https://doi.org/10.18637/jss.v070.i05) (GPL-2, CRAN).
- **Ecosystem models.**
  - Ecopath balances each group's production as $B_i (P/B)_i\, EE_i = \sum_j B_j (Q/B)_j DC_{ji} + Y_i + E_i + BA_i$ (eq. M) [Polovina 1984, Coral Reefs 3:1–11 [V]](https://doi.org/10.1007/BF00306135); [Christensen and Walters 2004, Ecol. Model. 172:109–139 [V]](https://doi.org/10.1016/j.ecolmodel.2003.09.003).
  - Ecosim's foraging-arena dynamics are in [Walters, Christensen and Pauly 1997, Rev. Fish Biol. Fish. 7:139–172 [V]](https://doi.org/10.1023/a:1018479526149), and the source code's capabilities in [Steenbeek et al. 2016, Ecol. Model. 319:178 [V]](https://doi.org/10.1016/j.ecolmodel.2015.06.031). EwE's licence was not verified [M].
  - Rpath, an open reimplementation, is [Lucey, Gaichas and Aydin 2020, Ecol. Model. 427:109057 [V]](https://doi.org/10.1016/j.ecolmodel.2020.109057) (`NOAA-EDAB/Rpath`, a U.S. Government work, read).
  - mizer, a multispecies size-spectrum model, is [Scott, Blanchard and Andersen 2014, Methods Ecol. Evol. 5:1121–1125 [V]](https://doi.org/10.1111/2041-210X.12256) (GPL-3). FishMIP's intercomparison protocol is [Tittensor et al. 2018, Geosci. Model Dev. 11:1421–1442 [V]](https://doi.org/10.5194/gmd-11-1421-2018).
- **Data and status.**
  - The RAM Legacy Stock Assessment Database: [Ricard et al. 2012, Fish Fish. 13:380–398 [V]](https://doi.org/10.1111/j.1467-2979.2011.00435.x).
  - For assessed stocks (about half the reported catch), abundance is on average increasing and at target levels. Regions with less-developed management have about 3-fold greater harvest rates and half the abundance [Hilborn et al. 2020, PNAS 117:2218–2224 [V]](https://doi.org/10.1073/pnas.1909726116) {abs}.
- **Catch-only methods and MSE.**
  - CMSY estimates reference points from catch and resilience [Froese et al. 2017, Fish Fish. 18:506–526 [V]](https://doi.org/10.1111/faf.12190).
  - Catch-only methods estimated biomass status poorly when tested against assessed stocks ("blood from a stone") [Free et al. 2020, Fish. Res. 223:105452 [V]](https://doi.org/10.1016/j.fishres.2019.105452) {mem}.
  - Best practices for management strategy evaluation are in [Punt et al. 2016, Fish Fish. 17:303–334 [V]](https://doi.org/10.1111/faf.12104).

#### Inferences

- **First:**
  - a surplus-production model, deterministic and state-space, the latter on the tyche state-space module of Section 4;
  - Beverton–Holt and Ricker stock–recruitment;
  - yield-per-recruit;
  - the Baranov equation.

  All go in ecology `fisheries`, because each has closed-form test values.
- **Next:**
  - Ecopath mass balance, a linear system solved for missing B or EE with the diet matrix; Rpath's open code serves as reference (derived here);
  - age-structured models, which need reverse-mode differentiation or TMB-like Laplace approximation in calx and tyche.
- **Management strategy evaluation** is a loop of evidence to action: kybernesis's architecture is exactly that form. A harvest control rule is a block whose laws can be declared and checked (derived here).
- **Data.** RAM Legacy into the data library (CC BY 4.0, Zenodo [S]).

#### Gaps

- Natural mortality M and steepness are poorly identified, yet decide reference points.
- Catch-only methods are unreliable, and most stocks are unassessed.
- Ecosystem models are poorly validated.

### 19. Eco-Evolutionary Dynamics Couple Trait Change to Population Change on the Same Time Scale, and the Infrastructure Holds the Two Halves in Separate Domains

#### Takeaway

When evolution is as fast as ecology, models couple population density and trait means. Three frameworks do this:

- **Quantitative genetics.** Lande: $\Delta\bar z = G\,\partial \bar w/\partial \bar z$ (eq. M).
- **Adaptive dynamics.** The canonical equation $\dot x = \tfrac12\mu\sigma^2\hat N(x)\,\partial_y s(x,y)|_{y=x}$ (eq. M, Dieckmann and Law 1996), with evolutionary branching points.
- **Evolutionary IPMs.** Traits are structured states.

Rapid evolution reversed the phase of predator–prey cycles in rotifer–alga chemostats. Cities impose strong selection.

The evolution domain holds population genetics and selection; ecology holds populations. Neither holds the coupling. nomos's population games, with replicator and other dynamics, are the game-theoretic special case.

#### Cited Findings

- **Rapid evolution drives ecological dynamics.**
  - Rapid prey evolution produced long cycles with predator and prey nearly out of phase in rotifer–alga chemostats [Yoshida et al. 2003, Nature 424:303–306 [V]](https://doi.org/10.1038/nature01767) {mem}.
  - The convergence of ecological and evolutionary time is reviewed in [Hairston et al. 2005, Ecol. Lett. 8:1114–1127 [V]](https://doi.org/10.1111/j.1461-0248.2005.00812.x). Methods to measure the impact of rapid evolution on ecological change are in [Ellner, Geber and Hairston 2011, Ecol. Lett. 14:603–614 [V]](https://doi.org/10.1111/j.1461-0248.2011.01616.x).
- **Frameworks.**
  - Phenotypic evolution under selection and drift: [Lande 1976, Evolution 30:314–334 [V]](https://doi.org/10.1111/j.1558-5646.1976.tb00911.x).
  - The canonical equation: [Dieckmann and Law 1996, J. Math. Biol. 34:579–612 [V]](https://doi.org/10.1007/BF02409751). Singular strategies and branching: [Geritz et al. 1998, Evol. Ecol. 12:35–57 [V]](https://doi.org/10.1023/A:1006554906681).
  - Evolutionary demography links life history, quantitative genetics and population dynamics through IPMs [Coulson, Tuljapurkar and Childs 2010, J. Anim. Ecol. 79:1226–1240 [V]](https://doi.org/10.1111/j.1365-2656.2010.01734.x).
  - Theoretical models of eco-evolutionary feedbacks are reviewed in [Govaert et al. 2019, Funct. Ecol. 33:13–30 [V]](https://doi.org/10.1111/1365-2435.13241).
- **Urban evolution.** [Alberti 2015, Trends Ecol. Evol. 30:114–126 [V]](https://doi.org/10.1016/j.tree.2014.11.007); [Johnson and Munshi-South 2017, Science 358:eaam8327 [V]](https://doi.org/10.1126/science.aam8327); and socio-eco-evolutionary dynamics in cities [Des Roches et al. 2021, Evol. Appl. 14:248–267 [V]](https://doi.org/10.1111/eva.13065).

#### Inferences

- **Later: a bridge module.** Coupling density and trait mean is a flow in kinesis's language, with the selection gradient computed by kinesis's exact derivatives (derived here). The pairwise invasibility plot and branching conditions are kinesis bifurcation tools applied to invasion fitness.
- **Placement.** Either ecology declares evolution (it already depends on it, by module.json) and holds `ecoevolution`, or the evolution domain gains a module that declares ecology. The former respects the current order. tyche's `census` (the Price decomposition) already partitions trait change into selection and transmission. It applies directly to eco-evolutionary records (derived here).

#### Gaps

- Additive genetic (co)variances are rarely known for wild populations. Adaptive dynamics assumes rare, small mutations.
- Separating ecological and evolutionary contributions to change in the field is method-dependent.

### 20. Early Warning Signals Work in Experiments and Fail Often in Field Records, and Simple Forecasts Beat Complex Ones on Short Population Series

#### Takeaway

Rising variance and lag-1 autocorrelation before a fold ("critical slowing down") were confirmed in yeast, *Daphnia* and a whole-lake experiment. In 126 long-term field series they detected true change only 9–13% of the time, with more false positives than true ones.

Empirical dynamic modelling (simplex projection, the S-map and convergent cross-mapping on delay embeddings) forecasts nonlinear systems without a mechanistic model. On Tribolium data it beat the correctly specified model fitted by MCMC. Across 2,379 short vertebrate series, however, the random walk was the most accurate forecast.

kinesis's `transitions` already embodies the lesson of the first point: verdicts of signal, no signal or undecidable, with tested power and false-alarm rates. EDM is absent from `induction`. Its reference implementation (cppEDM) carries a non-commercial licence.

#### Cited Findings

- **Theory and experiments.**
  - The theory of early warning signals is [Scheffer et al. 2009, Nature 461:53–59 [V]](https://doi.org/10.1038/nature08227).
  - Experiments: *Daphnia* populations in a deteriorating environment [Drake and Griffen 2010, Nature 467:456–459 [V]](https://doi.org/10.1038/nature09389); yeast [Dai et al. 2012, Science 336:1175–1177 [V]](https://doi.org/10.1126/science.1219805); a whole lake [Carpenter et al. 2011, Science 332:1079–1082 [V]](https://doi.org/10.1126/science.1203672).
  - Trait (body-size) indicators improve the prediction of collapse [Clements and Ozgul 2016, Nat. Commun. 7:10984 [V]](https://doi.org/10.1038/ncomms10984) and preceded the collapse of whale stocks [Clements et al. 2017, Nat. Ecol. Evol. 1:0188 [V]](https://doi.org/10.1038/s41559-017-0188) {mem}.
- **Failures in field records and limits.**
  - In 55 taxa and 126 data sets, variance detected true change in 9% of cases and autocorrelation in 13%. For variance, false positives (53%) exceeded false negatives (38%) [Burthe et al. 2016, J. Appl. Ecol. 53:666–676 [V]](https://doi.org/10.1111/1365-2664.12519) {abs}.
  - Limits to detection: [Boettiger and Hastings 2012, J. R. Soc. Interface 9:2527–2539 [V]](https://doi.org/10.1098/rsif.2012.0125). Selecting series by their transitions is a prosecutor's fallacy [Boettiger and Hastings 2012, Proc. R. Soc. B 279:4734–4739 [V]](https://doi.org/10.1098/rspb.2012.2085).
  - Regime shifts can occur with no warning [Hastings and Wysham 2010, Ecol. Lett. 13:464–472 [V]](https://doi.org/10.1111/j.1461-0248.2010.01439.x).
  - Methods: [Dakos et al. 2012, PLoS ONE 7:e41010 [V]](https://doi.org/10.1371/journal.pone.0041010); `EWSmethods`, MIT [O'Brien et al. 2023, Ecography 2023:e06674 [V]](https://doi.org/10.1111/ecog.06674).
- **Empirical dynamic modelling.**
  - Delay embedding rests on [Takens 1981, Lect. Notes Math. 898:366–381 [V]](https://doi.org/10.1007/BFb0091924) and [Deyle and Sugihara 2011, PLoS ONE 6:e18295 [V]](https://doi.org/10.1371/journal.pone.0018295).
  - Simplex projection to tell chaos from noise: [Sugihara and May 1990, Nature 344:734–741 [V]](https://doi.org/10.1038/344734a0).
  - Convergent cross-mapping: [Sugihara et al. 2012, Science 338:496–500 [V]](https://doi.org/10.1126/science.1227079).
  - Forecasting salmon recruitment: [Ye et al. 2015, PNAS 112:E1569 [V]](https://doi.org/10.1073/pnas.1417063112). Interaction strengths tracked in real time: [Deyle et al. 2016, Proc. R. Soc. B 283:20152258 [V]](https://doi.org/10.1098/rspb.2015.2258). A time-varying interaction network of a fish community: [Ushio et al. 2018, Nature 554:360–363 [V]](https://doi.org/10.1038/nature25504).
  - Guides: [Chang, Ushio and Hsieh 2017, Ecol. Res. 32:785–796 [V]](https://doi.org/10.1007/s11284-017-1469-9); [Munch et al. 2020, ICES J. Mar. Sci. 77:1463–1479 [V]](https://doi.org/10.1093/icesjms/fsz209).
  - Licences: rEDM is listed as "BSD_2_clause + file LICENSE" with a University of California copyright. The SugiharaLab cppEDM and pyEDM licence permits educational, research and non-profit use only (licence file read).
- **Forecasting comparisons.**
  - On seven experimental Tribolium series, MCMC fits of correctly specified models converged far from the known parameters, and a model-free method based on state-space reconstruction gave the most accurate short-term forecasts [Perretti, Munch and Sugihara 2013, PNAS 110:5253–5257 [V]](https://doi.org/10.1073/pnas.1216076110) {abs}.
  - Across 2,379 vertebrate series and 49 models, low-dimensional autoregressive models were best and the most recent observation was the most accurate forecast; complex models did worse except for cyclic species [Ward et al. 2014, Oikos 123:652–661 [V]](https://doi.org/10.1111/j.1600-0706.2014.00916.x) {abs}.
  - Permutation entropy tracks the forecast error of 461 series [Pennekamp et al. 2019, Ecol. Monogr. 89:e01359 [V]](https://doi.org/10.1002/ecm.1359) {abs}.
  - Calls for iterative near-term forecasting: [Clark et al. 2001, Science 293:657–660 [V]](https://doi.org/10.1126/science.293.5530.657); [Dietze et al. 2018, PNAS 115:1424–1432 [V]](https://doi.org/10.1073/pnas.1710231115).

#### Inferences

- **First:** run kinesis's `transitions` on population records (BioTIME, GPDD-like series) as they are; nothing new is needed.
- **Next: EDM in kinesis `induction`.** Simplex projection, the S-map and CCM with surrogate tests, written from the papers and never from cppEDM, whose non-commercial licence is incompatible with MIT (derived here).
- **Forecast tests.** Every population forecaster should be scored against the random walk with tyche's Diebold–Mariano and Clark–West tests (derived here).

#### Gaps

- Field series are short (median a few decades) and noisy, which leaves indicators underpowered.
- CCM can infer spurious causality under synchrony and strong forcing.

## Part 4.F. Animals in Cities

### 21. Urban Animals Are Modelled by the General Tools Applied to Cities, and the Missing Pieces Are Pollination, Mortality from Roads and Buildings, and Conflict

#### Takeaway

Cities keep most of their native bird and plant species, but at much lower densities of species. Urban areas can be hotspots for bees but not for flies and moths. The models used are:

- occupancy across cities, as in the Urban Wildlife Information Network;
- connectivity by circuit theory, which the ecology domain's `connectivity/circuits.hpp` already holds;
- resistance surfaces from step selection (Section 12);
- pollination supply as in Lonsdorf's model, used by InVEST, whose four closed-form models in `ecosystems/services.hpp` do not include pollination;
- collision mortality estimated by stratified extrapolation;
- road-avoidance population models.

Human–wildlife conflict has reviews but few dynamic models.

#### Cited Findings

- **Urban biodiversity.**
  - Across 54 cities for birds and 110 for plants, most urban species are native. Only 8% of native bird and 25% of native plant species are present compared with non-urban species densities, explained by land cover and city age [Aronson et al. 2014, Proc. R. Soc. B 281:20133330 [V]](https://doi.org/10.1098/rspb.2013.3330) {abs}.
  - The factors of intra-urban biodiversity are patch area and corridors [Beninde, Veith and Hochkirch 2015, Ecol. Lett. 18:581–592 [V]](https://doi.org/10.1111/ele.12427). Tolerance of urbanisation and the loss of avian diversity are in [Sol et al. 2014, Ecol. Lett. 17:942–950 [V]](https://doi.org/10.1111/ele.12297).
- **Pollinators.**
  - Cities are hotspots for bees and pollination, but not for all insects [Theodorou et al. 2020, Nat. Commun. 11:576 [V]](https://doi.org/10.1038/s41467-020-14496-6) {abs}. Urban areas support flower-visiting insects in the UK [Baldock et al. 2015, Proc. R. Soc. B 282:20142849 [V]](https://doi.org/10.1098/rspb.2014.2849). A systematic review is [Wenzel et al. 2020, Biol. Conserv. 241:108321 [V]](https://doi.org/10.1016/j.biocon.2019.108321).
  - Pollination services across landscapes are modelled from nesting suitability and floral resources, with foraging decaying exponentially with distance [Lonsdorf et al. 2009, Ann. Bot. 103:1589–1600 [V]](https://doi.org/10.1093/aob/mcp069) {mem}.
  - Framework and evidence: [Kremen et al. 2007, Ecol. Lett. 10:299–314 [V]](https://doi.org/10.1111/j.1461-0248.2007.01018.x); [Ricketts et al. 2008, Ecol. Lett. 11:499–515 [V]](https://doi.org/10.1111/j.1461-0248.2008.01157.x); [Klein et al. 2007, Proc. R. Soc. B 274:303–313 [V]](https://doi.org/10.1098/rspb.2006.3721); a pollinator population model [Häussler et al. 2017, Ecol. Evol. 7:1898–1908 [V]](https://doi.org/10.1002/ece3.2765).
  - InVEST is Apache-2.0 (`natcap/invest`, licence read).
- **Connectivity.**
  - Circuit theory: [McRae et al. 2008, Ecology 89:2712–2724 [V]](https://doi.org/10.1890/07-1861.1). Circuitscape.jl and Omniscape.jl are MIT (read).
  - Estimating landscape resistance is reviewed in [Zeller, McGarigal and Whiteley 2012, Landsc. Ecol. 27:777–797 [V]](https://doi.org/10.1007/s10980-012-9737-0).
- **Mortality.**
  - Road kills and amphibian populations: [Hels and Buchwald 2001, Biol. Conserv. 99:331–340 [V]](https://doi.org/10.1016/S0006-3207(00)00215-9).
  - Bird–vehicle collisions on US roads: [Loss, Will and Marra 2014, J. Wildl. Manag. 78:763–771 [V]](https://doi.org/10.1002/jwmg.721). Bird–building collisions: [Loss et al. 2014, Condor 116:8–23 [V]](https://doi.org/10.1650/CONDOR-13-090.1).
  - An interactive model of road avoidance, traffic mortality and fencing: [Jaeger et al. 2005, Ecol. Model. 185:329–348 [V]](https://doi.org/10.1016/j.ecolmodel.2004.12.015). A review of road effects on abundance: [Fahrig and Rytwinski 2009, Ecol. Soc. 14:21 [V]](https://doi.org/10.5751/es-02815-140121).
  - A trait-based model estimates about 194 million birds and 29 million mammals killed each year on European roads; the species killed most are not those whose persistence is most vulnerable [Grilo et al. 2020, Front. Ecol. Environ. 18:323–328 [V]](https://doi.org/10.1002/fee.2216) {abs}.
- **Mammals and conflict.**
  - Multi-city camera-trap networks: [Magle et al. 2019, Front. Ecol. Environ. 17:232–239 [V]](https://doi.org/10.1002/fee.2030). 569 sites in 10 cities show that city-level landscape differences alter species' responses [Fidino et al. 2021, Ecol. Appl. 31:e02253 [V]](https://doi.org/10.1002/eap.2253) {abs}.
  - Movement in human-modified landscapes: [Tucker et al. 2018] and [Gaynor et al. 2018] (Section 12).
  - Conflict and coexistence: [Nyhus 2016, Annu. Rev. Environ. Resour. 41:143–171 [V]](https://doi.org/10.1146/annurev-environ-110615-085634); urban conflicts and benefits [Soulsbury and White 2015, Wildl. Res. 42:541–553 [V]](https://doi.org/10.1071/wr14229); carnivores in cities [Bateman and Fleming 2012, J. Zool. 287:1–23 [V]](https://doi.org/10.1111/j.1469-7998.2011.00887.x).

#### Inferences

- **First: pollination in `ecosystems`.** Add Lonsdorf's model beside InVEST's other four. It is closed-form on a land-cover grid: a nesting index times floral resources, convolved with an exponential foraging kernel, which is calx's FFT convolution (derived here). It takes its land cover from the urban-science and geography domains.
- **Next: mortality and conflict.**
  - Road mortality: a crossing probability on urban science's street network (traffic, width), feeding a population model (Section 3) and connectivity.
  - Building collisions from glass area, which the architecture domain's shell supplies.
  - Conflict as encounter rates from movement models (Section 12) against human activity fields, such as the pedestrian counts the urban-science domain already holds (derived here).
- **Data.** Urban multi-city occupancy data (UWIN) are needed. Their terms were not checked [M].

#### Gaps

- Urban studies are concentrated in the Global North and on birds.
- Pollination service models in cities are rarely validated against observed visitation.
- Conflict models seldom include people's decisions; nomos's agents could supply them.

## Insufficiency in the Infrastructure

Paths are relative to the repository root. "Derived here" applies to every placement in this table.

| What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|
| `domains/ecology/populations/include/ecology/populations/stages.hpp` (Lefkovitch λ, sensitivities, R₀, multinomial demographic noise) | Unstructured maps (Ricker, Beverton–Holt, Hassell, Nicholson–Bailey), their bifurcation diagrams; environmental stochasticity and log λ_s; extinction-time distributions | first | ecology `populations`; maps' analysis in kinesis |
| kinesis flows and maps; `foundations/kinesis/catalogue` | Delay differential equations (Hutchinson, Gurney's blowflies) with method of steps and DDE stability | first | kinesis (solver), calx (integrator) |
| `foundations/tyche/processes/include/tyche/processes/hidden_markov.hpp` (Gaussian emissions); `tyche/spatial/conditioning.hpp` (Gaussian conditioning) | A general state-space module: Kalman filter and smoother for linear Gaussian models, particle filter, iterated filtering, Laplace approximation; emission families (Poisson, negative binomial, gamma, von Mises, binomial) | first | tyche (`processes` or new `statespace`) |
| none | Generalised Lotka–Volterra and consumer–resource models, feasibility, saturated equilibrium (LCP), invasion growth rates (Chesson) | first | ecology `communities` (planned) |
| `domains/ecology/connectivity/include/ecology/connectivity/{patches,circuits}.hpp` | Levins, Hanski's incidence function model, metapopulation capacity λ_M | first | ecology `metapopulations` (new) using calx `nonnegative` |
| `foundations/kinesis/balance` (reaction–diffusion on graphs) | Integrodifference equations with dispersal kernels; spread speed (Fisher, Weinberger, Neubert–Caswell); critical patch size | first | kinesis (IDE), ecology (kernels, speeds) |
| `foundations/tyche/spatial/include/tyche/spatial/point_patterns.hpp`, `prediction.hpp` (blocked CV, conformal, area of applicability for linear models) | Inhomogeneous Poisson process likelihood (Berman–Turner), lasso path, MaxEnt features; prediction checks generalised beyond linear models | first | tyche `spatial`; ecology `distributions` (planned) |
| `foundations/peira/detection/include/peira/detection/{occupancy,n_mixture,capture_recapture,distance}.hpp` | Dynamic and multi-species occupancy; Cormack–Jolly–Seber; spatial capture–recapture | first (dynamic occupancy), next (CJS), later (SCR) | peira `detection` |
| nomos econometrics (conditional logit) | Step-selection sampling of available steps; integrated SSA; Brownian bridge UD | first | ecology `behaviour` (planned) |
| none | Surplus production (deterministic and state-space), stock–recruitment, yield per recruit, Baranov catch | first | ecology `fisheries` (planned) |
| data library (no ecology series) | Readers and fixtures: Portal (CC0), RAM Legacy (CC BY 4.0), BioTIME (per study), GBIF (filtered by licence), Movebank (per study) | first | `data/` |
| none | Integral projection models (kernel, mesh, eviction checks) | next | ecology `populations` |
| none | Allometric trophic network (ATN) dynamics; niche model generator | next | ecology `communities` |
| `foundations/tyche/latent` (factor analysis, latent classes) | Joint SDMs with latent factors (HMSC-like); integrated SDMs with a shared log-Gaussian intensity | next | tyche `latent`, `spatial`; ecology `distributions` |
| kinesis OU process | Exact OU/OUF discretisation at irregular times, ctmm-like model selection, AKDE | next | tyche `spatial` / `processes`; ecology `behaviour` |
| `foundations/kinesis/induction` | Empirical dynamic modelling (simplex, S-map, CCM) written from the papers, not from cppEDM | next | kinesis `induction` |
| none | Compartmental disease models, next-generation R₀, final size, vector models with temperature | next | ecology `disease` (new) and planned epidemiology domain; NGM in kinesis |
| none | Ecopath mass balance | next | ecology `fisheries` |
| `domains/ecology/ecosystems/include/ecology/ecosystems/services.hpp` (carbon, habitat quality, water yield, soil loss) | Lonsdorf pollination supply; GLOBIO-like pressure–response MSA | next (pollination first among these) | ecology `ecosystems` |
| `foundations/tyche/mixed` | PREDICTS-style models and reader | next | ecology `biodiversity`/`scenarios`; `data/` |
| none | Neutral sampling formulas (log-series, Etienne), METE, species–area model set | next | ecology `biodiversity` using morphe exact arithmetic |
| none | Road and building mortality models; conflict encounter rates | next | ecology (`urban` module or `behaviour`) composed with urban-science and architecture through the API |
| calx forward-mode jets | Reverse-mode automatic differentiation (needed for TMB-like assessments and large state-space fits) | next | calx (Open Decision 4) |
| calx symmetric eigenproblem | General non-symmetric eigenvalues for community matrices, random-matrix spectra, Floquet | next (verify what physis already has) | calx `linalg` |
| none | Integrated age-structured assessment; Ecosim; MSE loop | later | ecology `fisheries`; MSE as a kybernesis architecture |
| `foundations/nomos/agents` | Ecological IBMs (inSTREAM-like) with habitats on fields and energy budgets | later | ecology on nomos `agents` |
| nomos population games; `domains/evolution` | Eco-evolutionary coupling (Lande, canonical equation, evolutionary IPMs) | later | ecology `ecoevolution` (ecology already declares evolution) |
| none | Madingley-like general ecosystem model; BES-SIM-style ensembles | later | ecology; a work for ensembles |
| none | Structural stability (feasibility domain volume), higher-order interactions, cavity solutions | later | ecology `communities` |

## Test Cases and Small Records

### Closed forms and benchmark values (each a check with an exact or published answer)

- **Ricker** $N_{t+1} = N_t e^{r(1-N_t/K)}$: equilibrium K is stable for 0 < r < 2; the period-2 cycle appears at r = 2 (eq. M, May 1976).
- **Beverton–Holt** $N_{t+1} = R N_t/(1 + (R-1)N_t/K)$: the exact solution $N_t = K N_0/(N_0 + (K-N_0)R^{-t})$ (eq. M).
- **Nicholson–Bailey:** $H^* = \lambda\ln\lambda/((\lambda-1)a c)$ and $P^* = \ln\lambda/a$; unstable oscillations for all λ > 1 (eq. M).
- **Hutchinson's delayed logistic:** stable for rτ < π/2, Hopf at rτ = π/2 with period about 4τ (eq. M).
- **Lotka–Volterra predator–prey:** $V = \delta x - \gamma\ln x + \beta y - \alpha\ln y$ is conserved (eq. M); a check on any integrator. Rosenzweig–MacArthur has a Hopf where the prey isocline's hump meets the predator isocline (eq. M).
- **Random matrices:**
  - May: random community matrices with diagonal −d are stable with probability → 1 if $\sigma\sqrt{SC} < d$ (eq. M).
  - Allesina–Tang: with correlation ρ between pairs, the eigenvalues fill an ellipse with semi-axes $\sigma\sqrt{SC}(1\pm\rho)$ (eq. M).
  - Both are checked by sampling and spectra.
- **Levins:** $p^* = 1 - e/c$ (eq. M). For the spatially realistic model, persistence iff λ_M > e/c (eq. M, Hanski and Ovaskainen 2000).
- **Spread:** Fisher–KPP speed $c^* = 2\sqrt{rD}$ (eq. M). An IDE with a Gaussian kernel of variance σ² and geometric growth R₀ spreads at $c^* = \sigma\sqrt{2\ln R_0}$ (eq. M, Kot et al. 1996); kernels without a moment-generating function accelerate.
- **Fisheries:** Schaefer MSY = rK/4 at B = K/2 with F_MSY = r/2. The Baranov catch with F = M = 0.2 removes $\tfrac12(1-e^{-0.4}) \approx 0.165$ of N (derived here).
- **SIR:** final size solves $z = 1 - e^{-R_0 z}$; for R₀ = 2, z ≈ 0.7968 (derived here from the eq. M final-size relation).
- **State-space:** a Gompertz model on log scale with observation error has the ARMA(1,1) autocovariance (eq. M, Ives et al. 2010 via Ziebarth 2010 [V] above). A Kalman fit to simulated data must recover the parameters.
- **OU home range:** an isotropic OU with mean reversion θ and diffusion σ has stationary variance σ²/(2θ) per axis (eq. M). Its 95% home-range area is $-2\ln(0.05)\pi\,\sigma^2/(2\theta)$ (derived here).
- **Neutral metacommunity:** the expected number of species with n individuals is $\theta x^n/n$, Fisher's log-series (eq. M).
- **Species–area:** $S = cA^z$ with z typically 0.15–0.35 (eq. M).
- **Next-generation matrix:** R₀ for SEIR equals $\frac{\beta\sigma}{(\sigma+\mu)(\gamma+\mu)}$ (eq. M), computed as $\rho(FV^{-1})$.

### Small open records

| Record | Size | Licence or terms | URL | Flag |
|---|---|---|---|---|
| Portal Project (rodents, plants, weather; Ernest et al. 2009 [V]) | about 40 years, monthly trapping; tens of thousands of rodent captures [M] | CC0 (licence file of `weecology/PortalData` read [V]) | https://github.com/weecology/PortalData | none |
| Hudson's Bay Company lynx and hare (Elton and Nicholson 1942 [V]; Stenseth et al. 1997 [V]) | lynx 1821–1934, 114 annual values (R's `datasets::lynx`) [M] | historical; the R dataset is distributed with R (GPL) [M] | R `datasets` | provenance of hare series varies [M] |
| Nicholson's blowflies (Nicholson 1954, 1957 [V]) | about 360 observations every 2 days [M] | distributed in R packages (e.g. `pomp`, GPL-3) [M] | — | redistribution terms unclear |
| Benincà's mesocosm (Benincà et al. 2008 [V]) | 2,319 days, plankton functional groups [M] | supplementary data of the paper [M] | publisher's supplement | licence not stated [M] |
| Tribolium LPA (Costantino et al. 1997 [V]; Cushing et al. 1998 [V]) | short replicated series [M] | published tables [M] | — | — |
| Isle Royale wolves and moose (Vucetich and Peterson 2004 [V]) | annual since 1959 [M] | project reports [M] | https://isleroyalewolf.org [M] | terms not checked |
| GPDD (Inchausti and Halley 2001 [V]) | about 5,000 series [M] | NERC Centre for Population Biology; terms not verified [M] | — | flag: terms unknown |
| BioTIME (Dornelas et al. 2018 [V]) | hundreds of studies of assemblage time series [M] | per-study licences (CC BY, CC BY-SA, CC0, ODbL and others) [S] | https://biotime.st-andrews.ac.uk [S] | flag: filter by study |
| Living Planet Index data (Loh et al. 2005 [V]; Collen et al. 2009 [V]) | tens of thousands of population series [M] | terms not verified; some series withheld [M] | https://www.livingplanetindex.org [M] | flag |
| North American BBS (Sauer and Link 2011 [V]; Sauer et al. 2017 [V]) | about 3,000 routes since 1966 [M] | USGS public domain [M] | https://www.sciencebase.gov [M] | none known |
| eBird Basic Dataset (Sullivan et al. 2009 [V]) | over a billion observations [M] | access on request; non-commercial research and education only; commercial use needs written permission; citation required [S] | https://ebird.org/science/use-ebird-data [S] | flag: non-commercial |
| GBIF occurrences | billions of records [M] | each dataset CC0, CC BY or CC BY-NC; the most restrictive applies to a download [S] | https://www.gbif.org [S] | flag: CC BY-NC records |
| Movebank (Kays et al. 2022 [V]) | thousands of studies [M] | set per study; many restricted [M] | https://www.movebank.org [M] | flag: per study |
| COMPADRE and COMADRE (Salguero-Gómez et al. 2015, 2016 [V]) | thousands of matrix models [M] | described as open for research and teaching; no licence text found [S] | https://compadre-db.org [S] | flag: licence unknown |
| PREDICTS (Hudson et al. 2017 [V]) | over 3 million records [M] | CC BY 4.0, NHM data portal [M] | https://data.nhm.ac.uk [M] | none if confirmed |
| RAM Legacy (Ricard et al. 2012 [V]) | about 1,000 stocks [M] | CC BY 4.0 on Zenodo (v4.61) [S] | https://doi.org/10.5281/zenodo.7814638 [S] | none |

## Interfaces to Other Systems

| Model family | State | Inputs (forcings) | Outputs to other systems |
|---|---|---|---|
| Unstructured and structured populations | N_t, stage or size vector, kernel | temperature, precipitation (climate, meteorology); harvest; habitat quality (geography, ecosystems) | abundance, growth rate, extinction risk → biodiversity indicators, fisheries, disease host density |
| State-space population models | latent N_t, parameters | survey counts, effort (data library), covariates | filtered abundance with uncertainty → forecasts, EWS, management (kybernesis) |
| Communities and food webs | biomass vector, interaction matrix | body masses, temperature (metabolic scaling), nutrient supply (biogeochemistry, Part 5) | stability, secondary extinctions, flux of energy → ecosystem functions, carbon |
| Metapopulations and spread | occupancy per patch, density field | patch network and resistance (geography, urban science, connectivity), dispersal kernels | persistence, λ_M, invasion speed → planning of corridors, biosecurity |
| IBMs and movement | individual positions and states | habitat fields (land cover, hydraulics from civil engineering, temperature), human activity (urban science) | home ranges, resistance surfaces, encounter rates → connectivity, conflict, road mortality |
| SDMs, joint and integrated | intensity or occupancy surfaces | climate and land-cover fields, sampling effort, detection covariates | species pools, range maps → community assembly, scenarios, ecosystem services |
| Macroecology and scenarios | richness, abundance distribution, MSA, BII | land use, roads, nitrogen deposition, climate scenarios (SSPs) | indicators for policy (GBF), inputs to integrated assessment |
| Disease | S, I, R compartments per host, vectors | host density (populations), temperature (vectors), land use and contact (urban science) | R₀, incidence, spillover risk → planned epidemiology domain, health |
| Fisheries | biomass or numbers at age, catch | effort and catch records, ocean temperature and productivity (oceanography) | reference points, quotas, MSE outcomes → economics, policy |
| Eco-evolutionary | densities and trait means | selection pressures (urban heat, harvest, pollution) | trait trajectories feeding back to demography |
| EWS and EDM | embedded state, indicators | any long record | verdicts (kinesis `transitions`), forecasts, causal links |
| Urban animals and pollination | occupancy, visitation, mortality | street network, traffic, glass area (architecture), green space (urban science), land cover | pollination supply, roadkill, conflict risk → design of streets and buildings |

## Insufficiency in the Field

- **Density dependence from noise.** Analyses that ignore observation error manufacture density dependence. Evidence for regulation in the GPDD depends on how the uncertainty is treated [Knape and de Valpine 2012 [V]](https://doi.org/10.1111/j.1461-0248.2011.01702.x) {mem}. Regulation is weak in many series [Ziebarth, Abbott and Ives 2010 [V]](https://doi.org/10.1111/j.1461-0248.2009.01393.x) {mem}, and strongly supported in others [Brook and Bradshaw 2006, Ecology 87:1445–1451 [V]](https://doi.org/10.1890/0012-9658(2006)87[1445:soefdd]2.0.co;2) {mem}.
- **Biased indicators.**
  - The Living Planet Index is biased by random fluctuations [Buschke et al. 2021, Nat. Ecol. Evol. 5:1145–1152 [V]](https://doi.org/10.1038/s41559-021-01494-0) {mem}, and does not measure abundance [Puurtinen, Elo and Kotiaho 2022, Nature 601:E14–E15 [V]](https://doi.org/10.1038/s41586-021-03708-8) {mem}.
  - Global vertebrate declines are concentrated in a few extreme clusters [Leung et al. 2020, Nature 588:267–271 [V]](https://doi.org/10.1038/s41586-020-2920-6) {mem}.
- **"No net loss" disputes.**
  - Assemblage time series show turnover above expectation but no systematic loss of local richness [Dornelas et al. 2014, Science 344:296–299 [V]](https://doi.org/10.1126/science.1248484) {abs}; likewise for more than 16,000 vegetation plots [Vellend et al. 2013, PNAS 110:19456–19459 [V]](https://doi.org/10.1073/pnas.1312779110) {abs}.
  - These were criticised on grounds of site selection, baselines and power [Gonzalez et al. 2016, Ecology 97:1949–1960 [V]](https://doi.org/10.1890/15-1759.1) {mem}.
  - Meanwhile, North American bird abundance fell by billions of individuals [Rosenberg et al. 2019, Science 366:120–124 [V]](https://doi.org/10.1126/science.aaw1313) {abs}. Local richness and regional abundance are different quantities, and models must say which they predict.
- **Occurrence data are biased** in space, time and taxon [Boakes et al. 2010, PLoS Biol. 8:e1000385 [V]](https://doi.org/10.1371/journal.pbio.1000385); [Meyer et al. 2015, Nat. Commun. 6:8221 [V]](https://doi.org/10.1038/ncomms9221); [Hughes et al. 2021, Ecography 44:1259–1269 [V]](https://doi.org/10.1111/ecog.05926). SDMs that do not model effort inherit these biases (Section 13).
- **Transferability and validation.**
  - SDMs and pressure–response models are validated mostly in space, not in time. Forecasts of change are seldom tested (Urban et al. 2016 [V](https://doi.org/10.1126/science.aad8466); Norberg et al. 2019).
  - Early warning signals give false positives in field data (Section 20).
  - Complex forecasters lose to the random walk on short series (Ward et al. 2014).
- **Identifiability.** Natural mortality in fisheries, dispersal kernels' tails and transmission rates in disease are poorly identified, yet they decide the answers. Interaction strengths in food webs are rarely measured, so community-matrix results rest on assumptions [Novak et al. 2016, Annu. Rev. Ecol. Evol. Syst. 47:409 [V]](https://doi.org/10.1146/annurev-ecolsys-032416-010215) {mem}.
- **Transients.** Ecological systems spend long periods in transients that equilibrium analyses ignore [Hastings et al. 2018, Science 361:eaat6412 [V]](https://doi.org/10.1126/science.aat6412) {mem}.
- **Software and licences.** Most reference implementations are GPL R packages or restrictively licensed (cppEDM: non-commercial). An MIT infrastructure must reimplement from the papers and use these only to generate reference values (derived here).

*Counts of markers.* By a search of this file, excluding the definitions in the opening Remark and this note: 327 V markers, 13 S markers and 51 M markers. V attests the bibliographic record, not every figure quoted from it; figures quoted from memory carry {mem}.
