#pragma once
#include <policy/pathways/audit.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <stdexcept>

namespace {
using namespace policy::pathways;
using calx::verification::Suite;
template <class Error = std::invalid_argument, class F> bool rejected(F f) {
  try {
    f();
  } catch (const Error&) {
    return true;
  }
  return false;
}
inline double total(std::span<const double> x) { return std::accumulate(x.begin(), x.end(), 0.); }

inline Action hold(std::size_t n) { return {"hold", 0, 0, 0, Values(n), {}, {}}; }

// Two possible listening dates, then choose a door or stop. Opening a
// door ends the experiment. The latent position stays fixed until then.
inline Model tiger() {
  auto wait = hold(2);
  const Action listen{"listen", 0, 0, 1, {1, 1}, {}, {{"left", "right"}, {{.85, .15}, {.15, .85}}}};
  const Action left{"open left", 0, 0, 0, {100, -10}, {true, false}, {}};
  const Action right{"open right", 0, 0, 0, {-10, 100}, {false, true}, {}};
  return {{.5, .5}, {{{wait, listen}, {}}, {{wait, listen}, {}}, {{wait, left, right}, {}}}, {}, 0, 2};
}
} // namespace
