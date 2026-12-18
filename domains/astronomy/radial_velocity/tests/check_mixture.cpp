#include "fixture.hpp"
#include <astronomy/radial_velocity/mixture.hpp>

int main() {
  Suite s;
  auto model = joint();
  Series series(data(), model);
  NormalPrior prior{{1, 2, 3, 0, 0, 0}, {5, 3, 4, .5, 2, 2}};
  NormalPrior smaller{{1, 2, 3, 0}, {5, 3, 4, .5}};
  Hypothesis null{{}, smaller, std::log(.75)}, planet{{signal}, prior, std::log(.25)};
  // scipy.stats density after prior integration directly in data space.
  auto post = series.marginal(shapes, prior, future);
  s.check("log evidence", post.log_evidence + 38.073875095346004, 1e-10);
  auto base = series.marginal({}, smaller);
  s.check("null log evidence", base.log_evidence + 53.98287086903397, 1e-10);
  s.require("empty forecast when no targets requested", !base.forecast);
  std::array means{1.410952648286999, 6.607818316453515,  2.991016130239576,
                   -.683107122700461, -5.051867842999006, 2.355425722931709};
  std::array vars{.930597585141481, .749342409161361, .059000787759771,
                  .03464473924961,  .77076828536843,  1.068019895654143};
  for (Index i = 0; i < means.size(); ++i) {
    s.check("proper posterior mean", post.mean[i] - means[i], 1e-10);
    s.check("proper posterior variance", post.covariance(i, i) - vars[i], 1e-10);
  }
  auto y = post.forecast.value();
  s.check("proper forecast velocity", y.mean[0] - 9.591920775484997, 1e-10);
  s.check("proper forecast indicator", y.mean[1] - 3.079509685216663, 1e-10);
  s.check("proper forecast variance", y.covariance(2, 2) - 2.174173871353091, 1e-10);
  s.check("proper forecast covariance", y.covariance(0, 2) + 1.342668521053058, 1e-10);
  s.check("proper forecast joint density", y.log_score + 16.62306661891192, 1e-10);
  auto mixture = average(series, std::array{null, planet}, future);
  s.check("mixture evidence", mixture.log_evidence + 39.46016908669554, 1e-10);
  s.check("null probability", mixture.probabilities[0] - 3.697702926458453e-7, 1e-14);
  s.check("normalized probabilities", mixture.probabilities[0] + mixture.probabilities[1] - 1, 1e-12);
  s.check("mixture mean", mixture.forecast->mean[0] - 9.59191887645878, 1e-10);
  s.check("between-model variance", mixture.forecast->covariance(0, 0) - 2.682915599171677, 1e-10);
  s.check("between-model covariance", mixture.forecast->covariance(0, 2) + 1.342677469533264, 1e-10);
  s.check("mixture joint log density", mixture.forecast->log_score + 16.619469565438003, 1e-10);
  null.log_weight += 1000;
  planet.log_weight += 1000;
  auto reverse = average(series, std::array{planet, null}, future);
  s.check("prior rescaling and order", mixture.log_evidence - reverse.log_evidence, 1e-10);
  s.check("order-independent forecast", mixture.forecast->log_score - reverse.forecast->log_score, 1e-10);

  // Joint density factors exactly into training evidence and prediction.
  auto all = data();
  all.insert(all.end(), future.begin(), future.end());
  auto joined = Series(all, model).marginal(shapes, prior);
  s.check("Bayesian chain rule", post.log_evidence + y.log_score - joined.log_evidence, 1e-10);
  auto joined_mixture = average(Series(all, model), std::array{planet, null});
  s.check("mixture chain rule", mixture.log_evidence + mixture.forecast->log_score - joined_mixture.log_evidence, 1e-10);

  // Splitting a given signal variance over duplicate columns leaves the
  // induced Gaussian prior on observations invariant.
  double split = std::sqrt(2.);
  NormalPrior duplicate{{1, 2, 3, 0, 0, 0, 0, 0}, {5, 3, 4, .5, split, split, split, split}};
  auto alias = series.marginal(std::array{signal, signal}, duplicate);
  s.check("proper integration over exact aliases", post.log_evidence - alias.log_evidence, 1e-10);
  auto circle = signal;
  circle.eccentricity = 0;
  auto ref = series.marginal(std::array{circle}, prior);
  circle.mean += 1.7;
  s.check("isotropic prior independent of circular phase",
          ref.log_evidence - series.marginal(std::array{circle}, prior).log_evidence, 1e-10);
  rejects(s, "invalid prior dimension", [&] { series.marginal(shapes, smaller); });
  rejects(s, "zero prior variance", [&] {
    auto p = prior;
    p.sd[2] = 0;
    series.marginal(shapes, p);
  });
  rejects(s, "nonfinite prior mean", [&] {
    auto p = prior;
    p.mean[3] = nan_value;
    series.marginal(shapes, p);
  });
  rejects(s, "empty hypothesis set", [&] { average(series, {}); });
  rejects(s, "invalid prior log mass", [&] {
    auto h = planet;
    h.log_weight = nan_value;
    average(series, std::array{h});
  });
  // Even with huge shared negative log evidence, identical hypotheses
  // must retain their prior odds after normalization.
  Series extreme({{1, 1.e14, 1}, {2, -1.e14, 1}});
  Hypothesis u{{}, {{0}, {1}}, 0}, v = u;
  v.log_weight = std::log(3.);
  auto big = average(extreme, std::array{u, v});
  s.check("prior odds survive large common residual", big.probabilities[1] - .75, 1e-12);
  return s.done();
}
