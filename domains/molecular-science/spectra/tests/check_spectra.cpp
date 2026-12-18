#include <molecular_science/spectra/vibrational.hpp>
#include <calx/verification/check.hpp>
#include "../examples/water.hpp"
#include "fixtures/reference.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

using namespace molecular_science;
using namespace molecular_science::spectra;
using calx::verification::Suite;
using Vec = std::vector<double>;
using geometry::Vec3;
using geometry::Positions;

namespace {
double error(std::span<const double> a, std::span<const double> b) {
  if (a.size() != b.size()) throw std::runtime_error("reference size mismatch");
  double worst = 0;
  for (std::size_t i = 0; i < a.size(); ++i) worst = std::max(worst, std::abs(a[i]-b[i]));
  return worst;
}

double area(std::span<const double> y, double spacing) {
  return spacing * std::accumulate(y.begin(),y.end(),0.);
}

bool rejects(auto f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void oracle(Suite& s) {
  Positions dipoles;
  for (int i = 0; i < 103; ++i)
    dipoles.push_back({.02*std::sin(.80*i)+.07, .05*std::cos(.37*i), .003*(i%7)});
  const auto ir = dipole_spectrum(dipoles, {.001,31,12});
  const auto& d = ir.signal;
  s.require("overlapping complete segments and tail", d.segments == 7 && d.hop == 12 && d.unused == 0);
  s.check("Hann dipole density vs SciPy Welch", error(d.density,reference::density), 1e-18);
  s.check("all lags vs direct NumPy correlation", error(d.correlation,reference::correlation), 1e-15);
  const auto absorption = ir.alpha_times_index(294,20);
  s.check("IR scale vs two-sided SI reference", error(absorption,reference::absorption), 1e-8, "cm^-1");
  s.check("temperature and volume scaling", ir.alpha_times_index(588,40)[4] - absorption[4]/4, 1e-12);
  s.check("dipole Parseval identity", area(d.density,d.spacing_cm) - d.correlation[0], 1e-16);
  s.require("static dipole has zero DC absorption", absorption[0] == 0);
  dipoles.push_back({1,2,3});
  const auto extra = dipole_spectrum(dipoles, {.001,31,12});
  s.require("incomplete segment reported and discarded", extra.signal.unused == 1 && extra.signal.density == d.density);
  s.require("reject nonphysical volume", rejects([&]{ir.alpha_times_index(300,0);}));
}

void velocities(Suite& s) {
  constexpr std::size_t n = 128, mode = 9;
  constexpr double dt = .0005, omega = 2 * std::numbers::pi * mode/(n*dt);
  std::vector<Positions> samples, translated;
  Positions dipoles;
  const Vec masses{2,5}, q{.5,-.5};
  for (std::size_t i = 0; i < n; ++i) {
    const double phase = omega * dt * double(i), x = std::cos(phase);
    samples.push_back({{x,0,0},{-2*x,0,0}});
    dipoles.push_back({1.5*std::sin(phase)/omega,0,0});
    translated.push_back({{x,0,0},{x,0,0}});
  }
  const Sampling raw{dt,n,n,Taper::rectangular,false};
  const auto v = velocity_spectrum(samples, masses, raw);
  const auto ir = charge_current_spectrum(samples, q, raw);
  const auto mu = dipole_spectrum(dipoles, raw);
  s.check("mass-weighted zero lag", v.correlation[0] - 11, 2e-13, "kJ/mol");
  s.check("normalized DOS integral", area(v.normalized_density(3),v.spacing_cm) - 3, 1e-13);
  s.check("current includes cross terms", ir.signal.correlation[0] - 1.125, 1e-13);
  s.check("direct vs differentiated dipole at the line",
          mu.current_density[2*mode]/ir.current_density[2*mode]-1, 2e-13);
  s.check("frequency axis", v.wavenumber[2*mode] - 9./(128*dt*2.99792458e-2), 1e-10, "cm^-1");
  s.check("neutral common translation IR silent", charge_current_spectrum(translated,q,raw).signal.correlation[0], 1e-15);
  s.check("common translation projected from velocity spectrum",
          velocity_spectrum(translated,masses,raw,true).correlation[0], 1e-27);
  s.check("COM subtraction preserves internal motion", velocity_spectrum(samples,masses,raw,true).correlation[0] -
          45./7, 1e-12);
  // Last lag has exactly one product, independent of the first frame's periodic image.
  const double last = 22 * std::cos(2*std::numbers::pi*mode/n)/n;
  s.check("linear last lag with no circular wrap", v.correlation.back() - last, 1e-13);
}

void sampling(Suite& s) {
  // At 6000 cm^-1 sampling, 4000 folds to 2000 cm^-1.
  constexpr double dt = 1 / (6000 * cm_per_ps);
  Positions data;
  for (int i = 0; i < 360; ++i)
    data.push_back({std::cos(2*std::numbers::pi*i*4000/6000),0,0});
  Sampling opts{dt};
  const auto a = current_spectrum(data,opts);
  const auto k = std::max_element(a.current_density.begin(),a.current_density.end()) - a.current_density.begin();
  s.check("known alias", a.signal.wavenumber[std::size_t(k)] - 2000, 1e-10, "cm^-1");
  opts.required_cm = 4000;
  s.require("requested band above Nyquist rejected", rejects([&] { current_spectrum(data,opts); }));
  for (std::size_t i = 0; i < data.size(); ++i)
    data[i].x = std::cos(2*std::numbers::pi*double(i)*30.25/360);
  const auto hann = current_spectrum(data,{dt});
  const auto rect = current_spectrum(data,{dt,0,0,Taper::rectangular});
  s.require("Hann suppresses remote leakage", hann.current_density[100] < 1e-4*rect.current_density[100]);
  s.require("oversized segment rejected", rejects([&] {current_spectrum(data,{dt,361});}));
  s.require("invalid hop rejected", rejects([&] {current_spectrum(data,{dt,16,17});}));
  s.require("invalid cadence rejected", rejects([&] {current_spectrum(data,{0});}));
  data.back().y = std::numeric_limits<double>::infinity();
  s.require("bad samples rejected", rejects([&] {current_spectrum(data,{dt});}));
  const auto silent = current_spectrum(Positions(31,Vec3{.1,.2,-.8}),{dt});
  s.require("zero power cannot be normalized", rejects([&] {silent.signal.normalized_density();}));
}

void recording(Suite& s) {
  FixedChargeTrajectory trace({-.6,.6});
  dynamics::State frame{{{1,0,0},{1.1,0,0}},Positions(2),{1.,2.}};
  trace.append(frame);
  frame.time = .01;
  for (auto& p : frame.x) p += Vec3{2,4,-9};
  trace.append(frame);
  s.check("origin-invariant unwrapped dipole", norm(trace.dipoles()[1]-trace.dipoles()[0]), 1e-15);
  frame.time = .021;
  s.require("nonuniform trajectory rejected", rejects([&] {trace.append(frame);}));
  frame.time = .02;
  frame.masses[0] = 3.;
  s.require("mass change rejected", rejects([&] {trace.append(frame);}));
  s.require("charged trajectory rejected", rejects([] {FixedChargeTrajectory t({1.,-.5});}));
  s.require("mismatched site count rejected", rejects([] {velocity_spectrum(std::vector<Positions>(5,Positions(2)),Vec{1},{.01});}));
}

std::size_t peak(const Vec& wave, const Vec& power, double centre) {
  const auto a = std::lower_bound(wave.begin(),wave.end(),centre-20) - wave.begin();
  const auto b = std::upper_bound(wave.begin(),wave.end(),centre+20) - wave.begin();
  return static_cast<std::size_t>(std::max_element(power.begin()+a,power.begin()+b) - power.begin());
}

void water(Suite& s) {
  const auto run = water_example::simulate();
  const auto& trace = run.record;
  const Sampling opts{trace.dt_ps(),0,0,Taper::hann,true,4500};
  s.check("water masses vs OpenMM", error(trace.masses(),reference::mass), 1e-12, "Da");
  s.check("water maximum fractional energy variation", run.maximum_relative_energy_error, .0015);
  const auto v = velocity_spectrum(trace.velocities(),trace.masses(),opts);
  const auto ir = charge_current_spectrum(trace.velocities(),trace.charges(),opts);
  const auto mu = dipole_spectrum(trace.dipoles(),opts);
  s.check("recorded cadence", trace.dt_ps() - .0005, 1e-15, "ps");
  const double strongest = *std::max_element(ir.current_density.begin(),ir.current_density.end());
  for (double mode : reference::modes) {
    const auto i = peak(v.wavenumber,v.density,mode);
    const auto j = peak(v.wavenumber,ir.current_density,mode);
    const auto k = peak(v.wavenumber,mu.current_density,mode);
    s.check("MD velocity peak vs OpenMM Hessian", v.wavenumber[i]-mode, 2, "cm^-1");
    s.check("MD IR peak vs OpenMM Hessian", v.wavenumber[j]-mode, 2, "cm^-1");
    s.require("both dipole and current resolve this IR band", j == k && ir.current_density[j] > .1*strongest);
    s.check("dipole and current peak strength ratio", mu.current_density[k]/ir.current_density[j]-1, .003);
  }
}
}  // namespace

int main() {
  Suite s;
  oracle(s);
  velocities(s);
  sampling(s);
  recording(s);
  water(s);
  return s.done();
}
