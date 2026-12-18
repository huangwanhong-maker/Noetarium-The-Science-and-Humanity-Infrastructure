# Free energy and quantum nuclei

## Combining equilibrium samples

[`free_energy.hpp`](include/molecular_science/sampling/free_energy.hpp) uses reduced potentials and work, divided by $RT$ for molar energies at fixed temperature. Use a common measure and include all state-dependent biases and normalizations. Multiply a reduced difference by $RT$ to recover kJ/mol. [GROMACS](https://manual.gromacs.org/current/reference-manual/algorithms/free-energy-calculations.html) describes the underlying transformations.

- `thermodynamic_integration` trapezoidally integrates mean derivatives on a strictly increasing grid. Refine near end points.
- `exponential_average` computes the negative log mean of exp(−work). Rare low-work samples can dominate.
- `bar` uses [Bennett's two-sided estimator](https://pymbar.readthedocs.io/en/stable/other_estimators.html) including the sample count ratio. For states A and B use B−A evaluated on A and A−B evaluated on B.
- [`mbar`](https://arxiv.org/abs/0801.1426) solves the coupled normalization equations with log-sum-exp arithmetic and fixes state zero at zero. Concatenate all samples once, then evaluate **every** state at those same points. `counts[k]` is the number sampled in state k. The rows of `overlap` sum to one. A small spectral gap warns of a weak connection between sampled ensembles. Numerically disconnected states and failure to converge raise errors.

Evaluate an additional unsampled state with `result.reweight(target)`. The result contains a relative free energy, normalized weights, the inverse sum of squared weights, and a weighted mean operation. The effective count measures weight concentration only. Remove burn-in, check both directions, allow for autocorrelation and repeat over independent runs or blocks. These estimates cannot discover a missing basin.

## Biases

[`bias.hpp`](include/molecular_science/sampling/bias.hpp) combines a scalar collective variable and its Cartesian derivatives with a harmonic window or a [well-tempered metadynamics bias](https://doi.org/10.1103/PhysRevLett.100.020603). Use `biased` with an ordinary molecular evaluation. Its distance variable takes two positions in the same unwrapped image. Use energies in kJ/mol and coordinate widths in the units of the variable.

For umbrella sampling equilibrate each window separately. If the reference potential and temperature are common, subtract that potential from every state for each sample, leaving only the reduced biases in the MBAR rows. An all-zero target then estimates the unbiased weights. For a distance histogram keep the radial Jacobian in mind. A density per unit distance and a density per unit volume give different free-energy profiles.

For metadynamics, add a hill with `deposit` **between** dynamics runs so that cached forces are refreshed. The initial hill height is multiplied by $\exp[-V(s)/(RT(\gamma-1))]$ at the current coordinate. The history is nonperiodic and stores every hill. A moving bias requires time-dependent reweighting. Equilibrium MBAR applies to fixed windows.

## Nuclear quantum effects

[`Ring`](include/molecular_science/sampling/path_integral.hpp) samples the primitive imaginary-time path integral for distinguishable nuclei. Use positive masses, a temperature and P copies of the initial configuration. Alternate `stage` and `displace` for every atom. Staging draws an exact conditional free-particle bridge of length 2 through P, with variance per Cartesian link $\hbar^2/(m P RT)$. The kinetic action cancels in the Metropolis ratio. Translating a whole atomic path samples its centroid. At P = 1 use only displacements.

`measure` returns the bead-averaged potential, the centroid and the centroid-virial kinetic estimate. This is equilibrium Monte Carlo. Monte Carlo steps carry no physical time. Check bead convergence and mixing separately and use nonperiodic continuous coordinates. See [Tuckerman et al. on staging](https://www2.stat.duke.edu/~scs/Projects/REMD/TuckermanMNHCJChemPhys1993pdf.pdf). The [tests](tests/check_sampling.cpp) compare the 16-bead energies with the continuous quantum harmonic result, harmonic free energies with exact integrals and the bias force with finite differences.
