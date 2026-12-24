// Checks of the discs about black holes: the Eddington limit, the hottest ring, a spectrum whose sum is the light in all, its shape between its ends, and
// the light received from every side against what the disc gives out.

#include <algorithm>
#include <cmath>

#include <astronomy/black_holes/discs.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/verification/check.hpp>

namespace ab = astronomy::black_holes;

int main() {
  using std::numbers::pi;
  calx::verification::Suite s;
  calx::scheduler::ThreadPool pool(4);
  s.check("the Eddington limit of a solar mass of hydrogen, 1.257 × 10³¹ W (relative)", std::fabs(ab::eddington_luminosity(1) / 1.2571e31 - 1), 1e-3);
  ab::Accretion a;
  a.mass = 10; a.spin = 0; a.inclination = pi / 3; a.distance = 2000;
  a.rate = 0.1 * ab::eddington_luminosity(10) / ((1 - std::sqrt(8.0 / 9)) * 9e16);
  ab::AccretionDisc d(a);
  s.check("a tenth of it from ten solar masses (relative)", std::fabs(d.luminosity() / (0.1 * ab::eddington_luminosity(10)) - 1), 3e-3);
  double best = 6.01;
  for (double r = 6.01; r < 20; r += 0.01) if (d.temperature(r) > d.temperature(best)) best = r;
  s.check("without spin the disc is hottest at 9.55 GM/c²", std::fabs(best - 9.55), 0.02);
  const double newton = 0.488 * std::pow(3 * 10 * ab::solar_mass_parameter * a.rate / (8 * pi * physis::radiation::stefan_boltzmann * std::pow(6 * d.length(), 3)), 0.25);
  s.check("at four million kelvin, a fifth cooler than Newton's disc of the same inner edge (the ratio, from 0.8)", std::fabs(d.temperature(best) / newton - 0.8), 0.05);
  d.look(pool);
  const double top = d.temperature(best), nu = physis::radiation::peak_frequency(top);
  const double sum = calx::quadrature::integrate([&](double l) { const double n = std::exp(l); return n * d.spectrum(n); }, std::log(1e-5 * nu), std::log(30 * nu), 0, 1e-8).value;
  s.check("its spectrum sums to its light (relative)", std::fabs(sum / d.received() - 1), 1e-5);
  {
    auto b = a;
    b.outer = 1e7;
    ab::AccretionDisc e(b);
    e.look(pool);
    s.check("between its coldest and its hottest a wide disc's spectrum climbs as ν^{1/3}", std::fabs(std::log(e.spectrum(1.5e-3 * nu) / e.spectrum(5e-4 * nu)) / std::log(3) - 1.0 / 3), 0.03);
  }
  {
    // energy: what reaches every direction is what both faces send, less what falls into the hole and what meets the disc again
    double all = 0;
    const int n = 12;
    for (int i = 0; i < n; i++) {
      auto b = a;
      const double c = (i + 0.5) / n;
      b.inclination = std::acos(c); b.outer = 3000;
      ab::AccretionDisc e(b);
      e.look(pool, 160, 100);
      all += e.received() * 4 * pi * std::pow(b.distance * ab::parsec, 2) / n;
    }
    const double part = all / d.luminosity();
    s.check("without spin, all but a few hundredths of it escapes, as Thorne (1974) found (the share that does, from 0.97)", std::fabs(part - 0.97), 0.03);
  }
  auto h = a;
  h.hardening = 1.7;
  ab::AccretionDisc e(h);
  e.look(pool);
  s.check("hardened light is bluer and no more of it", std::fabs(e.received() / d.received() - 1) + (e.spectrum(8 * nu) > 3 * d.spectrum(8 * nu) ? 0 : 1), 1e-12);
  return s.done();
}
