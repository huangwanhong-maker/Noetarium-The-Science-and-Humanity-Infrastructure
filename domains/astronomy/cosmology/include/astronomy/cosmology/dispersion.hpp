// Line-of-sight free electrons and localized fast radio bursts.
// All dispersion measures are in pc cm^-3. See cosmology/dispersion.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/cosmology/distance_likelihood.hpp>
#include <astronomy/cosmology/recombination.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>

namespace astronomy::cosmology::frb {

struct Column {
  double dispersion = 0;
  double optical_depth = 0;
};

// n(z) is the comoving number of free electrons per cubic metre.
// The factor converting a column in m^-2 to pc cm^-3 equals 1/Mpc in SI.
template <class Density> Column column(const physis::gravitation::Universe& u, double near, double far, Density&& n) {
  if (!(near >= 0 && far >= near && std::isfinite(far)))
    throw std::invalid_argument("electron column: invalid redshift interval");
  if (near == far) return {};
  const double lo = std::log1p(near), hi = std::log1p(far);
  const auto integral = [&](int power) {
    const auto estimate = calx::quadrature::integrate(
        [&](double x) {
          const double density = n(std::expm1(x));
          if (!(density >= 0 && std::isfinite(density)))
            throw std::domain_error("electron column: invalid comoving density");
          const double scale = u.hubble_distance() / megaparsec / u.expansion(std::exp(-x));
          return density * scale * std::exp(power * x);
        },
        lo, hi, 1e-12, 2e-10);
    if (!(estimate.converged && estimate.value >= 0 && std::isfinite(estimate.value)))
      throw std::domain_error("electron column: quadrature failed");
    return estimate.value;
  };
  return {integral(2), integral(3) * thomson_cross_section * megaparsec};
}

inline Column column(const Recombination& history, double near, double far, double fraction = 1) {
  if (!(fraction >= 0 && fraction <= 1)) throw std::invalid_argument("electron column: invalid fraction");
  return column(history.expansion(), near, far,
                [&](double z) { return history.hydrogen_today() * history.electrons(z) * fraction; });
}

struct Sightline {
  double redshift;
  double measured;
  double foreground; // Galaxy including halo, observer frame
};

// Shells have lower edge zero and upper edges supplied by the caller.
// Columns give the path length in DM units, then the rest-frame host response.
// Build once for repeated fits at fixed expansion and ionisation history.
class Tomography {
public:
  Tomography(const Recombination& history, std::span<const double> upper_edges, std::span<const Sightline> sample)
      : y_(sample.size()), columns_(upper_edges.size() + 1, std::vector<double>(sample.size())) {
    if (upper_edges.empty() || sample.size() < columns_.size())
      throw std::invalid_argument("burst tomography: insufficient shells or observations");
    double low = 0;
    for (std::size_t j = 0; j < upper_edges.size(); ++j) {
      const double high = upper_edges[j];
      if (!(high > low && std::isfinite(high))) throw std::invalid_argument("burst tomography: unordered shell edges");
      const double path = column(history, low, high).dispersion;
      for (std::size_t i = 0; i < sample.size(); ++i) {
        const double z = sample[i].redshift;
        if (j == 0) {
          y_[i] = sample[i].measured - sample[i].foreground;
          if (!(z >= 0 && z <= upper_edges.back() && std::isfinite(y_[i])))
            throw std::invalid_argument("burst tomography: invalid or uncovered observation");
          columns_.back()[i] = 1 / (1 + z);
        }
        if (z > low) columns_[j][i] = z >= high ? path : column(history, low, z).dispersion;
      }
      low = high;
    }
  }

  std::vector<double> predict(std::span<const double> parameters) const {
    if (parameters.size() != columns_.size()) throw std::invalid_argument("burst tomography: wrong parameter count");
    std::vector<double> out(y_.size());
    for (std::size_t j = 0; j < columns_.size(); ++j) {
      if (!std::isfinite(parameters[j])) throw std::domain_error("burst tomography: invalid amplitude");
      for (std::size_t i = 0; i < out.size(); ++i)
        out[i] += parameters[j] * columns_[j][i];
    }
    return out; // excluding Galactic foreground
  }

  // Linear, unconstrained GLS. Covariance includes fluctuations of the host,
  // foreground subtraction, cosmic structure and measurement in observed units.
  DistanceProfile fit(const calx::linalg::Matrix& covariance) const {
    const CorrelatedErrors errors(covariance);
    auto design = columns_;
    for (auto& x : design)
      x = errors.whiten(std::move(x));
    return distance_detail::project(errors.whiten(y_), design);
  }

private:
  std::vector<double> y_;
  std::vector<std::vector<double>> columns_;
};

} // namespace astronomy::cosmology::frb
