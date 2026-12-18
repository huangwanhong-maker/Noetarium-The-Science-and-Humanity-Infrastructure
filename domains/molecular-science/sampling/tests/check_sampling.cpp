#include <molecular_science/sampling/free_energy.hpp>
#include <molecular_science/sampling/bias.hpp>
#include <molecular_science/sampling/path_integral.hpp>
#include <calx/verification/check.hpp>
#include <random>
#include <array>
using namespace molecular_science::sampling;
int main() {
  calx::verification::Suite s;
  s.check("nonuniform TI", thermodynamic_integration(Values{0, .1, .55, 1}, Values{1, 1.2, 2.1, 3}) - 2, 1e-13);
  s.check("log-sum-exp at high work", exponential_average(Values{1000, 1000}) - 1000, 1e-12);
  auto b = bar(Values{4, 4, 4}, Values{-4});
  s.check("unequal counts constant shift", b.delta - 4, 1e-13);
  s.check("same state overlap", b.overlap - 1, 1e-13);
  // Samples from displaced harmonic wells, with integrals known over the whole line.
  std::mt19937_64 rng(221);
  std::normal_distribution<double> N;
  const std::array<std::size_t, 3> counts{5000, 7000, 8000};
  const Values centre{-1., .2, .7}, k{1, 1.5, 2.5}, offset{0, 3, 1.2};
  std::vector<Values> u(3);
  Values target, obs, fw, rv;
  for (int i = 0; i < 3; ++i)
    for (std::size_t n = 0; n < counts[i]; ++n) {
      double x = centre[i] + N(rng) / std::sqrt(k[i]);
      for (int j = 0; j < 3; ++j)
        u[j].push_back(offset[j] + .5 * k[j] * (x - centre[j]) * (x - centre[j]));
      if (i == 0) fw.push_back(u[1].back() - u[0].back());
      if (i == 1) rv.push_back(u[0].back() - u[1].back());
      target.push_back(.5 * x * x);
      obs.push_back(x * x);
    }
  auto estimate = bar(fw, rv);
  s.check("BAR harmonic normalizer", estimate.delta - 3 - .5 * std::log(1.5), .045);
  s.check("BAR reverse symmetry", estimate.delta + bar(rv, fw).delta, 1e-11);
  auto m = mbar(u, counts);
  for (int i = 0; i < 3; ++i) {
    s.check("MBAR harmonic normalizer", m.free_energy[i] - offset[i] - .5 * std::log(k[i]), .04);
    s.check("overlap sums to unity", std::accumulate(m.overlap[i].begin(), m.overlap[i].end(), 0.) - 1, 1e-8);
  }
  s.require("resolved overlap", m.gap > 0.1 && m.gap < 1);
  auto unbiased = m.reweight(target);
  s.check("unsampled target free energy", unbiased.free_energy, .035);
  s.check("unbiased second moment", unbiased.mean(obs) - 1, .04);
  s.require("weight effective count", unbiased.effective_count > 3000 && unbiased.effective_count < 20000);
  const auto refuse = [](auto fn) {
    try {
      fn();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  s.require("disconnected states refused", refuse([] { mbar({{0, 5000}, {5000, 0}}, std::array<std::size_t, 2>{1, 1}); }));
  s.require("unresolved work overlap refused", refuse([] { bar(Values{5000}, Values{5000}); }));
  s.require("incomplete sample counts refused", refuse([] { mbar({{0, 0}}, std::array<std::size_t, 1>{1}); }));
  s.require("iteration limit enforced", refuse([&] { mbar(u, counts, 1e-12, 1); }));
  using namespace molecular_science::geometry;
  Positions x{{}, {.3, 0, 0}};
  auto cv = distance(x, 0, 1);
  auto e = biased({0, Positions(2)}, x, cv, harmonic(cv.value, .2, 50));
  s.check("umbrella force", e.forces[1].x + 5, 1e-13);
  s.check("virial from umbrella", e.virial + 1.5, 1e-13);
  WellTempered hills(.03, 1, 300, 4);
  s.check("first hill height", hills.deposit(.25) - 1, 1e-13);
  s.check("tempered second deposit", hills.deposit(.25) - std::exp(-1 / (900 * gas_constant)), 1e-13);
  double h = 1e-7;
  s.check("metadynamics derivative", hills(.22).derivative - (hills(.22 + h).energy - hills(.22 - h).energy) / (2 * h),
          1e-7);
  const double T = 300, rt = T * gas_constant, omega = 3 * rt / hbar, stiffness = omega * omega;
  auto well = [&](const Positions& x) { return Evaluation{stiffness * norm2(x[0]) / 2, {-stiffness * x[0]}}; };
  Ring classical({{}}, {1}, T, 1);
  s.check("one-bead kinetic limit", classical.measure(well).kinetic - 1.5 * rt, 1e-13);
  s.require("invalid segment refused", refuse([&] { classical.stage(0, 2, well, rng); }));
  Ring quantum({{}}, {1}, T, 16);
  double kinetic = 0, energy = 0;
  int accepted = 0;
  for (int j = 0; j < 35000; ++j) {
    accepted += quantum.stage(0, 16, well, rng);
    quantum.displace(0, .02, well, rng);
    if (j < 3000) continue;
    const auto point = quantum.measure(well);
    kinetic += point.kinetic;
    energy += point.potential;
  }
  // Exact continuous imaginary-time harmonic oscillator, 3 independent dimensions.
  const double exact = 3 * hbar * omega / (4 * std::tanh(.5 * hbar * omega / rt));
  s.check("harmonic quantum potential energy", energy / 32000 / exact - 1, .045);
  s.check("centroid-virial quantum kinetic energy", kinetic / 32000 / exact - 1, .025);
  s.require("staging both accepts and rejects", accepted > 2000 && accepted < 34000);
  s.check("BAR with a single high-energy clash", bar(Values{0, 0, 1e40}, Values{0, 0}).delta - std::log(1.5), 1e-11);
  auto shifted = mbar({{1e16, -1e16}}, std::array<std::size_t, 1>{2});
  auto combined = shifted.reweight(Values{1e16, -1e16});
  s.check("large shared sample offsets", combined.effective_count - 2, 1e-12);
  auto large = mbar({{0, 0}}, std::array<std::size_t, 1>{2}).reweight(Values{1e16, 1e16});
  s.check("normalized despite target offset", large.mean(Values{1, 1}) - 1, 1e-12);
  return s.done();
}
