#pragma once

#include <social_provision/overlap/laws.hpp>

namespace social_provision::overlap {

// The common population has unit mass in joint, with the earlier pattern
// indexing rows. Departures and arrivals are fractions of their own waves.
// first and last are full cross-sections, including those unmatched groups.
struct TransitionPlan {
  double value;
  Values joint, departures, arrivals, first, last;
};
struct TransitionBounds {
  TransitionPlan lower, upper;
  double width() const { return upper.value - lower.value; }
};

class Mobility {
  Laws first_, last_;
  double before_, after_;
  std::vector<Moment> paired_;

  void check(const Values& score) const {
    if (score.size() != patterns() * patterns() || !std::ranges::all_of(score, [](double v) { return v >= -1 && v <= 1; }))
      throw std::invalid_argument("one score in [-1,1] per ordered pattern pair");
  }

  TransitionPlan optimize(const Values& score, double sign) const {
    const std::size_t n = patterns(), k = n * n;
    const std::size_t left = k, right = left + (before_ < 1 ? n : 0), length = right + (after_ < 1 ? n : 0);
    Values cost(length);
    for (std::size_t j = 0; j < k; ++j)
      cost[j] = sign * score[j];
    detail::Program lp(std::move(cost));
    auto block = [&](std::size_t start, std::size_t size, double total) {
      auto x = lp.row();
      std::fill_n(x.begin() + start, size, 1.);
      lp.eq(std::move(x), total);
    };
    block(0, k, 1);
    if (before_ < 1) block(left, n, 1 - before_);
    if (after_ < 1) block(right, n, 1 - after_);
    auto constrain = [&](Values row, const Moment& m) {
      if (m.low == m.high)
        lp.eq(std::move(row), m.low);
      else {
        lp.le(row, m.high);
        for (auto& x : row)
          x = -x;
        lp.le(std::move(row), -m.low);
      }
    };
    auto wave = [&](const Laws& population, bool first, double share, std::size_t offset) {
      for (const auto& report : population.reports()) {
        auto row = lp.row();
        for (std::size_t t = 0; t < k; ++t)
          row[t] = share * report.score[first ? t / n : t % n];
        if (share < 1) std::copy(report.score.begin(), report.score.end(), row.begin() + offset);
        constrain(std::move(row), report);
      }
    };
    wave(first_, true, before_, left);
    wave(last_, false, after_, right);
    for (const auto& report : paired_) {
      auto row = lp.row();
      std::copy(report.score.begin(), report.score.end(), row.begin());
      constrain(std::move(row), report);
    }
    auto x = lp.solve().x;
    TransitionPlan plan{0, Values(x.begin(), x.begin() + k), Values(n), Values(n), {}, {}};
    if (before_ < 1) std::copy_n(x.begin() + left, n, plan.departures.begin());
    if (after_ < 1) std::copy_n(x.begin() + right, n, plan.arrivals.begin());
    plan.first = plan.departures;
    plan.last = plan.arrivals;
    for (std::size_t t = 0; t < k; ++t) {
      plan.first[t / n] += before_ * plan.joint[t];
      plan.last[t % n] += after_ * plan.joint[t];
    }
    if (!first_.accepts(plan.first, 2e-8) || !last_.accepts(plan.last, 2e-8))
      throw std::runtime_error("invalid cross-sectional mass");
    plan.value = mean(plan.joint, score);
    return plan;
  }

public:
  // The same people can constitute different fractions of successive populations.
  Mobility(Laws first, Laws last, double share_before = 1, double share_after = 1)
      : first_(std::move(first)), last_(std::move(last)), before_(share_before), after_(share_after) {
    if (first_.dimensions() != last_.dimensions() || first_.dimensions() > 6)
      throw std::invalid_argument("one to six aligned dimensions required");
    if (!(before_ > 0 && before_ <= 1 && after_ > 0 && after_ <= 1))
      throw std::invalid_argument("positive retained fractions required");
  }
  Mask patterns() const { return first_.size(); }

  template <class F> Values score(F compute) const {
    Values v;
    v.reserve(patterns() * patterns());
    for (Mask i = 0; i < patterns(); ++i)
      for (Mask j = 0; j < patterns(); ++j)
        v.push_back(compute(i, j));
    check(v);
    return v;
  }

  // Optional evidence about transitions AMONG THE RETAINED, e.g. from a linked subsample.
  void observe(Values score, double low, double high) {
    check(score);
    if (!(low >= -1 && low <= high && high <= 1)) throw std::invalid_argument("paired report bounds");
    if (paired_.size() >= 128) throw std::length_error("too many paired reports");
    paired_.push_back({std::move(score), low, high});
  }
  TransitionBounds bounds(const Values& score) const {
    check(score);
    return {optimize(score, 1), optimize(score, -1)};
  }
};
// Maximize the mass of a single unchanged pattern distribution shared
// by every wave. A residual distribution for each date completes the reports.
// This only couples identical patterns, so it needs no Cartesian product.
struct CommonProfiles {
  double fraction;
  Values common;
  std::vector<Values> populations;
};

inline CommonProfiles common_profiles(const std::vector<Laws>& waves) {
  if (waves.size() < 2 || waves.size() > 32) throw std::invalid_argument("two to 32 cross-sections required");
  const std::size_t n = waves.front().size();
  std::size_t rows = waves.size();
  for (const auto& pop : waves) {
    if (pop.size() != n) throw std::invalid_argument("different profile dimensions");
    for (const auto& r : pop.reports())
      rows += 1 + (r.low != r.high);
  }
  const auto width = n * (1 + waves.size());
  if (rows > 512 || width > 8192 || rows * width > 2'000'000)
    throw std::length_error("common profile problem too large for dense solver");
  Values cost(width);
  std::fill_n(cost.begin(), n, -1.);
  detail::Program lp(std::move(cost));
  for (std::size_t w = 0; w < waves.size(); ++w) {
    auto pair = [&](const Values& score) {
      auto x = lp.row();
      std::copy(score.begin(), score.end(), x.begin());
      std::copy(score.begin(), score.end(), x.begin() + (w + 1) * n);
      return x;
    };
    lp.eq(pair(Values(n, 1.)), 1);
    for (const auto& r : waves[w].reports()) {
      auto row = pair(r.score);
      if (r.high == r.low)
        lp.eq(std::move(row), r.low);
      else {
        lp.le(row, r.high);
        for (auto& v : row)
          v = -v;
        lp.le(std::move(row), -r.low);
      }
    }
  }
  auto x = lp.solve().x;
  CommonProfiles out{0, Values(x.begin(), x.begin() + n), {}};
  out.fraction = std::accumulate(out.common.begin(), out.common.end(), 0.);
  Values envelope(n, 1.);
  for (std::size_t w = 0; w < waves.size(); ++w) {
    auto& p = out.populations.emplace_back(out.common);
    for (std::size_t j = 0; j < n; ++j) {
      p[j] += x[(w + 1) * n + j];
      envelope[j] = std::min(envelope[j], p[j]);
    }
    if (!waves[w].accepts(p, 2e-8)) throw std::runtime_error("invalid common profile witness");
  }
  // Otherwise another amount could move from every residual to the common block.
  for (std::size_t j = 0; j < n; ++j)
    if (std::abs(envelope[j] - out.common[j]) > 2e-8) throw std::runtime_error("unused common mass");
  return out;
}

} // namespace social_provision::overlap
