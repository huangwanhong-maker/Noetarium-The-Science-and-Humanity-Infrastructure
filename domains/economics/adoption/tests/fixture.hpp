#pragma once
#include <economics/adoption/events.hpp>
#include <calx/verification/check.hpp>
#include <array>

namespace {
using namespace economics::adoption;
using calx::verification::Suite;

inline Panel fixture() {
  Panel p;
  for (int i = 0; i < 48; ++i) {
    Unit u;
    u.cluster = i / 2;
    if (i < 28) u.first = i < 10 ? 3 : i < 20 ? 5 : 6;
    double x = (i * 13 % 19 - 9) / 6., z = (i * 5 % 17 - 8) / 5.;
    u.weight = 1 + .4 * (i * 7 % 5);
    u.covariates = {x, z};
    if (i >= 44) u.donor_stop = 5;
    if (i == 16 || i == 17) u.donor_stop = 3;
    for (int t = 0; t < 8; ++t) {
      double noise = .017 * ((11 * i + 3 * t + 2 * i * t) % 17 - 8) + .014 * (i / 2 % 5) * std::cos(t + i / 2);
      double treated = u.first && t >= *u.first ? -.015 * (*u.first) + .08 * (t - *u.first) + .02 * x : 0.;
      u.outcome.push_back(4 + .2 * x + .06 * t + .025 * t * x - .005 * t * t * z + noise + treated);
    }
    p.push_back(std::move(u));
  }
  return p;
}
inline constexpr auto methods = std::array{Method::unadjusted, Method::regression, Method::odds, Method::doubly_robust};

template <class E = std::invalid_argument> bool rejects(auto f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
inline double sum(const Series& a) { return std::accumulate(a.begin(), a.end(), 0.); }
inline double error(std::span<const double> a, std::span<const double> b) {
  return calx::verification::max_difference(a, b);
}
} // namespace
