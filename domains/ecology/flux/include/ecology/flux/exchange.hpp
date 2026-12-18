// Eddy covariance net ecosystem exchange (NEE), positive to atmosphere.
// Fluxes are interval means. Only observed NEE enters calibration.
#pragma once
#include <calx/linalg/cholesky.hpp>
#include <tyche/regression/nnls.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace ecology::flux {
using Time = std::chrono::sys_time<std::chrono::minutes>;
using Reading = std::optional<double>;
using Vector = std::vector<double>;
struct Record {
  Time start;                                     // Gregorian local standard time on a uniform clock
  Reading exchange, temperature, light, friction; // µmol CO2 m^-2 s^-1, °C, µmol photons m^-2 s^-1, m/s
  bool accepted = true;                           // site-specific quality screen
};
enum class Screen { kept, missing, rejected, unknown_turbulence, weak_turbulence };
namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::range_error("flux: nonfinite result");
  return x;
}
inline void validate(const Record& x) {
  for (auto v : {x.exchange, x.temperature, x.light, x.friction})
    require(!v || std::isfinite(*v), "flux: use missing values for absent readings");
  require(!x.friction || *x.friction >= 0, "flux: negative friction velocity");
  require(!x.light || *x.light >= 0, "flux: negative photon flux");
}
} // namespace detail

inline Screen screen(const Record& x, double threshold) {
  detail::validate(x);
  detail::require(threshold >= 0 && std::isfinite(threshold), "flux: invalid friction threshold");
  if (!x.exchange) return Screen::missing;
  if (!x.accepted) return Screen::rejected;
  if (!x.friction) return Screen::unknown_turbulence;
  return *x.friction >= threshold ? Screen::kept : Screen::weak_turbulence;
}
inline double carbon_per_interval(unsigned minutes) {
  detail::require(minutes && 1440 % minutes == 0, "flux: cadence must divide a day");
  return 12.011e-6 * 60 * minutes; // g C m^-2 per unit NEE
}
inline double phase(Time t) {
  using namespace std::chrono;
  detail::require(t >= sys_days{year{1} / 1 / 1} && t < sys_days{year{10000} / 1 / 1}, "flux: date outside calendar");
  const auto y = year_month_day{floor<days>(t)}.year();
  return double((t - sys_days{y / 1 / 1}).count()) / (1440 * (365 + y.is_leap()));
}

struct Options {
  unsigned knots = 24;
  double smooth = 10.; // quadratic penalty on adjacent seasonal coefficients
  double night = 10.;  // PPFD at or below this is treated as dark
  Vector sensitivity{50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450};
  Vector half_light{100, 150, 200, 250, 300, 350, 400, 450, 500, 550, 600, 650, 700, 750, 800, 850, 900};
};
struct Curve {
  Vector amplitudes;
  double shape = 0;
};
struct Response {
  double respiration, uptake;
  double net() const { return respiration - uptake; }
};
struct Partition {
  double night;
  Curve respiration, photosynthesis;
};
struct Profile {
  std::size_t observations = 0;
  Vector objective; // same order as candidate parameters
  Vector knot_mass; // sum of interpolation weights, before applying the response
  double sse = 0;
  std::size_t best = 0;
};
struct Fit {
  Partition model;
  Profile dark, lit;
};

namespace detail {
struct Pair {
  std::size_t left, right;
  double w; // weight of right knot
  double value(const Vector& v) const { return std::lerp(v[left], v[right], w); }
};
inline Pair knots(std::size_t n, Time t) {
  require(n >= 3 && n <= 366, "flux: expected 3 to 366 seasonal knots");
  const auto x = phase(t) * n;
  const auto i = static_cast<std::size_t>(x);
  return {i, (i + 1) % n, x - i};
}
inline double thermal(double temperature) {
  require(std::isfinite(temperature) && temperature > -46.02, "flux: outside Lloyd-Taylor domain");
  return 1. / (10. + 46.02) - 1. / (temperature + 46.02);
}
inline void validate(const Partition& m) {
  require(m.night >= 0 && std::isfinite(m.night), "flux: invalid night threshold");
  for (const auto* c : {&m.respiration, &m.photosynthesis}) {
    require(c->shape > 0 && std::isfinite(c->shape), "flux: invalid response shape");
    require(c->amplitudes.size() >= 3 && c->amplitudes.size() <= 366, "flux: invalid knot count");
    for (auto x : c->amplitudes)
      require(x >= 0 && std::isfinite(x), "flux: invalid seasonal coefficient");
  }
}
inline double shape(bool dark, double driver, double parameter) {
  if (dark) return finite(std::exp(driver * parameter));
  return driver == 0 ? 0. : 1. / (1. + parameter / driver);
}
struct Point {
  Pair bin;
  double driver, target;
};
inline Curve profile(const std::vector<Point>& sample, bool dark, const Vector& grid, const Options& o,
                     Profile& diagnostic) {
  require(sample.size() >= o.knots, "flux: insufficient dark or lit data");
  diagnostic.observations = sample.size();
  require(!grid.empty(), "flux: no response shape candidates");
  const auto n = o.knots;
  diagnostic.knot_mass.resize(n);
  for (const auto& point : sample) {
    diagnostic.knot_mass[point.bin.left] += 1. - point.bin.w;
    diagnostic.knot_mass[point.bin.right] += point.bin.w;
  }
  double best = std::numeric_limits<double>::infinity();
  Vector factors(sample.size());
  Curve optimum;
  for (double candidate : grid) {
    require(candidate > 0 && std::isfinite(candidate), "flux: invalid shape candidate");
    // The design is sparse: two seasonal knots per row. Compress to
    // L^T via a Cholesky factor before applying Tyche's active-set NNLS.
    calx::linalg::Matrix gram(n);
    Vector rhs(n);
    for (std::size_t i = 0; i < sample.size(); ++i) {
      const auto& p = sample[i];
      const auto [a, b, w] = p.bin;
      const double f = factors[i] = shape(dark, p.driver, candidate), x = (1. - w) * f, y = w * f;
      gram(a, a) += x * x;
      gram(b, b) += y * y;
      gram(a, b) += x * y;
      gram(b, a) += x * y;
      rhs[a] += x * p.target;
      rhs[b] += y * p.target;
    }
    for (unsigned j = 0; j < n; ++j) {
      const auto k = (j + 1) % n;
      gram(j, j) += o.smooth;
      gram(k, k) += o.smooth;
      gram(j, k) -= o.smooth;
      gram(k, j) -= o.smooth;
    }
    const auto ch = calx::linalg::cholesky(gram);
    if (!ch.positive_definite) throw std::runtime_error("flux: singular response design");
    calx::linalg::Rectangular upper(n, n);
    for (unsigned j = 0; j < n; ++j) {
      for (unsigned k = 0; k < j; ++k) {
        upper(k, j) = ch.l(j, k);
        rhs[j] -= ch.l(j, k) * rhs[k];
      }
      upper(j, j) = ch.l(j, j);
      rhs[j] /= ch.l(j, j);
    }
    auto result = tyche::regression::nnls(upper, rhs);
    if (!result.converged) throw std::runtime_error("flux: unresolved constrained seasonal fit");
    long double error = 0, penalty = 0;
    for (std::size_t i = 0; i < sample.size(); ++i) {
      const long double r = sample[i].target - sample[i].bin.value(result.x) * factors[i];
      error += r * r;
    }
    for (unsigned j = 0; j < n; ++j) {
      const long double diff = result.x[j] - result.x[(j + 1) % n];
      penalty += diff * diff;
    }
    const auto value = finite(double(error + o.smooth * penalty));
    if (value < best) {
      best = value;
      diagnostic.best = diagnostic.objective.size();
      diagnostic.sse = double(error);
      optimum = {std::move(result.x), candidate};
    }
    diagnostic.objective.push_back(value);
  }
  return optimum;
}
} // namespace detail

inline Response predict(const Partition& model, Time start, double temperature, double light) {
  using namespace detail;
  validate(model);
  require(light >= 0 && std::isfinite(light), "flux: invalid photon flux");
  const auto& r = model.respiration;
  const auto& p = model.photosynthesis;
  return {finite(knots(r.amplitudes.size(), start).value(r.amplitudes) * shape(true, thermal(temperature), r.shape)),
          finite(knots(p.amplitudes.size(), start).value(p.amplitudes) *
                 shape(false, std::max(0., light - model.night), p.shape))};
}

// Training records can have gaps. Reject duplicates and out-of-order
// dates. A threshold is required even if the site already screens u*.
inline Fit fit(std::span<const Record> records, double threshold, const Options& options = {}) {
  using namespace detail;
  require(options.night >= 0 && std::isfinite(options.night), "flux: invalid night threshold");
  require(options.smooth > 0 && std::isfinite(options.smooth), "flux: invalid smoothness");
  std::vector<Point> dark, lit;
  std::vector<double> heat;
  for (std::size_t i = 0; i < records.size(); ++i) {
    const auto& x = records[i];
    require(!i || x.start > records[i - 1].start, "flux: unordered records");
    if (screen(x, threshold) != Screen::kept || !x.light || !x.temperature) continue;
    const auto bin = knots(options.knots, x.start);
    const auto h = thermal(*x.temperature);
    if (*x.light <= options.night)
      dark.push_back({bin, h, *x.exchange});
    else {
      lit.push_back({bin, *x.light - options.night, *x.exchange});
      heat.push_back(h);
    }
  }
  require(options.knots >= 3 && options.knots <= 366, "flux: invalid knot count");
  Fit result{};
  auto& m = result.model;
  m.night = options.night;
  m.respiration = profile(dark, true, options.sensitivity, options, result.dark);
  for (std::size_t i = 0; i < lit.size(); ++i) {
    auto& p = lit[i];
    const auto r = p.bin.value(m.respiration.amplitudes) * shape(true, heat[i], m.respiration.shape);
    p.target = finite(r - p.target);
  }
  m.photosynthesis = profile(lit, false, options.half_light, options, result.lit);
  return result;
}
} // namespace ecology::flux
