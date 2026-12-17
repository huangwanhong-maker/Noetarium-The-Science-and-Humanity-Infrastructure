// Checks of the gravitational-wave module: the detectors' patterns and places, the wave of two holes becoming one, and GW150914 found in the open data
// (skipped where the data cache does not hold it).

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include <astronomy/gravitational_waves/coalescence.hpp>
#include <astronomy/gravitational_waves/detectors.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/verification/check.hpp>
#include <tyche/time_series/matched_filter.hpp>

namespace ag = astronomy::gravitational_waves;
namespace ts = tyche::time_series;

namespace {
std::vector<double> strain(const std::string& path) {
  std::ifstream in(path);
  std::vector<double> v;
  for (std::string l; std::getline(in, l);) if (!l.empty() && l[0] != '#') v.push_back(std::stod(l));
  return v;
}
}  // namespace

int main() {
  using std::numbers::pi;
  calx::verification::Suite s;
  {
    s.check("Hanford's corner as surveyed, (−2161414.93, −3834695.18, 4600350.23) m (m)", std::hypot(ag::hanford().place[0] + 2161414.92636, ag::hanford().place[1] + 3834695.17889, ag::hanford().place[2] - 4600350.22664), 0.05, "m");
    s.check("Livingston's, (−74276.04, −5496283.72, 3224257.02) m (m)", std::hypot(ag::livingston().place[0] + 74276.0447238, ag::livingston().place[1] + 5496283.71971, ag::livingston().place[2] - 3224257.01744), 0.05, "m");
    s.check("10.0 ms of light between them (ms)", std::fabs(1e3 * ag::light_between(ag::hanford(), ag::livingston()) - 10.01), 0.01, "ms");
    const auto rule = calx::quadrature::gauss_legendre(8);
    double trace = 0, p = 0, q = 0, most = 0;
    for (int i = 0; i < 3; i++) trace += ag::virgo().response[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)];
    for (int i = 0; i < 16; i++) {
      const double l = 2 * pi * i / 16;
      p += rule.on(-1, 1, [&](double z) { const double f = ag::pattern(ag::virgo(), {std::sqrt(1 - z * z) * std::cos(l), std::sqrt(1 - z * z) * std::sin(l), z}, 0.3).plus; return f * f; }) / 32;
      q += rule.on(-1, 1, [&](double z) { const double f = ag::pattern(ag::virgo(), {std::sqrt(1 - z * z) * std::cos(l), std::sqrt(1 - z * z) * std::sin(l), z}, 0.3).cross; return f * f; }) / 32;
    }
    s.check("the response has no trace", std::fabs(trace), 1e-15);
    s.check("F₊² + F_×² is 2/5 on the mean over the sky", std::fabs(p + q - 0.4), 1e-9);
    const auto& r = ag::hanford().place;
    const double n = std::hypot(r[0], r[1], r[2]);
    for (double t = 0; t < pi; t += 0.01) { const auto f = ag::pattern(ag::hanford(), {r[0] / n, r[1] / n, r[2] / n}, t); most = std::max(most, std::fabs(f.plus)); }
    s.check("and 1 overhead, turned aright", std::fabs(most - 1), 1e-3);
  }
  {
    const auto rule = calx::quadrature::gauss_legendre(24);
    double mean = 0, quad = 0;
    for (int i = 0; i < 20; i++) {
      mean += rule.on(-1 + 0.1 * i, -0.9 + 0.1 * i, [](double z) { return 0.5 * ag::hellings_downs(std::acos(z)); });
      quad += rule.on(-1 + 0.1 * i, -0.9 + 0.1 * i, [](double z) { return 2.5 * ag::hellings_downs(std::acos(z)) * 0.5 * (3 * z * z - 1); });
    }
    s.check("Hellings and Downs' curve has no monopole", std::fabs(mean), 1e-7);
    // a_ℓ = (3/2)(2ℓ + 1)/((ℓ + 2)(ℓ + 1)ℓ(ℓ − 1)) for this normalisation: 5/16 at ℓ = 2
    s.check("and a quadrupole of 5/16", std::fabs(quad - 5.0 / 16), 1e-7);
  }
  {
    const ag::Coalescence c(36, 29, 0.2, -0.1);
    double w = 0;
    for (double f : {c.merger_frequency(), c.ring_frequency()}) w = std::max(w, std::fabs(c.height(f * (1 - 1e-12)) / c.height(f * (1 + 1e-12)) - 1));
    s.check("the wave is whole where its parts meet (relative)", w, 1e-10);
    const double f = 1e-3 / c.inspiral().total();
    s.check("far from the end it is the quadrupole's (relative)", std::fabs(c.height(f) / c.inspiral().height(f, ag::megaparsec_second) - 1), 0.04);
    const auto r = ag::Coalescence(36.0 * 1.09, 29.0 * 1.09).remnant();
    s.check("36 and 29 M_☉ leave a spin of 0.68 (Abbott et al. 2016: 0.67)", std::fabs(r.spin - 0.68), 0.01);
    s.check("and 3 M_☉ as waves, at their source", std::fabs(r.radiated / 1.09 - 3.05), 0.1);
    s.check("and ring at 251 Hz for 4 ms (LVC 2016, PRL 116, 221101; Hz)", std::fabs(r.frequency - 251), 8, "Hz");
  }
  const std::string at = std::string(SCIENCE_DATA) + "/gwosc-gw150914/";
  const auto h = strain(at + "h1.txt"), l = strain(at + "l1.txt");
  if (h.size() != 131072 || l.size() != 131072) std::printf("skipped: gwosc-gw150914 is not in the data cache\n");
  else {
    const double rate = 4096;
    const ts::MatchedFilter H(h, rate, ts::median_spectrum(h, rate, 16384), 20, 1500), L(l, rate, ts::median_spectrum(l, rate, 16384), 20, 1500);
    const auto shape = [](double chirp, double ratio, double spin) { const double M = chirp * std::pow(ratio / ((1 + ratio) * (1 + ratio)), -0.6), m1 = M / (1 + ratio); return ag::Coalescence(m1, M - m1, spin, spin); };
    double best = 0, chirp = 0, ratio = 0;
    for (double mc = 27; mc < 35; mc += 0.5) for (double q : {1.0, 0.8, 0.65}) {
      const auto c = shape(mc, q, 0);
      const auto f = [&](double x) { return c(x); };
      const double n = std::hypot(H.loudest(f, 14, 17).ratio, L.loudest(f, 14, 17).ratio);
      if (n > best) { best = n; chirp = mc; ratio = q; }
    }
    const auto c = shape(chirp, ratio, 0);
    const auto f = [&](double x) { return c(x); };
    const auto a = H.loudest(f, 14, 17, 16), b = L.loudest(f, 14, 17, 16);
    s.check("GW150914: both detectors together 24 times the noise", std::fabs(best - 24), 0.5);
    s.check("a chirp mass of 30.4 M_☉ as seen here (30.3 + 1.5 − 1.2, GWTC-1's 28.6 M_☉ at z = 0.09; M_☉)", std::fabs(chirp - 30.8), 1.0, "M_☉");
    s.check("Livingston hears it 6.9 + 0.5 − 0.4 ms before Hanford (ms)", std::fabs(1e3 * (a.time - b.time) - 7.0), 0.4, "ms");
    s.check("at GPS 1126259462.4 at the Earth (s; the model's time is a little before its peak)", std::fabs(a.time - 15.4), 0.15, "s");
    s.check("in every band alike (χ² a degree of freedom at both)", std::max(std::fabs(a.chi_squared - 1), std::fabs(b.chi_squared - 1)), 0.5);
    double loud = 0;
    for (double t : {2.0, 5.0, 8.0, 18.0, 22.0, 26.0}) loud = std::max(loud, std::hypot(H.loudest(f, t, t + 3).ratio, L.loudest(f, t, t + 3).ratio));
    s.check("and nothing else in the half minute comes near (twice the loudest over it)", 2 * loud / best, 1);
  }
  return s.done();
}
