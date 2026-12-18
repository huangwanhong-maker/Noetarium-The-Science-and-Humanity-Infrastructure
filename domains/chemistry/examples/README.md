# Energy calculations from XYZ files

Build the command-line program with the [chemistry build instructions](../). Run from the repository root. Each command reads one XYZ frame in **ångströms** and writes a JSON result. Arguments are case-sensitive.

```sh
build/chemistry/chemistry_energy rhf domains/chemistry/examples/h2.xyz --forces
build/chemistry/chemistry_energy mp2 domains/chemistry/examples/h2.xyz
build/chemistry/chemistry_energy ci domains/chemistry/examples/h2.xyz
build/chemistry/chemistry_energy lda domains/chemistry/examples/water.xyz
build/chemistry/chemistry_energy uhf domains/chemistry/examples/oh.xyz --spin 1 --forces
build/chemistry/chemistry_energy ump2 domains/chemistry/examples/oh.xyz --spin 1
build/chemistry/chemistry_energy rhf domains/chemistry/examples/h2.xyz --relax --thermo 298.15 2
build/chemistry/chemistry_energy tip3p domains/chemistry/examples/water.xyz --relax --md 1000 0.0001 300 42
```

## Which energy?

The electronic models use STO-3G, a minimal basis spanning H through Ne. The electronic total includes the nuclear repulsion. `--charge N` sets the total charge in elementary charges. Default 0. The restricted models assume a closed shell and require a positive even electron count. The table uses the supplied [hydrogen geometry](h2.xyz) at 1.4 bohr.

| Model | Total in hartree | Interpretation |
|---|---:|---|
| `rhf` | −1.1167143251 | Restricted Hartree–Fock |
| `mp2` | −1.1298721951 | RHF plus second-order correlation |
| `ci` | −1.1372759436 | Singlet full configuration interaction for two electrons only |

`lda` uses [restricted Kohn–Sham theory](../../molecular-science/dft/) with local exchange and modified PW92 correlation. Orbital eigenvalues and total energies have different meanings. Basis incompleteness, the choice of functional and a restricted electronic state can all dominate numerical error. To compare a reaction, combine *balanced* totals at consistent geometries, theory, basis and standard state. Isolated absolute totals cannot be interpreted as heats of formation.

The [unrestricted models](../../molecular-science/open_shell/) `uhf` and `ump2` require a signed `--spin N`, defined as the number of alpha electrons minus the number of beta electrons. For a neutral OH doublet use 1, for the usual O₂ triplet use 2. The supplied [OH geometry](oh.xyz) at 1.84 bohr gives −74.3630387214 hartree at UHF and −74.3789767871 hartree after UMP2 correlation. The JSON `uhf` block contains the reference energy, occupancies, ⟨S²⟩, excess over |Mₛ|(|Mₛ|+1), Mulliken spin populations in atom order and SCF convergence diagnostics. These diagnostics describe the reference determinant even for UMP2.

For `--spin 0` the optional `--mix RAD` rotates the frontier orbitals in opposite directions to seed a broken-symmetry solution. Try 0.7853981634 for H₂ at 1.59 Å, then compare the result and spin with zero mixing and singlet `ci`. A lower single-determinant energy can come with appreciable spin contamination. Relaxation, numerical derivatives and dynamics restart the SCF calculation at each geometry. Inspect the state when a branch changes or a gap closes.

`tip3p` takes neutral O H H triplets in that order and uses [flexible classical water](../../molecular-science/mechanics/). It reports isolated-system stretch, bend, Coulomb and Lennard-Jones terms in kJ/mol. Its energy zero is set by the parametrization. Compare only energy **differences within the same force field**. For general bonded parameters, periodic electrostatics, learned potentials and thermal baths use the C++ interfaces.

## What the options do

1. `--relax` runs Cartesian BFGS. Its stopping condition is a maximum force component of 0.005 kJ mol⁻¹ nm⁻¹. Examine the resulting modes before interpreting a stationary structure as a minimum. The initial geometry can determine which local minimum is reached.
2. `--forces` reports forces in kJ mol⁻¹ nm⁻¹ at the input or relaxed geometry. All reported Cartesian coordinates are in nm. UHF uses analytic gradients. The other [electronic forces](../../molecular-science/quantum_dynamics/), including UMP2, use numerical derivatives. One force vector for an N-atom system can require 12N + 1 electronic calculations. Computing modes is more expensive.
3. `--modes` requires a stationary structure and removes rigid translations and rotations. Negative wavenumbers denote imaginary modes. `--thermo K SYMMETRY` also computes an ideal-gas rigid-rotor harmonic-oscillator summary at 1 bar with a single electronic energy. The electronic weight defaults to 1 for restricted and classical calculations. For unrestricted calculations supply `--degeneracy N` explicitly, accounting for the level assumed populated. Spin alone may be insufficient to determine this weight. Pass the positive rotational symmetry number, 2 for H₂ or water and 1 for OH. Enthalpy and Gibbs energy include the potential baseline and the zero-point term once.
4. `--md STEPS DT_PS K SEED` requires at least two atoms. It draws Maxwell velocities, removes centre-of-mass drift and runs isolated velocity Verlet **after** the static calculations. The initial temperature controls the velocity distribution. It is not held fixed. `nve` contains final coordinates, start and end total energies, and the largest absolute change. Repeat with a smaller step at equal duration. Time is in ps, so 0.0001 ps is 0.1 fs. The command returns summary statistics. Use the [dynamics observer](../../molecular-science/dynamics/) to retain a trajectory.

To verify all seven models, output conventions, charged inputs and error handling, run `python domains/chemistry/tests/check_energy.py build/chemistry/chemistry_energy`. Errors go to standard error and return a nonzero status.
