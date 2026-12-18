#pragma once

#include "../examples/survey.hpp"
#include <calx/verification/check.hpp>

#include <cmath>
#include <stdexcept>

namespace {
using calx::verification::Suite;
using namespace economics::distribution;
using namespace distribution_example;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
} // namespace
