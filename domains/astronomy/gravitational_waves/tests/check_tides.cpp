// Independent absolute phase and complex strain checks for TaylorF2.
#include <algorithm>
#include <cmath>
#include <complex>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

#include <astronomy/gravitational_waves/tides.hpp>
#include <calx/verification/check.hpp>

namespace gw = astronomy::gravitational_waves;
using gw::TaylorF2;
using gw::TidalSeries;

namespace {
bool rejected(auto f) {
  try { f(); } catch (const std::domain_error&) { return true; }
  return false;
}

void independent_samples(calx::verification::Suite& s) {
  std::ifstream in(std::string(GW_FIXTURES) + "/taylorf2_reference.txt");
  std::string header;
  std::getline(in, header);
  double m1, m2, s1, s2, l1, l2, k1, k2, d, f, phase, re, im;
  int pn, n = 0, n5 = 0, n6 = 0, n75 = 0;
  double phase_error = 0, strain_error = 0, correction_error = 0, largest_shift = 0;
  bool finite = true;
  while (in >> m1 >> m2 >> s1 >> s2 >> l1 >> l2 >> k1 >> k2 >> d >> pn >> f >> phase >> re >> im) {
    TidalSeries order;
    if (pn == 10) { order = TidalSeries::leading_5pn; ++n5; }
    else if (pn == 12) { order = TidalSeries::through_6pn; ++n6; }
    else if (pn == 15) { order = TidalSeries::lalsuite_8_0_2; ++n75; }
    else break;
    ++n;
    const TaylorF2 ref(m1, m2, s1, s2, l1, l2, k1, k2, order);
    const std::complex<double> h(re, im);
    const double de = std::abs(ref.phase(f) - phase);
    const double dh = std::abs(ref(f, d) - h) / std::abs(h);
    finite = finite && std::isfinite(de) && std::isfinite(dh);
    phase_error = std::max(phase_error, de);
    strain_error = std::max(strain_error, dh);
    if (pn != 15) continue;
    const TaylorF2 corrected(m1, m2, s1, s2, l1, l2, k1, k2);
    // Eq. (4) of Narikawa et al. v5 minus the LALSuite 8.0.2 coefficients.
    const double weighted = l1 * std::pow(m1 / (m1 + m2), 4) + l2 * std::pow(m2 / (m1 + m2), 4);
    const double shift = -5.0 / 12 * weighted * std::pow(std::numbers::pi * (m1 + m2) * gw::solar_second * f, 3);
    const double diff = corrected.tidal_phase(f) - ref.tidal_phase(f) - shift;
    finite = finite && std::isfinite(diff);
    correction_error = std::max(correction_error, std::abs(diff));
    largest_shift = std::max(largest_shift, std::abs(shift));
  }
  s.require("complete LALSuite 8.0.2 fixtures at 5, 6 and 7.5PN", in.eof() && n == 66 && n5 == 18 && n6 == 18 && n75 == 30);
  s.require("every reference comparison is finite", finite);
  s.check("LALSimulation unwrapped intrinsic phase", phase_error, 1e-10, "rad");
  // The Mpc/c constant shared with Coalescence differs by 1.59e-10 from LAL.
  s.check("LALSimulation complex strain relative error", strain_error, 2e-10);
  s.check("exact 2025 correction to the 7PN tidal phase", correction_error, 1e-14, "rad");
  s.require("fixtures resolve the change of phase", largest_shift > 0.001);
}
}  // namespace

int main() {
  calx::verification::Suite s;
  independent_samples(s);

  const TaylorF2 point(1.5, 1.2);
  const TaylorF2 leading(1.5, 1.2, 0, 0, 280, 660, 1, 1, TidalSeries::leading_5pn);
  const TaylorF2 binary(1.5, 1.2, .05, -.03, 280, 660, 4, 7);
  const TaylorF2 other(1.2, 1.5, -.03, .05, 660, 280, 7, 4);
  const TaylorF2 zero_tide(1.5, 1.2, .05, -.03, 0, 0, 4, 7);
  const TaylorF2 equal(1.4, 1.4, 0, 0, 420, 420);
  s.check("nonspinning point masses recover the physis series", point.phase(100) - point.inspiral().phase(100), 1e-11, "rad");
  s.check("leading tides recover the physis series", leading.phase(500) - leading.inspiral().phase(500), 1e-12, "rad");
  s.check("combined deformability for identical stars", equal.inspiral().tides - 420, 1e-12);
  s.check("swapping all properties preserves phase", binary.phase(125) - other.phase(125), 1e-11, "rad");
  s.check("isolate the tidal phase at high frequency", binary.phase(900) - zero_tide.phase(900) - binary.tidal_phase(900), 2e-13, "rad");
  s.require("tides advance coalescence", binary.tidal_phase(700) < binary.tidal_phase(100) && binary.tidal_phase(100) < 0);
  s.check("leading tidal phase scales as frequency to the five-thirds", leading.tidal_phase(80) / leading.tidal_phase(10) - 32, 1e-12);
  s.check("face-on amplitude agrees with physis", std::abs(binary(100, 40)) / binary.inspiral().height(100, 40 * gw::megaparsec_second) - 1, 5e-15);
  s.check("amplitude scales inversely with distance", std::abs(binary(100, 20) / binary(100, 100) - 5.0), 2e-15);
  s.check("shared effective spin convention", binary.effective_spin() - gw::Coalescence(1.5, 1.2, .05, -.03).effective_spin(), 1e-15);
  s.require("one-sided spectrum with an exclusive Schwarzschild ISCO cut",
            binary(0) == 0. && binary(-10) == 0. && binary(binary.last_frequency()) == 0. &&
            binary.height(std::nextafter(binary.last_frequency(), 0.)) > 0);

  constexpr double nan = std::numeric_limits<double>::quiet_NaN();
  constexpr double inf = std::numeric_limits<double>::infinity();
  s.require("reject invalid masses", rejected([] { TaylorF2(0, 1); }) && rejected([&] { TaylorF2(1, inf); }));
  s.require("reject invalid spins", rejected([] { TaylorF2(1, 1, -1); }) && rejected([&] { TaylorF2(1, 1, 0, nan); }));
  s.require("reject invalid deformabilities", rejected([] { TaylorF2(1, 1, 0, 0, -2); }) && rejected([&] { TaylorF2(1, 1, 0, 0, 0, inf); }));
  s.require("reject invalid quadrupole constants", rejected([] { TaylorF2(1, 1, 0, 0, 0, 0, 0); }));
  s.require("reject invalid frequency", rejected([&] { binary.phase(0); }) && rejected([&] { binary(nan); }));
  s.require("reject invalid distance", rejected([&] { binary(50, -1); }) && rejected([&] { binary(50, inf); }));
  return s.done();
}
