#pragma once

#include <chemistry/powder/inference.hpp>

namespace chemistry::powder {
struct AmplitudeLimits {
  Vector lower, upper;
  std::size_t faces;
};

// Extremes of each phase amplitude at an absolute weighted squared
// residual budget. The feasible set can be disconnected across shifts.
inline AmplitudeLimits amplitude_limits(const Vector& observed, const std::vector<Vector>& references, Window w,
                                         double budget, const Vector& sd = {}) {
  if (!(budget >= 0 && std::isfinite(budget))) throw std::invalid_argument("finite nonnegative loss budget required");
  const auto d = detail::prepare(observed, references, w, sd);
  const auto p = references.size(), b = w.background_terms, width = 2 * w.radius + 1;
  AmplitudeLimits out{Vector(p, std::numeric_limits<double>::infinity()), Vector(p), 1};
  // For each phase choose zero, one offset, or two adjacent offsets.
  for (std::size_t j = 0; j < p; ++j) {
    out.faces *= 2 * width;
    if (out.faces > 200000) throw std::length_error("too many profile faces");
  }
  const auto transformed = calx::linalg::apply_qt(d.compressed, d.y);
  const auto cols = d.a.cols;
  const double tail = std::inner_product(transformed.begin() + cols, transformed.end(),
                                         transformed.begin() + cols, 0.);
  Vector target(transformed.begin() + b, transformed.begin() + cols);
  for (std::size_t face = 0; face < out.faces; ++face) {
    std::vector<std::size_t> selected;
    std::size_t code = face;
    for (std::size_t j = 0; j < p; ++j) {
      const auto slot = code % (2 * width);
      code /= 2 * width;
      if (!slot) continue;
      const auto first = b + j * width + (slot - 1) % width;
      selected.push_back(first);
      if (slot > width) selected.push_back(first + 1);
    }
    Rectangular a(target.size(), selected.size());
    for (std::size_t j = 0; j < selected.size(); ++j)
      for (std::size_t i = 0; i + b <= selected[j]; ++i) a(i, j) = d.compressed.factors(i + b, selected[j]);
    const auto factor = calx::linalg::qr(a);
    if (factor.rank != selected.size()) throw std::domain_error("unresolved profile face");
    const auto x = calx::linalg::least_squares(factor, target);
    auto error = calx::linalg::multiply(a, x);
    for (std::size_t i = 0; i < target.size(); ++i) error[i] -= target[i];
    const auto loss = std::inner_product(error.begin(), error.end(), error.begin(), tail);
    const double tol = 1e-12 * budget + 1e-24 * d.norm_y * d.norm_y;
    if (loss > budget && loss - budget > tol) continue;

    // A signed ellipsoid extremum that violates nonnegativity is
    // discarded. The constrained optimum then lies on a smaller face.
    auto accept = [&](const Vector& candidate) {
      Vector v(p);
      for (std::size_t j = 0; j < candidate.size(); ++j) {
        if (candidate[j] < 0) return;
        const auto column = selected[j];
        v[(column - b) / width] += candidate[j] / d.scale[column];
      }
      for (std::size_t j = 0; j < p; ++j) {
        if (!std::isfinite(v[j])) throw std::overflow_error("nonfinite amplitude limit");
        out.lower[j] = std::min(out.lower[j], v[j]);
        out.upper[j] = std::max(out.upper[j], v[j]);
      }
    };
    accept(x);
    const double radius = std::sqrt(std::max(0., budget - loss));
    if (!radius) continue;
    auto r = calx::linalg::r_factor(factor);
    for (std::size_t j = 0; j < p; ++j) {
      Vector gradient(selected.size());
      for (std::size_t i = 0; i < selected.size(); ++i) {
        const auto col = selected[factor.permutation[i]];
        if ((col - b) / width == j) gradient[i] = 1 / d.scale[col];
      }
      auto direction = calx::linalg::solve_upper_transpose(r, gradient);
      const double length = detail::norm(direction);
      if (length == 0) continue;
      for (double& v : direction) v = (v / length) * radius;
      const auto step = calx::linalg::solve_upper(r, direction);
      for (double sign : {-1., 1.}) {
        Vector candidate = x;
        for (std::size_t k = 0; k < selected.size(); ++k) candidate[factor.permutation[k]] += sign * step[k];
        accept(candidate);
      }
    }
  }
  if (!std::isfinite(out.lower.front())) throw std::domain_error("no fit within residual budget");
  return out;
}
} // namespace chemistry::powder
