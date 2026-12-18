#pragma once
#include <calx/verification/check.hpp>
#include <astronomy/radial_velocity/orbit.hpp>
#include <array>
#include <string_view>
using namespace astronomy::radial_velocity;
using calx::verification::Suite;
inline constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();

template <class Error = std::invalid_argument> void rejects(Suite& s, std::string_view name, auto f) {
  try {
    f();
  } catch (const Error&) {
    s.require(name, true);
    return;
  }
  s.require(name, false);
}
