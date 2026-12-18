#include "common.hpp"
#include <peira/weighting/weighting.hpp>

static void augmented_checks(Suite& s) {
  Sample data;
  Vector y{3., 7., .5, 8., 11., 1., -5., 6.}, p{.2, .5, .4, .45, .25, .52, .37, .81}, m0, m1;
  std::vector<int> z;
  Predictions predictions;
  for (Index i = 0; i < y.size(); ++i) {
    bool offer = i % 3 != 0;
    z.push_back(offer);
    data.push_back({{i, {}}, 0, offer, y[i]});
    m0.push_back(1. + .3 * i);
    m1.push_back(-.4 + .2 * i);
    predictions.push_back({m0[i], m1[i]});
  }
  auto reference = peira::weighting::aipw(y, z, p, m1, m0);
  auto sc = augmented(data, predictions, p);
  for (Index i = 0; i < y.size(); ++i)
    s.check("individual score against Peira", sc.gains[i] - reference.influence[i] - reference.estimate, 1.e-14);
  s.check("overlap diagnostic", sc.minimum_overlap - .19, 1.e-14);
  s.check("inverse probability", sc.maximum_inverse_probability - 1 / .19, 1.e-14);

  // All assignments of a Bernoulli study. Vary both nuisances, one
  // correct at a time and then both misspecified.
  Vector sum(3);
  double target = 0;
  Predictions truth;
  for (Index i = 0; i < y.size(); ++i) {
    truth.push_back({y[i], y[i] + .4 * (i + 1)});
    target += .4 * (i + 1);
  }
  for (Index mask = 0; mask < (1u << y.size()); ++mask) {
    double prob = 1;
    for (Index i = 0; i < y.size(); ++i) {
      bool offer = (mask >> i) & 1u;
      prob *= offer ? p[i] : (1 - p[i]);
      data[i].offered = offer;
      data[i].outcome = offer ? truth[i].offer : truth[i].control;
    }
    for (int model = 0; model < 3; ++model) {
      auto a = augmented(data, model == 1 ? truth : predictions, model == 0 ? p : Vector(y.size(), .5));
      sum[model] += prob * std::accumulate(a.gains.begin(), a.gains.end(), 0.);
    }
  }
  s.check("correct propensity", sum[0] - target, 1.e-12);
  s.check("correct arm predictions", sum[1] - target, 1.e-12);
  s.require("both nuisances wrong", std::abs(sum[2] - target) > .1);
  rejects(s, "overlap floor", [&] { augmented(data, predictions, p, .2); });
  rejects(s, "missing propensity", [&] { augmented(data, predictions, {}); });
  p[0] = 0;
  rejects(s, "structural nonoverlap", [&] { augmented(data, predictions, p); });
  p[0] = .5;
  predictions[0].offer = NAN;
  rejects(s, "nonfinite prediction", [&] { augmented(data, predictions, p); });
}

static void splits(Suite& s) {
  Sample data;
  Labels folds;
  for (Index g = 0; g < 18; ++g) {
    bool offer = g % 3 == 0;
    for (Index j = 0; j <= g % 3; ++j) {
      auto x = double(g + j);
      folds.push_back(g / 6);
      data.push_back({{g, {x, 1.}, 1. + j}, g % 6 / 3, offer, x * (offer ? 1.1 : .5) - 1.});
    }
  }
  auto results = cross_fit(data, folds, .25);
  auto other = data;
  for (Index i = 0; i < data.size(); ++i)
    if (!folds[i]) other[i].outcome += 200;
  auto changed = cross_fit(other, folds, .25);
  double leak = 0, impact = 0, prop = 0;
  for (Index i = 0; i < data.size(); ++i) {
    auto a = results.predictions[i], b = changed.predictions[i];
    auto diff = std::max(std::abs(a.control - b.control), std::abs(a.offer - b.offer));
    if (!folds[i])
      leak = std::max(leak, diff);
    else
      impact = std::max(impact, diff);
    prop = std::max(prop, std::abs(results.propensity[i] - 1. / 3));
  }
  s.check("no in-fold outcome leakage", leak, 0.);
  s.require("outcomes inform other folds", impact > 50.);
  s.check("assignment counts use clusters", prop, 1.e-15);
  // Independent one-feature standardized ridge with a constant column.
  for (bool arm : {false, true}) {
    double y = 0, w = 0, x = 0;
    for (Index i = 0; i < data.size(); ++i)
      if (folds[i] && data[i].offered == arm) {
        auto& a = data[i];
        y += a.person.weight * a.outcome;
        x += a.person.weight * a.person.x[0];
        w += a.person.weight;
      }
    auto expected = y / w - (arm ? 1.1 : .5) * x / w / 1.25;
    auto answer = results.predictions[0];
    s.check("weighted ridge with unpenalized intercept", (arm ? answer.offer : answer.control) - expected, 1.e-13);
  }
  Sample train, holdout;
  for (Index i = 0; i < data.size(); ++i)
    (folds[i] ? train : holdout).push_back(data[i]);
  require_disjoint(train, holdout);
  rejects(s, "cluster in both samples", [&] { require_disjoint(data, holdout); });
  auto broken = folds;
  broken[2] = 2;
  rejects(s, "partial cluster fold", [&] { cross_fit(data, broken); });
  rejects(s, "single fold", [&] { cross_fit(data, Labels(data.size())); });
  rejects(s, "unresolved penalty", [&] { OutcomeModel model(data, 0); });
  rejects(s, "prediction features", [&] { OutcomeModel(data).predict({{0, {1}}}); });
  auto p = assignment_probabilities(data);
  p[2] = .45;
  rejects(s, "different probabilities in cluster", [&] { augmented(data, results.predictions, p); });
  other = data;
  other[2].offered = !other[2].offered;
  rejects(s, "mixed cluster labels", [&] { cross_fit(other, folds); });
  other = data;
  other[2].block = 9;
  rejects(s, "mixed block labels", [&] { cross_fit(other, folds); });
  other = data;
  other[1].person.weight = 0;
  rejects(s, "zero case weight", [&] { cross_fit(other, folds); });
  other = data;
  for (auto& row : other)
    if (!row.block) row.offered = true;
  rejects(s, "empty block arm", [&] { cross_fit(other, folds); });
}

int main() {
  Suite s;
  augmented_checks(s);
  splits(s);
  return s.done();
}
