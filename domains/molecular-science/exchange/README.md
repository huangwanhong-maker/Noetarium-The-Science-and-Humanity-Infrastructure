# Temperature replica exchange

[Hamiltonian exchange](hamiltonian.md) varies both temperature and interactions. It supports pair swaps, exact conditional assignments on small ladders and equilibrium hybrid Monte Carlo trajectories.

[Nonequilibrium switching](switching.md) estimates free-energy differences from driven forward and reverse paths. It tracks protocol work, integration error and heat separately.

The C++20 target `molecular_science::exchange` runs temperature replica-exchange molecular dynamics (REMD) on a common potential. It composes [Langevin propagation](../dynamics/) with Metropolis exchanges, tracks walker round trips and calls [sampling MBAR](../sampling/) to combine equilibrium configurations. The accompanying block jackknife keeps all temperature slots together when estimating uncertainty.

For a finite-grid [particle mesh](../mesh/) field, keep the default `fix_momentum=false`. Residual forces from charge assignment can give the final kick a small net momentum even after the thermostat removes centre-of-mass motion. Check net force as the mesh is refined.

## Minimal example

```cpp
#include <molecular_science/exchange/replicas.hpp>
#include <iostream>
#include <random>

int main() {
  namespace geo = molecular_science::geometry;
  using namespace molecular_science::exchange;
  std::mt19937_64 rng(10027);
  const Values temperatures{200,300,450,675};
  auto run = Ladder::from_positions(temperatures,{{}},{1},rng);
  const auto field = [](const geo::Positions& x) {
    return geo::Evaluation{312.5*norm2(x[0]),{-625*x[0]}};
  };
  for (int i = 0; i < 500; ++i) run.sweep(field,0.003,10,18,rng);
  run.reset_statistics();
  Values energy;
  for (int i = 0; i < 5000; ++i) {
    auto frame = run.sweep(field,0.003,10,18,rng);
    energy.insert(energy.end(),frame.potential.begin(),frame.potential.end());
  }
  const auto m = temperature_mbar(temperatures,energy,energy,360,500);
  std::cout << m.mean.value << " +/- " << m.mean.standard_error << " kJ/mol\n";
  for (auto edge : run.edges()) std::cout << edge.acceptance() << '\n';
  for (auto walker : run.walkers()) std::cout << walker.round_trips << '\n';
}
```

The example estimates the configurational energy at an unsampled 360 K. Each saved sweep contributes four samples in increasing temperature order. The final argument 500 is the number of saved sweeps per block, giving ten contiguous blocks. The benchmark uses a harmonic potential, for which the exact target mean is $3RT/2$.

## States and exchanges

[Ladder](include/molecular_science/exchange/replicas.hpp) accepts a strictly increasing vector of positive temperatures in kelvin and one `dynamics::State` per temperature, with identical masses, particle order and time. `from_positions` instead copies one initial geometry and draws independent Maxwell velocities using the caller's random generator. Positions use nm, masses daltons, time ps, velocities nm/ps and energies kJ/mol. With `fix_momentum=true` the bath removes total momentum. Use this option only for translation-invariant forces with at least two particles.

`sweep(field,dt,steps,friction,rng)` first advances every slot with [BAOAB](https://arxiv.org/abs/1304.3269), using a positive timestep in ps and friction in ps⁻¹. Then it attempts disjoint nearest-neighbor pairs, alternating the first pair between slots (0,1) and (1,2). Two replicas attempt their only pair every sweep. Each pair satisfies detailed balance at equilibrium. The [deterministic even–odd schedule](https://academic.oup.com/jrsssb/article/84/2/321/7056147) can direct walkers through several temperatures across successive sweeps. `exchange_only(field,rng)` applies just the exchange kernel at fixed configurations. This is useful for testing the assignment probabilities.

For $\beta_i=1/(RT_i)$ and potential energies $U_i$, the log acceptance ratio is

$$
\log r=(\beta_i-\beta_j)(U_i-U_j).
$$

On acceptance a walker moving from $i$ to $j$ takes its coordinates and its velocities scaled by $\sqrt{T_j/T_i}$. Its reduced kinetic energy is invariant and the two velocity Jacobians cancel. This is the [Sugita–Okamoto temperature exchange](https://www.sciencedirect.com/science/article/pii/S0009261499011239) for identical masses and a temperature-independent potential. A state-specific bias, solute tempering or temperature-dependent potential would require cross-evaluating different Hamiltonians. The present sampler uses a common field for all slots.

Each `Frame` contains the **post-exchange** `potential` and `kinetic` arrays and `walker` identifiers in temperature order. `at(i)` gives the state currently at slot i and `labels()` maps slots to walkers. `edges()[i]` counts proposals on (i,i+1). `walkers()[id]` counts endpoint samples, completed cold–hot–cold trips and their duration in sweeps. Counting begins when a walker first reaches the cold endpoint, including the initial observation. Returning to cold without reaching hot leaves the clock running. Completed trips exclude censored final excursions. `acceptance()` and `mean_trip_sweeps()` return zero if their denominators are zero. `reset_statistics()` restarts counts at the current assignment while retaining the physical states and exchange parity. A failed force or swap calculation leaves the ladder unchanged. The caller's RNG and field side effects can advance on failure.

## Combining configurations

[statistics.hpp](include/molecular_science/exchange/statistics.hpp) uses the existing [multistate Bennett acceptance ratio](https://arxiv.org/abs/0801.1426) solver. It expects equilibrated, uniformly spaced saved sweeps. Use a common measure and a common zero of energy across temperatures.

* `temperature_mbar(temperatures, potential, observable, target_kelvin, sweeps_per_block)` builds all reduced potentials $U(x)/(RT_i)$. For K slots, index `sweep*K+i` holds the observable and potential of slot i in that sweep. Supply a configurational observable such as energy, squared distance or a binary basin indicator.
* `block_mbar(u, target, observable, sweeps_per_block)` also handles synchronized data from fixed umbrella windows or other equilibrium simulations. Row `u[k]` contains the reduced potential of state k on **every** sample in the same sweep-major order. `target` is one row for the target ensemble. Each sweep must contain one sample per sampled state.
* `blocked_mean(series, width)` estimates the mean and standard error of a scalar time series from equal-length, nonoverlapping block means.

`Multistate` returns `mean`, `variance`, `free_energy` and `states` with `value` and `standard_error`. Variance is the target population variance of the observable. For an energy observable, $\mathrm{Var}(U)/(RT^2)$ is the configurational contribution to the molar heat capacity for this temperature-independent potential. The free energies refer to configurational normalizations $f_i-f_0=-\log(Z_i/Z_0)$, excluding momentum factors. Comparing different temperatures therefore gives a dimensionless log ratio. The overall energy reference matters at different temperatures.

## Correlation and overlap

Exchanges couple trajectories across temperatures. A [block jackknife for correlated observations](https://doi.org/10.1214/aos/1176347265) retains the joint history by removing the same contiguous interval from **all** slots. Each of B equal-size deletions refits MBAR and recomputes target weights, observables and normalizations. The reported value uses the full data. For deleted estimates $\theta_{-b}$ the standard error is

$$
\widehat{\mathrm{SE}}(\theta)=
\sqrt{\frac{B-1}{B}\sum_b (\theta_{-b}-\bar\theta_{-})^2}.
$$

At least two complete blocks are required. Use many more in practice. Vary the block width until the error stabilizes, retain enough blocks and compare independent starting configurations. The calculation costs B+1 MBAR solves. [Asymptotic correlated MBAR analysis](https://pmc.ncbi.nlm.nih.gov/articles/PMC10845960/) gives another approach to uncertainty. [Equilibration diagnostics](https://pmc.ncbi.nlm.nih.gov/articles/PMC11736681/) are especially important when sample histories contain long initial transients.

`overlap_gap` measures the sampled-state overlap spectrum for the full fit. `weakest_gap` includes all deleted fits. A disconnected fit or iteration failure aborts the calculation. `MbarOptions::minimum_gap` can impose a stricter lower bound. `weight_effective_count` is the reciprocal of the sum of squared target weights. It ignores time correlation. A large effective count, rapid round trips and a well-connected overlap graph can still miss an unvisited basin. Inspect all three diagnostics alongside state populations.

## Verification and limits

[The checks](tests/check_exchange.cpp) use exact assignment probabilities for a two-replica exchange, deterministic velocity and label permutations and a constrained total momentum test. For three independent harmonic coordinates, $U_i/(RT_i)$ follows a Gamma distribution of shape 3/2. The reference acceptance is twice the probability that the colder slot has larger potential energy, evaluated by a beta integral. The suite also tests equipartition, configurational partition ratios and reweighting to an unsampled temperature.

A second benchmark uses a tilted double well $U(q)=14(q^2-1)^2+1.6q$ kJ/mol with $q=x/(0.2\ \mathrm{nm})$ and two independent transverse harmonics. The right-basin probability at 300 K is 0.22669 by independent one-dimensional quadrature. In a seeded GCC run, five temperatures spanning 200–1250 K gave 0.21489 with estimated standard error 0.01037. Finite trajectories vary with the random stream and library implementation.

Additional checks compare uncertainty against a closed-form two-window MBAR equation, synchronized repeats and the exact covariance sum of a stationary AR(1) process. They also exercise a case where deletion of the only bridging block disconnects the sampled states.

This is serial equilibrium sampling with a fixed ladder and unconstrained Cartesian dynamics. Check finite-timestep bias and convergence of each basin. Exchange discontinuities preclude interpreting the slot histories as physical kinetics. More recent methods include [simulated solute tempering](https://doi.org/10.1021/acs.jctc.5c00950) and [generative replica exchange](https://doi.org/10.1021/acs.jctc.6c01119) using learned proposals. Those approaches change the ensemble or the proposal density and require their own acceptance rules.
