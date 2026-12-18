// Statistical equilibrium of an isolated line ladder in a homogeneous cloud.
// Units are K, cm^-3, cm^-2, km/s. Radiative and collisional rates are s^-1.
#pragma once

#include <astrochemistry/lines/lamda.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/quadrature/gauss.hpp>

#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <span>

namespace astrochemistry::lines {
enum class Geometry { sphere, lvg_slab };
struct Cloud {
  double kinetic;
  std::map<int, double> density;
  double column;
  double width; // Gaussian FWHM on the sphere, total velocity span for LVG
  double background = 2.7255;
  Geometry geometry = Geometry::sphere;
};
struct Options {
  double tolerance = 1e-10;
  std::size_t max_iterations = 500;
  double relaxation = 0.6;
};

inline std::vector<double> boltzmann(const Species& s, double kelvin) {
  s.validate();
  if (!(kelvin > 0 && std::isfinite(kelvin))) throw std::invalid_argument("invalid level temperature");
  std::vector<double> p;
  double z = 0;
  for (auto [e, g] : s.levels) {
    p.push_back(g * std::exp(-kelvin_per_cm * (e - s.levels[0].inverse_cm) / kelvin));
    z += p.back();
  }
  if (!std::isfinite(z)) throw std::overflow_error("level partition");
  for (double& x : p)
    x /= z;
  return p;
}

namespace detail {
inline const double gaussian = 2 * std::sqrt(std::numbers::ln2 / std::numbers::pi);
inline double transmission_factor(double t) { return t == 0 ? 1 : -std::expm1(-t) / t; }
} // namespace detail

// Diameter optical depth for a static sphere. The LVG slab uses the depth
// of the radiatively connected region. Inverted lines require another model.
inline double escape_probability(double tau, Geometry g) {
  if (!(tau >= 0 && std::isfinite(tau))) throw std::domain_error("negative or invalid optical depth");
  if (g == Geometry::lvg_slab) return detail::transmission_factor(3 * tau);
  if (g != Geometry::sphere) throw std::invalid_argument("unknown geometry");
  if (tau < 0.05)
    return 1 + tau * (-3. / 8 + tau * (.1 + tau * (-1. / 48 + tau * (1. / 280 + tau * (-1. / 1920 + tau / 15120)))));
  const double q = 1 / tau;
  return 1.5 * q * (1 - 2 * q * q + 2 * q * (1 + q) * std::exp(-tau));
}

struct Line {
  double ghz, tau, excitation, beta;
  double thin_peak; // the numerator of the transfer solution before attenuation, K
  double width;
  Geometry geometry;

  // Central ray above the incident background, in Rayleigh-Jeans kelvin.
  double brightness(double velocity = 0) const {
    if (!std::isfinite(velocity)) throw std::invalid_argument("invalid velocity");
    double u = velocity / width;
    double shape = geometry == Geometry::sphere ? std::exp(-4 * std::numbers::ln2 * u * u) : double(std::abs(u) <= .5);
    return thin_peak * shape * detail::transmission_factor(tau * shape);
  }
  double integrated() const {
    if (geometry == Geometry::lvg_slab) return width * brightness();
    // Integration in units of FWHM includes opacity broadening.
    static const auto q = calx::quadrature::gauss_legendre(64);
    return 2 * width * q.on(0, std::sqrt((45 + std::log1p(tau)) / (4 * std::numbers::ln2)), [&](double u) {
      return brightness(width * u);
    });
  }
};
struct Solution {
  std::vector<double> population;
  std::vector<Line> lines;
  std::size_t iterations;
  double residual; // max fractional imbalance, with a numerical floor for empty levels
};

namespace detail {
using calx::linalg::Matrix;
inline Matrix collisions(const Species& s, const Cloud& c) {
  Matrix rates(s.levels.size());
  for (const auto& [id, d] : c.density) {
    auto it = std::ranges::find(s.partners, id, &Partner::id);
    if (it == s.partners.end() || d < 0 || !std::isfinite(d))
      throw std::invalid_argument("unknown collider or invalid density");
    if (!d) continue;
    const auto& t = it->temperature;
    if (c.kinetic < t.front() || c.kinetic > t.back()) throw std::out_of_range("collision temperature outside table");
    const auto j = std::size_t(std::lower_bound(t.begin(), t.end(), c.kinetic) - t.begin());
    const double f = j ? (c.kinetic - t[j - 1]) / (t[j] - t[j - 1]) : 0;
    for (const auto& [u, l, r] : it->collisions) {
      double down = d * (j ? std::lerp(r[j - 1], r[j], f) : r.front());
      double up = down * (s.levels[u].weight / s.levels[l].weight) *
                  std::exp(-kelvin_per_cm * (s.levels[u].inverse_cm - s.levels[l].inverse_cm) / c.kinetic);
      rates(u, l) += down;
      rates(l, u) += up;
    }
  }
  return rates;
}
// Fix n_0=1, solve only excited levels and normalize afterwards. This avoids
// recovering the least populated state by subtraction from unity.
inline std::vector<double> populations(const Matrix& rates) {
  // A pinned ground population only defines a unique solution if every
  // state can return to it. Do not infer connectivity from rounded pivots.
  std::vector<bool> reached(rates.n);
  std::vector<std::size_t> stack{0};
  reached[0] = true;
  while (!stack.empty()) {
    const auto j = stack.back();
    stack.pop_back();
    for (std::size_t i = 0; i < rates.n; ++i) {
      if (!(rates(i, j) >= 0 && std::isfinite(rates(i, j)))) throw std::domain_error("invalid rate");
      if (!reached[i] && rates(i, j) > 0) {
        reached[i] = true;
        stack.push_back(i);
      }
    }
  }
  if (std::ranges::find(reached, false) != reached.end())
    throw std::domain_error("levels without a path to the ground state require a separate population model");
  Matrix a(rates.n - 1);
  std::vector<double> rhs(a.n);
  for (std::size_t i = 1; i < rates.n; ++i) {
    rhs[i - 1] = rates(0, i);
    for (std::size_t j = 0; j < rates.n; ++j) {
      a(i - 1, i - 1) += rates(i, j);
      if (j) a(i - 1, j - 1) -= rates(j, i);
    }
  }
  auto p = calx::linalg::solve(std::move(a), std::move(rhs));
  p.insert(p.begin(), 1);
  double total = std::accumulate(p.begin(), p.end(), 0.);
  if (!std::isfinite(total)) throw std::runtime_error("nonfinite population");
  for (double& v : p) {
    if (v < 0) throw std::runtime_error("negative population");
    v /= total;
  }
  return p;
}

inline double imbalance(const Matrix& r, std::span<const double> p) {
  double worst = 0;
  for (std::size_t i = 0; i < r.n; ++i) {
    double in = 0, out = 0;
    for (std::size_t j = 0; j < r.n; ++j) {
      in += r(j, i) * p[j];
      out += r(i, j) * p[i];
    }
    if (!std::isfinite(in + out)) throw std::runtime_error("nonfinite level balance");
    worst = std::max(worst, std::abs(in - out) / std::max(1e-40, in + out));
  }
  return worst;
}
} // namespace detail

inline Solution solve(const Species& s, const Cloud& c, Options opt = {}) {
  s.validate();
  if (!(c.kinetic > 0 && c.background >= 0 && c.column >= 0 && c.width > 0 &&
        std::isfinite(c.kinetic + c.background + c.column + c.width) && opt.tolerance > 0 && opt.tolerance < 1 &&
        opt.relaxation > 0 && opt.relaxation <= 1 && opt.max_iterations > 0))
    throw std::invalid_argument("nonphysical cloud or iteration settings");
  const auto collision = detail::collisions(s, c);
  // Use optically thin rates for the initial state. Each later pass uses
  // the same populations in both the opacity and the residual.
  Solution out{};
  auto rates = collision;
  for (std::size_t pass = 0;; ++pass) {
    rates = collision;
    out.lines.clear();
    for (const auto& [u, l, a, ghz] : s.lines) {
      const double ratio = s.levels[u].weight / s.levels[l].weight;
      const double hnu = si::planck * (ghz * 1e9) / si::boltzmann;
      const double bg = c.background == 0 ? 0 : 1 / std::expm1(hnu / c.background);
      double beta = 1;
      if (pass) {
        const double upper = out.population[u], lower = ratio * out.population[l];
        const double lambda = si::speed_of_light / (ghz * 1e9);
        const double scale = a * lambda * lambda * lambda / (8 * std::numbers::pi) * (10 * c.column / c.width) *
                             (c.geometry == Geometry::sphere ? detail::gaussian : 1);
        const double tau = scale * (lower - upper);
        beta = escape_probability(tau, c.geometry);
        // No division by population difference. Equal populations per sublevel
        // can have zero opacity and nonzero spontaneous emission.
        const double amp = hnu * scale * (upper - bg * (lower - upper));
        const double tex = upper == 0       ? 0
                           : lower == upper ? std::numeric_limits<double>::infinity()
                                            : hnu / std::log1p((lower - upper) / upper);
        if (!std::isfinite(amp)) throw std::runtime_error("nonfinite line brightness");
        out.lines.push_back({ghz, tau, tex, beta, amp, c.width, c.geometry});
      }
      rates(u, l) += beta * a * (1 + bg);
      rates(l, u) += beta * a * ratio * bg;
    }
    if (pass) {
      out.iterations = pass;
      out.residual = detail::imbalance(rates, out.population);
      if (out.residual <= opt.tolerance) return out;
      if (pass == opt.max_iterations) throw std::runtime_error("statistical equilibrium did not converge");
    }
    auto next = detail::populations(rates);
    if (!pass)
      out.population = std::move(next);
    else
      for (std::size_t i = 0; i < next.size(); ++i)
        out.population[i] = std::lerp(out.population[i], next[i], opt.relaxation);
  }
}
} // namespace astrochemistry::lines
