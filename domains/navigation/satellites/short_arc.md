# Optical orbit inference over a short arc

[Systematic ranging](include/navigation/satellites/short_arc.hpp) keeps alternative orbits when a short sequence constrains angular motion much better than range and radial velocity. This complements [ground-station batch tracking](include/navigation/satellites/tracking.hpp). The method follows the grid construction of [Farnocchia et al.](https://arxiv.org/abs/1504.00025). [ESA's Meerkat service](https://arxiv.org/abs/2601.13323) illustrates the additional observational, dynamical and population modelling required in practice.

## Inputs and interpretation

Call `systematic_ranging(track, observer_velocity, gm, grid, student_nu)` with at least three strictly increasing samples. Supply geometric line-of-sight vectors, observer positions in one common inertial frame at each sample, and observer velocity at the first epoch. Use the same origin as the central gravitational parameter. Times are seconds and the one-coordinate tangent-plane uncertainty is in radians. Correct atmospheric refraction, aberration, light time and clock offsets upstream when significant.

Each `RangeCell` fixes the topocentric distance $ρ$, its derivative $\dot ρ$ at the first epoch and a nonnegative prior mass. Include the cell volume when the grid is nonuniform. The state is

$$
r = r_o + ρ s,\qquad v = v_o + \dot ρ s + (ρ/T) (I-ss^T)w .
$$

The unit direction $s$ comes from two tangent-plane offsets about the first sight. The vector $w$ has two components on the same tangent basis and $T$ is the observed duration. Each fit uses Kepler propagation and Levenberg–Marquardt on the four free coordinates. Spherical logarithmic residuals avoid a right-ascension discontinuity and pole singularity.

With $q$ the squared great-circle error divided by the squared uncertainty, the loss is $q$ for Gaussian errors or $(ν+2)\log(1+q/ν)$ for a bivariate Student distribution when `student_nu` is positive. For that option the supplied uncertainty is the Student scale. Profile weights are proportional to prior mass times $\exp(-\sum loss/2)$. They compare fitted cells and omit within-cell uncertainty and integration over the four fitted coordinates. They depend on the grid, noise law and initial linear motion estimate. A converged cell alone establishes neither orbit uniqueness nor impact probability.

## Withheld directions

`score_followup(fit, later)` accepts only epochs strictly after the fitted arc. It reports the angular RMS in radians for each orbit and for the best training hypothesis. Its log score marginalises the *joint* later track over the fixed mixture. One orbit must explain every later observation. No later measurement updates the fitted weights.

[The checks](tests/check_short_arc.cpp) generate a circular orbit analytically, with the first sight on the polar axis. They test near-degenerate alternative cells, explicit prior masses, outlier resistance and a follow-up well beyond the training span. An optional DE440s comparison uses a four-hour track of Mercury as seen from Earth's centre at J2000 and holds out six geometric directions extending twelve hours beyond the fit. A fixed grid of 1,617 range–rate pairs yields about $1.9\times10^{-6}$ rad RMS on those directions. The observations are computed from the ephemeris, without instrument or atmospheric errors. The test skips this case if the local `jpl-de440s` cache is absent.
