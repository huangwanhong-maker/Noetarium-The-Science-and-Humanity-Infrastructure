#pragma once
#include <ecology/foodweb/network.hpp>
#include <calx/verification/check.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
using calx::verification::Suite;
using namespace ecology::foodweb;
constexpr auto inf = std::numeric_limits<double>::infinity();
constexpr auto missing = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
inline Matrix matrix(std::size_t n, Vector values) {
  Matrix m(n);
  m.a = std::move(values);
  return m;
}
inline double error(const Vector& a, const Vector& b) {
  if (a.size() != b.size()) return inf;
  double err = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!std::isfinite(a[i] - b[i])) return inf;
    err = std::max(err, std::abs(a[i] - b[i]));
  }
  return err;
}
inline double norm(const Vector& x) { return std::sqrt(std::inner_product(x.begin(), x.end(), x.begin(), 0.)); }
} // namespace
