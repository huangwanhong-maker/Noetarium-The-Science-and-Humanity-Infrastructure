// Checks of the pore network and of the ink-bottle pores (porous.hpp).
//
// - The lattice: a uniform lattice of conductance g gives G = g (relative 1e−12, at n = 10, solved densely, and at
//   n = 16, by conjugate gradients); dual() is a bijection of the bonds.
// - Duality, per configuration: G(g) G(g*) = 1 for the dual conductances g*_{e*} = 1/g_e, on 20 lognormal
//   configurations (ln g with standard deviation 2) at n = 10 (relative 1e−9: the dense solution's rounding at a
//   conductance contrast near 1e5); and G(ω) G(ω*) = σ₁σ₂ for two phases σ₁ = 1, σ₂ = 0.01 (the Keller–Dykhne
//   relation, same limit).
// - Rayleigh's monotonicity: every configuration lies between its rows in parallel and its columns in series.
// - Percolation: at every configuration of 400 at n = 16, exactly one of the open S–T path and the closed dual path
//   exists, so the crossing probability at p = 1/2 is exactly 1/2.
// - Matheron's geometric mean: for lognormal throats the mean of ln G over 200 networks at n = 16 is ln g₀, g₀ the
//   median throat's conductance (within four standard errors; exact in expectation by duality).
// - Darcy: a uniform network of Hagen–Poiseuille throats conducts as one throat (relative 1e−12).
// - Ink-bottle pores (2000 pores, throats lognormal about 1 μm, bodies 1.5 to 3 times wider): the drying branch holds
//   at least the wetting branch's water at every head; return-point memory and wiping out hold exactly; a steady loop
//   dissipates ρ g Σ (α − β) V over the pores inside it, against ρ g ∮ ψ dV summed along the path in steps of 1e−4 m
//   (relative, within the bound the step sets); the first loop from a drained state is not closed, by exactly the
//   pores with β < ψ_lo < α ≤ ψ_hi (relative 1e−12), and the second loop is closed exactly.
// - Printed: crossing probabilities near p = 1/2 at three sizes, the dilute network against the effective-medium
//   approximation, the two-phase mean of ln G, and the loop's heat against kT ln 2 and the neck's barrier against kT.

#include <physical_computing/fluids/porous.hpp>

#include <physis/units/constants.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using physical_computing::fluids::InkBottlePores;
using physical_computing::fluids::PoreNetwork;
using physical_computing::fluids::SelfDualLattice;

namespace {

std::vector<char> random_open(const SelfDualLattice& L, double p, calx::random::Stream& rng) {
  std::vector<char> open(L.bonds());
  for (auto& o : open) o = rng.uniform() < p ? 1 : 0;
  return open;
}

double mean(const std::vector<double>& x) {
  double s = 0;
  for (double v : x) s += v;
  return s / static_cast<double>(x.size());
}
double standard_error(const std::vector<double>& x) {
  const double m = mean(x);
  double s = 0;
  for (double v : x) s += (v - m) * (v - m);
  return std::sqrt(s / static_cast<double>(x.size() - 1) / static_cast<double>(x.size()));
}

}  // namespace

int main() {
  calx::verification::Suite s;
  calx::random::Stream rng(2026, 0x22u, 0, 0);

  {  // The lattice.
    for (std::size_t n : {10, 16}) {
      const SelfDualLattice L(n);
      const double g = 2.5;
      s.check(n == 10 ? "lattice: a uniform lattice conducts as one bond, n = 10 (relative)" : "lattice: a uniform lattice conducts as one bond, n = 16 (relative)",
              L.conductance(std::vector<double>(L.bonds(), g)) / g - 1, 1e-12);
    }
    const SelfDualLattice L(10);
    std::vector<char> hit(L.bonds(), 0);
    for (std::size_t e = 0; e < L.bonds(); e++) hit[L.dual(e)] = 1;
    s.require("lattice: dual() is a bijection of the bonds", std::all_of(hit.begin(), hit.end(), [](char c) { return c != 0; }));
  }

  {  // Duality and Rayleigh, per configuration.
    const SelfDualLattice L(10);
    double worst = 0, worst_two = 0;
    bool bounded = true;
    for (int k = 0; k < 20; k++) {
      std::vector<double> g(L.bonds());
      for (auto& x : g) x = std::exp(2 * rng.normal());
      worst = std::max(worst, std::fabs(L.conductance(g) * L.conductance(L.dual_conductances(g)) - 1));
      const auto [lo, hi] = L.rayleigh_bounds(g);
      const double G = L.conductance(g);
      bounded = bounded && lo <= G * (1 + 1e-12) && G <= hi * (1 + 1e-12);
      const double h = 0.01;
      std::vector<double> two(L.bonds());
      for (auto& x : two) x = rng.uniform() < 0.5 ? 1.0 : h;
      worst_two = std::max(worst_two, std::fabs(L.conductance(two) * L.conductance(L.dual_conductances(two, h)) / h - 1));
    }
    s.check("duality: G(g) G(g*) = 1 on 20 lognormal configurations, n = 10 (relative)", worst, 1e-9);
    s.check("duality: G(ω) G(ω*) = σ₁σ₂ for two phases 1 and 0.01 (Keller–Dykhne; relative)", worst_two, 1e-9);
    s.require("Rayleigh: each configuration lies between its rows in parallel and its columns in series", bounded);
  }

  {  // Percolation at p = 1/2.
    const SelfDualLattice L(16);
    bool exactly_one = true;
    int crossed = 0;
    for (int k = 0; k < 400; k++) {
      const auto open = random_open(L, 0.5, rng);
      const bool a = L.crosses(open), b = L.crosses(L.dual_open(open));
      exactly_one = exactly_one && (a != b);
      crossed += a ? 1 : 0;
    }
    s.require("percolation: in each of 400 configurations exactly one of the open path and the closed dual path exists", exactly_one);
    std::printf("  crossing frequency at p = 1/2, n = 16: %.4f of 400 (exactly 1/2 in probability)\n", crossed / 400.0);
    for (double p : {0.45, 0.5, 0.55}) {
      std::printf("  p = %.2f: crossing frequency", p);
      for (std::size_t n : {8, 16, 32}) {
        const SelfDualLattice Ln(n);
        int c = 0;
        for (int k = 0; k < 400; k++) c += Ln.crosses(random_open(Ln, p, rng)) ? 1 : 0;
        std::printf("  n = %2zu: %.3f", n, c / 400.0);
      }
      std::printf("\n");
    }
  }

  {  // The dilute network against the effective medium; two phases at p = 1/2.
    const SelfDualLattice L(24);
    for (double p : {0.6, 0.7, 0.8, 0.9}) {
      std::vector<double> G;
      for (int k = 0; k < 40; k++) G.push_back(L.conductance(std::vector<double>(L.bonds(), 1.0), random_open(L, p, rng)));
      std::printf("  dilute lattice, n = 24, p = %.1f: G/g = %.4f +- %.4f over 40; effective medium %.4f\n", p, mean(G), standard_error(G),
                  physical_computing::fluids::effective_medium_conductance(p, 1, 0));
    }
    const SelfDualLattice L16(16);
    std::vector<double> lnG;
    for (int k = 0; k < 100; k++) {
      std::vector<double> two(L16.bonds());
      for (auto& x : two) x = rng.uniform() < 0.5 ? 1.0 : 0.01;
      lnG.push_back(std::log(L16.conductance(two)));
    }
    std::printf("  two phases 1 and 0.01 at p = 1/2, n = 16: mean ln G = %.4f +- %.4f over 100; ln sqrt(0.01) = %.4f; arithmetic mean %.3f\n",
                mean(lnG), standard_error(lnG), std::log(0.1), std::log(0.505));
  }

  {  // Darcy and Matheron.
    PoreNetwork::Parameters p;
    p.radius_spread = 0;
    const PoreNetwork uniform(p);
    s.check("Darcy: a uniform network of throats conducts as one throat (relative)", uniform.conductance() / uniform.geometric_conductance() - 1, 1e-12);
    std::printf("  one throat of 10 um by 100 um in water: %.4e m^3 s^-1 Pa^-1\n", uniform.geometric_conductance());
    std::vector<double> lnG;
    double g0 = 0;
    for (std::uint64_t seed = 1; seed <= 200; seed++) {
      PoreNetwork::Parameters q;
      q.radius_spread = 0.5, q.seed = seed;
      const PoreNetwork net(q);
      g0 = net.geometric_conductance();
      lnG.push_back(std::log(net.conductance() / g0));
    }
    char detail[160];
    std::snprintf(detail, sizeof detail, "mean ln(G/g0) = %.5f, standard error %.5f (ln g with standard deviation 2)", mean(lnG), standard_error(lnG));
    s.require("Matheron: the mean of ln G over 200 lognormal networks is ln g0 (within four standard errors)", std::fabs(mean(lnG)) < 4 * standard_error(lnG), detail);
  }

  {  // Ink-bottle pores.
    InkBottlePores pores;
    auto& R = pores.relays();
    const auto heads = [&] {
      double lo = 0, hi = -1e9;
      for (const auto& r : R.relays()) lo = std::min(lo, r.down), hi = std::max(hi, r.up);
      return std::pair<double, double>{lo, hi};
    }();
    std::printf("  2000 pores: the last fills at a head of %.2f m, the last drains at %.2f m\n", heads.second, heads.first);

    bool above = true;
    for (double psi = -40; psi <= -1; psi += 0.5) {
      pores.drain(), pores.apply(-1e3), pores.apply(psi);
      const double wet = pores.water();
      R.set_all(true), pores.apply(psi);
      above = above && R.output() >= wet;
    }
    s.require("hysteresis: the drying branch holds at least the wetting branch's water at every head from -40 m to -1 m", above);

    // Return-point memory and wiping out.
    auto history = [&](std::initializer_list<double> h) {
      pores.drain(), pores.apply(-1e3);
      for (double x : h) pores.apply(x);
      return R.state();
    };
    const auto X = history({-3, -15, -6, -11});
    pores.apply(-8), pores.apply(-10), pores.apply(-8.5), pores.apply(-11);
    s.require("return-point memory: a sub-loop inside (-11, -6) m returning to -11 m restores every pore", R.state() == X);
    pores.apply(-4);
    const auto wiped = R.state();
    s.require("wiping out: rising to -4 m erases the extrema -6 and -11 (the same pores as the history -3, -15, -4)", wiped == history({-3, -15, -4}));

    // The steady loop's heat.
    const double lo = -12, hi = -5, step = 1e-4;
    pores.drain(), pores.apply(-1e3), pores.apply(lo);
    const double v0 = pores.water();
    pores.apply(hi), pores.apply(lo);
    double first_gain = 0, switched = 0;
    for (const auto& r : R.relays()) {
      if (r.down < lo && r.up > lo && r.up <= hi) first_gain += r.weight;
      if (r.down >= lo && r.up <= hi) switched += r.weight;
    }
    s.check("loop: the first loop from a drained state gains exactly the pores with beta < lo < alpha <= hi (relative)", (pores.water() - v0) / first_gain - 1, 1e-12);
    const auto before = R.state();
    double work = 0, psi = lo, v = pores.water();
    const int steps = static_cast<int>(std::lround((hi - lo) / step));
    for (int dir : {1, -1})
      for (int k = 0; k < steps; k++) {
        const double next = psi + dir * step;
        pores.apply(next);
        const double w = pores.water();
        work += 0.5 * (psi + next) * (w - v);
        psi = next, v = w;
      }
    s.require("loop: the second loop is closed exactly", R.state() == before);
    const double closed = R.loop_work(lo, hi);
    s.check("loop: the path integral of psi dV equals the sum of (alpha - beta) V over the pores inside (relative, within the step's bound)",
            work / closed - 1, step / 2 * 2 * switched / closed);
    const double kT = physis::units::si::boltzmann * 293.15, heat = pores.loop_dissipation(lo, hi);
    std::size_t inside = 0;
    for (const auto& r : R.relays()) inside += (r.down >= lo && r.up <= hi) ? 1 : 0;
    std::printf("  the loop -12 m <-> -5 m: %zu pores switch, %.3e J of Haines heat a cycle, %.2e kT ln 2 per pore switched (T = 293.15 K)\n", inside, heat,
                heat / static_cast<double>(inside) / (kT * std::log(2.0)));
    std::printf("  the neck barrier gamma pi (r_b^2 - r_t^2) of a 2 um body behind a 1 um throat: %.2e kT\n", InkBottlePores::neck_barrier(2e-6, 1e-6, 0.072) / kT);
  }

  return s.done();
}
