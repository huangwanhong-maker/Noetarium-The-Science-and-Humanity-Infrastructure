# Free energy from nonequilibrium switches

[`switching.hpp`](include/molecular_science/exchange/switching.hpp) connects parameter-dependent force fields to the molecular dynamics state, path work estimators and a two-label expanded ensemble. A single run supplies a work observation in one direction. Estimating the free energy requires equilibrium starts and enough paths to resolve the relevant fluctuations.

## A complete harmonic example

Each end has three independent Cartesian oscillators with unit mass. Independent samples of the initial positions and velocities are available analytically. No burn-in or harmonic approximation enters the comparison. Only the spring constant changes.

```cpp
#include <molecular_science/exchange/switching.hpp>
#include <iostream>

int main() {
  namespace sw = molecular_science::exchange::switching;
  namespace geo = molecular_science::geometry;
  namespace md = molecular_science::dynamics;
  const sw::Protocol ab{{{0,0},{.3,3},{.7,3},{1,0}},300,.02,8};
  const auto ba = ab.reversed();
  const auto trap = [](const geo::Positions& x, double l) {
    const double k = 60+20*l;
    return geo::Evaluation{.5*k*norm2(x[0]),{-k*x[0]}};
  };
  std::mt19937_64 rng(56);
  std::vector<double> forward, reverse;
  const std::vector<double> mass{1};
  const auto draw_work = [&](const sw::Protocol& p) {
    const double k = 60+20*p.schedule.front().lambda;
    auto x = md::maxwell(mass,p.kelvin,rng,false);
    x[0] /= std::sqrt(k);  // unit mass, each coordinate has variance RT/k
    md::State state{x,md::maxwell(mass,p.kelvin,rng,false),mass};
    return sw::run(state,trap,p,rng).reduced_work();
  };
  for (int i = 0; i < 2000; ++i) {
    forward.push_back(draw_work(ab));
    reverse.push_back(draw_work(ba));
  }
  const auto result = sw::path_bar(forward,reverse,{20});
  std::cout << result.bennett.value << " +/- " << result.bennett.standard_error
            << " vs exact " << 1.5*std::log(80./60) << '\n';
}
```

The result is dimensionless. Multiply both estimate and standard error by `geo::gas_constant*ab.kelvin` for kJ/mol. In one GCC run the printed estimate was 0.43368 with a block standard error of 0.00517, against 0.43152 exactly. Normal draws can differ across standard libraries.

## Which work enters the estimate?

- **Equilibrium perturbation** evaluates a sudden parameter jump on equilibrated configurations, a special case with zero dwell lengths. [Jarzynski's equality](https://doi.org/10.1103/PhysRevLett.78.2690) also permits finite-time driving. For the dimensionless work $w=W/(RT)$ it gives $\Delta f=-\log\langle e^{-w_F}\rangle_F$. The reverse estimate of the same difference is $+\log\langle e^{-w_R}\rangle_R$.
- **Bidirectional estimation** compares conjugate paths using [Crooks' fluctuation theorem](https://doi.org/10.1103/PhysRevE.60.2721). The log likelihood ratio of forward and reversed path measures is $w_F-\Delta f$. The resulting logistic likelihood yields [Bennett acceptance ratio estimation](https://doi.org/10.1103/PhysRevLett.91.140601) and accommodates unequal numbers of forward and reverse paths.
- **Discrete Langevin dynamics** introduces an additional energy change through the deterministic integrator. This is [shadow work](https://doi.org/10.1103/PhysRevX.3.011007). Dropping it can bias both free energies and transition probabilities even when the thermostat step is exact.
- **Protocol design** controls dissipation. Smooth coupled potentials and well-chosen intermediates can improve work overlap. For instance, [2026 work on enveloping distributions](https://doi.org/10.1021/acs.jctc.6c00581) compares alternative alchemical paths. Here the caller supplies every intermediate Hamiltonian and chooses the schedule. Sharp repulsive interactions may need a regularized potential near endpoints. Schedule adaptation on production paths would change the path law.

A `Protocol` lists $(\lambda_i,n_i)$ pairs, kelvin, step size in ps and friction in inverse ps. The starting label defines the initial Hamiltonian. Propagate $n_0$ steps, jump at fixed position to the next label, propagate there, and so on. Repeated and nonmonotone labels are allowed. `reversed()` reverses the entire list of pairs. In particular the last forward dwell becomes the first reverse dwell. Forces at the end of a step are reused for the next step at that label. A successful run evaluates the field once per list entry plus once per step.

The field takes unwrapped positions in nm and the current label, returning a `geometry::Evaluation` in kJ/mol and kJ/mol/nm. Supply a time-independent potential at each label, a matching force, identical positive masses in daltons, common temperature and unconstrained Cartesian coordinates with all momentum components. The clock advances by positive increments on both paths. It has no effect on the field. There are no changes of mass, integration measure, box or constraint manifold. Additional Jacobians, pressure work and externally conditioned schedules are outside this implementation.

At fixed label, the [BAOAB splitting](https://doi.org/10.1093/amrx/abs010) applies a half kick, half drift, exact Ornstein–Uhlenbeck update, half drift and half kick. The stochastic step uses a fresh Maxwell velocity $\xi$ for each particle,

$$
v'=cv+s\xi,\quad c=e^{-\gamma h},\quad s=\sqrt{1-c^2},\quad
Q=K(v')-K(v).
$$

Heat is positive into the system. With zero friction this reduces to deterministic velocity Verlet and $Q=0$. Summing instantaneous changes of $U$ gives `protocol_work`. Each integration step contributes $\Delta H-Q$ to `shadow_work`. Their sum equals $H_{\rm final}-H_{\rm initial}-\sum Q$. `Path::balance_error()` reports the numerical closure error in kJ/mol. `Path::reduced_work()` includes both terms. Reduce the timestep if integration is unstable, shadow work is large or path overlap is poor. Work correction does not make a coarse trajectory dynamically accurate.

### What reverse means

`run(state, field, protocol, rng, &trace)` writes cumulative work after every dwell and saves the Maxwell draws. To reconstruct the conjugate path, reverse the final velocities with `reverse_momenta(state)` and call `replay(state, field, protocol.reversed(), trace.reverse)`. For every forward thermostat step the reverse draw is $c\xi-sv$ using the forward pre-thermostat velocity. Acting on $-v'$ gives $-v$. The draw sequence is stored in reverse step order. Gaussian densities give $\log(P_F/P_R)=-\sum Q/(RT)$ for the conditional noises, while the deterministic substeps have unit Jacobian. Adding the ratio of equilibrium endpoint densities yields the work relation above. Replay checks reversibility up to floating point error. Errors can grow rapidly along chaotic trajectories.

**A reconstructed reverse path is a diagnostic.** For inference draw genuine equilibrium starts at B and fresh noises for the reverse protocol. Likewise forward paths begin at equilibrium at A. Endpoint equilibration bias survives shadow-work accounting. Pending state and trace updates are discarded on error. The RNG and any side effects of the field are external. Trace storage scales with particles times steps. Production estimates only need the work samples.

## Overlap and uncertainty

`path_bar(forward, reverse, Blocks{count, pairing, minimum_overlap})` accepts raw signed reduced work in each direction. Do not negate the reverse input. It calls the existing [sampling estimators](../sampling/include/molecular_science/sampling/free_energy.hpp). With $m=\log(N_F/N_R)$ the BAR weights are $b_F=(1+\exp(w_F-\Delta f+m))^{-1}$ and $b_R=(1+\exp(w_R+\Delta f-m))^{-1}$. BAR equates their sums. The reported overlap is the sum of their two sample means, which may exceed one on finite samples. `weakest_overlap` includes all refits. The solver rejects overlap at or below $10^{-12}$ and unresolved roots. Set a larger minimum for the full estimate and every delete-block estimate if desired.

A common shift of the B endpoint energy translates the two work distributions in opposite directions. The implementation removes this shift before all BAR and exponential fits and restores it after estimating uncertainty. This keeps the numerical scale of the root and block fluctuations small. It cannot recover precision lost when rounding the original energies.

Use equal-length contiguous blocks within each direction, with the same number of blocks in both directions. Work counts may differ. Use `Pairing::independent` for separately sampled endpoint ensembles. Deleting a block in one direction keeps the other intact, refits BAR with the new counts and contributes to that direction's jackknife variance. The two variances add. For correlated forward and reverse batches use `Pairing::paired` to omit matching blocks together. Preserve whole clusters of paths sharing initial samples. Compare errors at increasing block lengths and repeat with independent starts. Two blocks suffice to compute the formula but give very little information about uncertainty.

Each direction also reports the one-sided free energy oriented from A to B, mean dissipated work relative to BAR, and $(\sum b)^2/\sum b^2$ for exponential and BAR weights separately. These weight counts measure concentration among recorded paths. They ignore temporal dependence and cannot detect never-visited regions. [Rare paths dominate exponential averages](https://doi.org/10.1103/PhysRevE.73.046105). A very small block error, even zero, can coexist with a severe bias if every block missed the same region. Inspect overlap of $w_F$ with $-w_R$, one-sided disagreement, block sensitivity and replicated estimates. Improve equilibrium sampling or change the protocol if tails are unresolved.

## Expanded-ensemble moves

`attempt(state, label, field, ab, rng, log_bias_b_minus_a)` implements a restricted form of [nonequilibrium candidate Monte Carlo](https://doi.org/10.1073/pnas.1106094108). The two labels have target weights proportional to $\exp(g_i-H_i/(RT))$. Always propose the other label, using the appropriate protocol direction. Accept with probability $\min(1,\exp(g_j-g_i-w))$. A successful move flips the final momenta and changes the label. Rejection preserves the initial point. The momentum flip makes the conjugate move return to the initial state. The MC clock stays fixed. Setting $g_B-g_A=\Delta f$ balances the equilibrium label probabilities. Keep the bias fixed while measuring. Include rejected steps in averages. Pure jumps or deterministic trajectories alone can mix poorly or fail to explore phase space. This kernel samples equilibrium and supplies no physical transition times.

## Verification

[The check](tests/check_switching.cpp) integrates a complete finite-step harmonic work distribution exactly. For an input vector of independent standard normals, the reduced work is $\tfrac12 z^\mathsf{T}Az$. Recovering the form by polarization gives the exact free energy estimate $\tfrac12\log\det(I+A)$ whenever $I+A$ is positive definite. Both conjugate directions reproduce the oscillator partition functions. Removing shadow work fails this comparison at coarse resolution. Additional checks cover the reverse-noise density, deterministic and fully refreshing limits, the biased two-label ensemble, unequal sample counts, correlated block cancellation and disconnection after deleting a single block.

With OpenMM, NumPy and PyMBAR installed, run `python tests/fixtures/switching.py` from this directory for an optional independent check. It uses OpenMM's Reference platform with a custom integrator on two unequal masses connected by a spring in a changing trap. Both directions compare all final positions and velocities, energies, heat and work. PyMBAR supplies BAR and exponential averages for the full and deleted samples. OpenMM 8.6.1 and PyMBAR 4.0.3 agreed within $4\times10^{-15}$ in the development run. The generated file lives at `switching/reference.txt` under `SCIENCE_CACHE` or the repository's `data/cache`. Missing data skip only the external comparison. A malformed file fails the check.
