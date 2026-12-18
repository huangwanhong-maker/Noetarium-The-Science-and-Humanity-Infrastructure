// Binary policy scores and sample splitting. Cluster IDs are global.
// Policy decisions may use covariates, never realized assignments or outcomes.
#pragma once

#include <calx/linalg/qr.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace economics::targeting {
using Index = std::size_t;
using Vector = std::vector<double>;
using Labels = std::vector<Index>;
struct Profile {
  Index cluster;
  Vector x;
  double weight = 1.;
};
using Roster = std::vector<Profile>;

struct Observation {
  Profile person;
  Index block;
  bool offered;
  double outcome;
};
using Sample = std::vector<Observation>;
struct Arms {
  double control = 0, offer = 0;
};
using Predictions = std::vector<Arms>;

namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}
inline double finite(long double x) {
  if (!(std::abs(x) <= std::numeric_limits<double>::max())) throw std::overflow_error("targeting: numerical overflow");
  return static_cast<double>(x);
}
inline void probability(double p) { require(p >= 0 && p <= 1, "targeting: invalid probability"); }
inline void check(const Vector& x, Index n) {
  require(x.size() == n, "targeting: dimensions disagree");
  for (double z : x)
    require(std::isfinite(z), "targeting: nonfinite entry");
}
inline double mass(const Roster& people) {
  require(!people.empty(), "targeting: empty roster");
  long double sum = 0;
  for (const auto& row : people) {
    check(row.x, people[0].x.size());
    require(row.weight > 0 && std::isfinite(row.weight), "targeting: weights must be finite and positive");
    sum += row.weight;
  }
  return finite(sum);
}
struct Group {
  Index block;
  bool offered;
  Labels rows;
};
struct Design {
  std::map<Index, Group> groups;
  std::map<Index, std::pair<Labels, Labels>> blocks; // control and offered cluster IDs
};
inline Design design(const Sample& sample) {
  Design d;
  require(!sample.empty(), "targeting: empty sample");
  for (Index i = 0; i < sample.size(); ++i) {
    const auto& row = sample[i];
    check(row.person.x, sample.front().person.x.size());
    require(std::isfinite(row.outcome) && row.person.weight > 0 && std::isfinite(row.person.weight),
            "targeting: invalid outcome or weight");
    auto g = row.person.cluster;
    auto [it, inserted] = d.groups.try_emplace(g, Group{row.block, row.offered, {}});
    auto& group = it->second;
    require(group.block == row.block && group.offered == row.offered,
            "targeting: inconsistent cluster assignment or block");
    group.rows.push_back(i);
    if (inserted) {
      auto& block = d.blocks[row.block];
      (row.offered ? block.second : block.first).push_back(g);
    }
  }
  return d;
}
inline Vector probabilities(const Sample& sample, const Design& d) {
  Vector p;
  for (const auto& row : sample) {
    const auto& [controls, offers] = d.blocks.at(row.block);
    require(!controls.empty() && !offers.empty(), "targeting: each block needs both arms");
    p.push_back(double(offers.size()) / (controls.size() + offers.size()));
  }
  return p;
}
} // namespace detail

inline Roster roster(const Sample& sample) {
  Roster out;
  for (const auto& row : sample)
    out.push_back(row.person);
  detail::mass(out);
  return out;
}

// Under independent draws of fixed cluster counts within each block,
// condition on the arm counts in the supplied subset of whole clusters.
inline Vector assignment_probabilities(const Sample& sample) {
  return detail::probabilities(sample, detail::design(sample));
}

inline void require_disjoint(const Sample& development, const Sample& evaluation) {
  auto seen = detail::design(development);
  auto other = detail::design(evaluation);
  for (auto& [id, group] : other.groups)
    detail::require(!seen.groups.contains(id), "targeting: assignment cluster split across development and evaluation");
}

struct Scores {
  Predictions potential;
  Vector gains;
  double minimum_overlap;
  double maximum_inverse_probability;
};

// Known or independently estimated propensities. With external nuisance
// estimates, the caller is responsible for the fold and assignment design.
inline Scores augmented(const Sample& sample, const Predictions& predictions, const Vector& propensity,
                        double overlap_floor = 1.e-8) {
  detail::design(sample);
  auto n = sample.size();
  detail::check(propensity, n);
  detail::require(predictions.size() == n && overlap_floor > 0 && overlap_floor <= .5,
                  "targeting: need predictions and a positive overlap floor at most 1/2");
  Scores scores{{}, {}, 1., 0.};
  std::map<Index, double> by_group;
  for (Index i = 0; i < n; ++i) {
    auto p = propensity[i];
    auto& row = sample[i];
    auto overlap = std::min(p, 1 - p);
    detail::require(overlap >= overlap_floor, "targeting: insufficient assignment overlap");
    detail::require(by_group.emplace(row.person.cluster, p).first->second == p,
                    "targeting: unequal propensities in cluster");
    scores.minimum_overlap = std::min(scores.minimum_overlap, overlap);
    scores.maximum_inverse_probability = std::max(scores.maximum_inverse_probability, detail::finite(1.L / overlap));
    auto a = predictions[i];
    detail::require(std::isfinite(a.control) && std::isfinite(a.offer), "targeting: invalid arm prediction");
    auto& observed = row.offered ? a.offer : a.control;
    observed = detail::finite(observed + (static_cast<long double>(row.outcome) - observed) / (row.offered ? p : (1 - p)));
    scores.potential.push_back(a);
    scores.gains.push_back(detail::finite(static_cast<long double>(a.offer) - a.control));
  }
  return scores;
}

// Weighted arm-specific ridge. Each feature is standardized on that
// arm's training rows. Constant columns carry no effect.
class OutcomeModel {
  struct Fit {
    Vector center, scale, coef;
    double predict(const Vector& x) const {
      long double result = coef[0];
      for (Index j = 0; j < x.size(); ++j)
        if (scale[j] > 0) result += (static_cast<long double>(x[j]) - center[j]) / scale[j] * coef[j + 1];
      return detail::finite(result);
    }
  };
  Fit control_, offer_;
  static Fit train(const Sample& sample, bool arm, double penalty) {
    Index count = 0, d = sample.front().person.x.size();
    detail::require(d <= 512, "targeting: too many ridge features");
    std::vector<long double> mean(d), m2(d);
    long double weight = 0;
    for (const auto& row : sample)
      if (row.offered == arm) {
        auto& x = row.person.x;
        long double w = row.person.weight;
        ++count;
        weight += w;
        for (Index j = 0; j < d; ++j) {
          long double delta = x[j] - mean[j];
          mean[j] += delta * w / weight;
          m2[j] += w * delta * (x[j] - mean[j]);
        }
      }
    detail::require(count > 0, "targeting: training arm is empty");
    Fit fit;
    for (Index j = 0; j < d; ++j) {
      fit.center.push_back(detail::finite(mean[j]));
      fit.scale.push_back(detail::finite(std::sqrt(std::max(m2[j] / weight, 0.L))));
    }
    calx::linalg::Rectangular a(count + d, d + 1);
    Vector y(count + d);
    Index i = 0;
    for (const auto& row : sample)
      if (row.offered == arm) {
        auto& x = row.person.x;
        auto w = detail::finite(std::sqrt(row.person.weight / weight));
        a(i, 0) = w;
        y[i] = detail::finite(w * row.outcome);
        for (Index j = 0; j < d; ++j)
          if (fit.scale[j] > 0)
            a(i, j + 1) = detail::finite(w * (static_cast<long double>(x[j]) - fit.center[j]) / fit.scale[j]);
        ++i;
      }
    for (Index j = 0; j < d; ++j)
      a(count + j, j + 1) = std::sqrt(penalty);
    auto qr = calx::linalg::qr(std::move(a), true, 1.e-12);
    if (qr.rank != d + 1) throw std::domain_error("targeting: unresolved ridge fit");
    fit.coef = calx::linalg::least_squares(qr, y);
    detail::check(fit.coef, d + 1);
    return fit;
  }

public:
  explicit OutcomeModel(const Sample& development, double penalty = .1) {
    detail::design(development);
    detail::require(penalty > 0 && std::isfinite(penalty), "targeting: use a positive ridge penalty");
    control_ = train(development, false, penalty);
    offer_ = train(development, true, penalty);
  }
  Predictions predict(const Roster& people) const {
    detail::mass(people);
    detail::require(people.front().x.size() == control_.center.size(), "targeting: prediction dimension");
    Predictions out;
    for (auto& person : people)
      out.push_back({control_.predict(person.x), offer_.predict(person.x)});
    return out;
  }
};

struct CrossFit {
  Predictions predictions;
  Vector propensity;
  Scores scores;
};

// For blocked complete randomization. Folds must be formed independently
// of outcomes. Each fold and block represented in it needs both arms.
inline CrossFit cross_fit(const Sample& development, const Labels& fold, double penalty = .1) {
  auto design = detail::design(development);
  detail::require(fold.size() == development.size(), "targeting: need one fold label per row");
  for (auto& [id, g] : design.groups)
    for (auto i : g.rows)
      detail::require(fold[i] == fold[g.rows.front()], "targeting: cluster leaks across folds");
  std::set<Index> levels(fold.begin(), fold.end());
  detail::require(levels.size() >= 2, "targeting: need at least two folds");
  Predictions predictions(fold.size());
  Vector p(fold.size());
  for (auto level : levels) {
    Sample train, test;
    Labels at;
    for (Index i = 0; i < development.size(); ++i) {
      if (fold[i] == level) {
        test.push_back(development[i]);
        at.push_back(i);
      } else
        train.push_back(development[i]);
    }
    auto values = OutcomeModel(train, penalty).predict(roster(test));
    auto rates = assignment_probabilities(test);
    for (Index j = 0; j < at.size(); ++j) {
      predictions[at[j]] = values[j];
      p[at[j]] = rates[j];
    }
  }
  auto scores = augmented(development, predictions, p);
  return {std::move(predictions), std::move(p), std::move(scores)};
}
} // namespace economics::targeting
