---
status: seed
---

# Nature from Reconstructed Trajectories: Reconstruction, Coupling Among Substructures, and Process Models That Check Each Other

*Status: seed (2026-12-04). Written for the author and for the sessions working on the dynamics of nature (forests, animals, geography, chemistry, the atmosphere, climate). It records a discussion of 2026-12-04 in which the author proposed that nature be modelled from reconstructed trajectories, and Claude replied with qualifications, a reduction of the combinatorics of coupling, and feedback on the libraries as they stand. Nothing here is built. Every citation is from memory and unverified [M]: check each one before relying on it.*

*Later the same day: the search for coupling among substructures (§3) was built, at the author's word, as kinesis's module `substructure` searched by any of heuresis's algorithms at the API ([ADR 0212](../decisions/0212-substructures-and-influence.md)). The rest stays a seed.*

*Corrections, from Part 6 of the survey `research/literature/research_notes/Models of the dynamics of nature/` (which checked all sixteen references and found them correct):*

- *§2: $J' = Dh\,J\,Dh^{-1}$ holds at fixed points only. Elsewhere the two factors of $Dh$ are taken at different points of the orbit, and for flows a term $D^2h[f]$ is added. Stark, Broomhead, Davies and Huke (2003, J. Nonlinear Sci. 13, 519–577) belongs beside Takens: under stochastic forcing the chart depends on the noise's realisation, so pooling sites assumes their dynamics interchangeable. False nearest neighbours and Cao's method are heuristics, not tests.*
- *§3, the counts: they leave out the lags, self-couplings, the choice of partition and, in the higher-order count, the target.*
- *§3, reduction 2: $N_k \le T/n_{\min}$ bounds one partition. Over a search of many partitions the right count is of Sauer–Shelah's kind; the module answers it by reading the verdict only from a part no search read.*
- *§3, reduction 3 is wrong as written. Dependence found at a coarse pair does hold at every refinement, but dependence absent at a coarse pair may be present at a finer one, so a branch and bound that refines only where coarse dependence was found prunes wrongly. Pruning runs from fine to coarse: absence at a fine pair implies absence at every coarsening. For transfer entropy the inequality holds for the source (it never rises as the source is coarsened, Proposition 1 of the module's README) and fails for the target (Proposition 2). A held-out gain is monotone in neither.*

## 1. The Author's Request and Insight

The request, as the author wrote it:

> "Can you survey, and implement ecosystem model? I think we need devise or reuse some models for our ecosystem from empirical data. As the data may be very large? … We hope we can model nature (like forest, planet, animals, geography, chemistry, atompshere, climate) etcs dynamics. We of course want integratively consider them. But I think stage 1 should seperately consider them and in foundation / domains build them. Then survey and consider some integrative analysis, or system integration methods. We then will utilize such insights to how urban design and policy tackle nature resources, climate change. How nature involve city people design, how to protect nature ecosystem etc."

The insight:

> "the system is a reconstruction problem. I think a natural way definitively be from descrite events trhough some method (like phase space reconstruction) and may be embeded event in some space like smooth manifold (e.g., R^m) if convinents for our analysis, in fact this is how Neural Newtork usually do. After reconstruct trajectory, in fact for policy proposal, analysis, planning, it sometime's enough, because really reconstruct the original system some how not easy. I think we can mainlly focusing on the reconstructed PSR trajectory. And need devise some algorithms to detect substructural coupling, this is a combinatorial problem. Right? A reconstruct K system's dynamics topology, if k-th system dynamics has O(N_K) possible substructure (theoretically, N_k very large), the coupling investigation will be combinatorial space of N_1, N_2, .. right?"

Since other sessions are already building models of nature, the author asked for feedback and ideas only, recorded here so those sessions can read them.

## 2. Reconstruction as the Primary Object, with Three Qualifications

### 2.1 Precedent

The idea has strong precedent, and it comes from ecology. Empirical dynamic modelling (EDM) grew out of fisheries and plankton records:

- forecasting by delay embedding to tell chaos from noise (Sugihara and May 1990);
- embeddings that mix variables and lags (Deyle and Sugihara 2011);
- convergent cross mapping, CCM (Sugihara et al. 2012);
- many embeddings averaged (Ye and Sugihara 2016);
- interaction networks that change along the attractor (Ushio et al. 2018).

The route from discrete events to $\mathbb{R}^m$ has theorems in special cases. A system can be reconstructed from the intervals between spikes (Sauer 1994). Sequences of marked events can be given distances and then embedded (Suzuki, Hirata and Aihara 2010).

### 2.2 The Embedding Is a Chart

A reconstruction is determined only up to a diffeomorphism $h$. Only invariants of that class are claims about the system: its topology, its dimension, its Lyapunov spectrum, its recurrence structure, the conjugacy class of its map.

At corresponding points the Jacobians are similar, $J' = Dh\,J\,Dh^{-1}$. Their eigenvalues are invariant; their entries are not. A statement "$i$ acts on $j$ with strength $a$" therefore means something only when the coordinates are the observed variables themselves, not delay coordinates.

Distances in $\mathbb{R}^m$ depend on the chart as well. This is the setting of [ADR 0211](../decisions/0211-scrutiny-of-laws.md)'s evaluation in declared spaces: report invariants and what a space licenses, not distances.

*Remark.* A neural network's embedding is a chart with no guarantee of injectivity. Takens' theorem and its extension by Sauer, Yorke and Casdagli (1991) give generic injectivity when $m$ exceeds twice the attractor's box-counting dimension. False nearest neighbours (Kennel, Brown and Abarbanel 1992) and Cao's method (1997) test it on a record. A network's embedding can be a backend, held to the same tests.

### 2.3 What a Reconstruction Says About Policy

A reconstruction answers the counterfactual "if the system is left alone": forecasts, early warning, regimes, couplings. An intervention changes the vector field.

The record identifies a lever's effect only where:

- the lever is an observed driver whose history is in the embedding (embeddings of forced systems, Stark 1999), and
- the effect is read within the range the lever varied in the record.

"For policy it is sometimes enough" can then be stated exactly:

- **Enough** for monitoring, triage and levers the record has varied.
- **Not enough** for new levers or for magnitudes beyond the record. There a reconstruction should refuse, as kinesis's `induction` withholds a learned law outside its support.

### 2.4 The Records Break the Hypotheses

Ecological and urban records violate Takens' assumptions. They are:

- short (20 to 60 points);
- stochastic;
- non-stationary;
- seasonal;
- irregularly sampled.

The theorem is for deterministic systems. In practice the test is out-of-sample skill as a function of the embedding (its dimension, delay, and the S-map's nonlinearity θ), not the theorem.

"Large data" in this field is usually many short series in space rather than one long one. Pooling replicate sites into one embedding answers it (dewdrop regression, Hsieh et al. 2008). Cities have the same shape: many places, few years.

## 3. The Combinatorics of Coupling

### 3.1 The Count

Let subsystem $k = 1, \dots, K$ have a family $S_k$ of substructures, $|S_k| = N_k$. The substructures may be cells of a partition of its attractor, modes, variables or invariant sets.

- **Pairwise directed couplings.** The hypotheses are the subsets of $\bigsqcup_{i \ne j} S_i \times S_j$, so there are $2^{\sum_{i \ne j} N_i N_j}$ of them.
- **Higher-order couplings.** If a joint configuration of several subsystems may drive a target, the hypotheses are subsets of $\prod_k (S_k \sqcup \{\cdot\})$, up to $2^{\prod_k (N_k + 1)}$: doubly exponential.

So the author's count is right, and for higher-order coupling it is worse.

### 3.2 Four Reductions

1. **Test generators, not graphs.** A coupling graph is determined by its edges, and each edge is a test: $\sum_{i \ne j} N_i N_j$ tests, polynomial.
   - The combinatorics enter only through the conditioning sets that exclude common drivers and indirect paths.
   - Sparsity bounds those sets: the PC algorithm, and PCMCI for time series (Runge et al. 2019), condition on sets no larger than the graph's degree.
2. **The record bounds $N_k$.** A substructure is identifiable only if the trajectory visits it often enough to estimate what it does.
   - The cells of a partition divide the $T$ points of the record. If each cell needs at least $n_{\min}$ visits, at most $T/n_{\min}$ cells qualify, so $N_k \le T/n_{\min}$.
   - The "theoretically very large" $N_k$ shrinks to what the record separates, and grows only as $T$ grows.
3. **Search coarse to fine on the lattice of partitions.** Partitions of an attractor, ordered by refinement, form a lattice.
   - Unconditional dependence is monotone under coarse-graining: for any coarsenings $f$ and $g$, $I(f(X); g(Y)) \le I(X; Y)$ (the data-processing inequality).
   - So dependence found at a coarse pair holds at every refinement of it. The search can descend from the coarsest partitions and refine only where dependence was found: a branch and bound.

   *Caveat.* Conditional measures (transfer entropy, cross-map skill) are not monotone, and dependence absent at a coarse level may be present at a fine one, cancelled by the coarsening. The lattice prunes the screen, not the confirmation.
4. **Estimate a field, then segment it.** Fit the local Jacobian $J(x)$ along the attractor by S-maps, as Ushio et al. (2018) did for a fish community.
   - The coupling of $j$ to $i$ at state $x$ is $J_{ij}(x)$.
   - The substructures are then the regions of the attractor where the support pattern (or sign pattern) of $J$ is constant. The data induce them; nothing enumerates them in advance.
   - There are at most $\min(2^{n^2}, T)$ such regions.

   The combinatorial search becomes estimation and segmentation. By §2.2 this holds only in coordinates that are observed variables.

### 3.3 Multiple Testing and a Precedent

$\sum N_i N_j$ tests need control of the false discovery rate. tyche holds Benjamini–Hochberg and online rules such as e-LOND (its decision 0027).

Multiview embedding (Ye and Sugihara 2016) already faces the combinatorics of choosing coordinates: $\binom{nL}{E}$ views from $n$ variables at $L$ lags in dimension $E$. It ranks them by in-sample skill and averages the best $\sqrt{\cdot}$ of them: a precedent, and a warning about overfitting.

## 4. What the Present Code Lacks

### 4.1 `klimax::psr`

Read from [its header](../../foundations/klimax/psr/include/klimax/psr.hpp) on 2026-12-04 ([ADR 0198](../decisions/0198-multivariate-psr-and-evolutionary-marker-discovery.md)):

- **No null for convergence.** `compute_ccm_pair` declares a coupling convergent by fixed thresholds (skill above 0.25, a rise above 0.05), not against a null. The module's IAAFT surrogates are not wired to it.
- **No seasonal surrogates.** Shared seasonal forcing is the main source of false bidirectional "causation" in ecology and climate.
- **No test of the cross-map lag** (Ye et al. 2015), which tells synchrony from causation.
- **One embedding for all pairs.** `compute_ccm_matrix` takes one dimension and delay for every pair, by default 3 and 1.
- **Pairs only, unconditioned.** A common driver appears as an edge.
- **A full distance matrix**, $O(n^2)$, fine for short records and not for large ones.
- **Missing methods:** S-maps, Jacobian fields, multivariate embeddings for coupling, pooling across replicates.
- **Duplication.** It writes its own FFT, linear solver and random numbers instead of calx's, against the rule of reuse before writing (CLAUDE.md §2.1).

### 4.2 Reconstruction Has No Single Owner

Delay embedding exists in `klimax::psr` and in `ploke::topologize`. kinesis's subject is "what a record identifies". One library should own reconstruction and the others reuse it; moving it needs the author's agreement (CLAUDE.md §6.5).

### 4.3 Process Models

- **Ecology** holds structured populations, forests as inventories and InVEST's services. Its communities, distributions, behaviour and fisheries are planned.
  - There is no vegetation dynamics (gap models).
  - There is no biogeochemistry (soil carbon).
  - There is no animal movement.
- **Climate** holds the energy balance and the overturning, and the modules of [ADR 0195](../decisions/0195-climate-geometry-chemistry-memory-renormalization-and-predictability.md), [ADR 0197](../decisions/0197-snowball-cycle-holonomy-tipping-cascades-rtipping-attribution-and-adaptation.md) and [ADR 0201](../decisions/0201-five-class-hydroclimatic-criticality-engine.md).

### 4.4 No Common Shape for an Open System

Nothing yet gives every model one shape as an open system: state, inputs, outputs, parameters, a step. If the models of stage 1 are written against one interface, stage 2 can couple them without rewriting any.

Candidates:

- kinesis's `coupling`;
- physis's open systems composed at relations (its decision 0018);
- the Basic Model Interface of CSDMS, the convention of the Earth-surface modelling community.

## 5. Reconstruction and Process Models Checking Each Other

The two pillars can test each other.

- **Models test detectors.** Process models whose couplings are built in are the test cases for coupling detection. A detector earns trust when it recovers what was built in, and when it refuses where the record is too short to tell.
- **Records test models.** Reconstruct a model's output and the real record by the same procedure, then compare their invariants under §2.2's diffeomorphisms: dimension, Lyapunov spectrum, recurrence statistics, the coupling graph.

The second judges a model without asking it to match the record point by point, which no model of an ecosystem can. Small records with known structure would serve as a first bench:

- the lynx and the hare of the Hudson's Bay Company;
- the plankton mesocosm of Benincà et al. (2008);
- Nicholson's blowflies;
- coupled Lorenz and logistic systems with declared couplings.

## 6. Questions for the Author

1. Which library should own reconstruction (§4.2): kinesis, `klimax::psr`, or another, with the others reusing it?
2. Should the models of nature written in stage 1 share one interface as open systems (§4.4), and which?
3. Should reconstruction report as kinesis's detectors of critical transitions do: what it sees and is blind to, its null, its operating point, and a three-valued verdict (coupled, not coupled, undecidable)? With refusal outside the record's support (§2.3)?
4. Should the event route also be compared: syntaxis's foams read events as productions ([ADR 0168](../decisions/0168-the-grammar-of-event-spacetime.md)), beside embeddings of event sequences by distances between marked point processes?
5. Should this be promoted into a survey and a decision once the other sessions' models stand?

## 7. References (all [M], from memory)

- Benincà, E. et al. (2008). Chaos in a long-term experiment with a plankton community. *Nature* 451, 822–825.
- Cao, L. (1997). Practical method for determining the minimum embedding dimension of a scalar time series. *Physica D* 110, 43–50.
- Deyle, E. R. and Sugihara, G. (2011). Generalized theorems for nonlinear state space reconstruction. *PLoS ONE* 6, e18295.
- Hsieh, C.-h. et al. (2008). Extending nonlinear analysis to short ecological time series. *American Naturalist* 171, 71–80.
- Kennel, M. B., Brown, R. and Abarbanel, H. D. I. (1992). Determining embedding dimension for phase-space reconstruction using a geometrical construction. *Physical Review A* 45, 3403–3411.
- Runge, J. et al. (2019). Detecting and quantifying causal associations in large nonlinear time series datasets. *Science Advances* 5, eaau4996.
- Sauer, T. (1994). Reconstruction of dynamical systems from interspike intervals. *Physical Review Letters* 72, 3811–3814.
- Sauer, T., Yorke, J. A. and Casdagli, M. (1991). Embedology. *Journal of Statistical Physics* 65, 579–616.
- Stark, J. (1999). Delay embeddings for forced systems. I. Deterministic forcing. *Journal of Nonlinear Science* 9, 255–332.
- Sugihara, G. and May, R. M. (1990). Nonlinear forecasting as a way of distinguishing chaos from measurement error in time series. *Nature* 344, 734–741.
- Sugihara, G. et al. (2012). Detecting causality in complex ecosystems. *Science* 338, 496–500.
- Suzuki, S., Hirata, Y. and Aihara, K. (2010). Definition of distance for marked point process data and its application to recurrence plot-based analysis of exchange tick data of foreign currencies. *International Journal of Bifurcation and Chaos* 20, 3699–3708.
- Takens, F. (1981). Detecting strange attractors in turbulence. *Lecture Notes in Mathematics* 898, 366–381.
- Ushio, M. et al. (2018). Fluctuating interaction network and time-varying stability of a natural fish community. *Nature* 554, 360–363.
- Ye, H. et al. (2015). Distinguishing time-delayed causal interactions using convergent cross mapping. *Scientific Reports* 5, 14750.
- Ye, H. and Sugihara, G. (2016). Information leverage in interconnected ecosystems: overcoming the curse of dimensionality. *Science* 353, 922–925.
