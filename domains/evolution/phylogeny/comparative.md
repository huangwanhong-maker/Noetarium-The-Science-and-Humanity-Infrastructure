# Continuous traits on a rooted tree

Use `<evolution/phylogeny/comparative.hpp>` and link
`evolution::phylogeny`. Start with a fixed rooted tree. Give each
nonroot branch a finite nonnegative duration in the same time units.
An observation is a value and a **variance** in squared trait units.

```cpp
using namespace evolution::phylogeny;
using namespace evolution::phylogeny::comparative;
Tree tree;
tree.rooted = true;
int r = tree.add(-1);
int a = tree.add(r, 1., "leaf A");
int b = tree.add(r, 2., "leaf B");
Observations size(tree.size());
size[a] = Normal{1.1, .04};
Diffusion model{.2, .5, 1.};
Posterior fit(tree, size, model, model.stationary());
auto root = fit.at(r);
auto prediction = fit.at(b);
auto halfway = fit.along(b, 1.);
```

These could be log centroid sizes in related plant groups. The second
leaf has no measurement. The prediction describes its latent size
distribution. For a future noisy observation add the new measurement
variance to `prediction.variance`. The example's root posterior mean is
about 1.05054. See also [planar landmark size and form](../../developmental-biology/growth/).

## Choosing the probability model

Let $r>0$ be diffusion variance per time, $k\ge0$ attraction and $\theta$
the optimum. On a branch of duration $t$, the child is conditionally
normal with mean $a x+(1-a)\theta$, where $a=\exp(-kt)$, and variance
$r(1-a^2)/(2k)$. For $k=0$ the Brownian limit has mean $x$ and variance $rt$.
`expm1` retains precision near that limit. A root may have a fixed value
(variance zero) or a proper normal prior. A stationary prior exists only
for positive attraction.

- `Posterior` integrates internal values by a postorder pass. Each subtree
  likelihood is a scalar Gaussian residual, constant or point constraint.
  Orthogonal rotations combine measurement and descendant residuals.
  Each residual retains its own center, preserving small differences between
  measurements far from the prior mean. When a positive marginal variance
  would round to zero in the result, the solver reports a range error.
  A preorder pass recovers all marginal means, variances and parent
  covariances. Both passes take linear time and storage. No recursion
  depth depends on the shape of the tree.
- `log_likelihood()` includes normalization constants for the observed
  values and integrates a random root. Missing entries contribute likelihood
  one. Observations can occur at internal nodes. Repeated exact measurements
  of the same deterministic value give singular data and are rejected.
- `draw(normals)` consumes one independent standard normal per node and
  preserves the joint conditional covariance. Drawing each marginal
  independently would lose correlations. `along(i,t)` integrates a Gaussian
  bridge over both uncertain endpoints of the branch to node `i` at time
  `t` after the parent. It returns a marginal, so independent calls do
  not sample an entire continuous trajectory.

## Independent contrasts and regression

`contrasts(tree, trait)` takes a `Trait` indexed by node with observed tip
values or empty slots. Under Brownian motion with an unknown root mean and
no measurement error, two subtree estimates $(x_i,v_i)$ yield the
standardized contrast $(x_1-x_2)/\sqrt{v_1+v_2}$ and a precision-weighted
parent estimate. Durations add to the variance factors. Multifurcations
are merged sequentially. The signs and individual contrasts depend on
child order, while their sum of squares is invariant.

For $n$ measured tips divide the sum of squared contrasts by $n$ for the
maximum-likelihood diffusion rate, or by $n-1$ for the restricted estimate.
`root_variance_factor` times the rate is the variance of the estimated
root mean. `brownian_regression` aligns the measured tip sets, regresses
contrasts through zero, then recovers the intercept using the two root
estimates. Its residual rate uses $n-2$ degrees of freedom. Uncertainty
assumes a fixed tree and Brownian residuals with the predictor treated
as fixed. An apparent association does not establish causal direction.

## Independent checks and recent work

[The checks](tests/check_comparative.cpp) form a dense covariance from
shared ancestry, condition it with Cholesky solves and compare every
entry of the posterior covariance induced by the draw routine. They also
insert an extra latent node to check bridge formulas, compare generalized
least squares on a multifurcation, and traverse a 15,000-edge path.

[Ho and Ané](https://pubmed.ncbi.nlm.nih.gov/24500037/) give linear-time
algorithms for trait likelihoods. [An analysis of correlated trait evolution](https://pubmed.ncbi.nlm.nih.gov/25280935/)
connects ancestral estimates and independent contrasts.
[Continuous stochastic character mapping](https://doi.org/10.1093/sysbio/syag031)
extends inquiry to full histories. [Comparative methods under reticulate
evolution](https://doi.org/10.1093/sysbio/syag064) examines the consequences
of a history that cannot be represented by a single tree. Jointly inferring
a network, time calibration, correlated multivariate diffusions and
estimating the OU optimum and attraction from data remain separate tasks.
