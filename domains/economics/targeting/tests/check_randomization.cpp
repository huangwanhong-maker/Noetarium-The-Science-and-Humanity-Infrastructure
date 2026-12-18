#include "common.hpp"
#include <economics/targeting/randomization.hpp>
#include <bit>

static void sharp(Suite& s) {
  Sample sample;
  Predictions pred;
  Vector policy, lottery;
  // Known schedule of potential outcomes. Every assignment of the
  // four- and five-cluster blocks can also be evaluated directly.
  auto generate = [&](unsigned mask) {
    Sample out;
    for (Index g = 0; g < 9; ++g)
      for (Index j = 0; j < 1 + (g % 2); ++j) {
        bool z = (mask >> g) & 1u;
        double y = .5 * (g + 1) - .25 * j + g % 3;
        out.push_back({{g, {}, 1. + .5 * j}, g < 4 ? 0u : 1u, z, y + .5 * z});
      }
    return out;
  };
  sample = generate(3u + 16u * 3u);
  for (auto& row : sample) {
    double x = row.person.cluster;
    pred.push_back({.5 + x * .1, .3 + x * .2});
    policy.push_back(x / 8.);
    lottery.push_back(.45);
  }
  std::vector<Quantity> q{value(policy), gain(policy, lottery), gain(lottery, lottery)};
  auto test = sharp_test(sample, pred, q, .5);
  s.require("complete assignment space", test.exact && test.assignments == 60);
  std::vector<Vector> values;
  for (unsigned mask = 0; mask < 512; ++mask)
    if (std::popcount(mask & 15u) == 2 && std::popcount(mask >> 4) == 2)
      values.push_back(evaluate(generate(mask), pred, q).estimates);
  auto k = q.size();
  Vector mean(k), sd(k), observed(k);
  for (auto& x : values)
    for (Index j = 0; j < k; ++j)
      mean[j] += x[j] / values.size();
  for (auto& x : values)
    for (Index j = 0; j < k; ++j)
      sd[j] += (x[j] - mean[j]) * (x[j] - mean[j]) / values.size();
  for (Index j = 0; j < k; ++j) {
    sd[j] = std::sqrt(sd[j]);
    observed[j] = sd[j] ? (values.front()[j] - mean[j]) / sd[j] : 0.;
    s.check("imputed null mean", test.expected[j] - mean[j], 1.e-13);
    s.check("assignment standard deviation", test.null_sd[j] - sd[j], 1.e-13);
    s.check("signed studentized statistic", test.statistic[j] - observed[j], 1.e-12);
  }
  Vector raw(k), maximum(k);
  for (auto& x : values) {
    double m = 0;
    for (Index j = 0; j < k; ++j) {
      double t = sd[j] ? std::abs(x[j] - mean[j]) / sd[j] : 0.;
      m = std::max(t, m);
      if (t >= std::abs(observed[j]) - 1.e-10) ++raw[j];
    }
    for (Index j = 0; j < k; ++j)
      if (m >= std::abs(observed[j]) - 1.e-10) ++maximum[j];
  }
  for (Index j = 0; j < k; ++j) {
    s.check("raw exact tail", test.p[j] - raw[j] / values.size(), 1.e-14);
    s.check("family maximum", test.maximum_p[j] - maximum[j] / values.size(), 1.e-14);
    s.require("maximum at least marginal", test.maximum_p[j] >= test.p[j]);
  }
  s.require("degenerate comparison", test.null_sd.back() == 0 && test.p.back() == 1);
  auto approximate = sharp_test(sample, pred, q, .5, {59, 20000, 714});
  s.require("simulation branch", !approximate.exact && approximate.assignments == 20000);
  for (Index j = 0; j < k; ++j) {
    s.check("randomization draws", approximate.p[j] - test.p[j], .013);
    s.check("family simulation", approximate.maximum_p[j] - test.maximum_p[j], .013);
    s.require("positive simulation probability", approximate.p[j] >= 1. / 20001);
  }
  rejects(s, "simulation disabled past limit", [&] { sharp_test(sample, pred, q, .5, {59, 0, 0}); });
  rejects(s, "nonfinite sharp effect", [&] { sharp_test(sample, pred, q, NAN); });
}

int main() {
  Suite s;
  sharp(s);
  return s.done();
}
