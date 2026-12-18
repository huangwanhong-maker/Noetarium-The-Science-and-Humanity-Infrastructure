#pragma once

#include <calx/verification/check.hpp>
#include <string_view>

template <typename Error> void rejects(calx::verification::Suite& s, std::string_view test, auto f) {
  try {
    f();
    s.require(test, false, "accepted invalid request");
  } catch (const Error&) {
    s.require(test, true);
  }
}
