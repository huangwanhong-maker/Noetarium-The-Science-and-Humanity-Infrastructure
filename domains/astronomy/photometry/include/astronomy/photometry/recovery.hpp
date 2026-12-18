// Blind peak search and diagnostics for one injection per independent image pair.
#pragma once

#include "difference.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace astronomy::photometry {

struct Search {
  double minimum_sigma = 5;
  std::size_t margin = 1;
};

struct Candidate {
  Pixel position;
  Estimate flux;
  double family_bound; // Bonferroni bound over every tested position, both signs.
};

namespace detail {
inline void check_search(Shape shape, const Difference& maps, Search search) {
  const auto n = shape.size();
  detail::positive(search.minimum_sigma);
  if (!search.margin || search.margin > (std::min(shape.width, shape.height) - 1) / 2)
    throw std::invalid_argument("photometry: empty search or missing border");
  check(maps.flux, n);
  check(maps.error, n);
  check(maps.significance, n);
  for (double e : maps.error)
    positive(e);
}
} // namespace detail

// Both signs. A tie goes to the smaller row-major label. Border scores count
// as neighbors but cannot be candidates.
inline std::vector<Candidate> peaks(Shape shape, const Difference& maps, Search search = {}) {
  detail::check_search(shape, maps, search);
  const auto m = search.margin;
  const auto tests = (shape.width - 2 * m) * (shape.height - 2 * m);
  std::vector<Candidate> found;
  for (auto y = m; y < shape.height - m; ++y)
    for (auto x = m; x < shape.width - m; ++x) {
      const auto i = y * shape.width + x;
      const double z = std::abs(maps.significance[i]);
      if (z < search.minimum_sigma) continue;
      bool keep = true;
      for (auto r = y - 1; r <= y + 1; ++r)
        for (auto c = x - 1; c <= x + 1; ++c) {
          const auto j = r * shape.width + c;
          const double w = std::abs(maps.significance[j]);
          if (w > z || (w == z && j < i)) keep = false;
        }
      if (keep)
        found.push_back({{x, y}, {maps.flux[i], maps.error[i]}, std::min(1., tests * std::erfc(z / std::numbers::sqrt2))});
    }
  std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) {
    return std::abs(a.flux.significance()) > std::abs(b.flux.significance());
  });
  return found;
}

struct Trial {
  double forced_pull; // (estimate-truth)/standard error at the injected position
  std::optional<Candidate> match;
  double separation = missing;
  double selected_amplitude_pull = missing; // measured at the detection position
};

// One artificial change per pair, matched by sign and distance. For multiple
// simultaneous changes use a one-to-one association rule outside this helper.
inline Trial evaluate(Shape shape, const Difference& maps, Search search, Pixel position, double truth,
                      double radius = 1) {
  if (!(std::isfinite(truth) && truth != 0 && radius >= 0 && std::isfinite(radius)))
    throw std::invalid_argument("photometry: invalid trial input");
  const auto index = shape.index(position);
  const auto found = peaks(shape, maps, search);
  if (position.x < search.margin || position.y < search.margin || position.x >= shape.width - search.margin ||
      position.y >= shape.height - search.margin)
    throw std::invalid_argument("photometry: injection outside search");
  Trial trial{(maps.flux[index] - truth) / maps.error[index], std::nullopt};
  for (const auto& c : found) {
    if ((truth > 0) != (c.flux.value > 0)) continue;
    const double distance = std::hypot(double(position.x) - c.position.x, double(position.y) - c.position.y);
    if (distance <= radius && (!trial.match || distance < trial.separation)) {
      trial.match = c;
      trial.separation = distance;
      trial.selected_amplitude_pull = (std::abs(c.flux.value) - std::abs(truth)) / c.flux.error;
    }
  }
  return trial;
}

struct Fraction {
  std::size_t successes, trials;
  double value, lower, upper;
};

// Wilson score interval, default central probability 95% in the normal approximation.
inline Fraction fraction(std::size_t successes, std::size_t trials, double z = 1.959963984540054) {
  if (!trials || successes > trials || !(z > 0 && std::isfinite(z * z)))
    throw std::invalid_argument("photometry: invalid binomial sample");
  const double n = double(trials), p = successes / n, d = 1 + z * z / n;
  const double center = (p + z * z / (2 * n)) / d;
  const double half = (z / d) * std::sqrt((p * (1 - p) + z * z / (4 * n)) / n);
  return {successes, trials, p, successes ? std::max(0., center - half) : 0.,
          successes < trials ? std::min(1., center + half) : 1.};
}

struct Recovery {
  Fraction recovered, coverage95;
  double mean_forced_pull, rms_forced_pull, mean_selected_amplitude_pull, mean_separation;
};
inline Recovery summarize(std::span<const Trial> trials) {
  std::size_t count = 0, covered = 0;
  long double sum = 0, squares = 0, selected = 0, distance = 0;
  for (const auto& t : trials) {
    if (!std::isfinite(t.forced_pull)) throw std::invalid_argument("photometry: invalid forced pull");
    covered += std::abs(t.forced_pull) <= 1.959963984540054;
    sum += t.forced_pull;
    squares += static_cast<long double>(t.forced_pull) * t.forced_pull;
    if (t.match) {
      if (!(std::isfinite(t.selected_amplitude_pull) && t.separation >= 0 && std::isfinite(t.separation)))
        throw std::invalid_argument("photometry: invalid detection");
      ++count;
      selected += t.selected_amplitude_pull;
      distance += t.separation;
    }
  }
  const auto n = trials.size();
  return {fraction(count, n),
          fraction(covered, n),
          double(sum / n),
          double(std::sqrt(squares / n)),
          count ? double(selected / count) : missing,
          count ? double(distance / count) : missing};
}
} // namespace astronomy::photometry
