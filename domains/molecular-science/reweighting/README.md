# Multistate free energies on correlated trajectories

Which simulation window limits a free-energy calculation? Do thermodynamic integration (TI) and the multistate Bennett acceptance ratio (MBAR) disagree beyond sampling uncertainty? How many different windows support a particular basin?

The C++20 target `molecular_science::reweighting` answers these questions from equilibrium trajectories. One likelihood fit supplies derivatives of all requested estimates. They can share a covariance calculation, even for independent runs of different lengths or synchronized replica-exchange slots.

| Task | Starting point |
| --- | --- |
| Fit the sampled states and predict an unsampled target | [`Ensemble` in fit.hpp](include/molecular_science/reweighting/fit.hpp) |
| Compare MBAR and TI on the same measurements or locate a source of variance | [`integration` and `covariance`](include/molecular_science/reweighting/uncertainty.hpp) |
| Compute a potential of mean force or compare basin populations | [`histogram` and `profile`](include/molecular_science/reweighting/profiles.hpp) |
| Estimate free energies from forward and reverse switching work | [Path estimators](../exchange/switching.md) |
| Refit synchronized equilibrium windows after deleting entire blocks | [Block MBAR](../exchange/README.md) |
| Run an independent calculation on GROMACS trajectories | [Benzene hydration example](#benzene-hydration-example) |

## A complete two-window calculation

The two possible configurations have reduced energies $0,0$ in the first window and $0,\log 3$ in the second. The trajectories contain the exact population ratios by construction. The free-energy difference is $\log(3/2)$. A third, unsampled window with energies $0,\log 2$ has mean label $1/3$ and a free-energy difference of $\log 2$ between equal-measure basins.

```cpp
#include <molecular_science/reweighting/profiles.hpp>
#include <molecular_science/reweighting/uncertainty.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace molecular_science::reweighting;
  Values label{0,0,1,1,1,0,0,1, 0,1,0,0,0,0,0,1,0,0,1,0};
  auto reduced = [&](double ratio) {
    Values v = label;
    for (auto& x : v) x *= std::log(ratio);
    return v;
  };
  Ensemble fit({reduced(1), reduced(3)}, {{8,{0}}, {12,{1}}});
  auto target = reduced(2);
  auto bins = profile(fit, target, histogram(label, Values{-.5,.5,1.5}), 0);
  std::array quantities{fit.state(1), fit.mean(target, label), bins[1]->relative};
  auto errors = covariance(fit, quantities, std::array<std::size_t,2>{2,3});
  for (std::size_t i = 0; i < quantities.size(); ++i)
    std::cout << quantities[i].value << " +/- " << errors.standard_error(i) << '\n';
}
```

The short deterministic example illustrates the API. Its reported errors are not calibrated confidence intervals.

### Organize the measurements

- Pass a row of **reduced potentials** for every sampled thermodynamic state, evaluated on **all** configurations. Each column represents exactly one saved configuration. Rows must have the same length and contain finite numbers. Evaluate additional unsampled targets with `target` or `mean`.
- For molar potential energies at a common temperature divide by $RT$ in matching units. Include biases, pressure–volume terms, Jacobians and normalization factors whenever they differ between states. The configurations must share a measure. A term common to every sampled state **and target** at a given configuration cancels. To use a common-potential umbrella series, supply only reduced biases in the sampled rows and zeros for the unbiased target.
- Each `Trajectory{frames,slots}` describes one independent, stationary and regularly sampled run. Concatenate runs in order. In each run list all slots of frame zero, then all slots of frame one, and so on. For independent window simulations use one slot per run, such as `{{800,{0}},{1200,{1}}}`. Multiple independent starts at the same state can have separate runs. For 500 synchronized exchange sweeps over three thermodynamic slots use `{{500,{0,1,2}}}`. Keep the slots in state order after each sweep. Walker identities change at swaps.
- Discard warmup and retain rejected states at the chosen recording stride. Variable numbers of observations per sweep, moving restraints, driven work paths and unsynchronized sampling of coupled slots require other estimators. [Practical alchemical guidance](https://pmc.ncbi.nlm.nih.gov/articles/PMC8388617/) covers physical cycles and convergence. [Work on simulation truncation](https://pubs.acs.org/doi/10.1021/acs.jctc.4c01359) tests choices of starting time. A fixed discarded fraction is a sensitivity choice, never an equilibration test.

## From equilibrium samples to sensitivities

Let $N_i$ count configurations sampled in state $i$, $u_{in}$ denote the reduced potential and $f_i=-\log Z_i$ up to a shift. Set $f_0=0$. For the [MBAR equations of Shirts and Chodera](https://arxiv.org/abs/0801.1426), define

$$
D_n=\sum_i N_i e^{f_i-u_{in}},\qquad
Q_{in}=\frac{N_i e^{f_i-u_{in}}}{D_n},\qquad
J=\sum_n\log D_n-\sum_i N_i f_i .
$$

The objective is convex. Its gradient is $\sum_n Q_{in}-N_i$. Its Hessian is the graph Laplacian with edge weight $\sum_n Q_{in}Q_{jn}$ between distinct states. The first row and column are removed to set the energy reference. The implementation sums positive edge weights on the diagonal and solves the reduced Newton system by Cholesky factorization. This also supplies the linear system needed for derivatives. The existing [sampling solver](../sampling/README.md) uses fixed-point iteration. [PyMBAR](https://pymbar.readthedocs.io/en/4.1.0/strategies_for_solution.html) also supports adaptive combinations of solvers.

The energy zero of each configuration is its **smallest** sampled reduced potential. A second shift subtracts each row's minimum and is restored in all returned free energies. The column minimum matters when a configuration is strongly repulsive in state zero but ordinary in two other states. Subtracting a very large repulsion from both ordinary energies can erase their difference. The shifts cannot repair information already absent from the input.

The default Newton fit caps a step at 50 reduced units per coordinate, halves at most 30 times and allows 100 updates. It tests sufficient decrease or, close to the solution, a halving of the normalization residual. The fit requires both the maximum fractional count residual and maximum Newton correction divided by one plus the absolute centered coordinate to be at most `Options::tolerance` (default $10^{-12}$). A singular Laplacian, stalled fit or insufficient overlap raises an exception. A failed solve can indicate numerical scaling or poor initialization as well as disconnected sampling. Investigate configurations, intermediate states and convergence before changing tolerances. For $K$ states and $N$ samples, Hessian formation and factorization cost $O(NK^2+K^3)$ per Newton step and the fit uses $O(NK+K^2)$ storage.

`overlap()[i][j]` is $(QQ^\mathsf{T})_{ij}/N_i$. Rows sum to one at convergence. `gap()` is one minus the second-largest eigenvalue (one for a single state). The default minimum gap of $10^{-10}$ is a numerical safeguard. Good connectivity in the observations alone cannot establish equilibrium. Return values are reduced log ratios relative to state zero. Converting a difference to kJ/mol by multiplying by $RT$ requires a common temperature.

### Differentiate the fitted normalizations

`Estimate::influence[n]` is the first derivative with respect to the empirical mass of configuration $n$, evaluated at unit masses. Perturbations must preserve the sampled counts. Denote the anchored Hessian by $H$ and the matrix $Q$ with state zero removed by $Q_+$. Implicit differentiation of the score gives $df_+ = -H^{-1}Q_+\,dm$. For an observable with direct derivative $d$ in the target weights at fixed denominators, `propagate` returns the full derivative

$$
d + Q_+^\mathsf{T}H^{-1}Q_+d.
$$

This formula applies when the remaining dependence on fitted parameters is entirely through the denominators. Target probabilities $p_n$ normalize $e^{-u_{tn}}/D_n$. For a target free energy use $d_n=-p_n$. For a target mean $\mu$ of a fixed observable $y$ use $d_n=p_n(y_n-\mu)$. Uncertainty from separately fitted force fields or a learned observable requires extra terms. The implementation solves the linear system for each scalar without constructing an $N\times N$ matrix.

`integration(fit,lambda,native)` uses the existing trapezoidal integrator on the window means of $du/d\lambda$. Supply strictly increasing coupling values in sampled row order and **one derivative per configuration at its own sampled coupling**. The derivative of this statistic with respect to sample mass is the window's quadrature coefficient times the deviation from its mean divided by its count. `difference(a,b)` subtracts values and derivatives. Use it only for estimates in the same units, with identical sample ordering. A paired comparison accounts for covariance but does not bound TI quadrature bias.

## Estimate joint uncertainty

For each independent run, add the slot derivatives within each frame, then center the vectors over time in that run. Call the result $z_t$ for $T$ frames. The contribution to the covariance at width $B$ saved frames is

$$
\widehat C=\frac{T}{T-1}\sum_{t,s=1}^T
\max\left(0,1-\frac{\lvert t-s\rvert}{B}\right) z_t z_s^\mathsf{T}.
$$

These are derivatives of the full estimator, so they already include sample-size normalization. The [Bartlett / Newey–West covariance](https://www.nber.org/papers/t0055) is evaluated as outer products of overlapping sums divided by $B$, with zero padding at both ends. This preserves positive semidefiniteness and needs $O(Td^2)$ work for $d$ estimates at a fixed width. The factor $T/(T-1)$ supplies the usual sample correction at width one. It does not eliminate finite-sample or truncation bias at larger widths. [Li et al. (2023)](https://arxiv.org/abs/2203.01227) develop a central limit theorem for correlated MBAR and decompose uncertainty by source. Here the long-run variance is estimated explicitly with this triangular lag window.

- Pass a single width or one per independent run, each satisfying $1\le B<T$. Width one treats successive frames as independent. Simultaneous slot correlations remain. Positive or negative temporal dependence can increase or reduce variance. `variance_ratio(i)` compares the estimate with the width-one variance and is absent for a zero baseline.
- `contributions[r]` contains the entire covariance from run $r$. Contributions add across independent runs. When a run contains multiple coupled slots, separating its error into independent state terms would lose cross-covariances.
- Compare several widths beyond the observed decay scale while keeping many correlation lengths per run. For consistency one expects increasing $B$ with $B/T\to0$ under appropriate stationarity and mixing assumptions. A wide window on a short series can yield deceptively small estimates. Check independent restarts, window populations, block refits and sensitivity to the retained time span. Centering separately cannot diagnose disagreement between trajectories trapped in different basins.

## Free-energy profiles and support

`histogram` takes strictly increasing edges and covers every sample. Intervals are left closed and right open except that the final endpoint is included. Wrap periodic coordinates first. A general `Partition` supplies a cell index for each sample and a positive measure $v_i$ for every cell. This also supports multidimensional partitions or irregular basins.

With cell probability $P_i=\sum_{n\in i}p_n$, `profile` returns the reduced free-energy difference

$$
F_i-F_r=-\log(P_i/P_r)+\log(v_i/v_r)
$$

and the log probability of each occupied cell, both with derivatives. It normalizes conditional weights in log space to preserve rare cells whose ordinary probabilities underflow. Empty cells are absent and an empty reference cell is rejected. No pseudocount is added. A one-sample cell can carry a finite estimate with extremely poor support. The linear approximation to uncertainty is unreliable near a boundary.

For a density per unit distance use bin widths. For a density per volume in three dimensions use shell volumes if the complete spherical shells are accessible. For basin populations use equal measures. Even uniform volume density gives probabilities in ratio 1 to 7 in the two shells between radii 0, 1 and 2. The radial marginal therefore differs by $-\log 7$ in reduced units, while the volume-corrected profile is flat.

`Support` reports the reciprocal sum of squared normalized weights, the largest weight and the fraction of mass originating in each sampled state. For a profile these are **conditional on the cell**. Weight concentration measures support among recorded configurations. It does not include autocorrelation. Profiles store two derivative vectors per occupied cell. With many cells, coarsen the partition or process selected contrasts to manage memory.

## Benzene hydration example

The [alchemtest GROMACS dataset](https://alchemtest.readthedocs.io/en/latest/gmx.html) contains Ian Kenney's 2017 MDPOW simulation of benzene in water, released under CC0. It provides energy and derivative records for 1,668 atoms at 300 K and 1 bar, with five Coulomb and sixteen van der Waals windows of 40 ns each. These are simulated trajectories. The experimental number below comes from the dataset documentation.

Run from the repository root. The C++ tests are offline. For the optional comparison use Python 3.10 or later with NumPy, SciPy and PyMBAR (tested with 2.1.3, 1.15.3 and 4.0.3). The [adapter](examples/solvation.py) downloads a verified [alchemtest 1.0.0 archive](https://pypi.org/project/alchemtest/1.0.0/) with `curl` when requested. It reads the wheel as a zip file without installing it. Allow 245 MB for the 121,451,666-byte wheel and temporary copy. Omit `--fetch` with an existing local file. The SHA-256 is `a809f9c7404e31f47079c749a5c190b75db2f6f60e2484828600122465c94e19`.

```sh
work=build/earth-next/free-energy
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" XDG_CACHE_HOME="$PWD/$work/cache"
export PYTHONPYCACHEPREFIX="$XDG_CACHE_HOME/python"
cmake -S domains/molecular-science -B "$work/gcc" -DCMAKE_BUILD_TYPE=Release -DMOLECULAR_SCIENCE_CHECKS=ON
cmake --build "$work/gcc" --parallel 2 --target check_molecular_science_reweighting \
  check_molecular_science_reweighting_profiles check_molecular_science_reweighting_uncertainty \
  example_molecular_science_solvation
ctest --test-dir "$work/gcc" -R '^check_molecular_science_reweighting' --output-on-failure
python3 domains/molecular-science/reweighting/examples/solvation.py \
  "$work/alchemtest.whl" "$work/gcc/example_molecular_science_solvation" --fetch
```

The XVG files contain time, native derivative, energy differences to all listed states and a common $pV$ term. The term cancels at fixed pressure and temperature. The van der Waals files list **17 cross-energy columns but 16 sampled states**. Two labels read 0.75. Only index 10 has a trajectory. The adapter checks the native indices, confirms agreement of columns 10 and 11 within $2\times10^{-5}$ kJ/mol and omits the unsampled duplicate. Cross energies can exceed $10^{23}$ kJ/mol for highly repulsive configurations. No clipping is applied.

### Results and interpretation

The default cut retains 4,010 through 40,000 ps inclusive at a 10 ps stride. This leaves 3,600 measurements per window, 75,600 in total. The [C++ calculation](examples/solvation.cpp) uses the column shifts described above. It converged in five Newton updates per leg.

| Leg, in decoupling direction | MBAR (kJ/mol) | TI (kJ/mol) | Overlap gap | Endpoint weight counts |
| --- | ---: | ---: | ---: | ---: |
| Coulomb | 7.59405 | 7.71226 | 0.46936 | 7,407 and 9,130 |
| Van der Waals | −7.46826 | −7.57262 | 0.04730 | 10,997 and 16,356 |

Reverse the sum of the two simulated legs for the model hydration estimate. MBAR gives **−0.12579 kJ/mol** and TI gives **−0.13964 kJ/mol**. Their difference of 0.01385 kJ/mol is small relative to its paired sampling error. The individual leg differences partially cancel. The table assumes independently run windows and independent legs.

| Bartlett width in saved frames | MBAR SE (kJ/mol) | TI SE (kJ/mol) | Paired difference SE (kJ/mol) |
| ---: | ---: | ---: | ---: |
| 1 | 0.13145 | 0.13989 | 0.04971 |
| 10 | 0.13213 | 0.14001 | 0.04983 |
| 50 | 0.13002 | 0.13970 | 0.04951 |
| 200 | 0.12526 | 0.13859 | 0.04823 |

At width 50 the largest Coulomb contribution was from coupling 0.25 (35.2% of MBAR variance within the leg). The largest van der Waals contribution was from 0.40 (13.4%). Shares can vary with bandwidth. The command also accepts `--start-ps 0` and `--start-ps 20010`. These give MBAR hydration estimates −0.08573 and −0.08244 kJ/mol. The intervals overlap in time and cannot serve as independent replicates.

**The simulation disagrees with the experimental value** of −0.90 ± 0.20 kcal/mol (−3.77 ± 0.84 kJ/mol) quoted in the [dataset description](https://alchemtest.readthedocs.io/en/latest/gmx.html). The small paired error measures agreement of estimators given those simulations. It cannot quantify force-field error, missing states, standard-state conventions or omitted cycle corrections. The energy files alone cannot attribute the discrepancy. Confirm the Hamiltonians, reference states and all physical corrections before drawing conclusions about experimental hydration.

### Independent numerical verification

The adapter checks each normalization against PyMBAR, the overlap spectrum, endpoint weight counts and source fractions. It uses a full-space pseudoinverse of the independently calculated likelihood Hessian and finite differences after re-solving the perturbed score equations with SciPy. Direct lag products verify each window's variance and the joint TI comparison. The maximum reduced free-energy difference from PyMBAR was below $1.2\times10^{-14}$ across repeated runs, the maximum centered derivative difference below $4\times10^{-17}$ and the directional finite-difference discrepancy below $1.1\times10^{-9}$. With `--start-ps 0` the Coulomb result 7.585673 kJ/mol also matches the [published alchemlyb example](https://alchemlyb.readthedocs.io/en/0.6.0/postprocessors/alchemlyb.postprocessors.units.html).

The offline checks cover [exact population ratios and perturbed derivatives](tests/check_reweighting.cpp), [empty cells, measures and rare tails](tests/check_profiles.cpp), [joint lag covariance, synchronized cancellation and exact finite-sample AR(1) expectations](tests/check_uncertainty.cpp). The AR(1) calculation evaluates the expected covariance by factoring the process covariance and summing contributions of all basis excitations. It compares this with the trace of the centered covariance against the explicit lag matrix.

## Recent alternatives

- [Continuous free-energy surfaces](https://arxiv.org/abs/2001.01170) fit density models to weighted samples. This can reduce bin sensitivity but introduces model selection and smoothing choices. Compare integrated basin probabilities under different representations.
- [BayesMBAR (2024)](https://pubs.acs.org/doi/10.1021/acs.jctc.3c01212) puts a prior on state free energies and gives posterior uncertainty. Its information assumptions differ from the empirical autocorrelation treatment here. Check sensitivity to the prior in small samples.
- [Umbrella sampling workflow comparisons (2026)](https://pmc.ncbi.nlm.nih.gov/articles/PMC13217548/) examine convergence and initialization. A narrow interval within a poorly sampled basin can survive changes of estimator. Test independently prepared windows and slow coordinates orthogonal to the bias.
- [Bayesian umbrella quadrature (2026)](https://arxiv.org/abs/2601.08783) selects gradient samples adaptively. Here the coupling grid and data collection design are fixed. An adaptive procedure needs uncertainty accounting for its selection and sampling protocol.
