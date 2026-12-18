# Rotational excitation and transfer

A single homogeneous cloud is irradiated by an isotropic blackbody. Solve for fractional level populations without assuming local thermodynamic equilibrium (LTE). The kinetic temperature and abundance are inputs. Radiation and collisions redistribute molecules among levels. Formation, destruction, gas heating, dust, line overlap and maser emission are outside this model.

## Inputs

[load_lamda](include/astrochemistry/lines/lamda.hpp) reads single-line numeric rows in [LAMDA format](https://home.strw.leidenuniv.nl/~moldata/). It checks sequential indices, finite ordered energies, positive statistical weights, increasing temperature grids, duplicate transitions, rate counts and frequency consistency to 0.1%. Use up to 2,048 levels with distinct energies for connected pairs and one radiative line per pair. Source indices start at one. C++ level indices start at zero. Additional quantum labels are ignored. Rate grids cannot be extrapolated. Specify collider IDs explicitly. Do not count the same H₂ as both total and spin-resolved density.

The [CO manifest](../../../data/registry/lamda-co.json) pins the [Leiden CO table](https://home.strw.leidenuniv.nl/~moldata/CO.html) with spectroscopy from CDMS and JPL and [Yang et al. collision rates](https://doi.org/10.1088/0004-637X/718/2/1062). It covers 41 levels, 40 radiative lines and 820 downward rates per H₂ spin species at 25 temperatures from 2 to 3,000 K. The rates belong to these collision partners and isotopologue. The table truncates at J = 40, so verify that omitted states are unimportant at the chosen temperature.

## From energy differences to light

[solve](include/astrochemistry/lines/excitation.hpp) takes a `Species` and `Cloud`. With levels u above l and ratio r = gᵤ/gₗ, each collider supplies the rate n kᵤₗ(T) using linear interpolation of the downward coefficient. Upward rates follow by multiplying by r exp(−ΔE/kT), using the tabulated energy differences and [thermochemistry](../../molecular-science/thermochemistry/) conversion. With photon occupation b at the tabulated line frequency, the two radiative rates are β A (1 + b) downward and β A r b upward. This implements the single-zone closure of [van der Tak et al.](https://arxiv.org/abs/0704.0155).

Start with β = 1, solve the rate system with the ground state fixed to unity, and normalize. Recompute opacities and mix successive population vectors until the largest absolute net flow divided by total flow at any level is below 10⁻¹⁰. The denominator has a floor of 10⁻⁴⁰ s⁻¹. Every level must have a path of active transitions to the ground. Independently conserved ladders need separate total populations. Singular systems, negative optical depth and exhaustion of the iteration budget raise errors. At zero population the excitation output uses zero as a sentinel. A singular excitation temperature at equal populated sublevels does not enter the intensity calculation.

For column N the optical depth at line centre is A λ³ N (r pₗ − pᵤ) φ(0)/(8π), with consistent length units and a velocity profile of unit area. The static sphere uses the diameter and Gaussian FWHM. The large velocity gradient (LVG) slab uses the full velocity span and a rectangular profile. The respective escape probabilities are

- β = 3[1 − 2/τ² + 2(1 + 1/τ) exp(−τ)/τ]/(2τ) for the sphere, evaluated by a series near zero.
- β = [1 − exp(−3τ)]/(3τ) for the slab.

See the [geometry conventions](https://pythonradex.readthedocs.io/en/stable/geometry.html). `brightness(v)` is the background-subtracted Rayleigh–Jeans temperature on the **central ray**. The source function uses Planck occupations. `integrated()` evaluates the emergent profile, including opacity broadening. A resolved sphere requires a further integration over impact parameter for total flux. A line against a hotter background can be negative.

## Checks

[The test](tests/check_lines.cpp) includes a closed-form two-level solution, thermal and radiative limits, absorption, zero column, a normalized Gaussian velocity integral, trapping, error handling and all 41 states in the dense-gas limit. To regenerate [the independent reference](tests/fixtures/populations.csv), install `pythonradex==3.0.2` and run `python domains/astrochemistry/lines/tests/fixtures/reference.py` after fetching the data. The comparison covers six low-J lines, two geometries, three physical states, interpolation, and the conversion from SI to astronomical units. Maximum relative discrepancies were 5.15 × 10⁻⁶ in population, 5.28 × 10⁻⁶ in optical depth and 6.93 × 10⁻⁶ in excitation temperature. Tabulated frequencies and energy gaps are independently rounded. Near exact thermal balance this can leave very small nonzero CO line contrasts even at matched temperatures. The codes use different small-depth series and convergence criteria. This checks numerical agreement within a shared physical approximation.
