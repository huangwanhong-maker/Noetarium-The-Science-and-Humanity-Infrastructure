// Energies and work in reduced units (divide by R*T). Natural logarithms throughout.
#pragma once
#include <calx/linalg/eigen.hpp>
#include <numeric>
#include <span>
#include <vector>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace molecular_science::sampling {
using Values = std::vector<double>;
using Series = std::span<const double>;
namespace detail {
inline void valid(Series x) {
  if (x.empty() || !std::all_of(x.begin(), x.end(), [](double a) { return std::isfinite(a); }))
    throw std::invalid_argument("need finite nonempty series");
}
inline double lse(Series a) {
  const double top = *std::max_element(a.begin(), a.end());
  double total = 0;
  for (auto v : a)
    total += std::exp(v - top);
  if (!std::isfinite(total)) throw std::domain_error("invalid logarithmic weights");
  return top + std::log(total);
}
inline double fermi(double a) {
  double c = std::exp(-std::abs(a));
  return (a > 0 ? c : 1.) / (1 + c);
}
} // namespace detail
inline double thermodynamic_integration(Series lambda, Series derivative) {
  detail::valid(lambda);
  detail::valid(derivative);
  if (lambda.size() != derivative.size() || lambda.size() < 2) throw std::invalid_argument("TI grid size");
  double sum = 0;
  for (std::size_t k = 1; k < lambda.size(); ++k) {
    if (lambda[k] <= lambda[k - 1]) throw std::invalid_argument("unordered coupling grid");
    sum += .5 * (lambda[k] - lambda[k - 1]) * (derivative[k - 1] + derivative[k]);
  }
  return sum;
}
inline double exponential_average(Series work) {
  detail::valid(work);
  Values logs;
  for (auto w : work)
    logs.push_back(-w);
  return std::log(double(work.size())) - detail::lse(logs);
}
struct Bennett {
  double delta, overlap;
};
inline Bennett bar(Series forward, Series reverse) {
  detail::valid(forward);
  detail::valid(reverse);
  const double m = std::log(double(forward.size()) / reverse.size());
  double lo =
      std::min(*std::min_element(forward.begin(), forward.end()), -*std::max_element(reverse.begin(), reverse.end()));
  double hi =
      std::max(*std::max_element(forward.begin(), forward.end()), -*std::min_element(reverse.begin(), reverse.end()));
  double a = 0, b = 0, f = 0;
  for (;;) {
    f = std::midpoint(lo, hi);
    a = b = 0;
    for (auto w : forward)
      a += detail::fermi(w - f + m);
    for (auto w : reverse)
      b += detail::fermi(w + f - m);
    if (a == b || f == lo || f == hi) break;
    if (a < b)
      lo = f;
    else
      hi = f;
  }
  const double overlap = a / forward.size() + b / reverse.size();
  if (!(overlap > 1e-12)) throw std::domain_error("BAR has no resolvable overlap");
  if (std::abs(a - b) > 1e-8 * (a + b)) throw std::domain_error("BAR root below numerical resolution");
  return {f, overlap};
}
struct Reweighted {
  double free_energy, effective_count;
  Values probability;
  double mean(Series y) const {
    if (probability.empty() || probability.size() != y.size()) throw std::invalid_argument("observable length");
    detail::valid(y);
    return std::inner_product(y.begin(), y.end(), probability.begin(), 0.);
  }
};
struct Mbar {
  Values free_energy;
  Values log_denominator, reference; // per-sample denominators after subtracting the reference potential
  std::vector<Values> overlap;
  double gap;
  int iterations;
  Reweighted reweight(Series target) const {
    detail::valid(target);
    if (target.size() != log_denominator.size()) throw std::invalid_argument("target size mismatch");
    Values p(target.size());
    for (std::size_t i = 0; i < p.size(); ++i)
      p[i] = (reference[i] - target[i]) - log_denominator[i];
    const double top = *std::max_element(p.begin(), p.end());
    double total = 0;
    for (double& a : p) {
      a = std::exp(a - top);
      total += a;
    }
    if (!(total > 0 && std::isfinite(total))) throw std::domain_error("invalid target weights");
    const double logz = top + std::log(total);
    double sq = 0;
    for (auto& a : p) {
      a /= total;
      sq += a * a;
    }
    return {-logz, 1 / sq, std::move(p)};
  }
};
// Row k contains reduced potentials of ALL concatenated samples at state k.
// Include only sampled states here. Evaluate an unsampled target via reweight().
inline Mbar mbar(const std::vector<Values>& u, std::span<const std::size_t> counts, double tolerance = 1e-10,
                 int limit = 10000) {
  const auto k = u.size();
  if (!k || k != counts.size() || !(tolerance > 0 && tolerance < 1) || limit <= 0)
    throw std::invalid_argument("MBAR arguments");
  const auto n = u[0].size();
  std::size_t remaining = n;
  Values log_count;
  for (std::size_t i = 0; i < k; ++i) {
    if (u[i].size() != n || !counts[i] || counts[i] > remaining) throw std::invalid_argument("MBAR count or matrix");
    detail::valid(u[i]);
    remaining -= counts[i];
    log_count.push_back(std::log(double(counts[i])));
  }
  if (remaining) throw std::invalid_argument("unaccounted samples");
  Values f(k), next(k), denom(n), row(n), col(k);
  for (int it = 1; it <= limit; ++it) {
    for (std::size_t a = 0; a < n; ++a) {
      for (std::size_t i = 0; i < k; ++i)
        col[i] = log_count[i] + f[i] - (u[i][a] - u[0][a]);
      denom[a] = detail::lse(col);
    }
    for (std::size_t i = 0; i < k; ++i) {
      for (std::size_t a = 0; a < n; ++a)
        row[a] = (u[0][a] - u[i][a]) - denom[a];
      next[i] = -detail::lse(row);
    }
    const double gauge = next.front();
    double change = 0;
    for (std::size_t i = 0; i < k; ++i) {
      next[i] -= gauge;
      change = std::max(change, std::abs(next[i] - f[i]));
    }
    if (change < tolerance) {
      Mbar result{f, denom, u[0], std::vector<Values>(k, Values(k)), 1, it};
      std::vector<Values> w;
      for (auto& state : u)
        w.push_back(result.reweight(state).probability);
      calx::linalg::Matrix gram(k);
      for (std::size_t i = 0; i < k; ++i)
        for (std::size_t j = 0; j < k; ++j) {
          double p = std::inner_product(w[i].begin(), w[i].end(), w[j].begin(), 0.);
          gram(i, j) = p * std::sqrt(double(counts[i]) * counts[j]);
          result.overlap[i][j] = p * counts[j];
        }
      if (k > 1) result.gap = 1 - calx::linalg::symmetric_eigen(gram).values[k - 2];
      if (!(result.gap > 1e-10)) throw std::domain_error("MBAR states numerically disconnected");
      return result;
    }
    f.swap(next);
  }
  throw std::runtime_error("MBAR iteration limit, check overlap");
}
} // namespace molecular_science::sampling
