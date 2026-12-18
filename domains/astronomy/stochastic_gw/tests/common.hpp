#pragma once

#include <astronomy/stochastic_gw/response.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <vector>

namespace {
using namespace astronomy::stochastic_gw;
namespace gw = astronomy::gravitational_waves;
using calx::verification::Suite;

template <class F> bool refused(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
inline double max_error(View a, View b) {
  if (a.size() != b.size()) return INFINITY;
  double e = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i])) return INFINITY;
    e = std::max(e, std::abs(a[i] - b[i]));
  }
  return e;
}
} // namespace
