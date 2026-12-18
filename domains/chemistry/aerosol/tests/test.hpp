#pragma once

#include <calx/verification/check.hpp>

#include <array>
#include <limits>
#include <stdexcept>
#include <vector>

using calx::verification::max_difference;
using calx::verification::relative;
using calx::verification::Suite;

inline constexpr double nan_input = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument> bool rejects(auto test) {
  try {
    test();
  } catch (const E&) {
    return true;
  }
  return false;
}
