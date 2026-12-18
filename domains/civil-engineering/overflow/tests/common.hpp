#pragma once
#include <calx/verification/check.hpp>
#include <civil_engineering/overflow/control.hpp>
#include <civil_engineering/overflow/sizing.hpp>
#include <civil_engineering/overflow/uncertainty.hpp>
#include <string_view>

namespace {
using namespace civil_engineering::overflow;
using calx::verification::Suite;
template <class Error = std::invalid_argument> void rejects(Suite& s, std::string_view label, auto f) {
  try {
    f();
  } catch (const Error&) {
    s.require(label, true);
    return;
  }
  s.require(label, false);
}
inline void close(Suite& s, std::string_view label, double x, double y, double tol = 1e-12) {
  s.check(label, std::abs(x - y), tol);
}
inline bool balanced(const Run& r, Facility f) {
  if (!(std::abs(r.residual.kg) < 1e-9 && std::abs(r.residual.m3) < 1e-9)) return false;
  auto prior = f.initial;
  for (const auto& s : r.steps) {
    if (!(s.stored.m3 <= f.capacity_m3 + 1e-11 && s.stored.m3 >= 0 && s.stored.kg >= 0 && s.admitted.m3 >= 0 &&
          s.transferred.kg >= 0 && s.transferred.m3 >= 0 && s.bypassed.m3 >= 0))
      return false;
    if (!(std::abs(prior.m3 + s.admitted.m3 - s.stored.m3 - s.transferred.m3) < 1e-9 &&
          std::abs(prior.kg + s.admitted.kg - s.stored.kg - s.transferred.kg) < 1e-9))
      return false;
    prior = s.stored;
  }
  return true;
}
} // namespace
