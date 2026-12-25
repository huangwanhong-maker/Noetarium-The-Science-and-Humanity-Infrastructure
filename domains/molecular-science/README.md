# molecular-science

*Draft · field at height 0.* The library models molecular constitutions, energies, motion, gas-phase properties and reactions. The original [graph and grammar work](../../development/decisions/0208-a-grammar-of-molecules-whose-letters-are-simplices.md) and the [energy and dynamics extensions](../../development/decisions/0257-molecular-motion-and-chemical-energies.md) share the same molecular representation.

[Calculate energy from an XYZ file](../chemistry/examples/) · [Choose a method](../chemistry/theory/computational-chemistry.md) · [View five experiments](../../docs/gallery.md#64-computational-chemistry)

## 1. Purpose

A molecule is described at three levels, each a structure with its own equivalence.

- **A graph.** Atoms are labelled vertices and bonds labelled edges. Two descriptions name one constitution when their graphs are isomorphic; a canonical form gives each constitution one name, and the automorphism group gives its classes of equivalent atoms. Rings are a basis of the cycle space over ℤ/2. The isomers of a formula, as substitutions on a fixed skeleton, are orbits of the skeleton's symmetry group, counted by Pólya's theorem.
- **A shape.** A conformation is a point of ℝ^{3n} modulo the rigid motions SE(3). The energy is a function on that quotient, invariant under reflections too, and the conformers are its local minima. The point group is the set of isometries that carry the molecule to itself by permuting like atoms; a molecule is chiral exactly when its point group contains no improper rotation (no S_n, among them mirror planes and the inversion).
- **A wave function.** The state of the electrons, from which the energy comes. In Hückel's model the π-orbital energies of a conjugated hydrocarbon are α + λβ for the eigenvalues λ of its carbon skeleton's adjacency matrix; the Gaussian basis modules go on to mean-field, density-functional and correlated energies.

The [chemistry domain](../chemistry/) builds on this library for bulk properties and electrochemistry. Biopolymer and sequence-to-structure work remains planned.

## 2. Scope

| Module | Scope | Status |
|---|---|---|
| Atomic data | The graph library contains element symbols and normal valences. Geometry includes abridged masses through krypton. General isotope and radius tables remain planned. | partial |
| `graphs` | Molecules as labelled graphs: atoms, bonds, valence and charge by OpenSMILES's normal valences; SMILES read (chirality marks read and dropped) and written, canonically on morphe's labelling; Kekulé forms by perfect matching, a canonical one among them, and a key that the placing of a ring's double bonds does not change; Hill formulae. Held to RDKit on 1,305 molecules | draft |
| `graphs`, later | Classes of equivalent atoms; rings as a cycle basis; aromaticity perceived; stereo descriptors (CIP); isomers enumerated by Pólya's theorem | planned |
| `syntax` | Molecules as words of simplices: the alphabet (element, charge and valence as an atom's label; bond orders in the canonical Kekulé form as an edge's) and the capacity (valence, order as weight) that make a stacked word of syntaxis a molecule; a molecule read as its canonical word or refused with the reason; a word read back as a molecule ([ADR 0208](../../development/decisions/0208-a-grammar-of-molecules-whose-letters-are-simplices.md)) | draft |
| [`geometry`](geometry/) | Cartesian units, XYZ, internal coordinates, cell geometry, proper-rotation alignment, relaxation, mass-weighted modes and zero-point energy | draft |
| [`mechanics`](mechanics/) | Bonded interactions, Lennard-Jones and Coulomb energies, analytic forces, exclusions, neighbour lists, Ewald sums and flexible water | draft |
| [`polarization`](polarization/polarization.md) | Direct and mutually induced dipoles with Thole damping, analytic forces, virial, stability and response | draft |
| [`mesh`](mesh/) | Particle mesh Ewald energies, analytic forces and virial, grid refinement and timing against a direct sum | draft |
| [`dynamics`](dynamics/) | Velocity Verlet, [multiple time steps and velocity rescaling](dynamics/respa.md), bond constraints, Langevin baths, Monte Carlo volume changes and trajectory statistics | draft |
| [`spectra`](spectra/) | [Vibronic absorption](spectra/vibronic.md) and classical vibrational and infrared spectra from velocities, dipoles and charge currents | draft |
| [`sampling`](sampling/) | Umbrellas, metadynamics, free-energy estimators, window overlap and quantum path-integral Monte Carlo | draft |
| [`reweighting`](reweighting/) | Joint uncertainty for multistate free energies, ensemble averages, thermodynamic integration and profiles on correlated trajectories | draft |
| [`exchange`](exchange/) | Temperature and [Hamiltonian replica exchange](exchange/hamiltonian.md), [nonequilibrium switching](exchange/switching.md), temperature reweighting, round trips and synchronized block uncertainty estimates | draft |
| [Double factorization](electronic/factorization.md) | Compressed electron repulsion integrals, RHF and MP2 energies, operator normalization and storage ranks | draft |
| [`electronic`](electronic/) | Hückel, s and p Gaussian integrals, RHF, MP2, two-electron singlet CI, densities, charges and dipoles | draft |
| [`response`](response/response.md) | Singlet and triplet CIS and TDHF excitations, oscillator strengths, transition orbitals, polarizabilities and dispersion | draft |
| [`multireference`](multireference/multireference.md) | Full and selected determinant CI, active and frozen orbitals, excited states and transition observables | draft |
| [`casscf`](casscf/casscf.md) | State-specific and averaged orbital optimization, density matrices, orbital entropies, mutual information and local stability | draft |
| [`coupled_cluster`](coupled_cluster/coupled_cluster.md) | Spin-orbital CCSD, perturbative triples, left-state density and neutral excitation energies | draft |
| [`open_shell`](open_shell/) | Unrestricted Hartree–Fock, UMP2, spin diagnostics and analytic UHF forces for radicals, ions and symmetry breaking | draft |
| [`dft`](dft/) | Restricted Kohn–Sham LDA, molecular grids and local exchange and correlation | draft |
| [`learned`](learned/) | Invariant energy and force fitting, held-out energies and committee spread | draft |
| [`quantum_dynamics`](quantum_dynamics/) | Electronic energy surfaces, finite-difference forces, Born–Oppenheimer trajectories and [coupled nuclear wavepackets, scattering and absorption](quantum_dynamics/wavepackets.md) | draft |
| [`kinetics`](kinetics/) | Reversible and directed Markov state models, reactive paths, finite-window protocols, lag validation and grouped uncertainty | draft |
| [`pathways`](pathways/) | Climbing-image nudged elastic band, saddle verification and basin connectivity checks | draft |
| [`thermochemistry`](thermochemistry/) | Molecular partition functions, [rotors and rovibration](thermochemistry/nuclear.md), NASA7 fits, transition-state rates, Gibbs equilibrium and [thermodynamic response](thermochemistry/sensitivity.md) | draft |
| [`reactions`](reactions/) | Graph-balanced reversible gas mechanisms, detailed balance and stiff isothermal kinetics | draft |
| `biopolymers` | Exact $SE(3)$-invariant 3D backbone dihedral angles $(\phi, \psi, \omega)$ with chirality reflection flip, Ramachandran steric basin classifier, Plaxco (1998) Relative Contact Order, and Zhang–Skolnick (2004) length-normalized TM-score ([ADR 0292](../../development/decisions/0292-musical-form-households-pangenomes-and-biopolymers-wave9.md)) | draft |


## 3. Dependencies

| Source | What molecular science uses from it |
|---|---|
| morphe | `combinatorics` (graphs, canonical forms, automorphisms), `topology` (cycles over ℤ/2), `algebra` (group actions, Burnside's and Pólya's counting, characters) |
| syntaxis | `stacked`: words of simplices glued along faces, their canonical reading and their stochastic grammar (syntaxis's decision 0008) |
| physis | point groups and their character tables, `geometry` (rotations), `mechanics` (motion from a discrete action), `quantum`, `chemistry` (reaction networks, mass action and their Markov chains), `statistical_mechanics` and SI constants |
| calx | linear algebra and the symmetric eigenproblem, optimisation, Störmer–Verlet and RATTLE, special functions and multidimensional FFTs |

The general solvers live in the foundations. The small-order Boys recurrence used for s and p integrals is internal to the electronic model.

## 4. Checks and reproduction

Run from the repository root with the four foundation submodules initialized.

```sh
cmake -S domains/molecular-science -B build/molecules -DCMAKE_BUILD_TYPE=Release
cmake --build build/molecules --parallel 3
ctest --test-dir build/molecules --output-on-failure
```

The C++ checks cover the graph and syntax libraries, energies and forces, classical dynamics, [wavepacket propagation](quantum_dynamics/wavepackets.md), thermochemistry, correlated states, sampling and spectra. Optional PySCF comparisons read from `data/cache` or the directory named by `SCIENCE_CACHE`. For both fields, the [combined instructions](../chemistry/README.md) also build the energy calculator. The [methods survey](../chemistry/theory/computational-chemistry.md) gives the numerical comparisons and physical limits.

The original two modules contribute 10 graph checks, including an RDKit comparison on 1,305 molecules, and 13 syntax checks. The study that founded the two modules, a grammar of QM9, ZINC250k and MOSES read at nested levels of context, a generation study and a semantic study of eight properties of QM9, is `research/experiments/2026-12-03-grammar-of-molecules/`; its paper is `docs/reports/2026-12-03-grammar-of-molecules/`, and the formal grammar and its variants are stated in its Sections 4 and 10 and summarised in [theory/molecules-as-words.md](theory/molecules-as-words.md).

## 5. Used By

[Chemistry](../chemistry/), [astrochemistry](../astrochemistry/) and cell biology declare this domain as a dependency. The [Chemistry Workbench](../../applications/chemistry-workbench/) retains its own implementation of symmetry and generation ([ADR 0051](../../development/decisions/0051-the-chemistry-workbench.md)).

## 6. Open Questions

- How should a molecular graph carry stereochemistry, charge assignments and conformers through a change of atom ordering?
- Which additional basis functions, open-shell states and solvent models best improve the reference calculations?
- How a protein's word (genomics) and its chain in space (here) meet when a structure's sequence differs from its gene's.
- Whether the oriented reading of a word (a sign at each stereogenic element, least over the word's automorphisms) should be carried into `syntax` once `graphs` reads stereo descriptors, and whether syntaxis's grammars should then learn signs as decorations of letters.

## 7. References

- Atkins, P., de Paula, J. and Keeler, J. (2018), *Atkins' Physical Chemistry*, 11th ed., Oxford University Press.
- Leach, A. R. (2001), *Molecular Modelling: Principles and Applications*, 2nd ed., Prentice Hall.
- Szabo, A. and Ostlund, N. S. (1996), *Modern Quantum Chemistry*, Dover.
- Frenkel, D. and Smit, B. (2002), *Understanding Molecular Simulation*, 2nd ed., Academic Press.
- Pólya, G. (1937), Kombinatorische Anzahlbestimmungen für Gruppen, Graphen und chemische Verbindungen, *Acta Mathematica* 68, 145–254.
- Weininger, D. (1988), SMILES, a chemical language and information system. 1. Introduction to methodology and encoding rules, *Journal of Chemical Information and Computer Sciences* 28, 31–36.
- Kabsch, W. (1976), A solution for the best rotation to relate two sets of vectors, *Acta Crystallographica* A32, 922–923.
- Kabsch, W. and Sander, C. (1983), Dictionary of protein secondary structure: pattern recognition of hydrogen-bonded and geometrical features, *Biopolymers* 22, 2577–2637.
- Zhang, Y. and Skolnick, J. (2004), Scoring function for automated assessment of protein structure template quality, *Proteins* 57, 702–710.
- Berman, H. M. et al. (2000), The Protein Data Bank, *Nucleic Acids Research* 28, 235–242.
