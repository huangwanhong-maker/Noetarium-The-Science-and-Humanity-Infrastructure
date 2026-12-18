# 0257. Molecular motion and chemical energies

- **Status** Proposed
- **Date** 2026-12-18
- **Scope** [Molecular science](../../domains/molecular-science/) and [chemistry](../../domains/chemistry/), following [0208](0208-a-grammar-of-molecules-whose-letters-are-simplices.md)

## Context

The user asked for molecular dynamics, energy calculations and a survey of new computational chemistry methods. The molecular library already described graphs and their syntax. Molecular species, potentials and trajectories were missing from the public numerical interface. The domain order reserved an additional field for substances in bulk.

## Decision

1. Keep atom order, molecular geometry, electronic states, energy models, forces, trajectories, sampling, gas-phase molecular properties and mechanisms in the height-zero molecular library. Keep generic reaction-network laws in Physis.
2. Establish chemistry at height one. It imports molecular science and supplies solutions, electrodes and liquid–vapour equilibrium. The calculator and figure programs combine both levels.
3. Let an atomistic potential return energy, Cartesian forces and a scalar virial. Molecular coordinates use nm, ps, daltons and kJ/mol. Wrappers convert electronic atomic units and SI gas properties at the interface. Expose pressure and symmetry assumptions in examples.
4. Use the existing C++20 library and Calx verification conventions. Include small reference fixtures and regeneration scripts. External chemistry packages are optional for reproducing the fixtures. The standard build and tests run offline.

## Consequences

A common force interface lets analytical mechanics, fitted energies and small electronic calculations use one relaxation and trajectory library. Users still have to choose compatible parametrizations and chemical states. Energy zeros, approximations and valid system sizes depend on the model. The [methods survey](../../domains/chemistry/theory/computational-chemistry.md) records what is implemented, how it was checked and the limits of those comparisons.

The [Chemistry Workbench](../../applications/chemistry-workbench/) keeps its existing JavaScript plug-in. This decision provides a separate [command-line calculator](../../domains/chemistry/examples/) and [reproducible gallery](../../domains/chemistry/figures/). It does not alter the workbench's file format or runtime.
