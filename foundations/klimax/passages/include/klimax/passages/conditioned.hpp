#pragma once

#include <klimax/passages/paths.hpp>
#include <limits>

namespace klimax::passages {

struct Conditioned {
  Chain posterior;
  double log_evidence;
  // Log likelihood of observations from t through the end given X_t.
  // Negative infinity marks a state incompatible with the future record.
  Table log_suffix;
};

namespace detail {
inline constexpr double impossible = -std::numeric_limits<double>::infinity();
inline double log_prob(double x) { return x == 0 ? impossible : std::log(x); }

// Normalize p_i L_i in log space. A row with zero conditional evidence
// is unreachable and retains its original transition law.
inline double reweight(Vector& p, const Vector& log_likelihood) {
  Vector terms(p.size());
  for (std::size_t i = 0; i < p.size(); ++i)
    terms[i] = log_prob(p[i]) + log_likelihood[i];
  const double peak = *std::ranges::max_element(terms);
  if (peak == impossible) return impossible;
  double z = 0;
  for (std::size_t i = 0; i < p.size(); ++i)
    z += p[i] = std::exp(terms[i] - peak);
  for (auto& x : p)
    x /= z;
  return peak + std::log(z);
}
} // namespace detail

// Local likelihoods, one per time and state. Supply all ones for a gap.
// The posterior is itself a time-dependent chain. Its edge law, including
// the dependence between successive hidden steps, is needed to count paths.
inline Conditioned condition(const Chain& chain, const Table& likelihood) {
  detail::check(chain);
  const auto h = chain.step.size(), n = chain.initial.size();
  detail::require(likelihood.size() == h + 1, "likelihood length");
  Conditioned out{chain, 0., likelihood};
  for (auto& row : out.log_suffix) {
    detail::require(row.size() == n, "likelihood width");
    for (auto& x : row) {
      detail::require(std::isfinite(x) && x >= 0, "invalid likelihood");
      x = detail::log_prob(x);
    }
  }
  for (std::size_t t = h; t > 0; --t) {
    for (std::size_t i = 0; i < n; ++i)
      out.log_suffix[t - 1][i] += detail::reweight(out.posterior.step[t - 1][i], out.log_suffix[t]);
  }
  out.log_evidence = detail::reweight(out.posterior.initial, out.log_suffix[0]);
  if (!std::isfinite(out.log_evidence)) throw std::domain_error("observation sequence has zero probability");
  return out;
}

// Derivative of expected count under an additive perturbation to a row
// logit. Structural zeros remain zero and every row stays normalized.
inline std::vector<Table> count_gradient(const Chain& chain, const Partition& sets) {
  detail::check(chain, sets);
  const auto n = sets.size(), h = chain.step.size();
  Table armed(h + 1, Vector(n)), clear = armed;
  for (std::size_t i = 0; i < n; ++i)
    (sets[i] == Region::source ? armed : clear)[0][i] = chain.initial[i];
  for (std::size_t t = 0; t < h; ++t) {
    armed[t + 1] = detail::push(armed[t], chain.step[t]);
    clear[t + 1] = detail::push(clear[t], chain.step[t]);
    for (std::size_t i = 0; i < n; ++i) {
      if (sets[i] == Region::interior) continue;
      const double mass = armed[t + 1][i] + clear[t + 1][i];
      armed[t + 1][i] = sets[i] == Region::source ? mass : 0;
      clear[t + 1][i] = sets[i] == Region::target ? mass : 0;
    }
  }
  auto grad = chain.step;
  Vector a(n), b(n);
  // Value functions for future completions, with and without an open source.
  for (std::size_t u = h; u > 0; --u) {
    auto t = u - 1;
    Vector v(n), w(n);
    for (std::size_t j = 0; j < n; ++j) {
      v[j] = sets[j] == Region::target ? 1 + b[j] : a[j];
      w[j] = sets[j] == Region::source ? a[j] : b[j];
    }
    for (std::size_t i = 0; i < n; ++i) {
      const auto& p = chain.step[t][i];
      a[i] = std::inner_product(p.begin(), p.end(), v.begin(), 0.);
      b[i] = std::inner_product(p.begin(), p.end(), w.begin(), 0.);
      for (std::size_t j = 0; j < n; ++j)
        grad[t][i][j] = p[j] * (armed[t][i] * (v[j] - a[i]) + clear[t][i] * (w[j] - b[i]));
    }
  }
  return grad;
}

} // namespace klimax::passages
