#pragma once
#include <air_quality/retrieval/columns.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace air_quality::retrieval;
using calx::verification::Suite;
template <class F> bool refused(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
inline double sum(View v) { return std::accumulate(v.begin(), v.end(), 0.); }
inline double dot(View a, View b) { return std::inner_product(a.begin(), a.end(), b.begin(), 0.); }
inline double difference(View x, View y) {
  if (x.size() != y.size()) return INFINITY;
  double out = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    if (!std::isfinite(x[i]) || !std::isfinite(y[i])) return INFINITY;
    out = std::max(out, std::abs(x[i] - y[i]));
  }
  return out;
}
} // namespace
