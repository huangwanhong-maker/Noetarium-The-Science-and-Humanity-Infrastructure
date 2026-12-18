// Binned activity, censored events and conditional mean profiles.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace klimax::criticality::bursts {
using Mass = std::uint64_t;
using Series = std::vector<std::optional<Mass>>;

struct Binning {
  std::size_t width = 1, offset = 0;
  Mass minimum = 1;
};
namespace detail {
inline Mass add(Mass a, Mass b) {
  if (b > std::numeric_limits<Mass>::max() - a) throw std::overflow_error("burst mass overflow");
  return a + b;
}
} // namespace detail

struct Event {
  std::size_t start; // original series index
  bool left_censored, right_censored;
  std::vector<Mass> bins;
  bool complete() const { return !left_censored && !right_censored; }
  std::size_t duration() const { return bins.size(); }
  Mass size() const {
    Mass total = 0;
    for (auto v : bins)
      total = detail::add(total, v);
    return total;
  }
};

struct Catalogue {
  std::size_t measured_bins = 0, missing_bins = 0, unused_samples = 0;
  std::vector<Event> events;
  std::vector<Mass> sizes() const {
    std::vector<Mass> result;
    for (const auto& e : events)
      if (e.complete()) result.push_back(e.size());
    return result;
  }
  std::vector<Mass> durations() const {
    std::vector<Mass> result;
    for (const auto& e : events)
      if (e.complete()) result.push_back(e.duration());
    return result;
  }
};

inline Catalogue extract(std::span<const std::optional<Mass>> series, Binning b = {}) {
  if (!b.width || b.offset >= b.width || !b.minimum) throw std::invalid_argument("invalid event binning");
  Catalogue result;
  bool known_dry = false, active = false;
  std::size_t start = std::min(b.offset, series.size());
  result.unused_samples = start + (series.size() - start) % b.width;
  for (std::size_t i = start; b.width <= series.size() - i; i += b.width) {
    auto block = series.subspan(i, b.width);
    if (std::find(block.begin(), block.end(), std::nullopt) != block.end()) {
      ++result.missing_bins;
      active = known_dry = false;
      continue;
    }
    Mass total = 0;
    for (auto v : block)
      total = detail::add(total, *v);
    ++result.measured_bins;
    if (total < b.minimum) {
      if (active) result.events.back().right_censored = false;
      active = false;
      known_dry = true;
    } else {
      if (!active) result.events.push_back({i, !known_dry, true, {}});
      result.events.back().bins.push_back(total);
      known_dry = false;
      active = true;
    }
  }
  return result;
}

struct Profile {
  std::size_t duration, events;
  double mean_size;
  std::vector<double> shape; // average activity divided by its phase mean
};

struct Collapse {
  std::vector<Profile> profiles;
  double exponent; // fitted log mean size vs log duration
  double log_prefactor;
  std::vector<double> mean_shape;
  double shape_rms;
  double log_size_rms;
};

// Integrate bin mass over overlapping intervals in phase. Each profile
// represents the shape of the conditional mean, not a mean of unit events.
inline Collapse collapse(std::span<const Event> events, std::size_t phases, std::size_t shortest, std::size_t longest,
                         std::size_t minimum_events = 1) {
  if (phases < 2 || shortest < 1 || longest < shortest || !minimum_events)
    throw std::invalid_argument("invalid profile settings");
  struct Sample {
    std::size_t count = 0;
    std::vector<long double> sum;
  };
  std::map<std::size_t, Sample> groups;
  for (const auto& e : events)
    if (e.complete() && e.duration() >= shortest && e.duration() <= longest) {
      const auto n = e.duration();
      if (n > std::numeric_limits<std::size_t>::max() / phases) throw std::length_error("phase grid overflow");
      auto& group = groups[n];
      ++group.count;
      group.sum.resize(n);
      for (std::size_t i = 0; i < n; ++i) {
        if (!e.bins[i]) throw std::invalid_argument("empty active bin");
        group.sum[i] += e.bins[i];
      }
    }
  Collapse out{};
  out.mean_shape.resize(phases);
  long double mean_t = 0, mean_s = 0;
  for (const auto& [n, g] : groups)
    if (g.count >= minimum_events) {
      const auto mass = std::accumulate(g.sum.begin(), g.sum.end(), 0.L);
      Profile p{n, g.count, double(mass / g.count), std::vector<double>(phases)};
      std::size_t t = 0, j = 0, edge = 0;
      while (t < n && j < phases) {
        auto right = std::min((t + 1) * phases, (j + 1) * n);
        p.shape[j] += double((right - edge) * g.sum[t] / mass);
        edge = right;
        if (edge == (t + 1) * phases) ++t;
        if (edge == (j + 1) * n) ++j;
      }
      for (std::size_t k = 0; k < phases; ++k)
        out.mean_shape[k] += p.shape[k];
      mean_t += std::log(double(n));
      mean_s += std::log(p.mean_size);
      out.profiles.push_back(std::move(p));
    }
  const auto count = out.profiles.size();
  if (count < 2) throw std::invalid_argument("need two populated durations");
  mean_t /= count;
  mean_s /= count;
  for (auto& v : out.mean_shape)
    v /= count;
  long double cross = 0, scatter = 0;
  for (const auto& p : out.profiles) {
    auto t = std::log(double(p.duration)) - mean_t;
    cross += t * (std::log(p.mean_size) - mean_s);
    scatter += t * t;
  }
  out.exponent = double(cross / scatter);
  out.log_prefactor = double(mean_s - out.exponent * mean_t);
  long double shape = 0, sizes = 0;
  for (const auto& p : out.profiles) {
    const auto d = std::log(p.mean_size) - out.log_prefactor - out.exponent * std::log(double(p.duration));
    sizes += d * d;
    for (std::size_t j = 0; j < phases; ++j) {
      const auto error = p.shape[j] - out.mean_shape[j];
      shape += error * error;
    }
  }
  out.shape_rms = std::sqrt(double(shape / count / phases));
  out.log_size_rms = std::sqrt(double(sizes / count));
  return out;
}

} // namespace klimax::criticality::bursts
