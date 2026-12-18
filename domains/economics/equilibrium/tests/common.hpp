#pragma once

#include "../examples/routes.hpp"
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace {
using calx::verification::Suite;
using namespace economics::equilibrium;
using namespace routes_example;

constexpr auto infinity = std::numeric_limits<double>::infinity();
constexpr auto nan_value = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}

inline double distance(const Vector& a, const Vector& b) {
  if (a.size() != b.size()) return infinity;
  double err = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i])) return infinity;
    err = std::max(err, std::abs(a[i] - b[i]));
  }
  return err;
}

inline double total(const Vector& v) { return std::accumulate(v.begin(), v.end(), 0.); }
inline Benchmark pair_market(double theta = 4) {
  Benchmark b{{Matrix(2)}, {Matrix(2)}, {Matrix(1), Matrix(1)}, {theta}};
  b.purchases[0].a = {70, 30, 30, 70};
  return b;
}
} // namespace
