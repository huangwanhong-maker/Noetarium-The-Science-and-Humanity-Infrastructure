// Nearest conjugate pair from derivatives on the real axis. These
// estimates model a tail of the cumulant sequence, not all its zeros.
#pragma once

#include "transform.hpp"

#include <array>
#include <optional>
#include <utility>

namespace klimax::zeros {

struct Expansion {
  long double base;
  long double scale; // x has been centered and divided by this scale
  long double effective_fraction;
  std::vector<long double> power; // entries 0 and 1 unused

  // Ordinary (unscaled) cumulant of M in field, -E in beta.
  long double cumulant(std::size_t n) const {
    if (n < 2 || n >= power.size()) throw std::out_of_range("zeros: cumulant order unavailable");
    auto c = -power[n];
    for (std::size_t j = 1; j <= n; ++j)
      c = detail::finite(c * scale * (j == n ? 1.L : static_cast<long double>(j)));
    return c;
  }
};

inline Expansion expand(const Transform& f, long double base, std::size_t order) {
  if (order < 2 || order > 48) throw std::invalid_argument("zeros: require cumulant orders from 2 to 48");
  auto state = f.tilt(base);
  detail::Sum first;
  for (auto a : state.weights)
    first.add(a.probability * a.x);
  auto mean = first.total();
  long double scale = 0;
  for (auto a : state.weights)
    scale = std::max(scale, std::abs(a.x - mean));
  if (!(scale > 0)) throw std::domain_error("zeros: constant conjugate observable");
  std::vector<detail::Sum> moment(order + 1);
  for (auto a : state.weights) {
    auto x = (a.x - mean) / scale;
    auto term = a.probability * x;
    for (std::size_t j = 2; j <= order; ++j) {
      term *= x / j;
      moment[j].add(term);
    }
  }
  // g'(u) = g(u) (log g)'(u), g(0)=1, g'(0)=0 after centering.
  // power[n] = -n times the nth Taylor coefficient of log g.
  std::vector<long double> power(order + 1);
  for (std::size_t n = 2; n <= order; ++n) {
    detail::Sum q;
    q.add(-static_cast<long double>(n) * moment[n].total());
    for (std::size_t j = 2; j + 2 <= n; ++j)
      q.add(-power[j] * moment[n - j].total());
    power[n] = q.total();
  }
  if (!(power[2] < 0)) throw std::domain_error("zeros: real tilt has no resolved variance");
  return {base, scale, state.effective_fraction, std::move(power)};
}

struct PairEstimate {
  Complex upper;
  long double relative_determinant;            // |D| / max(|power[n:n+4]|)^2
  std::optional<long double> prediction_error; // relative residual on power[n+4]
};

inline PairEstimate nearest_pair(const Expansion& ex, std::size_t n) {
  if (n < 2 || n >= ex.power.size() || ex.power.size() - n < 5 || !std::isfinite(ex.base) || !std::isfinite(ex.scale) ||
      ex.scale <= 0)
    throw std::invalid_argument("zeros: need orders n through n+4 and a finite expansion scale");
  // p_{n+2}=A p_{n+1}-B p_n. Solve with four consecutive terms.
  // No division by an individual (potentially odd, zero) cumulant.
  std::array<long double, 5> p{};
  long double norm = 0;
  for (std::size_t j = 0; j < 4; ++j)
    norm = std::max(norm, std::abs(detail::finite(ex.power[n + j])));
  if (norm == 0) throw std::domain_error("zeros: vanishing cumulant sequence");
  for (std::size_t j = 0; j < 5; ++j)
    p[j] = detail::finite(ex.power[n + j] / norm);
  auto det = p[0] * p[2] - p[1] * p[1];
  constexpr auto margin = 256 * std::numeric_limits<long double>::epsilon();
  if (!(det < -margin)) throw std::domain_error("zeros: singular or incompatible two-root model");
  auto mid = (p[0] * p[3] - p[1] * p[2]) / (2 * det);
  auto B = (p[1] * p[3] - p[2] * p[2]) / det;
  auto gap = B - mid * mid;
  if (!(gap > margin * B && gap > 0)) throw std::domain_error("zeros: no resolved conjugate pair");
  auto z = Complex(mid, std::sqrt(gap)) / B / ex.scale + ex.base;
  if (!std::isfinite(z.real()) || !(z.imag() > 0 && std::isfinite(z.imag())))
    throw std::range_error("zeros: unrepresentable root estimate");
  auto a = 2 * mid * p[3], b = B * p[2];
  auto sum = detail::finite(std::abs(a) + std::abs(b) + std::abs(p[4]));
  std::optional<long double> error;
  if (sum != 0) error = std::abs(a - b - p[4]) / sum;
  return {z, -det, error};
}
} // namespace klimax::zeros
