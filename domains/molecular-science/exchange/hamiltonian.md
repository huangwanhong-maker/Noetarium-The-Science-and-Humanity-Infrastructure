# Hamiltonian replica exchange

[`hamiltonian.hpp`](include/molecular_science/exchange/hamiltonian.hpp) samples multiple equilibrium states with independently chosen Hamiltonians and temperatures. The molecular coordinates, mass vector and integration measure are common. A fixed slot carries a coupling label and a temperature. A walker carries a configuration and velocities, and may visit several slots.

## Choosing a method

| Method | When it helps | Cost or limitation |
| --- | --- | --- |
| [Temperature exchange](include/molecular_science/exchange/replicas.hpp) | The field is common and temperature helps cross barriers | Heating the full system can require closely spaced replicas. The existing Langevin propagation has timestep error |
| [Multidimensional exchange](https://pubs.aip.org/aip/jcp/article-abstract/113/15/6042/453388/Multidimensional-replica-exchange-method-for-free) | Vary umbrella positions, spring constants, interactions or temperature | Each exchange requires cross energies. The user supplies physically appropriate intermediate potentials |
| [Replica exchange as Gibbs sampling](https://arxiv.org/abs/1105.5749) | Rearrange several assignments together | Exact conditional permutation costs grow exponentially with the number of slots |
| [Infinite swapping](https://dukespace.lib.duke.edu/items/343776b3-5b08-45eb-813b-effe7194957b) | Average over rapidly switching assignments in the evolution law | Requires a different dynamical construction. This implementation draws a discrete assignment after each local sweep |
| [Hybrid Monte Carlo](https://www.sciencedirect.com/science/article/abs/pii/037026938791197X) | Correct timestep bias in equilibrium sampling by accepting or rejecting whole local trajectories | Bad integrator settings can cause rejection or resonance. Accepted trajectories and refreshed momenta give no physical clock |
| [Bidirectional switching](switching.md) | Only endpoints are equilibrated and paths can be driven between them | Requires overlap of forward work with negated reverse work, including shadow work |

Contemporary methods combine these techniques. [Force tempering with replica exchange](https://doi.org/10.1021/acs.jpcb.3c07081) studies biased forces and selective interaction scaling. [A 2026 comparison of umbrella workflows](https://doi.org/10.1021/acs.jctc.6c00246) investigates how initialization, replica strategies and multistate reweighting affect convergence. Separate tests of initialization, local sampling, assignment mixing and target overlap matter even when exchanges are frequent. For a selective Hamiltonian, pass the complete modified energy and its forces at each label. The library makes no assumptions about how pair interactions are partitioned.

## A three-slot example

The unmeasured target is a translated harmonic well centered at 0.12 nm. The first two slots differ in both temperature and coupling. The last two have the same temperature.

```cpp
#include <molecular_science/exchange/hamiltonian.hpp>
#include <iostream>

int main() {
  namespace hx = molecular_science::exchange::hamiltonian;
  namespace geo = molecular_science::geometry;
  const molecular_science::dynamics::State initial{{{}},{{}},{1}};
  hx::Ladder ladder({{0,280},{.5,300},{1,300}}, {initial,initial,initial});
  const auto trap = [](const geo::Positions& x, double l) {
    const auto d = x.front()-geo::Vec3{.16*l,0,0};
    return geo::Evaluation{25*norm2(d),{-50*d}};
  };
  std::mt19937_64 rng(56);
  hx::Samples samples;
  for (int n = -100; n < 2000; ++n) {
    const auto f = ladder.sweep(trap,{.07,3},hx::Kernel::conditional,rng);
    if (n < 0) continue;
    std::vector<double> target, y;
    for (std::size_t i = 0; i < f.walker.size(); ++i) {
      const auto& x = ladder.at(i).x;
      target.push_back(trap(x,.75).energy/(geo::gas_constant*300));
      y.push_back(x.front().x);
    }
    samples.append(f,target,y);
  }
  const auto result = samples.estimate(100);
  std::cout << result.mean.value << " +/- " << result.mean.standard_error
            << " nm, exact 0.12 nm\n";
}
```

A development run yielded 0.11962 ± 0.00334 nm. RNG implementations may vary. The example uses kJ/mol, nm, daltons, ps and kelvin. `Hmc{dt,steps}` specifies the local proposal duration in integrator steps. The argument to `Samples::estimate` is the number of **saved sweeps per block**.

## Sampling law

Write $u_{ij}=U_i(x_j)/(RT_i)$ with **row = Hamiltonian, column = configuration**. The equilibrium law over slots has configurational density proportional to $\exp(-\sum_i u_{ii})$. A proposal exchanging slots $i$ and $j$ therefore has log Metropolis ratio

$$
\ell=u_{ii}+u_{jj}-u_{ij}-u_{ji}.
$$

When walker $j$ moves to slot $i$, its velocities are scaled by $\sqrt{T_i/T_j}$. This preserves kinetic energy divided by temperature. Equal dimensionality and a shared mass vector ensure that the product of all velocity Jacobians is one. Positions remain unwrapped. There is no removal of translational momentum and there are no holonomic constraints, volume changes or momentum-dependent potentials.

The local step in `Ladder::sweep` first draws Maxwell velocities at the slot temperature. A velocity Verlet trajectory proposes a new phase point with final momenta reversed. The resulting volume-preserving involution has log acceptance ratio $(H_{\rm old}-H_{\rm trial})/(RT_i)$. Rejecting retains the previous position and freshly drawn velocities. Clocks remain fixed through these Monte Carlo moves. The API also supports `exchange_only`, which keeps the unordered configurations fixed. This pure assignment kernel does not explore new conformations.

- `Kernel::neighbors` attempts disjoint pairs, alternating even and odd first slots. A two-slot system attempts its one pair every sweep. Each parity preserves equilibrium. Full-cycle composition need not be reversible.
- `Kernel::conditional` draws a new permutation from the conditional law given the current configurations. There is no second Metropolis test. It can move a walker multiple slots in a single sweep. This improves assignment mixing only to the extent permitted by the cross energies.

A frame reports the persistent `walker` identities and source slots `origin` in final slot order. `local` refers to the fixed slots **before** exchange. `swaps` lists proposed neighbor pairs, including rejected pairs. `reduced` holds the full cross matrix **after** exchange. A sweep with $K$ slots and $L$ local steps calls the field $K^2+KL$ times, reusing each diagonal energy. Pure exchange costs $K^2$ evaluations. These counts include all cross energies even for the neighbor kernel to support reweighting. If a call throws, states, labels, sweep counter and neighbor parity are preserved. The caller owns the RNG and side effects of external fields.

### Exact small-ladder assignments

For a permutation $p$ assigning column $p_i$ to row $i$, its conditional mass is proportional to $\exp(-\sum_i u_{i,p_i})$. The normalizer is the permanent of the matrix of Boltzmann factors. `Assignments` uses a recurrence over sets of available columns. Given set $S$, row $i=K-|S|$ is next. In exact arithmetic,

$$
Z(\varnothing)=1,\qquad
Z(S)=\sum_{j\in S} e^{-u_{ij}} Z(S\setminus\{j\}).
$$

Each term divided by $Z(S)$ gives a categorical probability. Sequential draws yield a full assignment. A second pass propagates probabilities of reaching each subset to obtain `marginals()[i][j]`. Multiplying these marginals by an observable on each configuration gives `conditional_means`, a Rao–Blackwell estimate conditional on the unordered set. The observable must depend only on the configuration. A state-dependent energy or a rescaled velocity needs a separate expression per slot.

The implementation subtracts common row and column offsets. It stores each minimum assignment cost separately and accumulates the partition sum relative to that minimum, retaining multiplicity without exponentiating large positive numbers. `log_probability` also handles rare assignments with probabilities below double precision. Ordinary floating point limits still apply to very small differences between large input energies. Building the table or calculating marginals takes $O(K2^K)$ operations and $O(2^K+K^2)$ storage. Each subsequent draw takes $O(K^2)$. The exact kernel is capped at 20 slots, about 32 MiB for the table with 16-byte extended precision. The neighbor kernel avoids this table.

## Free energies and validation

`Samples::append` takes one complete frame, a vector of target reduced potentials, and a vector of observable values. Entries must match post-exchange slot order. Keep identical sampled slots, target and observable definitions throughout the recording. The accumulator checks sizes, values and regular sweep spacing. Discard warmup and preserve all subsequent rejected states at the chosen recording stride.

`Samples::estimate` calls the existing synchronized [block MBAR implementation](include/molecular_science/exchange/statistics.hpp) based on [Shirts and Chodera](https://arxiv.org/abs/0801.1426). Free energies are reduced configurational differences relative to slot zero. With different temperatures the omitted momentum integrals would contribute $-(3N/2)\log(T_i/T_0)$ to the corresponding dimensionless phase-space difference for $N$ unconstrained particles. Conversion to a single isothermal energy difference requires a common temperature.

The block estimator removes a common per-configuration energy and centers each reduced-energy row, the target and the observable before fitting. It keeps these offsets fixed for all refits and restores the physical means and free energies afterward. This preserves uncertainty estimates when large energy zeros would otherwise mask small differences. Input precision still limits which differences can be resolved.

Correlated slots from one sweep remain in the same delete block. Inspect `weakest_gap` and `weight_effective_count` along with convergence across block sizes and independent initial configurations. The former measures connectivity among sampled states. The latter measures concentration of the target weights on the recorded configurations. Neither ensures that missing modes or target tails have been sampled.

[The tests](tests/check_hamiltonian.cpp) compare all 120 probabilities for a five-slot system, its marginals and conditional expectations with brute-force enumeration. They also check the uniform 12-slot normalization, a degenerate high-barrier case, two-slot occupancy against exact partition ratios, analytic one-step HMC including rejected moves, and synchronized MBAR against a discrete two-energy model with known partition sums. A separate chain samples three translated harmonic wells with different stiffnesses and temperatures and reweights to a fourth. Exact Gaussian moments and configurational partition ratios provide independent references. No external data are required.
