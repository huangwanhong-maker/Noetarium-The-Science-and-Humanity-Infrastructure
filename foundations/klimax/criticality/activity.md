# Activity and extinction on finite rings

A finite ring can stay active for a long time, although its only permanent state is complete inactivity. A snapshot of surviving runs and a time average from the middle of long-lived runs answer different questions. [activity.hpp](include/klimax/criticality/activity.hpp) computes both, along with the probability that a run reaches a specified age.

Link `klimax::criticality`. Each active site becomes inactive at rate 1. Each inactive site becomes active at rate $\lambda k/2$, where $k$ counts its two active nearest neighbors. The ring is periodic, updates are asynchronous, and there is no external activation. All times are in units of the inverse deactivation rate. The choice of $\lambda/2$ per directed contact matters when comparing rates across papers.

```cpp
#include <klimax/criticality/activity.hpp>
#include <iostream>

int main() {
  using namespace klimax::criticality::activity;
  Ring ring(12);
  double lambda = 3.297848;
  auto q = conditioned(ring, lambda);
  auto middle = interior(ring, lambda, q);
  auto run = advance(ring, lambda, ring.start(1), 20.);
  std::cout << ring.size() << " classes including zero\n"
            << q.observables.density << " late survivor density\n"
            << middle.density << " density inside long runs\n"
            << q.lifetime << " mean remaining time in the survivor law\n"
            << run.extinction_probability << " chance of extinction by time 20\n";
}
```

The 12-site example has 224 classes. In the long-time limit the density among survivors is 0.53542. The density in the interior of long surviving trajectories is 0.55306. The mean remaining lifetime from the survivor distribution is 45.31. Starting from a single active site gives a different time-dependent risk of extinction.

## Three ways to observe a run

### Finite observation time

`Ring(L)` enumerates the $2^L$ binary configurations for $3\le L\le20$. Bit $i$ indicates activity at site $i$. Rotations and reflections yield the same total rates to every configuration class. The resulting process on classes therefore describes the class probabilities exactly even when a particular starting configuration breaks symmetry. It cannot recover an absolute orientation. Use `index(mask)` to retrieve a class and `start(mask)` for a concentrated initial law. Orbit 0 contains the absorbing state. Its mass is zero in each conditional law.

`advance` uses continuous-time uniformization. If $W$ is the full generator with row origins and $b$ the largest exit rate, a Poisson number of steps with mean $bt$ and transition matrix $I+W/b$ generates the law at time $t$. The solver divides the interval into chunks with Poisson mean at most 16. At each chunk boundary it records extinction and renormalizes the survivors. It adds the log survival probabilities, avoiding direct multiplication of tiny probabilities.

* `conditional` describes the survivors. Multiply their density by $\exp(\text{log_survival})$ to obtain the unconditional active fraction.
* `extinction_probability` includes all extinctions up to the horizon. Near one, keep `log_survival` to preserve the remaining probability.
* `omitted_bound` sums geometric upper bounds for the omitted Poisson tails in the chunks. It addresses absolute series truncation. Conditioning can increase errors, and roundoff is separate.

The implementation refuses a zero initial mask, a mass deficit, a negative rate and intervals that exceed the requested work budget.

### Late snapshots among survivors

With state 0 removed, let $Q$ be the killed generator. Its diagonal still includes all exits. The limiting conditional distribution $q$ satisfies

$$
qQ=-\alpha q,\qquad q\boldsymbol 1=1,\qquad
\alpha=\sum_{C:\,|C|=1} q_C .
$$

Only extinction of one remaining site sends a run directly to zero. Starting from $q$, survival is exponential with mean $1/\alpha$. `conditioned` implements the balance iteration used in [Dickman's exact small-system calculation](https://arxiv.org/abs/0709.3774). For each active class, divide incoming probability flow by exit rate minus the current hazard. Mix three quarters of the proposal with one quarter of the previous law and renormalize. Damping breaks a parity oscillation caused by changing one site at a time. At $\lambda=0$ the limiting law is concentrated on the class of a single survivor.

`residual` is the sum of absolute left eigenvector defects. A second relative test checks the singleton balance when extinction is rare. The tolerance controls these tests, without placing a general bound on eigenvector error for a poorly separated spectrum.

### Interior of long-lived trajectories

Let $h$ be a positive right eigenvector of $Q$ for the same eigenvalue, with $qh=1$. The process conditioned to continue indefinitely has jump rates $Q_{ij}h_j/h_i$ for distinct active states. Its stationary law is $q_i h_i$. See the [conditioning and convergence theory](https://arxiv.org/abs/1712.08092).

Here [contact process self-duality](https://sites.math.duke.edu/~rtd/DoG/Chapter5.pdf) gives $h$ without a second eigenproblem. For initial set $S$, the probability of intersecting set $T$ at time $t$ equals the corresponding probability starting from $T$ and testing $S$. Take $T$ from the orbit-symmetric lift of $q$. Conditioning the process started at $T$ on survival leaves that same law. Hence a right eigenfunction at $S$ is the probability that a draw from the lifted law intersects $S$.

`interior` divides each class probability among its members. A subset sum transform gives the probability of drawing a subset of $S^c$ for all $S$ in $O(L 2^L)$ time. Its complement yields the right weights up to normalization. The implementation checks the right eigenvector residual before returning the transformed probabilities. Each `rate(from, edge)` uses the corresponding exit from `ring[from].edges`. Exits to zero have transformed rate zero.

## Finite-size contrasts

[The reference point in Dickman (2007)](https://arxiv.org/abs/0709.3774) is $\lambda=3.297848$ for the infinite chain. The table evaluates the finite models at that rate. The density $\rho$ and the dimensionless ratio $R=\langle n^2\rangle/\langle n\rangle^2$ refer to the survivor distribution of the number $n$ of active sites. The final column uses the interior law instead.

| Sites | Classes including zero | Density | Ratio | Lifetime | Interior density |
|---:|---:|---:|---:|---:|---:|
| 4 | 6 | 0.70128 | 1.12405 | 8.42 | 0.72371 |
| 8 | 30 | 0.59172 | 1.14659 | 24.21 | 0.61139 |
| 12 | 224 | 0.53542 | 1.15437 | 45.31 | 0.55306 |
| 16 | 2,250 | 0.49858 | 1.15839 | 70.89 | 0.51485 |
| 20 | 27,012 | 0.47168 | 1.16088 | 100.45 | 0.48694 |

`crossing(small, large, left, right)` bisects a sign change of $R_\mathrm{small}-R_\mathrm{large}$. The estimated crossing moves from 3.89832 for sizes 6 and 7 to 3.57825 for 9 and 10 and 3.49213 for 11 and 12. The final bracket width measures numerical precision. Finite-size drift here is much larger.

At a common crossing, divide the logarithm of each large-to-small ratio by the logarithm of the length ratio. The negative density slope estimates $\beta/\nu_\perp$, the lifetime slope estimates $z$ and the slope from $\partial R/\partial\lambda$ estimates $1/\nu_\perp$. The derivative uses a central difference. Vary its step, inspect the overlap of the two curves and compare several size pairs before interpreting effective exponents.

The [2026 study of a hybrid one-dimensional process](https://arxiv.org/abs/2608.10948) explores different activation rules. The reduction and especially the right eigenvector formula depend on symmetry and duality of the process specified here. They require a fresh justification for other rules.

## Independent checks

```sh
cmake -S foundations/klimax -B build/klimax -DCMAKE_BUILD_TYPE=Release
cmake --build build/klimax --target check_klimax_absorbing
ctest --test-dir build/klimax -R absorbing --output-on-failure
python foundations/klimax/criticality/tests/absorbing_reference.py build/klimax/check_klimax_absorbing
```

[The deterministic checks](tests/check_absorbing.cpp) independently enumerate every row through 12 sites, verify the transformed stationary law, propagate in stages and check independent deactivation, extremely short times and survival well below floating-point underflow. [The SciPy comparison](tests/absorbing_reference.py) assembles the full sparse generator before deleting zero. It solves for both eigenvectors and uses a matrix exponential for finite times. The 608 comparisons cover three rates per ring for sizes 3 through 10, four ratio crossings and their derived exponents.
