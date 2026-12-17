# Perturbed arcs through a planetary encounter

[The encounter propagator](include/navigation/interplanetary/encounter.hpp) advances one massless object under a central attraction and the differential gravity of a caller-selected list of planets. Supply a [`Planets`](include/navigation/interplanetary/transfers.hpp) ephemeris, a heliocentric `Motion`, initial and final epochs and `EncounterOptions`. The DE440s ephemeris uses SI units and TDB seconds past J2000. A prescribed test ephemeris can use any consistent units.

## Forces and integration

For a perturbing body at $p$ the added acceleration is $μ_p[(p-r)/|p-r|^3-p/|p|^3]$. The more distant case uses the cancellation-resistant form in Physis. A constant lightness fraction $β$ reduces the central attraction to $(1-β)μ$. A finite speed of light enables the weak-field central Schwarzschild acceleration on the unmodified gravitational parameter. No stellar shadow, other post-Newtonian interactions or mutual perturbations of the supplied ephemeris are computed.

Each regular step consists of a half perturbation kick, a universal-variable Kepler drift and a final half kick. The velocity-dependent relativistic term uses an implicit midpoint kick. The forward tangent, endpoint chord and backward tangent of the relative trajectory screen for a close approach within each specified switch radius. If any screen triggers, the trial is discarded. Calx DOP853 then integrates all forces over the original interval. A sign change in relative radial motion brackets the time of minimum distance. Brent's method locates it on the dense interpolant. Check `closest[i].refined` before treating the corresponding distance as more than a sampled minimum.

This design draws on hybrid encounter integration and the [TRACE switching study](https://arxiv.org/abs/2405.03800). The screen is heuristic. A curved path may escape its tests, multiple minima inside one adaptive step may be missed, and switching can differ under reversal. Set the outer step and the adaptive maximum step below the timescale of interest, then repeat at smaller steps and with a larger switch radius. There is no exact reversibility guarantee or treatment of physical collisions. This model assumes separated point masses.

## Independent validation

[The reference generator](tests/fixtures/encounter_reference.py) uses Python, NumPy and SciPy's implicit Radau solver on direct Cartesian equations. Running it refreshes [eight reference values](tests/fixtures/encounter_reference.txt) for two prescribed circular perturbers in units with central $GM=1$. The C++ checks require only the fixture.

[The tests](tests/check_encounter.cpp) measure errors under two step halvings, backward recovery, entry and exit, a crossing with both endpoints outside the switch sphere and force omission. Removing the second perturber shifts the final position by over $10^{-4}$ length units. With both forces, a regular interval of $1/640$ and a switch radius of 0.075 around the encountered body give a position error near $10^{-7}$, with the closest distance within $1.3\times10^{-8}$. Additional checks exercise light pressure and the weak-field apsidal advance. These figures apply to the supplied example.
