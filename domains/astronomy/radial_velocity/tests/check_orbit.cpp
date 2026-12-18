#include "test.hpp"

int main() {
  Suite s;
  Shape p{11.7, .91, -.04};
  // Direct numerical integration and a bracketed Kepler solve, see reference.py.
  for (auto [t, w, a, b] : std::array<std::array<double, 4>, 4>{{{-.1, .33, .698386080420125, -.86094303642732},
                                                                 {4.5, .78, -.085891993279037, .089315601350327},
                                                                 {-10., 25.92, -.000259043845935, .036852545128919},
                                                                 {.01, 11.7, 0, 0}}}) {
    auto value = basis(p, t, w);
    s.check("quadrature cosine", value.cosine - a, 2e-12);
    s.check("quadrature sine", value.sine - b, 2e-12);
  }
  Orbit q{p, 12, .4};
  s.check("periastron velocity", velocity({{10, .6, 0}, 10, 0}, 0) - 16, 1e-12);
  s.check("apastron velocity", velocity({{10, .6, 0}, 10, 0}, 5) + 4, 1e-12);
  s.check("circular receding sign", velocity({{10, 0, 0}, 10, tau / 4}, 2.5) + 10, 1e-13);
  s.check("circular exposure attenuation", velocity({{10, 0, 0}, 10, 0}, 0, 5) - 40 / tau, 1e-12);
  s.check("complete periods vanish", velocity(q, 100, 2 * p.period), 1e-12);
  s.check("prolonged exposure", velocity(q, 20, 3.3 * p.period) - .3 / 3.3 * velocity(q, 20 + p.period / 2, .3 * p.period),
          1e-11);
  s.check("vanishing exposure", velocity(q, -.1, 1e-15) - velocity(q, -.1), 1e-12);
  s.check("time translation", velocity(q, -3.4 + p.period) - velocity(q, -3.4), 1e-12);
  s.check("arbitrary circular phase", velocity({{1, 0, .5}, 10, .2}, 3.2) - velocity({{1, 0, 0}, 10, .7}, 3.2), 1e-12);
  double max_error = 0;
  for (auto e : {0., .4, .87, .989, .9999})
    for (int j = -27; j <= 27; ++j) {
      auto z = basis({10, e, 0}, j / 37.);
      max_error = std::max(max_error, std::abs(std::hypot(z.cosine - e, z.sine) - 1));
    }
  s.check("unit anomaly direction", max_error, 2e-10);

  double gm = 1.21e20;
  double worst = 0, axis = 0, speed = 0;
  for (auto ratio : {1e-7, .03, .5, 1., 2., 300.})
    for (auto inc : {.04, .5, 1.}) {
      auto n = tau / (day * p.period);
      auto r = std::cbrt(gm * (1 + ratio) / (n * n));
      auto v = n * r * ratio * inc / (1 + ratio) / std::sqrt(1 - p.eccentricity * p.eccentricity);
      auto f = mass({p, v, 2.1}, gm, inc);
      worst = std::max(worst, std::abs(f.ratio / ratio - 1));
      axis = std::max(axis, std::abs(f.relative_axis_m / r - 1));
      speed = std::max(speed, std::abs(f.projected_star_axis_m / (r * ratio * inc / (1 + ratio)) - 1));
    }
  s.check("exact two-body mass inversion", worst, 2e-13);
  s.check("relative semimajor axis", axis, 2e-13);
  s.check("projected stellar semimajor axis", speed, 2e-13);
  s.require("edge-on lower bound", mass(q, gm).ratio < mass(q, gm, .8).ratio);
  s.check("zero velocity", mass({p, 0, 0}, gm).ratio, 0);
  rejects(s, "nonpositive period", [] { basis({0, .7, 0}, 1); });
  rejects(s, "near-parabolic orbit", [] { basis({1, .99999, 0}, 1); });
  rejects(s, "nonfinite phase", [] { basis({1, 0, nan_value}, 1); });
  rejects(s, "negative duration", [&] { velocity(q, 1, -1); });
  rejects(s, "unresolved epoch", [&] { velocity(q, 1e20); });
  rejects(s, "negative amplitude", [&] { velocity({p, -1, 1}, 1); });
  rejects(s, "face-on degeneracy", [&] { mass(q, gm, 0); });
  rejects(s, "nonfinite GM", [&] { mass(q, nan_value); });
  return s.done();
}
