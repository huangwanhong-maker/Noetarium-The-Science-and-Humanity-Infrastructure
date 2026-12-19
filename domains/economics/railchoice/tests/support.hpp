#pragma once
#include <calx/verification/check.hpp>
#include <economics/railchoice/panel.hpp>

namespace test {
using namespace economics::railchoice;
using calx::verification::Suite;
constexpr double missing = std::numeric_limits<double>::quiet_NaN();
constexpr double impossible = -std::numeric_limits<double>::infinity();
template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view message, F f) {
  bool caught = false;
  try { f(); } catch (const E&) { caught = true; }
  s.require(message, caught);
}
} // namespace test
