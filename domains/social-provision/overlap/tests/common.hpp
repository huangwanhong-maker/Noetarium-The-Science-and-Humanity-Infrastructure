#pragma once

#include <calx/verification/check.hpp>
#include <social_provision/overlap/deprivation.hpp>
#include <limits>
#include <string_view>

namespace {
using namespace social_provision::overlap;
using calx::verification::Suite;
constexpr auto nan_value = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument> void rejects(Suite& s, std::string_view name, auto op) {
  try {
    op();
  } catch (const E&) {
    s.require(name, true);
    return;
  }
  s.require(name, false);
}
void near(Suite& s, std::string_view name, double x, double y) { s.check(name, x - y, 1e-8); }
inline Laws sample(Values rates) {
  Laws s(static_cast<unsigned>(rates.size()));
  for (unsigned j = 0; j < rates.size(); ++j)
    s.observe(s.event(1u << j), rates[j]);
  return s;
}
} // namespace
