# `astronomy::symbolic`

Header-only C++20 symbolic dynamics, Farey--Markov memory, Clock--Fibre execution, and coupled astrodynamical benchmark module for the `astronomy` domain (`ADR 0253`).

## Headers

- `include/astronomy/symbolic/sturmian_farey.hpp`: Exact Sturmian mechanical word generator, $O(N^2)$ circular and linear balance verifiers, exact integer-arithmetic open Farey slope-interval solver, factor complexity counter $p(n)$, and exact finite-horizon Farey--Markov transition builder.
- `include/astronomy/symbolic/clock_fibre.hpp`: Generic deterministic Clock--Fibre composition engine separating event worldlines (Clock) from state-space transformations (Fibre), including reduced 3-body syzygy stack reduction, Doron-Arad and Mossel's area-preserving counter ($ab \pm 1$), the `AD22` exact finite coupled audit (conservation intact versus broken coupling caught, hydrogen non-commuting order contrast $1/4$), and Proposition 4 microcanonical negative-heat-capacity Landauer heat ratios and virial $N$-star binding-energy fractions.
- `include/astronomy/symbolic/sitnikov_kozai.hpp`: Yoshida 4th-order symplectic Sitnikov integrator (`denom_D = 1600/3200`) and the `AD23` hierarchical Kozai--Lidov + equilibrium-tide Clock--Fibre impulse compiler paired against direct RK4 secular-ODE integration.

## Verification

Build and run via CMake (`check_astronomy_symbolic`) or directly:

```bash
g++ -O3 -std=c++20 -Idomains/astronomy/symbolic/include \
    -Ifoundations/calx/verification/include \
    domains/astronomy/symbolic/tests/check_symbolic.cpp \
    -o /tmp/check_astronomy_symbolic && /tmp/check_astronomy_symbolic
```
