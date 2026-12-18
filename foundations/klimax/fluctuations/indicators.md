# Which changes can a monitor distinguish?

[Spatial fluctuations](README.md) gives a law for a field near equilibrium and a covariance for a set of exposures. Two questions remain. How much does a reported indicator vary across repeats of the same experiment? If two physical models were possible, could this experiment distinguish them?

## Worked design with two sites

Suppose a slowly decaying difference between sites can be produced by changing a transport parameter. Compare $d=0.5$ and $d=0.95$ in the [two-site model](README.md#a-slowing-spatial-contrast). Six half-unit exposures start at 0, 1, 3, 6, 10 and 15. A site has a reporting error of variance 0.02. The errors at the two sites are independent. Write the full record in time order with the two sites adjacent at every time.

```cpp
#include <klimax/fluctuations/exposure.hpp>
#include <klimax/fluctuations/indicators.hpp>
#include <klimax/fluctuations/inference.hpp>
#include <iostream>

int main() {
  using namespace klimax::fluctuations;
  Matrix j(2);
  j.a = {.8, 1, -1.8, -1};
  std::vector<Exposure> windows;
  std::vector<Vector> offsets(2);
  for (double t : {0., 1., 3., 6., 10., 15.}) {
    windows.push_back({{1,0,0,0}, t, t+.5});
    windows.push_back({{0,0,1,0}, t, t+.5});
    offsets[0].insert(offsets[0].end(), {1.,0.});
    offsets[1].insert(offsets[1].end(), {0.,1.});
  }
  const auto kernel = [&](double d) {
    Dynamics model(Graph(2,{{0,1}}), j, Vector{.1,d});
    Stationary law(model, {Matrix::identity(2), Matrix(2), {}});
    return exposure_covariance(law, windows);
  };
  const auto form = dispersion_form(Vector{1,1});
  std::vector<Matrix> forms{panel_form(form,6), panel_form(form,6,1)};
  const Matrix noise = .02*Matrix::identity(12);
  auto a = kernel(.5), b = kernel(.95);
  for (auto& k : {a,b}) {
    auto r = indicators(forms, offsets[0], k, noise);
    for (std::size_t i = 0; i < forms.size(); ++i) {
      auto term = r.terms[i];
      std::cout << term.background << " " << term.process << " "
                << term.error << " " << std::sqrt(r.covariance(i,i)) << "\n";
    }
    std::cout << r.covariance(0,1) << "\n";
  }
  for (auto columns : {std::vector<Vector>{}, offsets}) {
    Comparison pair(a+noise, b+noise, columns);
    auto d = pair.under_alternative();
    std::cout << d.divergence << " " << d.other_scale << " "
              << d.minimum << "\n";
  }
}
```

The first site has a fixed mean one unit above the second. First take this difference as given. The two indicators use the same spatial variance form, either at each time or between consecutive snapshots.

| Diffusivity | Averaged indicator | Fixed field | Fluctuations | Error | Sampling SD |
|---:|---|---:|---:|---:|---:|
| 0.50 | At each time | 0.25 | 1.6135 | 0.01 | 1.2628 |
| 0.50 | Consecutive | 0.25 | 0.5287 | 0 | 1.1243 |
| 0.95 | At each time | 0.25 | 17.1065 | 0.01 | 21.5252 |
| 0.95 | Consecutive | 0.25 | 15.9423 | 0 | 21.8130 |

Add the middle three columns to obtain the expectation. The consecutive pairs span different durations, so this is a design-specific summary. The two indicators have covariance 1.0835 in the first model and 468.344 in the second. Six exposures from a very slowly evolving field can give a noisy estimate. Treating pairs as independent would lose this feature.

Now compare the two models using all available measurements. If the second model is true, how much evidence do we expect against the first?

| Observation design | Expected log likelihood ratio in nats | Best multiplier on the reference covariance | Divergence after that rescaling |
|---|---:|---:|---:|
| Only the spatial mean | 0 | 1 | 0 |
| Both sites, known baselines subtracted | 16.8308 | 4.1680 | 6.3875 |
| Both sites, unknown separate baselines | 0.8860 | 1.2557 | 0.7459 |

The fixed offset in the slow contrast is hard to separate from a persistent random difference. This is a reason to obtain independent baseline observations or extend follow-up. All three comparisons are **design expectations** under specified laws. They neither evaluate a particular realization nor give a false-alarm rate.

## Quadratic indicators

Use [`indicators.hpp`](include/klimax/fluctuations/indicators.hpp) to evaluate $T_A=x^\top A x$ for one or more symmetric forms $A$.

* `dispersion_form(weights)` returns $\operatorname{diag}(w)-ww^\top$ after normalizing the nonnegative weights to sum to one. Zero weights remove sites. Include only finite placeholders at those positions. Use a separate form for each observation mask.
* `band_form(graph,begin,end)` returns $U_B U_B^\top/n$ for the half-open range of ordered Laplacian modes. A cut through an unresolved eigenspace throws. The contribution of all nonzero modes is the dispersion about separate connected-component means. The graph Laplacian divided by the number of sites gives edge energy per site.
* `panel_form(A,k,lag)` averages $x_t^\top A x_{t+\ell}$ over $k-\ell$ pairs. It accepts signed forms too. An explicit matrix can represent irregular pairs or changes between windows. `quadratic` evaluates any one form on a record. A ratio of two such indicators generally has expectation different from the ratio of expectations.

Supply the joint mean $\mu$, process covariance $P$ and independent recording-error covariance $E$. Each covariance can have temporal and spatial correlations and may be singular. Use `exposure_covariance` with zero reporting variances when supplying errors separately. For $C=P+E$,

$$
 \mathrm E[T_A]=\mu^\top A\mu+\mathrm{tr}(AP)+\mathrm{tr}(AE).
$$

The first term need not reflect dynamics. Subtracting the third term gives an unbiased correction for known independent errors and can give negative values on a particular record. Additional uncertainty in a fitted mean field or noise model requires a separate analysis.

For jointly Gaussian data factor $C=F F^\top$ and set $H_A=F^\top A F$, $b_A=F^\top A\mu$. Writing $x=\mu+Fz$ with standard normal $z$ gives

$$
 \operatorname{Cov}(T_A,T_B)=2\operatorname{tr}(H_AH_B)+4 b_A^\top b_B.
$$

For a single indicator the third and fourth cumulants follow by expanding the log moment generating function. For $j=3,4$ they are

$$
 2^{j-1}(j-1)!\left[\operatorname{tr}(H_A^j)+j b_A^\top H_A^{j-2} b_A\right].
$$

See [Lancaster on traces and cumulants](https://academic.oup.com/jrsssb/article/16/2/247/7026669). Divide these by the standard deviation to powers three and four for skewness and excess kurtosis when the variance is resolved. A nominally zero variance can have an absolute error on the scale of rounding the input covariance, especially with a nonzero mean. Higher cumulants can overflow for extreme physical units.

## Competing observation laws

[`inference.hpp`](include/klimax/fluctuations/inference.hpp) uses an [error contrast construction](https://academic.oup.com/biomet/article-abstract/58/3/545/233494). The two hypotheses give full covariance matrices $A$ and $B$ in the same observation order. Supply vectors spanning their **common** nuisance mean space, for example independent sensor offsets, a shared trend sampled over each exposure, or external calibration terms. For a known mean, subtract it directly before calling `evaluate`. The design must be fixed across the comparison.

1. Compute orthonormal residual columns $Z$ by column-pivoted Householder QR after normalizing the supplied mean columns. The columns must be linearly independent and leave at least one residual direction.
2. Restrict to $A_r=Z^\top A Z$ and $B_r=Z^\top B Z$. Both must be numerically positive definite. The input matrices can be singular along removed constraints.
3. Factor $A_r=LL^\top$ and diagonalize $L^{-1} B_r L^{-\top}=U\Lambda U^\top$. Each column of $W=Z L^{-\top}U$ gives a linear combination of the original readings. Then $W^\top A W=I$ and $W^\top B W=\Lambda$. This is related to [Karhunen–Loève data compression](https://arxiv.org/abs/1707.08950). A repeated relative variance identifies a subspace. The choice of its individual vectors is arbitrary.

For $z=W^\top x$, `evaluate` returns the projections, squared radii $q_A=\sum z_i^2$, $q_B=\sum z_i^2/\lambda_i$ and log likelihood ratio

$$
 \log(p_B/p_A)=\tfrac12(q_A-q_B-\sum_i\log\lambda_i).
$$

Under $B$ its expectation and variance are $\frac12\sum_i(\lambda_i-1-\log\lambda_i)$ and $\frac12\sum_i(\lambda_i-1)^2$. `under_alternative` returns these values. `under_reference` exchanges the laws, reciprocates the relative variances and reports the mean in favor of $A$. This makes both divergences nonnegative. A large ratio **or** a very small one can identify an informative direction.

There are two different uses of a variance multiplier.

* Before observing data, minimize $D(B\Vert cA)$ over $c>0$. The minimizer is the arithmetic mean of the $m$ relative variances. Replace every $\lambda_i$ by $\lambda_i/c$ to calculate the remaining divergence. This is `minimum`.
* For a given nonzero residual record, `profile` maximizes each Gaussian contrast likelihood over its own scale. The estimates are $q_A/m,q_B/m$ and the profiled log ratio is $(m\log(q_A/q_B)-\sum\log\lambda_i)/2$. One residual alone cannot distinguish shape after this fit.

Both operations scale the **whole** covariance. For known absolute instrument noise, change only the process covariance and compare a grid of fully specified hypotheses. Refit within each calibration replicate if searching over sensors, model parameters or windows. These calculations use dense matrices. With $N$ records and $r$ forms the moment calculation costs $O(rN^3+r^2N^2)$ time and $O(rN^2+r^2)$ storage. The comparison costs $O(N^3)$ to construct and $O(N^2)$ per record.

## Testing a warning claim

A change of covariance may reflect [noise with changing correlation](https://doi.org/10.1103/PhysRevResearch.4.013230), an observation change or an actual change in stability. Compare at least one rival mechanism and evaluate the observation process identically for all candidates. [Spatial and temporal warning skill under external forcing](https://doi.org/10.1088/2632-072X/ae6217) motivates testing how well the equilibrium assumption holds as forcing speeds up. If the forcing changes appreciably during relaxation, simulate a transient process. A stationary law may be inadequate.

Keep stable and nontransition records in the evaluation. [Conditioning on observed collapses](https://arxiv.org/abs/1210.1204) can bias tests. The [2025 study of ambiguity in climate indicators](https://www.nature.com/articles/s41558-025-02328-8) motivates checking how data processing affects trends. See the [evaluation protocol](../../../docs/criticality-and-observation.md) for a wider set of diagnostics.

## Checks

```sh
b=build/fluctuations
cmake -S foundations/klimax -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --target check_klimax_indicators check_klimax_inference
ctest --test-dir "$b" -R '^check_klimax_(indicators|inference)$' --output-on-failure
OPENBLAS_NUM_THREADS=1 python -B foundations/klimax/fluctuations/tests/indicators.py \
  "$b/check_klimax_indicators" "$b/check_klimax_inference"
```

The optional [Python checks](tests/indicators.py) use tensor Gauss–Hermite integration with five nodes per coordinate to integrate polynomials through degree eight, including the fourth moment of signed lagged products. They also use an SVD null space, independent time integration from the [physical-coordinate model](tests/reference.py) and dense Gaussian likelihoods. The two comparisons cover 40 indicator values and 203 measurements of the contrasts, likelihoods and expected information.
