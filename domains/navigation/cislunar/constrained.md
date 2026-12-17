# Constrained tracking and missed burns

[The constrained controller](include/navigation/cislunar/constrained.hpp) uses the transition matrices of [station keeping](include/navigation/cislunar/stationkeeping.hpp). It plans a short sequence at each departure, applies the first impulse and propagates the resulting state through the full nonlinear field. This separates a known blackout from an unexpected failure. [NASA's NRHO study](https://ntrs.nasa.gov/citations/20170001347) treats missed manoeuvres as distinct contingencies. [Atallah and Servadio](https://arxiv.org/abs/2507.19928) investigate nonlinear tracking across orbit families. Here the controller follows a fixed sequence of reference states with linearised predictions.

## Objective and limits

Call `constrained_tracking(field, path, scales, limits, cases)` in one frame and one unit system. Each `FlightCase` supplies an initial deviation, optional additive state-estimation and execution errors at each departure, and zero-based missed-burn indices. The estimate drives the command. The true state receives the applied burn. Future missed indices are hidden from the optimiser. The remaining budget accounts only for applied impulses. A zero cap, by contrast, is known throughout planning.

In scaled impulse coordinates $u$, predict the weighted arrival errors as $Au+d$. The affine term includes the current estimated deviation and reference propagation defects. Over each finite horizon solve

$$
\min \tfrac12\|Au+d\|^2+\tfrac12\|u\|^2,\qquad
\|u_i\|\le c_i,\qquad \sum_i\|u_i\|\le B .
$$

The Hessian $I+A^TA$ is positive definite. Accelerated projected gradient starts at the projected unconstrained solution. Projection preserves vector directions and sets their magnitudes to $\min(c_i,\max(0,|u_i|-λ))$, where bisection determines the budget multiplier $λ$ if the joint limit binds. The scaled projected-gradient residual tests convergence. Inspect `unconverged` before interpreting results. The same physical caps and remaining budget bound execution disturbances.

The output stores commanded and applied impulses, pre-burn states, cumulative costs, position errors and the equally weighted population covariance of terminal state errors. The corridor is an after-the-fact test at nodes only. No keep-out or continuous path constraint is enforced. A case count is a sensitivity study unless the supplied ensemble represents a calibrated probability distribution. No navigation filter, finite burn dynamics or manoeuvre recovery outside the selected horizon is implied.

## Replay and figure

[The checks](tests/check_constrained.cpp) include two-impulse analytic optima with an active future cap, a blackout, a joint budget and an unforeseen missed correction. They test ensemble moments and nominal flight plus all 24 single-burn failures on an Earth–Moon L1 Lyapunov orbit.

[The CSV generator](figure_constrained.cpp) emits the nominal and missed-first-burn cases over one 11.704-day period. Use the `navigation::cislunar` target. The rotating-frame offset starts at $(500,0,-100)$ m with no velocity error. The controller sees four departures ahead, each limited to 3 mm/s with 12 mm/s total. The first recovery impulse reaches its cap. Nominal and interrupted runs spend about 6.94 and 10.44 mm/s and end within 0.16 and 0.27 m of their targets. These are deterministic restricted-problem simulations. The first three columns give elapsed days and the two position error norms in metres. The last two give cumulative impulse magnitudes in m/s.
