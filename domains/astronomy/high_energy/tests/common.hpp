#pragma once
#include <astronomy/high_energy/inference.hpp>
#include <calx/verification/check.hpp>
#include <array>
namespace {
using namespace astronomy::high_energy;
using calx::verification::Suite;
template <class Error = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const Error&) {
    return true;
  }
  return false;
}
[[maybe_unused]] Observation mock(std::size_t detector = 0) {
  Observation run;
  run.instrument = detector;
  for (int j = 0; j < 8; ++j) {
    double low = std::exp(.5 * (j - 4));
    Vector weights(8);
    if (j) weights[j - 1] = .18;
    weights[j] = .65;
    if (j < 7) weights[j + 1] = .1;
    run.bins.push_back({low, std::exp(.5 * (j - 3)), 230. * low, weights});
    run.counts.push_back({0, 100, .1});
  }
  auto prediction = fold(run, {0., 2.25, .2, 1.}, detector == 0 ? .04 : -.04);
  for (int j = 0; j < 8; ++j)
    run.counts[j].on = static_cast<unsigned>(std::round(prediction[j].value + 10));
  return run;
}
} // namespace
