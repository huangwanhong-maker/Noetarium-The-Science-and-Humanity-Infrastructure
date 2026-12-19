# Optical reverberation

Link `astronomy::reverberation` to infer delays from irregularly sampled, noisy light curves. A stationary, latent Ornstein–Uhlenbeck process drives any number of outputs. Each output has its own unknown offset and a sum of causal rectangular responses. A zero width gives an instantaneous sample at the specified delay.

```cpp
#include <astronomy/reverberation/delays.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace astronomy::reverberation;
  Driver d{40., 1.5, {{Box{}}, {Box{5., 2., .7}}}};
  std::array data{Reading{{1., 0, .2}, 10.}, Reading{{4., 0, .2}, 12.},
                  Reading{{6., 1, .3}, 5.}, Reading{{9., 1, .3}, 6.}};
  Conditional fit(d, data);
  auto line = fit.predict(std::array{Epoch{10., 1, 0.}});
  std::cout << line.mean[0] << " +/- " << std::sqrt(line.covariance(0, 0)) << '\n';
  auto other = d;
  other.bands[1][0].lag = 8.;
  auto p = infer(std::array{Candidate{d}, Candidate{other}}, data);
  std::cout << "P(5 days) = " << p.probability[0] << '\n';
}
```

The first two `Driver` fields are the damping time and stationary standard deviation. Each `Box` gives a central lag, **full** width and integrated signed amplitude. Use one time unit throughout. Amplitudes convert the driver units into the flux units of each band. Use an unfiltered driver band or an external anchor to set a delay origin. Adding the same lag to all kernels leaves the covariance unchanged.

## From the driver to an observation

[Response integrals](include/astronomy/reverberation/response.hpp) average
\(s^2\exp(-|\Delta-u+v|/\tau)\) over each pair of response boxes. Here \(\Delta=t_i-t_j\), \(u\) is a delay in the first band and \(v\) in the second. The implementation separates overlapping and disjoint intervals and uses `expm1` for short integrations. This avoids differencing second primitives across a very narrow window.

An `Epoch` gives time, zero-based band and independent error standard deviation. A nonzero group and a signed loading add a common unit Gaussian variable multiplied by that loading. Use one group per common calibration error, even when the group spans bands or training and test data. Errors with different group labels are independent. All readings, including withheld measurements scored by `assess`, need positive independent error. For a latent prediction set the noise and group to zero. Replicate observations at the same time still have distinct independent errors.

## Conditioning and lag probabilities

[Conditioning](include/astronomy/reverberation/condition.hpp) integrates one flat additive level per band. Let \(K\) be the training covariance, \(X\) the band indicators, \(G=X^T K^{-1} X\) and \(\hat b=G^{-1}X^TK^{-1}y\). The log density used for a common design is

\[
-\tfrac12[(n-k)\log(2\pi)+\log|K|+\log|G|+
 (y-X\hat b)^TK^{-1}(y-X\hat b)] .
\]

Every band must occur among the training samples. Compare models only for the same data, band definitions, units and baseline measure. A flat prior has arbitrary normalization. Absolute model evidence across different designs would require a proper prior. The code uses triangular solves after centering on a measured flux in each band. The forecast covariance includes \(D G^{-1} D^T\), with \(D=X_* - K_{*t}K^{-1}X\), in addition to the conditional process and measurement uncertainty.

[Grid inference](include/astronomy/reverberation/delays.hpp) takes a finite list of models with positive prior masses. Include cell widths when approximating a continuous integral. Sum weights for the same lag when varying nuisance parameters. `assess` returns the training distribution, predictive moments, joint predictive log density and the distribution after seeing the withheld fluxes. The log score uses the full Gaussian mixture. Replacing it with a Gaussian having the same mean and covariance can hide distinct delay solutions.

A dense factorization costs cubic time per candidate. Training and target blocks each allow 1–4096 rows. `assess` stores a target covariance per candidate. Use smaller blocks if memory is limited and retain the conditioning history for a sequential score. Singular covariances fail explicitly. Correlations, intrinsic variability, transfer shape and allowed delay range all affect the results. A multimodal posterior mean may correspond to a low-probability lag.

The [NGC 5548 study](ngc5548.md) compares 13 observing seasons with an independent calculation based on within-band differences. For the physical model see [Zu, Kochanek and Peterson](https://arxiv.org/abs/1008.0641). [LITMUS](https://www.cambridge.org/core/journals/publications-of-the-astronomical-society-of-australia/article/litmus-bayesian-lag-recovery-in-reverberation-mapping-with-fast-differentiable-models/0D4D06F250886462B695C492D14ED3BB) discusses efficient differentiable inference and the challenge of multiple lag modes.
