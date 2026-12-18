#include "common.hpp"
#include <calx/quadrature/gauss.hpp>

namespace {
// Integrate the two-dimensional sky directly in fixed Earth axes.
// Build a transverse basis directly in Earth polar coordinates.
// No azimuthal or Bessel reduction is used for the reference.
Direction sky(const Detector& a, const Detector& b, double hz, std::size_t order) {
  const auto rule = calx::quadrature::gauss_legendre(order);
  std::array<long double, 3> sum{};
  for (std::size_t i = 0; i < order; ++i) {
    const double z = rule.x[i], r = std::sqrt(1 - z * z);
    for (std::size_t j = 0; j < 2 * order; ++j) {
      const auto angle = std::numbers::pi * (j + .125) / order;
      const double c = std::cos(angle), s = std::sin(angle);
      const Direction n{r * c, r * s, z}, p{z * c, z * s, -r}, q{-s, c, 0};
      const auto axes = [&](const Detector& d) {
        const auto inner = [&](Direction x, Direction y) {
          double yx = 0;
          for (std::size_t h = 0; h < 3; ++h)
            for (std::size_t k = 0; k < 3; ++k)
              yx += d.response[h][k] * x[h] * y[k];
          return yx;
        };
        return std::array{inner(p, p) - inner(q, q), 2 * inner(p, q), 2 * inner(p, n), 2 * inner(q, n),
                          inner(p, p) + inner(q, q)};
      };
      const auto x = axes(a), y = axes(b);
      double dt = 0;
      for (std::size_t h = 0; h < 3; ++h)
        dt += n[h] * (a.place[h] - b.place[h]) / 299792458.;
      const auto factor = rule.w[i] * std::cos(2 * std::numbers::pi * hz * dt) * 2.5 / (4 * order);
      sum[0] += factor * (x[0] * y[0] + x[1] * y[1]);
      sum[1] += factor * (x[2] * y[2] + x[3] * y[3]);
      sum[2] += 2 * factor * x[4] * y[4];
    }
  }
  return {double(sum[0]), double(sum[1]), double(sum[2])};
}
void geometry(Suite& s) {
  Detector lab{"ideal", {}, {{{.5, 0, 0}, {0, -.5, 0}, {0, 0, 0}}}};
  auto second = lab;
  second.response[0][0] = -.5;
  second.response[1][1] = .5;
  for (const auto mode : {Polarization::tensor, Polarization::vector, Polarization::breathing}) {
    const double expected = mode == Polarization::breathing ? 1. / 3 : 1.;
    s.check("aligned response", Overlap(lab, lab, mode)(800.) - expected, 1.e-14);
    s.check("arm reversal", Overlap(lab, second, mode)(0.) + expected, 1.e-14);
  }
  second.response = {{{0, .5, 0}, {.5, 0, 0}, {0, 0, 0}}};
  s.check("orthogonal tensor null", Overlap(lab, second)(0.), 1.e-14);
  for (auto [a, b] : {std::pair{gw::hanford(), gw::livingston()}, std::pair{gw::livingston(), gw::virgo()},
                      std::pair{gw::hanford(), gw::virgo()}}) {
    const Overlap tensor(a, b), vector(a, b, Polarization::vector), scalar(a, b, Polarization::breathing);
    double analytic = 0;
    for (std::size_t i = 0; i < 3; ++i)
      for (std::size_t j = 0; j < 3; ++j)
        analytic += 2 * a.response[i][j] * b.response[i][j];
    s.check("zero phase contraction", tensor(0.) - analytic, 1.e-13);
    s.check("travel time", tensor.travel_seconds() - gw::light_between(a, b), 1.e-15);
    for (double f : {1.e-5, 1., 25., 60., 157., 400., 1726.}) {
      const auto order = f > 500 ? 256u : 80u;
      const auto reference = sky(a, b, f, order);
      const Direction computed{tensor(f), vector(f), scalar(f)};
      s.check("full sky quadrature in three polarizations", max_error(computed, reference), 5.e-13);
      s.check("even baseline", tensor(f) - Overlap(b, a)(f), 1.e-13);
    }
  }
  const Overlap hl(gw::hanford(), gw::livingston());
  s.require("HL sign crossing", hl(0.) < -.88 && hl(60.) < 0 && hl(70.) > 0);
  s.require("negative frequency", refused([&] { hl(-1.); }));
  lab.place[2] = NAN;
  s.require("missing vertex", refused([&] { Overlap bad(lab, second); }));
}
void conversion(Suite& s) {
  const double scale = strain_scale(25., 67.9);
  s.check("Hubble scaling", strain_scale(25., 135.8) / scale - 4., 1.e-13);
  s.check("frequency scaling", strain_scale(50., 67.9) / scale - .125, 1.e-13);
  const auto p = cross_psd(25., -1.e-48, 3.e-47, -.7, 67.9);
  s.check("signed detector response", p.response / scale + .7, 1.e-14);
  s.check("zero transfer retained", cross_psd(25., 2.e-49, 1.e-47, 0., 67.9).response, 0.);
  s.check("PSD pair, exposure and bandwidth", cross_sd(1.e-44, 9.e-44, 2.e6, .25) / 3.e-47 - 1., 1.e-14);
  s.require("invalid DC scale", refused([] { strain_scale(0., 70.); }));
  s.require("invalid exposure", refused([] { cross_sd(1., 2., 0., 3.); }));
  s.require("unknown ORF", refused([] { cross_psd(20., 0., 2., NAN, 67.9); }));
  s.require("missing Hubble scale", refused([] { strain_scale(10., NAN); }));
}
} // namespace
int main() {
  Suite s;
  geometry(s);
  conversion(s);
  return s.done();
}
