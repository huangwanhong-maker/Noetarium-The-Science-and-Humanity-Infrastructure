// Late-time FLRW geometry. Profile distance calibrations in the measured
// variables, retaining the full covariance within each data vector.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <astronomy/cosmology/inference.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/optimisation/minimise.hpp>
#include <calx/optimisation/nelder_mead.hpp>
#include <calx/solvers/roots.hpp>

namespace astronomy::cosmology {

// Late-time approximation. Radiation is neglected and all nonrelativistic
// matter is pressureless. All three distances are in units of c/H0.
struct ReducedDistances {
  double across, along, mean;
};

struct LateUniverse {
  double matter = .3, curvature = 0, w0 = -1, wa = 0;

  physis::gravitation::Universe space() const {
    using namespace physis::gravitation;
    const double de = 1 - matter - curvature;
    if (!(matter >= 0 && de >= 0 && std::isfinite(de) && std::isfinite(w0) && std::isfinite(wa)))
      throw std::domain_error("LateUniverse: expected finite parameters and nonnegative matter and dark energy");
    // The Hubble scale cancels explicitly in distances().
    return Universe(hubble_rate(100), {physis::gravitation::matter(matter), {de, w0, wa}});
  }

  static ReducedDistances distances(const physis::gravitation::Universe& u, double z) {
    if (!(z > 0 && std::isfinite(z))) throw std::invalid_argument("LateUniverse: expected finite positive redshift");
    const double d = u.hubble_distance(), chi = u.comoving_distance(z);
    if (u.omega_curvature() < 0 && std::sqrt(-u.omega_curvature()) * (chi/d) >= std::numbers::pi)
      throw std::domain_error("LateUniverse: source beyond the first antipode");
    const double m = u.transverse(chi) / d, h = 1 / u.expansion(1 / (1 + z));
    const double v = std::cbrt(z * m * m * h);
    if (!(m > 0 && h > 0 && v > 0 && std::isfinite(v))) throw std::domain_error("LateUniverse: invalid distance");
    return {m, h, v};
  }

  ReducedDistances distances(double z) const { return distances(space(), z); }
};

struct DistanceProfile {
  double chi_squared;
  std::vector<double> coefficients;
  calx::linalg::Matrix covariance;  // conditional on the expansion history
  std::size_t residual_dof;         // same conditioning, including any independent calibration observations
};

namespace distance_detail {
// Both y and the design columns have already been whitened. Work in the
// orthogonal complement of the nuisance columns to avoid subtracting
// two large and nearly equal chi squares.
inline DistanceProfile project(const std::vector<double>& y, const std::vector<std::vector<double>>& columns) {
  const auto qr = calx::linalg::qr(calx::linalg::Rectangular::from_columns(columns));
  if (qr.rank != columns.size()) throw std::domain_error("distance profile: degenerate calibration columns");
  const auto b = calx::linalg::apply_qt(qr, y);
  const auto x = calx::linalg::solve_upper(calx::linalg::r_factor(qr), std::span(b).first(qr.rank));
  std::vector<double> coefficients(qr.rank);
  for (std::size_t i = 0; i < qr.rank; ++i) {
    if (!std::isfinite(x[i])) throw std::domain_error("distance profile: nonfinite calibration");
    coefficients[qr.permutation[i]] = x[i];
  }
  double chi = 0;
  for (std::size_t i = qr.rank; i < b.size(); ++i) chi += b[i] * b[i];
  auto covariance = calx::linalg::normal_inverse(qr);
  if (!std::isfinite(chi) || !std::all_of(covariance.a.begin(), covariance.a.end(), [](double v) { return std::isfinite(v); }))
    throw std::domain_error("distance profile: nonfinite fit or covariance");
  return {chi, std::move(coefficients), std::move(covariance), y.size() - qr.rank};
}

inline void check_z(double z) {
  if (!(z > 0 && std::isfinite(z))) throw std::invalid_argument("distance profile: invalid sample redshift");
}
}  // namespace distance_detail

// A = c/(H0 rd). With c in km/s, h rd = c/(100 A) in Mpc.
// Linear fits allow signed amplitudes. Only positive fits admit this interpretation.
inline double hubble_scaled_ruler(double amplitude) {
  if (!(amplitude > 0 && std::isfinite(amplitude))) throw std::domain_error("BAO: nonphysical ruler amplitude");
  return (physis::units::si::speed_of_light / 1e5) / amplitude;
}

class BaoLikelihood {
 public:
  using Point = Oscillations::Point;
  using Kind = Oscillations::Kind;

  BaoLikelihood(std::vector<Point> points, const calx::linalg::Matrix& covariance)
      : BaoLikelihood(std::move(points), CorrelatedErrors(covariance)) {}

  explicit BaoLikelihood(const Oscillations& data) : BaoLikelihood(data.points(), data.errors()) {}

  static BaoLikelihood read(const std::string& table, const std::string& covariance) {
    return BaoLikelihood(Oscillations::read(table, covariance));
  }

  std::size_t size() const { return points_.size(); }
  const std::vector<double>& redshifts() const { return redshifts_; }  // unique, increasing

  // With separate amplitudes only the anisotropic geometry is tested,
  // without forming noisy ratios. A singleton redshift adds no constraint.
  DistanceProfile profile(const LateUniverse& model, bool per_redshift = false) const {
    const auto u = model.space();
    std::vector<ReducedDistances> d;
    for (double z : redshifts_) d.push_back(LateUniverse::distances(u, z));
    std::vector<std::vector<double>> columns(per_redshift ? d.size() : 1, std::vector<double>(size()));
    for (std::size_t i = 0; i < size(); ++i) {
      const auto& v = d[group_[i]];
      auto& x = columns[per_redshift ? group_[i] : 0][i];
      switch (points_[i].kind) {
        case Kind::across: x = v.across; break;
        case Kind::along: x = v.along; break;
        case Kind::mean: x = v.mean; break;
        default: throw std::invalid_argument("BAO: unknown distance type");
      }
    }
    for (auto& x : columns) x = errors_.whiten(std::move(x));
    return distance_detail::project(y_, columns);
  }

 private:
  BaoLikelihood(std::vector<Point> points, CorrelatedErrors errors)
      : points_(std::move(points)), errors_(std::move(errors)) {
    if (points_.empty() || errors_.size() != size()) throw std::invalid_argument("BAO: invalid sample size");
    std::map<double, std::size_t> groups;
    for (const auto& p : points_) {
      distance_detail::check_z(p.z);
      if (!std::isfinite(p.value)) throw std::invalid_argument("BAO: nonfinite value");
      groups.emplace(p.z, 0);
      y_.push_back(p.value);
    }
    for (auto& [z, i] : groups) {
      i = redshifts_.size();
      redshifts_.push_back(z);
    }
    for (const auto& p : points_) group_.push_back(groups.at(p.z));
    y_ = errors_.whiten(std::move(y_));
  }
  std::vector<Point> points_;
  CorrelatedErrors errors_;
  std::vector<double> redshifts_, y_;
  std::vector<std::size_t> group_;
};

struct Candle {
  double z, heliocentric, magnitude;
};

// A magnitude template and an optional independent Gaussian measurement
// of its coefficient, typically zero with known standard deviation.
struct CalibrationMode {
  std::vector<double> magnitude;
  double mean = 0, sigma = std::numeric_limits<double>::infinity();
};

class CandleLikelihood {
 public:
  CandleLikelihood(std::vector<Candle> data, const calx::linalg::Matrix& covariance)
      : data_(std::move(data)), errors_(covariance) { prepare(); }

  explicit CandleLikelihood(const Supernovae& data) : errors_(data.errors()) {
    for (std::size_t i = 0; i < data.size(); ++i)
      data_.push_back({data.redshift()[i], data.heliocentric_redshift()[i], data.magnitude()[i]});
    prepare();
  }

  static CandleLikelihood pantheon_plus(const std::string& table, const std::string& covariance, double nearest = .01) {
    return CandleLikelihood(Supernovae::pantheon_plus(table, covariance, nearest));
  }

  std::size_t size() const { return data_.size(); }

  // Intercept M + 25 + 5 log10[(c/H0)/Mpc]. Optionally also fit an
  // additive magnitude term 5 epsilon log10(1+z), with no prior.
  DistanceProfile profile(const LateUniverse& model, bool drift = false) const {
    std::vector<std::vector<double>> columns{intercept_};
    if (drift) columns.push_back(drift_);
    return distance_detail::project(residual(model), columns);
  }

  // Append one coefficient per mode after the intercept. A finite sigma
  // adds an independent calibration observation to the least squares fit.
  DistanceProfile calibrated(const LateUniverse& model, std::span<const CalibrationMode> modes) const {
    auto y = residual(model);
    std::vector<std::vector<double>> columns{intercept_};
    for (const auto& mode : modes) {
      if (mode.magnitude.size() != size() || !(mode.sigma > 0 && std::isfinite(mode.mean)))
        throw std::invalid_argument("candles: invalid calibration mode");
      for (double x : mode.magnitude)
        if (!std::isfinite(x)) throw std::invalid_argument("candles: nonfinite calibration template");
      auto column = errors_.whiten(mode.magnitude);
      column.resize(y.size());
      columns.push_back(std::move(column));
      if (std::isfinite(mode.sigma)) {
        y.push_back(mode.mean / mode.sigma);
        for (auto& c : columns) c.push_back(0);
        columns.back().back() = 1 / mode.sigma;
      }
    }
    return distance_detail::project(y, columns);
  }

 private:
  void prepare() {
    if (data_.empty() || errors_.size() != size()) throw std::invalid_argument("candles: invalid sample size");
    std::vector<double> drift;
    for (const auto& c : data_) {
      distance_detail::check_z(c.z);
      if (!(c.heliocentric > -1 && std::isfinite(c.heliocentric) && std::isfinite(c.magnitude)))
        throw std::invalid_argument("candles: invalid heliocentric redshift or magnitude");
      drift.push_back(5 * std::log10(1 + c.z));
    }
    drift_ = errors_.whiten(std::move(drift));
    intercept_ = errors_.whiten(std::vector<double>(size(), 1.));
  }

  std::vector<double> residual(const LateUniverse& model) const {
    const auto u = model.space();
    std::vector<double> values;
    values.reserve(size());
    for (const auto& c : data_) {
      const auto d = LateUniverse::distances(u, c.z);
      values.push_back(c.magnitude - 5 * std::log10((1 + c.heliocentric) * d.across));
    }
    return errors_.whiten(std::move(values));
  }

  std::vector<Candle> data_;
  CorrelatedErrors errors_;
  std::vector<double> intercept_, drift_;
};

// A fixed parameter has equal bounds. Default to a flat cosmological
// constant and one free matter density. Broader models require explicit bounds.
struct ExpansionRange {
  LateUniverse lower{.1, 0, -1, 0}, upper{.6, 0, -1, 0};
};

struct ExpansionFit {
  LateUniverse model;
  double chi_squared;
  bool boundary;  // best value at or near any free parameter limit
};

// The objective should be a profile chi square. One-dimensional Brent
// searches assume a unimodal interval. In higher dimensions this is a
// local search, so vary the seed and check sensitivity to all bounds.
template<class F>
ExpansionFit fit_expansion(F&& objective, const ExpansionRange& range = {}, LateUniverse seed = {}) {
  using Field = double LateUniverse::*;
  constexpr std::array<Field,4> fields{&LateUniverse::matter, &LateUniverse::curvature,
                                      &LateUniverse::w0, &LateUniverse::wa};
  std::vector<Field> free;
  std::vector<double> start;
  for (auto p : fields) {
    const double a = range.lower.*p, b = range.upper.*p;
    if (!(a <= b && std::isfinite(a) && std::isfinite(b) && std::isfinite(b-a)))
      throw std::invalid_argument("fit_expansion: invalid limits");
    if (a == b) seed.*p = a;
    else {
      if (!(seed.*p >= a && seed.*p <= b)) throw std::invalid_argument("fit_expansion: seed outside limits");
      free.push_back(p);
      start.push_back((seed.*p - a)/(b-a));
    }
  }
  auto unpack = [&](std::span<const double> x) {
    auto model = seed;
    for (std::size_t i = 0; i < x.size(); ++i)
      model.*free[i] = std::lerp(range.lower.*free[i], range.upper.*free[i], x[i]);
    return model;
  };
  const double first = objective(seed);
  if (!std::isfinite(first)) throw std::domain_error("fit_expansion: invalid starting point");
  if (free.empty()) return {seed, first, false};
  constexpr double infinity = std::numeric_limits<double>::infinity();
  auto trial = [&](std::span<const double> x) {
    for (double v : x) if (!(v >= 0 && v <= 1)) return infinity;
    try {
      const double f = objective(unpack(x));
      return std::isfinite(f) ? f : infinity;
    } catch (const std::domain_error&) {
      return infinity;  // a trial may not expand up to all observed redshifts
    }
  };
  auto best = start;
  double value = first;
  if (free.size() == 1) {
    auto f = [&](double x) { return trial(std::array{x}); };
    const auto result = calx::optimisation::brent_minimise(f, 0., 1.);
    if (!result.converged) throw std::runtime_error("fit_expansion: scalar minimization failed");
    for (double x : {0., result.x, 1.}) {
      const double v = f(x);
      if (v < value) { value = v; best[0] = x; }
    }
  } else {
    calx::optimisation::NelderMeadOptions options;
    for (double x : start) options.initial_step.push_back(x < .5 ? .04 : -.04);
    options.x_tolerance = 1e-7;
    options.f_tolerance = 1e-9;
    const auto result = calx::optimisation::nelder_mead(trial, start, options);
    if (!result.converged) throw std::runtime_error("fit_expansion: simplex did not converge");
    if (result.value < value) { value = result.value; best = result.x; }
  }
  const bool boundary = std::any_of(best.begin(), best.end(), [](double x) { return std::min(x, 1-x) < 1e-6; });
  return {unpack(best), value, boundary};
}

struct MatterInterval {
  ExpansionFit best;
  double lower, upper;
  bool lower_clipped, upper_clipped;
};

// At fixed curvature and equation of state. As for the scalar optimization,
// assume no disconnected islands within the search interval.
template<class F>
MatterInterval matter_interval(F&& objective, LateUniverse model = {}, double lower = .1,
                               double upper = .6, double delta_chi_squared = 1) {
  if (!(lower < upper && delta_chi_squared > 0 && std::isfinite(delta_chi_squared)))
    throw std::invalid_argument("matter_interval: invalid bounds or threshold");
  ExpansionRange range{model, model};
  range.lower.matter = lower;
  range.upper.matter = upper;
  const auto best = fit_expansion(objective, range, model);
  auto difference = [&](double x) {
    model.matter = x;
    const double diff = objective(model) - best.chi_squared - delta_chi_squared;
    if (!std::isfinite(diff)) throw std::domain_error("matter_interval: invalid objective");
    return diff;
  };
  auto edge = [&](double x, bool& clipped) {
    clipped = difference(x) < 0;
    if (clipped) return x;
    const double m = best.model.matter;
    const auto root = calx::solvers::brent(difference, std::min(m, x), std::max(m, x), 1e-9);
    if (!root.converged) throw std::runtime_error("matter_interval: level search failed");
    return root.x;
  };
  MatterInterval result{best, 0, 0, false, false};
  result.lower = edge(lower, result.lower_clipped);
  result.upper = edge(upper, result.upper_clipped);
  return result;
}

struct ProbeConsistency {
  ExpansionFit ruler, candle, common;
  double delta_chi_squared;  // common expansion vs independent expansion fits
};

// The two probes must be statistically independent. Each keeps its own
// calibration even when they share the expansion parameters.
inline ProbeConsistency compare_distances(const BaoLikelihood& bao, const CandleLikelihood& sn,
                                          const ExpansionRange& range = {}, LateUniverse seed = {},
                                          bool per_redshift = false, bool drift = false) {
  auto b = [&](const LateUniverse& s) { return bao.profile(s, per_redshift).chi_squared; };
  auto c = [&](const LateUniverse& s) { return sn.profile(s, drift).chi_squared; };
  const auto ruler = fit_expansion(b, range, seed);
  const auto candle = fit_expansion(c, range, seed);
  const auto common = fit_expansion([&](const LateUniverse& s) { return b(s) + c(s); }, range, seed);
  const double penalty = common.chi_squared - ruler.chi_squared - candle.chi_squared;
  if (penalty < -1e-8) throw std::runtime_error("compare_distances: recheck separate minima with different seeds");
  return {ruler, candle, common, std::max(0., penalty)};
}

}  // namespace astronomy::cosmology
