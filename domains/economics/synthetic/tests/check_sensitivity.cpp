#include "common.hpp"
#include <economics/synthetic/sensitivity.hpp>
#include <economics/synthetic/envelope.hpp>

namespace {
void analytic(Suite& s) {
  const Series gap{1, 4, 5, 7, 11, 15};
  const auto a = bound_trend(gap, 3, Restriction::slope, .5);
  s.check("last gap frozen", a.center - 6, 1e-14);
  s.check("mean horizon", a.radius_per_unit - 2, 1e-14);
  s.check("slope lower", a.lower - 5, 1e-14);
  s.check("slope upper", a.upper - 7, 1e-14);
  s.check("max observed slope", a.max_pre_change - 3, 0);
  s.check("slope breakdown", a.breakdown - 3, 1e-14);
  const auto b = bound_trend(gap, 3, Restriction::curvature, 1);
  s.check("last slope carried forward", b.center - 4, 1e-14);
  s.check("mean triangular number", b.radius_per_unit - 10. / 3, 1e-14);
  s.check("max observed curvature", b.max_pre_change - 2, 0);
  s.check("zero included at breakdown", bound_trend(gap, 3, Restriction::curvature, b.breakdown).lower, 1e-14);
  s.require("no recorded curvature", std::isnan(bound_trend(gap, 2, Restriction::curvature, 0).max_pre_change));
  s.require("insufficient pre slope", rejected([&] { bound_trend(gap, 1, Restriction::curvature, 0); }));
  s.require("missing post", rejected([&] { bound_trend(gap, 6, Restriction::slope, 0); }));
  s.require("bad budget", rejected([&] { bound_trend(gap, 3, Restriction::slope, NAN); }));
  s.require("bad contrast", rejected([&] { bound_trend(gap, 3, Restriction::slope, 1, Series{1}); }));
  s.require("zero contrast", rejected([&] { bound_trend(gap, 3, Restriction::slope, 1, Series{0, 0, 0}); }));
}
void enumerate(Suite& s) {
  // Every vertex of the restriction box gives one full counterfactual
  // path. For signed contrasts, extrema at different dates can conflict.
  const Series gap{4, 3, 5, 2, 8, 17, 11, 9, 14};
  for (auto kind : {Restriction::slope, Restriction::curvature})
    for (auto c : Rows{{0, 0, 0, 0, 1}, {1, 1, 1, 1, 1}, {2, -1, 0, 3, -4}, {-.5, 0, 1, 1, -.25}}) {
      const auto bounds = bound_trend(gap, 4, kind, .75, c);
      auto effect = [&](const Series& path) {
        double r = 0;
        for (std::size_t j = 0; j < c.size(); ++j)
          r += c[j] * (gap[4 + j] - path[j]);
        return r;
      };
      double lo = INFINITY, hi = -INFINITY;
      for (unsigned mask = 0; mask < 32; ++mask) {
        double previous = 2, change = 2 - 5;
        Series path;
        for (unsigned j = 0; j < 5; ++j) {
          double shock = (mask & (1u << j)) ? .75 : -.75;
          change = kind == Restriction::slope ? shock : change + shock;
          previous += change;
          path.push_back(previous);
        }
        lo = std::min(lo, effect(path));
        hi = std::max(hi, effect(path));
      }
      s.check("all-vertex min", bounds.lower - lo, 1e-13);
      s.check("all-vertex max", bounds.upper - hi, 1e-13);
      s.check("attained minimum", effect(bounds.lower_path) - lo, 1e-13);
      s.check("attained maximum", effect(bounds.upper_path) - hi, 1e-13);
    }
}
void envelopes(Suite& s) {
  const Panel duplicate{{{4, 4, 2}, {4, 4, 9}}, {{4, 4, 8}}, 2};
  auto a = donor_envelope(duplicate, Series{.5, .5}, 0);
  s.check("same prehistory point", a.estimate - 2.5, 1e-13);
  s.check("same prehistory lower", a.lower + 1, 1e-13);
  s.check("same prehistory upper", a.upper - 6, 1e-13);
  s.check("lower witness", worst(a.lower_weights, {0, 1}), 1e-13);
  s.check("upper witness", worst(a.upper_weights, {1, 0}), 1e-13);
  const Panel slope{{{0, 2, 8}, {2, 4, 6}}, {{1, 3, 10}}, 2};
  // Raw levels fix weights exactly. Matching the two parallel paths
  // after time centering permits any convex combination.
  a = donor_envelope(slope, Series{.5, .5}, 0);
  s.check("exact levels lower", a.lower - 3, 1e-13);
  s.check("exact levels upper", a.upper - 3, 1e-13);
  a = donor_envelope(slope, Series{.5, .5}, .5);
  s.check("relaxed levels lower", a.lower - 2.5, 1e-13);
  s.check("relaxed levels upper", a.upper - 3.5, 1e-13);
  a = donor_envelope(slope, Series{.5, .5}, 0, Series{.5, .5});
  s.check("parallel adjusted lower", a.lower - 1, 1e-13);
  s.check("parallel adjusted upper", a.upper - 5, 1e-13);
  const auto p = sample();
  const auto r = fit(p);
  a = donor_envelope(p, r.unit.weights, .3, r.time.weights);
  s.check("same SDID point", a.estimate - r.effect.estimate, 1e-12);
  s.check("lower attained", contrast(p, a.lower_weights, r.time.weights).estimate - a.lower, 1e-12);
  s.check("upper attained", contrast(p, a.upper_weights, r.time.weights).estimate - a.upper, 1e-12);
  s.require("contains anchor", a.lower <= a.estimate && a.upper >= a.estimate);
  s.check("primal and dual certificate", a.certificate_error, 1e-9);
  s.require("negative band", rejected([&] { donor_envelope(slope, Series{.5, .5}, -1); }));
  s.require("invalid donor", rejected([&] { donor_envelope(slope, Series{-.5, 1.5}, 0); }));
  s.require("invalid dates", rejected([&] { donor_envelope(slope, Series{.5, .5}, 0, Series{1}); }));
}
} // namespace
int main() {
  Suite s;
  analytic(s);
  enumerate(s);
  envelopes(s);
  return s.done();
}
