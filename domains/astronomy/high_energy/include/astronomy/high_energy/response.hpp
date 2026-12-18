// Forward fold a log parabola through a piecewise constant exposure and
// migration matrix. Parameters use the base-10 curvature convention.
#pragma once
#include <astronomy/high_energy/counts.hpp>
#include <calx/quadrature/gauss.hpp>
#include <array>
#include <numbers>
#include <utility>

namespace astronomy::high_energy {
struct Spectrum {
  double log_normalization, index, curvature, pivot;
  void validate() const {
    if (!(std::isfinite(log_normalization) && std::isfinite(index) && std::isfinite(curvature) && pivot > 0 &&
          std::isfinite(pivot)))
      throw std::invalid_argument("invalid log parabola");
  }
  Spectrum at_pivot(double energy) const {
    validate();
    if (!(energy > 0 && std::isfinite(energy))) throw std::invalid_argument("nonpositive energy");
    auto l = std::log(energy) - std::log(pivot);
    double b = curvature / std::numbers::ln10;
    return {detail::checked(log_normalization - l * (index + b * l)), detail::checked(index + 2 * b * l), curvature,
            energy};
  }
  double density(double energy) const { return detail::checked(std::exp(at_pivot(energy).log_normalization)); }
};
struct Bin {
  double low, high, exposure; // true energy interval, time times area
  Vector probability;         // into selected reconstructed channels
};
struct Observation {
  std::vector<Counts> counts;
  std::vector<Bin> bins;
  std::size_t instrument = 0;
  void validate() const {
    if (counts.empty() || bins.empty()) throw std::invalid_argument("empty spectral data");
    for (auto c : counts)
      c.validate();
    double end = 0;
    for (auto& b : bins) {
      if (!(b.low >= end && b.low > 0 && b.high > b.low && std::isfinite(b.high) && b.exposure >= 0 &&
            std::isfinite(b.exposure) && b.probability.size() == counts.size()))
        throw std::invalid_argument("bad response bin");
      end = b.high;
      long double sum = 0;
      for (double z : b.probability) {
        if (!(z >= 0 && z <= 1)) throw std::invalid_argument("invalid migration probability");
        sum += z;
      }
      if (sum > 1.L + 5e-7L) throw std::invalid_argument("migration row exceeds one");
    }
  }
};
struct Moment {
  double value = 0;
  std::array<double, 4> gradient{};
  std::array<std::array<double, 4>, 4> hessian{};
  void add(double weight, const Moment& node) {
    value += weight * node.value;
    for (int j = 0; j < 4; ++j) {
      gradient[j] += weight * node.gradient[j];
      for (int k = 0; k < 4; ++k)
        hessian[j][k] += weight * node.hessian[j][k];
    }
  }
  void check() const {
    detail::checked(value);
    for (int j = 0; j < 4; ++j) {
      detail::checked(gradient[j]);
      for (auto z : hessian[j])
        detail::checked(z);
    }
  }
};

namespace detail {
inline Moment band(const Spectrum& s, double low, double high, double shift, double exposure, int energy_power) {
  // Integration in nominal log energy. A log-scale shift translates
  // both physical endpoints. Include the dE Jacobian in the integrand.
  if (exposure == 0) return {};
  const static auto rule = calx::quadrature::gauss_legendre(16);
  const double a = std::log(low), b = std::log(high), half = (b - a) * .5;
  if (!(half > 0)) throw std::invalid_argument("unresolved true energy interval");
  const double c = 1 / std::numbers::ln10, log_ref = std::log(s.pivot);
  // Bound the log-integrand variation per panel, including a sharp
  // peak whose maximum lies between the two edges.
  auto slope = [&](double x) {
    return std::abs(1 + energy_power - s.index - 2 * c * s.curvature * (x + shift - log_ref));
  };
  const auto variation = (b - a) * std::max(slope(a), slope(b));
  auto panels = std::max(1., std::ceil(variation / 8));
  if (!std::isfinite(variation) || panels > 16384) throw std::overflow_error("spectral quadrature budget exceeded");
  const double h = half / panels;
  const double log_scale = s.log_normalization + std::log(exposure) + std::log(h);
  Moment result;
  for (int sub = 0; sub < static_cast<int>(panels); ++sub)
    for (std::size_t i = 0; i < rule.x.size(); ++i) {
      const double t = a + (2 * sub + 1 + rule.x[i]) * h + shift;
      auto l = t - log_ref;
      double value = std::exp(log_scale + (1 + energy_power) * t - l * (s.index + s.curvature * c * l)) * rule.w[i];
      std::array<double, 4> d{1., -l, -l * l * c, 1 + energy_power - s.index - 2 * s.curvature * c * l};
      result.value += value;
      for (int j = 0; j < 4; ++j) {
        result.gradient[j] += value * d[j];
        for (int k = 0; k < 4; ++k)
          result.hessian[j][k] += value * d[j] * d[k];
      }
      result.hessian[3][1] -= value;
      result.hessian[1][3] -= value;
      result.hessian[3][2] -= value * 2 * c * l;
      result.hessian[2][3] -= value * 2 * c * l;
      result.hessian[3][3] -= value * 2 * c * s.curvature;
    }
  result.check();
  return result;
}
} // namespace detail

inline Moment integrate(const Spectrum& s, double low, double high, bool energy_flux = false, double shift = 0.) {
  s.validate();
  if (!(low > 0 && high > low && std::isfinite(high) && std::isfinite(shift)))
    throw std::invalid_argument("invalid energy band");
  return detail::band(s, low, high, shift, 1., energy_flux);
}
inline std::vector<Moment> fold(const Observation& data, const Spectrum& s, double shift = 0.) {
  data.validate();
  s.validate();
  if (!std::isfinite(shift)) throw std::invalid_argument("invalid energy shift");
  std::vector<Moment> out(data.counts.size());
  for (auto& b : data.bins) {
    auto x = detail::band(s, b.low, b.high, shift, b.exposure, 0);
    for (std::size_t i = 0; i < out.size(); ++i)
      if (b.probability[i] > 0) out[i].add(b.probability[i], x);
  }
  for (auto& x : out)
    x.check();
  return out;
}
} // namespace astronomy::high_energy
