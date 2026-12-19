#pragma once

#include <chemistry/powder/powder.hpp>
#include <calx/linalg/qr.hpp>

#include <limits>
#include <numeric>
#include <utility>

namespace chemistry::powder {
using calx::linalg::Rectangular;

struct Window {
  std::size_t begin, end; // half-open, on the original common grid
  std::size_t radius = 0; // permitted shift either way, whole bins
  std::size_t background_terms = 0;
};

enum class Shift { absent, fixed, interior, knot, bound };

struct Fit {
  std::size_t begin = 0, regions = 0, parameters = 0;
  Vector amplitudes, shifts; // in phase order, shifts in bins, positive towards larger angles
  std::vector<Shift> status;
  Vector background; // signed Chebyshev coefficients
  Vector fitted, residual; // retained channels, residual = observed - fitted
  Rectangular influence; // amplitude gradient with respect to raw data, on selected active face
  double loss = 0, relative_residual = 0;
};

namespace detail {
using namespace calx::linalg;

inline double norm(const Vector& v) {
  return std::sqrt(std::inner_product(v.begin(), v.end(), v.begin(), 0.));
}

struct Minimum {
  Vector coefficient;
  double loss;
};

// Lawson-Hanson updates in the compressed, background-free space.
// The full dictionary has already passed a rank test. Refit each passive
// subset by pivoted QR, and audit primal and dual signs before returning.
inline Minimum nonnegative(const Rectangular& a, const Vector& y) {
  const auto n = a.cols;
  const double tol = 1e-12 * norm(y);
  Vector x(n);
  std::vector<bool> passive(n);
  std::size_t budget = 8 * n * n + 32;
  for (;;) {
    auto residual = multiply(a, x);
    for (std::size_t i = 0; i < y.size(); ++i) residual[i] = y[i] - residual[i];
    const Vector dual = multiply_transpose(a, residual);
    double largest = tol;
    std::size_t enter = n;
    for (std::size_t j = 0; j < n; ++j)
      if (!passive[j] && dual[j] > largest) {
        largest = dual[j];
        enter = j;
      }
    if (enter == n) {
      const double check = 64 * tol + 1e-13 * norm(x);
      for (std::size_t j = 0; j < n; ++j)
        if (!(x[j] >= 0 && std::isfinite(x[j]) && std::isfinite(dual[j]) &&
              (passive[j] ? std::abs(dual[j]) <= check : dual[j] <= check)))
          throw std::runtime_error("nonnegative phase fit failed optimality check");
      const double loss = std::inner_product(residual.begin(), residual.end(), residual.begin(), 0.);
      if (!std::isfinite(loss)) throw std::overflow_error("nonfinite phase residual");
      return {std::move(x), loss};
    }
    passive[enter] = true;
    for (;;) {
      if (budget-- == 0) throw std::runtime_error("nonnegative phase fit exhausted iterations");
      std::vector<std::size_t> selected;
      for (std::size_t j = 0; j < n; ++j)
        if (passive[j]) selected.push_back(j);
      Rectangular sub(a.rows, selected.size());
      for (std::size_t i = 0; i < sub.rows; ++i)
        for (std::size_t j = 0; j < sub.cols; ++j) sub(i, j) = a(i, selected[j]);
      const auto factor = qr(std::move(sub));
      if (factor.rank != selected.size()) throw std::domain_error("singular phase subset");
      const Vector candidate = least_squares(factor, y);
      double step = 1;
      std::size_t hit = n;
      for (std::size_t j = 0; j < selected.size(); ++j) {
        const auto k = selected[j];
        if (candidate[j] <= 0) {
          const double fraction = x[k] > 0 ? x[k] / (x[k] - candidate[j]) : 0.;
          if (fraction <= step) {
            step = fraction;
            hit = k;
          }
        }
      }
      for (std::size_t j = 0; j < selected.size(); ++j) {
        const auto k = selected[j];
        x[k] = std::lerp(x[k], candidate[j], step);
        if (k == hit || x[k] <= 0) {
          passive[k] = false;
          x[k] = 0;
        }
      }
      if (hit == n) break;
    }
  }
}

// Each independent shift belongs to one adjacent pair of template
// columns. Enumerating the boxes avoids a local search in the shifts.
inline std::vector<std::size_t> search(const Qr& factor, const Vector& transformed, Window w, std::size_t phases,
                                       std::size_t regions) {
  const auto b = w.background_terms, count = factor.factors.cols - b;
  const auto width = 2 * w.radius + 1;
  const auto intervals = std::max<std::size_t>(1, width - 1);
  Vector target(transformed.begin() + b, transformed.begin() + b + count);
  double best = std::numeric_limits<double>::infinity();
  std::vector<std::size_t> active, selected;
  for (std::size_t box = 0; box < regions; ++box) {
    selected.clear();
    std::size_t code = box;
    for (std::size_t p = 0; p < phases; ++p) {
      const auto col = b + p * width + code % intervals;
      selected.push_back(col);
      if (w.radius) selected.push_back(col + 1);
      code /= intervals;
    }
    Rectangular sub(count, selected.size());
    for (std::size_t j = 0; j < selected.size(); ++j)
      for (std::size_t i = 0; i + b <= selected[j]; ++i) sub(i, j) = factor.factors(i + b, selected[j]);
    const auto fit = nonnegative(sub, target);
    if (fit.loss < best) {
      best = fit.loss;
      active.clear();
      for (std::size_t j = 0; j < selected.size(); ++j)
        if (fit.coefficient[j] > 0) active.push_back(selected[j]);
    }
  }
  return active;
}

struct Design {
  Rectangular a;
  Vector scale, weight, y;
  double norm_y;
  std::size_t regions;
  Qr compressed;
};

inline Design prepare(const Vector& observed, const std::vector<Vector>& references, Window w, const Vector& sd) {
  const auto b = w.background_terms, p = references.size();
  if (w.end > observed.size() || w.begin >= w.end || w.radius > 32 || w.begin < w.radius ||
      observed.size() - w.end < w.radius || b > 12 || p == 0 || p > 32 ||
      (!sd.empty() && sd.size() != observed.size()))
    throw std::invalid_argument("invalid fit shape, background or shift support");
  const auto n = w.end - w.begin, width = 2 * w.radius + 1, cols = b + p * width;
  if (cols > 128 || n < cols || n < 2) throw std::invalid_argument("insufficient channels or oversized library");
  std::size_t regions = 1;
  for (const auto& reference : references) {
    if (reference.size() != observed.size()) throw std::invalid_argument("unequal pattern lengths");
    regions *= std::max<std::size_t>(1, 2 * w.radius);
    if (regions > 100000) throw std::length_error("too many independent shift intervals");
  }
  Rectangular a(n, cols);
  Vector scale(cols), weight(n), y(n);
  for (std::size_t i = 0; i < n; ++i) {
    const auto channel = w.begin + i;
    const double sigma = sd.empty() ? 1. : sd[channel];
    if (!(sigma > 0 && std::isfinite(sigma))) throw std::invalid_argument("invalid channel SD");
    weight[i] = 1 / sigma;
    y[i] = observed[channel] * weight[i];
    if (!(std::abs(y[i]) <= 1e100 && weight[i] <= 1e100)) throw std::invalid_argument("rescale pattern and SDs");
    const double t = 2 * static_cast<double>(i) / static_cast<double>(n - 1) - 1;
    if (b) a(i, 0) = weight[i];
    if (b > 1) a(i, 1) = t * weight[i];
    for (std::size_t j = 2; j < b; ++j) a(i, j) = 2 * t * a(i, j - 1) - a(i, j - 2);
    for (std::size_t j = 0; j < p; ++j)
      for (std::size_t k = 0; k < width; ++k) {
        const double v = references[j][channel + w.radius - k];
        if (!(v >= 0 && v * weight[i] <= 1e100)) throw std::invalid_argument("invalid template intensity");
        a(i, b + j * width + k) = v * weight[i];
      }
  }
  const double norm_y = detail::norm(y);
  if (!(norm_y > 1e-100)) throw std::invalid_argument("empty or vanishing scan");
  for (std::size_t j = 0; j < cols; ++j) {
    scale[j] = detail::norm(a.column(j));
    if (!(scale[j] > 1e-100)) throw std::domain_error("empty library column");
    for (std::size_t i = 0; i < n; ++i) a(i, j) /= scale[j];
  }

  // Eliminate the signed background first by an orthogonal transform.
  // The final n-cols coordinates add the same loss for every candidate.
  auto compressed = calx::linalg::qr(a, false, 1e-10);
  if (compressed.rank != cols) throw std::domain_error("unresolved shifted library or background");
  return {std::move(a), std::move(scale), std::move(weight), std::move(y), norm_y, regions, std::move(compressed)};
}
} // namespace detail

// Inputs on a common regular grid. All channels in the fit window
// require a measured intensity and a positive SD (default one).
inline Fit fit(const Vector& observed, const std::vector<Vector>& references, Window w, const Vector& sd = {}) {
  const auto b = w.background_terms, p = references.size(), n = w.end - w.begin, width = 2 * w.radius + 1;
  const auto [a, scale, weight, y, norm_y, regions, compressed] = detail::prepare(observed, references, w, sd);
  const auto active = detail::search(compressed, calx::linalg::apply_qt(compressed, y), w, p, regions);
  Fit result;
  result.begin = w.begin;
  result.regions = regions;
  result.parameters = b + active.size();
  result.status.assign(p, Shift::absent);
  result.amplitudes.resize(p);
  result.shifts.resize(p);
  result.background.resize(b);
  result.influence = Rectangular(p, n);

  // Pivoted refit on the selected face, including background. A gradient
  // of a coefficient is obtained from Q R^(-T) after undoing permutation.
  Rectangular chosen(n, result.parameters);
  for (std::size_t j = 0; j < chosen.cols; ++j)
    for (std::size_t i = 0; i < n; ++i) chosen(i, j) = a(i, j < b ? j : active[j - b]);
  const auto factor = calx::linalg::qr(chosen, true, 1e-10);
  if (factor.rank != chosen.cols) throw std::domain_error("unresolved active library");
  const auto coeff = calx::linalg::least_squares(factor, y);
  const auto upper = calx::linalg::r_factor(factor);
  for (std::size_t j = 0; j < b; ++j) result.background[j] = coeff[j] / scale[j];
  for (std::size_t j = 0; j < active.size(); ++j) {
    const auto column = active[j], phase = (column - b) / width;
    if (!(coeff[b + j] > 0)) throw std::runtime_error("ambiguous coefficient at active-set boundary");
    const double amplitude = coeff[b + j] / scale[column];
    const double offset = static_cast<double>((column - b) % width) - static_cast<double>(w.radius);
    result.amplitudes[phase] += amplitude;
    result.shifts[phase] += offset * amplitude;
    auto& status = result.status[phase];
    if (!w.radius) status = Shift::fixed;
    else if (status != Shift::absent) status = Shift::interior;
    else status = std::abs(offset) == static_cast<double>(w.radius) ? Shift::bound : Shift::knot;
    Vector contrast(chosen.cols);
    for (std::size_t k = 0; k < chosen.cols; ++k)
      if (factor.permutation[k] == b + j) contrast[k] = 1 / scale[column];
    auto v = calx::linalg::solve_upper_transpose(upper, contrast);
    v.resize(n);
    auto g = calx::linalg::apply_q(factor, v);
    for (std::size_t i = 0; i < n; ++i) result.influence(phase, i) += g[i] * weight[i];
  }
  for (std::size_t j = 0; j < p; ++j)
    if (result.amplitudes[j] > 0) result.shifts[j] /= result.amplitudes[j];

  result.fitted = calx::linalg::multiply(chosen, coeff);
  result.residual.resize(n);
  for (std::size_t i = 0; i < n; ++i) {
    const double delta = y[i] - result.fitted[i];
    result.loss += delta * delta;
    result.fitted[i] /= weight[i];
    result.residual[i] = observed[w.begin + i] - result.fitted[i];
  }
  result.relative_residual = std::sqrt(result.loss) / norm_y;
  for (const auto* values : {&result.fitted, &result.residual, &result.amplitudes, &result.shifts, &result.influence.a,
                             &result.background})
    for (double v : *values)
      if (!std::isfinite(v)) throw std::overflow_error("nonfinite profile fit");
  if (!std::isfinite(result.relative_residual)) throw std::overflow_error("nonfinite profile error");
  return result;
}
} // namespace chemistry::powder
