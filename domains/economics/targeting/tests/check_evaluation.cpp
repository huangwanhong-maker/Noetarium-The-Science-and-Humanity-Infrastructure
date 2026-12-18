#include "common.hpp"
#include <economics/targeting/evaluation.hpp>
#include <peira/randomisation/randomisation.hpp>
#include <bit>

static void ordinary(Suite& s) {
  Vector y{5, 4, 3, 8, 12, 3, 4, 1, 4};
  std::vector<int> z{1, 1, 1, 1, 1, 0, 0, 0, 0};
  auto neyman = peira::randomisation::difference_in_means(y, z);
  Sample trial;
  for (Index i = 0; i < y.size(); ++i)
    trial.push_back({{i, {}}, 0, z[i] != 0, y[i]});
  Vector all(y.size(), 1), none(y.size());
  Predictions empty(y.size());
  auto out = evaluate(trial, empty, {gain(all, none), value(all), value(none), gain(all, all)});
  s.check("unadjusted all-offer contrast", out.estimates[0] - neyman.estimate, 1.e-14);
  s.check("ordinary Neyman variance", out.covariance(0, 0) - neyman.variance, 1.e-14);
  s.check("contrast against arm values", out.estimates[0] - out.estimates[1] + out.estimates[2], 1.e-14);
  s.check("identical rules cancel", out.standard_errors[3], 0.);
  s.require("no support supplied", out.bounds.empty());
  s.require("individual trial design", out.clusters == 9 && out.blocks == 1);
  auto q = gain(all, none, Vector(y.size(), 1.5));
  auto adjusted = evaluate(trial, empty, {q});
  s.check("known benefit adjustment", adjusted.estimates[0] - neyman.estimate + 1.5, 1.e-14);
  s.check("known cost adds no assignment variance", adjusted.standard_errors[0] - neyman.se, 1.e-14);

  rejects(s, "invalid policy", [&] { gain(all, Vector(y.size(), 1.01)); });
  rejects(s, "missing policy values", [&] { evaluate(trial, empty, {value({.5})}); });
  rejects(s, "missing predictions", [&] { evaluate(trial, {}, {q}); });
  rejects(s, "empty subgroup", [&] { reweight(q, roster(trial), none); });
  rejects(s, "observed outcome outside support", [&] { evaluate(trial, empty, {q}, FiniteSample{{0., 11.}}); });
  rejects(s, "invalid error probability", [&] { evaluate(trial, empty, {q}, FiniteSample{{0., 20.}, 1.}); });
  trial[5].offered = trial[6].offered = trial[7].offered = true;
  rejects(s, "single control cluster", [&] { evaluate(trial, empty, {q}); });
}

static void enumeration(Suite& s) {
  // Two independently randomized blocks. Vary cluster size, person
  // weight, potential outcomes and predicted outcomes separately.
  Sample data;
  Predictions potential, frozen;
  Vector policy, baseline, cost, subgroup;
  double total = 0;
  for (Index g = 0; g < 9; ++g)
    for (Index k = 0; k <= g % 3; ++k) {
      auto x = .1 * g + .05 * k;
      auto weight = 1. + .1 * k + .6 * (g % 2);
      total += weight;
      data.push_back({{g, {x}, weight}, g < 4 ? 0u : 1u, false, 0.});
      potential.push_back({2. * x + .1, 3. - x * x});
      frozen.push_back({.7 * x, .4 + 1.3 * x});
      policy.push_back(x);
      baseline.push_back(.35);
      cost.push_back(.4 + .3 * x);
      subgroup.push_back(k == 1);
    }
  auto compare = gain(policy, baseline, cost);
  std::vector<Quantity> q{value(policy, cost), compare, reweight(compare, roster(data), subgroup)};
  auto k = q.size();
  Vector truth(k);
  std::vector<Vector> residual(9, Vector(k));
  for (Index i = 0; i < data.size(); ++i) {
    auto g = data[i].person.cluster;
    double w = data[i].person.weight / total;
    for (Index j = 0; j < k; ++j) {
      auto a = q[j].control[i], b = q[j].offer[i];
      truth[j] += w * (a * potential[i].control + b * potential[i].offer + q[j].offset[i]);
      residual[g][j] += w * (a * (potential[i].control - frozen[i].control) + b * (potential[i].offer - frozen[i].offer));
    }
  }
  calx::linalg::Matrix correction(k), variance(k), conservative(k);
  for (Index start : {0, 4}) {
    auto n = start == 0 ? 4 : 5;
    // G S^2 of the cluster residual sum, using pair differences.
    for (int a = 0; a < n; ++a)
      for (int b = 0; b < a; ++b)
        for (Index j = 0; j < k; ++j)
          for (Index l = 0; l < k; ++l)
            correction(j, l) += (residual[start + a][j] - residual[start + b][j]) *
                                (residual[start + a][l] - residual[start + b][l]) / (n - 1);
  }
  Index draws = 0, covered = 0;
  double outside = 0;
  Vector mean(k);
  for (unsigned mask = 0; mask < 512; ++mask) {
    if (std::popcount(mask & 15u) != 2 || std::popcount(mask >> 4) != 2) continue;
    ++draws;
    for (Index i = 0; i < data.size(); ++i) {
      auto& row = data[i];
      row.offered = (mask >> row.person.cluster) & 1u;
      row.outcome = row.offered ? potential[i].offer : potential[i].control;
    }
    auto e = evaluate(data, frozen, q, FiniteSample{{0., 3.}});
    bool joint = true;
    for (Index j = 0; j < k; ++j) {
      auto bounds = e.bounds[j];
      outside = std::max({outside, bounds.identification.low - truth[j], truth[j] - bounds.identification.high});
      joint = joint && bounds.simultaneous.low <= truth[j] && truth[j] <= bounds.simultaneous.high;
      mean[j] += e.estimates[j];
      for (Index l = 0; l < k; ++l) {
        variance(j, l) += (e.estimates[j] - truth[j]) * (e.estimates[l] - truth[l]);
        conservative(j, l) += e.covariance(j, l);
      }
    }
    covered += joint;
  }
  s.require("all conditional assignments", draws == 60);
  s.require("joint finite sample coverage", covered >= 57);
  s.check("identification envelope", outside, 1.e-14);
  for (Index j = 0; j < k; ++j) {
    s.check("unbiased over cluster assignments", mean[j] / draws - truth[j], 2.e-14);
    s.require("nontrivial conservatism", correction(j, j) > 1.e-5);
    for (Index l = 0; l < k; ++l)
      s.check("Neyman covariance identity", (conservative(j, l) - variance(j, l)) / draws - correction(j, l), 2.e-14);
  }
}

static void sharp_bounds(Suite& s) {
  Sample data{{{0, {}}, 0, true, .1}, {{1, {}}, 0, false, .2}, {{2, {}}, 0, true, .4}, {{3, {}}, 0, false, .8}};
  auto q = gain({1., 0., .5, .3}, {.2, .7, .4, .9}, {0., .4, .3, .8});
  auto e = evaluate(data, Predictions(4), {q}, FiniteSample{{0, 1}});
  double lo = 1.e10, hi = -1.e10;
  for (unsigned mask = 0; mask < 16; ++mask) {
    double total = 0;
    for (Index i = 0; i < 4; ++i) {
      double u = (mask >> i) & 1u, y = data[i].outcome;
      total += (q.offer[i] * (data[i].offered ? y : u) + q.control[i] * (data[i].offered ? u : y) + q.offset[i]) / 4.;
    }
    lo = std::min(lo, total);
    hi = std::max(hi, total);
  }
  s.check("lower endpoint attained", e.bounds[0].identification.low - lo, 1.e-14);
  s.check("upper endpoint attained", e.bounds[0].identification.high - hi, 1.e-14);
}

int main() {
  Suite s;
  ordinary(s);
  enumeration(s);
  sharp_bounds(s);
  return s.done();
}
