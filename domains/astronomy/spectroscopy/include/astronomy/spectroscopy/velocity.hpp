// Profile-likelihood radial velocities from multiple observed spectral windows.
#pragma once
#include <astronomy/spectroscopy/spectrum.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/optimisation/minimise.hpp>
#include <calx/solvers/roots.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::spectroscopy {

struct Pixel {
  double wavelength_nm, flux, sigma;
  double width = 0;     // c times the full log-wavelength width, in m/s
  bool masked = false;
};

struct Order {
  SpectralTemplate spectrum;
  std::vector<Pixel> pixels;
  int degree = 2;      // independent multiplicative continuum for this window
};

struct OrderFit {
  double chi2 = 0;
  std::vector<double> continuum;  // ascending Chebyshev coefficients
  std::vector<double> model;      // active pixels in input order
};

struct Search {
  double low, high, step;         // m/s, inclusive bounds and maximum grid interval
  double delta_chi2 = 1;
  double tolerance = 1e-4;       // m/s, numerical refinement
};

struct ProfilePoint {
  double velocity, chi2;
};

struct Interval {
  double low, high;
  bool low_clipped, high_clipped;
};

struct VelocityFit {
  double velocity = 0, chi2 = 0;
  std::size_t pixels = 0, dof = 0;
  std::vector<OrderFit> orders;
  std::vector<ProfilePoint> grid;
  std::vector<Interval> intervals;  // all resolved components of the likelihood set
};

namespace detail {
// At every trial the same unmasked rows enter the likelihood. A template
// without the necessary margin for the full search raises out_of_range.
class Window {
  const Order& order_;
  std::vector<double> x_, width_, y_;
  calx::linalg::Rectangular basis_;   // T_j in detector coordinates, divided by sigma
  std::vector<double> sigma_;

 public:
  explicit Window(const Order& order) : order_(order) {
    if (order.degree < 0 || order.degree > 6)
      throw std::invalid_argument("continuum degree outside [0,6]");
    for (auto p : order.pixels) if (!p.masked) {
      const double x = order.spectrum.coordinate(p.wavelength_nm);
      if (!(p.sigma > 0 && std::isfinite(p.sigma) && std::isfinite(p.flux / p.sigma) &&
            std::isfinite(1 / p.sigma) && p.width >= 0 && std::isfinite(p.width) &&
            (x_.empty() || x > x_.back())))
        throw std::invalid_argument("expected valid spectral pixels in increasing wavelength order");
      x_.push_back(x);
      width_.push_back(p.width);
      y_.push_back(p.flux / p.sigma);
      sigma_.push_back(p.sigma);
    }
    const auto columns = static_cast<std::size_t>(order.degree) + 1;
    if (x_.size() <= columns + 1)
      throw std::invalid_argument("too few active pixels for continuum and velocity");
    basis_ = calx::linalg::Rectangular(x_.size(), columns);
    for (std::size_t i = 0; i < x_.size(); ++i) {
      const double t = 2 * (x_[i] - x_.front()) / (x_.back() - x_.front()) - 1;
      basis_(i, 0) = 1 / sigma_[i];
      if (columns > 1) basis_(i, 1) = t / sigma_[i];
      for (std::size_t j = 2; j < columns; ++j)
        basis_(i,j) = 2*t*basis_(i,j-1) - basis_(i,j-2);
    }
  }
  std::size_t size() const { return x_.size(); }
  std::size_t parameters() const { return basis_.cols; }

  double profile(double shift, OrderFit* out) const {
    auto a = basis_;
    for (std::size_t i = 0; i < size(); ++i) {
      const double t = order_.spectrum.sample(x_[i] - shift, width_[i]);
      for (std::size_t j = 0; j < a.cols; ++j) {
        a(i,j) *= t;
        if (!std::isfinite(a(i,j))) throw std::domain_error("nonfinite template design");
      }
    }
    const auto q = calx::linalg::qr(std::move(a), true, 1e-12);
    if (q.rank != parameters()) throw std::domain_error("singular continuum fit");
    // The trailing components of Q^T y are the residual in orthogonal coordinates.
    const auto z = calx::linalg::apply_qt(q, y_);
    double chi2 = 0;
    for (std::size_t i = q.rank; i < size(); ++i) chi2 += z[i] * z[i];
    if (out) {
      out->chi2 = chi2;
      out->continuum = calx::linalg::least_squares(q, y_);
      out->model.resize(size());
      for (std::size_t i = 0; i < size(); ++i) {
        double scale = 0;
        for (std::size_t j = 0; j < parameters(); ++j) scale += basis_(i,j) * out->continuum[j];
        out->model[i] = order_.spectrum.sample(x_[i] - shift, width_[i]) * sigma_[i] * scale;
        if (!std::isfinite(out->model[i])) throw std::domain_error("nonfinite fitted spectrum");
      }
    }
    return chi2;
  }
};

inline double profile(std::span<const Window> windows, double velocity, std::vector<OrderFit>* out = nullptr) {
  const double shift = log_shift(velocity);
  double chi2 = 0;
  if (out) out->resize(windows.size());
  for (std::size_t j = 0; j < windows.size(); ++j)
    chi2 += windows[j].profile(shift, out ? &(*out)[j] : nullptr);
  if (!std::isfinite(chi2)) throw std::domain_error("nonfinite spectral chi-square");
  return chi2;
}
}  // namespace detail

// Maximum-likelihood velocity and a profile set for independent Gaussian
// flux errors. Aliases closer than the initial grid spacing may be missed.
inline VelocityFit fit_velocity(std::span<const Order> orders, Search search) {
  const double span = search.high - search.low;
  if (orders.empty() || !(span > 0 && std::abs(search.low) < c && std::abs(search.high) < c &&
      search.step > 0 && std::isfinite(search.step) && search.tolerance > 0 &&
      search.tolerance < std::min(search.step, span / 2) &&
      search.delta_chi2 > 0 && std::isfinite(search.delta_chi2)))
    throw std::invalid_argument("invalid velocity search or empty spectrum");
  const double steps = std::max(2., std::ceil(span / search.step));
  if (steps > 1000000) throw std::length_error("velocity grid exceeds one million intervals");
  const auto n = static_cast<std::size_t>(steps);
  std::vector<detail::Window> windows;
  VelocityFit fit;
  std::size_t parameters = 1;
  for (const auto& o : orders) {
    const auto& w = windows.emplace_back(o);
    fit.pixels += w.size();
    parameters += w.parameters();
  }
  fit.dof = fit.pixels - parameters;
  auto chi = [&](double v) { return detail::profile(windows, v); };
  auto& grid = fit.grid;
  for (std::size_t i = 0; i <= n; ++i) {
    const double v = std::lerp(search.low, search.high, double(i) / steps);
    if (i && !(v > grid.back().velocity)) throw std::invalid_argument("unrepresentable velocity grid");
    grid.push_back({v, chi(v)});
  }
  auto profile = grid;
  // Refine every resolved extremum, including candidate minima closer to a
  // boundary than half a step. Work in a local offset to keep Brent accurate
  // for a small uncertainty on a large systemic velocity.
  for (std::size_t i = 0; i <= n; ++i) {
    const double f = grid[i].chi2;
    const auto left = i ? i-1 : i, right = std::min(i+1, n);
    const double a = grid[left].chi2, b = grid[right].chi2;
    if (f == a && f == b) continue;
    const bool minimum = f <= a && f <= b;
    if (!minimum && !(i && i < n && f >= a && f >= b)) continue;
    const double v = grid[i].velocity;
    const auto r = calx::optimisation::brent_minimise(
        [&](double d) { return (minimum ? 1 : -1) * chi(v + d); },
        grid[left].velocity - v, grid[right].velocity - v, search.tolerance);
    if (!r.converged) throw std::runtime_error("velocity refinement failed");
    const double y = minimum ? r.f : -r.f;
    if (minimum ? y < f : y > f) profile.push_back({v + r.x, y});
  }
  std::sort(profile.begin(), profile.end(), [](auto a, auto b) { return a.velocity < b.velocity; });
  const auto [lo, hi] = std::minmax_element(profile.begin(), profile.end(),
                                            [](auto a, auto b) { return a.chi2 < b.chi2; });
  if (hi->chi2 - lo->chi2 <= 1e-11 * std::max(1., hi->chi2))
    throw std::domain_error("no resolved Doppler information");
  fit.velocity = lo->velocity;
  fit.chi2 = detail::profile(windows, fit.velocity, &fit.orders);
  const double level = fit.chi2 + search.delta_chi2;
  if (!(level > fit.chi2 && std::isfinite(level))) throw std::domain_error("unrepresentable profile threshold");
  auto inside = [&](ProfilePoint p) { return p.chi2 <= level; };
  Interval interval{search.low, search.high, true, true};
  for (std::size_t i = 1; i < profile.size(); ++i) {
    if (inside(profile[i-1]) == inside(profile[i])) continue;
    const auto r = calx::solvers::brent([&](double v) { return chi(v) - level; },
                                         profile[i-1].velocity, profile[i].velocity, search.tolerance);
    if (!r.converged) throw std::runtime_error("profile limit refinement failed");
    if (inside(profile[i])) interval = {r.x, search.high, false, true};
    else {
      interval.high = r.x;
      interval.high_clipped = false;
      fit.intervals.push_back(interval);
    }
  }
  if (inside(profile.back())) fit.intervals.push_back(interval);
  return fit;
}
}  // namespace astronomy::spectroscopy
