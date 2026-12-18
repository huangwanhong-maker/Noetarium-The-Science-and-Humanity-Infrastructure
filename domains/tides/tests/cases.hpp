#pragma once
#include <calx/verification/check.hpp>
#include <tides/harmonics.hpp>

namespace {
using calx::verification::Suite;
using namespace tides;
template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
} // namespace
