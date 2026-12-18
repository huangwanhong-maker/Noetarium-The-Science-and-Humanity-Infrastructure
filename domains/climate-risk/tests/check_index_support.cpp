#include <climate_risk/index_support.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <random>
namespace {
using namespace climate_risk::index_support;
using calx::verification::Suite;
template <class F> bool invalid(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
void triggers(Suite& s) {
  s.check("drought", ramp(.75, 1., .5) - .5, 1e-14);
  s.check("outside drought", ramp(2, 1., .5), 0);
  s.check("full heat", ramp(46, 35, 45) - 1, 0);
  s.check("tied readings", percentile(Vector{1, 3, 3, 3, 5, 7}, 3) - 2.5 / 6, 1e-14);
  s.require("missing record", invalid([] { percentile(Vector{1, NAN}, 2); }));
  s.require("empty record", invalid([] { percentile(Vector{}, 2); }));
  s.require("coincident thresholds", invalid([] { ramp(2, 1, 1); }));
  auto q = tail_weights(Vector{1, 4, 2}, Vector{.3, .2, .5}, .4);
  s.check("upper tail", q[1] - .5, 1e-14);
  s.check("fractional tail boundary", q[2] - .5, 1e-14);
  s.check("tail mass", std::accumulate(q.begin(), q.end(), 0.) - 1, 1e-14);
  s.require("empty tail", invalid([] { tail_weights(Vector{1}, Vector{1}, 0); }));
  s.require("missing weight", invalid([] { tail_weights(Vector{1}, Vector{1, 2}, .2); }));
}
void accounts(Suite& s) {
  Panel data{{3, {{1, {.5, .5}, {1, 0}}, {3, {0, 0}, {0, 1}}}}, {1, {{1, {.5, 1}, {1, 1}}, {1, {0, .8}, {1, 1}}}}};
  const Vector w{.6, .2};
  const auto a = audit(data, w, .4, .5, .45, .5);
  s.check("annual constrained", a.frequency_capped - .25, 1e-14);
  s.check("promises", a.promised - .425, 1e-14);
  s.check("payments", a.delivered - .325, 1e-14);
  s.check("high need", a.need.upper - (.75 * .125 + .25 * .9), 1e-14);
  s.check("min shortfall", a.shortfall.lower - .25 * .05, 1e-14);
  s.check("max shortfall", a.shortfall.upper - .25 * .5, 1e-14);
  s.check("min excess", a.excess.lower - .75 * .175, 1e-14);
  s.check("max excess", a.excess.upper - (.75 * .175 + .25 * .2), 1e-14);
  s.check("net claim low", a.shortfall.lower - a.excess.upper - a.need.lower + a.delivered, 1e-14);
  s.check("net claim high", a.shortfall.upper - a.excess.lower - a.need.upper + a.delivered, 1e-14);
  s.check("worst half", a.tail_shortfall.upper - .25, 1e-14);
  s.check("severe rate lower", a.missed->lower - .4, 1e-14);
  s.check("severe rate upper", a.missed->upper - 4. / 7, 1e-14);
  auto paired = spatial_gain(data, w, .4);
  s.check("improved over equal split", paired.mean.lower - .75 * .25 * .2, 1e-13);
  s.check("shared missing outcomes still cancel", paired.mean.upper - paired.mean.lower, 1e-14);
  auto b = audit(data, w, 0, .9, .01, .9);
  s.check("no payments", b.delivered, 0);
  s.check("only possible severe missed", b.missed->lower - 1, 0);
  s.check("only possible severe served", audit(data, w, 1, .9, .3, 1).missed->upper, 0);
  data.back().districts.front().need.upper = .8;
  s.require("none severe", !audit(data, w, 1, .9, .01, .9).missed);
  s.require("invalid allocation", invalid([&] { audit(data, Vector{.4, .61}, 1, .9, .01, 1); }));
  s.require("negative allocation", invalid([&] { audit(data, Vector{-.4, .61}, 1, .9, .01, 1); }));
  s.require("invalid fields", invalid([&] { audit(data, Vector{.6}, 1, .9, .01, 1); }));
  s.require("invalid severity", invalid([&] { audit(data, w, 1, 1.5, .01, 1); }));
  s.require("invalid budget", invalid([&] { audit(data, w, -1, .9, .01, 1); }));
  auto check = [&] { return invalid([&] { audit(data, w, 1, .9, .05, .25); }); };
  data[0].districts[0].exposure = 0;
  s.require("zero exposure", check());
  data[0].districts[0].exposure = 1;
  data[0].districts[0].need = {.8, .3};
  s.require("unordered need", check());
  data[0].districts[0].need = {0, 1};
  data[1].districts[0].signals[0] = NAN;
  s.require("missing signal", check());
  data.pop_back();
  data[0].districts.clear();
  s.require("empty year", check());
  data.clear();
  s.require("empty panel", check());
}

// Enumerate 256 endpoint completions, with fractional exposure and
// different degrees of rationing. Check sharp identification limits.
void completions(Suite& s) {
  std::mt19937 rng(31);
  for (int run = 0; run < 42; ++run) {
    Panel data{{1, {}}, {2, {}}};
    for (int i = 0; i < 8; ++i) {
      double l = (rng() % 7) / 10., h = std::min(1., l + (rng() % 7) / 10.);
      data[i / 4].districts.push_back({1. + rng() % 4, {l, h}, {(rng() % 10) / 10.}});
    }
    Vector w{.95};
    const double cap = (run % 6) * .15;
    const auto report = audit(data, w, cap, .55, .25, .45);
    double gmin = 2, gmax = -2;
    double lo = 2, hi = -1, gapmin = 2, gapmax = -1, tailmin = 2, tailmax = -1;
    for (unsigned z = 0; z < 256; ++z) {
      double diff = 0;
      double loss = 0, shortfall = 0, miss = 0, total = 0;
      std::array<double, 2> annual{};
      for (int t = 0; t < 2; ++t) {
        auto& year = data[t];
        double promised = 0, mass = 0;
        for (const auto& d : year.districts) {
          promised += d.exposure * w[0] * d.signals[0];
          mass += d.exposure;
        }
        double factor = promised > cap * mass ? cap * mass / promised : 1.;
        for (int i = 0; i < 4; ++i) {
          auto& d = year.districts[i];
          double need = (z >> (4 * t + i)) & 1 ? d.need.upper : d.need.lower;
          double p = factor * d.signals[0] * w[0], u = d.exposure / mass;
          if (need >= .55) {
            total += u * year.weight;
            miss += (p < .25) * u * year.weight;
          }
          double equal = std::min(cap, promised / mass);
          diff += u * year.weight / 3 * (std::max(0., need - equal) - std::max(0., need - p));
          annual[t] += u * std::max(0., need - p);
        }
        shortfall += annual[t] * year.weight / 3;
      }
      loss = annual[1] + std::max(0., annual[0] - annual[1]) / (3 * .45);
      if (total > 0) {
        lo = std::min(lo, miss / total);
        hi = std::max(hi, miss / total);
      }
      gmin = std::min(gmin, diff);
      gmax = std::max(gmax, diff);
      gapmin = std::min(gapmin, shortfall);
      gapmax = std::max(gapmax, shortfall);
      tailmin = std::min(tailmin, loss);
      tailmax = std::max(tailmax, loss);
    }
    s.require("severe support", report.missed.has_value() == (hi >= 0));
    if (hi >= 0) {
      s.check("best miss fraction", report.missed->lower - lo, 2e-14);
      s.check("worst miss fraction", report.missed->upper - hi, 2e-14);
    }
    auto gain = spatial_gain(data, w, cap);
    s.check("paired low", gain.mean.lower - gmin, 1e-14);
    s.check("paired high", gain.mean.upper - gmax, 1e-14);
    s.check("best unmet", report.shortfall.lower - gapmin, 2e-14);
    s.check("worst unmet", report.shortfall.upper - gapmax, 2e-14);
    s.check("best tail", report.tail_shortfall.lower - tailmin, 2e-14);
    s.check("worst tail", report.tail_shortfall.upper - tailmax, 2e-14);
  }
}
} // namespace
int main() {
  Suite s;
  triggers(s);
  accounts(s);
  completions(s);
  return s.done();
}
