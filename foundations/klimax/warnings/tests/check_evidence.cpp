#include <klimax/warnings/evidence.hpp>
#include <calx/verification/check.hpp>
#include <random>

namespace {
using namespace klimax::warnings;
using calx::verification::Suite;

void likelihood(Suite& s) {
  const Prior a{{0, 0}, {2, 2}, 2, 1, 1};
  const Prior b{{1, 1}, {1, 3}, 1, .1L, .88L};
  Predictor p(a), q(b);
  Monitor mixture(.1L, .05L, {a, b}, {-.5L, .5L});
  Monitor share(.1L, .05L, {a, b}, {}, 1);
  Real u = 0, v = 0, peak = 0;
  Interval joint;
  Real max_density = 0, max_steps = 0, max_sum = 0, max_share = 0;
  for (int i = 0; i < 50; ++i) {
    Row x{1, std::sin(i * .3L)};
    const Real y = 1.3 * x[1] + std::cos(.63L * i);
    const Real pd = p.forecast(x).log_density(y), qd = q.forecast(x).log_density(y);
    u += pd;
    v += qd;
    auto r = mixture.observe(x, y);
    max_share =
        std::max(max_share, std::abs(std::exp(share.observe(x, y).predictive) - (std::exp(pd) + std::exp(qd)) / 2));
    max_density = std::max(max_density, std::abs(r.cumulative - std::log((std::exp(u) + std::exp(v)) / 2)));
    auto w = mixture.log_weights();
    max_sum = std::max(max_sum, std::abs(std::exp(w[0]) + std::exp(w[1]) - 1));
    peak = std::max(peak, r.log_e);
    max_steps = std::max(max_steps, std::abs(r.anytime_p() - std::exp(-peak)));
    joint = joint.intersect(r.current);
    s.require("nested sequence", joint.low == r.sequence.low && joint.high == r.sequence.high);
    s.require("larger null denominator", r.unrestricted_log_e <= r.log_e + 1e-15L);
    p.append(x, y);
    q.append(x, y);
  }
  s.check("joint mixture of two full predictive records", max_density, 1e-11);
  s.check("unit share resets weights", max_share, 1e-13);
  s.check("normalized experts", max_sum, 1e-13);
  s.check("running evidence peak", max_steps, 1e-13);
  const auto original = mixture.log_weights();
  bool rejected = false;
  try {
    mixture.observe(Row{1, 2}, NAN);
  } catch (const std::invalid_argument&) {
    rejected = true;
  }
  s.require("invalid observation leaves state intact",
            rejected && original == mixture.log_weights() && mixture.evidence().null().count() == 50);
  rejected = false;
  try {
    Monitor x(1, .05L, {a, b}, {}, 1.1L);
  } catch (const std::invalid_argument&) {
    rejected = true;
  }
  s.require("invalid share", rejected);
}

void conditional(Suite& s) {
  // Alternative uses the correct known variance and a fixed slope.
  // Test a slope band including the null AR coefficient. The ratio
  // against its actual conditional law dominates the profiled process.
  std::mt19937_64 rng(210);
  std::normal_distribution<double> draw;
  const Real norm = -.5L * std::log(2 * std::numbers::pi_v<Real>);
  Real worst = 0;
  size_t bad = 0, power = 0;
  for (int i = 0; i < 400; ++i) {
    const bool changed = (i >= 200);
    Real y = 0, truth = 0, trial = 0;
    Evidence e(1, .1L, .05L, {-.2L, .2L});
    bool alarm = false;
    for (size_t j = 0; j < 60; ++j) {
      const Real lag = y;
      y = (changed ? .9L : .2L) * lag + draw(rng);
      const Real lq = norm - .5L * std::pow(y - .9L * lag, 2);
      truth += norm - .5L * std::pow(y - .2L * lag, 2);
      trial += lq;
      auto r = e.record(Row{lag}, y, lq);
      if (r.log_e >= e.threshold()) alarm = true;
      worst = std::max(worst, r.log_e - (trial - truth));
      if (!r.current.empty() && r.current.contains(.2L) && r.log_e > e.threshold() + 1e-10L)
        throw std::logic_error("candidate slope retained above threshold");
    }
    if (changed)
      power += alarm;
    else
      bad += alarm;
  }
  s.check("pointwise domination on 24000 prefixes", worst, 1e-11);
  s.require("null simulation smoke check", bad < 22);
  s.require("alternative simulation smoke check", power > 180);
}
} // namespace
int main() {
  Suite s;
  likelihood(s);
  conditional(s);
  return s.done();
}
