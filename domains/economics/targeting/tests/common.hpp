#pragma once
#include <economics/targeting/scores.hpp>
#include <calx/verification/check.hpp>
using namespace economics::targeting;
using calx::verification::Suite;

template <class Error = std::invalid_argument> void rejects(Suite& s, std::string_view what, auto f) {
  try {
    f();
  } catch (const Error&) {
    s.require(what, true);
    return;
  }
  s.require(what, false);
}
