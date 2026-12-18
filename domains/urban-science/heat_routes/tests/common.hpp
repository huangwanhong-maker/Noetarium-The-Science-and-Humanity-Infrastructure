#pragma once

#include <urban/heat_routes/routes.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace urban::heat_routes;
using calx::verification::Suite;

template <class F> bool refused(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
inline Profile sun(double v) { return Profile::constant(Metric::sunlight(), v); }
inline Link arc(std::size_t i, std::size_t j, Second duration, Values rate) {
  Link edge{i, j, duration, {}};
  for (double x : rate)
    edge.profiles.push_back(sun(x));
  return edge;
}
} // namespace
