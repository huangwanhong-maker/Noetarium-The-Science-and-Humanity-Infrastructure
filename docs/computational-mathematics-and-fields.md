# Computational mathematics, fields and observations

*Implementation and literature survey · 18 December 2026*

Start with the quantity that would settle the question. For example, a polynomial vanishing on the solutions of other equations calls for a radical membership witness. A large field fluctuation on one lattice calls for a distribution over configurations, with finite-size and sampling errors. A sky spectrum measured through a mask needs the response of the measurement. A small residual answers a different question in each case.

The [mathematics map](mathematics.md) describes the division of work. The following survey distinguishes existing code, the new calculations in this series, and research directions still open. The linked guides contain runnable examples, conventions and validation limits. The literature list is selective. Dates on preprints denote proposed results, with independent comparisons identified separately. The [four numerical figures](gallery.md#66-tensors-photons-and-fields) use synthetic inputs.

Continue with [shape, response and motion](shape-response-and-motion.md) for exact chain maps, prescribed curvature, memory channels, dynamical fermions, electronic correlation, titration, tissue mechanics and comparative morphology.

## 1. Implementation index

Each row lists a new calculation. For the two Git submodules, use the commits pinned by this checkout. The local target names in the third column are executable CMake targets.

| Question | Code and scope | Check targets |
|---|---|---|
| Is f in the ideal of the constraints? | [Reduced bases and polynomial witnesses](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/ideals.md), elimination, saturation, quotient actions and Jacobians | `check_morphe_ideals` |
| Is f zero on their algebraic zero set? How large is the graded algebra? | [Power witnesses, syzygies and Hilbert series](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/graded.md) | `check_morphe_graded` |
| Does a proposed permutation belong to a generated group? | [Schreier–Sims, orbits, stabilizers and transversal factors](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/stabilizer_chain.md) | `check_morphe_stabilizer_chain` |
| Which relations and extensions does a Lie algebra admit? | [Commutator bases, Killing forms, radicals, modules and Chevalley–Eilenberg cohomology](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/lie.md) | `check_morphe_lie` |
| How many zeros are inside a contour? | [Signed remainder chains and projective line geometry](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/complex_geometry.md) | `check_morphe_complex_geometry` |
| Can a shared index be supplied with a given geometry? | [Exact local maps, contractions, cut ranks and arithmetic tensor bounds](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/arithmetic_tensor.md) | `check_morphe_arithmetic_tensor` |
| Which cycles survive reduction, and how do operations distinguish them? | [Filtered Morse maps](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/topology/filtered_morse.md) and [Steenrod images](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/topology/steenrod.md) | `check_morphe_filtered_morse`, `check_morphe_steenrod` |
| What changes with a chart, scale or complex potential? | [Mixed tensor derivatives and conformal laws](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/geometry/covariant.md), [Kähler metrics and projective transitions](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/geometry/kahler.md) | `check_physis_covariant`, `check_physis_kahler` |
| Which identities can be checked symbolically? | [Lean statements and axiom audit](../formal/lean/Noetarium/Mathematics/README.md) | `Tests/FiniteCertificates.lean` |
| What does this lattice field measure predict? | [Free-field moments, source response and interacting hybrid Monte Carlo](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/field_theory/scalar_hmc.md) | `check_physis_scalar_hmc` |
| Does smoothing respect local gauge transformations? | [SU(2) Wilson flow, clover energy and charge](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/gauge/wilson_flow.md) | `check_physis_wilson_flow` |
| Which observables are conserved, protected or detected? | [Open-system algebra and count statistics](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/quantum/open_algebra.md) | `check_physis_open_algebra`, `check_physis_counting` |
| Which events can influence this field? | [Causal wave operators, action and retarded propagation](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/quantum_gravity/causal_dynamics.md) | `check_physis_causal_dynamics` |
| Which timing and angular signals survive the measurement? | [Pulsar array likelihoods](../domains/astronomy/gravitational_waves/pulsar_timing.md) and [spin spectra](../domains/astronomy/cosmology/spin_spectra.md) | `check_astronomy_pulsar_timing`, `check_astronomy_cosmology_spin_spectra` |
| Are two reference summaries directly comparable? | [Versioned coordinate tables, continuity and matched layouts](../domains/genomics/comparative/reference_archive.md) | `check_genomics_comparative_reference_archive` |
| Does a binary distribution admit the proposed tree? | [Quartet minors, Fourier coordinates and edge inequalities](../domains/evolution/phylogeny/quartet_algebra.md) | `check_evolution_phylogeny_quartet_algebra` |
| How does a field change molecular energy? | [Mutually induced dipoles, force, virial and susceptibility](../domains/molecular-science/polarization/polarization.md) | `check_molecular_science_polarization` |
| What does electronic compression discard? | [Two stages of factorization, RHF and MP2 energies and resource estimates](../domains/molecular-science/electronic/factorization.md) | `check_molecular_science_factorization` |

## 2. Choosing computational mathematics

The appropriate representation can change during a computation. For an isolated polynomial system, a degree order usually gives a useful starting basis, a quotient matrix gives a finite-dimensional model and an interval enclosure can certify a numerical root. Reporting only a residual loses the distinction between a simple root and a multiple one.

| Family | Available starting point | More demanding method and validation criterion |
|---|---|---|
| Arithmetic and exact linear algebra | [Integers, rationals, modular arithmetic and cyclotomic fields](https://github.com/huangwanhong-maker/morphe/tree/327dae9dd6684c944981c62239a0bc5bcdda83a3/arithmetic), exact determinants and Smith forms | Sparse fraction-free elimination and modular reconstruction for large matrices. Verify a factored identity over the original ring and retain torsion. |
| Numerical linear algebra | [Calx](https://github.com/huangwanhong-maker/calx/tree/f2f99587b38f8567f66c3caf1c0d7829185a930b/numerics/linalg) provides dense, banded and sparse arrays, QR, Cholesky, eigenproblems, matrix exponentials and iterative solves | Balance stability and cost with preconditioning, low-rank approximation, adaptive precision and iterative refinement. Check backward error and conditioning separately. |
| Approximation and harmonic analysis | [Approximation, transforms, special functions, quadrature and signal processing](https://github.com/huangwanhong-maker/calx/tree/f2f99587b38f8567f66c3caf1c0d7829185a930b/numerics) | Spectral elements, wavelet packets and fast multipole methods. Isolate truncation, aliasing, quadrature and roundoff by independent refinement. |
| Nonlinear analysis | [Polynomial, scalar and system solvers](https://github.com/huangwanhong-maker/calx/tree/f2f99587b38f8567f66c3caf1c0d7829185a930b/numerics/solvers) and numerical optimization | Homotopy continuation, interval Newton, Krawczyk tests and deflation. A singular Jacobian invalidates many local uniqueness arguments. [Certified homotopy graphs](https://arxiv.org/abs/2603.17288) address permutation actions obtained by following roots around loops. |
| Differential equations | [Integrators](https://github.com/huangwanhong-maker/calx/tree/f2f99587b38f8567f66c3caf1c0d7829185a930b/numerics/integrators), [continuum models](https://github.com/huangwanhong-maker/physis/tree/b7635a3eb47a707929138b4fb82e464bd8ee3004/continuum) and [discretization](https://github.com/huangwanhong-maker/physis/tree/b7635a3eb47a707929138b4fb82e464bd8ee3004/discretisation) | Stiff, symplectic, variational, multigrid and adaptive schemes. Verify order and boundary conditions, then check the appropriate conserved quantity or entropy law. |
| Probability, inference and inverse problems | [Tyche](https://github.com/huangwanhong-maker/tyche/tree/5f144e93a6c8c95e6845372fb8e8bf65fa19ad5c/) covers probability, processes, time series, regression, Bayesian inference and uncertainty | Sequential Monte Carlo, simulation-based inference and surrogate likelihoods need coverage and posterior predictive checks on held-out simulations. Measure bias from model error separately from sampling variance. |
| Discrete algorithms | [Graphs and enumerative methods](https://github.com/huangwanhong-maker/morphe/tree/327dae9dd6684c944981c62239a0bc5bcdda83a3/combinatorics) and [words, automata and semirings](https://github.com/huangwanhong-maker/morphe/tree/327dae9dd6684c944981c62239a0bc5bcdda83a3/formal) | Tree decompositions, decision diagrams, dynamic programming, symmetry reduction and certified counting. Cross-check exhaustive instances before extrapolating complexity. |
| Categories and compositional structure | [Finite categories, functors, presentations, limits, sheaves and monoidal structure](https://github.com/huangwanhong-maker/kategoria/tree/fe947f4fb973279b2f9ec95a781b2d9020d5100c/) | Derived functors, spectral sequences, higher categories and enriched structures need explicit representations of equivalences and transport. Check commuting diagrams and universal properties on finite examples. |
| Verification | Exact certificates, residual and convergence checks, independent oracles and Lean proofs | Distinguish existence, uniqueness, implementation correctness and stability under perturbation. A proof of a ring identity alone leaves the code and its input interpretation to be tested. |

### Classical algebra and computational algebraic geometry

**Groups, modules and representations.** For an abelian presentation over ℤ, a Smith form separates free factors and torsion. For a finite group given by multiplication, use the existing [characters, group algebras, Fourier transforms, symmetric group representations and braid operations](https://github.com/huangwanhong-maker/morphe/tree/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra). A degree-25 permutation group calls for a stabilizer chain because even its list of elements can be enormous. The checks compare against explicit small tables and recover the orders of S₂₅ and A₂₅. For a Lie algebra, start with Jacobi and representation identities, then compute the Killing form and radicals. A cohomology dimension records a space of classes. Representatives are needed to construct extensions. [Recent work on Chevalley–Eilenberg theory in a different tensor category](https://arxiv.org/abs/2608.01576) illustrates why the ground category matters. The executable complex here uses finite-dimensional rational vector spaces.

**Polynomials and schemes.** Use a multivariate normal form for membership, a common-zero power certificate for radical membership, and elimination for a projected closure. The projection may acquire limit points. Saturation removes components on an excluded divisor before taking closure. A tangent space is the kernel of the evaluated Jacobian. Compare its dimension to the *local* dimension. The cusp y² = x³ makes the differences visible. Its tangent space at zero has dimension two, while the singular scheme has length two for the distinct reason that its algebra is ℚ[x]/(x²). For the twisted cubic the Hilbert function 3n+1 recovers degree three and projective dimension one.

**Larger systems.** Dense linear algebra on Macaulay matrices underlies F4. Signature methods avoid redundant reductions. FGLM changes monomial order by linear algebra on a finite quotient. Modular methods limit intermediate coefficient growth, with reconstruction checked in characteristic zero. Compare [msolve](https://arxiv.org/abs/2104.03572), [Groebner.jl](https://arxiv.org/abs/2304.06935) and [2026 tracing work](https://arxiv.org/abs/2607.06372). Higher syzygies, minimal resolutions, real quantifier elimination and primary decomposition require further machinery. [The multigraded BGG package](https://arxiv.org/abs/2402.12293) and [Euclidean distance degree calculations](https://arxiv.org/abs/2607.13277) exemplify applications where the full grading or a genericity condition matters.

**Complex analysis.** On a rational polygon, signed remainder chains avoid numerical phase unwrapping. A common root on an edge makes the contour integral singular and triggers an error here. Other conventions assign fractional boundary contributions, as discussed in [Algebraic Winding Numbers](https://arxiv.org/abs/2305.08638). For nonpolynomial functions, contour quadrature needs bounds on unresolved oscillations and distance to singularities. For meromorphic functions the winding counts zeros minus poles. On the projective line, working with homogeneous coordinates allows the exact bracket identity to cover infinity.

## 3. Topology, geometry and tensor fields

The [topology survey](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/topology/methods-survey.md) compares cellular and simplicial chains, persistent homology, path homology, sheaves, discrete Morse theory and stable operations. A useful order of computation follows.

1. **Choose coefficients.** Field reduction supplies ranks efficiently. Integral chains preserve torsion. Comparing prime characteristics often reveals why two field computations disagree.
2. **Reduce while retaining maps.** Pair incident cells at the same filtration value when the incidence is invertible and the matching is acyclic. A contraction gives inclusion, projection and homotopy. The [Lean proof](../formal/lean/Noetarium/Mathematics/FiniteCertificates.lean) constructs a filling of the original cycle from one on the reduction. A reduction preserving only the final homotopy type can change persistence.
3. **Compute more than dimensions.** Products detect how classes interact. Higher cup products give Steenrod squares on mod-two cohomology. Suspended CP² and S³ ∨ S⁵ have matching ordinary mod-two rings but differ under Sq². Tracking the maps on the images resolves classes that a sequence of dimensions cannot identify.
4. **Separate topology from metric information.** A discrete exterior derivative comes from incidence. The Hodge star requires metric and measure choices. For PDEs, a commuting discretization, correct kernels and convergent spectra matter. Compare [finite element exterior calculus on closed manifolds](https://arxiv.org/abs/2611.12171), [empirical Hodge Laplacians](https://arxiv.org/abs/2605.22265) and [structure-preserving learned discretizations](https://arxiv.org/abs/2602.02788). Multiparameter filtrations require different invariants. [Dualities in multiparameter persistence](https://arxiv.org/abs/2603.18224) addresses this setting.

For a tensor field, every upper index carries a positive connection term and every lower index a negative one. Contracting a pair cancels their contribution. Test this identity, the commutator of derivatives, the Lie derivative and the chart transformation before drawing geometric conclusions. Conformal changes rescale the metric locally. Their curvature transformation depends on derivatives of the scale. The conformal Laplacian has a dimension-dependent weight.

In complex coordinates a local Kähler potential yields the Hermitian metric by mixed differentiation. Its connection and curvature require higher derivatives. Compare the resulting Ricci tensor with a real Levi-Civita calculation. The tests include projective chart changes, a first Chern number on CP¹ and the nonflat Ricci-flat Eguchi–Hanson metric. Finding a potential globally from a Monge–Ampère equation is a separate numerical problem. [Warped Calabi–Yau metrics](https://arxiv.org/abs/2607.18402) and [applications of approximate Ricci-flat metrics](https://arxiv.org/abs/2605.23900) motivate overlap, positivity and integral checks on learned potentials.

### Arithmetic tensor geometry

The name in the [OpenAI release of 11 December 2026](https://github.com/openai/math/blob/main/preprints/Arithmetic-tensor-geometry-December-11-2026/README.md) refers to tensors whose factors are assigned to sites. A local map acts jointly on all factors at a site. This differs from transporting indices with a differential-geometric connection. An independent [expository account](https://arxiv.org/abs/2612.21913) discusses the information-sharing interpretation.

A label shared by a set I of sites contributes half the convex hull perimeter times log₂ of its dimension. A segment uses its length. A product of independent labels has exact cut rank equal to the product of the dimensions crossing the cut. These finite statements support computations even when the dense array is impractical. The [worked triangle](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/arithmetic_tensor.md) compares a diagonal to a sum of three restricted wires. The logarithmic cost bound distinguishes them at equal cut ranks, conditional on the preprint’s Theorem 1.1.

The second calculation keeps an arithmetic error G divisible by 2ᑫ separate from a residual L measured in Frobenius norm. The implementation checks the grid for Z, recomputes L and uses outward rational bounds for all irrational quantities. A failed strict inequality leaves the spectral estimate unresolved. General spectral optimization, the asymptotic theorem and the [adelic and Hodge comparison](https://github.com/openai/math/blob/main/preprints/Adelic-comparison-for-tensors-and-Hodge-filtrations-December-11-2026/README.md) lie beyond these finite checks.

## 4. Quantum fields and open dynamics

### Field-theoretic methods

| Scientific question | Existing representation | New calculation and independent test | Further directions |
|---|---|---|---|
| What does a free field predict? | Lattice kinetic operator and scalar propagator in [field theory](https://github.com/huangwanhong-maker/physis/tree/b7635a3eb47a707929138b4fb82e464bd8ee3004/field_theory) | Gaussian source response, log partition function and arbitrary indexed moments by Wick contraction. Check low moments and thermodynamic derivatives. | Spectral representations, fermionic determinants, perturbative counterterms and continuation to real time |
| How does a quartic interaction change the measure? | Local updates and small finite lattices | Ordinary and Gaussian-split hybrid Monte Carlo. Compare source-dependent observables and acceptance errors to a transfer integral. | Collective moves, cluster updates, multilevel estimators, normalizing flows and critical slowing diagnostics |
| Is the gauge observable stable? | Group-valued links, heat-bath sampling, Wilson loops and [gauge contractions](https://github.com/huangwanhong-maker/physis/tree/b7635a3eb47a707929138b4fb82e464bd8ee3004/gauge) | SU(2) gradient flow, clover field strength and four-dimensional charge. Test local gauge covariance and compare to independent matrix integration. | Fermions, improved actions, finite-size scaling and continuum extrapolation of scale-setting observables |
| Can a tensor contraction replace sampling? | Invariant tensors, spin networks and finite state sums | Exact tensor maps and small contraction identities supply checks for truncations. | Tensor renormalization, matrix product states and projected entangled pair states require bond-dimension and environment error studies. |

A flow that smooths a gauge configuration and a learned probability flow that proposes samples have different outputs. The former changes the observable’s resolution. The latter requires a way to control distributional bias. Compare [equivariant gauge sampling](https://arxiv.org/abs/2003.06413) with [temperature-transfer sampling proposed in December 2026](https://arxiv.org/abs/2612.07172). On the interacting lattice, record autocorrelation or block errors, report divergences, vary integration step and check finite-size dependence before interpreting a phase transition. A finite-lattice clover charge need not be integral.

### Algebra of open systems

The [quantum library](https://github.com/huangwanhong-maker/physis/tree/b7635a3eb47a707929138b4fb82e464bd8ee3004/quantum) already supplied state and channel operations, Lindblad dynamics, spin models and memory diagnostics. Choose the next calculation by what is fixed or measured.

- **Reconstruct a generator.** A channel’s Choi matrix and the derivative of a Choi matrix have different positivity tests. Project the derivative off the identity direction to test conditional complete positivity. Extract the dissipative part and reconstruct the Hamiltonian modulo a scalar. Verify the full generator on a basis because jump operators are nonunique.
- **Separate three invariant objects.** Right zero modes describe stationary operators. Left zero modes give conserved observables. The commutant of a suitable operator family describes a protected algebra under its stated hypotheses. Degenerate stationary spaces preserve dependence on the initial state. The Cesàro projection removes persistent oscillations that can prevent an ordinary long-time limit.
- **Choose the monitored channels.** Tilt only detected jumps for generating functions. A photon-count distribution depends on the unraveling and efficiency. Compare finite-time moments, no-count probability and intensity correlations with trajectory ensembles. Check invariance under unobservable Hamiltonian offsets. Long observation windows can lose variance information when two much larger moments cancel.
- **Go beyond the semigroup when warranted.** Time-local generators, memory kernels, process tensors, hierarchical equations and tensor-network influence functionals require different bath data. A match to one-time marginals leaves multitime correlations unconstrained. The present counting experiment assumes a time-independent finite-dimensional Markovian generator.

For emerging algebraic questions see [Algebraic structures of the Lindblad equation](https://arxiv.org/abs/2606.26477) and [emergent algebras in dissipative time crystals](https://arxiv.org/abs/2610.16609). A finite spectral degeneracy alone gives no thermodynamic-limit phase diagnosis.

## 5. Discrete spacetime

The infrastructure already has [causal orders](https://github.com/huangwanhong-maker/physis/tree/b7635a3eb47a707929138b4fb82e464bd8ee3004/spacetime), [triangulated and cellular topology](https://github.com/huangwanhong-maker/morphe/tree/327dae9dd6684c944981c62239a0bc5bcdda83a3/topology), and [BF, spin foam, group field theory, matrix and tensor models](https://github.com/huangwanhong-maker/physis/tree/b7635a3eb47a707929138b4fb82e464bd8ee3004/quantum_gravity). Their elementary data differ.

| Representation | Data and observable | Main validation issue |
|---|---|---|
| Causal sets | Partial order and cardinality. Count interval layers to obtain the new local or smeared scalar operator, curvature estimate and action. | Boundary bias, Lorentz-frame independence of the ensemble, density and variance under thinning |
| Lorentzian triangulations and Regge calculus | Edge lengths, incidence, simplex signatures and hinge deficits | Degenerate simplices, orientation, admissible signatures and refinement. A triangulation alone has no metric. |
| Spin networks and state sums | Representation labels, intertwiners and amplitudes | Orientation and normalization, invariance under applicable local moves, cutoff dependence |
| Random triangulations and tensor models | Weighted complexes, graph enumeration, dimensions and correlation functions | Sampling bias, critical behavior and convergence as discretization changes |
| Discrete differential forms | Cochains, boundary maps, metric inner products and codifferentials | Exact nilpotence, boundary terms and observed convergence to the intended continuum operator |

The new causal layer uses fixed 2D and 4D orders. Solving a sourced wave equation and propagating a point impulse use different volume conventions. [The implementation guide](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/quantum_gravity/causal_dynamics.md) records both. For a proposed observable, compare flat and curved sprinklings and vary the observation region independently of the density. Compare [configuration-space graph observables](https://arxiv.org/abs/2605.27514) and [reconstruction of curvature tensors from order and counts](https://arxiv.org/abs/2610.36695). Estimating a scalar on a sampled order leaves both full tensor reconstruction and dynamical sampling of geometries open.

## 6. Astronomy and cosmology

The [astronomy survey](../domains/astronomy/theory/methods-survey.md) and [previous measurement series](chemistry-and-astronomy.md) cover ephemerides, orbital and stellar dynamics, light curves, gravitational waves, large-scale structure, spectroscopy, radio imaging and cosmological likelihoods. The additions address two measurement operators that can otherwise be confused with properties of the source.

**Pulsar timing.** A common low-frequency process can be confused with pulsar-specific red noise, clock errors and errors in the reference frame. Work first in the subspace left after fitting the timing model. The new dense likelihood uses white-error scaling, spin projection and cross-pulsar Fourier covariance. It can compare hypothesized spatial structures under fixed nuisance assumptions. For large arrays, low-rank projections, robust noise models, [chromatic noise](https://arxiv.org/abs/2606.28554) and hierarchical inference matter.

For a separate demonstration, the [corrected NANOGrav product](https://doi.org/10.5281/zenodo.21844115) supplies marginal free spectra under an assumed Hellings–Downs model. The [refit](../domains/astronomy/gravitational_waves/pulsar_timing.md) uses the first 14 modes. At fixed slope 13/3 the median amplitude is about 2.31 × 10⁻¹⁵ at one inverse year. Its scale can be compared with the [original direct timing analysis](https://arxiv.org/abs/2306.16213). The product discards inter-bin correlations. Its finite density support can truncate a power law if more bins are added. It supplies no independent detection significance. Check both support and spacing before reporting quantiles.

**Polarized skies and cosmic shear.** Spin-2 correlations depend on parallel transport of local bases. An incomplete survey mixes gradient-like E and curl-like B modes. The new full-sky transform and coupling matrix predict the ensemble mean including a scalar mask and common beam. In the [synthetic cap experiment](gallery.md#664-what-a-partial-sky-does-to-polarization) the low multipoles acquire apparent B even though the input B is zero. Validate the response with independent Wigner functions and propagate the covariance. The Planck check exercises a numerical transform of interpolated data. A map-level likelihood would also need a noise and foreground model. [Mask-aware weak-lensing reconstruction](https://arxiv.org/abs/2603.25471) is a complementary inverse problem with its own calibration requirements.

## 7. Genome analysis and archives

See [the genome landscape](../domains/genomics/theory/the-landscape-of-genome-analysis.md) for classical terminology and [the evolution domain](../domains/evolution/README.md) for phylogeny, populations and statistical inference.

| Representation | Established approach | Algebraic or emerging extension | Evidence needed |
|---|---|---|---|
| Strings and indexes | Dynamic programming, suffix arrays, compressed indexes, seeds and sketches | Semiring evaluation and algebra of words, graph paths and compressed collections | Exhaustive small-string identities, explicit handling of ambiguity, memory and query tradeoffs |
| Assemblies and coordinates | Named references, coordinate lengths, interval comparisons, Nx and NGx | Pangenome paths, weighted adjacency graphs and reference-independent summaries | Versioned identifiers, coverage of shared names and a declared denominator |
| Aggregate character patterns | Distances, parsimony, Markov likelihood and resampling | Exact tensor flattenings, Fourier equations and parameter inequalities on quartets | Hidden-state enumeration, contracted branches, incompatible signs and sampling uncertainty |
| Population relationships | Genealogical summaries and mixture models | Network identifiability and higher-order concordance factors | Distinguish model nonidentifiability from noisy estimates |
| Learned representations | Hand-engineered statistics and supervised models | Contextual embeddings, graph and long-context models | Held-out lineages, reference shift, provenance and tests of training overlap |

The [archive](../domains/genomics/comparative/reference_archive.md) tracks the UCSC layouts hg19, hg38, hs1, mm39, dm6 and sacCer3. It covers public coordinate metadata. A sequence corpus, alternate paths, alignments and participant-level observations would have different storage, licensing and privacy implications. The [HPRC Release 2 description](https://humanpangenome.org/hprc-data-release-2/) documents its own coverage. [Pangenome peeling](https://arxiv.org/abs/2611.09533) studies decompositions of weighted adjacencies. Matching lengths alone cannot reconstruct those paths.

The new [quartet calculation](../domains/evolution/phylogeny/quartet_algebra.md) uses only 16 aggregate binary probabilities. A displayed binary edge implies rank at most two because conditioning on its endpoint gives two outer products. A vanishing set of minors leaves stochastic feasibility open. The Fourier inversion checks strictly positive edge fidelities, handles star-tree ties and leaves degenerate boundary cases unresolved. For networks, see [semialgebraic triangle identifiability](https://arxiv.org/abs/2606.26673) and [quintet concordance factors](https://arxiv.org/abs/2608.03544). These address different data and models from the synthetic binary example.

## 8. Molecular physics and chemistry

The [computational chemistry survey](../domains/chemistry/theory/computational-chemistry.md) describes the existing molecular representations, electronic structure, classical force fields, dynamics, thermochemistry, equilibrium and reactions. The [preceding waves](chemistry-and-astronomy.md) add mesh electrostatics, open-shell calculations, electrode experiments, replica exchange, vibrational spectroscopy and molecular lines in astronomical gases.

**Separate representations of energy.** A classical potential energy surface, an electronic eigenvalue in a chosen basis, a thermally averaged internal energy and a reaction free energy require different reference states. Record charge, spin, geometry units, boundary conditions and the method’s energy zero. Comparisons between trajectories also need the ensemble and constraints. Compare gradients by displacements away from stationary points. For a periodic system vary cell, mesh and real-space cutoff independently. For equilibrium free energies monitor overlap and correlated sampling.

| Question | Starting methods | More advanced alternatives and the necessary check |
|---|---|---|
| Where does polarization enter? | Fixed-charge pair potentials and external fields | The new finite-cluster model minimizes a quadratic induced-dipole energy with Thole damping. Check that the response operator is positive definite, differentiate the stationary energy and compare to independent OpenMM evaluations. A singular response invalidates the minimum. |
| How large an electronic calculation is affordable? | Restricted and unrestricted Hartree–Fock, DFT, configuration interaction and perturbative correlation | Low-rank integral representations, local correlation and reduced active spaces lower different costs. Check self-consistency, orbital gaps, truncation error and basis convergence separately. |
| Is a mean field adequate? | Orbital stability, spin expectation and natural occupations | Multiconfigurational SCF, selected CI, coupled cluster variants, density matrix renormalization and embedding. Test sensitivity to the chosen active space and compare small exact diagonalizations. |
| Is the dominant error from the energy or sampling? | Verlet dynamics, thermostatting, normal modes, reaction paths and replica exchange | Path-integral, rare-event and nonequilibrium estimators probe different distributions. Independent replicas and detailed-balance or work-identity checks can expose poor sampling. |
| Can a learned model transfer? | Existing descriptor and fitted energy examples | Equivariant potentials, long-range charge response and [orbital learning for wavefunctions](https://arxiv.org/abs/2602.20232). Hold out distinct compositions and geometries and test conservative forces and uncertainty outside the training region. |

**Double factorization.** The new implementation begins with real, packed electron-repulsion integrals. Pivoted Cholesky approximates the pair matrix. Spectral truncation inside each factor compresses the operators again. An energy comparison should record both cutoffs, the orbital basis and the self-consistent solution. [The guide](../domains/molecular-science/electronic/factorization.md) compares reconstruction, RHF and MP2 results to independent calculations on small systems. It also estimates a fixed-electron normalization and a phase-estimation query count. A query count omits the circuit, error-correction and state-preparation costs. The input still needs packed integrals. Compare [tensor hypercontraction for molecular operators](https://arxiv.org/abs/2409.12708), [ensemble block encodings](https://arxiv.org/abs/2610.25968) and [chemically relevant benchmarks](https://arxiv.org/abs/2601.10813).

**Mutual induction.** The [new response model](../domains/molecular-science/polarization/polarization.md) gives analytic forces, a virial, induced moments and a susceptibility tensor for charged sites in vacuum. The direct approximation omits feedback between induced dipoles. Damping and exclusions are part of a force-field definition. A match on isolated sites does not validate a full biomolecular parameterization or a periodic solid.

## 9. Reproducing the checks

From an initialized checkout, with Node.js, CMake, a C++20 compiler and the repository's Lean toolchain installed, run

```sh
node development/tools/check-field-methods.mjs --offline --lean --verbose
```

[The runner](../development/tools/check-field-methods.mjs) builds the selected C++ test programs across the linked projects under `build/field-methods`. It sets a repository-local temporary directory. The offline flag points the optional data comparisons at a fresh empty cache. An offline run still requires the compiler and Lean toolchain to be installed. Omit `--lean` to check C++ alone. The nine Lean modules use Std and are checked directly without building the rest of the local formalization. The audit prints theorem dependencies and rejects additional axioms. See [the proof scope](../formal/lean/Noetarium/Mathematics/README.md).

The runner interprets `SCIENCE_CACHE`, `URBAN_JOURNEYS_GTFS` and `ASTRONOMY_STRIPE82` relative to the directory where you launch Node. For the optional [Melbourne timetable](../domains/urban-science/journeys/) and [Stripe 82 light curve](../domains/astronomy/variability/), supply prepared TSV files. The offline flag ignores both paths. Each selected CTest program must be registered, enabled and free of skip properties. A passing program may still omit an optional data comparison. Inspect the verbose log to see which comparisons ran.

The following optional comparisons use network access for the registered sources. Run these from the repository root with the default cache. For the independent chemistry tables the scripts need OpenMM or PySCF, NumPy and SciPy as described in their respective guides.

```sh
python data/acquisition/fetch.py ucsc-reference-sizes planck-2018-spectra nanograv-15yr
python domains/astronomy/gravitational_waves/tests/extract_nanograv.py
python domains/molecular-science/polarization/tests/fixtures/reference.py
python domains/molecular-science/electronic/tests/fixtures/factorization.py
node development/tools/check-field-methods.mjs --verbose
```

The [five-domain verification record](shape-response-and-motion.md#verification-record) describes the additional molecular and solution references. A cached comparison should identify the source and fail if its constraints are violated. Check the verbose output for skips. To reproduce the gallery, see [the renderer and experiments](gallery-experiments/README.md). The indexed source tables and generated numerical tables stay outside version control.

## 10. Further work and acceptance criteria

| Remaining question | A useful next calculation | Independent evidence |
|---|---|---|
| Can exact methods scale to larger ideals? | Modular reconstruction, sparse order conversion and graded module resolutions | Independent bases and replayable identities, Hilbert functions, exactness of the resulting complex |
| Can topology distinguish a family with two varying scales? | Multiparameter rank invariants with cohomology operations | Agreement on every one-parameter slice and explicit counterexamples to completeness |
| Can local geometry describe a global metric? | Solve for potentials on overlapping charts with numerical quadrature | Positive metric, controlled residuals on unseen points, transition laws and global characteristic numbers |
| Which slow quantum modes survive coarse graining? | Sparse spectral projection and reduced non-Markovian models | Residuals, contraction properties, spectral separation and multitime correlations |
| Which discrete observables have a continuum limit? | Volume, density and boundary scaling for causal sets and interacting gauge lattices | Independent ensembles, blocking errors and agreement at fixed physical scales |
| Which conclusions survive a changed observation model? | Joint noise and selection models for pulsars, shear and survey masks | Injection recovery, coverage, foreground variation and out-of-support diagnostics |
| What changes with a genome reference or a tree mixture? | Versioned path metadata and aggregate network invariants | Matched identifiers, unresolved cases, synthetic mixtures and identifiability tests |
| Does a molecular approximation change a physical prediction? | Integrate compressed or polarizable energies into larger controlled benchmarks | Energy differences, gradients, convergence against independent calculations and ensemble-level uncertainty |
