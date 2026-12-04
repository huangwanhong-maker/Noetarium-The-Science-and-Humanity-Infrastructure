# Part 6. Empirical Dynamics from Records: Reconstruction and the Coupling of Substructures

*Remark.* Every bibliographic record cited below was checked in this session (2026-12-04) unless it is marked otherwise. Works with a DOI were matched through the Crossref REST API (title, authors, year, venue, volume, pages) and, where a DOI was in doubt, resolved at doi.org. Works without a DOI were checked on the publisher's own page (JMLR, PMLR, NeurIPS proceedings) or on arXiv. Abstracts were read through Europe PMC, Crossref and Semantic Scholar where these hold them, and full texts through Europe PMC where the article is open. Software licences were read from the licence files in each project's repository. The markers attest the bibliographic record, not the claim:

- **[V]** verified this session against a primary record;
- **[S]** confirmed only from a secondary source;
- **[M]** from memory and unverified (no DOI is given for these).

After each claim a content code says how the claim itself was obtained: **{txt}** read in the full text this session, **{abs}** read in the abstract this session, **{mem}** from memory. A formula written from memory is flagged "(eq. M)". A statement derived in this Part is marked "derived here". This Part is the empirical counterpart of Parts 1–5: it asks what a record of a natural system identifies of its dynamics and of the coupling between its subsystems, and what the infrastructure would need in order to answer that honestly. It serves the idea record `development/ideas/2026-12-04-nature-from-reconstructed-trajectories.md` (called "the idea record" below) and the framework of substructures being built in kinesis.

### 1. Delay Embedding Gives a Chart up to Diffeomorphism, Under Hypotheses That Natural Records Violate

#### Takeaway

The embedding theorems say that, for generic systems and observation functions, delay coordinates of a scalar or multivariate record give a one-to-one image of a compact invariant set, so that a reconstruction is a chart of the attractor defined up to a diffeomorphism. They require determinism (or, in Stark's extensions, a forcing whose sequence is either itself deterministic or fixed in a realisation), compactness, no noise, and an infinite record. None of these holds for a 30-point annual series of a fish stock or a forest plot. The theorems therefore license the *form* of the reconstruction and the class of claims that may be made about it (invariants of the diffeomorphism class), while the choice of embedding and every statement about a particular record must be judged empirically, by out-of-sample skill and by explicit nulls. The practical literature has moved from uniform embeddings chosen by heuristics (false nearest neighbours, Cao's statistics, the first minimum of mutual information) to non-uniform and multivariate embeddings chosen by a declared objective.

#### Cited Findings

- Delay coordinates were proposed as a means to recover the geometry of an attractor from a single observed series {mem}. [Packard et al. 1980, Phys. Rev. Lett. 45:712–716 [V]](https://doi.org/10.1103/physrevlett.45.712)
- Takens's theorem: for a compact manifold $M$ of dimension $d$, for a generic pair of a $C^2$ diffeomorphism $\varphi$ and a $C^2$ observation $y$, the map $x \mapsto (y(x), y(\varphi(x)), \dots, y(\varphi^{2d}(x)))$ is an embedding (eq. M) {mem}. [Takens 1981, Lect. Notes Math. 898:366–381 [V]](https://doi.org/10.1007/bfb0091924)
- Sauer, Yorke and Casdagli replaced genericity (residual sets) by prevalence and manifolds by compact sets of upper box-counting dimension $d_B$: almost every smooth map into $\mathbb{R}^m$ with $m > 2 d_B$ is one-to-one on the set, and the delay-coordinate map is one-to-one for almost every observation provided the periodic orbits of low period are few and have distinct eigenvalues (eq. M) {mem}. [Sauer, Yorke and Casdagli 1991, J. Stat. Phys. 65:579–616 [V]](https://doi.org/10.1007/bf01053745)
- For systems forced by another deterministic system, generic delay maps embed the skew product of the forced and the forcing state, so that the forcing's state is part of what is reconstructed {mem}. [Stark 1999, J. Nonlinear Sci. 9:255–332 [V]](https://doi.org/10.1007/s003329900072)
- For stochastically forced systems, the delay map is an embedding for generic dynamics and observation and for almost every forcing realisation; the embedding depends on the realisation of the noise {mem}. [Stark et al. 2003, J. Nonlinear Sci. 13:519–577 [V]](https://doi.org/10.1007/s00332-003-0534-4)
- Three proofs extend Takens's theorem to reconstructions built from several observed variables and their lags (Takens's theorem being the special case of one variable), and argue that multivariate embeddings give "information leverage" for short, parallel natural records {abs}. [Deyle and Sugihara 2011, PLoS ONE 6:e18295 [V]](https://doi.org/10.1371/journal.pone.0018295)
- Embedding results extend to infinite-dimensional systems with finite-dimensional attractors, with conditions on the box-counting dimension and the thickness exponent, and a Hölder-continuous inverse {mem}. [Hunt and Kaloshin 1999, Nonlinearity 12:1263–1275 [V]](https://doi.org/10.1088/0951-7715/12/5/303); [Robinson 2005, Nonlinearity 18:2135–2143 [V]](https://doi.org/10.1088/0951-7715/18/5/013)
- With observational noise the reconstruction amplifies noise in directions depending on the delay and dimension; there is no noise-free optimal embedding, only trade-offs between distortion and estimation error {mem}. [Casdagli et al. 1991, Physica D 51:52–98 [V]](https://doi.org/10.1016/0167-2789(91)90222-u)
- The delay is commonly chosen at the first minimum of the average mutual information between $x_t$ and $x_{t+\tau}$ {mem}. [Fraser and Swinney 1986, Phys. Rev. A 33:1134–1140 [V]](https://doi.org/10.1103/physreva.33.1134)
- The dimension is commonly chosen as the smallest $m$ at which the fraction of false nearest neighbours vanishes, or at which Cao's statistic $E_1(m)$ saturates; both are heuristics that test the unfolding of neighbourhoods, not injectivity, and both assume a long, low-noise record {mem}. [Kennel, Brown and Abarbanel 1992, Phys. Rev. A 45:3403–3411 [V]](https://doi.org/10.1103/physreva.45.3403); [Cao 1997, Physica D 110:43–50 [V]](https://doi.org/10.1016/s0167-2789(97)00118-8)
- Temporally close points are spurious neighbours; a window of excluded neighbours (the "Theiler window") is needed in any nearest-neighbour estimate on a reconstruction {mem}. [Theiler 1986, Phys. Rev. A 34:2427–2432 [V]](https://doi.org/10.1103/physreva.34.2427)
- A unified approach chooses delays and variables one at a time by a statistic of continuity and of undersampling, giving non-uniform embeddings {mem}; PECUZAL automates the choice for univariate and multivariate records by a continuity statistic and an L-statistic of the reconstruction's quality {mem}. [Pecora et al. 2007, Chaos 17:013110 [V]](https://doi.org/10.1063/1.2430294); [Kraemer et al. 2021, New J. Phys. 23:033017 [V]](https://doi.org/10.1088/1367-2630/abe336)
- Embedding chosen as a modelling problem: the delays that minimise the description length of a predictive model, which need not be uniform {mem}. [Judd and Mees 1998, Physica D 120:273–286 [V]](https://doi.org/10.1016/s0167-2789(98)00089-x); [Small and Tse 2004, Physica D 194:283–296 [V]](https://doi.org/10.1016/j.physd.2004.03.006)
- Embeddings of too low a dimension, which fail the theorems, can still forecast as well as or better than "correct" ones on short noisy records, and their topology can be explored with persistent homology {mem}. [Garland, Bradley and Meiss 2016, Physica D 334:49–59 [V]](https://doi.org/10.1016/j.physd.2016.03.006)

#### Inferences

- A reconstruction is a chart with provenance. Its definition (variables, lags, uniform or not, dimension, Theiler window, the segments it was built from) is part of the object, and every statistic computed on it must say whether it is an invariant of the diffeomorphism class (dimension, Lyapunov exponents, the conjugacy class of a symbolic dynamics, recurrence quantities computed with a fixed fraction of neighbours rather than a fixed radius) or a chart-relative quantity (distances, Jacobian entries, a recurrence threshold in absolute units). This is the same discipline as kinesis's `transitions`, which already declares a chart for each state space.
- Under stochastic forcing the embedding depends on the noise realisation (Stark et al. 2003), so two sites' reconstructions are not charts of one object unless their forcing is the same; pooling sites (dewdrop regression, §3) is a declared hypothesis of exchangeable dynamics, to be tested, not a free gain in sample size (derived here).
- The choice of embedding is part of the structure search. The kinesis framework's family "regions of a delay embedding" should include non-uniform lags and multivariate coordinates, chosen on discovery data by held-out skill, with the embedding itself counted among the degrees of freedom when significance is assessed at confirmation (derived here).
- False nearest neighbours and Cao's statistics belong in the toolbox as diagnostics, reported with the record length and noise level at which they were validated, not as tests.

#### Gaps

- No embedding theorem covers short, noisy, seasonal, non-stationary records; the finite-sample theory of reconstruction (how many points, for what noise, for which statistic) is fragmentary.
- Irregular sampling breaks the delay vector itself; methods that reconstruct from irregular samples exist in ecology (Johnson and Munch's framework for missing or irregular samples, [Johnson and Munch 2022, Ecol. Model. 468:109948 [V]](https://doi.org/10.1016/j.ecolmodel.2022.109948) {mem}) but have no theorem behind them.
- In the infrastructure, delay embedding is written twice (`klimax::psr::takens_embed` and `multivariate_takens_embed`; `ploke::topalg::takens_embed`, used by `ploke::topologize`), neither selects non-uniform lags, and neither carries the chart's provenance into its results.

### 2. Event Series Can Be Reconstructed Through Intervals and Metrics, but the Theorems Cover Only Mechanisms That Integrate to a Threshold

#### Takeaway

The route from discrete events to $\mathbb{R}^m$ has three branches. (i) Vectors of successive inter-event intervals embed the generating system when events arise by integrating a function of the state to a threshold (integrate-and-fire); for events triggered by a threshold crossing of the state itself the guarantee is weaker and fails for some systems. (ii) Distances between windows of events (Victor–Purpura, van Rossum, and for marked events Suzuki, Hirata and Aihara) give a metric space whose recurrence structure can be read without coordinates, or embedded by multidimensional scaling. (iii) A point-process model (a conditional intensity, a Hawkes process) gives a likelihood, a Granger-type notion of coupling and a held-out score, at the price of a parametric form. For natural systems the integrate-and-fire branch is more relevant than it first appears: thermal time accumulating to a threshold drives phenology, and fuel accumulating to a threshold conditions fire, so dates of budburst or of fires are interval records of an integrated state (derived here, as a hypothesis to test, not a theorem).

#### Cited Findings

- For an integrate-and-fire mechanism driven by an observation of a deterministic system, vectors of successive interspike intervals embed the attractor for generic systems and observations, so that dynamics can be reconstructed from event times alone {mem}. [Sauer 1994, Phys. Rev. Lett. 72:3811–3814 [V]](https://doi.org/10.1103/physrevlett.72.3811)
- The correlation dimension of the attractor can be recovered from interspike intervals {mem}. [Castro and Sauer 1997, Phys. Rev. E 55:287–290 [V]](https://doi.org/10.1103/physreve.55.287)
- Interval attractors from chaotically driven neuron models reproduce the driving dynamics for integrate-and-fire encoders, while threshold-crossing encoders and noise can destroy the correspondence {mem}. [Racicot and Longtin 1997, Physica D 104:184–204 [V]](https://doi.org/10.1016/s0167-2789(97)00296-0)
- Threshold-crossing intervals reconstruct dynamical and geometrical properties of chaotic attractors under conditions, with possibilities and limitations studied for threshold-crossing encoders {mem}. [Janson et al. 1998, Phys. Rev. E 58:R4–R7 [V]](https://doi.org/10.1103/physreve.58.r4); [Pavlov et al. 2000, Phys. Rev. E 61:5033–5044 [V]](https://doi.org/10.1103/physreve.61.5033)
- Sequences of time intervals can be embedded like ordinary series, with the caveats that the interval sequence is not uniformly sampled in the system's time {mem}. [Hegger and Kantz 1997, Europhys. Lett. 38:267–272 [V]](https://doi.org/10.1209/epl/i1997-00236-0)
- The Victor–Purpura distance between spike trains is an edit distance: a unit cost to insert or delete a spike and a cost $q|\Delta t|$ to move one, so that $1/q$ sets the temporal resolution (eq. M) {mem}. [Victor and Purpura 1997, Network 8:127–164 [V]](https://doi.org/10.1088/0954-898x_8_2_003)
- The van Rossum distance convolves each train with a causal exponential kernel and takes the $L^2$ distance between the filtered functions (eq. M) {mem}. [van Rossum 2001, Neural Comput. 13:751–763 [V]](https://doi.org/10.1162/089976601300014321)
- A distance for marked point processes extends the edit-distance idea to events carrying marks, so that recurrence plots can be built from irregular marked records (exchange tick data in the original), with serial dependence tested against random-shuffle surrogates {abs}. [Suzuki, Hirata and Aihara 2010, Int. J. Bifurc. Chaos 20:3699–3708 [V]](https://doi.org/10.1142/s0218127410027970)
- Recurrence plots display the times at which a trajectory returns near a past state; their quantification (recurrence rate, determinism, laminarity) is reviewed with its dependence on the threshold {mem}. [Eckmann, Kamphorst and Ruelle 1987, Europhys. Lett. 4:973–977 [V]](https://doi.org/10.1209/0295-5075/4/9/004); [Marwan et al. 2007, Phys. Rep. 438:237–329 [V]](https://doi.org/10.1016/j.physrep.2006.11.001)
- Recurrence plots of two series can reveal a hidden common cause, since a common driver imposes shared recurrences {mem}. [Hirata and Aihara 2010, Phys. Rev. E 81:016203 [V]](https://doi.org/10.1103/physreve.81.016203)
- Mutually exciting point processes (Hawkes) give a parametric model of coupling between event streams, whose excitation kernels define a graph {mem}; graphical models for multivariate Hawkes processes with non-parametric link functions make the graph a Granger-type object {mem}; a Granger causality measure for point-process models of spiking ensembles uses likelihood ratios of conditional intensity models {mem}. [Hawkes 1971, Biometrika 58:83–90 [V]](https://doi.org/10.1093/biomet/58.1.83); [Eichler, Dahlhaus and Dueck 2017, J. Time Ser. Anal. 38:225–242 [V]](https://doi.org/10.1111/jtsa.12213); [Kim et al. 2011, PLoS Comput. Biol. 7:e1001110 [V]](https://doi.org/10.1371/journal.pcbi.1001110)

#### Inferences

- Three event routes should be kept apart in the infrastructure, each with its own claim: intervals (an embedding, valid under an integrate-to-threshold mechanism declared by the caller); event metrics (a metric space, with recurrence statistics as the only invariants claimed); point-process models (a likelihood, with coupling as a ratio of held-out likelihoods). syntaxis's foams, which read events as productions of a grammar priced prequentially (ADR 0168), are a fourth route: a stochastic grammar is a point-process model on a combinatorial state space, and its held-out code length is directly comparable to a Hawkes model's held-out log-likelihood on the same events (derived here).
- Phenology is the natural test case for the interval route: degree-day models are integrate-and-fire encoders of temperature, so Sauer's theorem applies to the encoder in its idealised form, and a record of budburst dates can be checked against the temperature record that drove it (derived here).
- Binning events into counts per window turns an event record into an ordinary series and loses timing; it should be offered, but with the bin width declared as part of the chart and its effect on detected coupling reported, since coarse temporal aggregation creates contemporaneous dependence (Runge et al. 2019, §7).

#### Gaps

- No theorem covers events triggered stochastically (a fire needs fuel and an ignition), events from several interacting sources, or marked events in general; the Suzuki–Hirata–Aihara distance is a construction, not an embedding theorem.
- The infrastructure has no event metrics (Victor–Purpura, van Rossum, the marked distance), no recurrence analysis on metric spaces (only `klimax::psr::compute_rqa`, on a delay embedding with Euclidean distances), and no Hawkes process.
- Comparing the event routes on one record (an embedding of intervals, a metric recurrence, a Hawkes model, a foam's grammar) has not been done in the literature found here.

### 3. Empirical Dynamic Modelling Forecasts and Maps State-Dependent Interactions, and Its Jacobians Are Chart-Relative

#### Takeaway

Empirical dynamic modelling (EDM) is a family of nearest-neighbour and locally weighted regressions on reconstructions. Simplex projection forecasts from the $E+1$ nearest neighbours; the S-map fits a linear map with weights $\exp(-\theta d/\bar d)$, so that $\theta = 0$ is a global autoregression and a rise of skill with $\theta$ indicates state dependence. The coefficients of the S-map in coordinates that are observed variables estimate a local Jacobian, read as time-varying interaction strengths; Ushio et al. (2018) built a fluctuating interaction network of a fish community from them, and later work regularised the S-map and scaled it to hundreds of species. Multiview embedding averages forecasts over many embeddings; dewdrop regression and its successors pool short replicate series. EDM's strength is honest out-of-sample forecasting. Its weakness, for this infrastructure's purposes, is that the Jacobians and the "local stability" read from their eigenvalues are chart-relative quantities whose invariance has not been stated: off-diagonal sign patterns survive coordinate-wise monotone rescaling of the observed variables, while the eigenvalues of a one-step Jacobian at a point that is not fixed do not (derived here, §17).

#### Cited Findings

- Simplex projection: forecasts from the nearest neighbours of an $E$-dimensional delay vector; skill that falls with the forecast horizon indicates chaos, skill that does not indicates noise or a linear stochastic process (measurement error and chaos were told apart in this way on measles and plankton series) {mem}. [Sugihara and May 1990, Nature 344:734–741 [V]](https://doi.org/10.1038/344734a0)
- Local linear prediction on reconstructions, the forerunner of the S-map {mem}. [Casdagli 1989, Physica D 35:335–356 [V]](https://doi.org/10.1016/0167-2789(89)90074-2)
- The S-map: a locally weighted linear map whose weights decay with distance at a rate $\theta$; improvement of skill as $\theta$ rises from 0 is evidence of nonlinearity (state dependence) {mem}. [Sugihara 1994, Phil. Trans. R. Soc. A 348:477–495 [V]](https://doi.org/10.1098/rsta.1994.0106)
- Biological series of the North Pacific were found nonlinear by S-map analysis while physical series were linear stochastic, distinguishing amplification by ecological dynamics from environmental fluctuation {mem}. [Hsieh et al. 2005, Nature 435:336–340 [V]](https://doi.org/10.1038/nature03553)
- Short replicate series can be combined into one library for nonlinear analysis, the basis of "dewdrop regression" {mem}. [Hsieh, Anderson and Sugihara 2008, Am. Nat. 171:71–80 [V]](https://doi.org/10.1086/524202)
- S-map coefficients in multivariate embeddings track and forecast changing interactions in a marine mesocosm and in limnological field data from Sparkling Lake {abs}. [Deyle et al. 2016, Proc. R. Soc. B 283:20152258 [V]](https://doi.org/10.1098/rspb.2015.2258)
- A 12-year fortnightly record of a fish community in Maizuru Bay: among 15 dominant species, 14 interspecific interactions identified; interaction strengths and even types change with time; a time-varying stability measure from local Lyapunov stability of the S-map Jacobian shows seasonal patterns, with weak interactions and higher diversity in summer associated with higher stability {abs}. An author correction was published in 2022 [V], whose content was not read here. [Ushio et al. 2018, Nature 554:360–363 [V]](https://doi.org/10.1038/nature25504); [Ushio et al. 2022, Nature 605:E9 [V]](https://doi.org/10.1038/s41586-022-04810-1)
- The S-map is sensitive to process noise; regularised S-maps (ridge, lasso, elastic net) improve inference of Jacobian coefficients and forecasts across noise levels in three population models {abs}. [Cenci, Sugihara and Saavedra 2019, Methods Ecol. Evol. 10:650–660 [V]](https://doi.org/10.1111/2041-210x.13150)
- S-map Jacobians give a non-parametric estimate of the structural stability of non-equilibrium community dynamics {mem}. [Cenci and Saavedra 2019, Nat. Ecol. Evol. 3:912–918 [V]](https://doi.org/10.1038/s41559-019-0879-1)
- "Multiview distance regularised S-map" reconstructs interaction Jacobian networks of hundreds of species from limited data; estimates agreed with theoretical expectations in simulated communities and identified important species in a natural bacterial community {abs}. [Chang et al. 2021, Ecol. Lett. 24:2763–2774 [V]](https://doi.org/10.1111/ele.13897)
- Multiview embedding reconstructs dynamics from many combinations of variables and lags and combines the viewpoints into one forecast; it improved forecasts for simulated ecosystems and a mesocosm, especially for short noisy series {abs}. The ranking of views by in-sample skill and the averaging of the best $\sqrt{m}$ of $m$ views are as recalled from the paper's methods {mem}. [Ye and Sugihara 2016, Science 353:922–925 [V]](https://doi.org/10.1126/science.aag0863)
- EDM forecasts of recruitment for nine Fraser River sockeye salmon stocks were more accurate than contemporary parametric (Ricker-type) models, and improved when environmental variables were added, unlike the parametric models; the paper warns of "mirage correlations" in nonlinear systems {abs}. [Ye et al. 2015, Proc. Natl Acad. Sci. 112:E1569–E1576 [V]](https://doi.org/10.1073/pnas.1417063112)
- "Scenario exploration": perturbing an environmental coordinate of a multivariate embedding and reading the change in the forecast gave the effect of temperature on Pacific sardine recruitment {mem}. [Deyle et al. 2013, Proc. Natl Acad. Sci. 110:6430–6435 [V]](https://doi.org/10.1073/pnas.1215506110)
- Reviews of EDM: algorithms now allow missing data, unequal sampling and combining short series; multivariate extensions widen mechanistic questions; classical univariate approaches can need long series and limit generalisation to non-analogue futures {abs}. [Munch, Rogers and Sugihara 2023, Methods Ecol. Evol. 14:732–745 [V]](https://doi.org/10.1111/2041-210x.13983); [Munch et al. 2020, ICES J. Mar. Sci. 77:1463–1479 [V]](https://doi.org/10.1093/icesjms/fsz209); [Chang, Ushio and Hsieh 2017, Ecol. Res. 32:785–796 [V]](https://doi.org/10.1007/s11284-017-1469-9)
- Hierarchical delay embedding over 17 blue crab populations gives a "dynamic correlation" measuring similarity of intrinsic dynamics independently of correlated abundance: dynamics were broadly similar though abundances fluctuated largely independently {abs}. [Rogers and Munch 2020, Proc. Natl Acad. Sci. 117:479–485 [V]](https://doi.org/10.1073/pnas.1910964117)
- Applying several chaos-detection methods (after simulation testing) to 172 population series found evidence of chaos in more than 30%, against fewer than 10% by one-dimensional parametric models; Lyapunov exponents scaled as the −1/6 power of body mass among chaotic populations {abs}. [Rogers, Johnson and Munch 2022, Nat. Ecol. Evol. 6:1105–1111 [V]](https://doi.org/10.1038/s41559-022-01787-y)
- Complex dynamics may limit prediction in marine fisheries {mem}. [Glaser et al. 2014, Fish Fish. 15:616–633 [V]](https://doi.org/10.1111/faf.12037)
- EDM has been applied to forecasting coastal algal blooms and recruitment of menhaden {mem}. [McGowan et al. 2017, Ecology 98:1419–1433 [V]](https://doi.org/10.1002/ecy.1804); [Deyle et al. 2018, Fish Fish. 19:769–781 [V]](https://doi.org/10.1111/faf.12287)

#### Inferences

- Simplex projection, the S-map with its $\theta$ curve, the regularised S-map and multiview embedding are the minimal EDM kernel the infrastructure lacks. They are generic methods on records and belong in a foundation (kinesis's `induction` is the natural home, beside the next-generation reservoir forecaster it already holds), not in a domain.
- The S-map's Jacobian should be returned with its chart and with the class of transformations under which each of its read-outs is invariant: off-diagonal signs and supports under coordinate-wise strictly increasing transformations of the observed variables (§17), Lyapunov exponents from products along the orbit under any diffeomorphism with bounded derivatives, entries under nothing beyond diagonal rescaling with a common factor (derived here).
- "Local stability" from the dominant eigenvalue of a one-step S-map Jacobian is not invariant even under a logarithmic transformation of one variable, since $J' = D_h(F(x))\,J\,D_h(x)^{-1}$ with the two diagonal factors evaluated at different points (derived here, §17). A product of Jacobians over a window, normalised by the window's length, approaches a local Lyapunov exponent whose chart dependence decays like $1/\text{window}$; that is the defensible read-out (derived here).
- Dewdrop pooling, multispatial CCM and hierarchical delay embedding are the answer to "many places, few years", which is the shape of urban and ecological records. The infrastructure's `kinesis::scales` already holds hierarchies of units; the pooled embedding is the natural reconstruction on a hierarchy, with exchangeability declared and tested by the dynamic correlation of Rogers and Munch (derived here).

#### Gaps

- The choice of $E$ and $\theta$ by leave-one-out in-sample skill leaks information when neighbours in time are correlated; blocked held-out choice with a gap (§9) is not standard in EDM software.
- Uncertainty of S-map Jacobians is rarely reported; collinearity of embedding coordinates makes their entries poorly identified even when forecasts are good.
- Multiview embedding's ranking by in-sample skill over $\binom{nL}{E}$ views is a selection with no correction; its overfitting has not been quantified against a held-out benchmark.
- No EDM method states the transformation class under which its outputs are invariant.

### 4. Convergent Cross Mapping Detects Coupling Only When Its Failure Modes Are Excluded by Explicit Nulls

#### Takeaway

Convergent cross mapping (CCM) rests on a sound idea: if $X$ drives $Y$, then $Y$'s reconstruction contains the information of $X$'s state, so that $X$ can be estimated from neighbours on $M_Y$, and the estimate improves as the library densifies. Its failure modes are now well documented. Strong unidirectional forcing produces generalised synchrony, in which the response is a function of the driver and cross mapping succeeds in both directions. Shared periodic forcing (seasonality) makes independent oscillators cross-map each other. Process noise, short records and a fixed embedding degrade it. The direction it reports can depend on parameters in ways that contradict intuition. And it is pairwise, so common drivers and indirect paths appear as edges. The remedies are: the cross-map lag (true causation peaks at a negative lag); nulls that preserve the confounder (seasonal surrogates, twin surrogates); conditioning (partial cross mapping); spatial replication for short series (multispatial CCM). The theory has a clear ceiling: in a purely deterministic system state-space reconstruction recovers at best the transitive closure of the interaction graph. A recent comparison found linear Granger causality and CCM performing similarly on ecological test systems.

#### Cited Findings

- CCM: a method based on nonlinear state space reconstruction that distinguishes causality from correlation in nonseparable, weakly connected systems, illustrated on models and on the sardine–anchovy–temperature problem {abs}. [Sugihara et al. 2012, Science 338:496–500 [V]](https://doi.org/10.1126/science.1227079)
- With explicit time lags, CCM distinguishes synchrony induced by strong unidirectional forcing from bidirectional causality: "this approach should detect a negative lag for cross mapping in the true causal direction (the response variable is better at predicting the past values of the driving variable rather than future values) and a positive lag in the other direction"; indirect links in a chain peak at larger negative lags and lower skill; tested on models, a predator–prey experiment, the Vostok ice core and Southern California Bight series {txt}. [Ye et al. 2015, Sci. Rep. 5:14750 [V]](https://doi.org/10.1038/srep14750)
- Generalised synchronisation: in directionally coupled chaotic systems the response becomes a function of the driver, which is the mechanism behind bidirectional cross-map skill under strong forcing {mem}. [Rulkov et al. 1995, Phys. Rev. E 51:980–994 [V]](https://doi.org/10.1103/physreve.51.980); [Pecora and Carroll 1990, Phys. Rev. Lett. 64:821–824 [V]](https://doi.org/10.1103/physrevlett.64.821)
- The CCM direction does not in general agree with intuitive driving and depends on system parameters (in a resistor–inductor circuit either voltage or current is "the driver" depending on the source's frequency); a modification, pairwise asymmetric inference, is proposed {abs}. [McCracken and Weigel 2014, Phys. Rev. E 90:062903 [V]](https://doi.org/10.1103/physreve.90.062903)
- "The original method of CCM is extremely sensitive to periodic fluctuations, inferring interactions between independent strains that oscillate with similar frequencies"; the sensitivity vanishes with alternative criteria, but CCM remains sensitive to high process noise and changes to the attractor {abs}. [Cobey and Baskerville 2016, PLoS ONE 11:e0169050 [V]](https://doi.org/10.1371/journal.pone.0169050)
- Applied as published, CCM finds that influenza "drives" absolute humidity, an implausible direction attributed to shared seasonality; the reply argues for seasonal surrogates as the appropriate null {mem}. [Baskerville and Cobey 2017, Proc. Natl Acad. Sci. 114:E2270–E2271 [V]](https://doi.org/10.1073/pnas.1700369114); [Sugihara, Deyle and Ye 2017, Proc. Natl Acad. Sci. 114:E2272–E2274 [V]](https://doi.org/10.1073/pnas.1700998114)
- Global environmental drivers of influenza were tested by CCM against surrogates that preserve the seasonal cycle {mem}. [Deyle et al. 2016, Proc. Natl Acad. Sci. 113:13081–13086 [V]](https://doi.org/10.1073/pnas.1607747113)
- Noise and external influence degrade CCM's performance in simulation {mem}. [Mønster et al. 2017, Future Gener. Comput. Syst. 73:52–62 [V]](https://doi.org/10.1016/j.future.2016.12.009)
- Multispatial CCM combines CCM with dewdrop regression and detects causal relationships "with as few as five sequential observations" when series are replicated in space {abs}. [Clark et al. 2015, Ecology 96:1174–1181 [V]](https://doi.org/10.1890/14-1479.1)
- Cross-map smoothness detects causality from very short series by measuring the smoothness of the cross map {abs}. [Ma, Aihara and Chen 2014, Sci. Rep. 4:7464 [V]](https://doi.org/10.1038/srep07464)
- Partial cross mapping combines reconstruction, mutual cross mapping and partial correlation to remove indirect causal influences {abs}. [Leng et al. 2020, Nat. Commun. 11:2632 [V]](https://doi.org/10.1038/s41467-020-16238-0)
- Topological causality: the expansions of mappings between delay reconstructions reflect directed coupling strengths and their dependence on the state, giving time-resolved causality indices {abs}. [Harnack et al. 2017, Phys. Rev. Lett. 119:098301 [V]](https://doi.org/10.1103/physrevlett.119.098301)
- "The transitive closure of the interaction graph is the best outcome that can be obtained from state space reconstructions in a purely deterministic system"; continuity detection is discussed alongside CCM {abs}. [Cummins, Gedeon and Spendlove 2015, SIAM J. Appl. Dyn. Syst. 14:335–381 [V]](https://doi.org/10.1137/130946344)
- Linear Granger causality and CCM uncovered interactions with "surprisingly similar performance" for predator–prey cycles, two-species chaotic or stochastic competition, and 10- and 20-species networks; no correspondence was found between the degree of nonlinearity and which method performed best {abs}. [Barraquand et al. 2021, Theor. Ecol. 14:87–105 [V]](https://doi.org/10.1007/s12080-020-00482-7)
- Disputed applications illustrate the stakes: CCM evidence that galactic cosmic rays drive interannual temperature variation was questioned in a reply in the same journal {mem}; CCM on the Vostok record was read as evidence of feedback between temperature and greenhouse gases {mem}. [Tsonis et al. 2015, Proc. Natl Acad. Sci. 112:3253–3256 [V]](https://doi.org/10.1073/pnas.1420291112); [Luo et al. 2015, Proc. Natl Acad. Sci. 112:E4638–E4639 [V]](https://doi.org/10.1073/pnas.1510571112); [van Nes et al. 2015, Nat. Clim. Change 5:445–448 [V]](https://doi.org/10.1038/nclimate2568)

#### Inferences

- The idea record's list of deficiencies in `klimax::psr::compute_ccm_pair` is confirmed by reading the header: convergence is declared by fixed thresholds (`rho_max_lib > 0.25`, a rise above 0.05, and `rho_max_lib >= rho_mid - 0.05`), the default embedding is $E = 3$, $\tau = 1$ for every pair, and there is no lag scan and no surrogate null. Each of these is a documented failure mode above.
- A defensible CCM in the infrastructure needs, at minimum: an embedding chosen per target by held-out simplex skill; the cross-map skill as a function of lag $\ell \in [-L, L]$ with the optimum's sign reported; a null distribution of the convergence statistic $\rho(L_{\max}) - \rho(L_{\min})$ and of $\rho(L_{\max})$ under surrogates that preserve each series' autocorrelation and the shared seasonal cycle (seasonal shifts, twin surrogates, §12); and a verdict of coupled, not coupled or undecidable in the style of kinesis's `transitions` (derived here).
- Since CCM recovers at best the transitive closure (Cummins et al. 2015), a CCM graph should be reported as an ancestral relation, not as direct edges, unless a conditioning step (partial cross mapping, or a conditional-independence test in the style of PCMCI) has been applied (derived here).
- Barraquand et al. (2021) make linear Granger causality the baseline every nonlinear method must beat on the same record; the infrastructure's `tyche::time_series::var` can provide it once a Granger test on the fitted VAR is written (derived here).

#### Gaps

- No finite-sample theory of the convergence statistic exists; "convergence" is judged visually or by ad hoc thresholds in most applications.
- The interaction between generalised synchrony, seasonality and the lag test is not settled when forcing and seasonality coexist.
- CCM for more than two variables (conditional cross mapping) has several proposals and no agreed form.

### 5. Transfer Entropy Is a Conditional Mutual Information Whose Estimation, Not Its Definition, Is the Hard Part

#### Takeaway

Transfer entropy $T_{X \to Y} = I(Y_{t+1}; X_t^{(l)} \mid Y_t^{(k)})$ measures how much the source's past reduces uncertainty about the target's next value beyond the target's own past. For Gaussian processes it equals half the log-ratio of the residual variances of the restricted and full autoregressions, so it is linear Granger causality; more generally it is the expected log-likelihood ratio of two predictive models, and $2N\hat T$ is asymptotically $\chi^2$ for finite-state Markov chains. Its estimation from continuous records is the hard part: plug-in histograms are biased upward by roughly the number of cells over the sample size; the Kraskov–Stögbauer–Grassberger (KSG) nearest-neighbour estimator and its conditional form (Frenzel–Pompe) are the standard for continuous data, with bias that depends on dimension and dependence strength; ordinal (symbolic) estimators trade amplitude information for invariance and robustness. Significance must come from surrogates or local permutations, because the null distribution of any estimator depends on the autocorrelation of the series. Two critiques bound its interpretation: TE can be nonzero without information flow and zero with influence, because it conflates unique and synergistic contributions; and under coarse sampling or unobserved variables it can be spurious.

#### Cited Findings

- Transfer entropy defined as the deviation from the generalised Markov property $p(y_{t+1}\mid y_t^{(k)}, x_t^{(l)}) = p(y_{t+1}\mid y_t^{(k)})$, measured by a Kullback–Leibler divergence (eq. M) {mem}. [Schreiber 2000, Phys. Rev. Lett. 85:461–464 [V]](https://doi.org/10.1103/physrevlett.85.461)
- For Gaussian variables Granger causality and transfer entropy are entirely equivalent (TE is half the Granger log-ratio of residual variances in nats, eq. M) {abs}. [Barnett, Barrett and Seth 2009, Phys. Rev. Lett. 103:238701 [V]](https://doi.org/10.1103/physrevlett.103.238701)
- For a broad class of predictive models the log-likelihood ratio statistic for zero transfer entropy is a consistent estimator of the transfer entropy itself; for finite Markov chains no explicit model is needed; an asymptotic $\chi^2$ distribution holds in general {abs}. [Barnett and Bossomaier 2012, Phys. Rev. Lett. 109:138105 [V]](https://doi.org/10.1103/physrevlett.109.138105)
- The KSG estimator of mutual information uses distances to the $k$-th neighbour in the joint space and neighbour counts in the marginal spaces, with digamma corrections; an erratum followed {mem}. [Kraskov, Stögbauer and Grassberger 2004, Phys. Rev. E 69:066138 [V]](https://doi.org/10.1103/physreve.69.066138); [erratum 2011, Phys. Rev. E 83:019903 [V]](https://doi.org/10.1103/physreve.83.019903)
- The conditional (partial) mutual information has a KSG-type estimator, which estimates transfer entropy directly {mem}; conditional mutual information infers the direction of coupling {mem}. [Frenzel and Pompe 2007, Phys. Rev. Lett. 99:204101 [V]](https://doi.org/10.1103/physrevlett.99.204101); [Vejmelka and Paluš 2008, Phys. Rev. E 77:026214 [V]](https://doi.org/10.1103/physreve.77.026214)
- Fixed-$k$ nearest-neighbour estimators (Kozachenko–Leonenko, KSG) are consistent, with their bias analysed {mem}. [Gao, Oh and Viswanath 2018, IEEE Trans. Inf. Theory 64:5629–5661 [V]](https://doi.org/10.1109/tit.2018.2807481)
- No unbiased estimator of entropy exists for discrete distributions; the plug-in estimator is biased downward for entropy and upward for mutual information, by roughly the number of cells over twice the sample size (eq. M) {mem}. [Paninski 2003, Neural Comput. 15:1191–1253 [V]](https://doi.org/10.1162/089976603321780272)
- KSG estimates can be given error bars and bias control by subsampling {mem}. [Holmes and Nemenman 2019, Phys. Rev. E 100:022404 [V]](https://doi.org/10.1103/physreve.100.022404)
- Symbolic transfer entropy replaces values by ordinal patterns (the rank order of $m$ successive values) and is robust to noise and monotone distortions {mem}; ordinal patterns originate in permutation entropy {mem}. [Staniek and Lehnertz 2008, Phys. Rev. Lett. 100:158101 [V]](https://doi.org/10.1103/physrevlett.100.158101); [Bandt and Pompe 2002, Phys. Rev. Lett. 88:174102 [V]](https://doi.org/10.1103/physrevlett.88.174102)
- Local (pointwise) transfer entropy, $\log p(y_{t+1}\mid y_t^{(k)}, x_t^{(l)}) / p(y_{t+1}\mid y_t^{(k)})$ at each time and place, produces spatiotemporal profiles of information transfer and identifies gliders and domain walls in cellular automata as the dominant transfer agents {abs}. [Lizier, Prokopenko and Zomaya 2008, Phys. Rev. E 77:026110 [V]](https://doi.org/10.1103/physreve.77.026110)
- Multivariate TE decomposes in a graphical model into finite-dimensional contributions conditioned on parents, estimated by a modified PC algorithm "with a very low estimation dimension" {abs}. [Runge et al. 2012, Phys. Rev. Lett. 108:258701 [V]](https://doi.org/10.1103/physrevlett.108.258701)
- A conditional-independence test from the nearest-neighbour CMI estimator with a local permutation scheme (shuffling the source among neighbours in the conditioning space) {mem}. [Runge 2018, PMLR 84:938–947 [V]](https://proceedings.mlr.press/v84/runge18a.html)
- Transfer entropy and causation entropy "do not, in fact, quantify the flow of information. At one and the same time they can overestimate flow or underestimate influence"; dyadic measures miss polyadic dependencies {abs}. [James, Barnett and Crutchfield 2016, Phys. Rev. Lett. 116:238701 [V]](https://doi.org/10.1103/physrevlett.116.238701)
- Spurious causalities with transfer entropy arise from unobserved variables and coarse sampling {mem}. [Smirnov 2013, Phys. Rev. E 87:042917 [V]](https://doi.org/10.1103/physreve.87.042917)

#### Inferences

- Barnett and Bossomaier's result is what makes the kinesis framework's held-out objective coherent: the held-out difference in log-loss between a predictor of $B$'s structure from its own past and one that adds $A$'s structure is an out-of-sample estimate of a transfer entropy between symbolisations, and on finite alphabets it needs no model beyond smoothed counts (derived here).
- The framework will estimate information on small alphabets from short records, where plug-in bias is of the order of $(|A|-1)(|B|-1)\cdot|\text{past}|/(2T\ln 2)$ bits for independent symbols (eq. M, after Paninski 2003); the held-out estimate is the remedy, since its expectation under independence is non-positive rather than positive, provided probabilities are smoothed (Krichevsky–Trofimov or the hierarchical Dirichlet backoff syntaxis already holds) so that no held-out symbol has zero probability (derived here).
- The infrastructure holds no estimator of mutual information for continuous data at all: tyche's `probability/information.hpp` computes entropy and relative entropy of given laws and kernels, and nothing in the foundations implements KSG, Frenzel–Pompe, ordinal patterns or a local permutation test (searched this session). These are general methods and belong in tyche.
- Local transfer entropy is the natural read-out for "when and where" coupling acts in a city or an ecosystem, and it is free once a held-out predictor exists: it is the pointwise log-ratio of the two predictors' probabilities (derived here).

#### Gaps

- KSG estimators have no finite-sample guarantees for dependent data; their null distributions under autocorrelation require surrogates whose validity is itself conditional.
- Choosing $k$ and $l$ (the histories) is a model-selection problem usually solved in-sample; non-uniform embedding (§9) is the principled answer but adds selection to be accounted for.
- Interpreting TE as flow is disputed (James et al. 2016); a decomposition that separates unique from synergistic transfer has no agreed estimator (§6).

### 6. Multivariate Information Measures Separate Direct From Indirect and Unique From Synergistic Transfer Only Under Axioms That Are Not Agreed

#### Takeaway

Pairwise transfer entropy confounds direct, indirect and common-cause dependence. Three families of remedy exist. Causation entropy conditions the transfer from a set of sources on all other candidate sources, and optimal causation entropation (oCSE) selects the minimal set of parents of each target by a forward discovery stage and a backward removal stage, which is consistent under a Markov and faithfulness assumption. Partial information decomposition (PID) splits the information that several sources carry about a target into redundant, unique and synergistic parts; the lattice is agreed, the redundancy function is not, and the candidate measures give different answers on simple gates. Predictive information, the mutual information between a process's past and its future, measures how much structure a single process has, and its divergence with the length of the past classifies processes. For the kinesis framework, which looks for a structure of $A$ that informs a structure of $B$ beyond $B$'s past, these results say two things: conditioning on the other candidate drivers is necessary before an edge is read as direct, and a pair of structures that is informative only jointly (synergy) is invisible to any pairwise search.

#### Cited Findings

- Causation entropy, $C_{J \to I \mid K} = H(I_{t+1}\mid K_t) - H(I_{t+1}\mid K_t, J_t)$ (eq. M), generalises transfer entropy to condition on any set; for synchronisation in networks of coupled oscillators it identifies the network structure where pairwise TE does not {mem}. [Sun and Bollt 2014, Physica D 267:49–57 [V]](https://doi.org/10.1016/j.physd.2013.07.001)
- The direct parents of a node are the minimal set of nodes that maximises causation entropy; oCSE finds them by aggregative discovery and progressive removal, with a permutation test at each step, and is shown to be more accurate than conditioning on everything or on nothing for finite records {abs}. [Sun, Taylor and Bollt 2015, SIAM J. Appl. Dyn. Syst. 14:73–106 [V]](https://doi.org/10.1137/140956166)
- Causation entropy identifies indirect influences, dominance of neighbours and anticipatory coupling in examples {mem}. [Cafaro, Lord, Sun and Bollt 2015, Chaos 25:043106 [V]](https://doi.org/10.1063/1.4916902)
- Partial information decomposition: the information that sources carry about a target is decomposed on a lattice of redundancies; the original redundancy measure $I_{\min}$ is proposed {mem}. [Williams and Beer 2010, arXiv:1004.2515 [V]](https://arxiv.org/abs/1004.2515)
- A unique-information measure defined by optimising over distributions with the same source–target marginals (the "BROJA" measure) {mem}. [Bertschinger et al. 2014, Entropy 16:2161–2183 [V]](https://doi.org/10.3390/e16042161)
- Information-theoretic measures of influence based on causal interventions, distinct from observational TE {mem}; a postulate-based quantification of causal influence that TE fails in examples {mem}. [Ay and Polani 2008, Adv. Complex Syst. 11:17–41 [V]](https://doi.org/10.1142/s0219525908001465); [Janzing et al. 2013, Ann. Stat. 41:2324–2358 [V]](https://doi.org/10.1214/13-aos1145)
- Causal emergence: effective information can peak at a macroscopic description (a coarse-graining of states), so the scale at which a system is described affects measured causal structure {abs}. [Hoel, Albantakis and Tononi 2013, Proc. Natl Acad. Sci. 110:19790–19795 [V]](https://doi.org/10.1073/pnas.1314922110)
- A framework for causal emergence in multivariate data, built on integrated information decomposition and giving criteria computable from data {abs}. [Rosas et al. 2020, PLoS Comput. Biol. 16:e1008289 [V]](https://doi.org/10.1371/journal.pcbi.1008289)
- Predictive information $I_{\text{pred}}(T)$, the mutual information between a past of length $T$ and the entire future, is subextensive; its growth (finite, logarithmic, power-law) classifies the complexity of processes and is the unique measure of complexity satisfying stated conditions {mem}. [Bialek, Nemenman and Tishby 2001, Neural Comput. 13:2409–2463 [V]](https://doi.org/10.1162/089976601753195969)

#### Inferences

- The kinesis framework's objective, held-out $I(\sigma_A(\text{past}_A); \sigma_B(B_{t+\ell}) \mid \sigma_B(\text{past}_B))$, is a transfer entropy between symbolisations; to be read as a direct coupling it must also condition on the structures of other candidate drivers, as oCSE does. Without that, a common driver $C$ of $A$ and $B$ produces a positive objective for $A \to B$ whenever $A$ is a better proxy of $C$'s past than $B$'s own past is (derived here). `kinesis::substructure` admits one declared condition per hypothesis and its checks show the effect (a spurious gain of 0.667 bits falling to 0.004 when the common driver is the condition); conditions found by search, as oCSE finds them, are listed there as not built.
- A greedy pairwise search cannot find synergistic couplings: for $B_{t+1} = A_t \oplus C_t$ with independent uniform bits, $I(A_t; B_{t+1}) = I(C_t; B_{t+1}) = 0$ while $I(A_t, C_t; B_{t+1}) = 1$ bit, so every single-source objective is zero (the standard XOR example, derived here). The framework should therefore allow pairs of sources in its genotype, at a declared cost in the count of hypotheses (§17).
- Hoel et al.'s causal emergence implies that the information carried by a coarsening need not decrease monotonically when the target is coarsened; it supports the correction in §17 that only the source side is monotone.
- PID should not be offered as a verdict until the redundancy function is declared by the caller, in the manner kybernesis declares its standards; offering several declared measures side by side, as a credal set of decompositions, matches the infrastructure's practice (derived here).

#### Gaps

- No PID measure is agreed; for more than two sources the lattice grows super-exponentially and estimation from short records is unsolved.
- oCSE's consistency is asymptotic; its behaviour on records of tens of points, typical of ecology, is not characterised.
- The relation between predictive information of a symbolised process and the predictive information of the underlying process under coarse-graining is only bounded (it cannot increase), not computed.

### 7. Causal Discovery From Time Series Is Consistent Only Under Stationarity, Faithfulness, Sufficiency and the Right Sampling, and Each Fails in Earth Records

#### Takeaway

Granger's test asks whether a variable's past improves the prediction of another beyond the other's own past and the conditioning set; it is linear and conditional on the variables included. The PC-type algorithms for time series (PCMCI, PCMCI+, LPCMCI) remove the conditioning-set problem by first selecting a small set of candidate parents for each variable and then testing momentary conditional independence, which controls false positives under autocorrelation better than full conditioning and keeps power higher than Granger tests on all variables. They differ in what they admit: PCMCI assumes no contemporaneous links and causal sufficiency; PCMCI+ adds contemporaneous links; LPCMCI admits latent confounders and returns a partial ancestral graph. Regime-PCMCI and CD-NOD handle nonstationarity by regimes or by a domain index. Liang–Kleeman information flow gives a closed-form rate for linear systems. LiNGAM and VARLiNGAM identify contemporaneous direction from non-Gaussian noise. Every method's guarantees rest on stationarity, faithfulness, causal sufficiency (or a declared latent structure) and on sampling that resolves the causal time scale; time aggregation and subsampling create spurious contemporaneous links and can reverse lagged ones. There is a deeper limit: conditional-independence testing has no uniformly valid test with power against all alternatives, so every test embodies a restriction of the hypothesis class.

#### Cited Findings

- Granger causality: a variable causes another if its past improves the prediction of the other beyond the information otherwise available {mem}; Geweke's measures of linear dependence and feedback decompose it by frequency and into instantaneous parts {mem}. [Granger 1969, Econometrica 37:424–438 [V]](https://doi.org/10.2307/1912791); [Geweke 1982, J. Am. Stat. Assoc. 77:304–313 [V]](https://doi.org/10.1080/01621459.1982.10477803)
- PCMCI: condition selection by an adapted PC algorithm followed by the momentary conditional independence test; it detects causal links with high power in large-scale datasets while controlling false positives under strong autocorrelation {mem}. [Runge et al. 2019, Sci. Adv. 5:eaau4996 [V]](https://doi.org/10.1126/sciadv.aau4996)
- Causal network reconstruction from time series is reviewed with its assumptions (stationarity, causal sufficiency, faithfulness, the Markov condition) and their violations {abs}. [Runge 2018, Chaos 28:075310 [V]](https://doi.org/10.1063/1.5025050)
- PCMCI+ extends PCMCI to contemporaneous links, with orientation phases and conservative rules {mem}. [Runge 2020, PMLR 124:1388–1397 [V]](https://proceedings.mlr.press/v124/runge20a.html)
- LPCMCI handles latent confounders, returning partial ancestral graphs, with improved recall over FCI-type methods in autocorrelated data {mem}. [Gerhardus and Runge 2020, Advances in Neural Information Processing Systems 33 [V]](https://proceedings.neurips.cc/paper_files/paper/2020/hash/94e70705efae423efda1088614128d0b-Abstract.html)
- Regime-PCMCI learns regime-dependent causal graphs and the assignment of time points to regimes {abs}. [Saggioro et al. 2020, Chaos 30:113115 [V]](https://doi.org/10.1063/5.0020538)
- Causal discovery from heterogeneous or nonstationary data (CD-NOD) uses a surrogate index of domain or time to find changing modules and identify directions {mem}. [Huang et al. 2020, J. Mach. Learn. Res. 21(89):1–53 [V]](https://jmlr.org/papers/v21/19-232.html)
- The PC algorithm is consistent for high-dimensional sparse DAGs under stated conditions {mem}; strong faithfulness fails for a non-negligible fraction of distributions, so uniform consistency is out of reach {mem}. [Kalisch and Bühlmann 2007, J. Mach. Learn. Res. 8(22):613–636 [V]](https://jmlr.org/papers/v8/kalisch07a.html); [Uhler et al. 2013, Ann. Stat. 41:436–463 [V]](https://doi.org/10.1214/12-aos1080)
- No conditional-independence test is uniformly valid and has power against any alternative when the conditioning variable is continuous; restrictions on the null are necessary, and the generalised covariance measure is proposed {abs}. [Shah and Peters 2020, Ann. Stat. 48:1514–1538 [V]](https://doi.org/10.1214/19-aos1857)
- LiNGAM identifies a linear acyclic causal model from non-Gaussian errors {mem}; its time-series form (VARLiNGAM) identifies contemporaneous and lagged effects {mem}. [Shimizu et al. 2006, J. Mach. Learn. Res. 7(72):2003–2030 [V]](https://jmlr.org/papers/v7/shimizu06a.html); [Hyvärinen et al. 2010, J. Mach. Learn. Res. 11(56):1709–1731 [V]](https://jmlr.org/papers/v11/hyvarinen10a.html)
- Information flow between components of a dynamical system has a closed form, asymmetric by construction {mem}; for linear systems it is estimated from the covariance of the series and their time derivatives, with an estimator of significance {abs}. [Liang and Kleeman 2005, Phys. Rev. Lett. 95:244101 [V]](https://doi.org/10.1103/physrevlett.95.244101); [Liang 2014, Phys. Rev. E 90:052150 [V]](https://doi.org/10.1103/physreve.90.052150)
- An intercomparison on the CauseMe platform found that time aggregation, subsampling and nonlinearity degrade every method, and that performance depends strongly on the class of problem {txt, partial}. [Runge et al. 2019, Nat. Commun. 10:2553 [V]](https://doi.org/10.1038/s41467-019-10105-3)
- Many short time series (for instance, one per individual or site) can be pooled for causal discovery by amortising a model across samples {mem}. [Löwe et al. 2022, PMLR 177:509–525 [V]](https://proceedings.mlr.press/v177/lowe22a.html)
- A review of causal inference for the Earth system lists the methods, the questions they answer and their assumptions {abs}. [Runge et al. 2023, Nat. Rev. Earth Environ. 4:487–505 [V]](https://doi.org/10.1038/s43017-023-00431-y)

#### Inferences

- The infrastructure holds the pieces for a PCMCI-type method but not the method: peira's `graphs` decides d-separation and adjustment sets on a declared graph; tyche's `var` fits VARs; tyche's `testing` controls error rates. Nothing performs condition selection followed by a momentary conditional-independence test on a record. It belongs in peira (causal graphs are peira's) with its conditional-independence tests in tyche (derived here).
- Shah and Peters (2020) make explicit what the kinesis framework does implicitly: by restricting the source to a symbol from a declared finite family, it restricts the alternative so that a valid test with power exists; the restriction should be declared in each verdict, because a "not coupled" verdict means "not coupled through any structure in the family" (derived here).
- The framework's search over lags $\ell$ should report the lag profile, not only the best lag, since Runge et al. (2019, Nat. Commun.) show that aggregation moves information between lags; a coupling whose information sits at lag zero in daily data is not identified as directed (derived here).

#### Gaps

- Faithfulness, sufficiency and stationarity cannot be tested from the record alone; methods report graphs conditional on them.
- Mixed sampling rates (a monthly ecological count beside an hourly weather record) and irregular sampling have no standard treatment in PCMCI-type methods.
- Causal discovery on event records (point processes) beside continuous series has no unified method (§2).

### 8. Partitions of a Reconstructed State Space Are Judged by What They Preserve, and Only Generating Partitions Preserve Everything

#### Takeaway

A symbolisation maps a trajectory to a word over a finite alphabet. A generating partition makes this map injective almost everywhere, so the symbolic process carries the full Kolmogorov–Sinai entropy; for two-dimensional maps generating partitions can be built through homoclinic tangencies or periodic orbits, and from data they can be estimated by aligning the partition with unstable periodic orbits or by minimising the inconsistency between the symbolic and the original neighbourhoods. A misplaced partition, even slightly, loses entropy and can create spurious structure. Ordinal patterns are a different route: they are invariant under strictly increasing transformations of each variable and need no partition boundaries, and for piecewise monotone interval maps the permutation entropy equals the metric entropy. Ulam's method, the transfer operator projected on a box partition, converges for one-dimensional expanding maps and underlies set-oriented methods for invariant measures and almost-invariant sets; in molecular dynamics the same idea, under the name Markov state models, is judged by a variational principle (VAC, VAMP) whose scores can be cross-validated. The lesson for the kinesis framework is that a family of partitions should be judged by a held-out score with a declared target, which is exactly what the Markov-state-model literature found necessary after in-sample scores overfitted.

#### Cited Findings

- Generating partitions for two-dimensional maps are constructed by connecting homoclinic tangencies {mem}. [Grassberger and Kantz 1985, Phys. Lett. A 113:235–238 [V]](https://doi.org/10.1016/0375-9601(85)90016-7)
- Generating partitions can be estimated from unstable periodic orbits {mem}. [Davidchack, Lai, Bollt and Dhamala 2000, Phys. Rev. E 61:1353–1356 [V]](https://doi.org/10.1103/physreve.61.1353)
- A misplaced partition degrades the symbolic dynamics and can make the symbolic description misleading about the underlying system {mem}. [Bollt, Stanford, Lai and Życzkowski 2000, Phys. Rev. Lett. 85:3524–3527 [V]](https://doi.org/10.1103/physrevlett.85.3524); [Bollt et al. 2001, Physica D 154:259–286 [V]](https://doi.org/10.1016/s0167-2789(01)00242-1)
- Generating partitions can be estimated from observed time series by requiring that symbolic neighbours be neighbours in the reconstruction (minimising false neighbours of the symbolisation) {abs}. [Kennel and Buhl 2003, Phys. Rev. Lett. 91:084102 [V]](https://doi.org/10.1103/physrevlett.91.084102); [Buhl and Kennel 2005, Phys. Rev. E 71:046213 [V]](https://doi.org/10.1103/physreve.71.046213)
- Generating partitions estimated from data via tessellations adapted to the dynamics {mem}. [Hirata, Judd and Kilminster 2004, Phys. Rev. E 70:016215 [V]](https://doi.org/10.1103/physreve.70.016215)
- Permutation entropy is defined from the frequencies of ordinal patterns of order $m$ {mem}; for piecewise monotone interval maps it equals the Kolmogorov–Sinai entropy {mem}; ordinal methods are surveyed in a monograph {mem}. [Bandt and Pompe 2002, Phys. Rev. Lett. 88:174102 [V]](https://doi.org/10.1103/physrevlett.88.174102); [Bandt, Keller and Pompe 2002, Nonlinearity 15:1595–1602 [V]](https://doi.org/10.1088/0951-7715/15/5/312); [Amigó 2010, Permutation Complexity in Dynamical Systems, Springer [V]](https://doi.org/10.1007/978-3-642-04084-9)
- Ulam's method, the projection of the Perron–Frobenius operator on a partition into intervals, was proposed as a conjecture {mem} and proved to converge for expanding piecewise $C^2$ interval maps {mem}. [Ulam 1960, A Collection of Mathematical Problems, Interscience [M]]; [Li 1976, J. Approx. Theory 17:177–186 [V]](https://doi.org/10.1016/0021-9045(76)90037-x)
- Set-oriented methods approximate invariant measures and almost-invariant sets by subdivision of boxes {mem}; almost-invariant and finite-time coherent sets are found from transfer operators {mem}. [Dellnitz and Junge 1999, SIAM J. Numer. Anal. 36:491–515 [V]](https://doi.org/10.1137/s0036142996313002); [Froyland and Padberg 2009, Physica D 238:1507–1523 [V]](https://doi.org/10.1016/j.physd.2009.03.002)
- Data-driven approximations of transfer operators and Koopman operators (EDMD and its kernel forms) are reviewed {mem}. [Klus et al. 2018, J. Nonlinear Sci. 28:985–1010 [V]](https://doi.org/10.1007/s00332-017-9437-7); [Williams, Kevrekidis and Rowley 2015, J. Nonlinear Sci. 25:1307–1346 [V]](https://doi.org/10.1007/s00332-015-9258-5)
- Markov state models: theory and validation of discretised dynamics, the choice of lag and the Chapman–Kolmogorov test {mem}. [Prinz et al. 2011, J. Chem. Phys. 134:174105 [V]](https://doi.org/10.1063/1.3565032)
- A variational principle for conformational dynamics (VAC) gives an objective for the choice of basis or partition {mem}; its generalisation to non-reversible processes (VAMP) {mem}; VAMPnets learn the partition end to end {mem}. [Noé and Nüske 2013, Multiscale Model. Simul. 11:635–655 [V]](https://doi.org/10.1137/110858616); [Wu and Noé 2020, J. Nonlinear Sci. 30:23–66 [V]](https://doi.org/10.1007/s00332-019-09567-y); [Mardt et al. 2018, Nat. Commun. 9:5 [V]](https://doi.org/10.1038/s41467-017-02388-1)
- Variational scores of Markov state models must be cross-validated: overfitting with many states makes the in-sample score violate the variational bound, and the generalised matrix Rayleigh quotient on held-out data selects the number of states and the featurisation {abs}. [McGibbon and Pande 2015, J. Chem. Phys. 142:124105 [V]](https://doi.org/10.1063/1.4916292)

#### Inferences

- The infrastructure has three Ulam constructions and none on data at scale: kinesis's `analysis` builds the transfer operator on a declared system; `ploke::topologize::build_ulam_partition` builds one on an embedded record but caps the grid at `kMaxEmpiricalUlamBins = 16` cells per axis with fixed uniform, quantile or principal-axis strategies; klimax has none. None estimates a generating partition, none scores a partition on held-out data (read this session).
- McGibbon and Pande's result is the precedent the kinesis framework most needs: a partition chosen by in-sample information always prefers more cells; the held-out objective should be the default, and a VAMP-type score is a second objective for the self-predictive structure of each system on its own (derived here).
- Ordinal patterns should be one of the framework's declared families: they are chart-invariant under strictly increasing coordinate maps (unlike value partitions), need no boundaries, and their alphabet $m!$ is fixed in advance, which simplifies the count of hypotheses (derived here).

#### Gaps

- Generating partitions are not known to exist constructively beyond low-dimensional maps; from noisy records only approximations exist, without guarantees.
- For flows sampled at a finite step, the relation between the partition, the sampling step and the entropy rate captured is only heuristic.
- Ordinal patterns lose amplitude, which is often the ecologically meaningful quantity (a threshold of abundance); mixed families (ordinal plus one threshold) have no theory.

### 9. The Substructure Framework Has Close Precedents in the Information Bottleneck, Causal-State Reconstruction and Prequential Scoring, but None Couples Systems Under Held-Out Control

#### Takeaway

The kinesis framework searches over structure maps $\sigma_A, \sigma_B$ from declared families, coarsened over the lattice of set partitions, for the pair whose held-out information about $B$'s future beyond $B$'s past is greatest, with circular or seasonal-shift nulls and a protocol of discovery and confirmation; it was built during this survey as `kinesis::substructure` (kinesis's decision 0010, ADR 0212), and its design already follows several of the precedents below. Each element has a precedent. The information bottleneck compresses a source into a partition that keeps information about a relevant variable, and its agglomerative form climbs the partition lattice from fine to coarse, merging the pair of cells that loses least information; the deterministic variant yields hard partitions. Predictive and multivariate bottlenecks apply the same idea to the past and future of one process, or to several. Causal-state reconstruction (CSSR, ε-machines) finds the coarsest partition of pasts that is sufficient for the future, and its transducer form (ε-transducers) finds the coarsest partition of joint input–output pasts that is sufficient for the output's future: precisely a structure of $A$ that informs $B$. Optimal symbolic partitions for transfer entropy and prediction have been sought in time-series analysis, and non-uniform embedding chooses the past components that carry information about a target. What none of these supplies is the held-out control: they choose partitions in-sample, with permutation tests at best. The prequential principle and the variational precedent of §8 supply it; blocked cross-validation with a gap keeps the held-out part independent enough of the training part.

#### Cited Findings

- The information bottleneck: compress $X$ into $T$ maximising $I(T;Y) - \beta^{-1} I(T;X)$ (eq. M) {mem}. [Tishby, Pereira and Bialek 1999/2000, arXiv:physics/0004057 [V]](https://arxiv.org/abs/physics/0004057)
- The agglomerative information bottleneck merges, at each step, the two clusters whose merger loses least information about the relevant variable, producing a hierarchy of hard partitions {mem}. [Slonim and Tishby 1999, Advances in Neural Information Processing Systems 12 [V]](https://proceedings.neurips.cc/paper_files/paper/1999/hash/be3e9d3f7d70537357c67bb3f4086846-Abstract.html)
- The deterministic information bottleneck replaces the compression term $I(T;X)$ by $H(T)$ and yields hard, deterministic clusterings, more efficient in compression {abs}. [Strouse and Schwab 2017, Neural Comput. 29:1611–1630 [V]](https://doi.org/10.1162/neco_a_00961)
- The multivariate information bottleneck compresses several variables with respect to several relevant ones by Bayesian networks of compression and relevance {mem}. [Slonim, Friedman and Tishby 2006, Neural Comput. 18:1739–1789 [V]](https://doi.org/10.1162/neco.2006.18.8.1739)
- Optimal causal inference: the predictive bottleneck applied to a process's past and future recovers the causal states in the limit of no compression, and gives a hierarchy of approximate models at finite $\beta$ {abs}. [Still, Crutchfield and Ellison 2010, Chaos 20:037111 [V]](https://doi.org/10.1063/1.3489885)
- Past–future information bottleneck for dynamical systems, Gaussian case in closed form {mem}. [Creutzig, Globerson and Tishby 2009, Phys. Rev. E 79:041925 [V]](https://doi.org/10.1103/physreve.79.041925)
- Causal states: equivalence classes of pasts with the same conditional future, the minimal sufficient statistic of the past for the future; ε-machines are their automaton {mem}. [Crutchfield and Young 1989, Phys. Rev. Lett. 63:105–108 [V]](https://doi.org/10.1103/physrevlett.63.105); [Shalizi and Crutchfield 2001, J. Stat. Phys. 104:817–879 [V]](https://doi.org/10.1023/a:1010388907793)
- CSSR reconstructs causal states from a discrete series by splitting histories by a significance test, consistent as the series lengthens {mem}. [Shalizi and Klinkner 2004, arXiv:cs/0406011 [V]](https://arxiv.org/abs/cs/0406011)
- Local causal states for spatiotemporal fields (light cones as pasts) give automatic filters of coherent structures {mem}. [Shalizi et al. 2006, Phys. Rev. E 73:036104 [V]](https://doi.org/10.1103/physreve.73.036104); [Rupe and Crutchfield 2018, Chaos 28:075312 [V]](https://doi.org/10.1063/1.5021130)
- ε-transducers: the minimal, optimally predictive models of input–output processes, the causal states of a joint past for the output's future {abs}. [Barnett and Crutchfield 2015, J. Stat. Phys. 161:404–451 [V]](https://doi.org/10.1007/s10955-015-1327-5)
- Between order and chaos: a review of computational mechanics and the statistical complexity of processes {mem}. [Crutchfield 2012, Nat. Phys. 8:17–24 [V]](https://doi.org/10.1038/nphys2190)
- Non-uniform embedding selects, by a greedy search on conditional mutual information, the past components of the driver and the target that inform the target, and gives a direct measure of coupling {abs}. [Vlachos and Kugiumtzis 2010, Phys. Rev. E 82:016207 [V]](https://doi.org/10.1103/physreve.82.016207); [Faes, Nollo and Porta 2011, Phys. Rev. E 83:051112 [V]](https://doi.org/10.1103/physreve.83.051112); [Kugiumtzis 2013, Phys. Rev. E 87:062918 [V]](https://doi.org/10.1103/physreve.87.062918)
- Greedy selection of parents with hierarchical statistical tests, controlling the family-wise error rate, scales multivariate transfer entropy to networks of about 100 nodes {abs}. [Novelli et al. 2019, Netw. Neurosci. 3:827–847 [V]](https://doi.org/10.1162/netn_a_00092)
- The prequential principle: a forecasting system is judged by its sequential predictions of the data as they arrive {mem}; minimum description length chooses models by the length of the code they give the data {mem}. [Dawid 1984, J. R. Stat. Soc. A 147:278 ff. [V]](https://doi.org/10.2307/2981683); [Rissanen 1978, Automatica 14:465–471 [V]](https://doi.org/10.1016/0005-1098(78)90005-5)
- Cross-validation for dependent data leaves out a block with a gap ($h$-block, $hv$-block) so that training and test are nearly independent {mem}; for purely autoregressive models standard $K$-fold cross-validation is valid when residuals are uncorrelated {mem}. [Burman, Chow and Nolan 1994, Biometrika 81:351–358 [V]](https://doi.org/10.1093/biomet/81.2.351); [Racine 2000, J. Econom. 99:39–61 [V]](https://doi.org/10.1016/s0304-4076(00)00030-0); [Bergmeir, Hyndman and Koo 2018, Comput. Stat. Data Anal. 120:70–83 [V]](https://doi.org/10.1016/j.csda.2017.11.003)

#### Inferences

- The framework's coupling of two structure maps is an ε-transducer problem restricted to declared families: Barnett and Crutchfield's causal states of the joint past are the coarsest partition sufficient for $B$'s future; the framework searches a smaller space and asks a weaker question (is some coarsening of $A$ informative beyond $B$'s own past) (derived here).
- The agglomerative bottleneck answers the idea record's pruning question correctly. Since $I(f(S_A); B_{+} \mid P_B) \le I(S_A; B_{+} \mid P_B)$ for any coarsening $f$ of the source (§17), a search should start from the finest admissible partition of the source and merge, stopping a branch once the information falls below a threshold; every descendant of a pruned node is no better. Pruning from the coarse end, as the record proposes, is invalid (derived here). `kinesis::substructure`'s agglomerative path follows the valid direction, from the hypothesis's source alphabet down to two blocks, and chooses the level by held-out gain.
- The held-out objective should be computed prequentially or by blocked folds with a gap of at least the longest lag plus the embedding window, so that no test point's past overlaps a training point's future; with seasonal records the folds should be whole years (derived here).
- Shalizi and Klinkner's splitting test and Novelli et al.'s hierarchical tests are in-sample; combined with a confirmation part used once (tyche's online control), they would give the framework its confirmation stage (derived here).

#### Gaps

- No information-bottleneck method has a held-out or prequential objective with finite-sample guarantees; the trade-off parameter is chosen in-sample.
- ε-transducers from short, noisy, real-valued records have no estimator in practice.
- The interaction between partition search and the choice of lag (both selected on the same data) has no correction for selection beyond splitting the record.

### 10. Combinatorial Search Over Structures Finds Good Models Only When the Selection It Performs Is Paid For

#### Takeaway

Searching a discrete space of structures (embeddings, partitions, graphs) by greedy steps, genetic algorithms, simulated annealing or Markov chain Monte Carlo is standard, and each has a principled objective in the literature: description length for embeddings and model terms (Judd and Mees 1998; Small and Tse 2004; Rissanen 1978; §1, §9), posterior probability for graphs, held-out loss for predictors. Two lessons recur. First, a search inflates its best score: the maximum of many noisy estimates is biased upward by an amount that grows with the logarithm of the number of effectively distinct candidates, so the best structure's in-sample score is not evidence. Second, MCMC over structures (graphs, orders, partitions) gives a posterior over structures rather than one winner, and with it a calibrated uncertainty about each edge; order-space samplers mix better than structure-space samplers. The kinesis framework's ask–tell search over heuresis's algorithms is sound as an engine, but its outputs must be treated as hypotheses selected on the discovery part, with their inflation removed by a null run of the whole search and by the validation and confirmation parts.

#### Cited Findings

- MCMC over graphical models (MC³) samples structures by local moves {mem}; sampling over orders of variables mixes better {mem}. [Madigan, York and Allard 1995, Int. Stat. Rev. 63:215 ff. [V]](https://doi.org/10.2307/1403615); [Friedman and Koller 2003, Mach. Learn. 50:95–125 [V]](https://doi.org/10.1023/a:1020249912095)
- Split–merge Markov chain samplers move between partitions of a set efficiently for mixture models {mem}. [Jain and Neal 2004, J. Comput. Graph. Stat. 13:158–182 [V]](https://doi.org/10.1198/1061860043001)
- Data reuse after selection invalidates naive tests; the reusable holdout answers adaptively chosen questions with a guarantee by adding noise to comparisons with the holdout {mem}. [Dwork et al. 2015, Science 349:636–638 [V]](https://doi.org/10.1126/science.aaa9375)

#### Inferences

- For $K$ effectively independent candidates whose estimated information under the null is approximately normal with standard deviation $s$, the expected best null score is about $s\sqrt{2\ln K}$ (eq. M, the Gaussian extreme-value approximation); with $K = 10^6$ this is $5.3s$, so a discovery score must be compared to the null distribution of the search's maximum, obtained by running the same search on surrogate records, not to the null of one candidate (derived here).
- The effective number of candidates is far smaller than the nominal count, because coarsenings of one partition are strongly correlated; the null run of the whole search measures the inflation without having to count (derived here).
- MCMC over the partition lattice (split–merge moves) is a natural addition to the framework's search algorithms: it would report how much of the posterior mass supports each coupling, a measure of the robustness of a discovery to the choice of partition (derived here).
- heuresis's `evolution` already has archives that admit by a judge and retire with reasons, and tyche's `testing` already has Thresholdout; the needs domain (ADR 0125) composes them into exactly this protocol. The kinesis framework should reuse that composition rather than write a new one (derived here, from CLAUDE.md §1 and §3.1).

#### Gaps

- No theory bounds the selection inflation for searches over the partition lattice with dependent data.
- The framework's genotype (a structure map, a coarsening, a lag, a pair of systems) mixes discrete spaces; geometric operators for such products exist in heuresis's `spaces`, but their efficiency on information objectives is unstudied.

### 11. Topological Methods Recover Robust Features of Dynamics From Data, With Rigour Only Where an Outer Approximation of the Map Is Available

#### Takeaway

Two topological programmes apply to records. Persistent homology of point clouds (embedded records, sliding windows) detects loops and voids that persist across scales; it detects periodicity and quasiperiodicity in sliding-window embeddings, and witness complexes resolve the homology of attractors below the embedding thresholds of Takens's theorem. Conley–Morse theory decomposes the global dynamics into Morse sets (recurrent pieces) ordered by a poset of connections and assigns each a Conley index; computed on an outer approximation of a map on a grid (a multivalued map), it gives rigorous statements about the true dynamics, and databases of Morse graphs over parameter space summarise global dynamics combinatorially. From data, rigour requires a bound on the map's error; without one, Morse decompositions from data are heuristic but robust. Topological statements are chart-invariant (they survive any homeomorphism), so they are the right kind of output for reconstructed systems, but they are coarse and say little about coupling between systems.

#### Cited Findings

- Persistence of sliding-window embeddings quantifies periodicity in time series, with stability results {mem}. [Perea and Harer 2015, Found. Comput. Math. 15:799–838 [V]](https://doi.org/10.1007/s10208-014-9206-z)
- Witness complexes on delay reconstructions of low dimension resolve the homology of the attractor, even below the dimensions the embedding theorems require {abs}. [Garland, Bradley and Meiss 2016, Physica D 334:49–59 [V]](https://doi.org/10.1016/j.physd.2016.03.006)
- Topology of attractors can be computed from time series data {mem}. [Muldoon, MacKay, Huke and Broomhead 1993, Physica D 65:1–16 [V]](https://doi.org/10.1016/0167-2789(92)00026-u)
- Construction of symbolic dynamics from experimental time series by computational topology (Conley index from data) {mem}. [Mischaikow, Mrozek, Reiss and Szymczak 1999, Phys. Rev. Lett. 82:1144–1147 [V]](https://doi.org/10.1103/physrevlett.82.1144)
- A database schema for the analysis of global dynamics of multiparameter systems: rigorous outer approximations, Morse decompositions and Conley indices over a grid of parameters, demonstrated on a Leslie population model {abs}. [Arai et al. 2009, SIAM J. Appl. Dyn. Syst. 8:757–789 [V]](https://doi.org/10.1137/080734935)
- Combinatorial outer approximations and their computation of Morse decompositions {mem}. [Kalies, Mischaikow and VanderVorst 2005, Found. Comput. Math. 5:409–449 [V]](https://doi.org/10.1007/s10208-004-0163-9)
- Combinatorial-topological framework for the analysis of global dynamics, with software {mem}. [Bush et al. 2012, Chaos 22:047508 [V]](https://doi.org/10.1063/1.4767672)

#### Inferences

- ploke already holds a Conley–Morse decomposition (`ploke::topalg::conley_morse_decomposition`, returning Morse sets, their poset, attractors, saddles and repellers, Conley Betti numbers and a manifest of what was lost), applied by `topologize` to an Ulam partition of an embedded record of at most 16 cells per axis and 36 points for Rips complexes (read this session). This is the infrastructure's only Conley–Morse code; what it lacks is an outer approximation with a declared error, so its decompositions from data are heuristic and should say so in their manifest (derived here).
- For coupling, topology offers one test that information measures do not: whether the Morse graph of $B$'s reconstruction changes when conditioned on a region of $A$'s. This is untested in the literature as far as this survey found, and is chart-invariant by construction (derived here; a research question, not a recommendation).

#### Gaps

- No method attaches rigour to Morse decompositions from noisy finite records without an assumed bound on the map's error.
- Persistent homology of embedded records is sensitive to sampling density and noise; its null distributions (when is a loop significant) are under-developed for dependent data.

### 12. A Surrogate Null Tests Only the Hypothesis It Preserves, and Seasonal Nulls Have a Resolution Floor Set by the Number of Seasons

#### Takeaway

Every surrogate method destroys some structure and preserves other structure, and the test it gives is of the null that the preserved structure alone produces the statistic. Random shuffles test independence and are almost always rejected by autocorrelated records. Phase randomisation and the iterated amplitude-adjusted Fourier transform (IAAFT) preserve the power spectrum and the marginal distribution, testing a stationary linear Gaussian process observed through a monotone function; they are biased for strongly periodic or nonstationary series. Twin surrogates preserve the recurrence structure of a deterministic system and test independence between two systems while keeping each one's dynamics. Circular time shifts of one series against the other preserve both series' full dynamics and destroy only their alignment; seasonal shifts (shifts by whole years) preserve the alignment of seasonal cycles. Both have a resolution floor: with $n$ distinct admissible shifts the smallest attainable $p$-value is $1/(n+1)$, so a 30-year monthly record admits at most 29 nontrivial seasonal shifts and cannot reach $p < 0.033$ by seasonal shifts alone. Seasonal surrogates that resample anomalies around the seasonal cycle are an alternative with a finer floor but a stronger assumption.

#### Cited Findings

- Surrogate data testing for nonlinearity: phase-randomised and amplitude-adjusted surrogates as constrained realisations of a null {mem}. [Theiler et al. 1992, Physica D 58:77–94 [V]](https://doi.org/10.1016/0167-2789(92)90102-s)
- Iterated amplitude-adjusted Fourier transform (IAAFT) surrogates match spectrum and distribution by iteration {mem}; surrogate time series reviewed {mem}. [Schreiber and Schmitz 1996, Phys. Rev. Lett. 77:635–638 [V]](https://doi.org/10.1103/physrevlett.77.635); [Schreiber and Schmitz 2000, Physica D 142:346–382 [V]](https://doi.org/10.1016/s0167-2789(00)00043-9)
- Twin surrogates: realisations of the same deterministic system obtained by exchanging recurrent "twin" points, used to test synchronisation and coupling {mem}; applied to test phase synchronisation in coupled systems {mem}. [Thiel et al. 2006, Europhys. Lett. 75:535–541 [V]](https://doi.org/10.1209/epl/i2006-10147-0); [Romano et al. 2009, Chaos 19:015108 [V]](https://doi.org/10.1063/1.3072784)
- Surrogate data for hypothesis testing of physical systems are reviewed, with a guide to which surrogate tests which null {mem}. [Lancaster et al. 2018, Phys. Rep. 748:1–60 [V]](https://doi.org/10.1016/j.physrep.2018.06.001)
- Bivariate surrogate techniques: the necessity, strengths and caveats of testing interdependence with surrogates {mem}. [Andrzejak et al. 2003, Phys. Rev. E 68:066202 [V]](https://doi.org/10.1103/physreve.68.066202)
- Seasonal surrogates (preserving the seasonal cycle) as the appropriate null for CCM between seasonal series {mem}. [Deyle et al. 2016, Proc. Natl Acad. Sci. 113:13081–13086 [V]](https://doi.org/10.1073/pnas.1607747113); [Sugihara, Deyle and Ye 2017, Proc. Natl Acad. Sci. 114:E2272–E2274 [V]](https://doi.org/10.1073/pnas.1700998114)
- Hypothesis tests of directed dependence must account for autocorrelation in both series; corrected tests for linear Gaussian processes {abs}. [Cliff et al. 2021, Phys. Rev. Res. 3:013145 [V]](https://doi.org/10.1103/physrevresearch.3.013145)

#### Inferences

- With a record of $T$ samples and a period $P$, seasonal shifts by multiples of $P$ give $\lfloor T/P \rfloor - 1$ nontrivial alignments, and the smallest attainable $p$-value is $1/\lfloor T/P\rfloor$; for 30 years of monthly data $1/30 \approx 0.033$. A coupling cannot be confirmed at $\alpha = 0.01$ by seasonal shifts on such a record, whatever its strength (derived here).
- Circular shifts by arbitrary offsets give finer resolution but misalign the seasons. Whether that makes them anti-conservative depends on refitting: a statistic computed with a fixed predictor loses its seasonal skill under a shift and the null is anti-conservative, the failure documented for CCM in §4; a statistic refitted on each shifted record regains it, because a shifted periodic source still stands in a fixed phase relation to the target. The checks of `kinesis::substructure` found exactly this: a shared periodic forcing gave a held-out gain of 0.127 bits that refitted circular shifts did not call influence ($p = 0.37$), nor seasonal shifts ($p = 0.86$) (read this session in its README, §3.5). Neither null keeps a common driver that is not periodic; that must be named as a condition (derived here).
- Under circular shifts the wrap-around joins the record's end to its start; for trending or nonstationary series this creates a discontinuity in the surrogate that is absent from the original, biasing the null; the framework should detrend or declare the trend as part of the null (derived here).
- `klimax::psr` holds multivariate IAAFT and block time-reversed surrogates; tyche's `spectral` holds phase and red-noise surrogates. Twin surrogates and seasonal or circular shift nulls are nowhere in the infrastructure (searched this session). They belong in tyche beside the existing surrogates, and klimax's IAAFT should move there to be shared (derived here).
- Since each null tests a different hypothesis, a verdict of coupling should name the strongest null it survived: shuffle (independence), IAAFT (linear Gaussian), twin (independent deterministic dynamics), seasonal shift (shared season only). A coupling that survives IAAFT but not seasonal shifts is seasonal co-variation, and the verdict should say so (derived here).

#### Gaps

- Twin surrogates require choosing a recurrence threshold, and their validity for noisy short records is not established.
- No surrogate method preserves both nonstationarity and the dynamics of each system while destroying only coupling; time-varying null models are an open problem.
- Shift nulls for event records (point processes with marks) are under-developed; jittering events within windows is one proposal.

### 13. Guarantees for Coupling Detection Are Asymptotic and Conditional, and Multiple Testing Over a Search Must Be Controlled Across Its Stages

#### Takeaway

The guarantees available are of three kinds. Consistency: CSSR, KSG estimators, PC-type algorithms and oCSE converge to the truth as the record lengthens, under Markov, stationarity, faithfulness and mixing conditions; none bounds the error at a given length. Asymptotic distributions: the likelihood-ratio form of transfer entropy is asymptotically $\chi^2$ for finite Markov chains, and Granger statistics are asymptotically $F$ or $\chi^2$ for linear models; both are anti-conservative for short, autocorrelated records unless corrected. Impossibility: no conditional-independence test is uniformly valid with power against all alternatives (Shah and Peters 2020), and strong faithfulness fails often (Uhler et al. 2013). For a search that proposes many couplings, family-wise or false-discovery control must cover all of them; when hypotheses arrive over time (a search proposing as it goes), online rules (LOND, LORD, e-LOND) control the false discovery rate at each step, and the reusable holdout allows a validation part to be consulted adaptively. These tools exist in tyche and are composed in the needs domain; the kinesis framework needs them, not new ones.

#### Cited Findings

- False discovery rate controlled by the step-up procedure {mem}. [Benjamini and Hochberg 1995, J. R. Stat. Soc. B 57:289–300 [V]](https://doi.org/10.1111/j.2517-6161.1995.tb02031.x)
- Online rules control the false discovery rate and the false discovery exceedance when hypotheses are tested one at a time in an order not fixed in advance {mem}. [Javanmard and Montanari 2018, Ann. Stat. 46:526–554 [V]](https://doi.org/10.1214/17-aos1559)
- The reusable holdout preserves validity in adaptive data analysis {mem}. [Dwork et al. 2015, Science 349:636–638 [V]](https://doi.org/10.1126/science.aaa9375)
- The impossibility of uniformly valid CI tests (Shah and Peters 2020, §7), the asymptotic $\chi^2$ of the TE likelihood ratio (Barnett and Bossomaier 2012, §5), hierarchical family-wise tests over parents (Novelli et al. 2019, §9) and the consistency of CSSR and high-dimensional PC (Shalizi and Klinkner 2004, §9; Kalisch and Bühlmann 2007, §7) are cited where they first appear.

#### Inferences

- `kinesis::substructure` uses two parts (discovery with blocked folds, confirmation read once) and Holm's adjustment over the hypotheses confirmed together. A three-stage protocol would map onto tools the infrastructure already has: discovery by heuresis's search on the discovery part with a null run of the whole search; validation through tyche's Thresholdout; confirmation of each admitted coupling once, in order, by e-LOND on a part never seen by the search, each test sealed in archeion's journal. This is the protocol of ADR 0125 transposed from needs to couplings (derived here).
- Parts must be blocks of time with gaps (§9), not random subsets, and with seasonal records whole years; a record of 30 years split three ways leaves 10 years per part and a seasonal-shift floor of $1/10$ per part, so confirmation by seasonal shifts is impossible at conventional levels. The framework should either use a null with a finer floor on the confirmation part (a fitted seasonal model, declared) or report "undecidable" (derived here).
- A coupling verdict should be three-valued in the manner of kinesis's `transitions`. `kinesis::substructure` already returns *influence*, *not detected* and *undecidable* (fewer than $n_{\min}$ visits of a source block, or fewer than 19 shifts, which is exactly the floor $p \ge 1/20$); its *not detected* is not yet conditioned on power against a declared alternative strength, which `transitions` requires before it says *no signal* (derived here).

#### Gaps

- No finite-sample error bound exists for information estimates on dependent records of the lengths typical in ecology (tens to hundreds of points).
- Power calculations for coupling detection against a declared effect size have no standard form outside linear models.
- Splitting a short record three ways may leave too little for any stage; methods that share information across stages with guarantees (e-processes, data fission) are not yet adapted to time series.

### 14. Scaling Reconstruction Methods Is a Matter of Nearest-Neighbour Search and Incremental Estimation, Both Mature Outside the Field

#### Takeaway

Simplex, S-map, CCM, KSG estimators, recurrence analysis and twin surrogates all reduce to nearest-neighbour queries in an embedding; naive implementations are quadratic in the record length, and for CCM the cost multiplies by the number of library sizes and random libraries. Exact $k$-d trees serve the low dimensions of typical embeddings; approximate methods (randomised trees, hierarchical navigable small-world graphs, product quantisation on GPUs) serve large records and high dimensions with controlled recall. Streaming estimation (incremental counts for symbolic estimators, sliding windows for local measures) makes the held-out and prequential objectives cheap on finite alphabets. The infrastructure has no nearest-neighbour index of any kind.

#### Cited Findings

- Scalable nearest-neighbour algorithms for high-dimensional data (randomised $k$-d forests, priority search $k$-means trees), with automatic configuration {mem}. [Muja and Lowe 2014, IEEE Trans. Pattern Anal. Mach. Intell. 36:2227–2240 [V]](https://doi.org/10.1109/tpami.2014.2321376)
- Hierarchical navigable small-world graphs for approximate nearest neighbours {mem}. [Malkov and Yashunin 2020, IEEE Trans. Pattern Anal. Mach. Intell. 42:824–836 [V]](https://doi.org/10.1109/tpami.2018.2889473)
- Billion-scale similarity search on GPUs {mem}. [Johnson, Douze and Jégou 2021, IEEE Trans. Big Data 7:535–547 [V]](https://doi.org/10.1109/tbdata.2019.2921572)

#### Inferences

- An exact $k$-d tree with Theiler exclusion (neighbours within a window of the query time removed) is the single shared primitive for simplex, S-map, CCM, KSG, FNN, recurrence plots and twin surrogates; it is a general method that belongs in calx (or morphe, beside its other combinatorial structures) and would remove the quadratic loops now in `klimax::psr` (derived here).
- For the kinesis framework's symbolic families, the held-out objective needs only counts of (source symbol, target past, target future) on the training part and log-probabilities on the test part; this is linear in the record and in the number of candidates, so the search's cost is dominated by the number of candidates, not by estimation (derived here).

#### Gaps

- Approximate neighbours change estimator bias in ways not analysed for KSG or CCM.
- Incremental updates of S-map weights and of IAAFT surrogates for streaming records have no standard algorithms.

### 15. The Reference Software Is Mature but Mostly Non-Commercial or Copyleft, So It Can Supply Fixtures and Not Implementations

#### Takeaway

Every method in this Part has a reference implementation, and most are actively maintained. Their licences matter more than their quality here: the infrastructure is MIT-licensed and may place only licence-compatible libraries behind its interfaces (CLAUDE.md §7). The EDM family's Python and C++ implementations carry a University of California San Diego licence for educational, research and non-profit use, commercial use needing permission; the causal-discovery and information-transfer toolkits most used in Earth science and neuroscience (Tigramite, IDTxl, JIDT) are under the GNU GPL version 3. None of these can sit behind an MIT interface. They can be run outside the repository to generate reference values for checks, as the infrastructure already does with statsmodels, pyshtools and others, with each fixture's source and retrieval date recorded. The permissively licensed tools (causal-learn, lingam, dit, ripser, hnswlib, faiss, CMGDB, rEDM) can in principle be borrowed, but most are Python or R and the core is C++.

#### Cited Findings

| Software | What it holds | Language | Licence (read from the project's licence file this session) |
|---|---|---|---|
| pyEDM, cppEDM | simplex, S-map, CCM, multiview, embedding | Python, C++ | UCSD licence: educational, research and non-profit use; commercial use needs permission [V] |
| rEDM | the same in R (version 2.0.2) | R over C++ | BSD 2-clause plus a licence file [V] |
| Tigramite | PCMCI, PCMCI+, LPCMCI, Regime-PCMCI, CI tests incl. CMIknn | Python | GPL-3.0 [V] |
| IDTxl | multivariate TE network inference, PID, active information storage | Python | GPL-3.0 [V] |
| JIDT | TE, MI, active information storage; KSG, kernel, Gaussian, discrete estimators | Java | GPL-3 [V] |
| causal-learn | PC, FCI, GES, CD-NOD, LiNGAM family | Python | MIT [V] |
| lingam | LiNGAM, VARLiNGAM | Python | MIT [V] |
| dit | discrete information theory, many PID measures | Python | BSD 3-clause [V] |
| Associations.jl (formerly CausalityTools.jl) | TE, CCM, many estimators and surrogates | Julia | MIT [V] |
| CMGDB | Conley–Morse graphs on grids | Python over C++ | MIT [V] |
| ripser.py | persistent homology of point clouds | Python over C++ | MIT [V] |
| giotto-tda | topological data analysis pipelines | Python | AGPL [V] |
| pyunicorn | recurrence networks, recurrence analysis | Python | BSD-style [V] |
| hnswlib | approximate nearest neighbours by HNSW | C++ | Apache-2.0 [V] |
| faiss | similarity search on CPU and GPU | C++ | MIT [V] |

- JIDT and its estimators are described in [Lizier 2014, Front. Robot. AI 1:11 [V]](https://doi.org/10.3389/frobt.2014.00011) {mem}; IDTxl in [Wollstadt et al. 2019, J. Open Source Softw. 4:1081 [V]](https://doi.org/10.21105/joss.01081) {mem}; TISEAN in [Hegger, Kantz and Schreiber 1999, Chaos 9:413–435 [V]](https://doi.org/10.1063/1.166424) {mem}, its licence not read this session; DynamicalSystems.jl in [Datseris 2018, J. Open Source Softw. 3:598 [V]](https://doi.org/10.21105/joss.00598) {mem}, its licence not read this session.
- The CauseMe platform (causeme.net) offers benchmark problems with hidden ground truth and ranks submitted methods {txt, partial}. [Runge et al. 2019, Nat. Commun. 10:2553 [V]](https://doi.org/10.1038/s41467-019-10105-3)
- CHomP, the computational homology project's software, computes homology and Conley indices of cubical sets [M].

#### Inferences

- The infrastructure must write its own estimators (KSG and Frenzel–Pompe CMI, simplex and S-map, PCMCI's condition selection and MCI test, twin surrogates), which CLAUDE.md §7 permits where the method is how it is learnt or where control is needed (reproducible streams, declared precision); the GPL and UCSD tools then serve as the reference against which the checks are held, run in the data library's model environment and never imported (derived here).
- `kinesis::substructure`'s README lists a comparison with PCMCI and CCM on records with a known graph as not built; Tigramite and pyEDM are the natural references for it, with fixtures kept under `tests/fixtures/` (derived here).

#### Gaps

- No implementation in any language offers the combination the kinesis module attempts: a search over symbolisations with held-out scoring, a null run of the whole search and three-valued verdicts.
- Reference implementations disagree in defaults (embedding choice, exclusion windows, library sampling) that change results; few report them in their outputs.

### 16. Applications in Ecology and the Earth System Show What Records Can Support: Nonlinearity and Fluctuating Interactions Are Common, Identification Is Rare

#### Takeaway

The literature's strongest empirical findings are about the existence of state dependence, not about mechanisms. Long plankton and fish records show nonlinear, often chaotic dynamics; chaos is more common in natural populations than earlier surveys allowed; fisheries records show state dependence that limits prediction; interaction strengths estimated by S-maps fluctuate in time with the community's state, and fluctuation goes with diversity. Causal-discovery methods in climate science recover known teleconnections, compare models with observations by their causal "fingerprints", and propose drivers of Arctic change. Disputed applications (temperature and greenhouse gases in ice cores, cosmic rays and temperature, influenza and humidity) are where nulls and conditioning decided the outcome. A record of tens to a few hundred points per variable supports the existence of nonlinearity and of some coupling at a coarse level; it rarely supports a direct, signed, mechanistic coupling between named variables.

#### Cited Findings

- Chaos in a long-term experiment with a plankton community, eight years in a laboratory mesocosm {mem}. [Benincà et al. 2008, Nature 451:822–825 [V]](https://doi.org/10.1038/nature06512)
- Fluctuating interaction network and time-varying stability of a natural fish community (Maizuru Bay); a correction was later published {abs, §3}. [Ushio et al. 2018, Nature 554:360–363 [V]](https://doi.org/10.1038/nature25504); [correction 2022, Nature 605:E9 [V]](https://doi.org/10.1038/s41586-022-04810-1)
- EDM identified different responses of mosquito subpopulations to environmental variables {mem}. [Grziwotz et al. 2018, Sci. Rep. 8:16768 [V]](https://doi.org/10.1038/s41598-018-34972-w)
- The ecological applications of §3 belong here too: nonlinearity of North Pacific biological series (Hsieh et al. 2005), chaos in more than 30% of 172 population series (Rogers, Johnson and Munch 2022), limits to prediction in fisheries (Glaser et al. 2014), sardine recruitment and temperature (Deyle et al. 2013), Fraser River sockeye forecasts (Ye et al. 2015, PNAS), algal blooms and menhaden (McGowan et al. 2017; Deyle et al. 2018), interaction networks and structural stability from S-maps (Chang et al. 2021; Cenci and Saavedra 2019), and dynamic correlation across crab populations (Rogers and Munch 2020).
- A nonparametric spectral Granger causality approach to causality and persistence in ecological systems {mem}. [Detto et al. 2012, Am. Nat. 179:524–535 [V]](https://doi.org/10.1086/664628)
- Causal discovery for climate research with graphical models {mem}; causal effect networks for Arctic drivers of midlatitude winter circulation {mem}. [Ebert-Uphoff and Deng 2012, J. Clim. 25:5648–5665 [V]](https://doi.org/10.1175/jcli-d-11-00387.1); [Kretschmer et al. 2016, J. Clim. 29:4069–4081 [V]](https://doi.org/10.1175/jcli-d-15-0654.1)
- Causal networks for climate model evaluation, "causal fingerprints" compared between models and reanalysis {abs}. [Nowack et al. 2020, Nat. Commun. 11:1415 [V]](https://doi.org/10.1038/s41467-020-15195-y)
- Causal links between Arctic sea ice and its potential drivers by the rate of information transfer (Liang–Kleeman) {mem}. [Docquier et al. 2022, Geophys. Res. Lett. 49:e2021GL095892 [V]](https://doi.org/10.1029/2021gl095892)
- Causal networks of biosphere–atmosphere interactions from eddy-covariance and NDVI records, addressing periodicity and heteroscedasticity {abs}. [Krich et al. 2020, Biogeosciences 17:1033–1061 [V]](https://doi.org/10.5194/bg-17-1033-2020)

#### Inferences

- The applications divide by what they claim. Claims of nonlinearity, state dependence and forecast skill are well supported by held-out forecasts; claims of named, signed, direct coupling depend on assumptions the records cannot test. The kinesis framework's verdict "σ_A at t helps predict σ_B at t + ℓ beyond the target's past and the condition" is pitched at the supportable level, which is its strength (derived here).
- Pooling across sites (dewdrop regression, multispatial CCM, Rogers and Munch's hidden similarities) is how short ecological records gain power, and it is a declared hypothesis of exchangeability between sites (§1); the kinesis module does not pool, and a pooled form needs the declaration (derived here).

#### Gaps

- Few applications report held-out confirmation on data not used for discovery; most report in-sample significance against one null.
- Mixed-frequency, irregular and event records (phenology, fires, outbreaks) beside continuous climate series are rarely analysed together.

### 17. Corrections to the Idea Record

#### Takeaway

All sixteen references of the idea record, cited there from memory, are correct as cited (author, year, venue, subject); each is now verified with its DOI in §§1–9. The corrections concern omissions and four mathematical statements. The record's own later note already states that transfer entropy is monotone under coarsening the source and not the target; the corrections below go further on the direction of pruning and on what the held-out objective allows.

#### Cited Findings

- **References.** All sixteen are correct as cited, each [V] in §§1–9: Takens 1981; Sauer, Yorke and Casdagli 1991; Deyle and Sugihara 2011; Sugihara and May 1990; Sugihara et al. 2012; Ye et al. 2015; Ye and Sugihara 2016; Ushio et al. 2018 (corrected 2022, Nature 605:E9); Benincà et al. 2008; Hsieh, Anderson and Sugihara 2008; Kennel et al. 1992; Cao 1997; Runge et al. 2019; Stark 1999; Sauer 1994; Suzuki et al. 2010.
- **Inexact or incomplete.** (i) Stark 1999 covers deterministic forcing; stochastic forcing needs Stark et al. 2003 (J. Nonlinear Sci. 13:519–577), where the embedding depends on the noise realisation, which the record omits (§1). (ii) False nearest neighbours and Cao's method are heuristics for choosing a dimension, not tests with a level; `klimax::psr::select_dim_cao_fnn` uses fixed thresholds (0.1, 0.05) (§1). (iii) Sauer, Yorke and Casdagli's theorem needs $m > 2\,\overline{\dim}_B$ (upper box-counting dimension) and conditions on periodic orbits of low period, both stated loosely in the record (§1). (iv) Multiview embedding's averaging of the top $\sqrt{N}$ views is stated from memory here too {mem} (§3).

#### Inferences

- **The bound $N_k \le T/n_{\min}$** is correct for the cells of one partition (derived here). It does not bound the number of hypotheses a search can distinguish, because a search ranges over many partitions: for a family of cells (sets of states) of VC dimension $d$, the number of distinct subsets of the $T$ points that it cuts out is at most $\sum_{i \le d}\binom{T}{i} \le (eT/d)^d$ (Sauer–Shelah, eq. M), which is the relevant count for selection. `kinesis::substructure` applies the bound per hypothesis, as a feasibility check, which is the correct use (derived here).
- **The data-processing inequality and pruning.** $I(f(X); g(Y)) \le I(X;Y)$ holds, so dependence found at a coarse pair persists under refinement, as the record says. But this licenses no pruning from the coarse end: dependence absent at a coarse pair may be present at a refinement. Example: $X$ uniform on $\{0,1,2,3\}$, $Y = X \bmod 2$, $f(X) = \lfloor X/2 \rfloor$; then $I(f(X); Y) = 0$ and $I(X; Y) = 1$ bit (derived here). The valid bound runs the other way: a node bounds all its coarsenings from above, so a branch and bound must start fine and prune coarsenings, as the agglomerative bottleneck does (§9). Among coarsenings, the two-block indicator partitions $\{S, S^c\}$ are complete at the population level: $I(X;Y) > 0$ if and only if some indicator of $X$ and some indicator of $Y$ are dependent (derived here); a screen should therefore start at two-block partitions, not at the one-block partition, which carries no information.
- **Conditional measures.** For any coarsening $f$ of the source, $I(f(X); Y \mid Z) \le I(X; Y \mid Z)$ (chain rule, derived here; Proposition 1 of `kinesis::substructure`). Coarsening the target can increase it: with $X_t = Y_t$ and full $Y_t$ in the conditioning set, transfer entropy is zero; conditioning only on a coarsening $g(Y_t)$ leaves part of $X_t$ unknown, and the transfer becomes positive whenever $g(Y_{t+1})$ depends on what $g$ forgets of $Y_t$ (derived here; Proposition 2 of the module gives an explicit example). The record's caveat that conditional measures are "not monotone" is therefore half right, as its later note says.
- **The held-out objective is monotone in neither argument.** The plug-in transfer entropy always prefers the finest source partition (Proposition 1), so it cannot choose a coarsening; the held-out gain can, because it pays for fine alphabets on the test part, and for the same reason it carries no monotonicity at all. The lattice gives a path (agglomerative, ordered by plug-in loss) along which the held-out gain is scored level by level; it gives no bound on the held-out gain (derived here).
- **Jacobians.** The record's $J' = Dh\,J\,Dh^{-1}$ holds only at fixed points (and, for products along a periodic orbit, at its points). For a map $F$ and a chart change $h$, $DF'(h(x)) = Dh(F(x))\,DF(x)\,Dh(x)^{-1}$: the two factors are evaluated at different points, so local eigenvalues away from fixed points are not invariant. For a flow $\dot x = f(x)$ the transformed Jacobian is $Dh\,Df\,Dh^{-1} + D^2h[f]\,Dh^{-1}$, with an extra term wherever $f \ne 0$. What is invariant: the Lyapunov spectrum (under bounded $Dh$ and $Dh^{-1}$); eigenvalues at fixed points and Floquet multipliers; and, under coordinate-wise strictly increasing transformations of the observed variables ($Dh$ diagonal and positive), the signs and supports of off-diagonal entries, not their magnitudes (derived here; used in §3).
- **Counts of hypotheses.** $2^{\sum_{i\ne j} N_i N_j}$, with $\sum_{i \ne j} N_i N_j = (\sum_i N_i)^2 - \sum_i N_i^2$, is correct for subsets of directed pairs of substructures at one lag with fixed partitions. It omits: a factor for $L$ lags (the exponent multiplied by $L$); self-couplings ($+\sum N_i^2$ in the exponent, if a substructure may drive its own system's other substructures); and the choice of partitions (Bell numbers per system). The higher-order count $2^{\prod_k (N_k+1)}$ omits the target: subsets of (joint source configuration, target substructure) pairs number about $2^{\prod_k (N_k+1)\cdot\sum_j N_j}$ (derived here). The bound $\min(2^{n^2}, T)$ on sign-pattern regions of a Jacobian field should be $\min(3^{n^2}, T)$ if zero entries are distinguished (derived here).
- **Seasonal nulls.** The record names seasonal surrogates as missing. Seasonal shifts on a record of $Y$ seasons have a floor $p \ge 1/Y$ (§12), so a 30-year record cannot confirm at $\alpha < 0.033$ by seasonal shifts alone; the module's rule of at least 19 shifts makes this explicit.

#### Gaps

- Whether the held-out gain admits any useful bound over the lattice (for instance in expectation under a Dirichlet prior) is open.

### 18. Insufficiency in the Infrastructure

#### Takeaway

Reconstruction is written twice, and coupling twice in different spirits (klimax's CCM, `kinesis::substructure`). `klimax::psr` and `ploke::topalg` each hold a delay embedding, `klimax` also holds AMI, Cao–FNN, RQA, Rosenstein's exponent, CCM, multivariate IAAFT and block surrogates on its own FFT and random numbers; `ploke::topologize` builds a small Ulam partition and a Conley–Morse decomposition on embedded records; `kinesis::substructure` (built during this survey) searches symbolisations for held-out transfer of information with a two-part protocol. The missing pieces are general estimators (continuous CMI, nearest neighbours), the EDM family, causal discovery on records, and the nulls that keep each system's dynamics. Reconstruction should be owned by kinesis, whose subject is what a record identifies of a system; klimax and ploke should call it. That is a move of code between foundations and needs the author's agreement (CLAUDE.md §6.5).

#### Cited Findings

- Read this session: `foundations/klimax/psr/include/klimax/psr.hpp`; `foundations/ploke/topalg/include/ploke/topalg/topological_algebra.hpp`; `foundations/ploke/topologize/include/ploke/topologize/topologize.hpp`; `foundations/kinesis/substructure/README.md` and `api/cpp/science/substructure.hpp` (present); the READMEs of kinesis's `induction`, `analysis`, `transitions` and `coupling`; tyche's `probability/information.hpp`, `time_series/var.hpp` and `time_series/spectral.hpp`. No estimator of continuous mutual information, nearest-neighbour index, S-map, PCMCI or twin surrogate was found in any foundation.

#### Inferences

| What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|
| `klimax/psr/include/klimax/psr.hpp`: `takens_embed`, `multivariate_takens_embed`, `select_lag_ami`, `select_dim_cao_fnn`; `ploke/topalg/.../topological_algebra.hpp`: `takens_embed` | one embedding for the infrastructure; dimension and lag chosen by held-out simplex skill; non-uniform embedding; Theiler exclusion as a parameter | first | kinesis (a reconstruction module), called by klimax and ploke |
| none | an exact $k$-d tree with exclusion windows; approximate neighbours later | first | calx or morphe |
| `tyche/probability/information.hpp`: entropy, relative entropy, coarsening | KSG mutual information, Frenzel–Pompe CMI, ordinal estimators, local permutation CI test | first | tyche |
| `klimax::psr::compute_ccm_pair`, `compute_ccm_matrix` (fixed $E=3$, $\tau=1$, fixed thresholds, no lag scan, no null) | CCM with per-target embedding, lag profile, surrogate nulls, three-valued verdict; partial cross mapping | second | kinesis |
| none | simplex and S-map (regularised), Jacobian fields with their chart and invariance class, multiview, dewdrop pooling | first | kinesis `induction` |
| `peira` d-separation, adjustment sets; `tyche/time_series/var.hpp` (no Granger test) | Granger test on a VAR; PCMCI condition selection and MCI; PCMCI+ and LPCMCI later | second | peira, with CI tests in tyche |
| `klimax` multivariate IAAFT, block time-reversed; `tyche/time_series/spectral.hpp` phase and red-noise surrogates; `kinesis::substructure` circular and seasonal shifts inside its confirmation | twin surrogates; shift nulls as a shared function; IAAFT moved to tyche | second | tyche |
| `ploke::topologize::build_ulam_partition` (at most 16 cells per axis); `kinesis` `analysis` transfer operator on declared systems | Ulam and Markov-state models on records with held-out (VAMP-type) scores; generating partitions estimated | third | kinesis |
| `ploke::topalg::conley_morse_decomposition` | outer approximations with a declared error, so decompositions from data say what is rigorous | third | ploke |
| `kinesis::substructure` (four families, agglomerative path, held-out gain, circular and seasonal nulls, Holm, three verdicts) | joint sources (synergy), conditions found by search, continuous-state estimator, null run of the whole search, power-conditioned *not detected*, pooling across sites, topological and event families | second | kinesis |
| none | event-series metrics (Victor–Purpura, van Rossum), ISI embedding, Hawkes processes and point-process Granger tests | third | kinesis (events) and tyche (Hawkes) |
| `tyche` online FDR, Thresholdout; `heuresis` ask–tell; `archeion` sealed journal; the needs domain's three-part protocol | a validation stage for coupling searches reusing the needs protocol | second | the API's composition |

- `klimax` writes its own FFT, linear solver and random numbers instead of calx's, against the principle of reuse (CLAUDE.md §2.1) (read this session).

#### Gaps

- No benchmark records with known coupling are held in any `tests/fixtures/` of the infrastructure.

### 19. Test Cases and Small Records

#### Takeaway

A coupling method should be held to systems whose coupling is known, at record lengths typical of nature, before any natural record.

#### Cited Findings

- **Small open records** (each to be fetched by the data library with its licence and recorded): Veilleux's *Didinium*–*Paramecium* series [Veilleux 1979, J. Anim. Ecol. 48:787 ff. [V]](https://doi.org/10.2307/4195); Nicholson's blowflies [Nicholson 1954 [M]], analysed by [Gurney, Blythe and Nisbet 1980, Nature 287:17–21 [V]](https://doi.org/10.1038/287017a0); the lynx and hare fur returns [Elton and Nicholson 1942, J. Anim. Ecol. 11:215 ff. [V]](https://doi.org/10.2307/1358); *Tribolium* chaos [Costantino et al. 1997, Science 275:389–391 [V]](https://doi.org/10.1126/science.275.5298.389); rotifer–algae chemostats [Fussmann et al. 2000, Science 290:1358–1360 [V]](https://doi.org/10.1126/science.290.5495.1358) and [Becks et al. 2005, Nature 435:1226–1229 [V]](https://doi.org/10.1038/nature03627); a 10-year plankton predator–prey experiment [Blasius et al. 2020, Nature 577:226–230 [V]](https://doi.org/10.1038/s41586-019-1857-0); the Baltic mesocosm (Benincà et al. 2008); the Maizuru fish community (Ushio et al. 2018); the Vostok temperature and CO₂ record (van Nes et al. 2015; Ye et al. 2015); FLUXNET towers (Krich et al. 2020); ENSO indices with regional rainfall.

#### Inferences

- **Systems with known coupling** (derived here, from the cited sources): two coupled logistic maps with unidirectional or bidirectional coupling and a strength that passes through generalised synchrony (Sugihara et al. 2012; Ye et al. 2015); a chain of three or four logistic maps for indirect links and cross-map lags (Ye et al. 2015); Lorenz driving Lorenz or Rössler through one variable (Pecora and Carroll 1990), with exact conditional exponents already in `kinesis::coupling`'s checks; two independent oscillators sharing a seasonal forcing, the negative control (Cobey and Baskerville 2016; `kinesis::substructure`'s §3.5); a common driver of two children; XOR synergy (§6); Lorenz-96 rings of varying size [M]; linear VAR processes with known graphs, contemporaneous links, latent confounders, aggregation and subsampling (Runge et al. 2019, Nat. Commun.); the CauseMe problems with hidden truth.
- **Process models from Parts 1–5** give couplings known by construction at the scales of nature: a forest gap model driven by a weather generator, a nutrient–phytoplankton–zooplankton model forced by mixing, a soil carbon model driven by temperature and moisture. Records from them, subsampled to annual or monthly steps and observed with error, are the fairest test of what a natural record of that length can identify.

#### Gaps

- Natural records with independently known coupling are almost non-existent; experiments (chemostats, mesocosms) are the closest, and they are short.

### 20. Insufficiency in the Field

#### Takeaway

The field can say whether a record shows nonlinearity and coarse, predictive coupling; it cannot yet say, with finite-sample guarantees, which direct, signed couplings a short natural record identifies.

#### Cited Findings

- The findings are those of §§1–16, cited there.

#### Inferences

- **No finite-sample theory.** Convergence of cross mapping, KSG bias under dependence, the power of PCMCI-type tests and the selection inflation of searches over symbolisations have no finite-sample guarantees at the lengths of ecological records (§§4, 5, 10, 13).
- **Stochastic forcing undermines the chart.** Embedding under stochastic forcing depends on the realisation (Stark et al. 2003), yet pooled and multispatial methods assume one attractor across sites (§1, §16).
- **Nulls test narrow hypotheses.** No surrogate keeps nonstationarity and each system's dynamics while destroying only coupling; seasonal nulls have a floor fixed by the number of seasons (§12).
- **Pairwise methods dominate.** Synergistic couplings are invisible to them, and PID has no agreed measure (§6).
- **Held-out control is rare.** Information-bottleneck, causal-state and causal-discovery methods choose structures in-sample; the Markov-state-model community's adoption of cross-validated variational scores (McGibbon and Pande 2015) has not reached coupling detection (§§8, 9).
- **Chart-relativity is ignored in interpretation.** S-map Jacobian entries in delay coordinates are routinely read as interaction strengths, though only fixed-point eigenvalues, Lyapunov spectra and, for monotone coordinate changes, signs are invariant (§3, §17).
- **Mixed records.** Event, irregular and mixed-frequency records beside continuous series lack unified methods (§§2, 7).
- **Benchmarks are synthetic.** CauseMe and model systems are the standard; natural benchmarks with known coupling are few and short (§19).

#### Gaps

- Each item above is a gap of the field; the infrastructure's own gaps are in §18.
