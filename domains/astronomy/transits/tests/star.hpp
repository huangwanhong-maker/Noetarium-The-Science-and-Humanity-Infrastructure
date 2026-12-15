// An artificial star for the checks: spots turning and slowly changing, a level that jumps at every quarter, gaps, flicker that is
// correlated over hours, and whatever crosses it. Everything about it is known.

#pragma once

#include <astronomy/transits/injection.hpp>

#include <calx/random/stream.hpp>

#include <cmath>
#include <functional>
#include <numbers>

namespace check {

namespace at = astronomy::transits;

struct Making {
  double days = 360;
  double white = 60e-6;        // of one exposure
  double red = 30e-6;          // of an autoregression with a memory of three hours
  double spots = 2e-3;         // turning in 11.3 days and half of it
  double wander = 1;           // radians by which their phase comes and goes, over two and three months
  std::uint32_t seed = 1;
};

inline at::LightCurve star(const Making& m, const std::function<double(double)>& light = [](double) { return 1.0; }) {
  at::LightCurve c;
  c.exposure = 0.0204336;
  c.about["name"] = "artificial";
  calx::random::Stream z(2026, m.seed, 0, 0);
  const double keep = std::exp(-c.exposure / 0.125), pi = std::numbers::pi;
  const double when = 2 * pi * z.uniform(), then = 2 * pi * z.uniform();
  double x = z.normal();
  for (int i = 0; c.exposure * i < m.days; i++) {
    const double t = 131.5 + c.exposure * i;
    const int quarter = static_cast<int>(c.exposure * i / 90);
    x = keep * x + std::sqrt(1 - keep * keep) * z.normal();
    const double noise = m.white * z.normal() + m.red * x;
    if (std::fmod(c.exposure * i, 30.0) > 29.0) continue;            // a day's pause each month
    const double turn = 2 * pi * t / 11.3 + m.wander * (std::sin(2 * pi * t / 97 + when) + 0.7 * std::sin(2 * pi * t / 61 + then));
    const double course = 1 + m.spots * (std::sin(turn) + 0.4 * std::sin(2 * turn + 1));
    c.time.push_back(t);
    c.flux.push_back(1e5 * (1 + 0.03 * quarter) * course * light(t) * (1 + noise));
    c.error.push_back(1e5 * m.white);
    c.quality.push_back(i % 997 == 0 ? 128 : 0);
    if (i % 997 == 0) c.flux.back() *= 1.01;                          // what the flag is for
    c.segment.push_back(static_cast<std::uint16_t>(quarter));
  }
  return c;
}

}  // namespace check
