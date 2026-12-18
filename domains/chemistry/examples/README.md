# Energy calculations from XYZ files

Build the command-line program with the [chemistry build instructions](../). Run from the repository root. Each command reads one XYZ frame in **ångströms** and writes a JSON result. Arguments are case-sensitive.

```sh
build/chemistry/chemistry_energy rhf domains/chemistry/examples/h2.xyz --forces
build/chemistry/chemistry_energy mp2 domains/chemistry/examples/h2.xyz
build/chemistry/chemistry_energy ci domains/chemistry/examples/h2.xyz
build/chemistry/chemistry_energy lda domains/chemistry/examples/water.xyz
build/chemistry/chemistry_energy rhf domains/chemistry/examples/h2.xyz --relax --thermo 298.15 2
build/chemistry/chemistry_energy tip3p domains/chemistry/examples/water.xyz --relax --md 1000 0.0001 300 42
```

## Which energy?

The electronic models use STO-3G, a minimal basis spanning H through Ne. The electronic total includes the nuclear repulsion. `--charge N` sets the total charge in elementary charges. Default 0. These restricted models assume a closed shell and require a positive even electron count. The table uses the supplied [hydrogen geometry](h2.xyz) at 1.4 bohr.

| Model | Total in hartree | Interpretation |
|---|---:|---|
| `rhf` | −1.1167143251 | Restricted Hartree–Fock |
| `mp2` | −1.1298721951 | RHF plus second-order correlation |
| `ci` | −1.1372759436 | Singlet full configuration interaction for two electrons only |

`lda` uses [restricted Kohn–Sham theory](../../molecular-science/dft/) with local exchange and modified PW92 correlation. Orbital eigenvalues and total energies have different meanings. Basis incompleteness, the choice of functional and a restricted electronic state can all dominate numerical error. To compare a reaction, combine *balanced* totals at consistent geometries, theory, basis and standard state. Isolated absolute totals cannot be interpreted as heats of formation.

`tip3p` takes neutral O H H triplets in that order and uses [flexible classical water](../../molecular-science/mechanics/). It reports isolated-system stretch, bend, Coulomb and Lennard-Jones terms in kJ/mol. Its energy zero is set by the parametrization. Compare only energy **differences within the same force field**. For general bonded parameters, periodic electrostatics, learned potentials and thermal baths use the C++ interfaces.

## What the options do

1. `--relax` runs Cartesian BFGS. Its stopping condition is a maximum force component of 0.005 kJ mol⁻¹ nm⁻¹. Examine the resulting modes before interpreting a stationary structure as a minimum. The initial geometry can determine which local minimum is reached.
2. `--forces` reports forces in kJ mol⁻¹ nm⁻¹ at the input or relaxed geometry. All reported Cartesian coordinates are in nm. [Electronic forces](../../molecular-science/quantum_dynamics/) use numerical derivatives. One force vector for an N-atom system can require 12N + 1 electronic calculations. Computing modes is more expensive.
3. `--modes` requires a stationary structure and removes rigid translations and rotations. Negative wavenumbers denote imaginary modes. `--thermo K SYMMETRY` also computes an ideal-gas rigid-rotor harmonic-oscillator summary at 1 bar with a nondegenerate electronic ground state. Pass the positive rotational symmetry number, for example 2 for either supplied geometry. Enthalpy and Gibbs energy include the potential baseline and the zero-point term once.
4. `--md STEPS DT_PS K SEED` draws Maxwell velocities, removes centre-of-mass drift and runs isolated velocity Verlet **after** the static calculations. The initial temperature controls the velocity distribution. It is not held fixed. `nve` contains final coordinates, start and end total energies, and the largest absolute change. Repeat with a smaller step at equal duration. Time is in ps, so 0.0001 ps is 0.1 fs. The command returns summary statistics. Use the [dynamics observer](../../molecular-science/dynamics/) to retain a trajectory.

To verify all five models, output conventions, charged inputs and error handling, run `python domains/chemistry/tests/check_energy.py build/chemistry/chemistry_energy`. Errors go to standard error and return a nonzero status.
