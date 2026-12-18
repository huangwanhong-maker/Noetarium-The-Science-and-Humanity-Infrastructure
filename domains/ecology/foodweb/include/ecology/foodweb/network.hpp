// Weighted ecological networks. Rows donate resources to columns.
// Public calculations validate dimensions before accessing dense storage.
#pragma once

#include <calx/linalg/rectangular.hpp>
#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace ecology::foodweb {
using calx::linalg::Matrix;
using Vector = std::vector<double>;

namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}
inline double checked(double v) {
  if (!std::isfinite(v)) throw std::overflow_error("foodweb: nonfinite calculation");
  return v;
}
inline void validate(const Vector& v, std::size_t n, bool signed_values = false) {
  require(v.size() == n, "foodweb: vector dimension");
  for (double x : v)
    require(std::isfinite(x) && (signed_values || x >= 0), "foodweb: invalid value");
}
inline void validate(const Matrix& a, bool signed_values = false) {
  require(a.n && a.n <= a.a.max_size() / a.n, "foodweb: nonempty square matrix required");
  validate(a.a, a.n * a.n, signed_values);
}
inline void positive(const Vector& x, std::size_t n) {
  validate(x, n);
  for (double v : x)
    require(v > 0, "foodweb: positive values required");
}
inline double total(const Vector& x) { return checked(std::accumulate(x.begin(), x.end(), 0.)); }
inline Matrix checked_matrix(Matrix a) {
  for (double v : a.a)
    checked(v);
  return a;
}

// Every transient compartment must have a directed path to some exit.
// This rules out a closed recurrent class even in an otherwise open web.
inline Matrix visits(const Matrix& transition, const Vector& exits) {
  const auto n = transition.n;
  std::vector<char> seen(n);
  std::vector<std::size_t> queue;
  for (std::size_t i = 0; i < n; ++i)
    if (exits[i] > 0) {
      seen[i] = 1;
      queue.push_back(i);
    }
  for (std::size_t j = 0; j < queue.size(); ++j)
    for (std::size_t i = 0; i < n; ++i)
      if (!seen[i] && transition(i, queue[j]) > 0) {
        seen[i] = 1;
        queue.push_back(i);
      }
  require(queue.size() == n, "foodweb: some compartments cannot reach a boundary");
  const auto a = Matrix::identity(n) - transition;
  const auto v = checked_matrix(calx::linalg::inverse(a));
  // Reject an ill-resolved fundamental matrix instead of reporting
  // huge return counts for an effectively closed component.
  const auto r = calx::linalg::multiply(v, exits);
  for (double u : r)
    if (std::abs(checked(u) - 1) > 1e-8) throw std::runtime_error("foodweb: poorly resolved absorption probabilities");
  return v;
}
} // namespace detail
} // namespace ecology::foodweb
