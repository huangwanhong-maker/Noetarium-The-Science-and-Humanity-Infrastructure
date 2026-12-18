#pragma once
#include <calx/verification/check.hpp>
#include <economics/principal/breakdown.hpp>
#include <string_view>

namespace {
using namespace economics::principal;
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
inline void close(Suite& s, std::string_view label, double x, double y, double tol = 1e-12) { s.check(label, x - y, tol); }
inline double selected(const Study& s, const Endpoint& point) {
  double mass = 0;
  for (std::size_t i = 0; i < s.cells().size(); ++i)
    mass += static_cast<double>(s.cells()[i].weight) * point.local.at(i);
  return mass;
}
} // namespace
