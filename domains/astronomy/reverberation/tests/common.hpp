#pragma once
#include <astronomy/reverberation/delays.hpp>
#include <calx/verification/check.hpp>
#include <array>

namespace {
using namespace astronomy::reverberation;
using calx::verification::Suite;
template <class Error = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const Error&) {
    return true;
  }
  return false;
}
[[maybe_unused]] Driver echo(double lag = 5.) { return {4., 1.7, {{Box{}}, {Box{lag, 2., .8}}}}; }
[[maybe_unused]] std::vector<Reading> example() {
  return {{{1, 0, .1, 1, .1}, 5},   {{3, 0, .2}, 8},         {{1, 1, .2, 1, -.1}, -4},
          {{7, 1, .25}, 0},         {{5, 0, .1, 2, .12}, 3}, {{8, 0, .3}, 2},
          {{5, 1, .2, 2, .15}, -3}, {{8, 1, .25}, -.1},      {{11, 1, .3}, -2}};
}
} // namespace
