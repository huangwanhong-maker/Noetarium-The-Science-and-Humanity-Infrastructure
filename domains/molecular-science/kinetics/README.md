# Molecular kinetics from observed paths

A minimum-energy path can locate a saddle between two structures. A time series can also reveal how long a molecule waits, how quickly a successful crossing proceeds and how often it returns without reaching its destination. Those questions depend on the observation interval and state definitions.

Link `molecular_science::kinetics` with C++20. Transitions run from **rows to columns**. All times use the unit of the lag interval supplied to the model. A trajectory input consists of integer labels assigned outside the library. Use [geometry](../geometry/) to calculate structural features and [pathways](../pathways/) to investigate saddle points. The [reaction network module](../reactions/) handles concentrations and rate laws.

## A short exact example

```cpp
#include <molecular_science/kinetics/reactive.hpp>
#include <iostream>

int main() {
  using namespace molecular_science::kinetics;
  Matrix c(3);
  c.a = {50,50,0, 25,50,25, 0,50,50};
  auto fit_result = fit(c,2.);
  const auto& chain = fit_result.model;
  auto r = reaction(chain,{{0},{2}});
  auto t = first_passage(chain,{2});
  auto routes = decompose(r.current,{{0},{2}},5);
  std::cout << t.mean[0] << ' ' << r.duration << ' '
            << r.forward[1] << ' ' << routes.extracted << '\n';
}
```

The output is `16 6 0.5 0.0625`. Starting at state 0, the mean time to first reach 2 is 16. A successful path takes only 6 on average from the last visit to 0. From state 1 the chance of reaching 2 before 0 is one half. One route carries the full net current of 0.0625 transitions per observation step. The time includes the final step into the destination.

## Constructing a model

[model.hpp](include/molecular_science/kinetics/model.hpp) provides estimation and prediction.

1. `counts(n, trajectories, lag)` counts all pairs separated by `lag` frames **within** each contiguous segment. States range from 0 to $n-1$. A missing frame, encoded as $-1$, breaks a segment, even for pairs with both endpoints measured. `Sampling::disjoint` takes steps of one lag starting at the first frame of each segment. Sliding counts share observations. Their total overstates the effective sample size.
2. `fit(c, interval)` takes a square matrix of counts and a positive physical time per counted transition. With data recorded every 0.5 ps, a lag of 8 frames means `interval = 4` in ps. Fractional nonnegative counts define a weighted likelihood. The default fit enforces detailed balance. Use `Constraint::unrestricted` for independent row normalization. No pseudocounts, row deletion or connectivity selection occur. The directed support must be strongly connected. Select a communicating set explicitly if the data warrant it and report the excluded mass.
3. `Model(P, interval)` also accepts a given row-stochastic matrix and solves for its stationary populations. An optional third argument supplies the populations for validation. `reverse()` returns the stationary time-reversed transition matrix. `power(k)` uses repeated squaring.
4. `relaxation(model)` returns the nonstationary reversible modes ordered by eigenvalue magnitude. It diagonalizes the symmetric similarity transform with entries $\sqrt{P_{ij}P_{ji}}$. A mode with eigenvalue $\lambda$ has decay time $-\tau/\log|\lambda|$. A negative eigenvalue also alternates. Magnitudes within 32 machine epsilons of one give infinite reported time because the gap is unresolved. A period-two chain can have a genuinely nondecaying alternating mode.
5. `validate(model, held_counts, k)` compares $P^k$ with fresh observations **at lag $k\tau$**. It reports total variation by starting state and a mean weighted by validation row counts. It also reports mean log probability per transition. If any positive count has zero model probability, the log score is absent and `unsupported_fraction` gives the fraction of such observations. An unobserved origin has no empirical row score.

### Estimating an equilibrium transition law

For a stationary reversible chain write $W_{ij}=\pi_i P_{ij}=W_{ji}$. The model maximizes $\sum c_{ij}\log P_{ij}$ over symmetric fluxes with nonnegative entries. [Trendelkamp-Schroer and colleagues](https://arxiv.org/abs/1507.05990) discuss estimation and uncertainty. Simply adding the reverse counts changes the likelihood when the origin and destination marginals differ.

At a solution set $c_i=\sum_j c_{ij}$ and $x_i=\log(c_i/\pi_i)$ up to a common shift. The fitted symmetric flux before normalization satisfies

$$
W_{ij}=\frac{c_{ij}+c_{ji}}{e^{x_i}+e^{x_j}},\qquad W_{ii}=c_{ii}e^{-x_i}.
$$

Requiring $\sum_j W_{ij}=c_i e^{-x_i}$ gives the score equations of a convex function of $x$,

$$
\sum_{i<j}\left[c_{ij}\log(1+e^{x_j-x_i})+c_{ji}\log(1+e^{x_i-x_j})\right].
$$

The Hessian is a weighted graph Laplacian. The implementation fixes the last coordinate, uses a damped Newton solve and reports the maximum absolute score relative to the corresponding off-diagonal row count. A failed solve, loss of support or exhausted iteration budget raises an exception. This dense implementation has cubic cost per iteration. Detailed balance is a modeling assumption. Driving a system or binning irreversible trajectories can invalidate it.

## Stationary paths

[reactive.hpp](include/molecular_science/kinetics/reactive.hpp) works with any irreducible finite model, including a driven stationary current. Choose disjoint nonempty sets $A$ and $B$. The [transition path theory convention](https://deeptime-ml.github.io/latest/notebooks/tpt.html) separates forward and backward questions.

| Result | Meaning |
|---|---|
| `forward` | Probability $q_i^+$ of reaching $B$ before $A$. Boundary values 0 on $A$, 1 on $B$. |
| `backward` | Probability $q_i^-$ that the last visit to either set was to $A$. Solve in reversed time with values 1 on $A$, 0 on $B$. |
| `density` | $\pi_i q_i^- q_i^+$, the unconditional probability of being in the interior of a reactive path |
| `traffic` | $F_{ij}=\pi_i q_i^-P_{ij}q_j^+$ including holding steps |
| `current` | $\max(F_{ij}-F_{ji},0)$, giving zero on the diagonal |
| `crossing_probability` | $\nu=\sum_{i\in A,j} F_{ij}$, also checked against the flow entering $B$ |
| `source_history` and `rate` | $H=\sum_i\pi_i q_i^-$ and $\nu/(\tau H)$ |
| `duration` | $\tau(1+\sum_i\pi_i q_i^-q_i^+/\nu)$, including direct steps from $A$ to $B$ |
| `conditional_time` | Expected remaining time to $B$ conditional on success before $A$. Absent where success has probability zero. |

The two committors satisfy the respective harmonic equations outside the basins. Only at detailed balance is the backward calculation always reducible to $1-q^+$. For conditional time solve $(I-P_{II})u=q^+_I$ on the interior $I$, then divide by $q^+$ and multiply by the lag. `first_passage` instead absorbs only on the target, allowing arbitrarily many failed excursions. Its variance follows the law of total variance, avoiding subtraction of large raw moments. In a source containing multiple states, the inverse of the reaction rate need not equal the first-passage time from a particular starting state.

`decompose(current, basins, max_routes)` repeatedly extracts a path with the largest possible bottleneck capacity. It subtracts that amount from every edge of the path and returns routes, extracted flux and the residual matrix. Equal capacities can lead to multiple valid decompositions. A truncated result omits routes. Nonequilibrium currents can also leave a circulating residual. Report the flux fraction captured before interpreting a small number of paths.

## Driven experiments and uncertainty

[driven.hpp](include/molecular_science/kinetics/driven.hpp) implements the finite-window setting in [Helfmann and colleagues](https://arxiv.org/abs/2002.07474). `finite_window(initial, kernels, durations, basins)` accepts one stochastic matrix and one positive time per interval. The protocol can be reducible. At each time the forward pass propagates the joint probability of location and source history, setting that history on $A$ and clearing it on $B$. A backward pass computes the probability of reaching $B$ first by the end of the window. Unsupported marginal states require no reversed conditional probabilities.

Only paths with both a last source visit and a target arrival inside the window count. `epochs` records successful departures, arrivals, location probabilities and interior reactive masses. `traffic` holds the time-indexed edge probabilities. Summed departures equal summed arrivals. Their sum on either side is the **expected number** of completed paths, possibly greater than one. The mean duration weights all successful edges by interval length and divides by expected completions. It is absent if no path completes. For $T$ intervals this takes $O(Tn^2)$ work and storage.

[uncertainty.hpp](include/molecular_science/kinetics/uncertainty.hpp) provides `jackknife(block_counts, interval, observable)`. Supply at least three separately counted blocks of equal total weight. Each deletion refits the model and recomputes a vector-valued observable. The covariance uses $(B-1)/B$ times the sum of outer products of deviations from the deletion mean. Choose independently sampled blocks, or blocks long enough for the dependence relevant to the observable to decay. Loss of connectivity in a deletion is an estimation failure. No deletion is silently discarded.

## Three simulations of alanine dipeptide

The [mdshare archive from Freie Universität Berlin](https://markovmodel.github.io/mdshare/ALA2/) contains three independent simulations at 300 K, each with 250,000 angle pairs at one picosecond intervals. This example uses the precomputed backbone dihedrals. The underlying data sources request citation of [Nüske and colleagues](https://arxiv.org/abs/1701.01665) and [Wehmeyer and Noé](https://doi.org/10.1063/1.5011399). The analysis below uses a separate, deliberately coarse partition.

Use degrees in $[-180,180)$. Divide $\phi$ into three sectors with boundaries at $-112,0,120$ and $\psi$ into two with boundaries at $-100,60$. Number each sector that crosses the angular seam 0 and number the others in increasing angle order, including the lower endpoint. Label states by twice the $\phi$ sector plus the $\psi$ sector. The source is state 0 and the target is state 5. This partition is illustrative and has not been optimized for slow processes.

Fit reversible models on the first two records. Reserve the third record for prediction at 1,000 ps, independent of the fitted lag. Count overlapping pairs separately in each record. Below, TV is mean total variation at that prediction horizon. The final column is an approximate error for the waiting time from ten 50 ns blocks. Each block drops pairs spanning its boundary, so the full blocked estimate can differ slightly from the unsplit estimate.

| Lag (ps) | Slow relaxation (ps) | Mean first passage (ns) | Mean transition path (ps) | Held-out TV | Block SE (ns) |
|---:|---:|---:|---:|---:|---:|
| 1 | 1,079.8 | 44.52 | 10.55 | 0.01713 | 14.05 |
| 2 | 1,248.1 | 51.46 | 15.01 | 0.01629 | 14.81 |
| 5 | 1,376.3 | 56.79 | 28.14 | 0.01662 | 15.47 |
| 10 | 1,423.6 | 58.83 | 45.89 | 0.01701 | 15.77 |
| 20 | 1,445.6 | 59.88 | 80.13 | 0.01716 | 15.93 |
| 50 | 1,447.3 | 60.57 | 197.00 | 0.01712 | 16.05 |
| 100 | 1,428.2 | 60.85 | 393.75 | 0.01697 | 16.08 |
| 200 | 1,379.8 | 61.18 | 807.84 | 0.01673 | 16.09 |

The 1 ns prediction score varies little across this scan. It weights frequently visited origins more heavily. Inspect rare origins and event counts before treating the fitted time scales as reliable. Slow relaxation changes modestly between 20 and 100 ps while apparent crossing duration increases almost fivefold. Observations separated by a coarse lag omit short excursions, so the model cannot resolve a continuous-time crossing on scales well below that lag. The records share a simulator and modeling assumptions. The block estimate is conditional on these assumptions and the chosen partition, and block independence is approximate.

### Reproduction

Run the three deterministic suites without data. For the optional analysis install NumPy and SciPy. The [reference program](tests/alanine.py) verifies the SHA-256 digest of the compressed angle archive. Omit `--download` on subsequent runs.

```sh
b=build/kinetics
cmake -S domains/molecular-science -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --target check_molecular_science_kinetics \
  check_molecular_science_reactive check_molecular_science_driven
ctest --test-dir "$b" -R '^check_molecular_science_(kinetics|reactive|driven)$' --output-on-failure
python domains/molecular-science/kinetics/tests/alanine.py \
  "$b/check_molecular_science_reactive" --cache "$b" --download
```

[Estimator checks](tests/check_kinetics.cpp) include direct likelihood differentiation with respect to symmetric log fluxes, rare exits and unsupported held-out transitions. [Stationary checks](tests/check_reactive.cpp) cover geometric waiting times, a directed ring, route decomposition, circulation and whole-block deletion. [Finite-window checks](tests/check_driven.cpp) enumerate complete paths for each test protocol.

The Python calculation estimates all observed symmetric edge fluxes directly, fixing one to set the scale. It solves the likelihood score equations with SciPy least squares, uses absorbing-chain fundamental matrices for both stopping rules and repeats every deletion. It compares **1,280 quantities** including time scales, population, current, predictions and covariance entries across eight lags.

## Current research and limitations

Finite state labels discard information. Useful comparisons vary the observed features and their discretization while holding the test records and physical horizons fixed. Several recent preprints describe alternatives.

| Direction | What changes | What to validate |
|---|---|---|
| [Learning molecular kinetics](https://arxiv.org/abs/2609.17736) | Estimate slow coordinates or committors in a feature space. | Split entire trajectories before fitting features. Check predictions against direct shooting probabilities at held-out configurations. |
| [Variational multistate committors](https://arxiv.org/abs/2609.04449) | Share features across several basins and transitions. | Check positivity, boundary values and probability sums. Compare the rarest transition channels separately. |
| [Generalized master equations](https://arxiv.org/abs/2606.28289) | Include memory when projected dynamics depend on earlier states. | Evaluate forecasts at several horizons and changes in the initial preparation. Compare with the one-lag model at equal observation cost. |

These calculations assume the chosen observation schedule and stationary dynamics for the fitted estimator. Do not interpret arbitrary steps of an enhanced-sampling or replica-swapping algorithm as physical time. The driven calculation takes transition kernels as input. Inferring those kernels from incomplete observations is a separate problem.
