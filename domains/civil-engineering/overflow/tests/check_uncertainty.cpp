#include "common.hpp"
#include <random>

namespace {
void hand(Suite& s) {
  const auto e = compare({{10, 0, 5, {100, 200}}, {20, 15, 10, {100, 200}}});
  close(s, "minimum possible load", e.inflow_kg.lower, 3.);
  close(s, "maximum possible load", e.inflow_kg.upper, 6.);
  close(s, "paired lower difference", e.advantage_kg.lower, -.5);
  close(s, "paired upper difference", e.advantage_kg.upper, .5);
  close(s, "paired lower share", e.advantage_share->lower, -.1);
  close(s, "paired upper share", e.advantage_share->upper, .125);
  const auto linked = compare({{1, .6, .6, {0, 500}}});
  close(s, "identical histories imply zero difference", linked.advantage_kg.lower, 0.);
  close(s, "zero start still admits positive denominators", linked.advantage_share->upper, 0.);
  const auto optional = compare({{1, 0, .9, {0, 20}}, {3, 2, .5, {0, 10}}});
  close(s, "unknown temporal placement low", optional.advantage_share->lower, -.5);
  close(s, "unknown temporal placement high", optional.advantage_share->upper, .9);
  s.require("zero-load share undefined", !compare({{1, .2, .8, {0, 0}}, {0, 0, 0, {2, 8}}}).advantage_share);
  rejects(s, "no samples", [] { compare({}); });
  rejects(s, "negative concentration", [] { compare({{1, 0, 1, {-1, 2}}}); });
  rejects(s, "reversed bracket", [] { compare({{1, 0, 1, {2, 1}}}); });
  rejects(s, "impossible baseline", [] { compare({{1, 2, 1, {0, 1}}}); });
  rejects(s, "impossible alternative", [] { compare({{1, 0, 1.1, {0, 1}}}); });
  rejects(s, "nonfinite volume", [] { compare({{NAN, 0, 0, {0, 1}}}); });
}
void corners(Suite& s) {
  std::mt19937 g(887);
  bool ok = true;
  for (int t = 0; t < 200; ++t) {
    std::vector<Assay> data;
    for (int i = 0; i < 9; ++i) {
      const auto v = 1 + g() % 10;
      const double low = t % 2 ? g() % 11 : 0;
      data.push_back({double(v), double(g() % (v + 1)), double(g() % (v + 1)), {low, low + 1 + g() % 14}});
    }
    const auto result = compare(data);
    double lo = 1, hi = -1, lok = 1e9, hik = -1e9;
    for (int mask = 0; mask < 512; ++mask) {
      double total = 0, diff = 0;
      for (int j = 0; j < 9; ++j) {
        const auto& a = data[j];
        const double c = mask & (1 << j) ? a.concentration_mg_l.upper : a.concentration_mg_l.lower;
        total += a.volume_m3 * c;
        diff += (a.alternative_m3 - a.baseline_m3) * c;
      }
      lok = std::min(lok, diff / 1000);
      hik = std::max(hik, diff / 1000);
      if (total > 0) {
        lo = std::min(lo, diff / total);
        hi = std::max(hi, diff / total);
      }
    }
    ok &= std::abs(result.advantage_share->lower - lo) < 1e-12 && std::abs(result.advantage_share->upper - hi) < 1e-12 &&
          std::abs(result.advantage_kg.lower - lok) < 1e-12 && std::abs(result.advantage_kg.upper - hik) < 1e-12;
  }
  s.require("102400 endpoint combinations", ok);
}
} // namespace
int main() {
  Suite s;
  hand(s);
  corners(s);
  return s.done();
}
