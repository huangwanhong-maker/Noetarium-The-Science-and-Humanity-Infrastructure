// Checks of a cube of matter gathered from the linear spectrum: what it begins from, large waves against the published clumping, and the
// count of haloes against Sheth and Tormen's and Tinker's.

#include <cmath>
#include <memory>

#include <astronomy/cosmology/clumping.hpp>
#include <astronomy/cosmology/simulation.hpp>
#include <calx/verification/check.hpp>

namespace ac = astronomy::cosmology;

int main() {
  calx::verification::Suite s;
  const ac::Contents c = ac::planck_2018();
  const ac::Waves waves(std::make_shared<const ac::Medium>(std::make_shared<const ac::Recombination>(c)));
  const auto today = ac::linear_power(waves, {0.0}, 8).matter.front();
  ac::SimulationOptions o;
  o.side = 160; o.particles = 64; o.paired = true; o.steps = 30;
  int seen = 0;
  double last = 0;
  o.seen = [&](const physis::gravitation::Particles& p) { seen += p.a > last; last = p.a; };
  const auto u = ac::simulate(c, today, o);
  s.check("thirty steps in order, ending today", std::fabs(seen - 30.0) + std::fabs(last - 1), 1e-12);
  s.check("a particle weighs Ω_m ρ_c of a cell, 6.2 × 10¹¹ M_☉ (relative)", std::fabs(u.particle_mass / 6.2e11 - 1), 0.01);
  double w = 0;
  for (std::size_t i = 0; i < u.linear.k.size(); i++) w = std::max(w, std::fabs(u.linear.power[i] / today(u.linear.k[i]) - 1));
  s.check("it begins from the linear spectrum, every wave at its mean height (relative; shells have breadth)", w, 0.12);
  const auto clumped = ac::halofit(today, c, 0);
  double ours = 0, fit = 0, linear = 0;
  for (std::size_t i = 2; i < u.spectrum.k.size() && u.spectrum.k[i] < 0.35; i++) {
    const double k = u.spectrum.k[i], d = today.variance_per_log(k), n = static_cast<double>(u.spectrum.waves[i]);
    ours += n * u.spectrum.power[i] / u.linear.power[i]; fit += n * clumped(k, d) / d; linear += n;
  }
  s.check("between 0.1 and 0.35/Mpc it has clumped 1.7 times linear; halofit says 1.9, for cells of 1.25 Mpc pull too weakly (ratio)", std::fabs(ours / fit - 1), 0.2);
  s.check("which is far from linear (inverted)", linear / ours, 0.75);
  const auto h = u.haloes(32);
  double n = 0, st = 0, ti = 0, mass = 0;
  const double low = 5e13, high = 8e14, volume = std::pow(o.side, 3);
  for (const auto& x : h) { n += x.mass >= low && x.mass < high; mass += x.mass; }
  for (int i = 0; i < 40; i++) {
    const double m = low * std::pow(high / low, (i + 0.5) / 40), dl = std::log(high / low) / 40;
    st += volume * dl * ac::halo_density(today, ac::matter_density_parameter(c), m, ac::HaloCount::sheth_tormen);
    ti += volume * dl * ac::halo_density(today, ac::matter_density_parameter(c), m);
  }
  s.check("clusters and groups from 5 × 10¹³ to 8 × 10¹⁴ M_☉ as many as Sheth and Tormen's (of three deviations)", std::fabs(n - st) / (3 * std::sqrt(st)), 1);
  s.check("and as Tinker's", std::fabs(n - ti) / (3 * std::sqrt(ti)), 1);
  s.check("a third of all matter and less is in haloes one can resolve here", mass / (u.particle_mass * 64 * 64 * 64), 0.4);
  return s.done();
}
