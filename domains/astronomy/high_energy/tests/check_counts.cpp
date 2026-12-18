#include "common.hpp"
namespace {
void controls(Suite& s) {
  s.check("empty", profile({0, 0, .2}, 0).deviance, 0);
  s.check("no on", profile({0, 3, .25}, 2).background - 2.4, 1e-14);
  s.check("no control", profile({8, 0, .5}, 2).background - 4. / 3, 1e-14);
  s.check("boundary", profile({8, 0, .5}, 5).background, 0);
  s.check("one-sided curvature", profile({8, 0, .5}, 5).curvature - .32, 1e-14);
  s.check("saturation", profile({21, 35, .2}, 14).deviance, 1e-20);
  s.check("stable small root", profile({1, 3, 1e-30}, 1e120).background - 3., 1e-12);
  s.check("symmetric null", signed_excess({2, 8, 1}) + signed_excess({8, 2, 1}), 1e-14);
  s.check("empty background", signed_excess({4, 0, .2}) - std::sqrt(8 * std::log(6.)), 1e-14);
  s.require("invalid ratio", rejects([] { profile({2, 1, 0}, 1); }));
  s.require("invalid prediction", rejects([] { profile({2, 1, .1}, -1); }));
  s.require("finite prior", rejects([] { predictive({2, 1, .1}, 5, 0, 1); }));
  for (auto n : {0u, 1u, 13u, 189u})
    for (auto off : {0u, 1u, 49u})
      for (double a : {.005, .31, 3.}) {
        Counts obs{n, off, a};
        double x = 3.41, h = 2e-5;
        auto r = profile(obs, x);
        double score = 1 + a - a * n / (x + a * r.background);
        if (off) score -= off / r.background;
        s.check("nuisance optimum", r.background ? score : std::min(0., score), 2e-12);
        auto hi = profile(obs, x + h), lo = profile(obs, x - h);
        s.check("profile derivative", r.slope - (hi.deviance - lo.deviance) / (4 * h), 3e-8);
        s.check("profile curvature", r.curvature - (hi.slope - lo.slope) / (2 * h), 2e-9);
        s.require("convex", r.curvature >= 0);
      }
}
void predictive_counts(Suite& s) {
  for (double source : {0., 2., 23.})
    for (double a : {.1, .7})
      for (auto m : {0u, 9u}) {
        double total = 0, mean = 0, second = 0;
        for (unsigned n = 0; n < 140; ++n) {
          double p = std::exp(predictive({n, m, a}, source, .5, .1));
          total += p;
          mean += p * n;
          second += p * n * n;
        }
        auto b = (m + .5) * a / 1.1;
        s.check("normalization", total - 1., 1e-13);
        s.check("predictive mean", mean - source - b, 1e-11);
        s.check("Poisson mixture variance", second - mean * mean - source - b * (1 + a / 1.1), 2e-10);
      }
}
void scaling(Suite& s) {
  std::array counts{Counts{12, 20, .2}};
  auto a = amplitude(counts, Vector{2}, 1.);
  s.check("excess MLE", a.estimate - 4., 1e-12);
  s.check("lower crossing", profile(counts[0], 2 * a.lower).deviance - 1., 1e-12);
  s.check("upper crossing", profile(counts[0], 2 * a.upper).deviance - 1., 1e-12);
  counts[0].on = 1;
  auto b = amplitude(counts, Vector{2}, 1.);
  s.check("no negative sources", b.estimate, 0);
  s.check("include boundary", b.lower, 0);
  counts[0] = {0, 0, 1};
  s.check("empty counts upper", amplitude(counts, Vector{2}, 2.).upper - .5, 1e-12);
  s.require("zero template", rejects([&] { amplitude(counts, Vector{0}, 1.); }));
  s.require("invalid level", rejects([&] { amplitude(counts, Vector{1}, 0.); }));
}
} // namespace
int main() {
  Suite s;
  controls(s);
  predictive_counts(s);
  scaling(s);
  return s.done();
}
