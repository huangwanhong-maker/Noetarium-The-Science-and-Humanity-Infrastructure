// Peak water levels on a common time axis and vertical datum.
// No interpolation through missing observations or incomplete cycles.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace tides {
struct Level {
  double hour, prediction;
  std::optional<double> observed;
};
struct Peak {
  std::size_t index;
  double height;
};
struct Surge {
  Peak observed;
  bool boundary_peak;
  double skew;       // observed high minus predicted high
  double lag;        // time of observed high minus time of predicted high
  double at_high;    // residual sampled at the predicted high
  Peak max_residual; // maximum of simultaneous differences
};
struct Cycle {
  std::size_t begin, end; // indices of consecutive predicted lows, inclusive
  Peak predicted;
  bool gap, missing;
  std::optional<Surge> surge;
};
struct Record {
  std::vector<Cycle> cycles;
  std::size_t uncovered_samples; // prefixes and suffixes outside bracketed cycles
};

inline Record cycles(std::span<const Level> y, double max_gap) {
  if (!(std::isfinite(max_gap) && max_gap > 0)) throw std::invalid_argument("invalid tide gap limit");
  for (std::size_t i = 0; i < y.size(); ++i) {
    const auto& p = y[i];
    if (!std::isfinite(p.hour) || !std::isfinite(p.prediction) || (p.observed && !std::isfinite(*p.observed)) ||
        (i && p.hour <= y[i - 1].hour))
      throw std::invalid_argument("water levels require ordered finite samples");
  }
  Record result{{}, y.size()};
  std::vector<std::size_t> low;
  for (std::size_t i = 1; i + 1 < y.size();) {
    auto last = i;
    while (last + 1 < y.size() && y[last + 1].prediction == y[i].prediction)
      ++last;
    if (last + 1 < y.size() && y[i].prediction < y[i - 1].prediction && y[i].prediction < y[last + 1].prediction)
      low.push_back(i);
    i = last + 1;
  }
  if (low.size() >= 2) result.uncovered_samples = y.size() - (low.back() - low.front() + 1);
  for (std::size_t k = 1; k < low.size(); ++k) {
    const auto a = low[k - 1], b = low[k];
    Cycle c{a, b, {a, y[a].prediction}, false, false, {}};
    std::optional<Peak> observed, residual;
    for (std::size_t i = a; i <= b; ++i) {
      const auto& v = y[i];
      c.gap |= i > a && v.hour - y[i - 1].hour > max_gap;
      if (v.prediction > c.predicted.height) c.predicted = {i, v.prediction};
      if (!v.observed) {
        c.missing = true;
        continue;
      }
      const auto x = *v.observed;
      if (!observed || x > observed->height) observed = Peak{i, x};
      if (!residual || x - v.prediction > residual->height) residual = Peak{i, x - v.prediction};
    }
    if (!c.gap && !c.missing) {
      const auto h = c.predicted.index, o = observed->index;
      const auto skew = observed->height - c.predicted.height;
      const auto lag = y[o].hour - y[h].hour;
      const auto at = *y[h].observed - c.predicted.height;
      if (!std::isfinite(skew) || !std::isfinite(lag) || !std::isfinite(at) || !std::isfinite(residual->height))
        throw std::overflow_error("tide cycle contrast");
      const bool edge = *y[a].observed == observed->height || *y[b].observed == observed->height;
      c.surge = Surge{*observed, edge, skew, lag, at, *residual};
    }
    result.cycles.push_back(c);
  }
  return result;
}

// Weighted marginal distributions of predicted high waters and skew surges.
// Sparse witnesses preserve the caller's input order through their atom indices.
struct Atom {
  double value;
  double weight = 1;
};
struct Pairing {
  std::size_t tide, surge;
  double probability;
};
struct Extremum {
  double probability;
  std::vector<Pairing> joint;
};
struct Exposure {
  Extremum lower, upper;
  double independent;
  double independent_excess; // E[(tide + skew - threshold)_+] under independence
};

namespace surge_detail {
struct Point {
  std::size_t id;
  long double level, mass;
};
inline std::vector<Point> marginal(std::span<const Atom> input) {
  if (input.empty()) throw std::invalid_argument("empty peak distribution");
  std::vector<Point> result;
  long double total = 0;
  for (auto [x, w] : input) {
    if (!std::isfinite(x) || !(std::isfinite(w) && w > 0)) throw std::invalid_argument("peak value or weight");
    result.push_back({result.size(), x, w});
    total += w;
  }
  if (!std::isfinite(total)) throw std::overflow_error("sum of peak weights");
  for (auto& a : result)
    a.mass /= total;
  std::stable_sort(result.begin(), result.end(), [](auto& a, auto& b) { return a.level < b.level; });
  return result;
}
inline Extremum joint(std::vector<Point> x, std::vector<Point> y, double threshold, bool maximize) {
  // Pair the lowest remaining tide with the largest surge. For the upper
  // bound save scarce large surges if even the largest cannot clear the
  // threshold. For the lower bound reverse the preference, saving small tides.
  Extremum result{};
  long double total = 0;
  std::size_t i = 0, j = 0;
  while (i < x.size() && j < y.size()) {
    Point* a = &x[i];
    Point* b = &y.back();
    if (a->level + b->level > threshold) {
      if (!maximize) a = &x.back();
    } else {
      if (maximize) b = &y[j];
    }
    const auto mass = std::min(a->mass, b->mass);
    if (a->level + b->level > threshold) total += mass;
    result.joint.push_back({a->id, b->id, static_cast<double>(mass)});
    a->mass -= mass;
    b->mass -= mass;
    if (a->mass == 0) {
      if (a == &x[i])
        ++i;
      else
        x.pop_back();
    }
    if (b->mass == 0) {
      if (b == &y[j])
        ++j;
      else
        y.pop_back();
    }
  }
  result.probability = std::clamp(static_cast<double>(total), 0., 1.);
  return result;
}
} // namespace surge_detail

inline Exposure exposure(std::span<const Atom> tide, std::span<const Atom> surge, double threshold) {
  if (!std::isfinite(threshold)) throw std::invalid_argument("nonfinite water level threshold");
  const auto x = surge_detail::marginal(tide), y = surge_detail::marginal(surge);
  long double mass = 0, excess = 0, p = 0, mean = 0, previous = x.front().level;
  auto first = y.size();
  for (const auto& a : x) {
    excess += mass * (a.level - previous);
    previous = a.level;
    while (first && a.level + y[first - 1].level > threshold) {
      const auto& point = y[--first];
      mass += point.mass;
      excess += point.mass * (a.level + point.level - threshold);
    }
    p += mass * a.mass;
    mean += excess * a.mass;
  }
  if (!std::isfinite(static_cast<double>(mean))) throw std::overflow_error("unrepresentable excess water level");
  return {surge_detail::joint(x, y, threshold, false), surge_detail::joint(x, y, threshold, true),
          std::clamp(static_cast<double>(p), 0., 1.), static_cast<double>(mean)};
}
} // namespace tides
