// Laskar frequency analysis for a uniformly sampled complex orbital observable. See README.md.
// Fit f(j dt) ≈ Σ a_k exp(i ω_k j dt). Angular frequencies are signed and defined modulo the sampling frequency.
#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/solvers/roots.hpp>
#include <calx/transforms/fft.hpp>

namespace astronomy::celestial_dynamics {

enum class Taper { hann_squared, exponential };

struct FrequencyLine {
  double omega;                   // radians per unit time
  std::complex<double> amplitude;  // at sample 0
};

struct FrequencyAnalysis {
  std::vector<FrequencyLine> lines;  // extraction order
  double relative_residual = 0;      // weighted RMS ratio
  bool unresolved = false;           // a peak was flat, unbracketed or too close to an earlier peak
};

namespace frequency_detail {

using Complex = std::complex<double>;
using Series = std::vector<Complex>;

inline std::vector<double> weights(std::size_t n, Taper taper) {
  std::vector<double> w(n);
  double sum = 0;
  for (std::size_t j = 1; j + 1 < n; ++j) {
    const double x = 2.0 * j / (n - 1) - 1;
    const double h = 1 + std::cos(std::numbers::pi * x);
    w[j] = taper == Taper::exponential ? std::exp(-1 / (1 - x * x)) : h * h;
    sum += w[j];
  }
  for (double& value : w) value /= sum;
  return w;
}

// Search a zero-padded FFT. Refine its strongest bin with the derivative of the continuous
// periodogram. Work in radians per sample so the root tolerance is independent of dt.
inline std::optional<double> peak(const Series& residual, const std::vector<double>& weights) {
  constexpr double tau = 2 * std::numbers::pi;
  const auto n = residual.size(), size = std::bit_ceil(4 * n);
  Series grid(size);
  for (std::size_t j = 0; j < n; ++j) grid[j] = residual[j] * weights[j];
  calx::transforms::fft(grid);
  auto less = [](Complex x, Complex y) { return std::norm(x) < std::norm(y); };
  const auto [lo, hi] = std::minmax_element(grid.begin(), grid.end(), less);
  if (std::norm(*lo) >= (1 - 1e-12) * std::norm(*hi)) return std::nullopt;
  const double bin = tau / size, centre = std::remainder(bin * (hi - grid.begin()), tau);
  auto slope = [&](double w) {
    Complex sum{}, moment{};
    for (std::size_t j = 0; j < n; ++j) {
      const double t = j - 0.5 * (n - 1);
      const Complex v = residual[j] * std::polar(weights[j], -w * t);
      sum += v;
      moment += t * v;
    }
    return std::imag(std::conj(sum) * moment);  // half the derivative of |sum|²
  };
  if (slope(centre - bin) <= 0 || slope(centre + bin) >= 0) return std::nullopt;
  const auto root = calx::solvers::brent(slope, centre - bin, centre + bin, 1e-14 / n);
  if (!root.converged) return std::nullopt;
  return std::remainder(root.x, tau);
}

}  // namespace frequency_detail

// A weighted QR factorisation makes each residual orthogonal to *all* the frequencies already
// extracted. Stop before fitting a second line within one Rayleigh interval of any of them.
inline FrequencyAnalysis frequency_analysis(std::span<const std::complex<double>> samples, double dt,
                                             std::size_t max_lines = 1, Taper taper = Taper::hann_squared,
                                             double tolerance = 1e-12) {
  using frequency_detail::Complex;
  using frequency_detail::Series;
  constexpr double tau = 2 * std::numbers::pi;
  const auto n = samples.size();
  if (n < 8 || !(dt > 0 && std::isfinite(dt) && std::isfinite(tau / dt)) || !max_lines ||
      !(tolerance >= 0 && tolerance < 1))
    throw std::invalid_argument("frequency_analysis requires at least eight samples, positive cadence and line count");
  const auto weights = frequency_detail::weights(n, taper);
  auto inner = [&](const Series& a, const Series& b) {
    Complex sum{};
    for (std::size_t j = 0; j < n; ++j) sum += weights[j] * std::conj(a[j]) * b[j];
    return sum;
  };
  double scale = 0;
  for (std::size_t j = 0; j < n; ++j) {
    const auto z = samples[j];
    if (!std::isfinite(z.real()) || !std::isfinite(z.imag())) throw std::invalid_argument("nonfinite frequency sample");
    if (weights[j] > 0) scale = std::max({scale, std::abs(z.real()), std::abs(z.imag())});
  }
  if (scale == 0) throw std::domain_error("no signal inside the frequency window");
  Series residual(n);
  for (std::size_t j = 0; j < n; ++j) if (weights[j] > 0) residual[j] = samples[j] / scale;
  const double power = inner(residual, residual).real();
  if (power <= 0) throw std::domain_error("insufficient power inside the frequency window");

  FrequencyAnalysis result;
  result.relative_residual = 1;
  std::vector<Series> basis, triangular;  // Q and R stored by column
  Series coefficients;
  for (std::size_t k = 0; k < max_lines && result.relative_residual > tolerance; ++k) {
    const auto peak = frequency_detail::peak(residual, weights);
    if (!peak || std::any_of(result.lines.begin(), result.lines.end(), [&](const auto& line) {
          return std::abs(std::remainder(*peak - line.omega * dt, tau)) < tau / (n - 1);
        })) {
      result.unresolved = true;
      break;
    }
    Series q(n), column(k + 1);
    for (std::size_t j = 0; j < n; ++j) q[j] = std::polar(1.0, *peak * j);
    for (std::size_t i = 0; i < k; ++i) {
      column[i] = inner(basis[i], q);
      for (std::size_t j = 0; j < n; ++j) q[j] -= column[i] * basis[i][j];
    }
    const double length = std::sqrt(inner(q, q).real());
    if (!(length > 1e-10)) {
      result.unresolved = true;
      break;
    }
    column[k] = length;
    for (auto& z : q) z /= length;
    const Complex coefficient = inner(q, residual);
    for (std::size_t j = 0; j < n; ++j) residual[j] -= coefficient * q[j];
    basis.push_back(std::move(q));
    triangular.push_back(std::move(column));
    coefficients.push_back(coefficient);
    result.lines.push_back({*peak / dt, {}});
    result.relative_residual = std::sqrt(inner(residual, residual).real() / power);
  }
  // R a = Q* f. Convert the orthogonal coefficients to amplitudes of the original exponentials.
  for (std::size_t j = result.lines.size(); j-- > 0;) {
    coefficients[j] /= triangular[j][j];
    result.lines[j].amplitude = scale * coefficients[j];
    for (std::size_t i = 0; i < j; ++i) coefficients[i] -= triangular[j][i] * coefficients[j];
  }
  return result;
}

struct FrequencyDrift {
  FrequencyLine first, second;
  double delta;  // second − first, wrapped to the Nyquist interval
};

// Two equal, disjoint windows. For odd lengths the middle sample is omitted. Check for changes
// in the dominant mode before interpreting this difference as diffusion of a single frequency.
inline FrequencyDrift frequency_drift(std::span<const std::complex<double>> samples, double dt,
                                      Taper taper = Taper::hann_squared) {
  const auto half = samples.size() / 2;
  const auto first = frequency_analysis(samples.first(half), dt, 1, taper);
  const auto last = frequency_analysis(samples.last(half), dt, 1, taper);
  if (first.lines.empty() || last.lines.empty()) throw std::domain_error("unresolved frequency in split window");
  const auto a = first.lines.front(), b = last.lines.front();
  return {a, b, std::remainder(b.omega - a.omega, 2 * std::numbers::pi / dt)};
}

}  // namespace astronomy::celestial_dynamics
