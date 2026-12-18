#include <chemistry/thermonet/prediction.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <string_view>

namespace {
using namespace chemistry::thermonet;
using calx::verification::Suite;
constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  s.require(name, caught);
}

void hess(Suite& s) {
  const ThermalModel m({{"A", {1}}, {"B", {1}}, {"C", {1}}}, 300, 250, 400);
  auto row = [&](const Vector& nu) { return m.reaction(nu, Property::enthalpy, 300); };
  const auto ab = row({-1, 1, 0}), bc = row({0, -1, 1}), ac = row({-1, 0, 1});
  const auto a = m.standard(0, Property::enthalpy, 300), b = m.standard(1, Property::enthalpy, 300);
  const std::vector<Observation> data{{{ab, 1}, 10}, {{bc, 1}, 20}, {{ac, 1}, 33}};
  const Fit fit(data);
  const auto p = fit.estimate(ab), q = fit.estimate(bc), r = fit.estimate(ac);
  s.require("rank with missing origin and thermal shape",
            fit.rank() == 2 && fit.unresolved().cols == 7 && fit.anchor_rank() == 0 && fit.degrees_of_freedom() == 1);
  s.check("Hess cycle residual distributed by precision", p.value - 11, 1e-13);
  s.check("consistent closed cycle", p.value + q.value - r.value, 1e-13);
  s.check("common third measurement propagates uncertainty", p.standard_error - std::sqrt(2. / 3), 1e-14);
  s.check("negative covariance in constrained triplet", covariance(p, q) + 1. / 3, 1e-14);
  s.check("sensitivity to direct observation", r.weights[2] - 2. / 3, 1e-14);
  s.check("global cycle discrepancy", fit.chi_square() - 3, 1e-13);
  const auto cycle = fit.closure(0);
  s.check("closure basis spans direct Hess discrepancy", std::abs(cycle.standardized) - std::sqrt(3.), 1e-13);
  s.check("closure contrast reconstruction", cycle.measured - cycle.expected - cycle.standardized, 1e-13);
  s.require("absolute species enthalpy is unresolved", !fit.identifiable(a) && !fit.identifiable(b));
  rejects<std::domain_error>(s, "reject implicit gauge", [&] { fit.estimate(a); });
  rejects<std::domain_error>(s, "reject unmeasured thermal extrapolation",
                             [&] { fit.estimate(m.reaction(Vector{-1, 1, 0}, Property::enthalpy, 315)); });
  const Fit anchored(data, std::array{Anchor{a, 100}, Anchor{a, 100}});
  s.require("redundant exact constraint",
            anchored.anchor_rank() == 1 && anchored.rank() == 2 && anchored.degrees_of_freedom() == 1);
  s.check("reference fixes absolute enthalpy", anchored.estimate(b).value - 111, 1e-12);
  s.check("exact reference has no statistical error", anchored.estimate(a).standard_error, 0);
  s.check("choice of origin preserves contrasts", anchored.estimate(ab).standard_error - p.standard_error, 1e-14);
  rejects<std::domain_error>(s, "reject contradictory anchor cycle",
                             [&] { Fit bad(data, std::array{Anchor{a, 100}, Anchor{ab, 10}, Anchor{b, 111}}); });
  rejects<std::domain_error>(s, "unrelated offset cannot hide inconsistent anchors",
                             [&] { Fit bad(data, std::array{Anchor{a, 1e18}, Anchor{b, 1}, Anchor{b, 2}}); });
  const auto exact = Fit(data, std::array{Anchor{ab, 8}, Anchor{ac, 31}});
  s.require("all observed combinations pinned", exact.rank() == 0 && exact.degrees_of_freedom() == 3);
  s.check("raw constraint misfits", exact.chi_square() - (4 + 9 + 4), 1e-10);
  double error = 0;
  for (std::size_t i = 0; i < exact.degrees_of_freedom(); ++i) {
    auto c = exact.closure(i);
    error = std::max(error, std::abs(c.measured - c.expected - c.standardized));
  }
  s.check("affine closure offsets", error, 1e-12);

  // Insert a rate-derived observation through ln K. Reversing the
  // last edge closes a Wegscheider cycle even for noisy input ratios.
  std::vector<Observation> kinetic;
  for (const auto& nu : {Vector{-1, 1, 0}, Vector{0, -1, 1}, Vector{1, 0, -1}}) {
    const auto x = m.reaction(nu, Property::log_equilibrium, 300);
    kinetic.push_back({{x, 0.1}, log_equilibrium_from_rates(2., 1., 0., 300)});
  }
  const Fit eq(kinetic);
  double product = 1;
  for (const auto& o : kinetic)
    product *= std::exp(eq.estimate(o.instrument.row).value);
  s.check("reconciled equilibrium constants close rate cycle", product - 1, 1e-14);
  s.check("rate cycle discrepancy quantifies incompatibility", eq.chi_square() - 300 * std::pow(std::log(2.), 2), 1e-11);
}

void sources(Suite& s) {
  // Identical calibrations set a floor. Treating them as independent
  // would shrink the shared term with the number of observations.
  const std::array<Observation, 2> data{{{{{1}, 1, {3}}, 9}, {{{1}, 1, {3}}, 11}}};
  const Fit fit(data);
  const auto x = fit.estimate(Vector{1});
  s.check("mean under common calibration", x.value - 10, 1e-13);
  s.check("calibration floor", x.standard_error - std::sqrt(9.5), 1e-13);
  s.check("source sign is retained", x.shared[0] - 3, 1e-13);
  s.check("common mode cancels from difference", fit.chi_square() - 2, 1e-13);
  const auto p = forecast(fit, std::array{Instrument{{1}, 1, {3}}, Instrument{{1}, 1, {0}}});
  s.check("next reading on same calibration", p.covariance(0, 0) - 1.5, 1e-13);
  s.check("independent reading sees calibration floor", p.covariance(1, 1) - 10.5, 1e-13);
  s.check("prediction errors share private mean", p.covariance(0, 1) - 0.5, 1e-13);
  const auto plan = design(fit, Vector{1}, std::array{Instrument{{1}, 1, {3}}});
  s.check("same-source design floor", plan.posterior_sd - std::sqrt(9 + 1. / 3), 1e-13);

  const Fit pinned(std::array{Observation{{{1}, 1, {2}}, 12}}, std::array{Anchor{{1}, 10}});
  const std::array<Observation, 2> test{{{{{1}, 1, {2}}, 12}, {{{1}, 1, {-2}}, 8}}};
  const auto joint = audit(pinned, test);
  s.require("constraint-only thermal state", pinned.rank() == 0 && pinned.unresolved().cols == 0);
  s.check("conditional common offset", joint.predicted.mean[0] - 11.6, 1e-13);
  s.check("opposite loading shares the offset", joint.predicted.mean[1] - 8.4, 1e-13);
  s.check("remaining predictive variance", joint.predicted.covariance(0, 0) - 1.8, 1e-13);
  s.check("signed predictive covariance", joint.predicted.covariance(0, 1) + 0.8, 1e-13);
  s.check("joint held-out score", joint.chi_square - 0.32 / 2.6, 1e-13);
  s.check("predictive density",
          joint.negative_log_likelihood - 0.5 * (joint.chi_square + std::log(2.6) + 2 * std::log(2 * std::numbers::pi)),
          1e-13);
  const auto precise = design(Fit(std::array{Observation{{{1}, 1}, 0}}), Vector{1}, std::array{Instrument{{1}, 1e-12}});
  s.check("precise design preserves tiny residual uncertainty", precise.posterior_sd - 1e-12, 1e-25);
}

void randomized(Suite& s) {
  std::mt19937 generator(14821);
  std::uniform_real_distribution<double> draw(-1., 1.);
  double mean_error = 0, sd_error = 0, profile = 0, gradient = 0, units = 0, closure_norm = 0, height = 0;
  for (int trial = 0; trial < 48; trial++) {
    std::vector<Observation> all;
    for (unsigned i = 0; i < 11; i++) {
      const double a = draw(generator), b = draw(generator);
      all.push_back({{{a, b, -a - b}, 0.2 + 0.7 * std::abs(draw(generator)), {draw(generator), draw(generator)}},
                     5 * draw(generator)});
    }
    const auto train = std::span(all).first(8), test = std::span(all).last(3);
    const Fit partial(train), complete(all);
    const Vector row{1, -1, 0};
    auto x = partial.estimate(row), y = complete.estimate(row);
    std::vector<Instrument> instruments;
    for (const auto& d : test)
      instruments.push_back(d.instrument);
    auto plan = design(partial, row, instruments);
    auto score = audit(partial, test);
    double updated = x.value;
    for (int i = 0; i < 3; i++)
      updated += plan.update[i] * score.residual[i];
    mean_error = std::max(mean_error, std::abs(updated - y.value));
    sd_error = std::max(sd_error, std::abs(plan.posterior_sd - y.standard_error));
    profile = std::max(profile, std::abs(partial.chi_square() + score.chi_square - complete.chi_square()));
    // Independent check of raw gradients by a finite change of one datum.
    auto changed = all;
    auto i = trial % 11;
    changed[i].value += 0.25;
    gradient = std::max(gradient, std::abs(4 * (Fit(changed).estimate(row).value - y.value) - y.weights[i]));
    for (std::size_t j = 0; j < all.size(); ++j) {
      const double scale = j % 2 ? 1e-4 : 1e6;
      auto& obs = all[j];
      for (auto& c : obs.instrument.row)
        c *= scale;
      obs.instrument.sigma *= scale;
      for (auto& c : obs.instrument.shared)
        c *= scale;
      obs.value *= scale;
    }
    std::reverse(all.begin(), all.end());
    const Fit reordered(all);
    auto converted = reordered.estimate(row);
    units = std::max({units, std::abs(converted.value - y.value), std::abs(converted.standard_error - y.standard_error)});
    double squared = 0;
    for (std::size_t j = 0; j < reordered.degrees_of_freedom(); ++j) {
      auto c = reordered.closure(j);
      squared += c.standardized * c.standardized;
      double variance = 0;
      Vector u(2);
      for (std::size_t k = 0; k < all.size(); ++k) {
        variance += std::pow(c.weights[k] * all[k].instrument.sigma, 2);
        for (int l = 0; l < 2; ++l)
          u[l] += c.weights[k] * all[k].instrument.shared[l];
      }
      closure_norm = std::max(closure_norm, std::abs(variance + u[0] * u[0] + u[1] * u[1] - 1));
    }
    height = std::max(height, std::abs(reordered.chi_square() - squared));
  }
  s.check("joint design mean versus 48 refits", mean_error, 1e-11);
  s.check("joint design SD versus 48 refits", sd_error, 1e-12);
  s.check("train and conditional discrepancies telescope", profile, 3e-10);
  s.check("raw measurement derivatives", gradient, 4e-12);
  s.check("mixed unit and row-order invariance", units, 2e-11);
  s.check("each closure is normalized in raw correlated units", closure_norm, 5e-13);
  s.check("sum of closure squares", height, 1e-10);
}

void misuse(Suite& s) {
  const std::vector<Observation> data{{{{1, 0}, 1, {1}}, 0}};
  const Fit fit(data);
  rejects(s, "empty network", [] { Fit bad(std::vector<Observation>{}); });
  rejects(s, "positive noise for noisy evidence", [] { Fit bad(std::array{Observation{{{1}, 0}, 1}}); });
  rejects(s, "nonfinite shared source", [] { Fit bad(std::array{Observation{{{1}, 1, {nan_value}}, 1}}); });
  rejects(s, "nonfinite evidence", [] { Fit bad(std::array{Observation{{{1}, 1}, nan_value}}); });
  rejects(s, "matching row sizes", [&] {
    auto v = data;
    v.push_back({{{1}, 1}, 1});
    Fit bad(v);
  });
  rejects(s, "matching shared sources", [&] {
    auto v = data;
    v.push_back({{{1, 1}, 1, {1, 2}}, 1});
    Fit bad(v);
  });
  rejects(s, "invalid tolerance", [&] { Fit bad(data, {}, Options{0}); });
  rejects<std::length_error>(s, "workspace guard", [&] { Fit bad(data, {}, Options{1e-10, 5}); });
  rejects(s, "invalid anchor", [&] { Fit bad(data, std::array{Anchor{{0, 0}, 0}}); });
  rejects(s, "invalid target row", [&] { fit.estimate(Vector{1}); });
  rejects(s, "invalid target source", [&] { fit.estimate(Vector{1, 0}, Vector{1, 2}); });
  rejects<std::out_of_range>(s, "no closure for saturated data", [&] { fit.closure(0); });
  rejects<std::domain_error>(s, "unidentifiable held-out property",
                             [&] { forecast(fit, std::array{Instrument{{1, 1}, 1}}); });
  rejects(s, "empty validation batch", [&] { audit(fit, {}); });
  rejects(s, "nonfinite validation response", [&] { audit(fit, std::array{Observation{{{1, 0}, 1}, nan_value}}); });
  rejects(s, "invalid proposed precision", [&] { design(fit, Vector{1, 0}, std::array{Instrument{{1, 0}, 0}}); });
}
} // namespace

int main() {
  Suite s;
  hess(s);
  sources(s);
  randomized(s);
  misuse(s);
  return s.done();
}
