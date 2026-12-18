#pragma once

#include <klimax/fluctuations/exposure.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <string_view>

namespace examples {
using namespace klimax::fluctuations;
using calx::verification::Suite;

inline Matrix pair(double a, double b, double c, double d) {
  Matrix m(2);
  m.a = {a, b, c, d};
  return m;
}

inline Matrix scalar(double x) {
  Matrix m(1);
  m(0, 0) = x;
  return m;
}

inline Stationary field() {
  Graph graph(5, {{0, 1, .7}, {0, 2, 1.2}, {1, 3, .8}, {2, 3, 1.3}, {3, 4, .9}});
  Dynamics d(graph, pair(-.45, 2.3, -.8, -.21), Vector{.13, .48});
  return Stationary(d, {pair(1, .3, .3, .4),
                        pair(.7, -.2, -.2, .9),
                        {{.6, .1, -.7, .5, .2, .4, 0, 1.3, .8, .1}, {-.2, .3, .6, 0, 0, .2, .8, -.5, .4, -.6}}});
}

inline std::vector<Exposure> schedule() {
  Vector x{0, 1., 0, 0, 0, .5, 0, 0, 0, 0}, y{.2, 0, .2, 0, .2, 0, .2, 0, .2, 0}, z{0, 0, 1., 0, 0, 0, 0, 0, -1., 0};
  return {{x, -.3, -.3, .07}, {y, 0, .5, .08}, {x, 0, 1.5, .05}, {z, .3, .3, .01}, {y, .3, 1.2, .2}, {x, .3, 1.2, 0},
          {z, .5, .8, .1},    {z, .8, 2, .12}, {x, 1.5, 1.5, 0}, {y, 1.5, 2.3, 0}, {z, 4.5, 6.3, 0}};
}

template <class F> inline void rejected(Suite& s, std::string_view name, F f) {
  bool failed = false;
  try {
    f();
  } catch (const std::exception&) {
    failed = true;
  }
  s.require(name, failed);
}

} // namespace examples
