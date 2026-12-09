# living: Mycelium, *Physarum*, Microcosms, Gene Circuits, Biofilms and Neural Cultures

*Status: draft (2026-12-10; ADR 0076, ADR 0218 proposed): thirteen simulators are written, nine of Class VIII of the monograph (§7, 302 checks) and four of Class IX (§8, 60 checks). Neural cultures and organoids are not, since the neuroscience domain is not declared.* Modes: reservoir, programmed, analogue, learning. **Depth:** the deepest family for populations and cells. These are live systems that have been seen to cross a Hopf bifurcation, show chaos and give early warnings before collapse. They grow themselves and biodegrade. They are slow, and they vary from one culture to the next.

## 1. Placement

Each substrate is this domain's as a device; the science of its organism belongs to its own domain (ADR 0076 §2.5).

- **Neural cultures and organoids** use neuroscience's `snn`, which is built; the domain declares neuroscience when that simulator is written.
- **The rest** hold the least model their simulators need, marked provisional, until their domain is founded. Microcosms and food webs go to ecology, gene circuits to cell-biology, biofilms and *Physarum* to microbiology, and the electrophysiology of mycelium to physiology.

Engineered organisms need containment. The ethics of computing with living neural tissue are unsettled (Smirnova et al. 2023), and it is an open question of the domain whether that tissue is in scope beyond its simulation.

## 2. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Mycelium (Adamatzky 2022; LaRocco et al. 2025) | electrical spiking; mycelial memristors | grown, biodegradable |
| *Physarum* (Tero, Kobayashi and Nakagaki 2007; Tero et al. 2010) | adaptive transport networks; shortest paths | grown on oats |
| Ecological microcosms: chemostats, plankton, microbial food webs (Fussmann et al. 2000; Benincà et al. 2008; Becks et al. 2005; Dai et al. 2012; Carpenter et al. 2011) | a Hopf point crossed, chaos, critical slowing down before collapse | grows itself, biodegradable; days per run |
| Synthetic gene circuits (Elowitz and Leibler 2000; Gardner, Cantor and Collins 2000; Danino et al. 2010; Basu et al. 2005) | oscillators, switches, synchronised clocks, patterns | fed on sugar; containment |
| Biofilms (Prindle et al. 2015; Liu et al. 2015) | electrical waves of potassium; collective oscillation | as above |
| Neural cultures and organoids (Kagan et al. 2022; Cai et al. 2023) | spiking, plasticity, reservoirs | living tissue; ethics unsettled |

## 3. The Simulators

1. **Mycelium.** FitzHugh–Nagumo units on the graph of a mycelium, after Adamatzky's models, and the mycelial memristor as a volatile memristor (shared with [`soft-matter`](../soft-matter/)). Checks:
   - the units' threshold of excitability and their refractory time;
   - the speed of spikes on a chain against the travelling-wave solution;
   - the memristor's pinched loop.
2. ***Physarum*.** Tero's adaptation, $\dot D_e = |Q_e| - D_e$, on physis's Kirchhoff networks. Checks:
   - convergence to the shortest path where it is unique (Bonifaci, Mehlhorn and Varma 2012);
   - of two parallel paths, the shorter wins.
3. **The chemostat.** The Rosenzweig–MacArthur predator and prey, logistic and Holling II, and its form in a chemostat with a nutrient. Checks:
   - the Hopf point where the prey's isocline peaks, $x^* = (K - 1/(ah))/2$: the paradox of enrichment (Rosenzweig 1971);
   - tyche's early warnings on a noisy approach to a fold.
4. **Food chains.** Hastings and Powell's three species. Checks: the largest Lyapunov exponent is positive at their parameters ($b_1 = 3$), and the sum of the exponents is negative.
5. **Gene circuits.** Noise in each is intrinsic, by Gillespie's method (physis `chemistry`).
   - The repressilator, with its mRNA and protein. Check: it oscillates exactly when $(\beta + 1)^2/\beta < 3X^2/(4 + 2X)$ (Elowitz and Leibler 2000), in agreement with continuation's Hopf point.
   - The toggle switch. Check: with Hill exponents 2 and symmetric strengths, it is bistable exactly when $\alpha > 2$.
   - Repressilators coupled by quorum sensing (Garcia-Ojalvo, Elowitz and Strogatz 2004). Check: synchrony grows with the coupling.
6. **Biofilms.** The least model is a bistable chain, $u_t = Du_{xx} + u(1 - u)(u - a)$, for the potassium wave. Checks:
   - the front's speed $\sqrt{2D}\,(1/2 - a)$;
   - pinning on a coarse chain (physis's McKean).
7. **Neural cultures and organoids.** Networks of neuroscience's `snn`, stimulated through electrode arrays and read as rates. Checks:
   - the echo state property and separation;
   - memory capacity;
   - the reported tasks, qualitatively.

## 4. Tasks and their Lowering

- **Phenomena** (simulators 3 to 6).
- **Filters** (simulators 1 and 7).
- **Functions** (simulator 2): shortest paths.
- **Learning** (simulator 7): plasticity.

## 5. What the Foundations Must Gain

- physis `discretisation`: adaptive Kirchhoff networks;
- physis `dynamics`: continuation, Lyapunov spectra;
- tyche `time_series`: early warnings.

## 6. References

- Adamatzky (2022); Tero, Kobayashi and Nakagaki (2007); Bonifaci, Mehlhorn and Varma (2012); Fussmann et al. (2000); Benincà et al. (2008); Becks et al. (2005); Dai et al. (2012); Carpenter et al. (2011); Elowitz and Leibler (2000); Gardner, Cantor and Collins (2000); Danino et al. (2010); Basu et al. (2005); Prindle et al. (2015); Liu et al. (2015); Cai et al. (2023); Smirnova et al. (2023): in the theory note.
- FitzHugh, R. (1961), Impulses and physiological states in theoretical models of nerve membrane, *Biophysical Journal* 1, 445–466.
- Garcia-Ojalvo, J., Elowitz, M. B. and Strogatz, S. H. (2004), Modeling a synthetic multicellular clock: repressilators coupled by quorum sensing, *Proceedings of the National Academy of Sciences* 101, 10955–10960.
- Hastings, A. and Powell, T. (1991), Chaos in a three-species food chain, *Ecology* 72, 896–903.
- Kagan, B. J. et al. (2022), In vitro neurons learn and exhibit sentience when embodied in a simulated game-world, *Neuron* 110, 3952–3969.
- LaRocco, J. et al. (2025), Sustainable memristors from shiitake mycelium for high-frequency bioelectronics, *PLOS ONE*. To be checked.
- Nagumo, J., Arimoto, S. and Yoshizawa, S. (1962), An active pulse transmission line simulating nerve axon, *Proceedings of the IRE* 50, 2061–2070.
- Rosenzweig, M. L. (1971), Paradox of enrichment: destabilization of exploitation ecosystems in ecological time, *Science* 171, 385–387.
- Rosenzweig, M. L. and MacArthur, R. H. (1963), Graphical representation and stability conditions of predator–prey interactions, *American Naturalist* 97, 209–223.
- Tero, A. et al. (2010), Rules for biologically inspired adaptive network design, *Science* 327, 439–442.

## 7. Class VIII of the Monograph: Subcellular, Cellular and Bioelectric Computing

### 7.1 The Substrates, Their Phenomena and Their Materials

The cellular part of this family computes with the regulation of genes, with the voltage of a non-neural
membrane, and with the cells themselves as a population. Five substrates, each a square that commutes within a
tolerance when its encoding and its readout are fixed in advance:

- **A genetic latch.** Two repressors, each silencing the other, in one cell. Its phenomenon is bistability
  with hysteresis; its materials are a plasmid or a chromosomal insert, two repressor proteins, their operators,
  and two inducers as the write. The readout is a fluorescent reporter.
- **A genetic clock.** Three repressors in a ring. Its phenomenon is a Hopf bifurcation; its materials are the
  same, with a degradation tag to set the period.
- **A genetic gate, a cascade and a tape.** Hill functions as the gates, inverters in series as the restoring
  element, a shared pool of a CRISPR effector as the fan-in limit, and recombinase sites as a write-once tape.
  Its materials add guide RNAs, dCas9 and integrases, and the tape consumes its sites as it writes.
- **A bioelectric sheet.** Somatic cells with an inward-rectifying potassium channel against a depolarising
  leak, coupled by connexin or innexin plaques. Its phenomenon is a pattern of hyperpolarised and depolarised
  domains that stands still, or does not; the materials add a voltage-sensitive dye or an electrode array.
- **A contained biosensor.** Engineered cells in a permselective hydrogel capsule in the water or the soil. Its
  phenomenon is a reporter's level as an estimate of a concentration; its materials add the capsule, which is
  also the containment, and the read-out chain, which is what the wall plug pays for.

Across all five, the population is a sixth substrate in its own right, and the one that sets the device's
lifetime: the circuit burdens its host, so the host's descendants that break it grow faster.

**Neural cultures and organoids, which this family's README also plans, are not here.** They are the planned
`substrates/living/` work that needs the neuroscience domain, which physical-computing's `module.json` does not
declare; a spiking culture modelled here would duplicate `domains/neuroscience/snn`. They are left to whoever
adds that declaration.

### 7.2 The Simulators

Each is header-only in `include/physical_computing/living/`, with its checks in `tests/`. "ch" references are to
the monograph *Emerging Computing for Climate Changes* (Huang 2026), chapters 46 to 51; "EC8" is the suite
function `run_ec8_cellular_bioelectric` of `validate_eccc_master.py`.

| Simulator | Model and source | Stands on | Noise and non-idealities | Checks |
|---|---|---|---|---|
| `cell_energy.hpp` | the ATP ledger of ch50's Table of primitives: ΔG = 50 kJ/mol, 2 ATP per nucleotide, 4–5 per amino acid, 2 × 10⁷ hydrolyses a second at rest | physis `statistical_mechanics/fluctuations` (the Landauer bound) | none: every figure is declared, and a caller may replace it | 12: the figures' consistency with 50 kJ/mol, with k_BT and with each other, and how far above the Landauer bound a protein is made |
| `toggle_switch.hpp` | ch46's two-repressor latch, its symmetric saddle, its cusp, and the flip of a counted switch | physis `dynamics`, `statistical_mechanics/first_passage` (phase-type), calx `linalg` (eigenvalues), calx `random` | the counted switch is a Markov chain in a finite volume; the flip time is its phase-type law | 32: the threshold by root counting, the cusp's tip, the eigenvalues at each equilibrium, the exact flip law against simulation |
| `repressilator.hpp` | ch46's three-repressor ring, its Hopf boundary χ(β), its onset frequency, and the rational boundary 3χ²/(4 − 2χ) = (1 + β)²/β | physis `dynamics`, calx `linalg` | none in the deterministic ring; the period is measured from a run with parabolic peak refinement | 25: the spectrum against the closed-form boundary, the onset frequency, the period against the measured one, the clock's ATP cost |
| `gene_logic.hpp` | ch46's Hill gates and NOR with its cooperativity ω, the inverter cascade's restoring slope n(R − 1)/(2(R + 1)) and the bound n > 2(R + 1)/(R − 1), a shared CRISPR pool, and an integrase tape | none beyond the standard library | none: the chapter's own noiseless gate algebra | 38: the partition function's gates, the cascade's contraction and noise margin, the pool's crosstalk, the tape's reachable states counted by brute force |
| `bursting.hpp` | ch47's telegraph promoter and two-stage expression: the Fano factors, the Beta–Poisson law, the bimodality condition α < 1 ∧ β < 1, the dual-reporter identification and the optimal burst size √(E_mRNA/E_prot) | physis `chemistry/gene_expression` (written for this), physis `chemistry` (Gillespie), calx `random` | the whole simulator is noise: intrinsic by Gillespie, extrinsic as a shared gamma factor, both keyed | 29: the moments against the generator's stationary law, the Beta–Poisson quadrature with both singular ends substituted, the dual-reporter decomposition, the modes |
| `quorum.hpp` | ch48's quorum threshold Λ_crit(n) = n(n − 1)^{−(n−1)/n}, the leak's cusp (n − 1)²/(4n), the Yukawa averaging kernel with its three N_eff forms, and the approximate-majority consensus with its time and error bounds | physis `dynamics`; `std::cyl_bessel_k` in two dimensions | none: the field is a mean field, and the consensus is its ODE | 26: the threshold by root counting, the kernels against quadrature, the consensus's Lyapunov identity and its bounds |
| `escape.hpp` | ch48's replicator–mutator equation, its exact solution, its transcritical bifurcation at s = r − μ, its shift invariance and its half-collapse horizon; the three-state cell chain is EC8's own | physis `statistical_mechanics/replicator` (written for this), physis `statistical_mechanics/first_passage` | none: the infinite-population limit, which the Moran fixation probability in it justifies for a culture and refuses for a colony | 48: the closed form against an independent integration, the bifurcation, the shift identity, the Euler map's first-order error, the exponential escape of one cell |
| `bioelectric.hpp` | ch49's GHK rest with the Mullins–Noda shift, the Kir/leak saddle-node cusp, the cubic cable as a gradient flow, the exact tanh kink at the Maxwell speed, and the Peierls–Nabarro pinning bound | physis `dynamics` | none: the lattice is uniform and deterministic, which is the pessimistic case for retention | 50: the GHK rest by bisection on the total current, the cusp boundaries against root counting, the field against the numerical gradient of H, the kink against the travelling-wave equation, the creep and the depinning threshold measured |
| `biosensor.hpp` | ch51's capsule: the delay R²/(π²D), τ₉₀, the spherical Thiele factor, and the joint Berg–Purcell, thermodynamic-uncertainty and reporter bound; the wall-plug account is the domain's own boundary equation | `computer/wallplug`, `living/cell_energy` | the three noise terms of the bound, added as independent sources as the theorem adds them | 42: the Thiele factor against a quadrature of the exact profile, the absorbing-sphere flux derived here, the term that binds at each concentration, the ATP a precision needs, and the wall-plug account |

### 7.3 The Tasks It Accepts, and How They Are Lowered

- **`tasks::Kind::function`** — a Boolean or a continuous function of a few inputs, on the latch (one bit of
  state), the gates and the cascade (a function with a restoring stage), the CRISPR pool (a function whose
  fan-in the pool bounds) and the quorum consortium (a majority over a population). Lowering fixes the
  encoding (an inducer concentration per input, a reporter level per output), checks the restoring condition
  n > 2(R + 1)/(R − 1) for every stage, and checks that the pool's loads keep every guide within its budget.
  A task whose fan-in exceeds the pool is refused with the crosstalk it would suffer.
- **`tasks::Kind::phenomenon`** — the substrate as a model of something else: the clock as an oscillator, the
  sheet as a memory that may creep, the population as the decay of whatever was built. Lowering fixes the
  parameters and the observation window; nothing is encoded.
- **`tasks::Kind::filter`** — the biosensor, which estimates a concentration from arrivals. Lowering fixes the
  window, which must exceed τ₉₀, and the ensemble, whose size follows from the relative error asked for.
- **`tasks::Kind::learning`** — not accepted by any of these five. None of them has a tunable read-out, so the
  shared reservoir benchmark of the brief's §7b does not apply here; the family's `physarum.hpp` and
  `mycelium.hpp` are where a reservoir would live.
- **Every lowering carries the lifetime.** `escape.hpp`'s `Burden` gives the generations for which the square
  commutes within its tolerance: a task that needs more generations than the safeguard's rescue can hold is
  refused, or costed with a reseeding interval.

### 7.4 What the Foundations Had to Gain

Two files, both new, both reserved for this work by the brief:

- **physis `chemistry/gene_expression.hpp`** (19 checks): the telegraph promoter and two-stage expression as
  objects with their exact moments, their Fano factors, their negative-binomial and Beta–Poisson laws, and the
  reaction network each one generates for Gillespie. It names no organism, so it belongs there and not here.
- **physis `statistical_mechanics/replicator.hpp`** (24 checks): the replicator–mutator equation with its exact
  solution, stationary frequency and first-passage times; the Moran process with its fixation probability; the
  Wright–Fisher chain with Kimura's formula; Eigen's quasispecies with its error threshold; and the
  Hamming-class kernel. General evolutionary dynamics, used here only through its interface.

Nothing else was wanted: `first_passage`, `fluctuations`, `dynamics`, `chemistry`, calx's `linalg`, `random` and
`verification`, and the domain's own `computer/wallplug` and `runtime/backend` carried the rest.

### 7.5 References This Section Adds

*Written from memory, to be checked.*

- Gardner, Cantor and Collins 2000, *Nature* 403: the genetic toggle switch.
- Elowitz and Leibler 2000, *Nature* 403: the repressilator.
- Elowitz, Levine, Siggia and Swain 2002, *Science* 297: the dual-reporter decomposition of noise.
- Ozbudak, Thattai, Kurtser, Grossman and van Oudenaarden 2002, *Nature Genetics* 31: translational bursting.
- Paulsson 2004, *Nature* 427: the summation of noise in a gene circuit.
- Raj, Peskin, Tranchina, Vargas and Tyagi 2006, *PLoS Biology* 4: the telegraph model against single-molecule counts.
- Shahrezaei and Swain 2008, *PNAS* 105: the protein distribution of the two-stage model.
- Peccoud and Ycart 1995, *Theoretical Population Biology* 48: the Beta–Poisson stationary law.
- Bintu et al. 2005, *Current Opinion in Genetics and Development* 15: the thermodynamic model of promoters.
- Hooshangi, Thiberge and Weiss 2005, *PNAS* 102: the transcriptional cascade's restoring behaviour.
- Qian, Huang, Hu and Murray 2017 and Gyorgy et al. 2015: the shared resource pool and its crosstalk.
- Siuti, Yazbek and Lu 2013, *Nature Biotechnology* 31: recombinase logic and memory.
- Roquet, Soleimany, Ferris, Aaronson and Lu 2016, *Science* 353: recombinase state machines.
- Waters and Bassler 2005, *Annual Review of Cell and Developmental Biology* 21: quorum sensing.
- Angluin, Aspnes and Eisenstat 2008, *Distributed Computing* 21: approximate majority.
- Eigen 1971, *Naturwissenschaften* 58: the quasispecies and the error threshold.
- Nowak 2006, *Evolutionary Dynamics*: the replicator–mutator equation and the Moran fixation probability.
- Sleight, Bartley, Lieviant and Sauro 2010, *Journal of Biological Engineering* 4: the instability of synthetic circuits.
- Goldman 1943, *Journal of General Physiology* 27; Hodgkin and Katz 1949, *Journal of Physiology* 108: the current law.
- Mullins and Noda 1963, *Journal of General Physiology* 47: the electrogenic pump's shift.
- FitzHugh 1961, *Biophysical Journal* 1; Nagumo, Arimoto and Yoshizawa 1962, *Proceedings of the IRE* 50: the cubic reduction.
- Keener 1987, *SIAM Journal on Applied Mathematics* 47: propagation failure on a lattice.
- Levin 2014, *Molecular Biology of the Cell* 25, and Levin 2021, *Cell* 184: bioelectric patterning and memory.
- Thiele 1939, *Industrial and Engineering Chemistry* 31: the effectiveness factor.
- Berg and Purcell 1977, *Biophysical Journal* 20: the precision of a diffusion-limited sensor.
- Smoluchowski 1917, *Zeitschrift für physikalische Chemie* 92: the absorbing-sphere flux.
- Barato and Seifert 2015, *Physical Review Letters* 114: the thermodynamic uncertainty relation.
- Hill 1989, *Free Energy Transduction and Biochemical Cycle Kinetics*; Milo and Phillips 2015, *Cell Biology by the Numbers*: the ATP ledger's orders of magnitude.

## 8. Class IX of the Monograph: Multicellular, Mycelial, Plant and Ecosystem Computing

*Status: draft, written by the implementer tagged `networks`; proposed, awaiting review.*

This section covers Class IX of the monograph *Emerging Computing for Climate Changes* (ch. 52 to 56; its suite EC9, `run_ec9_mycelial_plant`, holds two models: Physarum's adaptive conductance and the Cowan–Farquhar stomatal optimum).

### 8.1 The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| *Physarum polycephalum* | shortest paths, Steiner-like networks, rerouting after a cut | oat flakes, agar, water; biodegradable; an incubator and a camera at 5 W (ch. 52) |
| Cord-forming fungi | growth, pruning by use, spikes, volatile memristance | substrate, water; biodegradable; copper electrodes, the one critical raw material |
| Leaves (stomata on veins) | carbon gain per water, solved by guard cells locally and coupled by the leaf's hydraulics | a living leaf; biodegradable |
| Microbial communities in chemostats | a bank of chemostats as a reservoir | glass vessels, growth medium (phosphate rock, critical); biodegradable |

### 8.2 The Simulators

#### 8.2.1 Physarum (`physarum.hpp`)

- **Model.** Tero, Kobayashi and Nakagaki's (2007) law dD/dt = f(|Q|) − γD on a Kirchhoff network (physis `AdaptiveNetwork`), with:
  - mazes (Nakagaki, Yamada and Tóth 2000);
  - foraging between food sources, loads drawn in turn (Tero et al. 2010);
  - EC9's graph of 8 nodes and 13 edges with its cut, and its forward-Euler stepping reproduced;
  - the declared tube's scales (Re, Wo);
  - a wall-plug account and a Steiner tree by Dreyfus and Wagner (1971).

  The Steiner tree and three graph helpers are provisional here, to move to morphe.
- **Noise.** None (deterministic flow law).
- **Stands on.** physis `discretisation`, morphe `combinatorics` (Dijkstra), calx `random`, the domain's `computer` (wall-plug, materials).
- **Checks (18).**
  - A 7 × 7 maze: the open tubes are Dijkstra's path; p_s − p_t equals its length (4e−15); a dead end withers as e^{−γt}.
  - EC9's printed shares reproduced, 0.962505 and 0.999987 (within 5e−7). At rest the share is 1, not 0.9625. Without EC9's hand-restored baseline, corridor B still takes the flow (1.000000).
  - Dreyfus–Wagner equals brute force.
  - Foraging on a 7 × 7 plate: at low flux a tree of length 16.49 against the Steiner tree's 15.49 and the minimum spanning tree's 16.73; at high flux fault tolerance 1.0 and transport cost 1.03 against 1.46.
  - Re and Wo below 1e−2.
  - Wall-plug: the account is 5.0e4 J over ten remodelling times against a digital solve of 1e−6 J (ch. 52's figures). The ratio is 2e−11; control (incubator and camera) dominates; the core's share is 7.6e−10; the consumables are missing.
  - Materials: biodegradable.

#### 8.2.2 Stomata (`stomata.hpp`)

- **Model.** The Cowan–Farquhar (1977) optimum on two demand functions:
  - the monograph's A = A_max g/(g + K_m), shown here to be exactly a linear demand k(c_i − Γ*) supplied by diffusion;
  - Farquhar, von Caemmerer and Berry's (1980) electron-limited rate, with Γ* from Bernacchi et al. (2001).

  Around them: Medlyn et al.'s (2011) approximation; a guard-cell rule ascending the local gain; sunflecks; and a leaf of areoles on a vein network (physis Kirchhoff). The leaf's objective is Φ = Σ aA − λ Σ aE − (κ/2)·dissipation, after Sperry et al.'s (2017) gain–risk reasoning. Its gradient is local, so each guard cell climbs it alone.
- **Noise.** A guard cell's sensing of the deficit perturbed by a keyed stream (switchable; 5% in the check), for the monograph's Jensen penalty.
- **Stands on.** calx `linalg`, `optimisation` (Brent), `solvers`, `random`; physis `discretisation`.
- **Checks (20).**
  - EC9's g* at its four deficits (3.1e−7), A = 13.6158 µmol m⁻² s⁻¹ and E = 3.4446 mmol m⁻² s⁻¹, and its guard-cell rule.
  - Transpiration peaks at A_max/(6.4λK_m) = 1.808 kPa with 3.47 mmol m⁻² s⁻¹; the optimum closes at 7.23 kPa.
  - EC9's parameters imply c_a − Γ* = 208.3 µmol mol⁻¹.
  - The electron-transport optimum by root finding equals direct maximisation.
  - Medlyn's c_i/c_a errs by 8.4% at the declared leaf, the error halving as Γ* halves.
  - On a 6 × 6 leaf the guard cells' local rule reaches the centralised Newton optimum (7.6e−11), with drawdowns up to 0.244 MPa. Φ never falls; a random start reaches the same optimum; at κ = 0 each areole takes its closed form.
  - Brightening the sunlit half closes the shaded half when κ > 0 (0.04499 → 0.04332 mol m⁻² s⁻¹), not when κ = 0.
  - Telling areoles apart gains 8.5% of Φ over the best uniform conductance.
  - The Jensen loss of 5% noise in sensing is ½|A''|Var(g) to within 1% (held to 15%).
  - Short flecks give the asymmetric plateau, 0.170 against the duty average 0.128.
  - Materials.

#### 8.2.3 Microcosm (`microcosm.hpp`)

- **Model.** Chemostats after Smith and Waltman (1995): Monod uptake, an optional predator.
  - Rosenzweig's (1971) enrichment, Lotka–Volterra, and Hastings and Powell's (1991) chaotic chain.
  - A bank of eight chemostats at dilution rates from 0.1 to 0.7 d⁻¹, driven by the inflowing nutrient, one input a day (declared, not fitted to an organism), read as a reservoir.
- **Noise.** Switchable keyed observation noise on the bank's readout.
- **Stands on.** physis `dynamics` (integration, Jacobians, Lyapunov spectra), calx `linalg`, `random`; the check uses tyche `learning` (`compare`, `memory_capacity`, `narma`).
- **Checks (12).**
  - The total relaxes as e^{−Dt} (8e−14).
  - Rest at λ = 0.4286; persistence at D = 0.82 and washout at 0.85.
  - The Hopf point at K_H = 2.333: rest below it, cycles above.
  - The Lotka–Volterra invariant (1.3e−10).
  - Hastings–Powell λ = (0.0062, −0.0001, −0.463).
  - The bank against a linear twin and a tapped delay line (below).
  - Materials.

#### 8.2.4 Mycelium (`mycelium.hpp`)

- **Model.** A colony grown on a lattice by tips that turn, branch and fuse, in the spirit of the lattice models reviewed by Boswell and Davidson (2012). Pruning by use follows Tero's law (as Bebber et al. 2007 apply it to cord-forming fungi). Spikes are FitzHugh–Nagumo units coupled along the hyphae; this is a declared model, not a fit to Adamatzky's (2022) recordings. A volatile memristor follows Chua and Kang (1976), with its fingerprints after Adhikari et al. (2013).
- **Noise.** The growth's keyed random choices.
- **Stands on.** physis `discretisation`, calx `random`, morphe and Physarum's helpers.
- **Checks (10).**
  - A colony of 85 vertices, 89 hyphae and 5 fusions has cycle rank 5.
  - Pruning keeps 52 of 89 hyphae against a Steiner tree of 48; exponent 1.8 keeps 1 loop against 4 at 0.5.
  - The firing threshold tends to the nullcline's middle root (0.67% at ε = 0.001).
  - The front speed √(D/6)(u₁ + u₃ − 2u₂) = 0.963 holds within 6e−4, and pulses approach it as ε → 0.
  - Spikes reach every vertex in order of graph distance (R² 0.92).
  - The memristor's pinched lobes are point images and shrink both at high frequency and, volatile, at low.
  - Materials.

### 8.3 Tasks and their Lowering

- **Optimisation and search.** Shortest paths, Steiner-like networks and rerouting (Physarum, mycelium): sources and sinks as injections, the answer read from the tubes kept. Carbon gain against water (stomata): light and deficit as inputs, conductances read.
- **Reservoir.** The chemostat bank: the input as inflowing nutrient, the readout fitted by tyche's ridge.
- **Signals.** Spike propagation and memristance (mycelium): electrodes as inputs and outputs.

### 8.4 What the Foundations Gained

- **physis `discretisation/adaptive_networks.hpp`** (new, 22 checks).
  - Tero's law on Kirchhoff networks with several loads.
  - A Lyapunov function for every increasing response. It is derived in the header; the cost functional is Hu and Cai's (2013).
  - Shortest paths at μ = 1 (Bonifaci et al. 2012), loops for μ < 1, trees for μ > 1, and Murray's law at μ = 4/3.
  - Multistability for μ > 1. Flows for up to 600 vertices use one dense LU shared by the loads: a mycelium pruning run fell from 26 s to under 1 s.
- **physis `discretisation/contrastive.hpp`** (new, 12 checks): see the learning networks family.
- **To move to morphe:** `terminal_mst_length`, `steiner_tree_length`, `joins` and `adjacency_of`, provisional in `physarum.hpp`.

### 8.5 How the Monograph's Claims Fared

- **Physarum (ch. 52, EC9).**
  - EC9's shares are reproduced exactly with its forward Euler steps. Its 0.9625 on the shortest corridor is a transient: at rest the share is 1.
  - EC9's hand-restored baseline at the cut is unnecessary: the fixed source current reroutes the flow by itself.
  - The claim that μ > 1 yields the exact shortest path is false in general. For μ > 1 the network is multistable, and a longer path started wider wins (saturating μ = 1.4 at a tenfold start; power μ = 1.5 at threefold). Convergence to the shortest path holds at μ = 1.
  - Energy: on ch. 52's own figures (5 W for the incubator and camera, 1e−6 J for a digital solve), the digital solve is 5e10 times cheaper. The organism's own viscous work is 7.6e−10 of the wall-plug total. The claimed advantage does not survive the boundary.
- **Mycelium (ch. 52).**
  - The memristive fingerprints hold in the declared model.
  - Spike speeds and thresholds follow from a declared excitable model and are not evidence about fungi.
  - Pruning by use does select a transport network near the Steiner length.
- **Stomata (ch. 53, EC9).**
  - Supported:
    - EC9's values are reproduced, with the transpiration peak at 1.808 kPa;
    - the Jensen penalty for noisy sensing (½|A''|Var(g), within 1%);
    - the sunfleck plateau (0.170 against the duty average 0.128);
    - the leaf's water potential as a "hydraulic bus" coupling distant areoles (brightening the sunlit half closes the shaded half only when κ > 0).
  - Not supported:
    - The theorem that coupled patchiness arises from the optimisation: Φ is concave, so its optimum is unique, and patches need another mechanism.
    - The penalty on spatial non-uniformity: with real heterogeneity among areoles, local control gains 8.5% over the best uniform conductance.
    - Medlyn's approximation, which errs by 8.4% at the declared leaf.
- **Microcosms (ch. 54, 56).** A bank of chemostats is a weak reservoir:
  - its memory capacity is 4.69 against a 10-tap delay line's 10;
  - on NARMA10 the delay line wins (NRMSE 0.471 against 0.493);
  - on NARMA2 it beats both baselines by 3.5% (0.321 against 0.333);
  - on the input's square it beats them by 12% (0.226 against 0.254);
  - each input takes a day.

  The Hastings–Powell chain is chaotic (λ₁ = 0.0062 in its dimensionless time), so a microcosm's long-term state is not a reproducible output.

### 8.6 Not Built, and the Plan of Simulators Still to Write

- **ch. 54, watershed and forest co-computation.** It states normal forms and linear algebra without a parametrised law to simulate. The detection of critical slowing in its records is already kinesis's `transitions`.
- **ch. 55, ecological Fock fields and trophic gauge coupling.** Not a substrate beyond what physis's field theory holds; no computing scheme is given to simulate.
- **ch. 53, a vascular computing scheme.** None is given. Murray's law is a check in `adaptive_networks.hpp`.
- **ch. 53, the W8 claim of 350× building-envelope cooling.** It needs a building energy model; the architecture domain's `environment` is the place to test it, not a substrate here.
- **ch. 56.** It is ethics and governance, not a substrate.
- **Directed ageing, stomatal patchiness by lateral (Mexican-hat) coupling, and critical slowing in a noisy chemostat.** Each needs a law not settled here. The patchiness model is not a gradient of Φ and would contradict the concavity found.
- **Mycelium.** Spikes fitted to recordings once open data are chosen.

### 8.7 References

All written from memory, to be checked.

- Adamatzky, A. (2022), Language of fungi derived from their electrical spiking activity, *Royal Society Open Science* 9, 211926.
- Adhikari, S. P., Sah, M. P., Kim, H. and Chua, L. O. (2013), Three fingerprints of memristor, *IEEE Transactions on Circuits and Systems I* 60, 3008–3021.
- Banavar, J. R., Colaiori, F., Flammini, A., Maritan, A. and Rinaldo, A. (2000), *Physical Review Letters* 84, 4745; Bohn, S. and Magnasco, M. O. (2007), *Physical Review Letters* 98, 088702.
- Bebber, D. P., Hynes, J., Darrah, P. R., Boddy, L. and Fricker, M. D. (2007), Biological solutions to transport network design, *Proceedings of the Royal Society B* 274, 2307–2315.
- Bernacchi, C. J. et al. (2001), *Plant, Cell and Environment* 24, 253–259.
- Bonifaci, V., Mehlhorn, K. and Varma, G. (2012), Physarum can compute shortest paths, *Journal of Theoretical Biology* 309, 121–133.
- Boswell, G. P. and Davidson, F. A. (2012), *Fungal Biology Reviews* 26, 30–38.
- Chua, L. O. and Kang, S. M. (1976), Memristive devices and systems, *Proceedings of the IEEE* 64, 209–223.
- Cowan, I. R. and Farquhar, G. D. (1977), Stomatal function in relation to leaf metabolism and environment, *Symposia of the Society for Experimental Biology* 31, 471–505.
- Dreyfus, S. E. and Wagner, R. A. (1971), The Steiner problem in graphs, *Networks* 1, 195–207.
- Farquhar, G. D., von Caemmerer, S. and Berry, J. A. (1980), *Planta* 149, 78–90.
- FitzHugh, R. (1961), *Biophysical Journal* 1, 445–466; Nagumo, J., Arimoto, S. and Yoshizawa, S. (1962), *Proceedings of the IRE* 50, 2061–2070.
- Hastings, A. and Powell, T. (1991), Chaos in a three-species food chain, *Ecology* 72, 896–903.
- Hu, D. and Cai, D. (2013), Adaptation and optimization of biological transport networks, *Physical Review Letters* 111, 138701.
- McKean, H. P. (1970), Nagumo's equation, *Advances in Mathematics* 4, 209–223.
- Medlyn, B. E. et al. (2011), *Global Change Biology* 17, 2134–2144.
- Murray, C. D. (1926), The physiological principle of minimum work, *Proceedings of the National Academy of Sciences* 12, 207–214.
- Nakagaki, T., Yamada, H. and Tóth, Á. (2000), Maze-solving by an amoeboid organism, *Nature* 407, 470.
- Rosenzweig, M. L. (1971), Paradox of enrichment, *Science* 171, 385–387.
- Smith, H. L. and Waltman, P. (1995), *The Theory of the Chemostat*, Cambridge University Press.
- Sperry, J. S. et al. (2017), *Plant, Cell and Environment* 40, 816–830.
- Tero, A., Kobayashi, R. and Nakagaki, T. (2007), *Journal of Theoretical Biology* 244, 553–564; Tero, A. et al. (2010), Rules for biologically inspired adaptive network design, *Science* 327, 439–442.
- Becks, L. et al. (2005), *Nature* 435, 1226–1229; Fussmann, G. F. et al. (2000), *Science* 290, 1358–1360 (oscillations in real chemostats).
- LaRocco, J. et al. (2025), mycelial memristors, *PLOS ONE* (to be checked).
