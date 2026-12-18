// Signed storage increments from measured areas and elevations. One m of
// height over one km² equals one million m³ (one hm³).
#pragma once
#include "observations.hpp"

namespace geography::altimetry {
struct Change {
  double volume;
  std::vector<double> gradient;
  // Independent error scales plus arbitrary columns of a covariance
  // factor. One mode can load several measurements with either sign.
  double standard_error(std::span<const double> independent, std::span<const std::vector<double>> modes = {}) const {
    detail::require(independent.size() == gradient.size(), "altimetry: missing error scales");
    long double sd = 0;
    for (std::size_t k = 0; k < gradient.size(); ++k) {
      detail::require(detail::nonnegative(independent[k]), "altimetry: invalid independent error");
      sd = std::hypot(sd, static_cast<long double>(gradient[k]) * independent[k]);
    }
    for (const auto& mode : modes) {
      detail::require(mode.size() == gradient.size(), "altimetry: error factor dimension");
      long double component = 0;
      for (std::size_t k = 0; k < gradient.size(); ++k) {
        detail::require(std::isfinite(mode[k]), "altimetry: invalid common error");
        component += static_cast<long double>(gradient[k]) * mode[k];
      }
      sd = std::hypot(sd, component);
    }
    return detail::checked(sd);
  }
};

enum class Shape { linear_area, linear_radius };
struct TwoPoint {
  Change estimate; // gradient order h0, h1, A0, A1
  bool ordered;
};
inline TwoPoint two_point(double h0, double h1, double a0, double a1, Shape shape = Shape::linear_area) {
  detail::require(std::isfinite(h0) && std::isfinite(h1) && detail::positive(a0) && detail::positive(a1) &&
                      (shape == Shape::linear_area || shape == Shape::linear_radius),
                  "altimetry: invalid endpoint geometry");
  const auto d = static_cast<long double>(h1) - h0;
  long double avg = std::midpoint(a0, a1), g0 = d / 2, g1 = d / 2;
  if (shape == Shape::linear_radius) {
    auto r0 = std::sqrt(static_cast<long double>(a0)), r1 = std::sqrt(static_cast<long double>(a1));
    avg = (static_cast<long double>(a0) + a1 + r0 * r1) / 3;
    g0 = d * (1 + r1 / (2 * r0)) / 3;
    g1 = d * (1 + r0 / (2 * r1)) / 3;
  }
  const auto slope = detail::checked(avg);
  const bool ordered = h1 > h0 ? a1 >= a0 : h1 < h0 ? a1 <= a0 : a1 == a0;
  return {{detail::checked(d * avg), {-slope, slope, detail::checked(g0), detail::checked(g1)}}, ordered};
}

// The two projections share the same calibration. Subtract the covariance
// twice, including an unseen track's uncertainty if the track repeats.
inline double difference_sd(const Calibration& model, const Observation& a, const Observation& b) {
  detail::require(detail::key(a) != detail::key(b), "altimetry: duplicate overflight");
  predict(model, a);
  predict(model, b);
  const auto x = model.effect(a.track), y = model.effect(b.track);
  const auto slope = x.remaining - y.remaining;
  long double variance = static_cast<long double>(slope) * slope * model.variance;
  if (a.track != b.track) variance += static_cast<long double>(x.variance) + y.variance;
  for (auto p : {a, b}) {
    auto sigma = detail::sigma(model.noise, p.height_sd, 0);
    variance += static_cast<long double>(sigma) * sigma;
  }
  return detail::checked(std::sqrt(variance));
}

struct Survey {
  double height, area, area_sd;
};
struct Knot {
  double height, area, volume;
}; // volume relative to lowest level
struct Integrated {
  Change estimate;     // h0, h1, all areas in input order, all unique sorted knot heights
  double lower, upper; // sharp range over monotone interpolation of fitted knot areas
};

class Hypsometry {
  struct Block {
    std::size_t first, last;
    long double weight, total;
    long double mean() const { return total / weight; }
  };
  std::vector<Knot> knots_;
  std::vector<std::size_t> owner_, pool_;
  std::vector<long double> weights_;
  std::size_t count_ = 0;

  std::size_t segment(double h) const {
    detail::require(contains(h), "altimetry: height outside surveyed support");
    auto i =
        std::upper_bound(knots_.begin(), knots_.end(), h, [](double value, const Knot& k) { return value < k.height; });
    return std::min(static_cast<std::size_t>(i - knots_.begin() - 1), knots_.size() - 2);
  }

public:
  // Minimize sum ((A_i - F(h_i))/sd_i)^2 over nondecreasing F. Equal
  // elevations share one knot before pooling adjacent violations.
  explicit Hypsometry(std::span<const Survey> sample) {
    detail::require(sample.size() >= 2, "altimetry: need more than one area");
    std::vector<std::size_t> order(sample.size());
    std::iota(order.begin(), order.end(), 0);
    weights_.resize(sample.size());
    owner_.resize(sample.size());
    for (auto i : order) {
      const auto& s = sample[i];
      detail::require(std::isfinite(s.height) && detail::positive(s.area) && detail::positive(s.area_sd),
                      "altimetry: invalid survey");
      weights_[i] = 1.L / s.area_sd / s.area_sd;
      detail::require(weights_[i] > 0 && std::isfinite(weights_[i]), "altimetry: unstable survey weights");
    }
    std::stable_sort(order.begin(), order.end(), [&](auto i, auto j) { return sample[i].height < sample[j].height; });
    std::vector<Block> blocks;
    for (auto i : order) {
      auto s = sample[i];
      if (knots_.empty() || knots_.back().height != s.height) {
        blocks.push_back({knots_.size(), knots_.size(), 0, 0});
        knots_.push_back({s.height, 0, 0});
      }
      owner_[i] = knots_.size() - 1;
      blocks.back().weight += weights_[i];
      blocks.back().total += weights_[i] * s.area;
    }
    detail::require(knots_.size() >= 2, "altimetry: one distinct survey elevation");
    std::vector<Block> stack;
    for (auto block : blocks) {
      while (!stack.empty() && stack.back().mean() >= block.mean()) {
        block.first = stack.back().first;
        block.total += stack.back().total;
        block.weight += stack.back().weight;
        stack.pop_back();
      }
      stack.push_back(block);
    }
    count_ = stack.size();
    pool_.resize(knots_.size());
    for (std::size_t i = 0; i < count_; ++i) {
      for (std::size_t k = stack[i].first; k <= stack[i].last; ++k) {
        pool_[k] = i;
        knots_[k].area = detail::checked(stack[i].mean());
      }
    }
    for (auto i : order)
      weights_[i] /= stack[pool_[owner_[i]]].weight;
    for (std::size_t i = 1; i < knots_.size(); ++i) {
      const auto& l = knots_[i - 1];
      auto& r = knots_[i];
      r.volume =
          detail::checked(l.volume + (static_cast<long double>(r.height) - l.height) * std::midpoint(l.area, r.area));
      detail::require(r.volume > l.volume, "altimetry: unresolved change in volume");
    }
  }
  std::size_t pools() const { return count_; }
  const std::vector<Knot>& knots() const { return knots_; }
  bool contains(double h) const { return !knots_.empty() && h >= knots_.front().height && h <= knots_.back().height; }
  double area(double h) const {
    const auto j = segment(h);
    const auto& l = knots_[j];
    const auto& r = knots_[j + 1];
    const auto u = (static_cast<long double>(h) - l.height) / (static_cast<long double>(r.height) - l.height);
    return detail::checked((1 - u) * l.area + u * r.area);
  }
  // Inverse of volume relative to the lowest surveyed level. Use the
  // conjugate form of the quadratic root, also valid on area plateaus.
  double height(double volume) const {
    detail::require(!knots_.empty() && volume >= 0 && volume <= knots_.back().volume, "altimetry: volume outside survey");
    auto r = std::lower_bound(knots_.begin(), knots_.end(), volume, [](const Knot& k, double v) { return k.volume < v; });
    if (r->volume == volume) return r->height;
    const auto& l = *(r - 1);
    const auto slope = (static_cast<long double>(r->area) - l.area) / (static_cast<long double>(r->height) - l.height);
    const auto d = static_cast<long double>(volume) - l.volume;
    const auto root = std::sqrt(static_cast<long double>(l.area) * l.area + 2 * slope * d);
    return detail::checked(l.height + 2 * d / (l.area + root));
  }

  // Integrate linear basis functions only over intersected segments. Their
  // negatives times the local slope are sensitivities to knot translation.
  Integrated change(double h0, double h1) const {
    const bool reverse = h1 < h0;
    const auto [lo, hi] = std::minmax(h0, h1);
    const auto left = segment(lo), right = segment(hi);
    const int sign = reverse ? -1 : 1;
    const auto n = weights_.size();
    std::vector<double> grad(2 + n + knots_.size());
    grad[0] = -area(h0);
    grad[1] = area(h1);
    std::vector<long double> pooled(count_), shift(knots_.size());
    long double total = 0, lower = 0, upper = 0;
    for (std::size_t j = left; j <= right; ++j) {
      const auto& a = knots_[j];
      const auto& b = knots_[j + 1];
      const long double begin = std::max(lo, a.height), end = std::min(hi, b.height);
      const auto d = end - begin;
      if (d <= 0) continue;
      const auto length = static_cast<long double>(b.height) - a.height;
      const auto slope = (static_cast<long double>(b.area) - a.area) / length;
      const auto mid = std::midpoint(begin, end);
      const auto p = d * (b.height - mid) / length, q = d * (mid - a.height) / length;
      pooled[pool_[j]] += p;
      pooled[pool_[j + 1]] += q;
      shift[j] -= slope * p;
      shift[j + 1] -= slope * q;
      total += p * a.area + q * b.area;
      lower += d * a.area;
      upper += d * b.area;
    }
    for (std::size_t i = 0; i < n; ++i)
      grad[2 + i] = detail::checked(sign * weights_[i] * pooled[pool_[owner_[i]]]);
    for (std::size_t j = 0; j < knots_.size(); ++j)
      grad[2 + n + j] = detail::checked(sign * shift[j]);
    return {{detail::checked(sign * total), std::move(grad)},
            detail::checked(reverse ? -upper : lower),
            detail::checked(reverse ? -lower : upper)};
  }
};
} // namespace geography::altimetry
