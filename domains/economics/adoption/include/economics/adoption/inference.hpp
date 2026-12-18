// Joint inference for event contrasts. Independent assignment clusters,
// arbitrary dependence inside a cluster. See README for small-sample cautions.
#pragma once
#include "events.hpp"
#include <calx/random/stream.hpp>
#include <tyche/probability/distributions.hpp>

namespace economics::adoption {
enum class Multiplier { gaussian, rademacher };
struct InferenceOptions {
  double level = .95;
  std::size_t draws = 9999;
  std::uint64_t seed = 7919;
  Multiplier multiplier = Multiplier::gaussian;
  std::size_t min_per_arm = 2; // hard floor for every contributing cohort
};

struct Interval {
  double lower, upper;
};
struct Bands {
  double level = 0, critical = 0;
  bool fixed = false;
  std::vector<int> times;
  Series estimates, se;
  std::vector<Interval> pointwise, simultaneous;
  std::optional<double> pre_pvalue, pre_upper_bound;
  std::vector<Cluster> labels;
  calx::linalg::Rectangular cluster_scores; // rows correspond to labels
  calx::linalg::Matrix covariance;
  Series effective_clusters; // inverse concentration of squared cluster scores
  std::size_t min_treated_clusters = 0, min_control_clusters = 0;
};

namespace detail {
inline std::set<Cluster> active(const Study& s) {
  require(!s.events.empty(), "empty event study");
  std::set<Cluster> labels;
  for (const auto& event : s.events) {
    require(event.effect.score.size() == s.clusters.size() && !event.cells.empty(), "invalid event information");
    finite(event.effect.score);
    for (const auto& c : event.cells) {
      require(c.treated_weights.size() == s.clusters.size() && c.control_weights.size() == s.clusters.size(),
              "invalid weight vector");
      for (std::size_t i = 0; i < s.clusters.size(); ++i)
        if (c.treated_weights[i] > 0 || c.control_weights[i] > 0) labels.insert(s.clusters[i]);
    }
  }
  return labels;
}
inline Interval around(double value, double radius) { return {number(value - radius), number(value + radius)}; }
inline std::optional<double> maximum_pre(const std::vector<int>& t, const Series& b, const Series& se) {
  std::optional<double> value;
  for (std::size_t i = 0; i < t.size(); ++i)
    if (t[i] < -1) value = std::max(value.value_or(0.), number(std::abs(b[i] / se[i])));
  return value;
}
} // namespace detail

inline Bands simultaneous(const Study& study, InferenceOptions opt = {}) {
  using namespace detail;
  require(opt.level > 0 && opt.level < 1 && opt.min_per_arm >= 2, "invalid level or cluster floor");
  require(opt.multiplier == Multiplier::gaussian || opt.multiplier == Multiplier::rademacher, "unknown multiplier");
  require(opt.draws > 0 && opt.draws < Series{}.max_size(), "invalid draw count");
  auto rank = std::ceil(opt.level * static_cast<double>(opt.draws + 1));
  require(rank >= 1 && rank <= opt.draws, "insufficient draws for requested level");

  auto labels = active(study);
  auto g = labels.size(), n = study.events.size();
  if (g < 2) throw std::domain_error("adoption: too few independent clusters");
  require(n <= Series{}.max_size() / std::max(g, n), "covariance matrix too large");
  Bands r;
  r.level = opt.level;
  r.fixed = study.window.fixed;
  r.min_control_clusters = r.min_treated_clusters = g;
  r.labels.assign(labels.begin(), labels.end());
  r.cluster_scores = calx::linalg::Rectangular(g, n);
  r.covariance = calx::linalg::Matrix(n);
  auto& S = r.cluster_scores;
  std::map<Cluster, std::size_t> index;
  for (std::size_t i = 0; i < g; ++i)
    index[r.labels[i]] = i;
  for (std::size_t j = 0; j < n; ++j) {
    const auto& e = study.events[j];
    r.times.push_back(e.time);
    r.estimates.push_back(number(e.effect.value));
    for (const auto& c : e.cells) {
      r.min_treated_clusters = std::min(r.min_treated_clusters, c.support.treated_clusters);
      r.min_control_clusters = std::min(r.min_control_clusters, c.support.control_clusters);
    }
    for (std::size_t i = 0; i < study.clusters.size(); ++i) {
      if (e.effect.score[i] == 0) continue;
      auto it = index.find(study.clusters[i]);
      require(it != index.end(), "nonzero score outside support");
      S(it->second, j) = number(S(it->second, j) + e.effect.score[i]);
    }
  }
  if (std::min(r.min_treated_clusters, r.min_control_clusters) < opt.min_per_arm)
    throw std::domain_error("adoption: too few treated or comparison clusters within a cohort");
  double normal = tyche::probability::Normal{}.upper_quantile((1 - opt.level) / 2);
  double correction = static_cast<double>(g) / (g - 1);
  for (std::size_t j = 0; j < n; ++j) {
    for (std::size_t k = 0; k <= j; ++k) {
      long double sum = 0;
      for (std::size_t i = 0; i < g; ++i)
        sum += static_cast<long double>(S(i, j)) * S(i, k);
      r.covariance(j, k) = r.covariance(k, j) = number(correction * sum);
    }
    double scale = std::sqrt(r.covariance(j, j));
    if (!(scale > 0)) throw std::domain_error("adoption: zero cluster variance, cannot studentize");
    r.se.push_back(scale);
    r.pointwise.push_back(around(r.estimates[j], normal * scale));
    double h = 0;
    for (std::size_t i = 0; i < g; ++i) {
      double a = S(i, j) * std::sqrt(correction) / scale;
      h += a * a * a * a;
    }
    r.effective_clusters.push_back(number(1 / h));
  }

  // A cluster gets the same multiplier in every coordinate, even when it
  // serves as a comparison for one cohort and receives treatment in another.
  auto pre = maximum_pre(r.times, r.estimates, r.se);
  std::size_t exceed = 0;
  calx::random::Stream stream(opt.seed, 0, 0, 0);
  Series maxima(opt.draws), draw(n);
  for (double& m : maxima) {
    std::fill(draw.begin(), draw.end(), 0.);
    for (std::size_t i = 0; i < g; ++i) {
      double z = opt.multiplier == Multiplier::gaussian ? stream.normal() : stream.below(2) ? 1. : -1.;
      for (std::size_t j = 0; j < n; ++j)
        draw[j] += z * S(i, j) * std::sqrt(correction);
    }
    for (std::size_t j = 0; j < n; ++j)
      m = std::max(m, number(std::abs(draw[j] / r.se[j])));
    if (pre && *maximum_pre(r.times, draw, r.se) >= *pre) ++exceed;
  }
  auto critical = maxima.begin() + static_cast<std::ptrdiff_t>(rank - 1);
  std::nth_element(maxima.begin(), critical, maxima.end());
  r.critical = *critical;
  for (std::size_t i = 0; i < n; ++i) {
    double radius = number(r.critical * r.se[i]);
    r.simultaneous.push_back(around(r.estimates[i], radius));
    if (r.times[i] < -1)
      r.pre_upper_bound = std::max(r.pre_upper_bound.value_or(0.), number(std::abs(r.estimates[i]) + radius));
  }
  if (pre) r.pre_pvalue = static_cast<double>(1 + exceed) / (1 + opt.draws);
  return r;
}

struct ContrastInterval {
  double estimate, se;
  Interval pointwise;
};
inline ContrastInterval contrast_interval(const Bands& b, std::span<const double> coefficients) {
  auto n = b.estimates.size(), g = b.cluster_scores.rows;
  detail::require(n && n == coefficients.size() && g > 1 && b.cluster_scores.cols == n && g <= Series{}.max_size() / n &&
                      b.cluster_scores.a.size() == g * n && b.level > 0 && b.level < 1,
                  "invalid band information or contrast size");
  detail::finite(coefficients);
  double value = detail::inner(b.estimates, coefficients);
  double se = 0;
  for (std::size_t i = 0; i < g; ++i) {
    auto row = std::span(b.cluster_scores.a).subspan(i * n, n);
    se = std::hypot(se, detail::inner(row, coefficients));
  }
  se = detail::number(se * std::sqrt(static_cast<double>(g) / (g - 1)));
  double critical = tyche::probability::Normal{}.upper_quantile((1 - b.level) / 2);
  return {value, se, detail::around(value, critical * se)};
}

struct Deletion {
  Cluster cluster;
  Series estimates; // empty on support change or failed fit
  std::string failure;
};
struct InfluenceAudit {
  std::vector<Deletion> deleted;
  std::optional<Series> jackknife_se; // available only if every refit succeeds
};

inline InfluenceAudit omit_clusters(const Panel& p, Window window = {}, Design design = {}) {
  auto full = event_study(p, window, design);
  auto clusters = detail::active(full);
  if (clusters.size() < 2) throw std::domain_error("adoption: no cluster deletion available");
  InfluenceAudit audit;
  std::size_t n = full.events.size();
  Series mean(n);
  bool complete = true;
  for (auto id : clusters) {
    Panel reduced;
    for (const auto& u : p)
      if (u.cluster != id) reduced.push_back(u);
    Deletion row{id, {}, {}};
    try {
      auto fit = event_study(reduced, window, design);
      for (std::size_t j = 0; j < n; ++j) {
        auto& a = full.events[j].cells;
        auto& b = fit.events[j].cells;
        if (a.size() != b.size() ||
            !std::equal(a.begin(), a.end(), b.begin(), [](const auto& x, const auto& y) { return x.group == y.group; }))
          throw std::domain_error("adoption: cohort support changed on deletion");
        row.estimates.push_back(fit.events[j].effect.value);
      }
    } catch (const std::logic_error& e) {
      row.failure = e.what();
    } catch (const std::runtime_error& e) {
      row.failure = e.what();
    }
    if (row.failure.empty()) {
      for (std::size_t j = 0; j < n; ++j)
        mean[j] = detail::number(mean[j] + row.estimates[j] / clusters.size());
    } else {
      row.estimates.clear();
      complete = false;
    }
    audit.deleted.push_back(std::move(row));
  }
  if (complete) {
    Series se(n);
    for (const auto& row : audit.deleted)
      for (std::size_t j = 0; j < n; ++j)
        se[j] = std::hypot(se[j], row.estimates[j] - mean[j]);
    for (auto& s : se)
      s = detail::number(s * std::sqrt(1. - 1. / clusters.size()));
    audit.jackknife_se = std::move(se);
  }
  return audit;
}

} // namespace economics::adoption
