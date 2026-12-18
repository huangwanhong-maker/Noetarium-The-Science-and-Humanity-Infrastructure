# Shape, response and motion

*Computational methods and literature survey · 18 December 2026*

A curvature, an excitation energy and a change in a cell boundary each depend on choices of representation. The practical question is which changes preserve the result. The [experiments](gallery.md#67-shape-response-and-motion) start with small systems where an independent calculation is possible. The tables below identify the observable, the assumptions that determine its meaning, and a check that can expose a wrong implementation.

The [earlier survey](computational-mathematics-and-fields.md) covers polynomial ideals, arithmetic tensor geometry, discrete Morse reductions, complex geometry, open-system generators, gauge fields and astronomical observations. The [chemistry inventory](../domains/chemistry/theory/computational-chemistry.md) also covers electronic integrals, sampling, transport and bulk equilibria. Each linked implementation guide includes its numerical conventions or exact coefficient domain. Articles linked as research directions describe methods beyond the scope of the corresponding calculation. Recent arXiv manuscripts are identified by their preprint records.

## Chemistry

### Electronic states

| Scientific question | Calculation | How to check it |
|---|---|---|
| Where does absorption begin? | [Spin-adapted Tamm–Dancoff and time-dependent Hartree–Fock](../domains/molecular-science/response/response.md) give vertical energies, transition moments, frequency-dependent polarizability and a dispersion integral. | Compare singlet and triplet roots separately with PySCF. Check the static polarizability against perturbed electric fields. Inspect stability before interpreting an excitation. |
| Which vibrations carry intensity? | [Duschinsky rotation, Franck–Condon overlaps and Herzberg–Teller absorption](../domains/molecular-science/spectra/vibronic.md) include hot bands and missing probability. | Compare signed overlaps with Gauss–Hermite integrals and published factors for water. |
| Do a few occupations dominate? | [Active-space and selected configuration interaction](../domains/molecular-science/multireference/multireference.md) keep the same frozen core and orbital basis while varying the determinant space. | Compare with full diagonalization in that space. Track the variational energy separately from an estimated perturbative correction. |
| Would different orbitals change the answer? | [CASSCF](../domains/molecular-science/casscf/casscf.md) varies orbitals and coefficients, includes state averaging and reports entanglement diagnostics. | Compare the orbital derivative with finite rotations. Compare subspaces near a degeneracy where individual eigenvectors are arbitrary. |
| How large is the correlation correction? | [CCSD, perturbative triples, adjoint amplitudes and EOM-CCSD](../domains/molecular-science/coupled_cluster/coupled_cluster.md) use finite determinant exponentials. | Two electrons provide a full-CI limit for singles and doubles when the reference has nonzero overlap. Larger examples test triples and the non-Hermitian Jacobian independently. |

[Purvis and Bartlett](https://doi.org/10.1063/1.443164) give the classical coupled-cluster equations. A small determinant implementation can apply the similarity transform directly. It becomes expensive well before modern contraction libraries do. Two routes to larger problems raise different questions. [Stochastic tensor contraction](https://arxiv.org/abs/2602.17158) requires uncertainty estimates for sampled sums. [Learning active-space wavefunctions](https://arxiv.org/abs/2611.06779) requires consistent phases and orbital gauges across geometries. A comparison of total energies alone can miss an incorrect state assignment. A useful benchmark would include reduced densities and transition observables along a held-out curve.

### Dynamics and equilibria

| Quantity | Model | Independent check |
|---|---|---|
| Energy drift and heat exchange | [Nested reversible force groups and stochastic velocity rescaling](../domains/molecular-science/dynamics/respa.md) | Match an OpenMM trajectory at fixed force groups. Then vary the outer time step at fixed inner resolution to detect resonances. |
| Where does a nuclear packet go at an avoided crossing? | [Coupled diabatic surfaces, flux, scattering and absorption](../domains/molecular-science/quantum_dynamics/wavepackets.md) | Include channel speeds in the transmitted fractions. Check the complex amplitudes against a stationary solution and the dipole intensities against vibrational overlaps. |
| Nuclear level contributions to molecular free energies | [Periodic internal rotation and diatomic rovibration](../domains/molecular-science/thermochemistry/nuclear.md) | Check symmetry sectors against Mathieu values and radial levels against a finite-difference calculation. Remove the corresponding harmonic or rigid-rotor contribution before adding the new levels. |
| Equilibrium averages across several potentials | [Hamiltonian exchange](../domains/molecular-science/exchange/hamiltonian.md) alternates local trajectories with pair swaps or exact conditional permutations. | Compare every assignment probability with direct enumeration, then check harmonic equilibrium observables. |
| Free energy under a driven protocol | [Forward and reverse switching paths](../domains/molecular-science/exchange/switching.md) | Replay a time-reversed trajectory and its stochastic impulses. Check work, heat and the finite-step correction separately before estimating a free-energy difference. |
| Heat capacity and temperature at given enthalpy or entropy | [Ideal-gas composition response](../domains/molecular-science/thermochemistry/sensitivity.md) differentiates equilibrium at fixed elemental inventories. | Compare with Cantera at matched reference states and with a perturbed equilibrium. Check the element balance after differentiating it. |
| How is vapour distributed across particles? | [Volatility bins and transient size-dependent partitioning](../domains/chemistry/aerosol/partition.md) share a gas inventory. [Water uptake](../domains/chemistry/aerosol/activation.md) connects dry particles to activation. | Compare against a stiff reference integrator. Vary the particle radius at fixed mass and check total material across all sections. |
| Which minerals precipitate after mixing? | [Multicomponent speciation](../domains/chemistry/solutions/speciation.md) solves for free ions, aqueous complexes and the active minerals together. | Check charges and component balances against PHREEQC with exactly matched reactions. At the appearance of a phase, test both sides before interpreting a local derivative. |
| Buffer capacity and endpoint dose | [Titration](../domains/chemistry/solutions/titration.md) distinguishes dilution, activity corrections and a fixed neutral carbon reservoir. | Match freshwater cases to PyCO2SYS with the same equilibrium constants. Check Davies derivatives separately by perturbation. |

At an interface, [charge regulation](../domains/chemistry/solutions/interface.md) couples site protonation to the potential drop in the compact and diffuse layers. Separate the imposed electronic charge from the charge of all bound groups when differentiating the potential. An independent collocation solution checks the profile through the liquid and both capacitances. A [finite slit](../domains/chemistry/solutions/confinement.md) adds force per area between two walls and a capacitance matrix. Compare the nonlinear solution with the Donnan approximation as the gap narrows. Both models assume a reservoir with unchanging bulk composition.

[Poisson–Nernst–Planck transport](../domains/chemistry/solutions/transport.md) couples the time-dependent electric field to ionic fluxes. Compare the steady reversal voltage with a boundary-value solution. During charging, sum displacement and conduction currents before testing current continuity. [Channel impedance](../domains/chemistry/solutions/impedance.md) linearizes the same equations about a stationary solution and tests the complex current against a separate boundary-value calculation. The ideal channel model assumes constant species diffusivities.

The [reversible factorization of Tuckerman et al.](https://doi.org/10.1063/1.463137) permits splitting by cost. A [learned correction](https://doi.org/10.1021/acs.jpcb.5c05255) can move cost to the slow step. The short-range residual can still be stiff. A second issue appears when differentiating through [phase equilibria](https://arxiv.org/abs/2603.11249). The supplied gas Jacobian assumes a fixed set of active species in one phase. At the onset of a new phase, compare one-sided responses and recheck phase stability before using that derivative.

## Physics

The [criticality survey](criticality-and-observation.md) connects finite systems, noisy sensors and recorded transitions. It includes an evaluation protocol for early warnings.

| Problem | Implemented representation | A useful falsification test |
|---|---|---|
| Entanglement after a quench | [Matrix product states and local gate evolution](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/quantum/matrix_product.md) on pure, open-ended qubit chains | At fixed time step increase the retained rank. At fixed rank refine the time step. Compare both limits with the dense register. |
| Quadratic bosonic dynamics | [Gaussian states, channels, conditioning and two-time correlations](https://github.com/huangwanhong-maker/physis/blob/62961d8cdbb2122d9d275776cf36b92110efb561/quantum/gaussian.md) | Compare covariances with direct integration and a Lyapunov solve. Compare an ordered correlation with a finite Fock basis as the cutoff increases. |
| Continuous readout and feedback | [Gaussian filtering, likelihoods and optimal control](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/quantum/gaussian_monitoring.md) distinguish integrated detector exposures from the full record. | Recover conditional current moments independently in a truncated oscillator basis and verify the control cost. |
| What can a finite detector record tell us? | [Counting and weak measurement with feedback](https://github.com/huangwanhong-maker/physis/blob/4c386528500caccc9a6d2a35b87f55c695fa91a8/quantum/records.md) include saturation, missed detections, retrodiction and rare-event ensembles. | Enumerate short records before sampling longer ones. Compare count bins against the tilted generator and refine the weak measurement step. |
| Which quantum decay rates are visible to a counter? | [Ordered current correlations, sampled spectra and long-time cumulants](https://github.com/huangwanhong-maker/physis/blob/b6b1f6439318cba6a3af72a96685acc31e2bd998/quantum/currents.md) with signed marks and correlated reports | Compare resolved contacts and a conserved difference current. Test aliasing with a frequency sum and check high derivatives by contour integration. |
| Structured thermal reservoirs | [Hierarchical equations of motion](https://github.com/huangwanhong-maker/physis/blob/fa65ee2e256e53021b111a3766f2deeb1d7a63e1/quantum/heom.md) for finite exponential expansions of independent Gaussian bath correlations | Increase the number of poles and hierarchy depth separately. Compare an ordered two-time correlation against a truncated oscillator, then vary its cutoff. |
| Memory in an open system | [Intervention sequences, process tensors and transfer tensors](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/quantum/process_tensor.md) with a finite retained environment | Swap the state into the memory, reset the system and swap back. An unperturbed trajectory alone cannot settle what a reset does. |
| Charge and magnetic flux | [Discrete Maxwell fields](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/electromagnetism/maxwell.md) on oriented cells | Check boundary identities and charge continuity separately from energy and wave speed. A stable time step need not give the correct phase. |
| Random spacetime geometry | [Causal triangulations of a 1+1 dimensional cylinder](https://github.com/huangwanhong-maker/physis/blob/0eb1063ac2c4e6febf0f8cc18968bd4d49d9ce97/quantum_gravity/causal_triangulation.md) | Sum over the length at an intermediate slice, compare with the full transfer and test sampled length covariances and continuum scaling. |
| Which spatial disturbances grow? | [Diffusion modes, transient gain, stochastic forcing and integrated exposures](../foundations/klimax/fluctuations/) | An average across sites can be blind to the leading mode. |
| Persistence in partially observed experiments | [Positive-lag regression and trial uncertainty](../foundations/klimax/criticality/relaxation.md) | Remove shared time effects in synchronized repeated measurements. A small regression error can coexist with a large bias from the common drive. |
| A path across an image or periodic lattice | [Site percolation and winding sectors](../foundations/klimax/criticality/percolation.md) with ties, masks and Monte Carlo uncertainty | Reverse the insertion order on the matching lattice. Check sensitivity to the neighborhood and box size. |
| What activity persists among surviving runs? | [Quasistationary distributions and conditional paths](../foundations/klimax/criticality/activity.md) on periodic rings | Check extinction flux, conditional lifetimes and the difference between late snapshots and interior occupation. |
| How does the detection threshold affect bursts? | [Censored events, conditioned shapes and power-law comparisons](../foundations/klimax/criticality/bursts.md) | Refit every bootstrap sample, vary the bin width and measure predictive accuracy in later years. |
| Which asymmetries survive a noisy detector? | [Time reversal of recorded words](../foundations/klimax/criticality/reversal.md) including state and readout parity | Compare hidden and observed path divergences. Calibrate a search across lags by reversing whole blocks. |
| A transition in a finite box | [Joint densities, reweighting and Binder intersections](../foundations/klimax/criticality/) at fixed shape and boundary conditions | Recover the partition sum independently with a row transfer matrix. Test sensitivity to size, sample overlap and block length separately. |
| Matter on a fluctuating cylinder | [Fixed-area triangulations and Ising spins](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/quantum_gravity/fixed_area.md) distinguish quenched and annealed averages. | Enumerate every spin configuration on tiny strips and recover the zero-coupling count. |
| Lattice fermions | [Wilson–Dirac operator](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/gauge/wilson_fermion.md) and [two-flavour hybrid Monte Carlo](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/gauge/pseudofermion.md) on small four-dimensional lattices | Apply independent local gauge transformations. Compare the action derivative with a link perturbation, then reverse the proposal. |
| Landau damping and gravitational growth | [Vlasov–Poisson dynamics](https://github.com/huangwanhong-maker/physis/blob/f1a5f31f6dade9a857093f4a3b879fbda288b850/continuum/vlasov_poisson.md) with one spatial and one velocity coordinate | Compare the early weak mode with the independently solved dispersion relation. Refine the velocity grid and move its boundary before interpreting a late revival. |
| Redshift and line ratios from a galaxy spectrum | [Blended emission lines, instrumental broadening and joint searches](../domains/astronomy/emission_lines/) | Check competing identifications and repeat the whole grid search under a continuum-only null. Weak lines can depend on stellar absorption. |
| Velocities inside a spherical galaxy | [Eddington and Osipkov–Merritt inversion](../domains/astronomy/stellar_dynamics/distribution.md) | Recover the tracer density and Jeans moments by integration. Compare anisotropic distributions with galpy, and reject models with negative phase-space density. |
| A camera pixel in a curved spacetime | [Null geodesics, transported screens and angular maps](https://github.com/huangwanhong-maker/physis/blob/2d1d8eba9652ddf8c55aae000d789c7cdd07177b/radiation/geodesic_transfer.md) | Compare Kerr endpoints and Stokes components with independent ODE integration. The angular map can also be checked by tracing neighboring pixels. |
| Light emerging from moving matter | [Polarized transfer](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/radiation/polarized_transfer.md) through homogeneous segments at the local frequency | Propagate a thermal spectrum through a redshift, then test the coupled Stokes equation against an independent ordinary differential equation solver. |

The [original time-evolving block decimation work](https://arxiv.org/abs/quant-ph/0310089) exploits low entanglement. Related factorizations compress different indices in [time-invariant process tensors](https://arxiv.org/abs/2603.06840) and in [spectral phase-space dynamics](https://arxiv.org/abs/2602.13092). Their error criteria differ. Positivity and causal normalization matter for an intervention sequence. Velocity moments and field energy matter for a kinetic distribution. In lattice calculations, a [gauge-equivariant learned preconditioner](https://arxiv.org/abs/2602.23840) could accelerate linear solves. It would need tests of true residuals, molecular-dynamics reversibility and accepted ensemble averages on new configurations.

## Algebra and topology

Slide a parabola up through a circle. Two double contacts can split into four real intersections, or disappear from the real plane as the shift is reversed. The quotient length stays four. [The first experiment](gallery.md#671-circles-and-parabolas) shows what changes at a tangency.

| Object | Implemented operation | Evidence to retain |
|---|---|---|
| A finite rational polynomial system | [Order conversion, trace signatures, separating elements and exact sign determination](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/finite_schemes.md) | Reduce the original equations in the new representation. Keep multiplicities in the full quotient when branching data matter. |
| A rational linear operator | [Smith form over ℚ[x], invariant factors, rational similarity and Jordan–Chevalley decomposition](https://github.com/huangwanhong-maker/morphe/blob/8f5af1b560c0459a955d994d5a3b21483fb3a321/algebra/canonical_forms.md) | Multiply the certificates in the original basis. Distinguish operators with identical characteristic and minimal polynomials. |
| What survives tensoring or dualizing a resolution? | [Graded Tor, internal Ext and extension classes](https://github.com/huangwanhong-maker/morphe/blob/3f64eba3b2e46730b1265ae60e1a725d82ca27db/algebra/derived.md) over a rational polynomial ring, with cycle representatives, comparison homotopies and induced maps | Reconstruct a short exact sequence from its class. Check the splitting and the two connecting sequences. Compare finite-length invariants with Singular. |
| Generators and their higher relations | [Free polynomial modules and minimal graded resolutions](https://github.com/huangwanhong-maker/morphe/blob/f64b10dce962df5938636ee3128fd5172e0c252f/algebra/resolutions.md) with exact witnesses | Check image equals kernel at each stage. Cross-check graded ranks on monomial ideals using independent multigraded Taylor strands. |
| A lattice of integral relations | [Hermite reduction, integral solves, intersections and presented groups](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/integer_modules.md) | Reapply the transformation or lift to the original matrix. A rational solution can miss a divisibility obstruction. |
| Words in a presented group or monoid | [Shortlex completion and growth](https://github.com/huangwanhong-maker/morphe/blob/63eaa64080cb2806a72a87f793cb63b1c56cf6e5/algebra/rewriting.md) | Verify each rule against its derivation, check every critical overlap, then count irreducible words with an automaton. |
| A subgroup specified by words | [Finite-index enumeration, a presentation for the subgroup and the cellular cover](https://github.com/huangwanhong-maker/morphe/blob/59615ae900bffdfbf4114498b5523f7f2de280ca/algebra/cosets.md) | Replay forced identifications and compare the subgroup abelianization with first homology calculated from lifted cell boundaries. |
| Which cohomology classes multiply or lift to larger coefficient rings? | [Bockstein maps, triple Massey products and persistent products by degree](https://github.com/huangwanhong-maker/morphe/blob/7bb5b9b41c168ba30e3b1066f530c4c8232cdb73/topology/operations.md) | Verify primitive certificates, track the whole coset of possible answers and distinguish a zero result from an undefined product. |
| Connected sets, loops and cavities in masked grids | [Oriented cubical filtrations and exact bottleneck distances](https://github.com/huangwanhong-maker/morphe/blob/8253efb4f3cbc98e9a3db56536a381ab55621d12/topology/cubical.md) on open and periodic lattices | A deleted centre and a late centre differ at the last stage. Check the matching at the stated cost and the obstruction to any smaller cost. |
| Objects appearing and disappearing in a sequence of observations | [Zigzag intervals and homology maps](https://github.com/huangwanhong-maker/morphe/blob/8f9df6732435751f6f89c697c0279148121caa09/topology/zigzag.md) over the binary field, with grid ranks and local Koszul Betti numbers for two parameters | Transport every representative through forward and reversed arrows. Ranks determine a path barcode but do not classify a general grid. |
| A morphism of cellular chains | [Induced maps, integral fillings, mapping cones and homotopies](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/chain_maps.md) | Replay $dH+Hd=f-g$ in every degree. Compare cones of maps inducing the same homology maps. |
| A plane or multivector in a general frame | [Exterior products, Plücker coordinates, Clifford multiplication and Hodge duality](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/exterior.md) | Check the metric anticommutator on a nonorthogonal frame. Reconstruct the wedge factors and verify that they reproduce the given blade. |

Dense quotient actions make small examples transparent. [Sparse FGLM](https://arxiv.org/abs/1304.1238) and [recent rational univariate representation algorithms](https://arxiv.org/abs/2607.06397) address the cost of conversion. A scalable version should still check the returned equations independently and separate a nonreduced local algebra from its underlying point. In topology, [image persistence](https://arxiv.org/abs/2201.04170) and [matrix algebra of persistence modules](https://arxiv.org/abs/2608.18517) track maps across filtrations. A sequence of independently reduced integer presentations loses that information unless the transition maps are carried along.

## Geometry

| Input | Output | Where the interpretation can fail |
|---|---|---|
| An oriented triangle mesh | [Intrinsic areas, curvature and heat distances](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/surface_geometry.md) | Local angles depend on element quality. Refine the mesh and check the integrated defect before interpreting pointwise curvature. |
| Forms on a triangulated surface | [Whitney masses, absolute and relative complexes and spectra](https://github.com/huangwanhong-maker/physis/blob/d4bc0a41eec9db43fa0c831b332e2750b6e929c0/geometry/whitney.md) | Compare harmonic dimensions with the boundary convention and reconstruct every component of a Hodge splitting in the mass metric. |
| Tangent data at selected vertices | [Vector heat transport](https://github.com/huangwanhong-maker/physis/blob/d4bc0a41eec9db43fa0c831b332e2750b6e929c0/geometry/vector_heat.md) on nonnegative cotangent weights | Rotate local frames and vary diffusion time along with resolution. Fixed time in units of squared edge length need not converge monotonically. |
| A disk with a prescribed or free boundary | [Harmonic and least-squares conformal charts](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/parameterization.md) | Inspect both signed face area and the mapped boundary. Positive local orientation alone can hide a multiple cover. |
| Complex analysis on a flat torus | [Weierstrass functions, modular invariants and the periodic Green kernel](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/geometry/flat_torus.md) | Check independent theta derivatives and recover the different critical points of square and hexagonal lattices. |
| A closed oriented surface with handles | [Integer periods, harmonic forms and torus coordinates](https://github.com/huangwanhong-maker/physis/blob/62961d8cdbb2122d9d275776cf36b92110efb561/geometry/periods.md) | Check a dual integral basis, the signed wedge pairing and the change of modulus under a new pair of loops. |
| Several interacting handles | [Symplectic markings, period matrices, Abel integrals and Riemann theta derivatives](https://github.com/huangwanhong-maker/physis/blob/99642e725436b726beb5508ac420c346e9cf6f31/geometry/jacobian.md) | Change the integral marking, compare with a dense generalized eigensolve and check theta derivatives against high precision sums. Bounds on omitted lattice terms do not cover roundoff. |
| A target curvature distribution | [Vertex scaling, tangent circles and planar development](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/uniformization.md) | Check the total curvature constraint, triangle inequalities and any residual holonomy before using a layout. The triangulation stays fixed. |
| Points and tangents in a space of negative curvature | [Poincaré ball](https://github.com/huangwanhong-maker/physis/blob/2564cf459f81704c30ab29fb1604417b478b9d90/geometry/hyperbolic.md) with an explicit curvature radius | Compare with the hyperboloid model. Distinguish coordinate speeds from lengths in the metric. |
| A smooth chart, a ray and a screen | [Jacobi fields, parallel frames and optical distances](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/jacobi.md) | Compare neighboring geodesics. A zero transverse determinant at a caustic is physical. Track the sign change. |
| Two points and a proposed branch | [Geodesic shooting and endpoint derivatives](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/geodesic_shooting.md) | Check forward integration and the condition of the exponential differential. A converged branch may have a shorter competitor. |

[The heat method](https://www.cs.cmu.edu/~kmcrane/Projects/HeatMethod/) extracts a scalar distance field. [iLogMap](https://arxiv.org/abs/2609.10503) seeks polar coordinates with direction information. Both a direction and its ambiguity near the cut locus matter for transport. [Recent discrete uniformization theory](https://arxiv.org/abs/2608.22491) treats substantially broader classes of surfaces than the finite fixed connectivity solver. In spacetime, [nonlinear lensing calculations](https://arxiv.org/abs/2603.24179) motivate retaining the transported screen, local frequency and neighboring-ray map separately. They are different observables even when evaluated along the same ray.

## Biology

| Measurement | Model | Independent check |
|---|---|---|
| Changes of area and adjacency in a planar cell sheet | [Vertex mechanics](../domains/developmental-biology/tissues/) with fixed-connectivity derivatives, neighbor exchange and division | Differentiate energies along a displacement, check zero modes and audit every vertex link after a topological event. |
| Variation among planar landmark sets | [Kendall shape space](../domains/developmental-biology/growth/) with intrinsic mean, transport, tangent principal components and size regression | Translate, rotate and rescale a specimen. Compare its aligned coordinates with a real singular value decomposition. |
| Left–right differences in a whole specimen | [Bilateral symmetry](../domains/developmental-biology/growth/bilateral.md) separates individual, directional and replicate effects. | Reverse every specimen and check all variance estimates. Compare the directional test to exhaustive sign enumeration. |
| How quickly a landmark configuration changes | [Geodesic regression](../domains/developmental-biology/growth/trajectory.md) fits a short arc at irregular ages. | Test all curvature directions and compare the fitted path for triangles with a separate great-circle optimization. |
| Change of shape between corresponding points | [Thin-plate spline deformation and strain](../domains/developmental-biology/growth/deformation.md) | Compare exact and smoothed maps against SciPy, refit after leaving out each point, and flag local folds before interpreting the stretches. |
| A closed plant outline with no point correspondences | [Elliptic Fourier analysis](../domains/developmental-biology/growth/outlines.md) | Check contour coefficients against PyEFD and reconstruction error by quadrature. Keep anatomical asymmetry distinct from alignment for comparing shapes. |
| A branching plant or spiral flower head | [Parallel rewriting, 3D growth, primordium insertion and packing](../domains/developmental-biology/botany/) | Compare generated symbols with exact substitution counts. Check equal-area bands and finite packing distances independently of the spiral construction. |
| A continuous trait on a rooted tree | [Brownian and Ornstein–Uhlenbeck conditioning, bridges, contrasts and regression](../domains/evolution/phylogeny/comparative.md) | Compare the linear-time tree calculation with dense Gaussian conditioning. Distinguish absence of a measurement from a measurement with zero error. |

The [classical vertex model literature](https://pmc.ncbi.nlm.nih.gov/articles/PMC4052277/) connects local mechanical parameters to packing. [VertAX](https://arxiv.org/abs/2604.06896) explores differentiable parameter inference. Testing such an inference method requires tracking where the contact graph changes. A derivative taken within one contact graph cannot determine the jump between graphs.

[Klingenberg's treatment of allometry](https://pmc.ncbi.nlm.nih.gov/articles/PMC4896994/) motivates retaining centroid size separately. When evaluating predictions, fit the alignment and principal axes using training specimens and project held-out specimens into that frame. [Recent work on Procrustes contamination](https://arxiv.org/abs/2601.18448) examines this distinction. For comparative inference, the current model assumes a supplied tree and process parameters. [Continuous stochastic character mapping](https://doi.org/10.1093/sysbio/syag031) targets whole histories. [Reticulate comparative models](https://doi.org/10.1093/sysbio/syag064) relax the unique-parent assumption. A collection of marginal estimates does not provide either extension.

## Reproduce the calculations

Initialize the submodules at the revisions recorded by the checkout. Use Node.js, CMake, a C++20 compiler and the Lean version specified in `formal/lean/lean-toolchain`. From the repository root run

```sh
node development/tools/check-field-methods.mjs --offline --lean
```

The [runner](../development/tools/check-field-methods.mjs) builds selected programs, runs CTest and optionally audits the [formal identities and certificates](../formal/lean/Noetarium/Mathematics/README.md). Omit `--lean` for C++ alone. Offline mode supplies an empty cache to tests with optional external data. Omit `--offline` after following the individual reference instructions to include cached comparisons. Use `--verbose` to see residuals and skipped references. The first Lean module proves that even and odd components of paired measurements are orthogonal and that centering each row partitions its sum of squares. It also proves that the cone differential squares to zero and that a homotopy gives an invertible change of cone coordinates. It also proves the four-dimensional Plücker relation and its converse on the chart with invertible first coordinate, and a Gauss residual identity assuming exact continuity and divergence of curl equal to zero.

[Word certificates](../formal/lean/Noetarium/Mathematics/WordCertificates.lean) connect overlap checks and shortlex reduction to equality under the original presentation. [Replica assignments](../formal/lean/Noetarium/Mathematics/ExchangeCertificates.lean) give a permanent recurrence and detailed balance. [Conditional moments](../formal/lean/Noetarium/Mathematics/ReadoutCertificates.lean) show when sequential readouts agree with joint conditioning. [Time reversal](../formal/lean/Noetarium/Mathematics/ReversalCertificates.lean) proves variation contraction for rational sensor channels and the sign identities behind whole-record comparisons. The audit rejects unfinished proofs and additional axioms. Each numerical implementation still needs its own independent checks.

[Gallery source for plates 14–19](gallery-experiments/forms.cpp), [plates 20–25](gallery-experiments/patterns.cpp), [plates 26–27](gallery-experiments/resonance.cpp) and [rendering instructions](gallery-experiments/README.md) reproduce the figures. They use synthetic examples and published model parameters. A new physical or biological interpretation requires its own calibration and uncertainty analysis.

## Verification record

On 18 December 2026 the [tested revision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/d21e86aa7782e23db990e01a1105dbc1cf2f454f) pinned [Morphe](https://github.com/huangwanhong-maker/morphe/tree/8f5af1b560c0459a955d994d5a3b21483fb3a321) and [Physis](https://github.com/huangwanhong-maker/physis/tree/2564cf459f81704c30ab29fb1604417b478b9d90). The selected C++ programs passed in both modes with GCC 14.2 and Clang 20.1. Each compiler reported the same per-program counts. Counts below distinguish individual assertions from executable programs. The broad suite includes the focused programs.

| Project | Focused programs | Empty cache checks | With references | All CTest programs |
|---|---:|---:|---:|---:|
| Morphe | 16 | 714 | 714 | 65 |
| Physis | 28 | 1,322 | 1,322 | 165 |
| Astronomy | 3 | 153 | 167 | 51 |
| Astrochemistry | 0 | — | — | 2 |
| Genomics | 1 | 16 | 23 | 99 |
| Evolution | 2 | 112 | 112 | 27 |
| Chemistry | 5 | 252 | 289 | 9 |
| Molecular science | 13 | 939 | 1,192 | 29 |
| Developmental biology | 7 | 409 | 409 | 7 |
| **Total** | **75** | **3,917** | **4,228** | **454** |

The broader regression used GCC, CMake 3.31.6 and Ninja with `-O1 -DNDEBUG`. We built and ran all nine projects, repeated the affected suites after numerical fixes, and checked that the remaining builds were up to date. Lean 4.36 checked 72 named public theorems across four modules plus 13 examples. The audit count also includes automatically generated declarations. All fourteen figures in [section 67](gallery.md#67-shape-response-and-motion) reproduced byte for byte with the same rendering environment.

### Additional reference calculations

An empty cache leaves the algebraic identities, finite differences, selected published constants and synthetic problems active. The [earlier reference instructions](computational-mathematics-and-fields.md#9-reproducing-the-checks) cover astronomical observations, reference sizes, polarization and factorization. The additional generators below use the default ignored `data/cache` directory and require NumPy and the indicated packages. The listed versions identify the comparisons in this run. Separate Python environments can be used for each group.

| Optional reference programs, run with Python from the repository root | Package used | Quantities compared |
|---|---|---|
| [Response](../domains/molecular-science/response/tests/fixtures/reference.py), [multireference](../domains/molecular-science/multireference/tests/fixtures/reference.py), [CASSCF](../domains/molecular-science/casscf/tests/fixtures/reference.py), [coupled cluster](../domains/molecular-science/coupled_cluster/tests/fixtures/reference.py) | PySCF 2.15.1 and SciPy | Excitation energies, oscillator strengths, occupations, relaxed orbitals, densities and correlation energies |
| [Multiple time steps](../domains/molecular-science/dynamics/tests/fixtures/respa.py), [switching](../domains/molecular-science/exchange/tests/fixtures/switching.py) | OpenMM 8.6.1 and PyMBAR 4.0.3 | Propagation, protocol work and forward/reverse free energy |
| [Titration](../domains/chemistry/solutions/tests/fixtures/titration.py) | PyCO2SYS 1.8.3.4 | Freshwater carbonate reference |
| [Interface](../domains/chemistry/solutions/tests/fixtures/interface.py), [slit](../domains/chemistry/solutions/tests/fixtures/confinement.py), [transport](../domains/chemistry/solutions/tests/fixtures/transport.py), [impedance](../domains/chemistry/solutions/tests/fixtures/impedance.py) | SciPy 1.18.1 | Independent continuum boundary-value and time-dependent solutions |

After generating the desired tables, run `node development/tools/check-field-methods.mjs --verbose`. Inspect the comparison messages for skipped references. For example, the four PySCF programs above add 125 checks to the empty-cache baseline. A run without those tables can still pass the internal tests.

### Broader regression

Use separate build directories for the standalone projects. This shell loop repeats the full CTest selection on a Linux system with the dependencies and optional reference files available. It can take considerably longer than the focused run. The counts are a record of this revision and can change when more checks are registered.

```sh
set -eu
export TMPDIR="$PWD/build/regression/tmp"
mkdir -p "$TMPDIR"
for project in foundations/morphe foundations/physis \
    domains/astronomy domains/astrochemistry domains/genomics domains/evolution \
    domains/chemistry domains/molecular-science domains/developmental-biology
do
  out="build/regression/${project##*/}"
  cmake -S "$project" -B "$out" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"
  cmake --build "$out" --parallel 2
  ctest --test-dir "$out" --parallel 2 --no-tests=error --output-on-failure
done
```
