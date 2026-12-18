// Joint block extremes and time-aligned event peaks answer different questions.
// See hazards.md. One pair of maxima per synchronized block for the copula.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <climate_risk/hazards.hpp>

namespace climate_risk::compound {

struct Joint {
  double both, either, first_only, second_only, neither;
};

// Symmetric logistic extreme-value copula. alpha=1 means independence,
// alpha=0 the limiting case of perfectly concordant ranks.
struct Logistic {
  double alpha;
  void validate() const {
    if (!(alpha >= 0 && alpha <= 1)) throw std::invalid_argument("compound hazard: alpha outside [0,1]");
  }
  double tail_dependence() const {
    validate();
    return -2 * std::expm1((alpha - 1) * std::log(2.));
  }

  Joint joint(double p, double q) const {
    validate();
    if (!(p >= 0 && p <= 1 && q >= 0 && q <= 1)) throw std::invalid_argument("compound hazard: invalid probability");
    if (p == 1 || q == 1 || p == 0 || q == 0 || alpha == 0)
      return {std::min(p, q), std::max(p, q), std::max(0., p - q), std::max(0., q - p), 1 - std::max(p, q)};
    if (alpha == 1) return {p * q, p + q - p * q, p * (1 - q), q * (1 - p), (1 - p) * (1 - q)};
    const double a = -std::log1p(-std::max(p, q)), b = -std::log1p(-std::min(p, q));
    // Compute the correction to independence. Direct subtraction of CDFs
    // loses joint probabilities when either event is rare.
    const double delta = std::clamp(a * std::expm1(alpha * std::log1p(std::pow(b / a, 1 / alpha))), 0., b);
    const double neither = std::exp(-(a + delta));
    const double both = std::clamp(p * q - neither * std::expm1(delta - b), p * q, std::min(p, q));
    return {both, -std::expm1(-(a + delta)), p - both, q - both, neither};
  }

  Joint joint(const hazards::AnnualMax& x, const hazards::AnnualMax& y, double first, double second) const {
    return joint(x.exceedance(first), y.exceedance(second));
  }
};

// Method of moments from Kendall's tau, for a continuous paired sample.
// The model cannot represent negative association or an atom at zero.
inline Logistic from_ranks(std::span<const double> first, std::span<const double> second) {
  if (first.size() < 3 || first.size() != second.size())
    throw std::invalid_argument("compound hazard: insufficient pairs");
  long double discordant = 0;
  for (std::size_t i = 0; i < first.size(); ++i) {
    if (!std::isfinite(first[i]) || !std::isfinite(second[i]))
      throw std::invalid_argument("compound hazard: missing block");
    for (std::size_t j = 0; j < i; ++j) {
      if (first[i] == first[j] || second[i] == second[j]) throw std::domain_error("compound hazard: tied ranks");
      discordant += ((first[i] < first[j]) != (second[i] < second[j]));
    }
  }
  const double alpha = double(4 * discordant / first.size() / (first.size() - 1));
  if (alpha > 1) throw std::domain_error("compound hazard: negative association");
  return {alpha};
}

struct Match {
  std::size_t first, second;
  double lag; // second - first in the caller's time unit
};

// For already declustered sorted times, maximize the number of one-to-one
// matches within a signed lag window, then minimize the sum of absolute lags.
// An uncrossing cannot make a feasible pair infeasible and never increases
// absolute cost. Hence the optimal matching has an ordered representative.
inline std::vector<Match> coincide(std::span<const double> a, std::span<const double> b, double earliest, double latest) {
  if (!(std::isfinite(earliest) && std::isfinite(latest) && earliest <= latest))
    throw std::invalid_argument("compound hazard: invalid lag window");
  for (auto t : {a, b})
    for (std::size_t i = 0; i < t.size(); ++i)
      if (!std::isfinite(t[i]) || (i && t[i] <= t[i - 1]))
        throw std::invalid_argument("compound hazard: event times must increase");
  if (a.empty() || b.empty()) return {};
  if (b.size() > std::numeric_limits<std::size_t>::max() / a.size())
    throw std::length_error("compound hazard: too many pairs");
  struct Score {
    std::size_t n = 0;
    long double cost = 0;
  };
  const auto prefer = [](Score x, Score y) { return x.n > y.n || (x.n == y.n && x.cost < y.cost); };
  std::vector<Score> previous(b.size() + 1), current(b.size() + 1);
  std::vector<char> step(a.size() * b.size());
  for (std::size_t i = 1; i <= a.size(); ++i) {
    for (std::size_t j = 1; j <= b.size(); ++j) {
      auto& dir = step[(i - 1) * b.size() + j - 1];
      dir = prefer(current[j - 1], previous[j]) ? 'b' : 'a';
      current[j] = dir == 'a' ? previous[j] : current[j - 1];
      const double lag = b[j - 1] - a[i - 1];
      if (lag >= earliest && lag <= latest) {
        Score join = previous[j - 1];
        ++join.n;
        join.cost += std::abs(lag);
        if (prefer(join, current[j])) {
          current[j] = join;
          dir = 'm';
        }
      }
    }
    std::swap(current, previous);
  }
  std::vector<Match> pairs;
  for (std::size_t i = a.size(), j = b.size(); i && j;) {
    const char dir = step[(i - 1) * b.size() + j - 1];
    if (dir == 'm') pairs.push_back({i - 1, j - 1, b[j - 1] - a[i - 1]});
    if (dir != 'b') --i;
    if (dir != 'a') --j;
  }
  std::reverse(pairs.begin(), pairs.end());
  return pairs;
}

} // namespace climate_risk::compound
