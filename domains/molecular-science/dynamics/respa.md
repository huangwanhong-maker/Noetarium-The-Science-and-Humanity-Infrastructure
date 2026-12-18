# Reversible multiple time steps and a global thermostat

[respa.hpp](include/molecular_science/dynamics/respa.hpp) adds nested r-RESPA propagation and canonical stochastic velocity rescaling (CSVR) to the C++20 `molecular_science::dynamics` target. Use the same [state and evaluation conventions](README.md) as velocity Verlet. Positions are unwrapped nm, velocities nm/ps, masses daltons, time ps, energies and scalar virials kJ/mol and temperature kelvin. Forces are negative energy gradients in kJ/mol/nm. This implementation covers unconstrained Cartesian coordinates at fixed volume.

## A surrogate and a correction

The inexpensive spring below supplies the inner motion. The integrator evaluates the target field once at each outer boundary and subtracts the cached spring there. The effective slow force has curvature 4 in ps⁻². Supplying the target and spring as two additive groups would double count the spring.

```cpp
#include <molecular_science/dynamics/respa.hpp>
#include <iostream>
#include <random>

int main() {
  using namespace molecular_science::dynamics;
  auto spring = [](double k) {
    return [k](const Positions& x) {
      const double u = .5 * k * norm2(x.at(0));
      return Evaluation{u, {-k * x[0]}, -2 * u};
    };
  };
  State atom{{{.05,0,0}},{{0,.1,0}},{1}};
  std::vector<ForceGroup> groups{{1,spring(100),true},{4,spring(96)}};
  const auto map = harmonic_map({{1,4},{4,96}},.02);
  std::cout << map.half_trace() << '\n';

  const auto run = respa(atom,groups,.02,100);
  std::cout << run.calls[0] << ' ' << run.calls[1] << ' ' << run.energy.total() << '\n';

  std::mt19937_64 rng(64);
  const auto thermal = thermal_respa(atom,groups,.02,100,{300,.2},rng);
  std::cout << thermal.heat << ' ' << thermal.effective_energy() << '\n';
}
```

The deterministic run makes 101 target and 401 spring evaluations. Each new invocation starts a fresh cache at its input geometry. This allows a change of fields between runs. The optional final argument is an observer with signature `void(std::size_t step, const State&, const RespaReport&)`. It sees step zero and each completed outer step. Copy the live views before retaining them. The report includes `energy` at the boundary, group-resolved effective potential contributions `potential` and cumulative actual `calls` in input order.

### Building a schedule

1. Assign each **position-only** field an integer frequency per outer interval. Start at 1. Each subsequent frequency is a strictly larger multiple of its predecessor. Combine terms at the same rate into one callback. Use `std::ref(field)` to avoid copying an expensive field into `std::function` and keep that object alive for the run.
2. For disjoint energy terms use `ForceGroup{frequency,field}`. For a complete target use `ForceGroup{frequency,field,true}`. At a common endpoint the latter subtracts **all faster effective contributions** from its energy, virial and forces. Two successive targets with a final baseline give $(U_0-U_1)+(U_1-U_2)+U_2$. This permits nested corrections. Check for loss of precision if very large terms cancel.
3. Keep masses, force definitions and any cell fixed throughout the call. Do not let callbacks change the state, schedules or field parameters. A neighbor list or SCF warm start must reproduce the same field at the same coordinates. A noisy correction that depends on history compromises reversibility. A failed field or invalid step leaves the state at the last completed boundary. Random draws and side effects in callbacks are not rolled back.
4. For [Born–Oppenheimer forces](../quantum_dynamics/README.md) one can use a small-region harmonic approximation or a [learned potential](../learned/) as the baseline. Match atom order, units, electronic state and force conventions. Inspect the time dependence of the **difference** along a resolved trajectory. Cost alone gives no evidence that a correction varies slowly.

## Propagator and resonance

The reversible factorization of [Tuckerman, Berne and Martyna](https://doi.org/10.1063/1.463137) applies half a velocity kick from group $i$, then $f_{i+1}/f_i$ complete steps of its faster neighbor, then a second half kick at the new coordinates. At the fastest level a drift of length $h_i=H/f_i$ replaces the nested steps. All groups share synchronized coordinates at the outer boundary. Each group reuses the last evaluation for the next initial kick, giving $1+Nf_i$ calls for $N$ outer steps. This avoids a second baseline evaluation when computing a correction. Additional callbacks made inside a field are outside these counts. Cache memory grows as the number of atoms times the number of groups.

With one group this is velocity Verlet. For smooth autonomous conservative forces the nested composition is symmetric and symplectic and has second-order global accuracy at fixed frequencies. Reversibility alone cannot certify a timestep. As shown in [Barth and Schlick's impulse analysis](https://doi.org/10.1063/1.476737), resonances can disrupt the outer map even with accurate fast motion.

`harmonic_map(groups,H)` returns the explicit $2\times2$ update on $(x,v)$ for a common scalar mode. Supply signed **effective** curvatures $k_i/m$ after subtraction. Matrix powers use repeated squaring. For fast angular frequency $\omega$, slow curvature $\kappa$, $m$ inner steps of length $\delta=H/m$ and $\cos\phi=1-\omega^2\delta^2/2$, the half trace in the interior of the fast stability interval is

$$
t=\cos(m\phi)-\frac{H\kappa\delta}{2}\frac{\sin(m\phi)}{\sin\phi}.
$$

An exact unit-determinant map is elliptic for $|t|<1$. The larger eigenvalue magnitude for $|t|>1$ is $|t|+\sqrt{t^2-1}$. `spectral_radius()` uses this determinant identity. Near $|t|=1$, rounding can obscure the boundary and a repeated eigenvalue can still give linear growth. For $\omega=10$ ps⁻¹, $\kappa=9$ ps⁻² and $m=10$, the tests find stable motion at $H=0.20$ ps and exponential growth at $H=0.30$ ps. Both use stable inner steps. Coupled modes without common eigenvectors and anharmonic trajectories need independent timestep studies.

Before adding a thermostat, compare with fine-step Verlet, halve $H$, vary the inner rate and check the total-energy envelope, reversal error and observables of interest. Force reuse reduces cost only if slow evaluations dominate. Measure wall time too. Retain the existing [RATTLE path](README.md) for fixed bond constraints. A projection at the end of the full interval would require its own consistent impulse and virial treatment.

## Canonical stochastic velocity rescaling

`velocity_rescale(state,dt,{T,tau,fix_momentum},rng)` changes velocities only and returns the change in kinetic energy. Temperature, duration and the kinetic relaxation time $\tau$ must be positive. `thermal_respa` applies independent half-duration transitions before and after the deterministic outer propagator. The scalar kinetic process is sampled for a finite time following [Bussi, Donadio and Parrinello](https://arxiv.org/abs/0803.4060) with the sign prescription of [Bussi and Parrinello, equations 8–9](https://arxiv.org/abs/0803.4397).

For duration $d$, define $c=\exp(-d/\tau)$, $a=(1-c)RT/2$, and let $n$ count kinetic degrees of freedom. Draw $z$ from a standard normal and $s$ independently from $\chi^2_{n-1}$. For $K>0$ the same Gaussian sets the sign and cross term,

$$
u=\sqrt{cK}+\sqrt a\,z,\qquad K'=u^2+a s,\qquad
v'=\operatorname{sign}(u)\sqrt{K'/K}\,v .
$$

At zero internal kinetic energy there is no direction to scale. The implementation initializes an isotropic direction in mass-weighted coordinates by drawing Maxwell velocities at $(1-c)T$. Draws use the caller's generator and C++ standard distributions. Distribution implementations may differ between standard libraries.

- The default counts $n=3N$. Setting `fix_momentum=true` requires at least two atoms and counts $3N-3$. The trajectory initially removes centre-of-mass translation **before** reporting step zero. Subsequent projections suppress roundoff at thermal transitions. Each supplied force group must conserve momentum. A check rejects a net component exceeding $10^{-10}$ times the sum of the absolute force components on that axis. External traps and some finite [particle meshes](../mesh/) can violate this condition. Angular momentum is unrestricted.
- `heat` is cumulative energy delivered to the particles by thermostat updates since step zero. A standalone call includes any requested projection in its returned kinetic change. `effective_energy()` reports $U+K-Q$. Changes in this quantity expose deterministic integration error even when thermostat heat masks the drift in physical energy.
- Global velocity scaling preserves the kinetic law under its exact transition. It can leave directions or whole mode subspaces unmixed. A trajectory of the example spring stays planar. Initialize velocities using `maxwell` and verify equipartition and mixing independently. [Local Langevin noise](README.md) changes individual directions. Neither thermostat guarantees the exact configurational law at finite integration step. Check transport observables against the coupling time.

## Research directions and boundaries

| Approach | Scope and relation to this implementation |
|---|---|
| [OpenMM MTSIntegrator](https://docs.openmm.org/latest/api-python/generated/openmm.mtsintegrator.MTSIntegrator.html) | Exposes separate force groups for interactions such as direct and reciprocal electrostatics. Its unconstrained impulse sequence supplies an independent numerical comparison here. |
| [Stochastic isokinetic multiple time stepping](https://arxiv.org/abs/1307.1167) | Leimkuhler, Margul and Tuckerman extend the equations to address resonances. Those extra variables and constraints are outside the CSVR composition above. |
| [Machine learning enhanced ab initio MTS](https://doi.org/10.1063/5.0288262) and [learned difference corrections](https://doi.org/10.1021/acs.jpcb.5c05255), 2025 | These studies explore how the approximating force and its error affect affordable outer timesteps. The cached subtraction API supports exact endpoint corrections. Users supply models and test accuracy in the intended physical regime. |
| [Multiscale force-field switching](https://doi.org/10.1002/aidi.70152) and [distilled nonconservative forces](https://doi.org/10.1021/acs.jctc.6c00653), 2026 | Recent methods also change model selection or the force representation itself. The present schedule is fixed. Nonconservative fields lose the Hamiltonian interpretation and an energy diagnostic alone cannot validate them. |

## Independent checks

[check_respa.cpp](tests/check_respa.cpp) runs without external data. It checks one-rate and vanishing-slow-force limits against [velocity Verlet](include/molecular_science/dynamics/integrate.hpp), two nested signed corrections against explicit additive fields, actual call counts, synchronized virials, reversibility, second-order convergence, a closed-form resonance test, rollback and invalid inputs.

Conditional CSVR moments have mean $cK+na$ and variance $4cKa+2na^2$. Tests also check the negative-rescaling probability, cold-start mass dependence, projected free-gas kinetic fluctuations and heat balance. For a stable one-mode map $A=\left(\begin{smallmatrix}a&b\\c&a\end{smallmatrix}\right)$ the quadratic $v^2-(c/b)x^2$ is invariant. An independent Gaussian ensemble with that shadow curvature checks configurational and velocity variances and their cross moment after two thermal steps. This test distinguishes the exact discrete invariant from the continuum spring.

For the optional external comparison install OpenMM in a separate Python environment and run `python dynamics/tests/fixtures/respa.py` from the molecular-science directory. The script writes `respa/reference.txt` under `SCIENCE_CACHE` or the repository `data/cache`. Run the registered r-RESPA check with the same cache. Missing data skip only this comparison. Malformed or incomplete rows fail.

The reference uses three unequal masses, two stiff bonds, a softer end-to-end bond and a quartic external potential with frequencies 12, 3 and 1 per 4 fs outer step. Six frames span 157 steps. Against OpenMM 8.6.1 on the Reference platform, a local double-precision run differed by at most $1.7\times10^{-15}$ nm in position, $5.1\times10^{-14}$ nm/ps in velocity and $9.2\times10^{-14}$ kJ/mol in kinetic, potential or individual group energies. These values describe the specific comparison. Tolerances allow for different arithmetic across builds.
