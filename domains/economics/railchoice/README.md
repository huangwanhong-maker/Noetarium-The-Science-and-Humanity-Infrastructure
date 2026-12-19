# Which railway service would passengers choose?

People often make several choices in a stated-preference survey. If one person repeatedly pays more to avoid a transfer, the previous answers carry information about the next one. Redrawing preferences for each answer discards that information. In the [Swiss survey replay](swiss.md), updating the prediction after each answer reduces average test log loss from 0.441 to 0.402 nats per task.

`economics::railchoice` estimates a joint distribution on a finite list of candidate preferences. It allows correlations between fare sensitivity, values of time and dislike of transfers without assuming a multivariate normal distribution. Each support point stays fixed. The fitted quantities are its population shares. The module includes respondent-level standard errors, sensitivity to alternative distributions, and fare, revenue and service comparisons. Inputs are ordinary C++20 data.

## Start with two routes and two tastes

```cpp
#include <economics/railchoice/service.hpp>
#include <iostream>

int main() {
  using namespace economics::railchoice;
  const std::vector<Taste> grid{{.25,12,0,4}, {.25,24,12,2}};
  const Menu before{{45,12,30,0}, {32,13,30,1}};
  const Menu after{{45,12,30,0}, {32,14.5,15,1}};
  const std::vector<Panel> people{
    {{before,0},{before,0}}, {{before,1},{after,1}}, {{after,0},{before,1}}
  };
  Mixture fit(histories(people, grid), {.5,.5}, .05);
  auto prediction = forecast(Panel{{before,1},{after,1}}, grid, fit.mass());
  auto effects = compare(grid, before, after, 1, 1);
  auto result = fit.estimate(effects.benefit);
  auto range = fit.profile(effects.benefit, .02);
  std::cout << prediction.predictions[1][1] << "\n";
  std::cout << result.value << " " << result.standard_error << "\n";
  std::cout << range.lower.value << " " << range.upper.value << "\n";
}
```

The second prediction conditions on the first answer. The remaining outputs concern a new trip by a random member of the fitted population. This toy data set tests the interface. Three people are too few for a reliable large-sample approximation.

## Routes, utility and persistence

[panel.hpp](include/economics/railchoice/panel.hpp) uses `Route{minutes,fare,headway,interchanges}`. Headway is the interval in minutes between departures. `Taste{scale,time,headway,interchange}` contains a strictly positive utility scale per monetary unit, monetary values per hour of travel and per hour of headway, and a monetary equivalent per interchange. The last three values are nonnegative. A headway value can incorporate the effect of waiting. Do not divide headways by two unless the coefficients and model are defined accordingly.

For type $j$ and alternative $k$ with fare $f$, duration $t$, service interval $h$ and number of transfers $m$, define generalized cost and utility

$$
C_{jk}=f_k+v_j t_k/60+u_j h_k/60+d_j m_k,\qquad V_{jk}=-s_j C_{jk}.
$$

Independent type-I extreme-value disturbances within a type give choice probabilities proportional to $\exp V_{jk}$. `evaluate` returns log probabilities and the inclusive value in money units, $s_j^{-1}\log\sum_k\exp V_{jk}$. It centers costs before evaluating the log sum. A surcharge common to all alternatives leaves the odds unchanged and lowers the money measure by that amount.

List **available** alternatives in every menu. Chosen indices start at zero. Menu size can vary and a singleton has probability one. A panel lists one person's answers. Under conditional independence across tasks, $L_{ij}$ is the product of the probabilities of person $i$'s choices given type $j$. `histories` computes $\log L_{ij}$, summing over tasks before integrating over types. In particular $\sum_j w_j L_{ij}$ can differ from multiplying the mixed probabilities of each task.

`forecast` starts from a positive mass vector $w$. It predicts each answer with the current masses and then updates them in proportion to the likelihood of **that answer**. It returns the probability vectors before each update, the posterior distribution at the end, the joint log probability and a Brier score averaged over tasks. The Brier score sums squared deviations from the one-hot answer vector over all alternatives. Conditional precision can improve without any change in population parameters. Survey order effects or learning by the respondent could violate the model.

## Estimation and diagnostics

[mixture.hpp](include/economics/railchoice/mixture.hpp) accepts an $n$ by $K$ table of log probabilities. Use one row per independently sampled person, at least two rows and one to 512 columns. Negative infinity means that a type makes the panel impossible. Each row must have a finite entry. The estimator subtracts each row maximum before exponentiation and restores the offset in reported log likelihoods.

For positive reference masses $\pi$ summing to one and strength $\tau>0$, maximize over the probability simplex

$$
F(w)=\frac{1}{n}\sum_i \log \left(\sum_j L_{ij}w_j\right)
      -\tau\sum_j \pi_j \log(\pi_j/w_j).
$$

The penalty corresponds to $n\tau$ pseudo-respondents distributed over known classes according to $\pi$. It makes the objective strictly concave with an interior solution. This selects among otherwise indistinguishable preferences. If two columns coincide, their fitted masses preserve their prior ratio. Unique penalized estimates do not establish that the data identify every type. Check the support, prior and strength separately. The strength is relative to the mean log likelihood and remains fixed as the sample size changes.

The solver applies damped Newton steps in **relative changes** $dw=Dz$, with $D=\operatorname{diag}(w)$ and $w^\top z=0$. Let $\gamma_{ij}=w_j L_{ij}/\sum_k w_k L_{ik}$ be the posterior mass. The scaled negative Hessian is

$$
B=-D\nabla^2F D=\frac1n\sum_i\gamma_i\gamma_i^\top+\tau\operatorname{diag}(\pi).
$$

Two Cholesky solves impose the equality constraint. Backtracking keeps every mass positive. Concavity bounds the remaining gain by $\max_j g_j-w^\top g$ with $g=\nabla F$. The reported `gap()` is this first-order bound up to floating-point error. The ordinary fit asks for a gap below $10^{-10}(1+\tau)$. A tilted fit includes the largest tilt magnitude in this tolerance factor. Each step costs $O(nK^2+K^3)$. Unresolved conditioning, iteration limits or nonfinite arithmetic raise exceptions.

## Sampling uncertainty and alternatives that fit nearly as well

For type-specific values $c$, `estimate(c)` returns $c^\top w$. Solve $Bz=Dc-\lambda w$ with $w^\top z=0$. The derivative when assigning an infinitesimal mass of the empirical distribution to person $i$ is $(\gamma_i-\bar\gamma)^\top z$. The estimated standard error is the sample standard deviation of these influences divided by $\sqrt n$. This calculation treats each person's entire set of answers as one observation. It holds the support and regularization fixed and does not account for survey design weights, sampling clusters above the person, tuning choices or regularization bias.

`profile(c, allowance)` finds the smallest and largest expected value over all $w$ with $F(w)\ge F(\hat w)-\delta$, where $\delta$ is the supplied positive allowance in nats per person. For a maximum, the method increases or bisects the multiplier $t>0$ in $F+t c^\top w$. If $u$ is a tilted solution with optimization gap $e$, any feasible $w$ satisfies

$$
c^\top w\le c^\top u + \frac{F(u)+e-F(\hat w)+\delta}{t}.
$$

The solver uses the best upper bound and a feasible witness to bracket the answer. It normalizes the score to unit range internally. `lower` and `upper` each contain a witness, its expected value, its loss of fit and the remaining outward numerical gap in payoff units. It minimizes by reversing signs. The default bracket tolerance is $10^{-6}$ times the payoff range. This is a sensitivity exercise. The allowance has no automatic confidence level and the profile cannot discover tastes outside the grid.

## Which decision is being evaluated?

[service.hpp](include/economics/railchoice/service.hpp) compares menus on a common type grid. Pick a route index in each menu to monitor. `compare` returns type-specific shares before and after, changes in expected fare receipts **across the whole menu**, changes in money-valued inclusive utility, and an indicator that a type has lower expected utility. Differences within 32 machine epsilons times the larger of one and the absolute money values count as ties for this last indicator. Use `estimate` or `profile` for a common population. The loss share counts types with lower ex ante expected surplus. Individual realized outcomes can differ.

`fare_for_share` varies one fare inside a declared bracket to reach an externally fixed share of trips. Its price derivative is $-\sum_j w_j s_j p_j(1-p_j)$. With two or more finite alternatives, the share decreases strictly with fare. The routine uses bisection and propagates the share's sampling error through this derivative. An infeasible target or unresolved slope raises an exception. A share target is a planning scenario. It cannot enforce vehicle capacity trip by trip.

The monetary interpretation requires quasi-linear utility and common marginal utility of money across alternatives within a type. The model fixes total journeys and omits route overlap, induced demand, supply costs, crowding and outside modes unless explicitly represented. Within a type, duplicating an alternative increases the log sum even when no service has improved. Offline tests include this counterexample.

## Related methods

* For fixed coefficients or normal random coefficients, see [Nomos conditional logit](../../../foundations/nomos/econometrics/include/nomos/econometrics/conditional_logit.hpp) and [panel mixed logit](../../../foundations/nomos/econometrics/include/nomos/econometrics/mixed_logit.hpp). The [commuting module](../commuting/) studies adjustment of workplaces, wages and housing after a shock.
* [Train's EM algorithms](https://eml.berkeley.edu/~train/papers/EMtrain.pdf) include fixed support with estimated frequencies. The [Swiss example](swiss.md) uses this method as an independent numerical check. [Vij and Krueger](https://www.sciencedirect.com/science/article/pii/S0191261516301138) discuss more flexible discrete mixing distributions. [A 2025 preprint on generalized discrete mixtures](https://arxiv.org/abs/2506.14094) explores relationships between latent classes and combinations of attribute preferences.
* A [2026 application of mixture density networks](https://www.sciencedirect.com/science/article/pii/S1366554526002796) models distributions of preferences with a learned representation. Whether data can distinguish preference heterogeneity from differences in choice consistency is a separate issue. See [identification of random coefficient utility models](https://onlinelibrary.wiley.com/doi/10.3982/QE1809).
* See [welfare calculations with anticipated and experienced attributes](https://eml.berkeley.edu/~train/papers/welfare.pdf) when beliefs or delivered service can differ from the stated offer.
