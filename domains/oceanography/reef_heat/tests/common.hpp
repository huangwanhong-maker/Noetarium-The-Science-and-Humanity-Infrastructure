#pragma once
#include <calx/verification/check.hpp>
#include <oceanography/reef_heat/stress.hpp>
#include <array>
#include <string_view>

namespace {
using namespace oceanography::reef_heat;
using calx::verification::Suite;

template <class E = std::invalid_argument> void rejects(Suite& s, std::string_view label, auto f) {
  try {
    f();
  } catch (const E&) {
    s.require(label, true);
    return;
  }
  s.require(label, false);
}

inline int direct(std::span<const int> days, int base, int gate) {
  int total = 0;
  for (auto x : days)
    if (x >= base + gate) total += x - base;
  int q = total / 7;
  return q + (total % 7 >= 4);
}
} // namespace
