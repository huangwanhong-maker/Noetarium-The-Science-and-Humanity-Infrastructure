// Synthetic timing, coherent strains and null directions. No observational files required.

#include <array>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/gravitational_waves/network.hpp>
#include <calx/verification/check.hpp>

namespace ag = astronomy::gravitational_waves;
using std::numbers::pi;
using Complex = std::complex<double>;

namespace {
template <class F>
bool rejects(F test) {
  try { test(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

void timing(calx::verification::Suite& s) {
  s.check("timing accuracy at SNR 10 and effective bandwidth 100 Hz", ag::timing_precision(10, 100) - 1 / (2000 * pi), 1e-18);
  const std::vector<ag::Detector> pair{{"origin", {}}, {"one ms", {299792.458, 0, 0}}};
  calx::linalg::Matrix covariance(2);
  covariance(0, 0) = 4e-6;
  covariance(1, 1) = 9e-6;
  covariance(0, 1) = covariance(1, 0) = 1e-6;
  // At RA = dec = 0 the second detector is early by 1 ms. Observed late by
  // 2 ms, the difference has residual 3 ms and variance 4 + 9 − 2 = 11 ms².
  const ag::TimingEvent event(pair, {0, 0.002}, covariance, 0);
  const auto fit = event.fit(0, 0);
  s.check("correlated time differences", fit.chi_squared - 9.0 / 11, 1e-14);
  s.check("profiled geocentric epoch", fit.geocentric_time - 0.003 * 3 / 11, 1e-15);
  s.check("two-site ring degeneracy", event.fit(pi / 3, 0).chi_squared - event.fit(0, pi / 3).chi_squared, 1e-14);
  for (double& v : covariance.a) v += 0.0001;
  s.check("common clock variance cancels", ag::TimingEvent(pair, {0, 0.002}, covariance, 0).fit(0, 0).chi_squared - fit.chi_squared, 1e-13);
  s.require("reject mismatched timing inputs", rejects([&] { ag::TimingEvent bad(pair, {0}, covariance, 0); }));
  s.require("reject invalid declination", rejects([&] { event.fit(0, 2); }));
  s.require("reject an unphysical bandwidth", rejects([] { ag::timing_precision(10, 0); }));
  covariance(0, 1) = 0;
  s.require("reject asymmetric covariance", rejects([&] { ag::TimingEvent bad(pair, {0, 0}, covariance, 0); }));
  covariance(1, 0) = covariance(1, 1) = 0;
  s.require("reject singular covariance", rejects([&] { ag::TimingEvent bad(pair, {0, 0}, covariance, 0); }));
}

void sky(calx::verification::Suite& s) {
  const std::vector<ag::Detector> network{ag::hanford(), ag::livingston(), ag::virgo()};
  // A source far from the baseline plane gives two well-separated images.
  const double ra = 2 * pi * 99.5 / 128, dec = std::asin(2 * 41.5 / 64 - 1);
  const auto covariance = ag::independent_errors(std::array{0.0006, 0.00055, 0.0008});
  const auto inject = [&](double sidereal, double t0) {
    std::vector<double> arrivals;
    for (const auto& detector : network) arrivals.push_back(t0 + ag::lateness(detector, ag::towards(ra, dec, sidereal)));
    return ag::TimingEvent(network, arrivals, covariance, sidereal);
  };
  const std::array events{inject(0, 0.42), inject(1.5, 4.0)};
  const auto truth = events[0].fit(ra, dec);
  s.check("Hanford, Livingston, Virgo injection", truth.chi_squared, 1e-24);
  s.check("injected geocentric arrival time", truth.geocentric_time - 0.42, 1e-15);

  // Reflect the sky vector in the plane of the two baselines. The first
  // event retains that ambiguity. A later observation rotates the plane.
  ag::Direction a, b, normal;
  for (int i = 0; i < 3; ++i) {
    a[i] = network[1].place[i] - network[0].place[i];
    b[i] = network[2].place[i] - network[0].place[i];
  }
  for (int i = 0; i < 3; ++i) normal[i] = a[(i + 1) % 3] * b[(i + 2) % 3] - a[(i + 2) % 3] * b[(i + 1) % 3];
  auto mirror = ag::towards(ra, dec, 0);
  double n2 = 0, dot = 0;
  for (int i = 0; i < 3; ++i) { n2 += normal[i] * normal[i]; dot += normal[i] * mirror[i]; }
  for (int i = 0; i < 3; ++i) mirror[i] -= 2 * dot / n2 * normal[i];
  const double other_ra = std::atan2(mirror[1], mirror[0]), other_dec = std::asin(mirror[2]);
  s.check("timing alone leaves a mirror image", events[0].fit(other_ra, other_dec).chi_squared, 1e-24);
  s.require("a rotated network breaks this degeneracy", events[1].fit(other_ra, other_dec).chi_squared > 100);

  const auto first = ag::timing_map(std::span(events).first(1), 128, 64);
  const auto joint = ag::timing_map(events, 128, 64);
  double mass = 0;
  for (const auto& pixel : joint.pixels) mass += pixel.probability;
  s.check("normalized uniform-solid-angle posterior", mass - 1, 1e-13);
  s.check("joint maximum recovers injected right ascension", joint.pixels.front().right_ascension - ra, 1e-14);
  s.check("joint maximum recovers injected declination", joint.pixels.front().declination - dec, 1e-14);
  s.require("joint 90 percent area shrinks", joint.credible_area(0.9) < first.credible_area(0.9));
  s.check("100 percent area includes underflowed tails", joint.credible_area(1) - 4 * pi, 1e-14);
  s.require("reject invalid credibility", rejects([&] { first.credible_area(0); }));
  s.require("reject an empty grid", rejects([&] { ag::timing_map(events, 0, 1); }));

  const auto& h = ag::hanford();
  const std::array flat{ag::TimingEvent({h, h}, {0., 0.}, ag::independent_errors(std::array{0.1, 0.1}), 0)};
  const auto uniform = ag::timing_map(flat, 16, 8);
  s.check("co-located timing leaves the prior unchanged", uniform.credible_area(0.5) - 2 * pi, 1e-14);
}

void projections(calx::verification::Suite& s) {
  // For a source at the north pole these tensors measure +, × and +.
  ag::Detector plus{"plus"}, cross{"cross"};
  plus.response[0][0] = 0.5;
  plus.response[1][1] = -0.5;
  cross.response[0][1] = cross.response[1][0] = -0.5;
  const std::array network{plus, cross, plus};
  const std::array strain{Complex{1, 2}, Complex{3, 4}, Complex{5, 6}};
  calx::linalg::Matrix covariance(3);
  covariance(0, 0) = 2;
  covariance(1, 1) = 4;
  covariance(2, 2) = 5;
  covariance(0, 2) = covariance(2, 0) = 1;
  const ag::Direction north{0, 0, 1};
  const auto p = ag::NetworkResponse(network, north, 0, covariance).project(100, strain);
  s.require("two coherent modes and one null stream", p.rank == 2 && p.null_streams.size() == 1);
  const auto h = p.polarisations.value();
  s.check("correlated plus estimate", std::abs(h[0] - Complex{1.8, 2.8}), 1e-13);
  s.check("cross amplitude", std::abs(h[1] - strain[1]), 1e-13);
  s.check("null energy is the variance-weighted difference", p.null_energy - 32.0 / 5, 1e-13);
  s.check("energy decomposition matches direct inverse covariance", p.coherent_energy + p.null_energy - (113.0 / 9 + 25.0 / 4), 1e-13);
  const auto aligned = ag::NetworkResponse(std::array{plus, plus, plus}, north, 0.4, covariance).project(100, strain);
  s.require("coaligned detectors cannot determine both polarisations", aligned.rank == 1 && !aligned.polarisations && aligned.null_streams.size() == 2);
  const ag::Detector blind{"blind"};
  const auto zero = ag::NetworkResponse(std::array{blind, blind, blind}, north, 0, covariance).project(100, strain);
  s.require("zero response leaves only the null space", zero.rank == 0 && zero.coherent_energy == 0 && zero.null_streams.size() == 3);
  s.require("reject a non-unit source", rejects([&] { ag::NetworkResponse bad(network, {0, 0, 2}, 0, covariance); }));
  s.require("reject incomplete strain data", rejects([&] { ag::NetworkResponse(network, north, 0, covariance).project(100, std::span(strain).first(2)); }));
  s.require("reject invalid uncertainties", rejects([] { ag::independent_errors(std::array{1., std::numeric_limits<double>::quiet_NaN()}); }));
}

void signal(calx::verification::Suite& s) {
  const std::array detectors{ag::hanford(), ag::livingston(), ag::virgo()};
  const auto direction = ag::towards(2.1, 0.2, 0.5);
  const auto noise = ag::independent_errors(std::array{1e-23, 1.5e-23, 2e-23});
  const double psi = 0.33, frequency = 110;
  const Complex plus{2e-22, 3e-23}, cross{-4e-23, 1e-22};
  std::vector<Complex> strain;
  for (const auto& detector : detectors) {
    const auto f = ag::pattern(detector, direction, psi);
    strain.push_back((f.plus * plus + f.cross * cross) * std::polar(1., -2 * pi * frequency * ag::lateness(detector, direction)));
  }
  const ag::NetworkResponse response(detectors, direction, psi, noise);
  const auto result = response.project(frequency, strain);
  const auto recovered = result.polarisations.value();
  s.check("plus quadratures after undoing propagation", std::abs(recovered[0] / plus - 1.), 1e-13);
  s.check("cross quadratures after undoing propagation", std::abs(recovered[1] / cross - 1.), 1e-13);
  s.check("a tensor signal cancels in the null stream", result.null_energy, 1e-24);
  const auto rotated = ag::NetworkResponse(detectors, direction, psi + 0.6, noise).project(frequency, strain);
  s.check("rotating the polarisation basis preserves coherent energy", rotated.coherent_energy / result.coherent_energy - 1, 1e-13);
  s.require("incorrect propagation phase leaks into the null stream", response.project(0, strain).null_energy > 1);
  strain[0] += Complex{5e-22, 0};
  s.require("a single-site glitch is visible in the null stream", response.project(frequency, strain).null_energy > 10);
}
}  // namespace

int main() {
  calx::verification::Suite s;
  timing(s);
  sky(s);
  projections(s);
  signal(s);
  return s.done();
}
