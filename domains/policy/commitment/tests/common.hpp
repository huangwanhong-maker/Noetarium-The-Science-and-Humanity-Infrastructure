#pragma once
#include <policy/commitment/solver.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace policy::commitment;
using calx::verification::Suite;
namespace pa = policy::pathways;
template <class E = std::invalid_argument, class F> bool refuses(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
inline pa::Action act(Values losses, std::string name = "act", pa::Units cost = 0) {
  return {std::move(name), 0, 0, cost, std::move(losses), {}, {}};
}
inline double score(const Search& r) { return r.best.value().audit.loss.adverse.value; }
inline Problem game() { return {pa::Model{{.5, .5}, {{{act({0., 6.}, "A"), act({3., 0.}, "B")}, {}}}, {}}, Laws(2)}; }
} // namespace
