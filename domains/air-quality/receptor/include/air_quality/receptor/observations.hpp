// Concentration arrays and shared weighted least-squares machinery.
#pragma once

#include <calx/linalg/rectangular.hpp>
#include <tyche/regression/nnls.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace air_quality::receptor {
using calx::linalg::Rectangular;
using Values = std::vector<double>;
using View = std::span<const double>;

namespace detail {
inline double finite(long double x) {
  if (!(std::isfinite(x) && std::abs(x) <= std::numeric_limits<double>::max()))
    throw std::overflow_error("receptor: arithmetic outside double precision range");
  return static_cast<double>(x);
}
inline void shape(const Rectangular& a) {
  if (!a.rows || !a.cols || a.rows > a.a.max_size() / a.cols || a.rows * a.cols != a.a.size())
    throw std::invalid_argument("receptor: malformed or empty matrix");
}
inline void nonnegative(View x) {
  for (double v : x)
    if (!(v >= 0 && std::isfinite(v))) throw std::invalid_argument("receptor: expected nonnegative finite value");
}
inline void profiles(const Rectangular& f) {
  shape(f);
  nonnegative(f.a);
}
inline double norm(View x) {
  double s = 0;
  for (double v : x)
    s = std::hypot(s, v);
  return finite(s);
}

// Solve in dimensionless coordinates. A structurally absent source
// retains a zero column and a canonical zero fitted contribution.
struct Design {
  Rectangular a;
  Values y, scale;
  double size;
  Design(Rectangular matrix, Values data) : a(std::move(matrix)), y(std::move(data)) {
    shape(a);
    if (y.size() != a.rows) throw std::invalid_argument("receptor: data length mismatch");
    size = norm(y);
    if (!size) size = 1;
    for (double& z : y)
      z /= size;
    for (std::size_t k = 0; k < a.cols; ++k) {
      double s = 0;
      for (std::size_t j = 0; j < a.rows; ++j)
        s = std::hypot(s, a(j, k));
      scale.push_back(finite(s));
      if (s)
        for (std::size_t j = 0; j < a.rows; ++j)
          a(j, k) /= s;
    }
  }
  Values physical(View x) const {
    Values out(a.cols);
    for (std::size_t k = 0; k < a.cols; ++k)
      if (scale[k]) out[k] = finite(static_cast<long double>(x[k]) * size / scale[k]);
    return out;
  }
  Values solve() const {
    const auto r = tyche::regression::nnls(a, y);
    if (!r.converged) throw std::runtime_error("receptor: NNLS did not converge");
    for (std::size_t k = 0; k < a.cols; ++k) {
      if (!(r.x[k] >= 0 && std::isfinite(r.x[k]) && std::isfinite(r.dual[k]) && r.dual[k] <= 1e-9 &&
            (!r.x[k] || std::abs(r.dual[k]) <= 1e-9)))
        throw std::runtime_error("receptor: NNLS optimality check failed");
    }
    return r.x;
  }
  long double squared(View x) const {
    long double total = 0;
    for (std::size_t j = 0; j < a.rows; ++j) {
      long double r = y[j];
      for (std::size_t k = 0; k < a.cols; ++k)
        r -= static_cast<long double>(a(j, k)) * x[k];
      total += r * r;
    }
    return total;
  }
};
} // namespace detail

// Rows are samples, columns are species. The optional row-major mask
// marks observed cells. Masked concentrations and errors are not read.
class Panel {
  Rectangular x_, u_;
  std::vector<bool> observed_;

public:
  Panel(Rectangular concentration, Rectangular uncertainty, std::vector<bool> observed = {})
      : x_(std::move(concentration)), u_(std::move(uncertainty)), observed_(std::move(observed)) {
    detail::shape(x_);
    detail::shape(u_);
    if (x_.rows != u_.rows || x_.cols != u_.cols || (!observed_.empty() && observed_.size() != x_.a.size()))
      throw std::invalid_argument("receptor: concentration, uncertainty and mask must align");
    if (observed_.empty()) observed_.assign(x_.a.size(), true);
    for (std::size_t i = 0; i < x_.rows; ++i) {
      bool any = false;
      for (std::size_t j = 0; j < x_.cols; ++j)
        if (has(i, j)) {
          any = true;
          if (!(std::isfinite(x_(i, j)) && std::isfinite(u_(i, j)) && u_(i, j) > 0))
            throw std::invalid_argument("receptor: need finite value and positive uncertainty");
        }
      if (!any) throw std::invalid_argument("receptor: no observations in sample");
    }
  }
  const Rectangular& concentration() const { return x_; }
  const Rectangular& uncertainty() const { return u_; }
  bool has(std::size_t i, std::size_t j) const {
    if (i >= x_.rows || j >= x_.cols) throw std::out_of_range("receptor: sample or tracer outside panel");
    return observed_[i * x_.cols + j];
  }
  std::size_t samples() const { return x_.rows; }
  std::size_t species() const { return x_.cols; }
};
} // namespace air_quality::receptor
