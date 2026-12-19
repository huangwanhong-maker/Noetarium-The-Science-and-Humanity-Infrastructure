#pragma once

#include <ecology/connectivity/passage.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <string_view>

namespace {
using namespace ecology::connectivity;
using calx::verification::Suite;
constexpr auto infinity = std::numeric_limits<double>::infinity();
constexpr auto invalid = std::numeric_limits<double>::quiet_NaN();
void near(Suite& s, std::string_view label, double x, double y, double tol = 1e-10) { s.check(label, x - y, tol); }
template <class E = std::invalid_argument> void reject(Suite& s, std::string_view label, auto fn) {
  try {
    fn();
  } catch (const E&) {
    s.require(label, true);
    return;
  }
  s.require(label, false);
}
inline Passage loop() { return {{1, 0}, {1}, {{0, 0, .6, 1}, {0, 1, .4, 2}, {1, 0, 1, 1}}, 4}; }
} // namespace
