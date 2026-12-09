// Checks of the coherent Ising machine (coherent_ising.hpp): the single oscillator's pitchfork, the vacuum's threshold
// p_th = 1 − ξλ_max, the fixed points of chaotic amplitude control, ground states of small frustrated instances
// against enumeration with the success probability over keyed runs, beside single-flip descent, and the wall-plug
// account of a solution.
#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physical_computing/photonics/coherent_ising.hpp>

namespace ph = physical_computing::photonics;
using calx::linalg::Matrix;

static Matrix sherrington_kirkpatrick(std::size_t n, std::uint64_t seed) {
  calx::random::Stream z(seed, 77, 0, 0);
  Matrix J(n);
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = i + 1; j < n; j++) J(i, j) = J(j, i) = z.uniform() < 0.5 ? -1.0 : 1.0;
  return J;
}
// The Möbius ladder of n vertices (a ring with chords to the opposite vertex), antiferromagnetic: its ground states
// are its maximum cuts (McMahon et al. 2016 benchmarked such graphs).
static Matrix moebius_ladder(std::size_t n) {
  Matrix J(n);
  for (std::size_t i = 0; i < n; i++) {
    const std::size_t a = (i + 1) % n, b = (i + n / 2) % n;
    J(i, a) = J(a, i) = -1;
    J(i, b) = J(b, i) = -1;
  }
  return J;
}

struct Tally {
  double success = 0, mean_gap = 0;
  std::size_t round_trips = 0;
};
static Tally tally(const ph::CoherentIsingMachine& m, double ground, std::size_t runs) {
  Tally t;
  for (std::size_t r = 0; r < runs; r++) {
    const auto out = m.run(1000 + r);
    if (out.energy <= ground + 1e-9) t.success += 1.0 / runs;
    t.mean_gap += (out.energy - ground) / runs;
    t.round_trips = out.round_trips;
  }
  return t;
}
static double greedy_success(const Matrix& J, double ground, std::size_t runs, double* mean_sweeps) {
  calx::random::Stream z(9, 78, 0, 0);
  double ok = 0, sweeps = 0;
  for (std::size_t r = 0; r < runs; r++) {
    ph::Spins s(J.n);
    for (auto& v : s) v = z.uniform() < 0.5 ? -1 : 1;
    sweeps += static_cast<double>(ph::greedy_descent(J, {}, s)) / runs;
    if (ph::ising_energy(J, {}, s) <= ground + 1e-9) ok += 1.0 / runs;
  }
  *mean_sweeps = sweeps;
  return ok;
}

int main() {
  calx::verification::Suite s;

  // 1. One oscillator (ξ = 0): above p = 1 the vacuum splits into ±√(p − 1) (Theorem ch31_dopo_pitchfork, part 1).
  {
    ph::CimParameters p;
    p.xi = 0, p.p_start = p.p_end = 2.0, p.noise = 0, p.initial = 0.1, p.duration = 40;
    ph::CoherentIsingMachine m(Matrix(1), {}, p);
    s.check("one oscillator at p = 2 settles to sqrt(p - 1)", std::fabs(m.run(1).amplitudes[0]) - 1, 1e-12);
  }
  const Matrix sk = sherrington_kirkpatrick(12, 3), ladder = moebius_ladder(16);
  // 2. The vacuum's threshold p_th = 1 − ξ λ_max: the noiseless growth rate from near vacuum is p − p_th.
  {
    ph::CimParameters p;
    p.xi = 0.1;
    ph::CoherentIsingMachine m(sk, {}, p);
    const double up = m.vacuum_growth_rate(m.threshold() + 0.01, 1000, 1), down = m.vacuum_growth_rate(m.threshold() - 0.01, 1000, 1);
    std::printf("  SK N = 12: lambda_max = %.6f, p_th = %.6f; growth %.3e at p_th + 0.01, %.3e at p_th - 0.01\n", m.lambda_max(), m.threshold(), up, down);
    s.check("threshold: growth rate at p_th + 0.01", up - 0.01, 1e-7);
    s.check("threshold: growth rate at p_th - 0.01", down + 0.01, 1e-7);
  }
  // 3. Chaotic amplitude control: at every strict local minimum σ the point c = √a₀ σ with the e of
  //    cac_fixed_point() is a fixed point with every e_i > 0; at any other state some e_i is not positive.
  {
    ph::CimParameters p;
    p.cac = true, p.p_start = 0.9, p.cac_target = 1.0, p.xi = 0.1;
    ph::CoherentIsingMachine m(sk, {}, p);
    std::size_t minima = 0, wrong = 0;
    double drift = 0;
    const std::size_t n = sk.n;
    for (std::uint64_t k = 0; k < (std::uint64_t{1} << n); k++) {
      ph::Spins sig(n);
      for (std::size_t i = 0; i < n; i++) sig[i] = (k >> i) & 1 ? 1 : -1;
      const auto e = m.cac_fixed_point(sig);
      bool positive = true;
      for (double v : e) positive = positive && v > 0;
      const bool minimum = ph::strict_local_minimum(sk, {}, sig);
      if (positive != minimum) wrong++;
      if (minimum) {
        minima++;
        std::vector<double> c(n);
        for (std::size_t i = 0; i < n; i++) c[i] = std::sqrt(p.cac_target) * sig[i];
        drift = std::max(drift, m.cac_drift_norm(c, e));
      }
    }
    std::printf("  CAC: %zu strict local minima of 4096 states, largest drift at their fixed points %.2e\n", minima, drift);
    s.require("CAC: every e_i > 0 exactly at the strict local minima", wrong == 0 && minima > 0);
    s.check("CAC: the constructed points are fixed points", drift, 1e-13);
  }
  // 4–5. Ground states: the machine without and with CAC, keyed runs, against enumeration and single-flip descent.
  for (int which = 0; which < 2; which++) {
    const Matrix& J = which == 0 ? sk : ladder;
    const char* name = which == 0 ? "SK N = 12" : "Moebius ladder N = 16";
    const auto g = ph::brute_force(J);
    ph::CimParameters plain;
    plain.xi = which == 0 ? 0.1 : 0.2, plain.p_start = 0, plain.p_end = 1.5;
    ph::CimParameters cac = plain;
    cac.cac = true, cac.p_start = 0.9, cac.cac_target = 1.0;
    ph::CoherentIsingMachine a(J, {}, plain), b(J, {}, cac);
    const std::size_t runs = 100;
    const auto ta = tally(a, g.energy, runs), tb = tally(b, g.energy, runs);
    double sweeps = 0;
    const double gs = greedy_success(J, g.energy, runs, &sweeps);
    std::printf("  %s: ground energy %.0f (%zu ground states, %zu strict local minima); success over %zu runs: CIM %.2f (mean gap %.2f), CIM+CAC %.2f (mean gap %.2f), single-flip descent %.2f (%.1f sweeps)\n",
                name, g.energy, g.states.size(), g.local_minima, runs, ta.success, ta.mean_gap, tb.success, tb.mean_gap, gs, sweeps);
    char label[128];
    std::snprintf(label, sizeof label, "%s: the machine reaches a ground state in some run, and never below it", name);
    s.require(label, ta.success > 0 && ta.mean_gap >= 0 && tb.mean_gap >= 0);
    if (which == 0) {
      // The wall-plug account of reaching a ground state with probability 0.99, beside descent on a CPU at a declared
      // 1 pJ per multiply–accumulate (N² per sweep).
      const double runs99 = ph::runs_to_success(ta.success), gruns = ph::runs_to_success(gs);
      const auto acct = a.wall_plug(runs99 * static_cast<double>(ta.round_trips));
      physical_computing::computer::WallPlugAccount digital;
      digital.add({"single-flip descent, N^2 MACs per sweep", physical_computing::computer::Boundary::core, gruns * sweeps * 144 * 1e-12, physical_computing::computer::Basis::declared, "declared 1 pJ per MAC"});
      const auto adv = physical_computing::computer::advantage(acct, digital, 0, 1);
      std::printf("  energy to a ground state at 0.99: CIM %.3e J (%.0f runs of %zu round trips of %.2e s; core share %.3f, dominant %s), descent %.3e J (%.0f restarts): ratio %.2e\n",
                  acct.total(), runs99, ta.round_trips, a.round_trip_time(), acct.core_share(), std::string(physical_computing::computer::name(acct.dominant())).c_str(), digital.total(), gruns, adv.ratio);
      s.check("wall plug: the account equals its declared terms", acct.total() / (runs99 * ta.round_trips * (a.round_trip_time() * (1.0 / 0.25 + 10 + 5) + 144 * 150e-12)) - 1, 1e-12);
    }
  }
  // 6. A seed fixes a run; another seed may differ.
  {
    ph::CimParameters p;
    ph::CoherentIsingMachine m(sk, {}, p);
    const auto x = m.run(5), y = m.run(5);
    s.require("runs: the same seed gives the same amplitudes", x.amplitudes == y.amplitudes);
    s.require("materials: lithium, niobium, silicon metal, gallium and arsenic are critical", m.describe().materials.critical().size() == 5);
  }
  return s.done();
}
