#pragma once
#include <calx/verification/check.hpp>
#include <stdexcept>

namespace {
using calx::verification::Suite;
template <class F> bool rejected(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
} // namespace
