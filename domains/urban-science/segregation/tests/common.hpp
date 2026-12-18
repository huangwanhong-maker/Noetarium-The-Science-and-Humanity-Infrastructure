#pragma once
#include <urban/segregation/segregation.hpp>
#include <calx/verification/check.hpp>
#include <numeric>
#include <random>

namespace {
using namespace urban::segregation;
using calx::verification::Suite;

template <class F> bool refused(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  } catch (const std::overflow_error&) {
    return true;
  }
  return false;
}
inline double total(const Values& x) { return std::accumulate(x.begin(), x.end(), 0.); }
inline double gap(const Values& a, const Values& b) {
  if (a.size() != b.size()) throw std::logic_error("different vector sizes");
  double r = 0;
  for (Index i = 0; i < a.size(); ++i)
    r = std::max(r, std::abs(a[i] - b[i]));
  return r;
}
inline Flows tiny() { return {2, 2, Table::from_rows({{6, 2}, {2, 0}, {0, 2}, {2, 6}})}; }
inline Flows random_flows(std::mt19937& rng, Index homes, Index works, Index groups) {
  auto f = zeros(homes, works, groups);
  for (auto& a : f.cells.a)
    a = rng() % 5;
  for (Index g = 0; g < groups; ++g)
    f(0, 0, g) += 1;
  return f;
}
} // namespace
