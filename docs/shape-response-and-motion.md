# Shape, response and motion

*Computational methods and literature survey · 18 December 2026*

A curvature, an excitation energy and a change in a cell boundary each depend on choices of representation. The practical question is which changes preserve the result. The [six experiments](gallery.md#67-shape-response-and-motion) start with small systems where an independent calculation is possible. The tables below identify the observable, the assumptions that determine its meaning, and a check that can expose a wrong implementation.

The [earlier survey](computational-mathematics-and-fields.md) covers polynomial ideals, arithmetic tensor geometry, discrete Morse reductions, complex geometry, open-system generators, gauge fields and astronomical observations. The [chemistry inventory](../domains/chemistry/theory/computational-chemistry.md) also covers electronic integrals, sampling, transport and bulk equilibria. Each linked implementation guide includes its numerical conventions or exact coefficient domain. Articles linked as research directions describe methods beyond the scope of the corresponding calculation. Recent arXiv manuscripts are identified by their preprint records.

## Chemistry

### Electronic states

| Scientific question | Calculation | How to check it |
|---|---|---|
| Where does absorption begin? | [Spin-adapted Tamm–Dancoff and time-dependent Hartree–Fock](../domains/molecular-science/response/response.md) give vertical energies, transition moments, frequency-dependent polarizability and a dispersion integral. | Compare singlet and triplet roots separately with PySCF. Check the static polarizability against perturbed electric fields. Inspect stability before interpreting an excitation. |
| Do a few occupations dominate? | [Active-space and selected configuration interaction](../domains/molecular-science/multireference/multireference.md) keep the same frozen core and orbital basis while varying the determinant space. | Compare with full diagonalization in that space. Track the variational energy separately from an estimated perturbative correction. |
| Would different orbitals change the answer? | [CASSCF](../domains/molecular-science/casscf/casscf.md) varies orbitals and coefficients, includes state averaging and reports entanglement diagnostics. | Compare the orbital derivative with finite rotations. Compare subspaces near a degeneracy where individual eigenvectors are arbitrary. |
| How large is the correlation correction? | [CCSD, perturbative triples, adjoint amplitudes and EOM-CCSD](../domains/molecular-science/coupled_cluster/coupled_cluster.md) use finite determinant exponentials. | Two electrons provide a full-CI limit for singles and doubles when the reference has nonzero overlap. Larger examples test triples and the non-Hermitian Jacobian independently. |

[Purvis and Bartlett](https://doi.org/10.1063/1.443164) give the classical coupled-cluster equations. A small determinant implementation can apply the similarity transform directly. It becomes expensive well before modern contraction libraries do. Two routes to larger problems raise different questions. [Stochastic tensor contraction](https://arxiv.org/abs/2602.17158) requires uncertainty estimates for sampled sums. [Learning active-space wavefunctions](https://arxiv.org/abs/2611.06779) requires consistent phases and orbital gauges across geometries. A comparison of total energies alone can miss an incorrect state assignment. A useful benchmark would include reduced densities and transition observables along a held-out curve.

### Dynamics and equilibria

| Quantity | Model | Independent check |
|---|---|---|
| Energy drift and heat exchange | [Nested reversible force groups and stochastic velocity rescaling](../domains/molecular-science/dynamics/respa.md) | Match an OpenMM trajectory at fixed force groups. Then vary the outer time step at fixed inner resolution to detect resonances. |
| Heat capacity and temperature at given enthalpy or entropy | [Ideal-gas composition response](../domains/molecular-science/thermochemistry/sensitivity.md) differentiates equilibrium at fixed elemental inventories. | Compare with Cantera at matched reference states and with a perturbed equilibrium. Check the element balance after differentiating it. |
| Buffer capacity and endpoint dose | [Titration](../domains/chemistry/solutions/titration.md) distinguishes dilution, activity corrections and a fixed neutral carbon reservoir. | Match freshwater cases to PyCO2SYS with the same equilibrium constants. Check Davies derivatives separately by perturbation. |

At an interface, [charge regulation](../domains/chemistry/solutions/interface.md) couples site protonation to the potential drop in the compact and diffuse layers. Separate the imposed electronic charge from the charge of all bound groups when differentiating the potential. An independent collocation solution checks the profile through the liquid and both capacitances. A [finite slit](../domains/chemistry/solutions/confinement.md) adds force per area between two walls and a capacitance matrix. Compare the nonlinear solution with the Donnan approximation as the gap narrows. Both models assume a reservoir with unchanging bulk composition.

[Poisson–Nernst–Planck transport](../domains/chemistry/solutions/transport.md) couples the time-dependent electric field to ionic fluxes. Compare the steady reversal voltage with a boundary-value solution. During charging, sum displacement and conduction currents before testing current continuity. The ideal channel model assumes constant species diffusivities.

The [reversible factorization of Tuckerman et al.](https://doi.org/10.1063/1.463137) permits splitting by cost. A [learned correction](https://doi.org/10.1021/acs.jpcb.5c05255) can move cost to the slow step. The short-range residual can still be stiff. A second issue appears when differentiating through [phase equilibria](https://arxiv.org/abs/2603.11249). The supplied gas Jacobian assumes a fixed set of active species in one phase. At the onset of a new phase, compare one-sided responses and recheck phase stability before using that derivative.

## Physics

| Problem | Implemented representation | A useful falsification test |
|---|---|---|
| Entanglement after a quench | [Matrix product states and local gate evolution](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/quantum/matrix_product.md) on pure, open-ended qubit chains | At fixed time step increase the retained rank. At fixed rank refine the time step. Compare both limits with the dense register. |
| Quadratic bosonic dynamics | [Gaussian states, channels, conditioning and two-time correlations](https://github.com/huangwanhong-maker/physis/blob/62961d8cdbb2122d9d275776cf36b92110efb561/quantum/gaussian.md) | Compare covariances with direct integration and a Lyapunov solve. Compare an ordered correlation with a finite Fock basis as the cutoff increases. |
| Memory in an open system | [Intervention sequences, process tensors and transfer tensors](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/quantum/process_tensor.md) with a finite retained environment | Swap the state into the memory, reset the system and swap back. An unperturbed trajectory alone cannot settle what a reset does. |
| Charge and magnetic flux | [Discrete Maxwell fields](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/electromagnetism/maxwell.md) on oriented cells | Check boundary identities and charge continuity separately from energy and wave speed. A stable time step need not give the correct phase. |
| Lattice fermions | [Wilson–Dirac operator](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/gauge/wilson_fermion.md) and [two-flavour hybrid Monte Carlo](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/gauge/pseudofermion.md) on small four-dimensional lattices | Apply independent local gauge transformations. Compare the action derivative with a link perturbation, then reverse the proposal. |
| Landau damping and gravitational growth | [Vlasov–Poisson dynamics](https://github.com/huangwanhong-maker/physis/blob/f1a5f31f6dade9a857093f4a3b879fbda288b850/continuum/vlasov_poisson.md) with one spatial and one velocity coordinate | Compare the early weak mode with the independently solved dispersion relation. Refine the velocity grid and move its boundary before interpreting a late revival. |
| Velocities inside a spherical galaxy | [Eddington and Osipkov–Merritt inversion](../domains/astronomy/stellar_dynamics/distribution.md) | Recover the tracer density and Jeans moments by integration. Compare anisotropic distributions with galpy, and reject models with negative phase-space density. |
| A camera pixel in a curved spacetime | [Null geodesics, transported screens and angular maps](https://github.com/huangwanhong-maker/physis/blob/2d1d8eba9652ddf8c55aae000d789c7cdd07177b/radiation/geodesic_transfer.md) | Compare Kerr endpoints and Stokes components with independent ODE integration. The angular map can also be checked by tracing neighboring pixels. |
| Light emerging from moving matter | [Polarized transfer](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/radiation/polarized_transfer.md) through homogeneous segments at the local frequency | Propagate a thermal spectrum through a redshift, then test the coupled Stokes equation against an independent ordinary differential equation solver. |

The [original time-evolving block decimation work](https://arxiv.org/abs/quant-ph/0310089) exploits low entanglement. Related factorizations compress different indices in [time-invariant process tensors](https://arxiv.org/abs/2603.06840) and in [spectral phase-space dynamics](https://arxiv.org/abs/2602.13092). Their error criteria differ. Positivity and causal normalization matter for an intervention sequence. Velocity moments and field energy matter for a kinetic distribution. In lattice calculations, a [gauge-equivariant learned preconditioner](https://arxiv.org/abs/2602.23840) could accelerate linear solves. It would need tests of true residuals, molecular-dynamics reversibility and accepted ensemble averages on new configurations.

## Algebra and topology

Slide a parabola up through a circle. Two double contacts can split into four real intersections, or disappear from the real plane as the shift is reversed. The quotient length stays four. [The first experiment](gallery.md#671-circles-and-parabolas) shows what changes at a tangency.

| Object | Implemented operation | Evidence to retain |
|---|---|---|
| A finite rational polynomial system | [Order conversion, trace signatures, separating elements and exact sign determination](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/finite_schemes.md) | Reduce the original equations in the new representation. Keep multiplicities in the full quotient when branching data matter. |
| A lattice of integral relations | [Hermite reduction, integral solves, intersections and presented groups](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/integer_modules.md) | Reapply the transformation or lift to the original matrix. A rational solution can miss a divisibility obstruction. |
| Words in a presented group or monoid | [Shortlex completion and growth](https://github.com/huangwanhong-maker/morphe/blob/63eaa64080cb2806a72a87f793cb63b1c56cf6e5/algebra/rewriting.md) | Verify each rule against its derivation, check every critical overlap, then count irreducible words with an automaton. |
| A subgroup specified by words | [Finite-index enumeration, a presentation for the subgroup and the cellular cover](https://github.com/huangwanhong-maker/morphe/blob/59615ae900bffdfbf4114498b5523f7f2de280ca/algebra/cosets.md) | Replay forced identifications and compare the subgroup abelianization with first homology calculated from lifted cell boundaries. |
| A morphism of cellular chains | [Induced maps, integral fillings, mapping cones and homotopies](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/chain_maps.md) | Replay $dH+Hd=f-g$ in every degree. Compare cones of maps inducing the same homology maps. |
| A plane or multivector in a general frame | [Exterior products, Plücker coordinates, Clifford multiplication and Hodge duality](https://github.com/huangwanhong-maker/morphe/blob/e1806905369cd1f96dd6827b4425f9b09fc63d9e/algebra/exterior.md) | Check the metric anticommutator on a nonorthogonal frame. Reconstruct the wedge factors and verify that they reproduce the given blade. |

Dense quotient actions make small examples transparent. [Sparse FGLM](https://arxiv.org/abs/1304.1238) and [recent rational univariate representation algorithms](https://arxiv.org/abs/2607.06397) address the cost of conversion. A scalable version should still check the returned equations independently and separate a nonreduced local algebra from its underlying point. In topology, [image persistence](https://arxiv.org/abs/2201.04170) and [matrix algebra of persistence modules](https://arxiv.org/abs/2608.18517) track maps across filtrations. A sequence of independently reduced integer presentations loses that information unless the transition maps are carried along.

## Geometry

| Input | Output | Where the interpretation can fail |
|---|---|---|
| An oriented triangle mesh | [Intrinsic areas, curvature and heat distances](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/surface_geometry.md) | Local angles depend on element quality. Refine the mesh and check the integrated defect before interpreting pointwise curvature. |
| A disk with a prescribed or free boundary | [Harmonic and least-squares conformal charts](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/parameterization.md) | Inspect both signed face area and the mapped boundary. Positive local orientation alone can hide a multiple cover. |
| A closed oriented surface with handles | [Integer periods, harmonic forms and torus coordinates](https://github.com/huangwanhong-maker/physis/blob/62961d8cdbb2122d9d275776cf36b92110efb561/geometry/periods.md) | Check a dual integral basis, the signed wedge pairing and the change of modulus under a new pair of loops. |
| A target curvature distribution | [Vertex scaling, tangent circles and planar development](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/uniformization.md) | Check the total curvature constraint, triangle inequalities and any residual holonomy before using a layout. The triangulation stays fixed. |
| Points and tangents in a space of negative curvature | [Poincaré ball](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/hyperbolic.md) with an explicit curvature radius | Compare with the hyperboloid model. Distinguish coordinate speeds from lengths in the metric. |
| A smooth chart, a ray and a screen | [Jacobi fields, parallel frames and optical distances](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/jacobi.md) | Compare neighboring geodesics. A zero transverse determinant at a caustic is physical. Track the sign change. |
| Two points and a proposed branch | [Geodesic shooting and endpoint derivatives](https://github.com/huangwanhong-maker/physis/blob/77c88d3edb9dce7b96ed87889a173a36511addfe/geometry/geodesic_shooting.md) | Check forward integration and the condition of the exponential differential. A converged branch may have a shorter competitor. |

[The heat method](https://www.cs.cmu.edu/~kmcrane/Projects/HeatMethod/) extracts a scalar distance field. [iLogMap](https://arxiv.org/abs/2609.10503) seeks polar coordinates with direction information. Both a direction and its ambiguity near the cut locus matter for transport. [Recent discrete uniformization theory](https://arxiv.org/abs/2608.22491) treats substantially broader classes of surfaces than the finite fixed connectivity solver. In spacetime, [nonlinear lensing calculations](https://arxiv.org/abs/2603.24179) motivate retaining the transported screen, local frequency and neighboring-ray map separately. They are different observables even when evaluated along the same ray.

## Biology

| Measurement | Model | Independent check |
|---|---|---|
| Changes of area and adjacency in a planar cell sheet | [Vertex mechanics](../domains/developmental-biology/tissues/) with fixed-connectivity derivatives, neighbor exchange and division | Differentiate energies along a displacement, check zero modes and audit every vertex link after a topological event. |
| Variation among planar landmark sets | [Kendall shape space](../domains/developmental-biology/growth/) with intrinsic mean, transport, tangent principal components and size regression | Translate, rotate and rescale a specimen. Compare its aligned coordinates with a real singular value decomposition. |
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

The [runner](../development/tools/check-field-methods.mjs) builds selected programs, runs CTest and optionally audits the [formal identities](../formal/lean/Noetarium/Mathematics/FiniteCertificates.lean). Omit `--lean` for C++ alone. Offline mode supplies an empty cache to tests with optional external data. Omit `--offline` after following the individual reference instructions to include cached comparisons. Use `--verbose` to see residuals and skipped references. The Lean file proves that the cone differential squares to zero and that a homotopy gives an invertible change of cone coordinates. It also proves the four-dimensional Plücker relation and its converse on the chart with invertible first coordinate, and a Gauss residual identity assuming exact continuity and divergence of curl equal to zero. Each numerical implementation still needs the independent checks above.

[Gallery source](gallery-experiments/forms.cpp) and [rendering instructions](gallery.md#69-making-the-screenshots-and-figures) reproduce the figures. They use synthetic examples. A new physical or biological interpretation requires its own calibration and uncertainty analysis.
