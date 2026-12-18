// Bounded profiling of additive whole-fringe errors on already unwrapped
// observations. Input spatial phase unwrapping precedes this network diagnostic.
#pragma once

#include <geography/deformation/network.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace geography::deformation {

struct Slip {
  std::size_t pair;
  int fringes; // observed excess in cycles, to be subtracted
  bool operator==(const Slip&) const = default;
};

struct Hypothesis {
  std::vector<Slip> excess;
  double chi_square;
};

struct SearchOptions {
  int max_cycles = 1; // per selected pair
  std::size_t max_changed = 1;
  std::size_t budget = 50000; // all hypotheses including zero
  double tie_tolerance = 1e-10;
};

struct Ambiguity {
  Hypothesis best;
  std::optional<Hypothesis> alternative; // best distinct cycle signature
  std::size_t evaluated;
  std::size_t aliases; // including best itself
  std::size_t tied;    // all competing hypotheses within tolerance, including aliases
  bool unique() const { return tied == 1; }
};

namespace detail {
inline void search_size(std::size_t n, const SearchOptions& options) {
  if (options.max_cycles < 1 || !options.max_changed || !options.budget ||
      !(options.tie_tolerance >= 0 && options.tie_tolerance < 1))
    throw std::invalid_argument("deformation: invalid search options");
  std::size_t term = 1, total = 1;
  const auto signs = 2 * static_cast<std::size_t>(options.max_cycles);
  for (std::size_t k = 1; k <= std::min(n, options.max_changed); k++) {
    // C(n,k) (2K)^k from the previous term. Cancel the denominator
    // before multiplying and stop before allocating any search results.
    const auto f = n - k + 1, g = std::gcd(f, k);
    term /= k / g;
    if (term > (options.budget - total) / signs / (f / g))
      throw std::length_error("deformation: ambiguity search exceeds budget");
    term *= signs * (f / g);
    total += term;
  }
}

inline std::vector<std::int64_t> signature(const Network& fit, const Hypothesis& h) {
  std::vector<std::int64_t> cycle(fit.degrees_of_freedom()), shift(fit.pairs());
  for (auto s : h.excess)
    shift[s.pair] = s.fringes;
  for (std::size_t i = 0; i < cycle.size(); i++)
    for (const auto& [k, sign] : fit.cycles()[i].edges)
      cycle[i] += sign * shift[k];
  return cycle;
}
} // namespace detail

// Reuse the whitened closure basis for every trial. Two integer corrections
// with identical signed cycle sums differ by an acquisition potential.
// They are indistinguishable after re-fitting unconstrained epoch motion.
inline Ambiguity profile(const Network& fit, double fringe, std::span<const std::size_t> eligible = {},
                         SearchOptions options = {}) {
  if (!(detail::finite(fringe) > 0)) throw std::invalid_argument("deformation: invalid fringe spacing");
  std::vector<std::size_t> ids(eligible.begin(), eligible.end());
  if (ids.empty()) {
    ids.resize(fit.pairs());
    std::iota(ids.begin(), ids.end(), std::size_t{});
  }
  std::sort(ids.begin(), ids.end());
  if (ids.back() >= fit.pairs() || std::adjacent_find(ids.begin(), ids.end()) != ids.end())
    throw std::invalid_argument("deformation: invalid candidate indices");
  detail::search_size(ids.size(), options);
  const auto& d = fit.closure_map();
  std::vector<Hypothesis> trials;
  std::vector<Slip> selected;
  auto recurse = [&](auto&& self, std::size_t next, const Vector& residual) -> void {
    trials.push_back({selected, detail::square(residual)});
    if (selected.size() == options.max_changed) return;
    for (std::size_t j = next; j < ids.size(); ++j) {
      for (std::int64_t k = -options.max_cycles; k <= options.max_cycles; k++)
        if (k) {
          Vector r = residual;
          const double shift = detail::checked(fringe * k);
          for (std::size_t i = 0; i < r.size(); i++)
            r[i] -= shift * d(i, ids[j]);
          selected.push_back({ids[j], static_cast<int>(k)});
          self(self, j + 1, r);
          selected.pop_back();
        }
    }
  };
  recurse(recurse, 0, fit.whitened_closures());
  auto less = [](const Hypothesis& a, const Hypothesis& b) { return a.chi_square < b.chi_square; };
  auto best = std::min_element(trials.begin(), trials.end(), less);
  const double threshold = best->chi_square + options.tie_tolerance * (1 + best->chi_square);
  // Choose the smallest intervention among statistical ties, preferring
  // no change in the absence of distinguishable evidence.
  for (auto it = trials.begin(); it != trials.end(); it++)
    if (it->chi_square <= threshold && it->excess.size() < best->excess.size()) best = it;
  const auto key = detail::signature(fit, *best);
  Ambiguity result{*best, {}, trials.size(), 0, 0};
  for (const auto& h : trials) {
    const bool alias = detail::signature(fit, h) == key;
    if (alias) ++result.aliases;
    if (alias || h.chi_square <= threshold) ++result.tied;
    if (!alias && (!result.alternative || less(h, *result.alternative))) result.alternative = h;
  }
  return result;
}

} // namespace geography::deformation
