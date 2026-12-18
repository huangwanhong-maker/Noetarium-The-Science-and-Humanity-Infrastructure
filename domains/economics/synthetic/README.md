# Synthetic policy comparisons

A city adopts an emissions rule, a group of regions introduces a new tax, or several districts receive a program at a common date. A synthetic comparison asks what their outcomes would have been without the intervention. Fitting historical data is only one part of that argument. The [California example](#california-proposition-99) shows why the set of equally well matched donor histories matters, even when an optimizer is accurate.

Link the C++20 target `economics::synthetic`. It uses Calx linear algebra and optimization. The public namespace is `economics::synthetic`.

| Question | Interface |
|---|---|
| How closely can a convex combination reproduce the target? | [`balance`](include/economics/synthetic/balance.hpp) |
| How does adjusting both donors and dates change the estimated effect? | [`did`, `contrast`, `fit`, `backtest`](include/economics/synthetic/sdid.hpp) |
| Would an outcome regression improve balance? Does it extrapolate? | [`augment`, `tune`](include/economics/synthetic/augmented.hpp) |
| Do clusters or individual donors drive the result? | [`jackknife`, `assignments`, `omit_donors`](include/economics/synthetic/inference.hpp) |
| Which effects are compatible with the same pre-policy match? | [`donor_envelope`](include/economics/synthetic/envelope.hpp) |
| How much unobserved trend drift would change the sign? | [`bound_trend`](include/economics/synthetic/sensitivity.hpp) |

## Design and estimand

Each row in `Panel::controls` or `Panel::treated` is a complete, finite outcome history in chronological order. All have the same dates. The first `pre` dates precede adoption for everyone. Treatment begins once for every treated unit at the next date and lasts through the panel. The estimand averages the effects on the treated units equally across treated units and post periods. Decisions on the time origin, analysis units, outcome transformations, inclusion, missingness and exposure belong upstream.

A causal reading requires no anticipation, no spillovers to donors, stable measurement and a credible restriction on untreated outcomes. Examples are parallel trends for ordinary difference-in-differences (DID), or a stable low-rank outcome structure with suitable overlap and noise conditions for synthetic DID. Treatment timed to transitory shocks, panel turnover or donor exposure can defeat these conditions. Neither a close pre-fit nor a favorable placebo statistic proves identification. For adoption at different dates, start with [Peira's staggered estimators](../../../foundations/peira/quasi/README.md). For plausible exposure across borders, review [Peira's interference methods](../../../foundations/peira/interference/README.md) before choosing donors.

### Worked panel

The numbers below are synthetic. There are six pre periods, three post periods, five controls and two treated units.

```cpp
#include <economics/synthetic/augmented.hpp>
#include <economics/synthetic/envelope.hpp>
#include <economics/synthetic/inference.hpp>
#include <economics/synthetic/sensitivity.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace economics::synthetic;
  Panel p{{{3,4,4,6,5,8,9,8,11}, {8,5,6,4,6,3,5,1,3},
           {1,1,2,1,3,4,6,9,11}, {7,8,7,8,9,7,10,10,11},
           {4,7,8,7,6,9,8,9,9}},
          {{9,8,9,11,11,12,16,19,20}, {8,10,8,10,11,14,17,17,21}}, 6};
  const auto r = fit(p);
  const auto j = jackknife(p, std::array<Cluster,7>{1,1,2,3,4,5,6});
  const auto a = tune(p, Series{.1,1,10,100}, 3);
  const auto range = donor_envelope(p, r.unit.weights, .3, r.time.weights);
  const auto b = bound_trend(r.effect.gap, p.pre, Restriction::slope, .5);
  std::cout << did(p).estimate << ' ' << r.effect.estimate << ' ' << j.se
            << ' ' << a.model.ridge << ' ' << range.lower << ' ' << range.upper
            << ' ' << b.lower << ' ' << b.upper << '\n';
}
```

Ordinary DID estimates **5.617**. Synthetic DID estimates **3.297** and its three post contrasts are **2.279**, **3.426** and **4.185**. The fixed-weight cluster jackknife gives an illustrative SE of **1.591**. With only six clusters and two treated units, asymptotic approximations warrant caution. Rolling validation selects a ridge penalty of **1**. The final two pairs of numbers vary different assumptions. One varies the donor mix at fixed time weights. The other extrapolates possible untreated paths from the last pre observation.

## Balancing units and dates

Write $A$ for the $N_0\times T_0$ matrix of donor pre outcomes, $b$ for the treated pre means, $c$ for the donor post means and $d$ for the overall treated post mean. Synthetic DID solves two convex programs with free intercepts and nonnegative unit-sum weights, following [Arkhangelsky et al. (2021)](https://www.aeaweb.org/articles?id=10.1257%2Faer.20190159).

$$
\min_{\omega,\alpha}\ \frac{\|b-\alpha\mathbf1-A^\top\omega\|^2}{T_0}+\zeta_\omega^2\|\omega\|^2,
\qquad
\min_{\lambda,\beta}\ \frac{\|c-\beta\mathbf1-A\lambda\|^2}{N_0}+\zeta_\lambda^2\|\lambda\|^2.
$$

With $g_t=\bar Y_{\mathrm{treated},t}-\omega^\top Y_{\mathrm{controls},t}$, the estimated effect is

$$
\widehat\tau=d-\omega^\top c-\lambda^\top(b-A^\top\omega).
$$

`Estimate::gap` is the full raw $g$ path. `baseline` is the pre-gap weighted by $\lambda$. The post-only `effects` subtract this baseline at each date. They share the same time weights fitted to the **whole post block**. They describe the block estimate by date. A separate horizon-specific optimization would target a different contrast. `contrast` accepts external nonnegative unit-sum weights and `did` sets both vectors uniform.

The [reference package defaults](https://synth-inference.github.io/synthdid/reference/synthdid_estimate.html) use the sample SD $\sigma$ of all pooled donor pre first differences, $\zeta_\omega=(N_1 T_1)^{1/4}\sigma$ and $\zeta_\lambda=10^{-6}\sigma$. Supply both scales explicitly when fewer than two differences are available. A zero SD gives zero default penalties. Unit balance uses pre data only. Time balance also uses donor post outcomes, which is why contamination of those outcomes matters. `backtest(p,h)` ends the panel before adoption, designates the last $h$ pre periods as a sham policy and learns the weights again. Prespecify holdouts before examining them.

### Numerical diagnostics

`balance` takes candidates in rows. It removes the target and any free intercept, rescales, and solves a simplex quadratic by active faces. On a face, a Cholesky solve gives the equality-constrained proposal. The first binding nonnegativity constraint limits the move. A negative reduced cost allows a coordinate back in. Identical centered histories are solved as one group of size $m$ with penalty proportional to group mass squared divided by $m$. They share the result equally. Sorting distinct histories avoids arbitrary donor-order choices.

A small diagonal term of at most $5\times10^{-13}$ on the scaled problem helps with singular faces. The reported certificate uses the declared objective **without** that term. For objective $f$ on the simplex the upper bound on objective suboptimality is

$$
f(w)-f(w^*)\leq w^\top\nabla f(w)-\min_i\nabla_i f(w).
$$

`gap` reports this in squared outcome units. Convergence requires `gap` no larger than `Solver::tolerance` times `scale` squared. Failure to reach tolerance raises an exception. The default relative tolerance is $10^{-11}$. Effective support is $1/\sum w_i^2$. With nearly zero penalties, a tiny objective gap can coexist with materially different donor weights. Report both balance and support. Dense storage is quadratic in the number of candidates and each face factorization is cubic in its size.

## Ridge augmentation and validation

[Ben-Michael, Feller and Rothstein (2021)](https://arxiv.org/abs/1811.04170) use outcome models to correct residual imbalance. Here an anchor $w_0$ matches the raw treated pre outcomes with convex weights, no free intercept and optional `anchor_zeta`. For the donor histories $X$ centered across donors at each date, ridge augmentation gives

$$
w_R=w_0+X(X^\top X+\rho I)^{-1}(b-A^\top w_0).
$$

The resulting post comparisons are equivalent to adding the predictions of donor outcome regressions with an unpenalized intercept. They minimize $\|b-A^\top w\|^2+\rho\|w-w_0\|^2$ under the sum constraint. The correction sums to zero and can make weights negative. `negative_mass` is the absolute sum of negative weights, and `squared_norm` tracks weight concentration. The code solves in the smaller of donor and time space using Cholesky factorization. Choose strictly positive penalties large enough for numerical conditioning. Multiplying outcomes by $s$ calls for multiplying $\rho$ by $s^2$ and $\zeta$ by $|s|$.

`tune` refits the anchor at every pre-policy forecast origin. With `initial = k` it predicts date $k+1$ from the first $k$ dates, extends training by one date and repeats to $T_0$. It selects the lowest one-step RMS error and favors the larger penalty on exact ties. No observed post period enters selection. Closely spaced forecast errors are dependent, and selecting a boundary value calls for inspecting the grid. Forecast success over one step need not transfer to a long intervention horizon.

## Uncertainty, placebos and dependence

- **Cluster deletion.** Labels are ordered controls then treated. Omitting labels gives one cluster per unit. `jackknife` removes each complete cluster and reports the covariance of the post contrasts and the SE of their mean. With $G$ clusters, multiply the centered sum of replicate outer products by $(G-1)/G$. The default keeps time weights fixed and renormalizes surviving donor weights, as in the fixed-weight unit jackknife. `JackknifeWeights::refit` relearns the two vectors for each replicate. Every deletion must leave treated and control support. Clusters must be substantively defensible and approximately independent. Refitting can be unstable at active-set changes.
- **Donor placebos.** `assignments(p)` tries every subset of $N_1$ donors as pseudo-treated using the other donors for comparison. It reports a finite-population SD with divisor equal to the number of subsets. It excludes the actual treated observations. For a single treated unit, this describes donor dispersion. Interpreting it as uncertainty for the treated unit requires comparability of disturbance distributions and the quality of the synthetic matches. The donor-only version returns no randomization p-value.
- **Sharp-null test.** `Assignments::complete_randomization` instead enumerates assignments of $N_1$ units from everyone, including the realized assignment, and refits for each. It returns the fraction with absolute statistic at least as large, including ties. Exact design validity requires uniform complete assignment at the unit level, no interference and a sharp null of no effects. The default budget refuses more than 10,000 assignments. This test does not implement blocked or clustered randomization.
- **Dependence on named donors.** `omit_donors` deletes one control at a time and refits. Each estimate corresponds to its donor's input row. The range is a sensitivity diagnostic. With one treated unit the ordinary delete-unit jackknife is undefined.

## Two distinct sensitivity questions

### Can other donors reproduce the fitted path?

[Abadie and L'Hour](https://economics.mit.edu/sites/default/files/publications/A%20Penalized%20Synthetic%20Control%20Estimator%20for%20Disagg.pdf) discuss multiplicity in synthetic controls. `donor_envelope` changes the donor weights over the simplex while holding time weights fixed. For each donor with pre row $a_i$, define $q_i=\lambda^\top a_i$, or zero when no time weights are supplied. Let $B_i=a_i-q_i\mathbf1$. Given initial donor weights $w_0$, constrain

$$
\left\|B^\top(w-w_0)\right\|_\infty\leq\epsilon.
$$

At zero tolerance the weighted adjusted pre history is fixed exactly. A positive tolerance allows each adjusted pre outcome to differ by that amount in outcome units. The average post contrast is linear in $w$. Two linear programs therefore give **sharp** lower and upper values under this restriction. Both return witness weights. Calx's two-phase simplex solver uses scaled constraints and the code checks primal and dual feasibility and the objective gap. The reported certificate error is the maximum of these scaled residuals.

The constraint matches the original synthetic path, which can itself differ from the treated history. It does not preserve regularization cost. With fixed positive ridge penalty there can be a unique optimizer and many other convex donor mixes matching the same fitted path. The exercise asks how much that regularization choice matters for the estimate. Ridge-augmented weights outside the simplex cannot serve as the anchor here.

### What if the untreated gap drifts?

`bound_trend` uses the **raw** treated-minus-donor gap and keeps the donor weights fixed. Suppose the untreated gap would have continued from its last observed pre value. Bound either the absolute slope at each post step by $M$, or the absolute change in slope by $M$, carrying forward the final pre slope. Use equally spaced dates. For post contrast coefficients $c_h$ the center extrapolates a flat or linear gap respectively, so it need not equal the synthetic DID estimate. The radius is

$$
M\sum_{j=1}^{T_1}\left|\sum_{h=j}^{T_1} c_h L_{hj}\right|,\qquad
L_{hj}=1\quad\text{for slope},\quad L_{hj}=h-j+1\quad\text{for curvature}.
$$

Reverse cumulative sums evaluate this in linear time. The returned paths attain the endpoints even for signed contrasts. `breakdown` is the smallest bound permitting zero, and `max_pre_change` is the largest observed absolute pre difference of the same order where available. Reporting the latter helps calibrate assumptions, but sampling noise can inflate it. These are conditional identified sets with the pre history treated as known. For formal robust confidence sets accounting for sampling error see [Rambachan and Roth (2023)](https://academic.oup.com/restud/article-abstract/90/5/2555/7039335) and [HonestDiD](https://github.com/asheshrambachan/HonestDiD).

### Recent directions

Two issues for a field application are donor exposure and using the same observations for fitting and assessing errors. A [2026 Biometrics study](https://academic.oup.com/biometrics/article-abstract/82/2/ujag054/8657883) examines Bayesian shrinkage under spillovers. A [2026 preprint on time-split validity](https://arxiv.org/abs/2610.32383) studies separating fit and assessment dates, and a [geometry preprint](https://arxiv.org/abs/2610.26576) considers which predictor metrics rationalize donor combinations. Here the predictor metric is fixed, the held-out dates serve as diagnostics, and exposure screening remains an external design choice.

## California Proposition 99

The [public synthdid panel](https://synth-inference.github.io/synthdid/reference/california_prop99.html) records annual cigarette packs per person for California and 38 control states over 1970–2000. There are 19 pre years through 1988 and 12 post years starting in 1989. Use the supplied state subset and treatment flags. Comparisons are in packs per person per year. This is an estimator benchmark on measured sales. The exercise does not establish effects on health, individual behavior or other states.

| Comparison | Result |
|---|---:|
| Uniform DID | −27.3491 |
| Synthetic DID, active-set solution | −15.6054 |
| Published synthdid vignette | −15.6038 |
| Raw outcome synthetic control, unpenalized anchor | −19.5136 |
| Ridge-augmented control with rolling penalty selection | −12.3747 |
| Sham policy over 1985–1988 | −1.9895 |
| Range after deleting each control in turn | [−17.0600, −14.9844] |
| Mean and SD of 38 donor-only placebos | 0.3848 and 9.3684 |
| Convex donor range at the same adjusted pre fit | [−17.2805, −11.6875] |
| Convex donor range allowing 0.5 pack per pre date | [−21.5770, −6.4615] |
| Conditional bound for an untreated-gap slope of at most 1 pack/year | [−21.0562, −8.0562] |

**Numerical replication.** The [reference vignette](https://synth-inference.github.io/synthdid/articles/synthdid.html) reports −15.60383. The optional Python script reconstructs the [reference implementation's](https://github.com/synth-inference/synthdid) finite Frank–Wolfe stopping and sparsification rule, yielding −15.60382787. The native solver uses the same SDID objectives with a tighter optimality check and yields −15.60539792. SciPy SLSQP agrees with the native estimate to within 0.0001. The vignette's synthetic control comparison also differs from the exact unpenalized anchor here. Its package uses a small nonzero penalty and a finite iteration rule.

**Concentration and extrapolation.** Effective support is 16.39 controls and 2.78 dates. The largest sensitivity in the donor exercise appears when varying all donor shares together. Deleting one donor at a time misses this variation. For ridge augmentation, the first eight pre years train the first fold. The grid spans 0.01 to 10,000 by powers of ten. The minimum one-step RMS error is 1.7845 at 0.01, almost tied with 1.7850 at 0.1. The selected fit puts **0.7876 total mass on negative weights**. This substantial extrapolation and the grid boundary make a strong case for reporting alternative penalties. Under the separate slope model the sign can change at 2.2394 packs/year of gap drift. All sensitivity ranges condition on the observed sample.

## Reproduce the checks

The 269 checks are offline. They compare ordinary DID and the unaugmented anchor with Peira, verify KKT and adding-up identities, test held-out timing, enumerate assignments, check cluster-deletion covariance and enumerate all 32 vertices of small trend restriction boxes. Run from the repository root.

```sh
b=build/economics
cmake -S domains/economics -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2 --target check_economics_synthetic_sdid check_economics_synthetic_augmented check_economics_synthetic_inference check_economics_synthetic_sensitivity
ctest --test-dir "$b" -R '^check_economics_synthetic_' --output-on-failure
```

The optional [numerical reference](tests/reference.py) uses NumPy and SciPy. It solves constrained least squares by SLSQP, fits separate donor outcome regressions and solves the envelope programs with HiGHS. With no arguments it prints the synthetic benchmarks. Passing the [California data](https://github.com/synth-inference/synthdid/blob/master/data/california_prop99.csv) and the [native application](examples/california.cpp) checks the panel shape, dates and adoption flags and compares the output of both implementations. Store the CSV in the ignored build folder. The snapshot used above has SHA-256 `550d24c2f743507d097692d181bdbbf36c6168a39a0b6fc831cc89d98082f7de`.

```sh
b=build/economics
python3 domains/economics/synthetic/tests/reference.py
cmake --build "$b" --target example_economics_california
curl -fL https://raw.githubusercontent.com/synth-inference/synthdid/master/data/california_prop99.csv \
  -o "$b/california_prop99.csv"
OPENBLAS_NUM_THREADS=1 python3 domains/economics/synthetic/tests/reference.py \
  "$b/california_prop99.csv" "$b/example_economics_california"
```
