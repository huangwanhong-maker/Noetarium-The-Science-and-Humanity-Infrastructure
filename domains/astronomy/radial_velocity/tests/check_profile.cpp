#include "fixture.hpp"

int main() {
  Suite s;
  auto model = joint();
  auto a = model.channels[0], b = model.channels[2];
  // mpmath kernel derivatives and an augmented covariance solve in reference.py.
  s.check("signed derivative covariance", covariance(model.activity, b, a, -2.9) + .035901687823877704, 1e-13);
  s.check("time reversal and channel exchange",
          covariance(model.activity, b, a, -2.9) - covariance(model.activity, a, b, 2.9), 1e-14);
  s.require("cross-channel covariance is not even",
            std::abs(covariance(model.activity, b, a, 2.9) - covariance(model.activity, b, a, -2.9)) > .01);
  s.check("activity variance", covariance(model.activity, a, a, 0) - 2.2425389425969104, 1e-13);
  s.check("decorrelated tail", covariance(model.activity, b, a, 1e4), 0);
  s.check("independent channel", covariance(model.activity, {}, a, 0), 0);
  Series observations(data(), model);
  auto fit = observations.fit(shapes);
  s.check("correlated chi square", fit.chi2 - 22.199779561999875, 1e-10);
  s.check("absolute log likelihood", fit.log_likelihood + 21.506458147962135, 1e-10);
  s.require("conditional degrees of freedom", fit.dof == 5);
  std::array beta{1.553152780900596, 7.490643296776411,  2.888136599702342,
                  -.875623857338022, -6.660758559231682, 3.5718998207961};
  std::array var{1.014445912913282, .850911072504584, .061558220375973,
                 .041594068536028,  .982922184850957, 1.484595386497365};
  for (Index i = 0; i < beta.size(); ++i) {
    s.check("augmented solve coefficient", fit.coefficients[i] - beta[i], 1e-11);
    s.check("conditional parameter variance", fit.covariance(i, i) - var[i], 1e-11);
  }
  auto prediction = observations.predict(shapes, future);
  std::array means{11.857958908582873, 3.044223323504633, -7.804158758875928};
  for (Index i = 0; i < means.size(); ++i)
    s.check("kriging prediction", prediction.mean[i] - means[i], 1e-11);
  s.check("velocity prediction variance", prediction.covariance(0, 0) - 3.016246546982401, 1e-11);
  s.check("velocity and indicator covariance", prediction.covariance(0, 1) + .058890449560288, 1e-11);
  s.check("velocity cross covariance", prediction.covariance(0, 2) + 1.63111649224873, 1e-11);
  s.check("indicator variance", prediction.covariance(1, 1) - .178249144053557, 1e-11);
  s.check("joint predictive chi square", prediction.chi2 - 39.48004441575814, 1e-10);
  s.check("joint predictive log score", prediction.log_score + 22.397119110718503, 1e-10);
  auto targets = future;
  targets[0].value += 100;
  auto changed = observations.predict(shapes, targets);
  s.require("predictions do not see test labels",
            changed.mean == prediction.mean && changed.log_score < prediction.log_score);
  auto reordered = data();
  std::reverse(reordered.begin(), reordered.end());
  auto reverse = Series(reordered, model);
  s.check("data order independent", reverse.fit(shapes).log_likelihood - fit.log_likelihood, 1e-10);
  s.check("reordered prediction", reverse.predict(shapes, future).log_score - prediction.log_score, 1e-10);
  auto shifted = data();
  for (auto& d : shifted)
    d.value += (d.channel + 1) * 30;
  auto translation = Series(shifted, model).fit(shapes);
  s.check("offset-invariant amplitude", translation.orbits[0].amplitude - fit.orbits[0].amplitude, 1e-10);
  s.check("channel intercept translation", translation.coefficients[2] - beta[2] - 90, 1e-10);
  Series white({{0, 10, 2}, {4, 20, 1}, {7, 30, 2}});
  auto constant = white.fit();
  s.check("weighted mean", constant.coefficients[0] - 20, 1e-12);
  s.check("weighted mean variance", constant.covariance(0, 0) - 2. / 3, 1e-13);
  s.check("offset-only chi square", constant.chi2 - 50, 1e-11);
  auto new_value = white.predict({}, std::array{Datum{5, 20, 3}});
  s.check("include linear fit uncertainty", new_value.covariance(0, 0) - 9 - 2. / 3, 1e-12);
  rejects(s, "missing channel", [] { Series({{0, 1, .1, 0}, {1, 1, .1, 0}, {2, 2, .1, 0}}, Model{0, {{}, {}}}); });
  rejects(s, "indicator only", [] { Series(data(), Model{0, {{false}}}); });
  rejects(s, "channel index range", [] { Series{data()}; });
  rejects(s, "negative jitter", [] { covariance({}, {true, -1}, {}, 0); });
  rejects(s, "zero lifetime", [] { covariance({1, 0, 1}, {}, {}, 0); });
  rejects(s, "invalid datum", [] { Series({{0, 1, nan_value}, {1, 1, 1}}); });
  rejects(s, "too many parameters", [&] { white.fit(shapes); });
  rejects(s, "invalid test channel", [&] { white.predict({}, future); });
  rejects(s, "empty target set", [&] { white.predict({}, {}); });
  rejects<std::domain_error>(s, "identical orbital columns", [&] { observations.fit(std::array{signal, signal}); });
  return s.done();
}
