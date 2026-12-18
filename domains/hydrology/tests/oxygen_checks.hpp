#pragma once
#include <calx/verification/check.hpp>
#include <array>
#include <cmath>
#include <stdexcept>

namespace {
using calx::verification::Suite;
template <class Error = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const Error&) {
    return true;
  }
  return false;
}
} // namespace
