#include "common.hpp"
#include <astronomy/stochastic_gw/limits.hpp>

namespace {
void gain(Suite& s) {
  const Group fixed{{-2., 4.}, 0.};
  s.check("known calibration", log_ratio(fixed, .5) + 1.5, 1.e-14);
  const auto rule = calx::quadrature::gauss_legendre(320);
  for (const auto& group : std::array<Group, 4>{{{{-40., 1.}, .8}, {{-.31, 1.}, .081}, {{2., 3.}, .5}, {{0., .6}, 1.2}}}) {
    // Explicit integral over positive gains, divided by the positive
    // prior mass. Its finite upper endpoint is twelve SD above unity.
    const auto sd = group.gain_sd;
    const auto density = [&](double x) { return std::exp(-.5 * std::pow((x - 1.) / sd, 2)); };
    const auto norm = rule.on(0., 1 + 12 * sd, density);
    for (double a : {0., .2, .8, 2., 5.}) {
      const auto reference = rule.on(0., 1 + 12 * sd, [&](double x) {
        const double z = x * a;
        return density(x) * std::exp(z * group.statistic.score - .5 * z * z * group.statistic.information);
      });
      s.check("integrate truncated gain", log_ratio(group, a) - std::log(reference / norm), 1.e-10);
    }
  }
  s.check("well-known gain", log_ratio({fixed.statistic, 1.e-12}, .5) - log_ratio(fixed, .5), 1.e-13);
}
void bounds(Suite& s) {
  const std::array narrow{Hypothesis{{Group{{0., 1.}}}}};
  const Range support{1.e-8, 10., Prior::uniform};
  const auto r = credible(narrow, support);
  const auto zero = credible(narrow, Range{0., 1.e5, Prior::uniform});
  s.check("half-normal 95 percent with zero endpoint", zero.upper - 1.959963984540054, 1.e-11);
  s.check("flat prior touching zero", zero.log_bayes_factor - std::log(std::sqrt(std::numbers::pi / 2) / 1.e5), 1.e-11);
  const auto integral = [](double x) { return std::sqrt(std::numbers::pi / 2) * std::erf(x / std::sqrt(2.)); };
  const auto mass = integral(support.upper) - integral(support.lower);
  s.check("finite-support evidence", r.log_bayes_factor - std::log(mass / (support.upper - support.lower)), 1.e-11);
  s.check("half Gaussian quantile", (integral(r.upper) - integral(support.lower)) / mass - .95, 1.e-11);
  s.check("conditional model mass", r.model_probability[0] - 1., 1.e-11);
  const std::array broad{Hypothesis{{Group{{0., 1.e-16}}}}};
  const auto log = credible(broad, Range{.01, 10., Prior::log_uniform}, .5);
  s.check("uninformative likelihood log prior median", log.upper - std::sqrt(.1), 1.e-12);
  s.check("log prior normalization", log.log_bayes_factor, 1.e-12);
  const auto uniform = credible(broad, Range{.01, 10., Prior::uniform}, .5);
  s.check("uniform prior median", uniform.upper - 5.005, 1.e-12);
  s.check("uniform prior normalization", uniform.log_bayes_factor, 1.e-12);
  const auto strict = credible(narrow, support, .95, Accuracy{1.e-11, 1024});
  s.check("panel refinement", strict.upper - r.upper, 1.e-10);
  s.check("evidence refinement", strict.log_bayes_factor - r.log_bayes_factor, 1.e-11);
  s.require("insufficient panels", refused([&] { credible(narrow, support, .95, Accuracy{1.e-12, 16}); }));
}
void mixtures(Suite& s) {
  const Range r{1.e-3, 10., Prior::log_uniform};
  const Group a{{.4, 1.}}, b{{.7, 2.}}, ab{{1.1, 3.}};
  const auto f = credible(std::array{Hypothesis{{a, b}}}, r);
  const auto pooled = credible(std::array{Hypothesis{{ab}}}, r);
  s.check("fixed gain additivity", f.upper - pooled.upper, 1.e-12);
  const auto common = credible(std::array{Hypothesis{{Group{ab.statistic, .5}}}}, r);
  const auto separate = credible(std::array{Hypothesis{{Group{a.statistic, .5}, Group{b.statistic, .5}}}}, r);
  s.require("shared gain changes posterior", std::abs(common.upper - separate.upper) > .01);
  const auto h = credible(std::array{Hypothesis{{b}}}, r);
  const auto mix = credible(std::array{Hypothesis{{ab}, 2.}, Hypothesis{{b}, 3.}}, r);
  const auto z0 = 2. * std::exp(pooled.log_bayes_factor), z1 = 3. * std::exp(h.log_bayes_factor);
  s.check("weighted evidence", mix.log_bayes_factor - std::log((z0 + z1) / 5), 1.e-12);
  s.check("posterior shape probability", mix.model_probability[0] - z0 / (z0 + z1), 1.e-12);
  s.check("posterior shape normalization", mix.model_probability[0] + mix.model_probability[1] - 1., 1.e-12);
  s.require("mixture quantile bracket",
            mix.upper > std::min(pooled.upper, h.upper) && mix.upper < std::max(pooled.upper, h.upper));
  // Rescale the amplitude axis by 10^-9. The normalized prior changes
  // density but the Bayes factor must be invariant.
  const auto tiny =
      credible(std::array{Hypothesis{{Group{{1.1e9, 3.e18}, .5}}}}, Range{1.e-12, 1.e-8, Prior::log_uniform});
  s.check("amplitude units", tiny.upper * 1.e9 - common.upper, 1.e-11);
  s.check("dimensionless evidence", tiny.log_bayes_factor - common.log_bayes_factor, 1.e-12);
}
void invalid(Suite& s) {
  const Range r{.1, 1., Prior::uniform};
  const std::array shapes{Hypothesis{{Group{{0., 1.}}}}};
  s.require("improper log prior", refused([&] { credible(shapes, Range{0., 10., Prior::log_uniform}); }));
  s.require("empty shape mixture", refused([&] { credible({}, r); }));
  s.require("missing group", refused([&] { credible(std::array{Hypothesis{}}, r); }));
  s.require("impossible prior mass", refused([&] { credible(std::array{Hypothesis{{Group{{1., 2.}}}, -1.}}, r); }));
  s.require("invalid quantile", refused([&] { credible(shapes, r, 1.); }));
  s.require("negative gain error", refused([] { log_ratio({{1., 1.}, -.1}, 1.); }));
  s.require("nonpositive information", refused([] { log_ratio({{1., 0.}}, 1.); }));
  s.require("negative physical amplitude", refused([] { log_ratio({{0., 1.}}, -1.); }));
}
} // namespace
int main() {
  Suite s;
  gain(s);
  bounds(s);
  mixtures(s);
  invalid(s);
  return s.done();
}
