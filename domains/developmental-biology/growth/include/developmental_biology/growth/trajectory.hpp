// Constant-speed geodesic regression for corresponding planar landmarks.
#pragma once
#include <developmental_biology/growth/landmarks.hpp>

namespace developmental_biology::growth {

// A time axis centered at the sample mean with a unit training span.
// Keep the centering offset separate to retain precision for large epochs.
class ObservationTimes {
  double first_, span_, offset_ = 0., variance_ = 0.;

public:
  explicit ObservationTimes(const std::vector<double>& times) {
    if (times.size() < 2) throw std::invalid_argument("at least two observations required");
    for (auto t : times)
      if (!std::isfinite(t)) throw std::invalid_argument("nonfinite observation time");
    auto [lo, hi] = std::minmax_element(times.begin(), times.end());
    first_ = *lo;
    span_ = *hi - first_;
    if (!(span_ > 0 && std::isfinite(span_))) throw std::invalid_argument("times need a positive finite span");
    long double total = 0;
    for (auto t : times)
      total += (t - first_) / span_;
    offset_ = static_cast<double>(total / times.size());
    for (auto t : times) {
      auto u = coordinate(t);
      variance_ += u * u / times.size();
    }
  }
  double coordinate(double t) const {
    const double delta = t - first_;
    const double u = (std::isfinite(delta) ? delta / span_ : t / span_ - first_ / span_) - offset_;
    if (!std::isfinite(u)) throw std::invalid_argument("nonfinite time coordinate");
    return u;
  }
  double variance() const { return variance_; }
  double span() const { return span_; }
  // Rounded to the nearest representable epoch. Use fit.center for the true center shape.
  double origin() const { return std::fma(offset_, span_, first_); }
};

struct Trajectory {
  ObservationTimes times;
  Shape center;
  Landmarks velocity; // tangent at center, radians per training span
  double mean_squared_distance = 0, residual = 0;
  std::size_t iterations = 0;
  bool converged = false;

  double arc_length() const { return detail::norm(velocity); }
  double speed() const {
    auto rate = arc_length() / times.span();
    if (!std::isfinite(rate)) throw std::overflow_error("shape speed out of range");
    return rate;
  }
  Shape predict(double t) const {
    auto u = times.coordinate(t);
    if (std::abs(u) * arc_length() >= std::numbers::pi / 2)
      throw std::domain_error("trajectory prediction reaches the cut locus");
    return exp_map(center, detail::scale(u, velocity));
  }
};

namespace detail {
// The intrinsic metric on complex projective space has curvature 4 in
// the plane (v, i v), 1 in transverse planes and 0 along the trajectory.
// Pull a variation back through the exponential, splitting those three modes.
struct TrajectoryGradient {
  Landmarks position, velocity;
};
inline TrajectoryGradient trajectory_pullback(const Shape& center, const Landmarks& velocity, double time,
                                              const Shape& sample) {
  auto prediction = exp_map(center, scale(time, velocity));
  auto residual = transport(prediction, center, log_map(prediction, sample));
  const double speed = norm(velocity);
  auto r = time * speed;
  auto sinc = [](double x) { return x == 0 ? 1. : std::sin(x) / x; };
  if (!speed) return {residual, scale(time, residual)};
  auto axis = velocity;
  for (auto& z : axis)
    z /= speed;
  auto coefficient = inner(axis, residual);
  add(residual, -coefficient, axis);
  auto split = [&](double radial, double phase, double transverse) {
    auto v = scale(transverse, residual);
    add(v, Complex(radial * coefficient.real(), phase * coefficient.imag()), axis);
    return v;
  };
  return {split(1., std::cos(2 * r), std::cos(r)), split(time, time * sinc(2 * r), time * sinc(r))};
}
} // namespace detail

// Minimize mean squared geodesic distance. Always inspect converged. The fit
// stays in a single short arc, and can stop at the length bound.
inline Trajectory geodesic_regression(const std::vector<double>& times, const std::vector<Shape>& sample,
                                      std::size_t limit = 128, double tolerance = 1e-10) {
  if (times.size() != sample.size() || !(tolerance > 0 && std::isfinite(tolerance)))
    throw std::invalid_argument("invalid shape trajectory inputs");
  ObservationTimes grid(times);
  auto mean = intrinsic_mean(sample);
  if (!mean.converged) throw std::domain_error("initial shape mean did not converge");
  Trajectory fit{grid, mean.shape, Landmarks(mean.shape.count()), mean.mean_squared_distance};
  const double weight = 1. / sample.size();
  for (;;) {
    Landmarks position(fit.center.count()), velocity(fit.center.count());
    for (std::size_t k = 0; k < sample.size(); ++k) {
      auto update = detail::trajectory_pullback(fit.center, fit.velocity, grid.coordinate(times[k]), sample[k]);
      detail::add(position, weight, update.position);
      detail::add(velocity, weight / grid.variance(), update.velocity);
    }
    position = horizontal(fit.center, std::move(position));
    velocity = horizontal(fit.center, std::move(velocity));
    fit.residual = std::hypot(detail::norm(position), std::sqrt(grid.variance()) * detail::norm(velocity));
    fit.converged = fit.residual <= tolerance;
    if (fit.converged || fit.iterations == limit) return fit;
    bool accepted = false;
    for (double step = 1.; step >= 1e-12; step *= .5) {
      auto trial = fit;
      detail::add(trial.velocity, step, velocity);
      if (trial.arc_length() >= std::numbers::pi / 2 || step * detail::norm(position) >= std::numbers::pi / 2) continue;
      trial.center = exp_map(fit.center, detail::scale(step, position));
      trial.velocity = horizontal(trial.center, transport(fit.center, trial.center, trial.velocity));
      trial.mean_squared_distance = 0.;
      for (std::size_t k = 0; k < sample.size(); ++k) {
        auto d = distance(trial.predict(times[k]), sample[k]);
        trial.mean_squared_distance += weight * d * d;
      }
      double rounding = 32 * std::numeric_limits<double>::epsilon() * fit.mean_squared_distance;
      if (trial.mean_squared_distance <=
          fit.mean_squared_distance - 1.e-4 * step * fit.residual * fit.residual + rounding) {
        fit = std::move(trial);
        ++fit.iterations;
        accepted = true;
        break;
      }
    }
    if (!accepted) return fit;
  }
}
} // namespace developmental_biology::growth
