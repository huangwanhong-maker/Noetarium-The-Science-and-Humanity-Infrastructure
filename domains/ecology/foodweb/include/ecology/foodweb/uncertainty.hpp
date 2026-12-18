// Extremal diet-weighted trophic levels for independent interval bounds
// on the prey shares of each consumer. The returned matrices are witnesses.
// See README.md for transience, approximation error and limitations.
#pragma once

#include <ecology/foodweb/network.hpp>

#include <utility>

namespace ecology::foodweb {

struct DietBounds {
  Matrix lower, upper; // (consumer,prey), structural basal rows all zero
};

struct Endpoint {
  Matrix diet;
  Vector level;
  double residual = 0; // infinity norm of the Bellman residual
  std::size_t iterations = 0;
};

struct Envelope {
  Endpoint minimum, maximum;
};

namespace detail {
inline std::vector<char> validate_bounds(const DietBounds& d) {
  validate(d.lower);
  validate(d.upper);
  const auto n = d.lower.n;
  require(d.upper.n == n, "foodweb: incompatible diet bounds");
  std::vector<char> basal(n);
  constexpr double roundoff = 1e-13;
  for (std::size_t i = 0; i < n; ++i) {
    double lo = 0, hi = 0;
    for (std::size_t j = 0; j < n; ++j) {
      require(d.lower(i, j) <= d.upper(i, j) && d.upper(i, j) <= 1, "foodweb: invalid share interval");
      lo += d.lower(i, j);
      hi += d.upper(i, j);
    }
    if (hi == 0)
      basal[i] = 1;
    else
      require(lo <= 1 + roundoff && hi >= 1 - roundoff, "foodweb: diet intervals incompatible with unit sum");
  }

  // Iteratively add rows that must put some mass on the accepted set.
  // Any remaining set could support a closed nonbasal class under an
  // admissible choice of the rows, so a finite maximum cannot be assumed.
  auto accepted = basal;
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t i = 0; i < n; ++i)
      if (!accepted[i]) {
        double forced = 0, capacity = 0;
        for (std::size_t j = 0; j < n; ++j) {
          if (accepted[j])
            forced += d.lower(i, j);
          else
            capacity += d.upper(i, j);
        }
        if (forced > 0 || capacity < 1 - roundoff) {
          accepted[i] = 1;
          changed = true;
        }
      }
  }
  require(std::all_of(accepted.begin(), accepted.end(), [](char x) { return x; }),
          "foodweb: bounds admit or nearly admit a closed nonbasal class");
  return basal;
}

inline Matrix greedy(const DietBounds& d, const std::vector<char>& basal, const Vector& h, bool maximize) {
  const auto n = h.size();
  std::vector<std::size_t> order(n);
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::stable_sort(order.begin(), order.end(), [&](auto i, auto j) { return maximize ? h[i] > h[j] : h[i] < h[j]; });
  auto p = d.lower;
  for (std::size_t i = 0; i < n; ++i)
    if (!basal[i]) {
      double remaining = 1;
      for (std::size_t j = 0; j < n; ++j)
        remaining -= p(i, j);
      for (auto j : order)
        if (remaining > 0) {
          const auto add = std::min(remaining, d.upper(i, j) - p(i, j));
          p(i, j) += add;
          remaining -= add;
        }
      if (std::abs(remaining) > 2e-13) throw std::runtime_error("foodweb: unresolved diet simplex");
    }
  return p;
}

inline Endpoint optimize(const DietBounds& d, const std::vector<char>& basal, bool maximize, double tolerance,
                         std::size_t limit) {
  const auto n = basal.size();
  const Vector one(n, 1);
  auto p = greedy(d, basal, one, maximize);
  for (std::size_t it = 0; it < limit; ++it) {
    auto h = calx::linalg::solve(Matrix::identity(n) - p, one);
    for (double v : h)
      if (checked(v) < 1 - 1e-10) throw std::runtime_error("foodweb: unresolved trophic extremum");
    auto next = greedy(d, basal, h, maximize);
    const auto expected = calx::linalg::multiply(next, h);
    double residual = 0;
    for (std::size_t i = 0; i < n; ++i)
      residual = std::max(residual, std::abs(checked(1 + expected[i] - h[i])));
    if (residual <= tolerance) {
      // A tiny Bellman residual alone may conceal an almost closed
      // class. Check that the computed policy reaches a basal node.
      visits(p, Vector(basal.begin(), basal.end()));
      return {std::move(p), std::move(h), residual, it + 1};
    }
    p = std::move(next);
  }
  throw std::runtime_error("foodweb: diet policy iteration did not converge");
}
} // namespace detail

inline Envelope trophic_envelope(const DietBounds& d, double tolerance = 1e-11, std::size_t max_iterations = 200) {
  detail::require(std::isfinite(tolerance) && tolerance > 0 && tolerance < 1 && max_iterations > 0,
                  "foodweb: invalid iteration settings");
  const auto basal = detail::validate_bounds(d);
  return {detail::optimize(d, basal, false, tolerance, max_iterations),
          detail::optimize(d, basal, true, tolerance, max_iterations)};
}
} // namespace ecology::foodweb
