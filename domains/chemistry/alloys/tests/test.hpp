#pragma once

#include <calx/verification/check.hpp>
#include <chemistry/alloys/gibbs.hpp>

using calx::verification::Suite;
using namespace chemistry::alloys;
inline constexpr Real nan_real = std::numeric_limits<Real>::quiet_NaN();

template <class Error = std::invalid_argument> void rejects(Suite& suite, std::string_view name, auto f) {
  try {
    f();
  } catch (const Error&) {
    suite.require(name, true);
    return;
  }
  suite.require(name, false);
}
