# Computational chemistry from coordinates to observables

*Methods survey and implementation record · 18 December 2026*

Start with the quantity being compared. A molecular force field and an electronic solver can both give a number in kJ/mol for the same geometry. Subtracting those two numbers usually has no physical meaning. A comparison of **differences** for two conformers at fixed composition and consistent reference states can be useful. An equilibrium constant needs more information still.

[Calculate an energy](../examples/) · [Run the checks](../README.md) · [Inspect five experiments](../../../docs/gallery.md#64-computational-chemistry) · [Molecular library](../../molecular-science/)

The [continuation survey](../../../docs/chemistry-and-astronomy.md) covers chemistry waves 13–17, astronomical spectroscopy and the [astrochemistry bridge](../../astrochemistry/). It includes the 2026 literature and links to numerical comparisons.

[Shape, response and motion](../../../docs/shape-response-and-motion.md) continues with orbital relaxation, coupled cluster, response functions, multiple time steps, gas equilibrium derivatives and titration. The method tables below include these additions.

## 1. What was already here

The initial audit found a graph and grammar library in [molecular science](../../molecular-science/), with two test programs and 23 checks. It parsed SMILES, handled valence, charge and alternative Kekulé forms, and compared molecular graphs with an RDKit fixture. The grammar represented graphs as words of simplices. The [Chemistry Workbench](../../../applications/chemistry-workbench/) already used symmetry in structure generation. A graph by itself gives neither 3D coordinates nor a force field. Chirality marks in the initial parser are discarded. Preserve externally supplied stereochemistry when coordinates matter.

| Existing layer | What it contributes | How the new code uses it |
|---|---|---|
| [Calx](../../../foundations/calx/) | Linear algebra, quadrature, BFGS, integration, random streams, verification | Dense eigenproblems, minimization, stiff kinetics and comparisons. The fixed-size RATTLE solver independently checks a molecular step. |
| [Morphe](../../../foundations/morphe/) and [Syntaxis](../../../foundations/syntaxis/) | Molecular graph equivalence and grammar | The same atom and bond representation supplies π networks, mass balances and species in mechanisms. |
| [Physis](../../../foundations/physis/) | SI constants, generic mass action, reaction–diffusion, stochastic reaction networks, statistical mechanics and quantum models | The molecular library supplies molecular data, energies, reversible rate constants and forces. Generic reaction balance stays in Physis. |
| [Molecular science](../../molecular-science/) | Constitution and graph syntax | The new modules cover isolated molecules, periodic atomistic models, quantum energies, dynamics, thermal corrections and mechanisms. |
| [Chemistry](../) | Previously listed as a future field | New bulk models cover solutions, electrochemistry and phase separation. |

This review selects method families by observable and by what could invalidate a result. **Implemented** means a callable numerical model with checks. Methods in the comparison and research columns are candidates for other regimes. The literature section distinguishes published work from preprints. This is a targeted survey, without a claim of exhaustive bibliographic coverage.

## 2. Choose a calculation

| Desired result | First calculation here | What to control before interpreting it |
|---|---|---|
| Force at one geometry | [Classical field](../../molecular-science/mechanics/) or [Born–Oppenheimer surface](../../molecular-science/quantum_dynamics/) | Atom order, total charge, units, sign, derivative step, conservation of net force |
| Conformer energy difference | Relax **both** geometries using a common model, align, then compare energies | Stationarity, duplicate conformers, symmetry, dispersion and missing low minima |
| Binding or reaction energy | $\Delta E=\sum_i\nu_i E_i$ with positive product coefficients | Atom, charge and spin balance, consistent basis, basis-set superposition, relaxation and solvent |
| One harmonic spectrum | [Internal Hessian](../../molecular-science/geometry/) at a stationary geometry | Three translations and two or three rotations, sign of eigenvalues and step refinement |
| Thermal enthalpy or Gibbs change | [Ideal-gas partition functions](../../molecular-science/thermochemistry/) or a consistent set of fitted polynomials | Temperature, reference pressure, symmetry, multiplicity, low modes, standard states and zero-point convention |
| Equilibrium probability or potential of mean force | [Fixed windows and MBAR](../../molecular-science/sampling/) | Overlap, equilibration, measure and Jacobian, independent repeats, orthogonal slow coordinates |
| Diffusion coefficient | [Displacement slope and velocity integral](../../molecular-science/dynamics/) | Unwrapped coordinates, diffusive regime, thermostat, finite size, statistical uncertainty |
| Rate or mechanism | [Saddle search](../../molecular-science/pathways/), transition-state free energy, [reversible network](../../molecular-science/reactions/) | Basin connectivity, competing pathways, recrossing, standard concentration and stiffness |
| Bulk chemical potential | [Gas equilibrium](../../molecular-science/thermochemistry/), [aqueous activities](../solutions/) or [phase flash](../phases/) | Available species and phases, concentration scale, reference fugacity and stability |
| Cell voltage or current | [Electrochemical response](../electrochemistry/) | Reaction direction, activity quotient, reference electrode, diffusion and kinetic assumptions |

At the potential minimum, the electronic total includes internuclear repulsion. For a harmonic minimum use $E_0=E_{\rm el}+\tfrac12\sum_i h\nu_i$, then $H(T)=E_0+[H(T)-H(0)]$ and $G=H-TS$, with all terms on the same per-particle or molar basis. [NIST's thermochemistry guide](https://cccbdb.nist.gov/thermox.asp) describes these contributions. The supplied NASA7 fits already have enthalpy and entropy reference constants. Adding another electronic or zero-point energy to the fits would double count terms.

For particles the coordinate convention is nm, ps, dalton, kJ/mol. The electronic library uses bohr and hartree. Gas thermodynamics uses SI molar units and Pa, aqueous speciation uses mol/kg and electrochemistry uses activities relative to a standard state. Free-energy estimators work in reduced units. Explicit conversions are part of the calculation.

## 3. Methods by scientific problem

### 3.1 Structures and potential energies

| Family | Implemented here | Alternatives and discriminating checks |
|---|---|---|
| Chemical constitution | SMILES, valence, canonical Kekulé forms, molecular formulae and graph syntax | Stereochemical perception, tautomer and protonation states, atom maps and conformer-specific labels. Test known stereoisomer pairs. |
| Coordinates and shape | [XYZ, signed torsions, inertia and proper-rotation alignment](../../molecular-science/geometry/) | Distance geometry, internal-coordinate trees and symmetry-aware matching. Compare enantiomers and atom permutations separately. |
| Conformer search | Local Cartesian relaxation with analytical or numerical forces | Torsion sampling, basin hopping and [CREST-style ensembles](https://xtb-docs.readthedocs.io/en/latest/crestxmpl.html). Repeat from independent starts and deduplicate structures before summing populations. |
| Bonded energy | Harmonic stretches, bends and periodic torsions | Coupled internal coordinates, anharmonic potentials, improper torsions and parameter fitting. Check the actual convention for the factor of two and phase. |
| Pair interactions | [Lennard-Jones, point charges, exclusions and 1–4 scaling](../../molecular-science/mechanics/) | Buckingham, dispersion corrections, anisotropic multipoles and polarizable fields. Check mixing rules and dimer orientations against [reference conventions](https://docs.openmm.org/latest/userguide/theory/02_standard_forces.html). |
| Periodic sums | Orthorhombic minimum image, Verlet neighbour lists, smooth short-range switch, direct Ewald with self and pair corrections and [particle mesh Ewald](../../molecular-science/mesh/) | Fast multipole, slab and surface corrections. Converge lattice sums and cell-size dependence independently. |
| Chemical rearrangement | User-defined surfaces and explicit gas mechanisms | Variable bond order and [charge equilibration](https://docs.lammps.org/latest/fix_qeq.html) require compatible parametrization. A fixed list of harmonic bonds cannot describe bond breaking. |
| Data-fitted fields | [Invariant regression](../../molecular-science/learned/) on energies and force components with a bootstrap committee | Equivariant message passing, atomic cluster expansions and long-range charge models. Test forces, invariances, extrapolation and stability in trajectories. |

### 3.2 Electronic structure and quantum dynamics

| Family | Implemented here | Alternatives and discriminating checks |
|---|---|---|
| Graph orbitals | [Hückel model](../../molecular-science/electronic/) for a specified π graph | Semiempirical Hamiltonians and self-consistent tight binding. Treat graph eigenvalues as model orbital levels. |
| Basis and integrals | Gaussian s and p shells, STO-3G through neon and explicit compatible contractions | Polarization and diffuse shells, effective cores, screening, direct algorithms and larger auxiliary sets for [density fitting](https://pyscf.org/quickstart). Vary basis and compare fragmented and combined systems. |
| Mean field | Restricted and [unrestricted Hartree–Fock](../../molecular-science/open_shell/), analytic UHF forces, overlap treatment, Pulay extrapolation, populations, density and dipole | ROHF, occupation control and stability analysis. Check charge, electron count and multiple initial guesses. An SCF residual measures self-consistency. |
| Density functionals | [Restricted Kohn–Sham LDA](../../molecular-science/dft/) with atom-centred quadrature, exchange and PW92 or PZ81 correlation | [GGA, meta-GGA, hybrids and range separation](https://pyscf.org/user/dft.html), dispersion and nonlocal correlation. Test quadrature error separately from functional error. |
| Dynamic correlation | [Restricted MP2](https://pyscf.org/user/mp.html) and [UMP2](../../molecular-science/open_shell/), with optional frozen orbitals, [CCSD and perturbative triples](../../molecular-science/coupled_cluster/coupled_cluster.md) | Explicitly correlated and local pair methods. Compare with larger bases and inspect near-zero denominators. |
| Strong correlation | Two-electron singlets, [CASCI and selected CI](../../molecular-science/multireference/multireference.md), [state-averaged CASSCF](../../molecular-science/casscf/casscf.md) | DMRG, multireference perturbation and quantum Monte Carlo. Validate active orbitals over the whole dissociation path. |
| Excitation and response | [TDA, TDHF, absorption and dispersion](../../molecular-science/response/response.md), [EOM-CCSD](../../molecular-science/coupled_cluster/coupled_cluster.md) and harmonic nuclear frequencies | [TDDFT](https://pyscf.org/user/tddft.html), higher excitations and nonadiabatic couplings. Vertical and relaxed excitations answer different questions. |
| Periodic electrons | Classical periodic interactions only | Plane waves and Gaussian/plane-wave methods, pseudopotentials and [Brillouin zone sampling](https://manual.cp2k.org/trunk/methods/dft/k-points.html). Converge cutoff, cell and k-point meshes separately. |
| Electronic forces | [Centred derivatives on four electronic surfaces](../../molecular-science/quantum_dynamics/) and short adiabatic trajectories | Analytical gradients including basis response, electronic propagation, surface hopping and [polarizable embedding](https://pubs.aip.org/aip/aco/article/2/2/020903/3388078/Polarizable-embeddings-and-quantum-chemistry). Check electronic state continuity. |

### 3.3 Dynamics, sampling and inference

| Family | Implemented here | Alternatives and discriminating checks |
|---|---|---|
| Isolated motion | [Velocity Verlet](../../molecular-science/dynamics/), [multiple time steps](../../molecular-science/dynamics/respa.md) and energy/virial observations | Reversible reference propagators and symplectic higher order. Compare equal physical durations at several steps. |
| Constraints | Sparse RATTLE with position and velocity residuals | LINCS or analytical rigid water. Count independent constraints. Include constraint forces if reporting pressure. |
| Canonical sampling | Maxwell velocities, exact stochastic thermostat substep in [BAOAB](https://arxiv.org/abs/1304.3269), [stochastic velocity rescaling](../../molecular-science/dynamics/respa.md) | Nosé–Hoover chains. Compare kinetic distributions, configurational averages and relaxation times. |
| Pressure coupling | Atomic log-volume Monte Carlo moves | Anisotropic cells, molecule-based volume moves, extended systems. Check the volume measure and finite-system fluctuations. |
| Equilibrium structure and transport | Finite-N radial distributions, mean square displacement, velocity correlations and [vibrational and infrared spectra](../../molecular-science/spectra/) | Structure factors, Green–Kubo stress correlations and nonequilibrium response. Treat overlapping time origins as correlated. |
| Free energies | Thermodynamic integration, exponential averaging, BAR and [MBAR](https://arxiv.org/abs/0801.1426) with state overlap, [temperature replica exchange and block uncertainty](../../molecular-science/exchange/) | Soft-core alchemy, Hamiltonian exchange and nonequilibrium switching. Test cycle closure, both directions and sensitivity to excluded samples. |
| Rare events | Fixed harmonic umbrellas and [well-tempered metadynamics](https://doi.org/10.1103/PhysRevLett.100.020603) on a differentiable scalar variable | OPES, adaptive biasing force, weighted ensembles and transition path sampling. A projected barrier can miss slow orthogonal modes. |
| Quantum nuclei | [Path-integral Monte Carlo](../../molecular-science/sampling/) with staged bridges, atomic centroid translations and centroid-virial kinetic energy | Normal-mode path-integral dynamics, [PILE thermostats](https://manual.cp2k.org/trunk/CP2K_INPUT/MOTION/PINT/PILE.html) and ring-polymer approximations to dynamics. Test bead convergence against a harmonic limit. |
| Error assessment | Analytical limits, independent fixtures, grid refinement and held-out observations | Block averaging, integrated correlation times, replicated chains and calibrated prediction intervals. Weight-based effective sample size alone omits time correlation. |

### 3.4 Reactions, thermodynamics and bulk chemistry

| Family | Implemented here | Alternatives and discriminating checks |
|---|---|---|
| Stationary points | BFGS, mass-weighted internal Hessian, real and imaginary modes | Internal-coordinate trust regions, saddle following and anharmonic force constants. Check the number of unstable internal directions. |
| Reaction paths | [Improved tangent climbing-image NEB](../../molecular-science/pathways/) with saddle verification | Dimer, string, intrinsic reaction coordinate and free-energy strings. Follow the unstable direction to identify the connected minima. |
| Molecular thermochemistry | Translation, rigid rotation, harmonic vibrations, electronic levels, symmetry and zero-point energy | Hindered rotors, quasiharmonic treatment, conformer ensembles and anharmonicity. Low frequencies can dominate uncertain entropies. |
| Gas properties and equilibria | [NASA7 functions](https://cantera.org/3.1/reference/thermo/species-thermo.html) and [Gibbs equilibrium](../../molecular-science/thermochemistry/) under element balances with [composition derivatives, heat capacities and constrained temperature solves](../../molecular-science/thermochemistry/sensitivity.md) | Nonideal fugacities, phases and alternative species sets. Check stationarity, atom inventories and table validity ranges. |
| Reversible kinetics | Arrhenius laws, transition-state theory, molecular balance, detailed balance and stiff isothermal integration | Tunnelling and recrossing corrections, master equations, time-dependent energy balance and uncertainty propagation. Verify the pressure-to-concentration conversion. |
| Liquid–vapour equilibrium | [Peng–Robinson mixtures](../phases/), fugacities, stability trials, saturation and flash | Activity models, association and electrolyte equations of state. Compare both phase compositions, material balance and fugacity residuals. |
| Aqueous equilibria | [Polyprotic acids, charged buffers, water, Davies coefficients and a separate salt balance](../solutions/), [buffer response and titration](../solutions/titration.md) | Specific ion interaction, Pitzer models, complexes and multiple solids. Check electroneutrality and independent component conservation. |
| Electrochemical equilibrium | [Nernst potential](https://goldbook.iupac.org/terms/view/09068), Gibbs energy and logarithmic equilibrium constant | Interfacial solvation, explicit double layers and grand-canonical electronic structure. Check reference potentials and activity definitions. |
| Electrode kinetics and transport | [Reversible diffusion](../electrochemistry/) and [coupled finite-rate kinetics, resistance, capacitance and impedance](../electrochemistry/voltammetry.md) | Coupled Nernst–Planck transport, adsorption and film resistance. Verify potential-step and sweep limits independently. |

## 4. Research directions in 2025–26

These are literature findings. Each row suggests a specific comparison against the current code or a prerequisite for extending it. A promising result on one benchmark does not establish transfer to another system. Preprints are marked explicitly.

| Direction | What the method changes | What to measure here |
|---|---|---|
| Differentiable density functionals | [Learning with differentiable DFT](https://www.nature.com/articles/s42254-026-00948-3) and the [Skala model](https://microsoft.github.io/skala/model-card/skala-1.1.html) make the self-consistent electronic calculation part of the learning problem. A [December 2026 preprint](https://arxiv.org/abs/2612.20725) instead fits constrained, interpretable corrections from one-, two- and three-atom contributions. | Start with common basis, grids and data splits. Check densities, force continuity, dissociation and failed SCF cases alongside energy error. |
| Transferable wavefunctions | [A 2026 bond-breaking study](https://pubmed.ncbi.nlm.nih.gov/42764278/) explores transfer of a neural wavefunction across geometries. The [SATE preprint](https://arxiv.org/abs/2611.12002) combines spin adaptation, transferable neural wavefunctions and effective cores. | Compare entire curves and spin states. For H₂ separate the finite-basis CI limit from the physical dissociation energy. For Monte Carlo wavefunctions report statistical error and optimization variability. |
| Selecting configurations | [Hamiltonian-guided autoregressive selection](https://doi.org/10.1021/acs.jctc.5c01415) ranks configurations for a correlated expansion. | For spaces small enough to diagonalize, measure energy against the number of determinants retained. Check avoided crossings and fragment separability. |
| Charge and long-range physics in fitted fields | [Learning charges from energies and forces](https://www.nature.com/articles/s41467-025-63852-x) and [latent Ewald summation](https://www.nature.com/articles/s41524-025-01577-7) address interactions beyond a local environment. | Hold out ions and separated fragments. Vary cell size and test large-distance force decay. A local neutral water fit cannot answer those questions. |
| Training-data acquisition | [Enhanced representation-based sampling](https://arxiv.org/abs/2601.16047), a 2026 preprint, reduces atomic descriptors to collective variables and uses a bias to explore poorly covered structures. | Fix the number of reference calculations. Compare random sampling, committee disagreement and representation-based exploration on held-out basins and strained structures. |
| Validation of general potentials | The [OMOL-1k-MD study](https://www.nature.com/articles/s41524-026-02286-5) uses vibrational spectra to test molecular motion. A [2026 preprint on reference-free checks](https://arxiv.org/abs/2610.00585) stresses symmetry, consistency, regularity and statistical mechanics. | Add energy drift, force curl, vibrational spectra and ensemble statistics to single-frame errors. Passing invariance checks still permits a wrong energy surface. |
| Differentiable simulation | [Molly.jl](https://arxiv.org/abs/2612.18790), a December 2026 preprint, exposes differentiable simulation components. [A 2026 perspective preprint](https://arxiv.org/abs/2604.07979) considers hybrid fields for electrolytes. | Check derivatives against finite differences of short trajectories and against ensemble responses with independent seeds. Long-time path derivatives require separate stability checks. |
| Solvation and embedding | [Polarizable embedding](https://pubs.aip.org/aip/aco/article/2/2/020903/3388078/Polarizable-embeddings-and-quantum-chemistry) lets the surroundings respond. The [AnySolv preprint](https://arxiv.org/abs/2610.17226) adds solvent-dependent energy and force corrections to an existing gas-phase model. | Use matched gas and solution reference states, solvent and charge holdouts, transfer free energies and force checks. Explicit solvent and an implicit correction can double count the same stabilization. |
| Correlated electrons and quantum nuclei | A [2026 path-integral preprint](https://arxiv.org/abs/2605.19858) evaluates the lower-cost Hartree–Fock term on every bead and a coupled-cluster correction at the centroid. | First compare full and centroid-only corrections in a tiny system where both are feasible. Refine bead count at fixed electronic method to isolate contraction error. |
| Enhanced alchemical sampling | A [2026 solvation preprint](https://arxiv.org/abs/2608.12691) couples λ dynamics to enhanced sampling of slow coordinates. [Enveloping distribution sampling](https://doi.org/10.1021/acs.jctc.6c00581) explores smoother alchemical transformations. | Compare replicated free-energy estimates at equal force-evaluation cost. Inspect overlap and mixing along both the coupling parameter and molecular coordinates. |
| Generating reaction paths | [Flow matching](https://arxiv.org/abs/2507.10530) and [Drift-React](https://arxiv.org/abs/2605.22990), both preprints, propose paths from endpoint information. [Integrated tempering in automated reaction discovery](https://pubs.acs.org/jctcce/article/22/16/8094/5255416/Systematic-Construction-of-Chemical-Reaction) explores a wider set of events. | Score proposed paths only after force-based relaxation, saddle verification and checks of both endpoint basins. Count all failed and duplicate proposals. |
| Electrolytes and interfaces | [Multiscale electrocatalysis models](https://pubs.acs.org/accacs/article/16/6/5229/5081149/DFT-Based-Multiscale-Modeling-of-Heterogeneous) connect surface energetics to kinetics. [Interfacial capacitance](https://doi.org/10.1021/acselectrochem.6c00369) enters grand-canonical simulations of electrodes. | Distinguish fixed potential, fixed charge and bulk activity. First recover the Nernst slope and the reversible diffusion limit, then introduce capacitance and finite rates. |

## 5. Evidence and limitations

The test programs exercise different claims. Agreement with an independent implementation of the *same model* is a numerical check. Agreement with measured data additionally tests physical assumptions. A comparison to a fitted equation of state differs again from comparison to the raw measurements.

| Experiment | Result in this checkout | What remains uncertain |
|---|---|---|
| [Classical energies and forces](../../molecular-science/mechanics/tests/check_mechanics.cpp) | Four OpenMM reference cases include vacuum and periodic calculations. Maximum vector force discrepancy below 4 × 10⁻⁹ kJ mol⁻¹ nm⁻¹. The rock salt Madelung check also passes. | Finite Ewald truncation, choice of parameters and whether a fixed topology applies. |
| [Electronic structure](../../molecular-science/electronic/tests/check_electronic.cpp) | Independent PySCF comparisons include 1,540 distinct CO electron-repulsion integrals and 15 molecular cases. The largest RHF total-energy discrepancy is below 10⁻¹¹ hartree. | The basis is small and only s and p functions are supported. Restricted Hartree–Fock is a poor reference for stretched bonds. |
| [Density functional theory](../../molecular-science/dft/tests/check_dft.cpp) | For water, refining the grid reduces the discrepancy with PySCF from about 1.56 × 10⁻⁶ to 1.47 × 10⁻⁷ hartree. | The LDA approximation itself is unchanged. |
| [Quantum forces and motion](../../molecular-science/quantum_dynamics/tests/check_quantum_dynamics.cpp) | Independent analytic gradients, a hydrogen vibrational Hessian and an 8 fs trajectory check the electronic surface and its first and second derivatives. After 8 fs the H₂ bond differs by 2.5 × 10⁻⁶ nm from an independent DOP853 trajectory. | Numerical forces are expensive, sensitive to electronic convergence and require the same electronic state on either side of each displacement. |
| [Learned water model](../../molecular-science/learned/tests/check_learned.cpp) | With 64 training structures, the energy RMSE is 0.027 kJ/mol on 24 test structures and 30.94 kJ/mol on 10 stretches. Force-component RMSE increases from 6.76 to about 2,081 kJ mol⁻¹ nm⁻¹. | The labels are RHF/6-31G*. Committee spread is a warning indicator. It is not a calibrated prediction interval. |
| [Reaction paths](../../molecular-science/pathways/tests/check_pathways.cpp) | Two neighbouring Müller–Brown saddles are recovered, with one unstable direction each. A separate two-site model gives a 6 kJ/mol barrier. | A local path search depends on initialization. Competing paths and entropic barriers can alter the preferred mechanism. |
| [Equilibrium](../../molecular-science/thermochemistry/tests/check_thermochemistry.cpp) and [kinetics](../../molecular-science/reactions/tests/check_reactions.cpp) | Cantera checks cover gas equilibria and 40 kinetic reference states. Kinetics uses synthetic rates with tabulated thermochemistry. | Input states and the allowed species set control the result. Independent numerical agreement does not measure empirical rate accuracy. |
| [Phase splitting](../phases/tests/check_phases.cpp) | Across 42 mixture cases the largest vapour fraction difference from the independent flash calculation is below 10⁻⁹. Methane saturation pressure differs from a NIST fit by up to about 1.55% over 100–180 K. | The cubic equation and mixing parameters limit transfer, particularly to strongly associating liquids and the critical region. |
| [Electrode transport](../electrochemistry/tests/check_electrochemistry.cpp) | The potential-step current follows the Cottrell limit. Spatial and temporal refinement brings the cyclic-voltammetry peak coefficient within 10⁻⁵ of 0.4463. | Reversibility, equal diffusivities and a planar boundary are model assumptions. |

One useful discrepancy is the [water entropy comparison](../../molecular-science/thermochemistry/). At 298.15 K the GRI-Mech 3.0 polynomial in Cantera gives 188.8280 J mol⁻¹ K⁻¹ at 101,325 Pa and 188.9375 at 100,000 Pa. The latter agrees with the code, while the [NIST value](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=1) at 1 bar is 188.835. Converting the reference pressure does not reconcile different underlying fits.

## 6. Where further work would matter most

1. **Reference quality for electronic energies.** Add polarization and diffuse shells, integral screening and analytic correlated gradients before attempting larger training sets. Hold out complete element families and dissociation curves.
2. **System size and long-range physics.** Extend the current orthorhombic mesh implementation to triclinic cells. Benchmark at fixed density and matched force accuracy, including neighbour-list rebuilds.
3. **Free energies in difficult landscapes.** Extend temperature exchange to multiple Hamiltonians and independent forward and reverse paths. Start with the same double well used in the [gallery](../../../docs/gallery.md#643-reconstructing-a-barrier-from-local-samples), then add an orthogonal slow coordinate.
4. **Electrolytes and interfaces.** Couple activity, charge and material balances to interfacial transport, test at several ionic strengths and recover the present limiting results as interactions vanish.
5. **Cross-model validation.** Build reference suites that hold out structures, temperatures, compositions and trajectories and avoid splitting a single correlated trajectory at random. Include failed convergence, runtime and unit metadata with each comparison.
