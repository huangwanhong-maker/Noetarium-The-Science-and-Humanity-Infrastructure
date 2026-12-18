#pragma once

#include <economics/synthetic/sdid.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <cmath>

namespace {
using calx::verification::Suite;
using namespace economics::synthetic;
template <class F> bool rejected(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
inline Panel sample() {
  return {{{3, 4, 4, 6, 5, 8, 9, 8, 11},
           {8, 5, 6, 4, 6, 3, 5, 1, 3},
           {1, 1, 2, 1, 3, 4, 6, 9, 11},
           {7, 8, 7, 8, 9, 7, 10, 10, 11},
           {4, 7, 8, 7, 6, 9, 8, 9, 9}},
          {{9, 8, 9, 11, 11, 12, 16, 19, 20}, {8, 10, 8, 10, 11, 14, 17, 17, 21}},
          6};
}
inline double worst(const Series& a, const Series& b) {
  if (a.size() != b.size()) return INFINITY;
  double error = 0;
  for (std::size_t j = 0; j < a.size(); ++j) {
    if (!std::isfinite(a[j] - b[j])) return INFINITY;
    error = std::max(error, std::abs(a[j] - b[j]));
  }
  return error;
}
} // namespace
