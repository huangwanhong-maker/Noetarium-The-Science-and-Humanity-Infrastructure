// Local moisture budgets from a moving sounding array. The spherical
// coordinates are normal at the center, so the covariant derivatives
// there are ordinary partials of the parallel-transported components.
#pragma once
#include <climate/moisture/column.hpp>
#include <calx/linalg/qr.hpp>
#include <map>

namespace climate::moisture {
struct Plan {
  Layer layer;
  Location center;
  double seconds;                // evaluation time
  std::vector<double> pressures; // descending, include both limits
  bool temporal = true;
};

inline Plan uniform(Layer layer, Location center, double seconds, std::size_t intervals, bool temporal = true) {
  detail::valid(layer);
  detail::valid(center);
  detail::require(std::isfinite(seconds) && intervals > 0 && intervals < std::vector<double>().max_size(),
                  "moisture: invalid mesh");
  Plan result{layer, center, seconds, {}, temporal};
  result.pressures.reserve(intervals + 1);
  for (std::size_t i = 0; i <= intervals; ++i)
    result.pressures.push_back(std::lerp(layer.bottom, layer.top, double(i) / intervals));
  return result;
}

struct Terms {
  // At a pressure node: q, q*wind, and rates per second. After vertical
  // integration: kg/m^2, kg/(m s), and kg/(m^2 s), respectively.
  double water = 0;
  Vector transport;
  double convergence = 0;         // -div(q*wind)
  double advection = 0;           // -wind . grad(q)
  double mass = 0;                // -q div(wind)
  std::optional<double> tendency; // absent for a purely spatial regression

  double mismatch() const { return convergence - advection - mass; }
  std::optional<double> residual() const {
    if (!tendency) return {};
    return *tendency - convergence;
  }
};
struct Design {
  double max_leverage = 0;    // diagonal of the observation hat matrix
  double center_leverage = 0; // regression variance multiplier at requested center
  double max_inflation = 0;   // maximum slope VIF
  double radius = 0;          // largest displacement (m)
};
struct Level {
  double pressure;
  Terms terms;
  Design design;
};
struct Omission {
  double water = 0;
  Vector transport;
};
struct PredictionErrors {
  std::vector<Omission> errors; // out of sample, predicted minus measured
  double water_rms = 0, vector_rms = 0;
  double baseline_water_rms = 0, baseline_vector_rms = 0; // training means for the same splits
  std::size_t groups = 0;
};
struct Budget {
  Terms integrated;
  std::vector<Level> levels;
  Design worst;
  // Absent if any requested deletion loses rank or leverage is nearly one.
  std::optional<PredictionErrors> validation;
};

namespace detail {
inline void valid(const Plan& plan) {
  valid(plan.layer);
  valid(plan.center);
  const auto& p = plan.pressures;
  require(std::isfinite(plan.seconds) && p.size() >= 2 && p.front() == plan.layer.bottom && p.back() == plan.layer.top,
          "moisture: inconsistent pressure mesh");
  for (std::size_t i = 1; i < p.size(); ++i)
    require(p[i] < p[i - 1], "moisture: unordered pressure mesh");
}
using Row = std::array<double, 4>;
using Rectangular = calx::linalg::Rectangular;

inline Row predictors(const Node& x, double time) {
  return {1, x.displacement.east, x.displacement.north, checked(x.seconds - time)};
}
inline std::array<double, 5> responses(const Node& x) {
  return {x.humidity, x.wind.east, x.wind.north, x.humidity * x.wind.east, x.humidity * x.wind.north};
}
// AP=QR. Avoid cancellation from explicitly forming x' (A'A)^-1 x
// when acquisition time is nearly collinear with a spatial direction.
inline double leverage(const Row& point, const calx::linalg::Qr& qr) {
  auto r = calx::linalg::r_factor(qr);
  std::vector<double> rhs(r.n);
  for (std::size_t i = 0; i < r.n; ++i)
    rhs[i] = point[qr.permutation[i]];
  double h = 0;
  for (double x : calx::linalg::solve_upper_transpose(r, rhs))
    h += x * x;
  return checked(h);
}
inline double predict(const Row& x, const std::vector<double>& c) {
  double y = 0;
  for (std::size_t i = 0; i < c.size(); ++i)
    y += x[i] * c[i];
  return checked(y);
}

using Groups = std::map<std::size_t, std::vector<std::size_t>>;

inline double& component(Omission& x, std::size_t index) {
  return index == 0 ? x.water : index == 3 ? x.transport.east : x.transport.north;
}

// Refit a block on the retained rows. All observations contribute to the
// coordinate normalization, an invertible affine change of regressors. No
// held-out moisture or wind enters the training targets.
inline bool validate_block(std::span<const std::size_t> held, std::span<const Row> points,
                           std::span<const Node> observations, std::size_t p, double weight,
                           PredictionErrors& validation) {
  const auto n = points.size() - held.size();
  if (n < p) return false;
  std::vector<bool> omitted(points.size());
  for (auto i : held)
    omitted[i] = true;
  Rectangular retained(n, p);
  std::vector<std::size_t> rows;
  for (std::size_t i = 0; i < points.size(); ++i)
    if (!omitted[i]) {
      for (std::size_t j = 0; j < p; ++j)
        retained(rows.size(), j) = points[i][j];
      rows.push_back(i);
    }
  auto qr = calx::linalg::qr(std::move(retained), true, 1e-10);
  if (qr.rank != p) return false;
  std::vector<double> y(n);
  for (auto k : {0u, 3u, 4u}) {
    for (std::size_t i = 0; i < n; ++i)
      y[i] = responses(observations[rows[i]])[k];
    auto c = calx::linalg::least_squares(qr, y);
    for (auto i : held) {
      auto& v = component(validation.errors[i], k);
      v = checked(v + weight * (predict(points[i], c) - responses(observations[i])[k]));
    }
  }
  return true;
}

// Common scaling and factorization for q, u, v, qu and qv.
inline Level plane(std::span<const Node> observations, const Plan& plan, double weight,
                   std::optional<PredictionErrors>& validation, const Groups& groups) {
  const std::size_t p = plan.temporal ? 4 : 3, n = observations.size();
  Level result{observations.front().pressure, {}, {}};
  auto& info = result.design;
  Row means{}, norms{};
  std::vector<Row> points;
  points.reserve(n);
  for (auto& x : observations) {
    auto v = predictors(x, plan.seconds);
    for (std::size_t j = 1; j < p; ++j)
      means[j] += v[j] / n;
    info.radius = std::max(info.radius, x.displacement.magnitude());
    points.push_back(v);
  }
  for (auto& x : points)
    for (std::size_t j = 1; j < p; ++j) {
      x[j] = checked(x[j] - means[j]);
      norms[j] = checked(std::hypot(norms[j], x[j]));
    }
  Rectangular design(n, p);
  Row center{1, 0, 0, 0};
  for (std::size_t j = 1; j < p; ++j) {
    if (!(norms[j] > 0)) throw std::domain_error("moisture: zero predictor spread");
    center[j] = checked(-means[j] / norms[j]);
  }
  for (std::size_t i = 0; i < n; ++i) {
    design(i, 0) = 1;
    for (std::size_t j = 1; j < p; ++j)
      design(i, j) = (points[i][j] /= norms[j]);
  }
  auto qr = calx::linalg::qr(std::move(design), true, 1e-10);
  if (qr.rank != p) throw std::domain_error("moisture: aliased space-time predictors");
  info.center_leverage = leverage(center, qr);
  std::vector<double> y(n), denominator(n), leverages(n);
  for (std::size_t j = 0; j < p; ++j) {
    if (j) {
      Row unit{};
      unit[j] = 1;
      info.max_inflation = std::max(info.max_inflation, leverage(unit, qr));
    }
    y[j] = 1;
    auto column = calx::linalg::apply_q(qr, y);
    for (std::size_t i = 0; i < n; ++i)
      leverages[i] += column[i] * column[i];
    y[j] = 0;
  }
  for (std::size_t i = 0; i < n; ++i) {
    double h = std::min(checked(leverages[i]), 1.);
    info.max_leverage = std::max(info.max_leverage, h);
    denominator[i] = 1 - h;
    if (denominator[i] <= 1e-8) validation.reset();
  }
  std::array<Row, 5> fit{};
  for (std::size_t k = 0; k < fit.size(); ++k) {
    for (std::size_t i = 0; i < n; ++i)
      y[i] = responses(observations[i])[k];
    auto c = calx::linalg::least_squares(qr, y);
    fit[k][0] = predict(center, c);
    for (std::size_t j = 1; j < p; ++j)
      fit[k][j] = checked(c[j] / norms[j]);
    if (validation && groups.empty() && (k == 0 || k >= 3)) {
      for (std::size_t i = 0; i < n; ++i) {
        auto& v = component(validation->errors[i], k);
        v = checked(v + weight * (predict(points[i], c) - y[i]) / denominator[i]);
      }
    }
  }
  for (auto& [id, held] : groups) {
    if (!validation) break;
    if (!validate_block(held, points, observations, p, weight, *validation)) validation.reset();
  }
  const auto& [q, u, v, qu, qv] = fit;
  result.terms = {
      q[0], {qu[0], qv[0]}, checked(-qu[1] - qv[2]), checked(-u[0] * q[1] - v[0] * q[2]), checked(-q[0] * (u[1] + v[2])),
      {}};
  if (plan.temporal) result.terms.tendency = q[3];
  return result;
}
inline void add(Budget& result, const Level& plane, double w) {
  auto& total = result.integrated;
  auto& [pressure, terms, d] = plane;
  auto accumulate = [&](double& a, double b) { a = checked(a + w * b); };
  accumulate(total.water, terms.water);
  accumulate(total.transport.east, terms.transport.east);
  accumulate(total.transport.north, terms.transport.north);
  accumulate(total.advection, terms.advection);
  accumulate(total.mass, terms.mass);
  accumulate(total.convergence, terms.convergence);
  if (terms.tendency) accumulate(*total.tendency, *terms.tendency);
  auto& worst = result.worst;
  worst.max_leverage = std::max(worst.max_leverage, d.max_leverage);
  worst.center_leverage = std::max(worst.center_leverage, d.center_leverage);
  worst.max_inflation = std::max(worst.max_inflation, d.max_inflation);
  worst.radius = std::max(worst.radius, d.radius);
  result.levels.push_back(plane);
}
} // namespace detail

// Affine model at each fixed pressure. Coordinates, wind components,
// humidity and observation time are interpolated in pressure *after*
// mapping to the central frame. No level silently loses a station.
// With no labels, withhold each sounding separately using PRESS. With
// explicit labels, withhold entire groups and refit the remaining rows.
inline Budget analyze(std::span<const Sounding> soundings, const Plan& plan, std::span<const std::size_t> labels = {}) {
  detail::valid(plan);
  const auto n = soundings.size();
  detail::require(n > (plan.temporal ? 4u : 3u), "moisture: insufficient sounding count");
  detail::require(labels.empty() || labels.size() == n, "moisture: invalid prediction labels");
  detail::Groups groups;
  for (std::size_t i = 0; i < labels.size(); ++i)
    groups[labels[i]].push_back(i);
  detail::require(groups.size() != 1, "moisture: need two or more prediction groups");
  for (auto& sounding : soundings)
    detail::supported(sounding, plan.layer);
  const std::optional<detail::Frame> origin(plan.center);
  Budget out;
  if (plan.temporal) out.integrated.tendency = 0;
  out.validation.emplace();
  out.validation->errors.resize(n);
  std::vector<Omission> observed(n);
  std::vector<std::size_t> cursor(n, 1);
  std::vector<detail::Node> points(n);
  const auto& p = plan.pressures;
  for (std::size_t j = 0; j < p.size(); ++j) {
    for (std::size_t i = 0; i < n; ++i) {
      auto& r = soundings[i];
      auto& k = cursor[i];
      while (r[k].pressure > p[j])
        ++k;
      const auto a = detail::map(r[k - 1], origin), b = detail::map(r[k], origin);
      points[i] = detail::interpolate(a, b, p[j]);
    }
    const auto weight = (p[j == 0 ? 0 : j - 1] - p[std::min(j + 1, p.size() - 1)]) / (2 * gravity);
    for (std::size_t i = 0; i < n; ++i)
      for (auto k : {0u, 3u, 4u}) {
        auto& v = detail::component(observed[i], k);
        v = detail::checked(v + weight * detail::responses(points[i])[k]);
      }
    auto level = detail::plane(points, plan, weight, out.validation, groups);
    detail::add(out, level, weight);
  }
  if (out.validation) {
    auto& v = *out.validation;
    if (groups.empty())
      for (std::size_t i = 0; i < n; ++i)
        groups[i].push_back(i);
    v.groups = groups.size();
    for (auto k : {0u, 3u, 4u}) {
      long double total = 0;
      for (auto& obs : observed)
        total += detail::component(obs, k);
      for (auto& [id, held] : groups) {
        auto sum = total;
        for (auto i : held)
          sum -= detail::component(observed[i], k);
        auto mean = detail::checked(double(sum / (n - held.size())));
        auto& rms = k == 0 ? v.baseline_water_rms : v.baseline_vector_rms;
        for (auto i : held)
          rms = detail::checked(std::hypot(rms, mean - detail::component(observed[i], k)));
      }
    }
    v.baseline_water_rms /= std::sqrt(double(n));
    v.baseline_vector_rms /= std::sqrt(double(n));
    for (auto& e : v.errors) {
      v.water_rms = detail::checked(std::hypot(v.water_rms, e.water));
      v.vector_rms = detail::checked(std::hypot(v.vector_rms, e.transport.magnitude()));
    }
    v.water_rms /= std::sqrt(double(n));
    v.vector_rms /= std::sqrt(double(n));
  }
  return out;
}
} // namespace climate::moisture
