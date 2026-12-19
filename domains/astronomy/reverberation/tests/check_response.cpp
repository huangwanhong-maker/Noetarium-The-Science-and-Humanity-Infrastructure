#include "common.hpp"
namespace {
// Integrate one interval with the exact inner exponential primitive,
// split at the cusp crossings. Independent of the C++ overlap partition.
double integral(double d, double a, double b) {
  auto primitive = [](double x) { return std::copysign(-std::expm1(-std::abs(x)), x); };
  auto inner = [&](double x) { return b ? (primitive(x + .5 * b) - primitive(x - .5 * b)) / b : std::exp(-std::abs(x)); };
  if (!a) return inner(d);
  double lo = d - a / 2, hi = d + a / 2;
  double z = 0;
  std::array bounds{lo, std::clamp(-b / 2, lo, hi), std::clamp(b / 2, lo, hi), hi};
  for (int k = 0; k < 3; ++k) {
    double x = bounds[k], step = (bounds[k + 1] - x) / 256;
    for (int j = 0; j < 256; ++j) {
      double y = x + step * j;
      z += (inner(y) + 4 * inner(y + step / 2) + inner(y + step)) * step / 6;
    }
  }
  return z / a;
}
} // namespace
int main() {
  Suite s;
  for (double a : {0., .2, 1., 3., 9.})
    for (double b : {0., .15, 1., 4., 7.}) {
      Driver d{1., 1., {{Box{12, a}}, {Box{9, b}}}};
      for (double x : {-12., -3.2, -.5, 0., .5, .5 * (a + b), .5 * (a - b), 2.1, 9.}) {
        double v = covariance(d, 0, 1, x + 3);
        s.check("integral", v - integral(x, a, b), 2e-10);
        s.check("time reversal", v - covariance(d, 1, 0, -x - 3), 2e-14);
      }
    }
  for (double w : {1e-2, 1e-5, 1e-9, 1e-14}) {
    Driver d{1., 1., {{Box{1, w}}}};
    double series = 1 + w * (-1. / 3 + w * (1. / 12 + w * (-1. / 60 + w / 360)));
    s.check("tiny box", covariance(d, 0, 0, 0) - series, 1e-13);
  }
  auto d = echo();
  d.bands.push_back({Box{0, 0, -2}, Box{5, 2, .8}});
  s.check("signed response",
          covariance(d, 2, 2, 0) - (4 * covariance(d, 0, 0, 0) + covariance(d, 1, 1, 0) - 4 * covariance(d, 0, 1, 0)),
          1e-13);
  s.require("orientation", covariance(d, 1, 0, 5) > covariance(d, 1, 0, -5));
  s.require("disjoint underflow", covariance(d, 2, 2, 1e5) == 0);
  s.require("bad band", rejects([&] { covariance(d, 3, 1, 0); }));
  s.require("bad time", rejects([&] { covariance(d, 1, 1, NAN); }));
  for (Box b : {Box{1, 3}, Box{1, -1}, Box{NAN}, Box{0, 0, INFINITY}}) {
    d.bands[0] = {b};
    s.require("invalid box", rejects([&] { covariance(d, 0, 0, 0); }));
  }
  d.bands[0].clear();
  s.require("empty response", rejects([&] { covariance(d, 0, 0, 0); }));
  return s.done();
}
