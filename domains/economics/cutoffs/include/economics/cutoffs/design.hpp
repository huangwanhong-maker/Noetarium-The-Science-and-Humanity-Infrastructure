// Fixed-window regression discontinuity designs. See the guide for sampling,
// continuity and bandwidth assumptions. No scores or rows are silently dropped.
#pragma once
#include <calx/linalg/qr.hpp>
#include <peira/quasi/discontinuity.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace economics::cutoffs {

using Series = std::vector<double>;
using Cluster = std::int64_t;
using Kernel = peira::quasi::Kernel;
enum class Variance { hc0, hc2, hc3, nearest };

struct Sample {
  std::span<const double> score, outcome;
  std::span<const double> uptake{};
  std::span<const Cluster> clusters{}; // omitted = independent units
};
struct Window {
  double h, b; // main and pilot half-widths, score units
};
struct Design {
  Window left, right;
  double cutoff = 0, donut = 0;
  int degree = 1;
  Kernel kernel = Kernel::triangular;
  Variance variance = Variance::hc0;
  std::size_t neighbors = 3;
};
struct Support {
  std::size_t count = 0, distinct = 0;
  double nearest = 0, furthest = 0, max_leverage = 0;
};
struct Concentration {
  double effective_n = 0, negative_mass = 0, max_abs_weight = 0;
};
struct Side {
  Support main, pilot;
  Concentration ordinary, corrected;
  std::size_t at_cutoff = 0;
};
struct Pair {
  double outcome = 0, uptake = 0;
};
struct Estimate {
  Pair jump;
  bool fuzzy = false;
  double var_y = 0, cov_yd = 0, var_d = 0;
  // Integrals of |K_side(t)| dt for the second-derivative bias bound.
  double left_load = 0, right_load = 0;
  double range_scale = 0;   // L2 norm of the cluster sums of |weight|
  Series weights;           // signed, one per original row
  std::vector<Pair> scores; // all clusters in ascending ID order (or all rows), zeros outside support
  std::size_t active_clusters = 0;
  double se() const { return std::sqrt(var_y); }
};
struct Fit {
  Side left, right;
  Estimate ordinary, corrected;
};

namespace detail {
using Real = long double;
inline void require(bool condition, const char* reason) {
  if (!condition) throw std::invalid_argument(reason);
}
inline void supported(bool condition, const char* reason) {
  if (!condition) throw std::domain_error(reason);
}
inline double checked(Real value) {
  if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<double>::max())
    throw std::overflow_error("cutoffs: nonfinite result, check scale and support");
  return static_cast<double>(value);
}
inline void validate(Sample data, Design d) {
  std::size_t n = data.score.size();
  require(n && data.outcome.size() == n && (data.uptake.empty() || data.uptake.size() == n) &&
              (data.clusters.empty() || data.clusters.size() == n),
          "cutoffs: one complete record per score");
  for (auto column : {data.score, data.outcome, data.uptake})
    for (double v : column)
      require(std::isfinite(v), "cutoffs: nonfinite score or response");
  require(std::isfinite(d.cutoff) && d.donut >= 0 && d.degree >= 1 && d.degree <= 3,
          "cutoffs: invalid cutoff, donut or degree");
  for (double width : {d.left.h, d.left.b, d.right.h, d.right.b})
    require(std::isfinite(width) && width > d.donut, "cutoffs: widths must exceed donut radius");
  require(d.kernel == Kernel::triangular || d.kernel == Kernel::epanechnikov || d.kernel == Kernel::uniform,
          "cutoffs: invalid kernel");
  require(d.variance == Variance::hc0 || d.variance == Variance::hc2 || d.variance == Variance::hc3 ||
              (d.variance == Variance::nearest && d.neighbors > 0 && data.clusters.empty()),
          "cutoffs: nearest requires positive neighbor count and independent sampling, clusters require HC residuals");
}

struct Row {
  std::size_t i;
  double distance;
};
using Rows = std::vector<Row>;
inline double power(double x, int k) {
  double z = 1;
  for (int j = 0; j < k; ++j)
    z *= x;
  return z;
}

struct Polynomial {
  Support support;
  Series weights;
  std::vector<Pair> residual;
};

// Extract one coefficient as a linear functional of the *unweighted* outcome.
// sqrt(W) X P = Q R, so the equivalent weights are sqrt(W) Q R^{-T} P^T e_j.
// Both fits use the union of the two windows. Rows outside the fitted width
// carry zero weight but still need a pilot residual when b < h.
inline Polynomial polynomial(Sample s, Design d, const Rows& rows, double width, int degree, bool pilot) {
  using namespace calx::linalg;
  std::size_t n = rows.size(), k = static_cast<std::size_t>(degree) + 1;
  Polynomial result;
  auto& u = result.support;
  u.nearest = rows.front().distance;
  Rectangular x(n, k);
  Series root(n, 0);
  for (std::size_t i = 0; i < n; ++i) {
    const double a = rows[i].distance;
    if (a >= width) break;
    const double t = a / width;
    const double kernel = peira::quasi::kernel_weight(d.kernel, t);
    if (kernel == 0) break;
    ++u.count;
    u.distinct += i == 0 || rows[i - 1].distance != a;
    u.furthest = a;
    x(i, 0) = root[i] = std::sqrt(kernel);
    for (std::size_t j = 1; j < k; ++j)
      x(i, j) = x(i, j - 1) * t;
  }
  supported(u.distinct >= k && u.count > k,
            "cutoffs: need full polynomial support and residual degrees of freedom on each side");
  const auto f = qr(std::move(x));
  supported(f.rank == k && f.factors(k - 1, k - 1) > 1e-10 * f.factors(0, 0), "cutoffs: unstable local polynomial fit");
  Series target(k);
  for (std::size_t j = 0; j < k; ++j)
    target[j] = f.permutation[j] == (pilot ? k - 1 : 0);
  auto z = solve_upper_transpose(r_factor(f), target);
  z.resize(n);
  result.weights = apply_q(f, z);
  auto q = thin_q(f);
  Series scale(n, 1);
  for (std::size_t i = 0; i < n; ++i) {
    result.weights[i] *= root[i];
    double leverage = 0;
    for (std::size_t j = 0; j < k; ++j)
      leverage += q(i, j) * q(i, j);
    u.max_leverage = std::max(u.max_leverage, leverage);
    if (d.variance == Variance::hc2 || d.variance == Variance::hc3) {
      supported(1 - leverage > 1e-10, "cutoffs: near-unit leverage prevents HC adjustment");
      scale[i] = d.variance == Variance::hc3 ? 1 / (1 - leverage) : 1 / std::sqrt(1 - leverage);
    }
  }
  if (d.variance == Variance::nearest) return result;
  result.residual.resize(n);
  auto fitted = [&](std::span<const double> response, double Pair::* field) {
    if (response.empty()) return;
    // Recenter first so that an exactly constant column has exactly zero error.
    const double origin = response[rows.front().i];
    Series b(n);
    for (std::size_t i = 0; i < u.count; ++i)
      b[i] = checked((Real(response[rows[i].i]) - origin) * root[i]);
    auto beta = least_squares(f, b);
    for (std::size_t i = 0; i < (pilot ? n : u.count); ++i) {
      Real prediction = 0, t = Real(rows[i].distance) / width;
      for (std::size_t j = k; j-- > 0;)
        prediction = prediction * t + beta[j];
      result.residual[i].*field = checked((Real(response[rows[i].i]) - origin - prediction) * scale[i]);
    }
  };
  fitted(s.outcome, &Pair::outcome);
  fitted(s.uptake, &Pair::uptake);
  return result;
}

// Include the entire tied boundary shell. Work by distinct distances and
// prefix sums to avoid quadratic cost at a mass point.
inline std::vector<Pair> nearest(Sample s, const Rows& rows, std::size_t count) {
  std::size_t n = rows.size();
  supported(n > count, "cutoffs: insufficient neighbors on one side of the union window");
  std::vector<Pair> residual(n);
  std::vector<std::size_t> start;
  std::vector<Real> y(n + 1), d(n + 1);
  const Real y0 = s.outcome[rows.front().i];
  const Real d0 = s.uptake.empty() ? 0 : s.uptake[rows.front().i];
  for (std::size_t i = 0; i < n; ++i) {
    if (i == 0 || rows[i].distance != rows[i - 1].distance) start.push_back(i);
    y[i + 1] = y[i] + (s.outcome[rows[i].i] - y0);
    d[i + 1] = d[i] + (s.uptake.empty() ? 0 : s.uptake[rows[i].i] - d0);
  }
  start.push_back(n);
  for (std::size_t group = 0; group + 1 < start.size(); ++group) {
    const Real x = rows[start[group]].distance;
    std::size_t a = group, b = group + 1;
    while (start[b] - start[a] <= count) {
      Real dl = a ? x - rows[start[a - 1]].distance : std::numeric_limits<Real>::infinity();
      Real dr = start[b] < n ? rows[start[b]].distance - x : std::numeric_limits<Real>::infinity();
      if (dl <= dr) --a;
      if (dr <= dl) ++b;
    }
    const Real m = start[b] - start[a] - 1;
    const Real scale = 1 / std::sqrt(m * (m + 1));
    for (std::size_t i = start[group]; i < start[group + 1]; ++i) {
      auto id = rows[i].i;
      residual[i].outcome = checked(((m + 1) * (s.outcome[id] - y0) - (y[start[b]] - y[start[a]])) * scale);
      if (!s.uptake.empty())
        residual[i].uptake = checked(((m + 1) * (s.uptake[id] - d0) - (d[start[b]] - d[start[a]])) * scale);
    }
  }
  return residual;
}

inline Concentration concentration(std::span<const double> w) {
  Real sum = 0, negative = 0, maximum = 0;
  for (Real v : w) {
    sum += v * v;
    negative += std::max(-v, Real(0));
    maximum = std::max(maximum, std::abs(v));
  }
  return {checked(1 / sum), checked(negative), checked(maximum)};
}

struct KernelFit {
  Series weights;
  std::vector<Pair> residual;
  explicit KernelFit(std::size_t n) : weights(n), residual(n) {}
};
struct Fits {
  Side left, right;
  KernelFit ordinary, corrected;
  explicit Fits(std::size_t n) : ordinary(n), corrected(n) {}
};

inline Fits estimate(Sample s, Design d) {
  validate(s, d);
  Fits f(s.score.size());
  for (bool right : {false, true}) {
    auto window = right ? d.right : d.left;
    auto& side = right ? f.right : f.left;
    Rows rows;
    for (std::size_t i = 0; i < s.score.size(); ++i) {
      if ((s.score[i] >= d.cutoff) != right) continue;
      Real distance = std::abs(Real(s.score[i]) - d.cutoff);
      if (distance < d.donut || distance >= std::max(window.h, window.b)) continue;
      rows.push_back({i, checked(distance)});
      side.at_cutoff += distance == 0;
    }
    supported(!rows.empty(), "cutoffs: no observations on one side");
    std::sort(rows.begin(), rows.end(), [](Row a, Row b) { return a.distance < b.distance; });
    auto main = polynomial(s, d, rows, window.h, d.degree, false);
    auto pilot = polynomial(s, d, rows, window.b, d.degree + 1, true);
    side.main = main.support;
    side.pilot = pilot.support;
    if (d.variance == Variance::nearest) main.residual = pilot.residual = nearest(s, rows, d.neighbors);
    // Leading omitted monomial of the main fit in the pilot's units.
    Real moment = 0;
    for (std::size_t i = 0; i < main.support.count; ++i)
      moment += Real(main.weights[i]) * power(rows[i].distance / window.b, d.degree + 1);
    Series adjusted(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
      auto j = rows[i].i;
      adjusted[i] = checked(Real(main.weights[i]) - moment * pilot.weights[i]);
      f.ordinary.weights[j] = right ? main.weights[i] : -main.weights[i];
      f.corrected.weights[j] = right ? adjusted[i] : -adjusted[i];
      f.ordinary.residual[j] = main.residual[i];
      f.corrected.residual[j] = pilot.residual[i];
    }
    side.ordinary = concentration(main.weights);
    side.corrected = concentration(adjusted);
  }
  return f;
}

// On each segment the Peano kernel K(t) = sum w_i (distance_i - t)_+
// is linear. Split at a zero crossing before integrating its absolute value.
inline double peano(Rows& rows, const Series& weights) {
  std::sort(rows.begin(), rows.end(), [](Row a, Row b) { return a.distance > b.distance; });
  Real area = 0, slope = 0, a = 0;
  for (std::size_t i = 0; i < rows.size(); ++i) {
    slope += weights[rows[i].i];
    Real length = Real(rows[i].distance) - (i + 1 < rows.size() ? rows[i + 1].distance : 0);
    Real b = a + slope * length;
    Real sum = std::abs(a) + std::abs(b);
    if ((a < 0 && b > 0) || (a > 0 && b < 0))
      area += length * (a * a + b * b) / (2 * sum);
    else
      area += length * sum / 2;
    a = b;
  }
  return checked(area);
}

inline Estimate aggregate(Sample s, double cutoff, KernelFit fit, bool difference = false) {
  Estimate e;
  e.weights = std::move(fit.weights);
  e.fuzzy = !s.uptake.empty();
  std::map<Cluster, std::size_t> index;
  for (auto label : s.clusters)
    index.emplace(label, 0);
  std::size_t next = 0;
  for (auto& entry : index)
    entry.second = next++;
  e.scores.resize(index.empty() ? s.score.size() : index.size());
  std::vector<unsigned> active(e.scores.size());
  std::vector<Real> mass(e.scores.size());
  std::array<Rows, 2> rows;
  for (std::size_t i = 0; i < s.score.size(); ++i) {
    Real w = e.weights[i];
    if (w == 0) continue;
    auto side = s.score[i] >= cutoff;
    rows[side].push_back({i, checked(std::abs(Real(s.score[i]) - cutoff))});
    auto g = index.empty() ? i : index.at(s.clusters[i]);
    active[g] |= side ? 2 : 1;
    mass[g] += std::abs(w);
    auto& z = e.scores[g];
    z.outcome = checked(z.outcome + w * fit.residual[i].outcome);
    z.uptake = checked(z.uptake + w * fit.residual[i].uptake);
  }
  Real y = 0, d = 0;
  for (bool right : {false, true}) {
    const auto& side = rows[right];
    supported(!side.empty() || difference, "cutoffs: no identifying weights");
    if (side.empty()) continue;
    auto centered = [&](std::span<const double> response) {
      if (response.empty()) return Real(0);
      Real origin = response[side.front().i];
      Real delta = difference ? Real(0) : (right ? origin : -origin);
      for (auto r : side)
        delta += Real(e.weights[r.i]) * (response[r.i] - origin);
      return delta;
    };
    y += centered(s.outcome);
    d += centered(s.uptake);
    auto occupied = std::count_if(active.begin(), active.end(), [&](unsigned bits) { return bits & (right ? 2u : 1u); });
    supported(occupied >= 2, "cutoffs: fewer than two contributing independent units on a side");
  }
  Real yy = 0, yd = 0, dd = 0, l2 = 0;
  for (std::size_t i = 0; i < e.scores.size(); ++i) {
    if (active[i]) ++e.active_clusters;
    Real a = e.scores[i].outcome, b = e.scores[i].uptake;
    yy += a * a;
    yd += a * b;
    dd += b * b;
    l2 += mass[i] * mass[i];
  }
  e.jump = {checked(y), checked(d)};
  e.var_y = checked(yy);
  e.cov_yd = checked(yd);
  e.var_d = checked(dd);
  e.range_scale = checked(std::sqrt(l2));
  e.left_load = peano(rows[0], e.weights);
  e.right_load = peano(rows[1], e.weights);
  return e;
}
} // namespace detail

inline Fit fit(Sample data, Design design) {
  auto f = detail::estimate(data, design);
  return {f.left, f.right, detail::aggregate(data, design.cutoff, std::move(f.ordinary)),
          detail::aggregate(data, design.cutoff, std::move(f.corrected))};
}

// Donut minus full local polynomial jump. Under a common smooth null, use
// full-sample residuals and the difference of equivalent weights so the
// overlap enters both variance and curvature bounds before absolute values.
inline Estimate donut_change(Sample data, Design full, double radius) {
  detail::require(full.donut == 0 && radius > 0, "cutoffs: compare untrimmed data with a positive donut radius");
  auto a = detail::estimate(data, full);
  full.donut = radius;
  auto b = detail::estimate(data, full);
  bool excluded = false;
  for (std::size_t i = 0; i < data.score.size(); ++i) {
    auto& w = a.ordinary.weights[i];
    excluded |= w != 0 && std::abs(detail::Real(data.score[i]) - full.cutoff) < radius;
    w = detail::checked(detail::Real(b.ordinary.weights[i]) - w);
  }
  detail::supported(excluded, "cutoffs: donut removed no observations with nonzero weight");
  return detail::aggregate(data, full.cutoff, std::move(a.ordinary), true);
}
} // namespace economics::cutoffs
