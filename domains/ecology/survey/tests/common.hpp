#pragma once
#include <calx/verification/check.hpp>
#include <ecology/survey/design.hpp>
#include <ecology/survey/risk.hpp>
#include <string_view>
namespace {
using namespace ecology::survey;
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
inline void close(Suite& s, std::string_view label, double a, double b, double tol = 1e-11) {
  s.check(label, std::abs(a - b), tol);
}
} // namespace
