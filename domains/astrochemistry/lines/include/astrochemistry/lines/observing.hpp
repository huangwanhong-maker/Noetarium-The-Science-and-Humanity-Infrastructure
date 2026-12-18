// From molecular excitation to observed flux density and level column densities.
#pragma once
#include <astrochemistry/lines/excitation.hpp>
#include <astronomy/cosmology/contents.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/solvers/roots.hpp>

namespace astrochemistry::lines {
namespace cosmos = astronomy::cosmology;

// beta is the phenomenological deviation from adiabatic cooling, unrelated
// to the escape probability in a line. No backreaction on the expansion.
inline double cmb(double redshift, double beta = 0, double today = cosmos::planck_2018().temperature) {
  if (!(redshift >= 0 && today > 0 && std::isfinite(redshift + today) && std::isfinite(beta)))
    throw std::invalid_argument("invalid CMB parameters");
  double t = today * std::pow(1 + redshift, 1 - beta);
  if (!(t > 0 && std::isfinite(t))) throw std::overflow_error("CMB temperature overflow");
  return t;
}
struct Observation {
  double ghz, solid_angle_sr;
  double central_kelvin, mean_kelvin, peak_jy, integrated_jy_km_s;
};

// Disk mean for a constant source function. The diameter depth is multiplied
// by the chord length relative to the diameter at each impact parameter.
inline double disk_mean(const Line& line, double velocity = 0) {
  if (line.geometry == Geometry::lvg_slab) return line.brightness(velocity);
  if (!std::isfinite(velocity)) throw std::invalid_argument("invalid velocity");
  const double x = velocity / line.width, shape = std::exp(-4 * std::numbers::ln2 * x * x);
  return (2. / 3) * line.thin_peak * shape * escape_probability(line.tau * shape, Geometry::sphere);
}

inline Observation observe(const Line& line, double z, double solid_angle_sr) {
  if (!(z >= 0 && solid_angle_sr > 0 && solid_angle_sr <= 4 * std::numbers::pi && std::isfinite(z)))
    throw std::invalid_argument("invalid redshift or solid angle");
  const double ghz = line.ghz / (1 + z), wavenumber = ghz * 1e9 / si::speed_of_light;
  const double jy_per_k = 2e26 * si::boltzmann * wavenumber * wavenumber * solid_angle_sr;
  const double mean = disk_mean(line) / (1 + z);
  double integral = mean * line.width;
  if (line.geometry == Geometry::sphere) {
    static const auto quad = calx::quadrature::gauss_legendre(64);
    const double limit = std::sqrt((45 + std::log1p(line.tau)) / (4 * std::numbers::ln2));
    integral = 2 * line.width / (1 + z) * quad.on(0, limit, [&](double x) { return disk_mean(line, x * line.width); });
  }
  return {ghz, solid_angle_sr, line.brightness() / (1 + z), mean, jy_per_k * mean, jy_per_k * integral};
}

// Unlensed small circular source of proper radius in parsecs.
inline double solid_angle(const cosmos::Contents& model, double z, double radius_pc) {
  if (!(z > 0 && radius_pc > 0 && std::isfinite(z + radius_pc))) throw std::invalid_argument("invalid disk");
  const double da = cosmos::universe(model).angular_diameter_distance(z);
  const double theta = radius_pc * 1e-6 * cosmos::megaparsec / da;
  if (!(theta > 0 && theta < 0.01)) throw std::domain_error("invalid distance or disk too large for small-angle formula");
  return std::numbers::pi * theta * theta;
}

struct ColumnFit {
  double log10_column, conditional_error, chi_squared;
};

// Gaussian errors in log10(N_i / cm^-2). In optically thin absorption the
// unknown log total column enters as one common additive offset.
class Absorption {
public:
  Absorption(std::vector<std::size_t> levels, std::vector<double> log_column, const calx::linalg::Matrix& covariance)
      : levels_(std::move(levels)), measured_(std::move(log_column)) {
    const auto n = levels_.size();
    if (n < 2 || measured_.size() != n || covariance.n != n || covariance.a.size() != n * n)
      throw std::invalid_argument("column/covariance dimensions");
    if (std::set<std::size_t>(levels_.begin(), levels_.end()).size() != n) throw std::invalid_argument("repeated level");
    for (std::size_t i = 0; i < n; ++i) {
      if (!std::isfinite(measured_[i]) || !(covariance(i, i) > 0)) throw std::invalid_argument("invalid absorption data");
      for (std::size_t j = 0; j < n; ++j)
        if (!std::isfinite(covariance(i, j)) || std::abs(covariance(i, j) - covariance(j, i)) >
                                                    1e-12 * std::sqrt(covariance(i, i)) * std::sqrt(covariance(j, j)))
          throw std::invalid_argument("invalid covariance");
    }
    factor_ = calx::linalg::cholesky(covariance);
    if (!factor_.positive_definite) throw std::invalid_argument("absorption covariance must be positive definite");
    for (std::size_t i = 0; i < n; ++i) {
      const double pivot = factor_.l(i, i) / std::sqrt(covariance(i, i));
      if (!(pivot * pivot > 16 * n * std::numeric_limits<double>::epsilon()))
        throw std::invalid_argument("numerically singular absorption covariance");
    }
    weights_ = calx::linalg::cholesky_solve(factor_, std::vector<double>(n, 1.));
    information_ = std::accumulate(weights_.begin(), weights_.end(), 0.);
    if (!(information_ > 0 && std::isfinite(information_)))
      throw std::invalid_argument("invalid normalization information");
  }

  ColumnFit profile(std::span<const double> population) const {
    auto r = measured_;
    for (std::size_t i = 0; i < r.size(); ++i) {
      const auto j = levels_[i];
      if (j >= population.size() || !(population[j] > 0 && population[j] <= 1))
        throw std::invalid_argument("level not populated");
      r[i] -= std::log10(population[j]);
    }
    const double offset = std::inner_product(r.begin(), r.end(), weights_.begin(), 0.) / information_;
    for (double& v : r)
      v -= offset;
    const auto whitened = calx::linalg::cholesky_solve(factor_, r);
    const double chi = std::inner_product(r.begin(), r.end(), whitened.begin(), 0.);
    if (!(chi >= 0 && std::isfinite(chi))) throw std::runtime_error("invalid level fit");
    return {offset, 1 / std::sqrt(information_), chi};
  }
  ColumnFit at(const Species& s, Cloud cloud, double background) const {
    cloud.background = background;
    cloud.column = 0; // optically thin population model by construction
    return profile(solve(s, cloud).population);
  }

private:
  std::vector<std::size_t> levels_;
  std::vector<double> measured_, weights_;
  calx::linalg::Cholesky factor_;
  double information_;
};

struct Thermometer {
  double redshift, temperature, minus, plus;
};
inline double temperature_chi_squared(std::span<const Thermometer> data, double beta,
                                      double today = cosmos::planck_2018().temperature) {
  if (data.empty()) throw std::invalid_argument("empty temperature sample");
  double sum = 0;
  for (auto [z, t, minus, plus] : data) {
    if (!(z > 0 && t > 0 && minus > 0 && plus > 0 && std::isfinite(t + minus + plus)))
      throw std::invalid_argument("invalid thermometer");
    const double delta = cmb(z, beta, today) - t;
    const double q = delta / (delta < 0 ? minus : plus);
    sum += q * q;
  }
  if (!std::isfinite(sum)) throw std::overflow_error("nonfinite temperature likelihood");
  return sum;
}
struct TemperatureFit {
  double beta, lower, upper, chi_squared;
};
// Profile interval, assuming a single well-resolved interior minimum.
inline TemperatureFit fit_cooling(std::span<const Thermometer> data, double today = cosmos::planck_2018().temperature,
                                  double lo = -.5, double hi = .5) {
  if (!(lo < hi && std::isfinite(hi - lo))) throw std::invalid_argument("invalid cooling interval");
  auto chi = [&](double b) { return temperature_chi_squared(data, b, today); };
  // Root-finding on the score avoids comparing nearly identical objective
  // values when an exceptionally precise measurement dominates the fit.
  auto score = [&](double b) {
    double sum = 0;
    for (auto [z, t, minus, plus] : data) {
      const double prediction = cmb(z, b, today);
      const double error = prediction < t ? minus : plus;
      sum -= prediction * std::log1p(z) / error * ((prediction - t) / error);
    }
    if (!std::isfinite(sum)) throw std::overflow_error("nonfinite temperature score");
    return sum;
  };
  if (!(std::isfinite(chi(lo) + chi(hi)) && score(lo) < 0 && score(hi) > 0))
    throw std::domain_error("cooling fit lacks an interior minimum");
  const auto fit = calx::solvers::brent(score, lo, hi, 1e-16);
  if (!fit.converged) throw std::runtime_error("cooling fit did not converge");
  const double best = chi(fit.x);
  auto diff = [&](double b) { return chi(b) - best - 1; };
  if (diff(lo) < 0 || diff(hi) < 0) throw std::domain_error("cooling interval not bracketed");
  auto lower = calx::solvers::brent(diff, lo, fit.x, 1e-16), upper = calx::solvers::brent(diff, fit.x, hi, 1e-16);
  if (!lower.converged || !upper.converged) throw std::runtime_error("cooling profile did not converge");
  if (!(lower.x < fit.x && upper.x > fit.x && std::abs(diff(lower.x)) < 1e-4 && std::abs(diff(upper.x)) < 1e-4))
    throw std::runtime_error("insufficient precision for cooling interval");
  return {fit.x, lower.x, upper.x, best};
}
} // namespace astrochemistry::lines
