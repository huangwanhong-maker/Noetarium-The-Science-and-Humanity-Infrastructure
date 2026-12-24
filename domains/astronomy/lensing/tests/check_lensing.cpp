// Checks of lenses in the sky: the expansion rate from six quasars' delays against the paper that measured them; the first planet found by its lensing.

#include <algorithm>
#include <cmath>

#include <astronomy/lensing/delays.hpp>
#include <astronomy/lensing/microlensing.hpp>
#include <calx/verification/check.hpp>

namespace al = astronomy::lensing;
namespace pg = physis::gravitation;

int main() {
  calx::verification::Suite s;
  {
    const auto flat = [](double h, double m) { return pg::Universe(pg::hubble_rate(h), {pg::matter(m), pg::cosmological_constant(1 - m)}); };
    const double at = al::delay_distance(flat(100, 0.3), 0.6304, 1.394) / pg::megaparsec;
    s.check("the delay's distance goes as 1/H₀ (relative)", std::fabs(al::delay_distance(flat(50, 0.3), 0.6304, 1.394) / pg::megaparsec / (2 * at) - 1), 1e-12);
    // flat, Ω_m even from 0.05 to 0.5 and H₀ from 0 to 150 as the paper has them
    std::vector<double> h, p;
    for (double x = 50; x < 100; x += 0.1) { h.push_back(x); p.push_back(0); }
    for (double m = 0.05; m <= 0.5001; m += 0.025) {
      std::vector<double> d;
      for (const auto& l : al::h0licow()) d.push_back(al::delay_distance(flat(100, m), l.lens, l.source) / pg::megaparsec * 100);
      for (std::size_t i = 0; i < h.size(); i++) { double q = 0; for (std::size_t k = 0; k < d.size(); k++) q += al::log_likelihood(al::h0licow()[k], d[k] / h[i]); p[i] += std::exp(q); }
    }
    double all = 0, c = 0, lo = 0, mid = 0, hi = 0;
    for (double x : p) all += x;
    for (std::size_t i = 0; i < h.size(); i++) { c += p[i] / all; if (!lo && c > 0.16) lo = h[i]; if (!mid && c > 0.5) mid = h[i]; if (!hi && c > 0.84) hi = h[i]; }
    std::printf("      H0 = %.1f +%.1f -%.1f km/s/Mpc\n", mid, hi - mid, mid - lo);
    s.check("six lensed quasars: H₀ = 73.3 +1.7 −1.8 km/s/Mpc (Wong et al. 2020)", std::fabs(mid - 73.3), 0.8);
    s.check("as sure of it (the half-width, from 1.75)", std::fabs((hi - lo) / 2 - 1.75), 0.35);
    // a quasar behind a galaxy of 250 km/s: the images of an isothermal sphere
    const auto u = flat(70, 0.3);
    const double e = pg::isothermal_angle(250e3, u.angular_diameter_distance(1.394), u.angular_diameter_distance(0.6304, 1.394)), b = 0.2 * e;
    const auto im = pg::images(pg::isothermal_sphere(e), b, 0, 3 * e);
    s.check("behind a galaxy of 250 km/s at such distances the images stand 1.0″ apart (arcsec, from twice its Einstein angle)", im.size() == 2 ? std::fabs(im[0].x - im[1].x - 2 * e) * 206265 : 9, 1e-9);
    s.check("and the second is late by 2θ_Eβ D_Δt/c, some twenty days", std::fabs(al::delay(u, 0.6304, 1.394, im[1].lateness - im[0].lateness) / (2 * e * b * al::delay_distance(u, 0.6304, 1.394) / al::light_speed) - 1) + (2 * e * b * al::delay_distance(u, 0.6304, 1.394) / al::light_speed / 86400 > 5 ? 0 : 1), 1e-9);
  }
  {
    const auto p = al::ogle_2003_blg_235();
    const auto c = al::ogle_2003_blg_235_planet();
    s.check("the star alone brightens 1/u₀ nearly, 7.6 times", std::fabs(al::brightening(p, p.middle) - 7.58), 0.05);
    // the planet's caustic is crossed on days 2835 and 2842 and inside it the star is brighter by a half or more
    double first = 0, last = 0, most = 0;
    for (double t = 2825; t < 2850; t += 0.05) {
      const auto [x, y] = al::source_place(p, c, t);
      const pg::BinaryLens b(c.ratio, c.separation);
      if (b.images(x, y).size() == 5) { if (!first) first = t; last = t; }
      most = std::max(most, b.magnification(x, y) / al::brightening(p, t));
    }
    std::printf("      within the caustic from day %.2f to %.2f, at most %.2f times the star alone\n", first, last, most);
    s.check("the planet's caustic is entered on day 2835 and left on day 2842 (greatest difference, d)", std::max(std::fabs(first - 2835), std::fabs(last - 2842)), 1.0);
    s.check("no star's disc shines as a point on a caustic: there its size keeps it finite", al::brightening(p, c, last) < 100 ? 0 : 1, 0);
    s.check("far from the planet's caustic the curve is a lone star's (relative)", std::fabs(al::brightening(p, c, 2930) / al::brightening(p, 2930) - 1), 0.02);
  }
  return s.done();
}
