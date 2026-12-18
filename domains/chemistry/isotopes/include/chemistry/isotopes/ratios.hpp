// Stable isotope ratios, shared denominators and a two-instrument calibration with errors on both axes.
#pragma once

#include <chemistry/isotopes/composition.hpp>

#include <optional>

namespace chemistry::isotopes {

struct Measurement {
  double value;
  double sd;
};

namespace detail {
inline void validate(Measurement m) {
  if (!std::isfinite(m.value) || !nonnegative(m.sd))
    throw std::invalid_argument("isotopes: invalid observation or uncertainty");
}
inline long double variance(long double first, long double second, double correlation) {
  if (!(correlation >= -1 && correlation <= 1)) throw std::invalid_argument("isotopes: invalid correlation");
  // Equivalent to a^2 + b^2 + 2*r*a*b, stable near complete cancellation.
  const long double sum = first + correlation * second;
  return sum * sum + (1.L - correlation) * (1.L + correlation) * second * second;
}
} // namespace detail

// The reference R may be a standard ratio or the stochastic ratio of a clumped species.
// Both output quantities are in per mil. Propagation is first order.
inline Measurement delta(Measurement sample, Measurement reference, double correlation = 0) {
  detail::validate(sample);
  detail::validate(reference);
  if (sample.value < 0 || reference.value <= 0) throw std::invalid_argument("isotopes: invalid isotope ratio");
  const long double scale = 1000.L / reference.value;
  const long double r = static_cast<long double>(sample.value) / reference.value;
  return {detail::finite(scale * (sample.value - reference.value)),
          detail::finite(scale * std::sqrt(detail::variance(sample.sd, -r * reference.sd, correlation)))};
}

// Convert n-1 delta values and reference isotope/light ratios to all n atom fractions.
inline std::vector<double> fractions(std::span<const double> per_mil, std::span<const double> reference) {
  if (per_mil.empty() || per_mil.size() != reference.size())
    throw std::invalid_argument("isotopes: inconsistent isotope ratio vectors");
  std::vector<double> f{1};
  long double sum = 1;
  for (std::size_t j = 0; j < per_mil.size(); ++j) {
    if (!detail::positive(reference[j]) || !std::isfinite(per_mil[j]) || per_mil[j] < -1000)
      throw std::invalid_argument("isotopes: invalid delta or reference ratio");
    f.push_back(detail::finite(reference[j] * ((1000.L + per_mil[j]) / 1000)));
    sum += f.back();
  }
  for (auto& p : f)
    p = detail::finite(p / sum);
  return f;
}

struct Pair {
  Measurement x, y;
  double correlation = 0; // within row
};

// The three integrated signals are independent. The two derived deltas are correlated.
inline Pair shared_reference(Measurement common, Measurement first, Measurement second, double first_ratio,
                             double second_ratio) {
  detail::validate(common);
  detail::validate(first);
  detail::validate(second);
  if (common.value <= 0 || first.value < 0 || second.value < 0 || !detail::positive(first_ratio) ||
      !detail::positive(second_ratio))
    throw std::invalid_argument("isotopes: positive common signal and reference ratios required");
  const auto evaluate = [&](Measurement m, double ratio) {
    const long double scale = 1000.L / common.value / ratio;
    const long double shared = scale * m.value * common.sd / common.value;
    const long double sd = std::hypot(scale * m.sd, shared);
    return std::pair{Measurement{detail::finite(scale * m.value - 1000), detail::finite(sd)}, sd == 0 ? 0.L : shared / sd};
  };
  const auto [x, rx] = evaluate(first, first_ratio);
  const auto [y, ry] = evaluate(second, second_ratio);
  return {x, y, static_cast<double>(rx * ry)};
}

enum class Scale { linear, logarithmic };

// x = delta-17, y = delta-18, both in per mil. Specify the exponent and convention explicitly.
inline Measurement anomaly(Pair pair, double beta, Scale scale) {
  detail::validate(pair.x);
  detail::validate(pair.y);
  if (!detail::positive(beta) || pair.x.value < -1000 || pair.y.value < -1000)
    throw std::invalid_argument("isotopes: invalid anomaly inputs");
  const auto transform = [&](Measurement m) {
    if (scale == Scale::linear) return m;
    if (m.value <= -1000) throw std::invalid_argument("isotopes: logarithmic delta undefined at zero ratio");
    return Measurement{detail::finite(1000 * std::log1p(m.value / 1000.L)),
                       detail::finite(1000.L * m.sd / (1000.L + m.value))};
  };
  const auto a = transform(pair.x), b = transform(pair.y);
  return {detail::finite(a.value - static_cast<long double>(beta) * b.value),
          detail::finite(std::sqrt(detail::variance(a.sd, -static_cast<long double>(beta) * b.sd, pair.correlation)))};
}

struct Calibration {
  double intercept, slope;
  double variance_intercept, variance_slope, covariance;
  double chi_square;
  std::size_t iterations;
  bool converged;
  std::vector<double> adjusted_x; // estimated true coordinates of the standards or paired samples
};

struct YorkOptions {
  std::optional<double> initial_slope;
  double tolerance = 1e-12;
  std::size_t max_iterations = 200;
};

// York iteration for the functional errors-in-variables model. Independent rows,
// known standard deviations and correlation. Fixed x coordinates are permitted.
inline Calibration calibrate(std::span<const Pair> rows, YorkOptions options = {}) {
  if (rows.size() < 2 || !options.max_iterations || !detail::positive(options.tolerance) ||
      (options.initial_slope && !std::isfinite(*options.initial_slope)))
    throw std::invalid_argument("isotopes: invalid calibration data or solver options");
  for (const auto& r : rows) {
    detail::validate(r.x);
    detail::validate(r.y);
    if (!detail::positive(r.y.sd) || !(std::abs(r.correlation) < 1) || (r.x.sd == 0 && r.correlation != 0))
      throw std::invalid_argument("isotopes: singular or inconsistent error model");
  }
  struct Work {
    long double weight, adjustment, adjusted;
  };
  std::vector<Work> work(rows.size());
  long double b = options.initial_slope.value_or(0);
  // A weighted regression on the observed x initializes the fit when no slope is given.
  if (!options.initial_slope) {
    long double sum = 0, mx = 0, my = 0, xx = 0, xy = 0;
    for (const auto& r : rows) {
      const long double w = 1.L / r.y.sd / r.y.sd, dx = r.x.value - mx, dy = r.y.value - my;
      sum += w;
      mx += dx * w / sum;
      my += dy * w / sum;
      xx += w * dx * (r.x.value - mx);
      xy += w * dx * (r.y.value - my);
    }
    if (!(xx > 0)) throw std::domain_error("isotopes: calibration has no spread in x");
    b = xy / xx;
  }
  std::size_t iterations = 0;
  bool converged = false;
  for (;;) {
    long double sum = 0, mx = 0, my = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const auto& r = rows[i];
      const long double var = detail::variance(r.y.sd, -b * r.x.sd, r.correlation);
      const long double w = 1 / var;
      if (!(w > 0 && std::isfinite(w))) throw std::range_error("isotopes: calibration weight out of range");
      work[i] = {w, (b * r.x.sd - r.correlation * static_cast<long double>(r.y.sd)) * r.x.sd * w, 0};
      sum += w;
      mx += (r.x.value - mx) * (w / sum);
      my += (r.y.value - my) * (w / sum);
    }
    const long double a = my - b * mx;
    long double numerator = 0, denominator = 0, adjusted = 0, q = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const auto& r = rows[i];
      const long double x = r.x.value - mx, y = r.y.value - my, residual = y - b * x;
      auto& info = work[i];
      const long double beta = x + info.adjustment * residual;
      info.adjusted = mx + beta;
      numerator += info.weight * beta * y;
      denominator += info.weight * beta * x;
      q += info.weight * residual * residual;
      adjusted += (info.weight / sum) * info.adjusted;
    }
    if (converged || iterations == options.max_iterations) {
      // The York fixed point can also be a maximum of the profile likelihood
      // loss (e.g. data symmetric about a vertical line). Check the profile
      // curvature after eliminating the intercept.
      long double spread = 0, curvature = 0, correction = 0;
      for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        const auto& p = work[i];
        const long double residual = (r.y.value - my) - b * (r.x.value - mx);
        const long double dx = (r.x.value - mx) + 2 * p.adjustment * residual;
        curvature += p.weight * dx * dx - std::pow(r.x.sd * p.weight * residual, 2);
        correction += p.weight * dx;
      }
      curvature -= correction * correction / sum;
      if (converged && !(curvature > 0)) throw std::domain_error("isotopes: York fixed point is not an isolated minimum");
      std::vector<double> values;
      for (const auto& p : work) {
        spread += p.weight * (p.adjusted - adjusted) * (p.adjusted - adjusted);
        values.push_back(detail::finite(p.adjusted));
      }
      if (!(spread > 0)) throw std::domain_error("isotopes: unresolved calibration slope");
      return {detail::finite(a),
              detail::finite(b),
              detail::finite(1 / sum + adjusted * adjusted / spread),
              detail::finite(1 / spread),
              detail::finite(-adjusted / spread),
              detail::finite(q),
              iterations,
              converged,
              std::move(values)};
    }
    if (denominator == 0) throw std::domain_error("isotopes: vertical or unresolved calibration");
    const long double next = numerator / denominator;
    detail::finite(next);
    converged = std::abs(next - b) <= options.tolerance * (1 + std::abs(b));
    b = next;
    ++iterations;
  }
}

struct Interval {
  double lower, upper;
};

// Invert the prediction test with the fitted parameter covariance (Fieller's construction).
// A slope compatible with zero may yield two rays or the entire real line.
inline std::vector<Interval> inverse(const Calibration& fit, Measurement new_y, double critical = 1.959963984540054) {
  detail::validate(new_y);
  if (!fit.converged || !detail::positive(critical) || !std::isfinite(fit.intercept) || !std::isfinite(fit.slope) ||
      !detail::nonnegative(fit.variance_intercept) || !detail::nonnegative(fit.variance_slope) ||
      !std::isfinite(fit.covariance) ||
      std::abs(fit.covariance) > std::sqrt(fit.variance_intercept) * std::sqrt(fit.variance_slope) * (1 + 1e-12))
    throw std::invalid_argument("isotopes: invalid or unconverged calibration");
  const long double z2 = static_cast<long double>(critical) * critical;
  const long double b = fit.slope, y = static_cast<long double>(new_y.value) - fit.intercept;
  const long double A = b * b - z2 * fit.variance_slope, D = b * y + z2 * fit.covariance,
                    C = y * y - z2 * (fit.variance_intercept + static_cast<long double>(new_y.sd) * new_y.sd);
  constexpr double inf = std::numeric_limits<double>::infinity();
  if (A == 0) {
    if (D > 0) return {{detail::finite(C / (2 * D)), inf}};
    if (D < 0) return {{-inf, detail::finite(C / (2 * D))}};
    if (C <= 0) return {{-inf, inf}};
    return {};
  }
  const long double disc = D * D - A * C;
  if (disc < 0) {
    if (A > 0) return {};
    return {{-inf, inf}};
  }
  if (disc == 0 && A < 0) return {{-inf, inf}};
  const long double q = D + std::copysign(std::sqrt(disc), D);
  double x = detail::finite(q / A), other = detail::finite(q == 0 ? 0 : C / q);
  if (other < x) std::swap(x, other);
  if (A > 0) return {{x, other}};
  return {{-inf, x}, {other, inf}};
}
} // namespace chemistry::isotopes
