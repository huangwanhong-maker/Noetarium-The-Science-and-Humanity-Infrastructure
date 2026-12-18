#pragma once
#include <air_quality/receptor/observations.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace air_quality::receptor;
using calx::verification::Suite;
template <class F> bool refused(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
inline Rectangular r(const std::vector<Values>& rows) { return Rectangular::from_rows(rows); }
inline double diff(View a, View b) {
  if (a.size() != b.size()) return INFINITY;
  double x = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i])) return INFINITY;
    x = std::max(x, std::abs(a[i] - b[i]));
  }
  return x;
}
} // namespace
