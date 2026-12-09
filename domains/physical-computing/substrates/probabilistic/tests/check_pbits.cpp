// Checks of the network of p-bits (pbits.hpp).
//
// - The monograph's six-spin instance (ch. 36, suite EC6): its partition function, least and greatest energies and
//   ground state by enumeration, against the values the monograph states; the sampled law after its protocol (burn-in,
//   then sequential updates counted after each), its total variation from the exact law over independent replicates,
//   and whether the monograph's stated total variation lies within their spread.
// - Exact laws of one sweep (sweep_kernel, n ≤ 8): sequential, random-scan and colour-class sweeps leave the Boltzmann
//   law stationary; the simultaneous sweep's stationary law is Little's and Peretto's, not Boltzmann's; a sequential
//   sweep whose every update reads the sweep's start (skew 1) is the simultaneous sweep; an offset b gives the
//   Boltzmann law of h + b.
// - Samplers against those exact laws, by batch means (the largest standardised deviation over the states): the
//   colour-class sampler against Boltzmann, the simultaneous sampler against Little's law, the sampler with skew ½
//   against its sweep kernel's law, the sampler with offsets against the shifted Boltzmann law.
// - Invertible logic: each gate's penalty vanishes exactly on its truth table and is at least 1 elsewhere; the AND at
//   scale 4 is the monograph's (J_ab = −1, J_ac = J_bc = 2, h = (1, 1, −2)); the AND clamped at its output, sampled,
//   against its exact conditional law; the 2 × 2 multiplier's penalty vanishes on exactly the 16 products, clamped at 6
//   its zeros are (2, 3) and (3, 2), and the clamped sampler's frequency of a factor pair against the exact conditional
//   law.
// - Annealing: a 14-spin Gaussian glass annealed from a random start reaches the ground energy found by enumeration.
// - The colour classes are proper colourings.
// - The monograph's delay lemma (ch. 36): the stationary law's divergence from Boltzmann's as the probability q that an
//   update reads stale inputs falls, from the exact sweep kernels at q = 10⁻³, 10⁻², 10⁻¹; its log-log slope (the
//   lemma states linear scaling; a smooth perturbation of the kernel gives a quadratic one).
// - The monograph's bound on inconsistent mass (ch. 36): on the multiplier clamped at 6, the exact conditional mass off
//   the consistent set is below (2^|U| − |S|)/|S| · e^{−βΔ} at four values of β, and −β⁻¹ ln Z lies in its sandwich.
// - Reported, not checked: the effect of reusing random numbers (a finite correlation time); the updates an
//   independent sample takes; the energy per effective sample at the declared energy per update; the wall-plug account
//   of an update against the monograph's declared digital figure.

#include <physical_computing/probabilistic/pbits.hpp>

#include <tyche/bayes/mcmc.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing;
using namespace physical_computing::probabilistic;
using physis::statistical_mechanics::exact_law;
using physis::statistical_mechanics::index_of;
using physis::statistical_mechanics::spins_of;
using physis::statistical_mechanics::total_variation;

namespace {

// The largest |p̂ − p| / SE over states with p above a floor, the SE by batch means over B batches of a run.
double batch_deviation(PBitNetwork& net, const std::vector<double>& p, std::size_t burn, std::size_t updates_per_batch, std::size_t batches) {
  for (std::size_t k = 0; k < burn; k++) net.sweep();
  std::vector<std::vector<double>> f;
  for (std::size_t b = 0; b < batches; b++) f.push_back(net.sample_law(0, updates_per_batch));
  double worst = 0;
  for (std::size_t x = 0; x < p.size(); x++) {
    if (p[x] < 1e-3) continue;
    double mean = 0, var = 0;
    for (const auto& q : f) mean += q[x];
    mean /= batches;
    for (const auto& q : f) var += (q[x] - mean) * (q[x] - mean);
    var /= (batches - 1);
    const double se = std::sqrt(var / batches);
    worst = std::max(worst, std::fabs(mean - p[x]) / se);
  }
  return worst;
}

double kl(const std::vector<double>& q, const std::vector<double>& p) {
  double d = 0;
  for (std::size_t i = 0; i < p.size(); i++)
    if (q[i] > 0) d += q[i] * std::log(q[i] / p[i]);
  return d;
}

IsingModel glass(std::size_t n, std::uint64_t seed) {
  calx::random::Stream rng(seed, 2, 0, 0);
  IsingModel m(n);
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = i + 1; j < n; j++) m.couple(i, j, rng.normal() / std::sqrt(static_cast<double>(n)));
  return m;
}

bool proper(const IsingModel& m, const std::vector<std::vector<std::size_t>>& classes) {
  std::size_t covered = 0;
  for (const auto& c : classes) {
    covered += c.size();
    for (std::size_t a : c)
      for (std::size_t b : c)
        if (a != b && m.J(a, b) != 0) return false;
  }
  return covered == m.size();
}

// The values of a set of variables, as an integer (variable k is bit k).
int bits(const std::vector<int>& x, std::vector<std::size_t> v) {
  int out = 0;
  for (std::size_t k = 0; k < v.size(); k++) out |= x[v[k]] << k;
  return out;
}

}  // namespace

int main() {
  calx::verification::Suite suite;
  const double beta = 0.85;  // the monograph's EC6 inverse temperature
  const IsingModel six = monograph_six_spin();
  const auto law = exact_law(six, beta);

  // ---- the monograph's instance ------------------------------------------------------------------------------------
  {
    suite.check("six spins: Z against the monograph's 451.036350", std::exp(law.log_partition) - 451.036350, 5e-6);
    suite.check("six spins: least energy against the monograph's −5.5", law.min_energy + 5.5, 1e-12);
    suite.check("six spins: greatest energy against the monograph's 3.96", law.max_energy - 3.96, 1e-12);
    const auto g = physis::statistical_mechanics::ground_states(six);
    suite.require("six spins: one ground state, (+,−,+,−,+,−), state 21", g.states.size() == 1 && g.states[0] == 21);

    // The monograph's protocol: sequential updates, 4000 burned, 120000 counted after each update.
    std::vector<double> tvs, kls;
    for (std::uint64_t seed = 1; seed <= 40; seed++) {
      PBitOptions o;
      o.beta = beta, o.seed = seed;
      PBitNetwork net(six, o);
      for (int k = 0; k < 4000 / 6; k++) net.sweep();
      const auto q = net.sample_law(0, 120000);
      tvs.push_back(total_variation(q, law.probability));
      kls.push_back(kl(q, law.probability));
    }
    double mean = 0, sd = 0;
    for (double t : tvs) mean += t / tvs.size();
    for (double t : tvs) sd += (t - mean) * (t - mean) / (tvs.size() - 1);
    sd = std::sqrt(sd);
    const auto [lo, hi] = std::minmax_element(tvs.begin(), tvs.end());
    double klm = 0;
    for (double k : kls) klm += k / kls.size();
    std::printf("info  six spins, monograph protocol, 40 replicates: TV mean %.6f, sd %.6f, range [%.6f, %.6f]; KL mean %.6f\n", mean, sd, *lo, *hi, klm);
    suite.require("six spins: the monograph's TV 0.010709 lies within the replicates' range", 0.010709 >= *lo && 0.010709 <= *hi);
  }

  // ---- exact laws of one sweep -------------------------------------------------------------------------------------
  const auto little = little_law(six, beta);
  {
    for (auto [name, sch] : {std::pair{"sequential", Schedule::sequential}, std::pair{"random scan", Schedule::random_scan}, std::pair{"colours", Schedule::colours}}) {
      const auto pi = stationary_of_kernel(sweep_kernel(six, beta, sch));
      suite.check(std::string("exact sweep law, ") + name + ": Boltzmann's (TV)", total_variation(pi, law.probability), 1e-12);
    }
    const auto Psim = sweep_kernel(six, beta, Schedule::simultaneous);
    suite.check("exact sweep law, simultaneous: Little's and Peretto's (TV)", total_variation(stationary_of_kernel(Psim), little), 1e-12);
    const double wrong = total_variation(little, law.probability);
    std::printf("info  simultaneous updates: TV of their stationary law from Boltzmann's = %.6f at β = %.2f\n", wrong, beta);
    suite.require("exact sweep law, simultaneous: not Boltzmann's (TV above 0.01)", wrong > 0.01);
    const auto Pskew1 = sweep_kernel(six, beta, Schedule::sequential, 1.0);
    double diff = 0;
    for (std::size_t k = 0; k < Psim.a.size(); k++) diff = std::max(diff, std::fabs(Psim.a[k] - Pskew1.a[k]));
    suite.check("skew 1 is the simultaneous sweep (largest difference of kernels)", diff, 1e-15);

    std::vector<double> b = {0.3, -0.2, 0.0, 0.15, -0.1, 0.25};
    IsingModel shifted = six;
    for (std::size_t i = 0; i < 6; i++) shifted.h[i] += b[i];
    const auto pib = stationary_of_kernel(sweep_kernel(six, beta, Schedule::sequential, 0.0, b));
    suite.check("offsets: the Boltzmann law of h + b (TV)", total_variation(pib, exact_law(shifted, beta).probability), 1e-12);

    const auto piskew = stationary_of_kernel(sweep_kernel(six, beta, Schedule::sequential, 0.5));
    std::printf("info  skew ½: TV of the exact sweep law from Boltzmann's = %.6f\n", total_variation(piskew, law.probability));
    std::vector<double> qs = {1e-3, 1e-2, 1e-1}, kls;
    for (double q : qs) kls.push_back(kl(stationary_of_kernel(sweep_kernel(six, beta, Schedule::sequential, q)), law.probability));
    const double slope = (std::log(kls[2]) - std::log(kls[0])) / (std::log(qs[2]) - std::log(qs[0]));
    std::printf("info  stale inputs: KL from Boltzmann's %.3e, %.3e, %.3e at q = 1e-3, 1e-2, 1e-1; log-log slope %.3f\n", kls[0], kls[1], kls[2], slope);
    suite.check("stale inputs: KL quadratic in the stale probability, not linear (slope − 2)", slope - 2, 0.1);
  }

  // ---- samplers against exact laws ---------------------------------------------------------------------------------
  {
    auto run = [&](Schedule s, NonIdealities ni, const std::vector<double>& p, std::uint64_t seed) {
      PBitOptions o;
      o.beta = beta, o.schedule = s, o.nonideal = ni, o.seed = seed;
      PBitNetwork net(six, o);
      return batch_deviation(net, p, 500, 12000, 50);
    };
    suite.check("sampler, colours: Boltzmann (largest batch-means z)", run(Schedule::colours, {}, law.probability, 11), 4.5);
    suite.check("sampler, simultaneous: Little's law (largest batch-means z)", run(Schedule::simultaneous, {}, little, 12), 4.5);
    NonIdealities sk;
    sk.skew = 0.5;
    suite.check("sampler, skew ½: its sweep kernel's law (largest batch-means z)", run(Schedule::sequential, sk, stationary_of_kernel(sweep_kernel(six, beta, Schedule::sequential, 0.5)), 13), 4.5);
    NonIdealities off;
    off.offset = {0.3, -0.2, 0.0, 0.15, -0.1, 0.25};
    IsingModel shifted = six;
    for (std::size_t i = 0; i < 6; i++) shifted.h[i] += off.offset[i];
    suite.check("sampler, offsets: Boltzmann of h + b (largest batch-means z)", run(Schedule::sequential, off, exact_law(shifted, beta).probability, 14), 4.5);

    // Reported: reuse of random numbers.
    for (double rho : {0.0, 0.5, 0.9}) {
      NonIdealities r;
      r.reuse = rho;
      PBitOptions o;
      o.beta = beta, o.nonideal = r, o.seed = 15;
      PBitNetwork net(six, o);
      for (int k = 0; k < 1000; k++) net.sweep();
      const auto q = net.sample_law(0, 1200000);
      std::printf("info  reuse ρ = %.1f (τ_c = %.2f updates of the unit): TV of the sampled law from Boltzmann's = %.4f\n", rho,
                  rho > 0 ? -1 / std::log(rho) : 0.0, total_variation(q, law.probability));
    }
  }

  // ---- invertible logic --------------------------------------------------------------------------------------------
  {
    auto truth = [&](LogicCircuit& c, std::vector<std::size_t> inputs, std::size_t out, auto f, const char* name) {
      const std::size_t n = c.size();
      int zeros = 0;
      bool exact = true;
      double least_nonzero = 1e300;
      for (std::uint64_t k = 0; k < (std::uint64_t(1) << n); k++) {
        std::vector<int> x(n);
        for (std::size_t i = 0; i < n; i++) x[i] = (k >> i) & 1;
        const double P = c.penalty(x);
        if (std::fabs(P) < 1e-12) {
          zeros++;
          exact = exact && x[out] == f(bits(x, inputs));
        } else {
          least_nonzero = std::min(least_nonzero, P);
          exact = exact && P > 0;
        }
      }
      suite.require(std::string(name) + ": penalty zero exactly on the truth table, at least 1 elsewhere",
                    exact && zeros == (1 << inputs.size()) && least_nonzero >= 1 - 1e-12);
    };
    {
      LogicCircuit c;
      auto x = c.variable(), y = c.variable();
      auto z = c.gate_and(x, y);
      truth(c, {x, y}, z, [](int v) { return int(v == 3); }, "AND");
      const auto q = c.ising(4);
      suite.require("AND at scale 4: the monograph's J and h",
                    q.model.J(0, 1) == -1 && q.model.J(0, 2) == 2 && q.model.J(1, 2) == 2 && q.model.h[0] == 1 && q.model.h[1] == 1 && q.model.h[2] == -2);
      // Clamp the output at 0: the three inputs that give 0, sampled against the exact conditional law.
      PBitOptions o;
      o.beta = 1, o.seed = 21;
      PBitNetwork net(q.model, o);
      net.clamp(z, -1);
      const auto all = exact_law(q.model, 1.0).probability;
      std::vector<double> cond(all.size(), 0.0);
      double mass = 0;
      for (std::size_t s = 0; s < all.size(); s++)
        if (!((s >> z) & 1)) cond[s] = all[s], mass += all[s];
      for (double& v : cond) v /= mass;
      suite.check("AND clamped at 0: sampled against the exact conditional law (largest batch-means z)", batch_deviation(net, cond, 200, 6000, 50), 4.5);
    }
    {
      LogicCircuit c;
      auto x = c.variable(), y = c.variable();
      truth(c, {x, y}, c.gate_or(x, y), [](int v) { return int(v != 0); }, "OR");
    }
    {
      LogicCircuit c;
      auto x = c.variable();
      truth(c, {x}, c.gate_not(x), [](int v) { return 1 - v; }, "NOT");
    }
    {
      LogicCircuit c;
      auto x = c.variable(), y = c.variable();
      truth(c, {x, y}, c.gate_xor(x, y), [](int v) { return int(v == 1 || v == 2); }, "XOR");
    }
    {
      auto mul = multiplier_2x2();
      auto& c = mul.circuit;
      const std::size_t n = c.size();
      int zeros = 0;
      bool right = true;
      std::vector<std::pair<int, int>> factors6;
      for (std::uint64_t k = 0; k < (std::uint64_t(1) << n); k++) {
        std::vector<int> x(n);
        for (std::size_t i = 0; i < n; i++) x[i] = (k >> i) & 1;
        if (std::fabs(c.penalty(x)) > 1e-12) continue;
        zeros++;
        const int a = bits(x, {mul.a0, mul.a1}), b = bits(x, {mul.b0, mul.b1}), p = bits(x, {mul.p0, mul.p1, mul.p2, mul.p3});
        right = right && p == a * b;
        if (p == 6) factors6.push_back({a, b});
      }
      std::sort(factors6.begin(), factors6.end());
      suite.require("multiplier: penalty zero on exactly the 16 products", zeros == 16 && right);
      suite.require("multiplier clamped at 6: its zeros are (2, 3) and (3, 2)", factors6 == std::vector<std::pair<int, int>>{{2, 3}, {3, 2}});

      // Run backwards: clamp the product at 6 and sample at β = 2 (scale 1); the frequency of a factor pair.
      const double bm = 2;
      const auto q = c.ising(1);
      const auto all = exact_law(q.model, bm).probability;
      const int six_bits[4] = {0, 1, 1, 0};
      const std::size_t pv[4] = {mul.p0, mul.p1, mul.p2, mul.p3};
      double mass = 0, factor = 0;
      for (std::size_t s = 0; s < all.size(); s++) {
        bool ok = true;
        for (int k = 0; k < 4; k++) ok = ok && int((s >> pv[k]) & 1) == six_bits[k];
        if (!ok) continue;
        mass += all[s];
        const int a = int((s >> mul.a0) & 1) | int((s >> mul.a1) & 1) << 1, b = int((s >> mul.b0) & 1) | int((s >> mul.b1) & 1) << 1;
        if (a * b == 6) factor += all[s];
      }
      const double exact_factor = factor / mass;
      PBitOptions o;
      o.beta = bm, o.seed = 31;
      PBitNetwork net(q.model, o);
      for (int k = 0; k < 4; k++) net.clamp(pv[k], six_bits[k] ? 1 : -1);
      for (int k = 0; k < 500; k++) net.sweep();
      const int B = 50, per = 4000;
      std::vector<double> fr;
      for (int bch = 0; bch < B; bch++) {
        int hit = 0;
        for (int k = 0; k < per; k++) {
          net.sweep();
          const auto& s = net.spins();
          const int a = (s[mul.a0] > 0) | (s[mul.a1] > 0) << 1, b = (s[mul.b0] > 0) | (s[mul.b1] > 0) << 1;
          hit += a * b == 6;
        }
        fr.push_back(double(hit) / per);
      }
      double m = 0, v = 0;
      for (double f : fr) m += f / B;
      for (double f : fr) v += (f - m) * (f - m) / (B - 1);
      std::printf("info  multiplier clamped at 6, β = %.0f: a factor pair %.4f of sweeps (exact %.4f)\n", bm, m, exact_factor);
      suite.check("multiplier clamped at 6: frequency of a factor pair against the exact conditional law (z)", (m - exact_factor) / std::sqrt(v / B), 4.5);

      // Annealed with the product clamped: the final state's factors.
      int found = 0;
      for (std::uint64_t seed = 1; seed <= 20; seed++) {
        PBitOptions oa;
        oa.seed = 100 + seed;
        PBitNetwork a(q.model, oa);
        for (int k = 0; k < 4; k++) a.clamp(pv[k], six_bits[k] ? 1 : -1);
        const auto r = a.anneal(0.2, 8, 300);
        const int fa = (r.best[mul.a0] > 0) | (r.best[mul.a1] > 0) << 1, fb = (r.best[mul.b0] > 0) | (r.best[mul.b1] > 0) << 1;
        found += fa * fb == 6 && std::fabs(r.best_energy + q.offset) < 1e-9;
      }
      std::printf("info  multiplier clamped at 6, annealed β 0.2 → 8 over 300 sweeps: %d of 20 runs end on a factor pair at zero penalty\n", found);
      suite.require("multiplier clamped at 6: annealing finds the factors in most runs", found >= 15);

      // The monograph's bound on inconsistent mass, with Δ = 1 (each gadget's gap, scale 1) and |U| = 12 free variables.
      bool within = true, sandwich = true;
      for (double b : {0.5, 1.0, 2.0, 4.0}) {
        const auto lw = exact_law(q.model, b);
        double zc = 0, consistent = 0;
        for (std::size_t s = 0; s < lw.probability.size(); s++) {
          bool ok = true;
          for (int k = 0; k < 4; k++) ok = ok && int((s >> pv[k]) & 1) == six_bits[k];
          if (!ok) continue;
          zc += lw.probability[s];
          if (std::fabs(lw.energy[s] + q.offset) < 1e-9) consistent += lw.probability[s];
        }
        const double off = 1 - consistent / zc, bound = (std::pow(2.0, 12) - 2) / 2 * std::exp(-b);
        within = within && off <= bound;
        // −β⁻¹ ln Z over the free variables, measured from the consistent energy: Z = Σ e^{−β P}.
        double z = 0;
        for (std::size_t s = 0; s < lw.probability.size(); s++) {
          bool ok = true;
          for (int k = 0; k < 4; k++) ok = ok && int((s >> pv[k]) & 1) == six_bits[k];
          if (ok) z += std::exp(-b * (lw.energy[s] + q.offset));
        }
        const double f = -std::log(z) / b;
        sandwich = sandwich && f >= -12 * std::log(2.0) / b - 1e-12 && f <= -std::log(2.0) / b + 1e-12;
        std::printf("info  multiplier clamped at 6, β = %.1f: inconsistent mass %.4e, the monograph's bound %.4e\n", b, off, bound);
      }
      suite.require("multiplier clamped at 6: inconsistent mass within the monograph's bound at four β", within);
      suite.require("multiplier clamped at 6: −β⁻¹ ln Z within the monograph's tropical sandwich", sandwich);
    }
  }

  // ---- annealing ---------------------------------------------------------------------------------------------------
  {
    const IsingModel g = glass(14, 7);
    const auto gs = physis::statistical_mechanics::ground_states(g);
    int hits = 0;
    for (std::uint64_t seed = 1; seed <= 20; seed++) {
      PBitOptions o;
      o.seed = seed;
      PBitNetwork net(g, o);
      const auto r = net.anneal(0.1, 6, 2000);
      hits += std::fabs(r.best_energy - gs.energy) < 1e-9;
    }
    std::printf("info  14-spin glass, ground energy %.6f: annealing β 0.1 → 6 over 2000 sweeps reached it in %d of 20 runs\n", gs.energy, hits);
    suite.require("annealing a 14-spin glass reaches the enumerated ground energy in most runs", hits >= 15);
    PBitNetwork probe(g, {});
    suite.require("colour classes are proper colourings (six spins, glass)", proper(six, colour_classes(six)) && proper(g, probe.colours()));
  }

  // ---- reported: cost ----------------------------------------------------------------------------------------------
  {
    std::vector<std::vector<std::vector<double>>> chains(4);
    for (std::uint64_t c = 0; c < 4; c++) {
      PBitOptions o;
      o.beta = beta, o.seed = 50 + c;
      PBitNetwork net(six, o);
      for (int k = 0; k < 1000; k++) net.sweep();
      for (int k = 0; k < 60000; k++) {
        net.sweep();
        chains[c].push_back({net.energy()});
      }
    }
    const auto d = tyche::bayes::diagnose(chains);
    const double sweeps_per_sample = 4 * 60000.0 / d.ess[0];
    const double updates = sweeps_per_sample * 6;
    PBitOptions o;
    PBitNetwork net(six, o);
    std::printf("info  six spins at β = %.2f: %.2f sweeps (%.1f updates) per independent sample of the energy (R̂ %.4f)\n", beta, sweeps_per_sample, updates, d.rhat[0]);
    std::printf("info  energy per effective sample at the declared %.0f fJ per update: %.1f fJ\n", o.energy_per_update * 1e15, net.energy_per_effective_sample(updates) * 1e15);

    // The wall-plug account of one update against the monograph's declared digital figure.
    const double gpu = 18000e-15;  // J per flip, the monograph's EC6 declared GPU figure, source not checked
    computer::WallPlugAccount digital;
    digital.add({"GPU spin flip", computer::Boundary::core, gpu, computer::Basis::declared, "the monograph's EC6 figure, source not checked"});
    const auto core_only = net.update_account(0, 8, 0, "");
    const double sram_per_bit = 10e-12 / 64;  // J/bit: Horowitz 2014, an 8 KB SRAM read of 64 bits at 45 nm, written from memory, to be checked
    const auto with_weights = net.update_account(0, 8, sram_per_bit, "Horowitz 2014 (ISSCC), 64-bit read of an 8 KB SRAM at 45 nm, written from memory");
    const double r_core = computer::advantage(core_only, digital, 1, 1).ratio, r_w = computer::advantage(with_weights, digital, 1, 1).ratio;
    suite.check("account: the core-only advantage is the monograph's 1200 (its two declared figures)", r_core - 1200, 1e-9);
    std::printf("info  account of an update: core only, advantage %.0f×; with unit 0's weights read from SRAM, advantage %.2f×, core share %.4f, dominant %s, %zu boundaries not stated\n",
                r_core, r_w, with_weights.core_share(), std::string(computer::name(with_weights.dominant())).c_str(), with_weights.missing().size());
  }

  return suite.done();
}
