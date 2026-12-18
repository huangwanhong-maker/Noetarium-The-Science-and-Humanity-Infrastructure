# Receptor models for particulate matter

A filter measures the combined chemistry of many contributions to ambient particulate matter. Can those measurements separate the contributions? Can the chemistry reconstruct independently reported PM₂.₅ mass when a tracer is missing?

The [Baltimore experiment](#baltimore-mass-reconstruction) holds out 144 later mass measurements. Omitting sulfate increases the three-factor reconstruction error from 3.17 to 3.52 µg/m³. A separate example shows how exactly the same chemical measurements can support either 20% or 80% attribution to one factor. These are distinct questions about predictive performance and identification.

Use C++20 target `air_quality::receptor`. All model inputs are in memory. The experimental dataset and Python dependencies are optional.

| Available information | Method |
|---|---|
| Paired measurements and uncertainties | [Panel](include/air_quality/receptor/observations.hpp) holds signed observations, scales and an explicit observation mask. |
| Fixed source signatures | [Mixture](include/air_quality/receptor/mixing.hpp) fits nonnegative contributions with diagonal or correlated noise and finds their attainable ranges. |
| Bounds on signatures and censored measurements | [Composition](include/air_quality/receptor/composition.hpp) enforces a chemical mass balance and bounds the required measurement discrepancies. |
| Repeated samples and unknown signatures | [factorize](include/air_quality/receptor/factorization.hpp) estimates positive matrix factors with uncertainty weights, optional robust loss and multiple starts. |
| Two contributions may be interchangeable | [Rotation](include/air_quality/receptor/ambiguity.hpp) constructs distinct solutions with identical reconstructed chemistry. |

## Fixed profiles and uncertain measurements

Let $F_{kj}$ be the amount of tracer $j$ per unit contribution from source $k$. Keep the same tracer order in every input. Given $m$ observed species, measured vector $y$ and error covariance $C$, estimate nonnegative source contributions $x$ by minimizing

$$
Q(x)=(F^\top x-y)^\top C^{-1}(F^\top x-y).
$$

In a physical chemical mass balance, a mass fraction is dimensionless and the contributions have the units of $y$. For an empirical basis the interpretation depends on normalization. A zero coefficient is allowed. An unconstrained signed observation, for instance after a blank correction, still contributes to the residual.

```cpp
#include <air_quality/receptor/mixing.hpp>
#include <iostream>

int main() {
  using namespace air_quality::receptor;
  auto f = Rectangular::from_rows({{.2,.4},{.1,.2}});
  Panel p(Rectangular::from_rows({{.3,.6}}),
          Rectangular::from_rows({{.02,.04}}));
  Mixture sample(f,p,0);
  auto total = sample.support(Values{1,1},0);
  std::cout << sample.fit().rank << ' ' << total.lower.value << ' '
            << total.upper.value().value << '\n';
}
```

This prints `1 1.5 3`. The profiles are proportional. The total source concentration can double while both tracers remain exactly fixed. By contrast `Values{2,1}` gives an identified value of 3. A single fitted solution alone would conceal this distinction.

### Observation contract

* A `Panel` is samples by species. Its uncertainty matrix holds positive uncertainty **scales** in the same units as each measurement. An optional flat row-major `std::vector<bool>` is true at observed cells. Masked values are ignored even when nonfinite. Every sample needs an observation. Learning profiles also requires an observation for every species.
* `Mixture(f,p,i)` removes masked species and uses diagonal variances $u_{ij}^2$. `Mixture(f,y,covariance)` accepts a symmetric positive definite covariance of the observed species. For a partial vector first select the corresponding **marginal covariance** submatrix. Taking a submatrix of the precision instead would condition on the missing values.
* If $C=LL^\top$, the design and response are whitened by solving with $L$. The implementation scales design columns and response separately before [Tyche's active-set nonnegative least squares](../../../foundations/tyche/regression/include/tyche/regression/nnls.hpp). It checks first-order optimality, restores the input units and reports the numerical rank of the whitened, column-scaled design.

### Attainable targets

`support(c,extra_q)` returns the smallest and largest values of $c^\top x$ for $x\ge 0$, $c\ge 0$ and $Q(x)\le Q_{\min}+\Delta$, with $\Delta=$ `extra_q`. Each finite endpoint includes a witness vector. An absent upper endpoint indicates an unobserved source with positive target weight. Nonnegative signatures and an invertible whitening transformation exclude other nonnegative recession directions except combinations of invisible sources.

The following derivation uses the whitened coordinates $A,b$ and the correspondingly transformed target. Enumerate independent subsets of the source columns. On a subset $S$ use a [pivoted QR](../../../foundations/calx/numerics/linalg/include/calx/linalg/qr.hpp) of $A_S$. In pivot order let $z_0$ be the unconstrained least-squares point, $q_0$ its residual sum of squares, $R$ the triangular factor and $d=R^{-\top}c_S$. For a nonempty ellipsoid and nonconstant target the two unconstrained extrema are

$$
z_0 \pm \sqrt{Q_{\min}+\Delta-q_0}\;R^{-1} d /\lVert d\rVert_2 .
$$

Keep nonnegative extrema. If an optimum hits a zero coordinate, a smaller subset represents it. If a support is dependent, move in a null direction without worsening the target until one coefficient vanishes, unless the objective is unbounded. A constant target needs only a feasible center on some subface. The empty support is checked separately. The implementation limits this exponential search to 12 sources. Ordinary fitting has no such limit.

$\Delta$ specifies an error budget. It has no default coverage guarantee. An interior Gaussian profile-likelihood approximation requires externally fixed signatures, calibrated errors, identifiability and suitable regularity. Zero boundaries, profile selection and source model errors complicate inference.

## Source fractions, hard limits and missing chemistry

Suppose only bounds on the source composition are known. For source $k$ let $x_k$ be total mass and $z_{kj}$ the mass of species $j$ assigned to it. For disjoint measured species in common mass units impose

$$
\ell_{kj} x_k\le z_{kj}\le h_{kj}x_k,\qquad
a_k x_k\le\sum_j z_{kj}\le b_k x_k,\qquad
L_j\le\sum_k z_{kj}\le U_j .
$$

Here $[a_k,b_k]\subseteq [0,1]$ bounds the fraction represented by the measured species. This accounts for unobserved material. A separate total interval can bound $\sum_k x_k$. Avoid double counting, for instance including organic carbon and organic matter derived from that same carbon as separate fractions.

```cpp
#include <air_quality/receptor/composition.hpp>
#include <iostream>

int main() {
  using namespace air_quality::receptor;
  Composition sources(Rectangular::from_rows({{.2},{.6}}),
                      Rectangular::from_rows({{.4},{.8}}),
                      {{0,1},{0,1}});
  std::vector<Interval> marker{{5,5}};
  auto range = sources.support(marker,Values{1,0},{10,10}).value();
  std::cout << range.lower.value << ' ' << range.upper.value().value << '\n';
}
```

The first source can contribute between **2.5 and 7.5** of ten mass units. The precise marker reading of five leaves room for composition uncertainty. Use `Interval{0,limit}` when only an upper limit applies and `Interval{}` for no information. Infeasible observations return an empty outer optional. Feasible but unbounded targets lack only the upper endpoint.

This is an exact linear formulation under independent fraction bounds and the specified closure constraints. Any positive $x_k$ recovers a feasible profile via $z_{kj}/x_k$. A zero contribution assigns zero to every species. Internally the solver uses $z_{kj}=\ell_{kj}x_k+(h_{kj}-\ell_{kj})v_{kj}$ with $0\le v_{kj}\le x_k$, eliminating $v$ for fixed fractions. It rescales rows before [two-phase simplex](../../../foundations/calx/numerics/optimisation/include/calx/optimisation/linear_programming.hpp) and checks primal feasibility, dual feasibility and objective agreement at finite optima. This dense formulation suits small source libraries. Large scale disparities warrant rescaling and independent checks.

For signed observations `minimum_slack(panel,i,total)` replaces the hard tracer intervals by $|\sum_k z_{kj}-y_j|\le d u_j$ and minimizes $d\ge0$. Its value is the smallest common multiple of the supplied scales needed for compatibility. This deterministic calculation does not assign probability to any allowed profile. Separate samples can choose different profiles.

## Learning signatures from many samples

[Paatero and Tapper (1994)](https://doi.org/10.1002/env.3170050203) introduced positive matrix factorization with measurement error estimates. Here $Y\approx GF$ with $G$ sample by factor, $F$ factor by species and both matrices nonnegative. For observed cells define $r_{ij}=(Y_{ij}-(GF)_{ij})/u_{ij}$. The ordinary objective is $\sum r_{ij}^2$. A finite `huber` cutoff $h$ gives the [Huber loss](https://doi.org/10.1214/aoms/1177703732) in twice-loss units,

$$
\rho_h(r)=
\begin{cases}
r^2 & |r|\le h,\\
2h|r|-h^2 & |r|>h.
\end{cases}
$$

```cpp
#include <air_quality/receptor/factorization.hpp>
#include <iostream>

int main() {
  using namespace air_quality::receptor;
  Panel p(Rectangular::from_rows({{1,2},{2,4},{3,6}}),
          Rectangular::from_rows({{2,.6},{.5,1},{.7,.9}}));
  auto runs = starts(p,1,3,715,{.tolerance=1e-8,.huber=2.5});
  for (const auto& fit : runs) {
    if (!fit.converged || fit.diagnostics.inactive) continue;
    std::cout << fit.model.profiles(0,0) << ' '
              << fit.model.contributions(2,0) << '\n';
  }
}
```

Each converged fit has profile $(1/3,2/3)$ and last contribution 9. `factorize(p,start,options)` accepts initial profiles directly. `starts` draws independent Philox starts with each species scaled by its largest observed absolute value. It retains every run so that inactive components and failures to converge remain visible.

1. Normalize each nonzero profile to unit sum. Initialize sample contributions by ordinary weighted nonnegative least squares.
2. Update the columns of $F$ given $G$, then the rows of $G$ given $F$. With Huber loss each half-step multiplies the inverse-variance weight by $\min(1,h/|r|)$ evaluated at its current residual, with factor one at zero. The resulting quadratic plus a constant touches and majorizes the loss because it is concave in $r^2$. The ordinary step therefore cannot increase the objective in exact arithmetic.
3. Rescale $G$ to compensate for profile normalization. Optional acceleration extrapolates successive normalized matrices, projects onto the nonnegative orthant and accepts only a strict improvement without additional inactive factors.
4. Check the largest projected score divided by the norm of that coordinate's uncertainty-scaled design column. Positive coordinates require zero score. Zero coordinates permit a nonpositive score. This scale-invariant first-order diagnostic controls `converged`. Inspect the loss trace, unmodified `q`, species residual totals, downweighted count and inactive count as well.

The joint objective is nonconvex. A stationary fit may have inactive factors or need another initialization. The model assumes time-invariant profiles and diagonal error weights. It makes no adjustment for nonrandom detection failures. A robust loss can suppress genuine short pollution events, so retain and inspect the ordinary residuals.

## When two factors exchange attribution

```cpp
#include <air_quality/receptor/ambiguity.hpp>
#include <iostream>

int main() {
  using namespace air_quality::receptor;
  Factors m{Rectangular::from_rows({{3,1},{2,2},{1,3}}),
            Rectangular::from_rows({{.75,.25},{.25,.75}})};
  Rotation pair(m,0,1);
  std::cout << pair.minimum_right().contributions(1,1) << ' '
            << pair.maximum_right().contributions(1,1) << '\n';
}
```

The middle sample has four units. The second factor can account for **0.8 to 3.2** while all six reconstructed measurements stay fixed.

After normalization, write $F(t)=(1-t)F_0+tF_1$. Nonnegative profiles define an interval $[a,b]$ on this line. For samples of positive pair mass $m_i=G_{i0}+G_{i1}$, let $t_i=G_{i1}/m_i$. All oriented pair rotations are parameterized by endpoints

$$
a\le L\le\min_i t_i,\qquad \max_i t_i\le R\le b.
$$

With new profiles $F(L),F(R)$ the second contribution becomes $m_i(t_i-L)/(R-L)$. It decreases with both endpoints, as does its contribution to each individual species. For instance the latter derivative in $R$ is $-m_i(t_i-L)F_j(L)/(R-L)^2$. The two opposite corners therefore give simultaneous extremes. The code rejects effectively coincident profiles or constant mixture fractions. For two independent factors this accounts for the full oriented ambiguity preserving their product. With more factors it explores one pair at a time. It leaves other products fixed and cannot bound arbitrary simultaneous transformations or changes to unobserved cells.

## Baltimore mass reconstruction

### Data and split

The [EPA PMF 5.0 user guide](https://www.epa.gov/sites/default/files/2015-02/documents/pmf_5.0_user_guide.pdf#page=36) describes the Baltimore example in Table 2. Use the paired [concentrations](https://github.com/quanted/esat/blob/82d25373bf90473b2d4bee10a48aad66bf443a13/data/Dataset-Baltimore_con.txt) and [uncertainties](https://github.com/quanted/esat/blob/82d25373bf90473b2d4bee10a48aad66bf443a13/data/Dataset-Baltimore_unc.txt) distributed with the [Environmental Source Apportionment Toolkit](https://joss.theoj.org/papers/10.21105/joss.07316). The driver pins the repository revision and SHA-256 of each file. These are processed example inputs. There are no row-level raw laboratory quality flags in the two tables.

1. Match all **630** dated samples from 14 December 2000 to 5 July 2007. Dates are irregular. Ignore empty lines. Interpret the concentration scale as µg/m³, the usual mass unit for these US particulate monitoring records. The text headers omit units.
2. Keep ammonium ion, calcium, elemental carbon, iron, organic carbon, potassium ion, silicon, sulfate, total nitrate and zinc. This choice uses ten channels classified as strong in Table 2. Omit organic matter to avoid counting derived carbon twice.
3. In 48 records at least one selected uncertainty equals four times its paired concentration to numerical precision. Exclude these records as possible missing-value substitutions. This heuristic can exclude valid measurements and leave other substitutions undetected. Keep all other dates including potential event days. The selection and factor counts differ from EPA's demonstration.
4. Train on the remaining **438** samples through 2005. Evaluate on **144** from 2006–07. PM₂.₅ mass never enters profile estimation. The Python driver keeps the later mass out of the C++ input entirely. The test uses other measurements from the **same** later sample, so this evaluates chemical reconstruction without forecasting future concentrations.

### Model choices

The three training experiments are ordinary rank three, rank three with Huber cutoff 2.5, and ordinary rank four. Use three starts each, Philox seed 38124, a 550-sweep limit and normalized score tolerance 0.005. Select the lowest objective among stationary fits with no inactive factors in that experiment. All rank-three runs met the criterion. Two rank-four starts reached the sweep limit, leaving one eligible fit. Additional starts are advisable in a source study.

For the primary fit the largest fractions of the three learned profiles are organic carbon (0.698), total nitrate (0.466) and sulfate (0.628). These describe empirical patterns. Assigning them to particular industries or emissions categories would require supporting source signatures, transport and other measurements.

Fit nonnegative coefficients $c$ mapping the early $G$ to PM₂.₅ mass with ordinary least squares and no intercept. The supplied uncertainty for mass is exactly 10% of the reported mass in these files. Using that uncertainty for calibration would preferentially weight low-mass samples. The chosen calibration gives equal weight to each training sample. Its coefficients are empirical and need not be physical conversion factors.

For every later sample, hold $F$ and $c$ fixed and fit contributions using `Mixture` with ordinary weighted least squares. Even the robust training experiment uses this same test procedure. Predict $c^\top x$. Repeat with the sulfate uncertainty multiplied by three, then with sulfate masked entirely. In each case compute the conditional attainable mass range for $\Delta=4$.

### Results

All columns except counts are in µg/m³. Bias is predicted minus measured. Width is the median conditional range width. Inside counts the measured masses inside that range, out of 144.

| Training | Sulfate at test | RMSE | MAE | Bias | Width | Inside |
|---|---|---:|---:|---:|---:|---:|
| Training mean | Unused | 7.579 | 6.399 | +2.452 | — | — |
| Direct nonnegative regression on ten species | Available | 2.543 | 1.762 | +0.143 | — | — |
| Three factors | Available | 3.166 | 2.186 | +0.222 | 1.771 | 42 |
| Three factors | Triple uncertainty | 3.368 | 2.355 | +0.621 | 2.273 | 45 |
| Three factors | Missing | 3.522 | 2.509 | +0.854 | 2.503 | 46 |
| Three robust factors | Available | 3.111 | 2.160 | +0.313 | 1.802 | 40 |
| Three robust factors | Triple uncertainty | 3.325 | 2.340 | +0.684 | 2.286 | 44 |
| Three robust factors | Missing | 3.484 | 2.493 | +0.904 | 2.532 | 48 |
| Four factors | Available | 2.829 | 2.056 | +0.605 | 2.272 | 51 |
| Four factors | Triple uncertainty | 3.121 | 2.323 | +0.985 | 2.663 | 49 |
| Four factors | Missing | 3.319 | 2.516 | +1.209 | 2.847 | 48 |

The more direct ten-channel regression predicts mass best on this split. The latent model permits separate questions about attribution and consistency. The primary conditional ranges contain only 42 measured masses. They exclude calibration error, profile uncertainty, unmeasured species and errors in the target mass. Using them as 95% prediction intervals would be misleading.

**Sensitivity to date selection.** In the primary experiment, withholding sulfate increases RMSE by 0.356 µg/m³. A paired moving-block resample uses the same resampled indices for both errors. For a block size $b$, draw starts uniformly from all complete length-$b$ blocks, concatenate and truncate at 144 samples. The middle 95% of 5,000 resampled differences is [0.119, 0.644] for four adjacent observations, [0.158, 0.688] for eight and [0.190, 0.691] for sixteen. The blocks preserve sample order locally. They span different numbers of days and do not address seasonality, temporal drift or fitting uncertainty. These are sensitivity summaries conditional on the fitted models.

**Sensitivity to source composition.** Treat each primary profile as a composition of the ten modeled tracers only, so its entries must sum to one. With fixed fractions, the median minimum standardized discrepancy across the later samples is 3.050 and 23 samples fit all ten channels within two uncertainty units. Allow each fraction to range from 80% to 120% of its fitted value, still enforcing the unit sum and preserving structural zeros. The median becomes 2.053 and 70 samples meet the same criterion. This is a deliberate perturbation. No data-derived claim about 20% variability is implied.

### Reproduce the experiment

Run from the outer repository. The [C++ example](examples/baltimore.cpp) uses standard input. The [Python driver](examples/baltimore.py) requires Python 3.10 or newer, NumPy, SciPy and curl. The checked run used NumPy 2.1.3 and SciPy 1.15.3. The C++ tests need only the repository dependencies.

```sh
build=build/earth-next/air-receptor/reproduce
mkdir -p "$build/tmp" "$build/cache"
export TMPDIR="$PWD/$build/tmp" PYTHONPYCACHEPREFIX="$PWD/$build/cache"
cmake -S domains/air-quality -B "$build" -DAIR_QUALITY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" -j2 --target check_air_quality_receptor_mixing \
  check_air_quality_receptor_factorization check_air_quality_receptor_composition \
  example_air_quality_baltimore
ctest --test-dir "$build" -R '^check_air_quality_receptor_' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/air-quality/receptor/examples/baltimore.py \
  "$build/example_air_quality_baltimore" --cache "$build/cache" --download
```

Omit `--download` once both inputs are cached. The driver reports each run's experiment, start, sweeps, loss, ordinary $Q$, stationarity, inactive count and number of downweighted cells. Prediction rows use experiment IDs 0–2 in the order above and sulfate IDs 0, 1, 2 for available, triple uncertainty and missing.

### Independent checks

The driver compares 11,162 values with relative tolerance $2\times 10^{-7}$ and absolute tolerance $2\times 10^{-8}$.

* Recompute the two projected scores, objective, normalization and chemical residuals from the selected factors. Refit each ordinary training contribution and all mass calibration coefficients with SciPy NNLS. This verifies first-order conditions, without asserting a global optimum. [Separate tests](tests/check_factorization.cpp) check two complete alternating sweeps against SciPy for a masked, signed fixture with an outlier.
* For every later sample and sulfate scenario, refit by SciPy NNLS and find **both** endpoints with an independent dual search. The observed designs here have full column rank. Solve $A^\top d=c$. Applying NNLS to $b\pm\lambda d$ optimizes a linear perturbation of the residual objective. Brent root finding locates the residual budget boundary, with an explicit lower endpoint at zero if reached earlier. [Fixed-profile tests](tests/check_mixing.cpp) also cover rank deficiency, missing sources, correlated errors, unit changes and 640 randomized nested ranges.
* For the composition test, SciPy's HiGHS solver optimizes the assigned masses directly, eliminating each source total by summation. Compare all 288 slack values with the lifted C++ formulation. [Composition tests](tests/check_composition.cpp) cover censored markers, infeasibility, unbounded objectives and 120 analytical random mixtures.

## Further reading and limits

* [EPA's receptor modeling overview](https://www.epa.gov/scram/air-pollutant-receptor-modeling) distinguishes chemical mass balance with supplied signatures from factor models estimating both sides. [Paatero et al. (2014)](https://amt.copernicus.org/articles/7/781/2014/amt-7-781-2014.html) describe displacement and bootstrap diagnostics for PMF. The exact two-factor rotations here hold the reconstructed matrix fixed. They do not implement the full EPA PMF or ME-2 workflow.
* [Bayesian auto-correlated matrix factorization (2024)](https://amt.copernicus.org/articles/17/1251/2024/) explicitly models temporal dependence. A [2025 PMF validation study](https://amt.copernicus.org/articles/18/6817/2025/) discusses tracer choice and comparison with measured source libraries. The [2026 Fos–Marseille study](https://ar.copernicus.org/articles/4/231/2026/) applies rolling PMF across two monitoring sites to examine changing particle sources. A static signature model can hide that variation.
* [Jin and Datta's identification preprint](https://arxiv.org/abs/2510.03616) studies conditions under which geometric structure supports consistent estimation. A [separate Curtis Bay preprint](https://arxiv.org/abs/2511.11833) applies geometric factorization to high-frequency Baltimore sensor measurements. Both were revised in 2026. The historical EPA example here uses different data.
* A monitor records ambient chemistry at one location. Estimating human exposure requires location, timing and population information, as in the [monitoring guide](../monitoring.md). Neither factor magnitude nor residual fit determines toxicity, health burden or the causal effect of an emissions intervention.
