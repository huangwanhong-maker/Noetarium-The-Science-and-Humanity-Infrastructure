// Joint angular clustering, galaxy–galaxy lensing and cosmic shear (3×2pt).
// Flat first-order Limber kernels, deterministic bias, magnification and
// nonlinear alignment (NLA). See survey.md for conventions and external checks.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/cosmology/clumping.hpp>
#include <astronomy/large_scale_structure/tomography.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/special_functions/gamma.hpp>
#include <physis/gravitation/growth.hpp>

namespace astronomy::large_scale_structure {

// Convert linear spectra at a grid of epochs to nonlinear matter power in Mpc³.
// The cosmology routines for Takahashi Halofit and HMcode return dimensionless Δ².
inline MatterHistory nonlinear_history(const cosmology::Contents& c, const std::vector<double>& z,
                                       const cosmology::MatterPowers& linear, const std::vector<double>& k,
                                       cosmology::Clumping method = cosmology::Clumping::halofit) {
  if (z.size() < 2 || linear.matter.size() != z.size() || k.size() < 2 ||
      (!linear.gathering.empty() && linear.gathering.size() != z.size()))
    throw std::invalid_argument("expected matched redshifts and linear powers and at least two wave numbers");
  for (std::size_t i = 0; i < k.size(); ++i)
    if (!(k[i] > 0 && std::isfinite(k[i]) && (!i || k[i] > k[i - 1]))) throw std::invalid_argument("invalid wave numbers");
  std::vector<cosmology::MatterPower> out;
  std::optional<cosmology::HaloModel> haloes;
  if (method == cosmology::Clumping::haloes || method == cosmology::Clumping::haloes_2016) {
    if (c.massive > 0 && c.neutrino_mass > 0 && linear.gathering.empty())
      throw std::invalid_argument("massive-neutrino HMcode requires cold-matter and baryon spectra");
    haloes.emplace(c, method);
  }
  for (std::size_t i = 0; i < z.size(); ++i) {
    if (!(z[i] >= 0 && std::isfinite(z[i]) && (!i || z[i] > z[i - 1]))) throw std::invalid_argument("invalid epoch grid");
    const auto& p = linear.matter[i];
    const auto sample = [&](const auto& fit) {
      std::vector<double> values;
      for (double wave : k) {
        const double nl = fit(wave, p.variance_per_log(wave));
        const double value = 2 * std::numbers::pi * std::numbers::pi * nl / (wave * wave * wave);
        if (!(value > 0 && std::isfinite(value))) throw std::domain_error("nonpositive nonlinear power");
        values.push_back(value);
      }
      out.emplace_back(k, std::move(values));
    };
    if (haloes) sample(haloes->at(z[i], p, linear.gathering.empty() ? nullptr : &linear.gathering[i]));
    else if (method == cosmology::Clumping::halofit) sample(cosmology::halofit(p, c, z[i]));
    else if (method == cosmology::Clumping::none) sample([](double, double d) { return d; });
    else throw std::invalid_argument("unknown clumping model");
  }
  return MatterHistory(z, std::move(out));
}

struct Alignment {
  double amplitude = 0, exponent = 0, pivot = 0.62;
  double c1_rho = 0.0134;  // C₁ ρ_crit, convention-dependent

  double factor(double z, double omega_m, double growth) const {
    if (!(growth > 0 && omega_m > 0 && z >= 0 && pivot >= 0 && c1_rho > 0 && std::isfinite(growth)
          && std::isfinite(z) && std::isfinite(pivot) && std::isfinite(exponent)))
      throw std::invalid_argument("invalid alignment parameters");
    const double a = -amplitude * c1_rho * omega_m / growth * std::pow((1 + z) / (1 + pivot), exponent);
    if (!std::isfinite(a)) throw std::invalid_argument("nonfinite alignment factor");
    return a;
  }
};

struct ProjectedField {
  enum class Type { counts, shape };
  SourceBin distribution;
  Type type;
  double bias = 1, count_slope = 0.4;  // local linear bias and d log10 N(<m)/dm
  Alignment alignment{};
  double calibration = 0;             // multiplicative error m on the total ellipticity
};

class JointLensing {
 public:
  JointLensing(const cosmology::Contents& c, std::vector<ProjectedField> fields, double max_step = 0.05)
      : fields_(std::move(fields)), grid_(c, distributions(fields_), max_step),
        omega_(cosmology::matter_density_parameter(c) / (c.h * c.h)),
        growth_(cosmology::universe(c), (c.baryons + c.cold_matter) / (c.h * c.h)) {}

  // The ordering of the fields fixes both axes. Forming the outer product of
  // all kernels at each node includes lens–intrinsic, GI, IG, II and magnification.
  template <class Power>
  calx::linalg::Matrix spectrum(int ell, const Power& power, double k_min = 0,
                                double k_max = std::numeric_limits<double>::infinity()) const {
    if (ell < 2) throw std::invalid_argument("expected ell >= 2");
    const double l = ell, nu2 = (l + .5) * (l + .5);
    const double spin = std::sqrt((l - 1) * l * (l + 1) * (l + 2)) / nu2, convergence = l * (l + 1) / nu2;
    return grid_.project(ell, power, [&](std::size_t i, double z, double, double lens, double density) {
      const auto& field = fields_[i];
      if (field.type == ProjectedField::Type::counts)
        return field.bias * density + (5 * field.count_slope - 2) * convergence * lens;
      const double intrinsic = field.alignment.amplitude == 0 ? 0 :
          density * field.alignment.factor(z, omega_, growth_.factor(1 / (1 + z)));
      return (1 + field.calibration) * spin * (lens + intrinsic);
    }, k_min, k_max);
  }

  // MatterHistory refuses extrapolation. Use just the common wave-number band.
  calx::linalg::Matrix spectrum(int ell, const MatterHistory& power) const {
    return spectrum(ell, power, power.first(), power.last());
  }

 private:
  static std::vector<SourceBin> distributions(const std::vector<ProjectedField>& fields) {
    std::vector<SourceBin> bins;
    for (const auto& f : fields) {
      if (f.type != ProjectedField::Type::counts && f.type != ProjectedField::Type::shape)
        throw std::invalid_argument("unknown projected field type");
      if (f.distribution.is_plane() && (f.type == ProjectedField::Type::counts || f.alignment.amplitude != 0))
        throw std::invalid_argument("density and intrinsic alignment require a finite redshift width");
      if (!(std::isfinite(f.bias) && std::isfinite(f.count_slope) && std::isfinite(f.calibration)))
        throw std::invalid_argument("invalid field parameters");
      f.alignment.factor(0, 1, 1);
      bins.push_back(f.distribution);
    }
    return bins;
  }
  std::vector<ProjectedField> fields_;
  ShearTomography grid_;
  double omega_;
  physis::gravitation::Growth growth_;
};

namespace detail {
inline void check_band(const calx::linalg::Matrix& c) {
  if (!c.n || c.n > c.a.max_size() / c.n || c.a.size() != c.n * c.n)
    throw std::invalid_argument("invalid spectrum shape");
  for (std::size_t i = 0; i < c.n; ++i) {
    if (c(i, i) < 0) throw std::invalid_argument("negative auto spectrum");
    for (std::size_t j = 0; j <= i; ++j) {
      const double x = c(i, j), y = c(j, i);
      if (!(std::isfinite(x) && std::isfinite(y) && std::abs(x - y) <= 1e-13 * std::max(std::abs(x), std::abs(y))))
        throw std::invalid_argument("expected a finite symmetric spectrum");
    }
  }
  // Noiseless repeated fields, or fewer modes than fields, can give zero eigenvalues.
  const auto e = calx::linalg::symmetric_eigen(c);
  if (e.values.front() < -64. * c.n * std::numeric_limits<double>::epsilon() * e.values.back())
    throw std::invalid_argument("indefinite sky spectra");
}
}  // namespace detail

// Gaussian band covariance for independent modes. Supply total spectra including
// any known shape/shot noise on the diagonal. Pairs are in lower-triangle row order.
inline calx::linalg::Matrix gaussian_band_covariance(const calx::linalg::Matrix& total, double modes) {
  if (!(modes > 0 && std::isfinite(modes) && total.n > 0)) throw std::invalid_argument("expected a nonempty sky and positive mode count");
  detail::check_band(total);
  const auto pairs = total.n * (total.n + 1) / 2;
  if (pairs > total.a.max_size() / pairs) throw std::length_error("too many field pairs");
  calx::linalg::Matrix covariance(pairs);
  for (std::size_t i = 0; i < total.n; ++i) for (std::size_t j = 0; j <= i; ++j)
    for (std::size_t k = 0; k < total.n; ++k) for (std::size_t l = 0; l <= k; ++l)
      covariance(i * (i + 1) / 2 + j, k * (k + 1) / 2 + l) =
          (total(i, k) * total(j, l) + total(i, l) * total(j, k)) / modes;
  return covariance;
}

struct BandAmplitude { double estimate, lower, upper; };

// Independent zero-mean real Gaussian modes with covariance A C. The empirical
// second moment S uses divisor m (known zero mean). m tr(C⁻¹ S)/A ~ χ²_(mp).
inline BandAmplitude fit_band_amplitude(const calx::linalg::Matrix& model, const calx::linalg::Matrix& observed,
                                        std::size_t modes, double confidence = 0.95) {
  const auto n = model.n;
  if (n == 0 || observed.n != n || modes == 0 || !(confidence > 0 && confidence < 1))
    throw std::invalid_argument("invalid band dimensions or confidence");
  detail::check_band(model);
  detail::check_band(observed);
  const auto factor = calx::linalg::cholesky(model);
  if (!factor.positive_definite) throw std::invalid_argument("the model must have independent field directions");
  double trace = 0;
  for (std::size_t i = 0; i < n; ++i) {
    std::vector<double> column(n);
    for (std::size_t j = 0; j < n; ++j) column[j] = observed(j, i);
    trace += calx::linalg::cholesky_solve(factor, column)[i];
  }
  if (!(trace > 0 && std::isfinite(trace))) throw std::domain_error("expected a positive finite sample power");
  const double half_df = 0.5 * n * modes, tail = 0.5 * (1 - confidence);
  const auto limit = [&](double probability) { return 0.5 * modes * trace / calx::special_functions::gamma_p_inverse(half_df, probability); };
  return {trace / n, limit(1 - tail), limit(tail)};
}

}  // namespace astronomy::large_scale_structure
