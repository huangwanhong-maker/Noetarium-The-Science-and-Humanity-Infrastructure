// The probabilistic family's experiments (substrates/probabilistic/; ADR 0223), after the photonics adapter.
//
//   probabilistic.pbits                 a network of p-bits annealing a Gaussian spin glass to its ground state, each
//                                       anneal a run whose probability of success is measured; beside it the
//                                       monograph's six-spin instance sampled after its protocol, the delay lemma from
//                                       the exact sweep kernels and EC6's energy advantage with the weights read.
//   probabilistic.thermodynamic-solver  a linear system Ax = b solved by the stationary law of coupled noisy units,
//                                       the error of the time average against its exact covariance, the heat of the
//                                       solve, and the driven ring of EC17 Part D as a clock; one solve.
//   probabilistic.boltzmann-learning    a Boltzmann machine trained on p-bits by the difference of clamped and free
//                                       correlations, a random Ising law or three-bit parity; one training run.
//
// The adapter computes nothing of its own: the runs are the domain's, the exact laws and current statistics physis's,
// the effective sample sizes tyche's. It draws the instances (a glass, a positive-definite matrix, a target model) as
// the family's checks do.
#pragma once

#include "experiment.hpp"

#include <physical_computing/probabilistic/boltzmann_learning.hpp>
#include <physical_computing/probabilistic/pbits.hpp>
#include <physical_computing/probabilistic/thermodynamic_algebra.hpp>

#include <calx/random/stream.hpp>
#include <physis/statistical_mechanics/ising.hpp>
#include <physis/units/constants.hpp>
#include <tyche/bayes/mcmc.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace probabilistic_detail {

inline std::string fixed(double x, int digits = 4) {
  const double s = std::pow(10.0, digits);
  return Json::number_text(std::round(x * s) / s);
}

// x to `digits` significant figures, for the words of a summary or a claim.
inline std::string sig(double x, int digits = 4) {
  char b[32];
  std::snprintf(b, sizeof b, "%.*g", digits, x);
  return b;
}

// The check's Gaussian glass: J_ij ~ N(0, 1/n), no fields.
inline physis::statistical_mechanics::IsingModel glass(std::size_t n, std::uint64_t seed) {
  calx::random::Stream rng(seed, 2, 0, 0);
  physis::statistical_mechanics::IsingModel m(n);
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = i + 1; j < n; j++) m.couple(i, j, rng.normal() / std::sqrt(static_cast<double>(n)));
  return m;
}

// The check's symmetric positive-definite matrix with eigenvalues spread geometrically over [1, cond].
inline calx::linalg::Matrix spd(std::size_t d, double cond, std::uint64_t seed) {
  calx::random::Stream rng(seed, 3, 0, 0);
  calx::linalg::Matrix G(d);
  for (double& v : G.a) v = rng.normal();
  for (std::size_t j = 0; j < d; j++) {
    for (std::size_t k = 0; k < j; k++) {
      double dot = 0;
      for (std::size_t i = 0; i < d; i++) dot += G(i, j) * G(i, k);
      for (std::size_t i = 0; i < d; i++) G(i, j) -= dot * G(i, k);
    }
    double norm = 0;
    for (std::size_t i = 0; i < d; i++) norm += G(i, j) * G(i, j);
    for (std::size_t i = 0; i < d; i++) G(i, j) /= std::sqrt(norm);
  }
  calx::linalg::Matrix A(d);
  for (std::size_t k = 0; k < d; k++) {
    const double lam = std::pow(cond, d > 1 ? double(k) / double(d - 1) : 0.0);
    for (std::size_t i = 0; i < d; i++)
      for (std::size_t j = 0; j < d; j++) A(i, j) += lam * G(i, k) * G(j, k);
  }
  for (std::size_t i = 0; i < d; i++)
    for (std::size_t j = i + 1; j < d; j++) A(i, j) = A(j, i) = 0.5 * (A(i, j) + A(j, i));
  return A;
}

// The check's random model and data law for learning.
inline physis::statistical_mechanics::IsingModel random_model(std::size_t n, double scale, std::uint64_t seed) {
  calx::random::Stream rng(seed, 4, 0, 0);
  physis::statistical_mechanics::IsingModel m(n);
  for (std::size_t i = 0; i < n; i++) {
    m.h[i] = scale * rng.uniform(-1, 1);
    for (std::size_t j = i + 1; j < n; j++) m.couple(i, j, scale * rng.uniform(-1, 1));
  }
  return m;
}

inline double kl(const std::vector<double>& q, const std::vector<double>& p) {
  double d = 0;
  for (std::size_t i = 0; i < p.size(); i++)
    if (q[i] > 0) d += q[i] * std::log(q[i] / p[i]);
  return d;
}

}  // namespace probabilistic_detail

inline void add_probabilistic(Catalogue& c) {
  namespace pr = ::physical_computing::probabilistic;
  namespace sm = physis::statistical_mechanics;
  using probabilistic_detail::fixed;
  using probabilistic_detail::sig;

  // ---- p-bits ----------------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "probabilistic.pbits";
    e.family = "probabilistic", e.substrate = "network of p-bits", e.title = "A network of p-bits anneals a spin glass";
    e.header = "substrates/probabilistic/include/physical_computing/probabilistic/pbits.hpp";
    e.model = "Binary stochastic units with a tanh response, m_i = sgn(tanh βI_i − r_i), coupled through their inputs: the heat-bath update of an Ising model under a schedule, with offsets, reused random numbers and stale inputs (Camsari et al. 2017; Borders et al. 2019)";
    e.about = "A Gaussian spin glass is annealed from random states as β rises geometrically, each anneal a run that reaches the "
              "enumerated ground energy or not. Beside it, the monograph's six-spin instance is sampled after its protocol under the "
              "same schedule and non-idealities, the delay lemma read from the exact sweep kernels, and EC6's advantage of an "
              "update over a GPU spin flip recomputed with the unit's weights read from SRAM.";
    e.sources = {"Huang 2026, ch. 36 and EC6", "Camsari, Faria, Sutton and Datta 2017, Phys. Rev. X 7, 031014", "Borders et al. 2019, Nature 573, 390"};
    e.task = "the ground state of a spin glass";
    e.profile = "probabilistic.pbits";
    e.rule = "success";
    e.params = {
        {"n", "spins", "", 14, 6, 20, true, false, "the ground state found by enumeration"},
        {"glass", "glass", "", 7, 1, 1000, true, false, "the check's glass is 7"},
        {"runs", "anneals", "", 20, 5, 100, true, false, "the check runs 20"},
        {"sweeps", "sweeps per anneal", "", 2000, 100, 10000, true, true, ""},
        {"beta1", "final β", "", 6, 1, 20, false, false, "from β = 0.1"},
        {"schedule", "schedule (0 sequential, 1 random scan, 2 colours, 3 simultaneous)", "", 0, 0, 3, true, false, "simultaneous updates do not sample Boltzmann's law"},
        {"reuse", "reuse of random numbers ρ", "", 0, 0, 0.95, false, false, "a fluctuation slower than the clock"},
        {"skew", "stale-read probability q", "", 0, 0, 1, false, false, "sequential schedule only"},
        {"seed", "seed of the first anneal", "", 1, 0, 100000, true, false, "anneal k uses seed + k, as the check does"},
    };
    e.run = [](const Args& a) {
      const std::size_t n = a.count("n"), runs = a.count("runs"), sweeps = a.count("sweeps");
      const auto sch = static_cast<pr::Schedule>(a.count("schedule"));
      auto options = [&](std::uint64_t seed, double beta) {
        pr::PBitOptions o;
        o.beta = beta, o.seed = seed, o.schedule = sch;
        o.nonideal.reuse = a("reuse");
        if (sch == pr::Schedule::sequential) o.nonideal.skew = a("skew");
        return o;
      };
      const auto g = probabilistic_detail::glass(n, a.count("glass"));
      const auto gs = sm::ground_states(g);
      std::size_t hits = 0;
      double mean_best = 0;
      std::vector<double> curve, sweep_index;
      for (std::size_t k = 0; k < runs; k++) {
        pr::PBitNetwork net(g, options(a.count("seed") + k, 0.1));
        const auto r = net.anneal(0.1, a("beta1"), sweeps);
        hits += std::fabs(r.best_energy - gs.energy) < 1e-9;
        mean_best += r.best_energy / static_cast<double>(runs);
        if (k == 0) {
          curve = r.energy;
          for (std::size_t s = 0; s < curve.size(); s++) sweep_index.push_back(static_cast<double>(s + 1));
        }
      }
      const double p = static_cast<double>(hits) / static_cast<double>(runs);

      // the monograph's six-spin instance after its protocol (4000 updates burned, 120000 counted), 40 replicates
      const double beta6 = 0.85;
      const auto six = pr::monograph_six_spin();
      const auto law = sm::exact_law(six, beta6);
      std::vector<double> tvs;
      for (std::uint64_t seed = 1; seed <= 40; seed++) {
        pr::PBitNetwork net(six, options(seed, beta6));
        for (int k = 0; k < 4000 / 6; k++) net.sweep();
        tvs.push_back(sm::total_variation(net.sample_law(0, 120000), law.probability));
      }
      double tv_mean = 0;
      for (double t : tvs) tv_mean += t / static_cast<double>(tvs.size());
      const auto [tv_lo, tv_hi] = std::minmax_element(tvs.begin(), tvs.end());
      // the delay lemma: the exact sweep kernels at three stale-read probabilities
      const std::vector<double> qs = {1e-3, 1e-2, 1e-1};
      std::vector<double> kls;
      for (double q : qs) kls.push_back(probabilistic_detail::kl(pr::stationary_of_kernel(pr::sweep_kernel(six, beta6, pr::Schedule::sequential, q)), law.probability));
      const double slope = (std::log(kls[2]) - std::log(kls[0])) / (std::log(qs[2]) - std::log(qs[0]));
      // the updates an independent sample of the six-spin energy takes (tyche's effective sample size)
      std::vector<std::vector<std::vector<double>>> chains(4);
      for (std::uint64_t ch = 0; ch < 4; ch++) {
        pr::PBitNetwork net(six, options(50 + ch, beta6));
        for (int k = 0; k < 1000; k++) net.sweep();
        for (int k = 0; k < 20000; k++) {
          net.sweep();
          chains[ch].push_back({net.energy()});
        }
      }
      const auto diag = tyche::bayes::diagnose(chains);
      const double per_sample = 4 * 20000.0 / diag.ess[0] * 6;
      // EC6's advantage: the declared update (15 fJ) against the declared GPU spin flip (18 pJ), core only and with the
      // glass's unit 0 reading its weights at 8 bits from SRAM (Horowitz 2014: 10 pJ per 64 bits from 8 KB)
      pr::PBitNetwork probe(g, options(0, 1));
      const double gpu = 18000e-15;
      const double core_ratio = gpu / probe.update_account(0, 8, 0, "").total();
      const double sram_ratio = gpu / probe.update_account(0, 8, 10e-12 / 64, "Horowitz 2014, an 8 KB SRAM read of 64 bits").total();

      Result r;
      r.summary = std::to_string(hits) + " of " + std::to_string(runs) + " anneals reached the glass's ground energy " + fixed(gs.energy, 4) + "; the six-spin sampler ends " +
                  fixed(tv_mean, 4) + " from Boltzmann's law, and with its weights read from SRAM an update is " + sig(sram_ratio, 3) + " times cheaper than a GPU spin flip, not " +
                  sig(core_ratio, 4) + ".";
      r.values = {value("ground", "the glass's ground energy", gs.energy), value("success", "probability of the ground state per anneal", p),
                  value("mean_best", "mean best energy", mean_best), value("tv", "six spins: total variation after the protocol, mean of 40", tv_mean, "", "range " + fixed(*tv_lo, 4) + "–" + fixed(*tv_hi, 4)),
                  value("slope", "delay lemma: log-log slope of the divergence in q", slope), value("per_sample", "six spins: updates per independent sample", per_sample),
                  value("advantage", "EC6's advantage with the weights read from SRAM", sram_ratio, "×", "core only: " + sig(core_ratio, 4))};
      Series s = series("anneal", "the first anneal: energy after each sweep", "sweep", "", sweep_index, "energy", "", {"energy"}, {curve});
      s.log_x = true;
      r.series.push_back(s);
      std::vector<double> idx;
      for (std::size_t k = 0; k < tvs.size(); k++) idx.push_back(static_cast<double>(k + 1));
      Series t = series("replicates", "six spins: total variation of each replicate after the protocol, and the monograph's 0.010709", "replicate", "", idx, "TV", "",
                        {"replicate", "monograph"}, {tvs, std::vector<double>(tvs.size(), 0.010709)});
      t.kind = "points";
      r.series.push_back(t);
      r.claims.push_back(claim("ec6.tv", "After its protocol the six-spin sampler is 0.010709 from Boltzmann's law (total variation)", "Huang 2026, ch. 36, EC6",
                               0.010709 >= *tv_lo && 0.010709 <= *tv_hi,
                               "40 replicates under this schedule give " + fixed(*tv_lo, 4) + "–" + fixed(*tv_hi, 4) + " (mean " + fixed(tv_mean, 4) + "); the stated 0.010709 lies " +
                                   (0.010709 >= *tv_lo && 0.010709 <= *tv_hi ? "within that spread, one draw from it" : "outside that spread")));
      r.claims.push_back(claim("ch36.delay", "The delay lemma: the divergence from Boltzmann's law grows linearly in the probability of a stale read", "Huang 2026, ch. 36",
                               std::fabs(slope - 1) < 0.2, "the exact sweep kernels give KL " + sig(kls[0], 3) + ", " + sig(kls[1], 3) + ", " + sig(kls[2], 3) + " at q = 10⁻³, 10⁻², 10⁻¹: slope " + fixed(slope, 3)));
      r.claims.push_back(claim("ec6.advantage", "An update costs 1200 times less than a GPU spin flip", "Huang 2026, ch. 36, EC6", sram_ratio >= 1200 * (1 - 1e-9),
                               "core only " + sig(core_ratio, 4) + "×; with the unit's " + std::to_string(n - 1) + " weights read at 8 bits from SRAM, " + sig(sram_ratio, 3) + "×"));

      oh::Workload& w = r.workload;
      const double updates = static_cast<double>(sweeps * n);
      w.duration = updates * 1e-9;  // the header's declared 1 ns per update, one unit at a time
      w.operations = updates;       // each at the profile's declared energy per update
      // the couplings written once per instance at 8 bits (booked per anneal, an upper bound)
      w.samples_in = static_cast<double>(n * (n - 1) / 2), w.bits_in = 8 * w.samples_in;
      w.samples_out = static_cast<double>(n), w.bits_out = static_cast<double>(n);  // the best state read
      w.erased_bits = updates;  // every update overwrites its unit's bit
      if (p > 0) w.success = p;
      w.memory_bits = updates * static_cast<double>(n - 1) * 8;  // each update reads its unit's row of J at 8 bits
      // a digital annealer with the same sweeps, per update: the local field 2(n − 1), βI 1, tanh 20 (a declared
      // rational approximation), a xorshift draw 7, the comparison 1; its weights read as 32-bit floats
      w.digital_operations = updates * (2.0 * static_cast<double>(n - 1) + 29.0);
      w.digital_memory_bits = updates * static_cast<double>(n - 1) * 32;
      w.source = "probabilistic.pbits, glass " + std::to_string(a.count("glass")) + ", seed " + std::to_string(a.count("seed"));
      r.limits = {"the device's dynamics folded into β and the update clock: no junction modelled", "the synapse exact: weights computed digitally, not in a crossbar",
                  "the update's energy and time declared (EC6), not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- thermodynamic linear algebra ------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "probabilistic.thermodynamic-solver";
    e.family = "probabilistic", e.substrate = "thermodynamic linear solver", e.title = "Noise solves a linear system";
    e.header = "substrates/probabilistic/include/physical_computing/probabilistic/thermodynamic_algebra.hpp";
    e.model = "Coupled units in the potential (κ/2)xᵀAx − κbᵀx at a bath of k_BT, stepped exactly by physis's quadratic Langevin dynamics: the stationary mean is A⁻¹b (Aifer et al. 2024)";
    e.about = "A symmetric positive-definite system is loaded into the device and its state averaged over N samples, again and again "
              "from the stationary law: the error of the average is held to its exact covariance. The heat of loading b, the "
              "relaxation against the condition number, and the uncertainty relation of EC17 Part D are read beside it.";
    e.sources = {"Huang 2026, ch. 80, EC17 Part D", "Aifer et al. 2024, npj Unconventional Computing 1, 13", "Barato and Seifert 2015, Phys. Rev. Lett. 114, 158101"};
    e.task = "a linear system Ax = b";
    e.profile = "probabilistic.thermodynamic-solver";
    e.rule = "none";
    e.params = {
        {"d", "unknowns d", "", 4, 2, 12, true, false, "the check's 4; physis's exact step holds at most 24 coordinates, 2d underdamped"},
        {"cond", "condition number κ(A)", "", 10, 1.5, 1000, false, true, "the check's 10"},
        {"regime", "regime (0 overdamped, 1 underdamped)", "", 0, 0, 1, true, false, "underdamped at friction 2 and mass 1 in the model's units"},
        {"signal", "coupling over thermal energy κ/k_BT", "", 2, 0.1, 1000, false, true, "the check's κ = 1 and k_BT = 0.5"},
        {"samples", "samples averaged N", "", 800, 50, 4000, true, true, "the check's 200 and 800"},
        {"replicates", "replicate solves", "", 400, 20, 400, true, false, "the check's 400"},
        {"interval", "sample interval h", "1/(μκ)", 0.1, 0.01, 1, false, true, "the check's 0.1"},
        {"affinity", "the ring clock's affinity A", "k_BT", 6, 0.5, 10, false, false, "EC17 Part D's ring of three states"},
        {"time_unit", "the model's time unit 1/(μκ)", "s", 1e-6, 1e-9, 1, false, true, "declared: a device whose slowest unit relaxes in about a microsecond"},
        {"seed", "seed", "", 5, 0, 100000, true, false, "the check's 5 (overdamped) and 6 (underdamped)"},
    };
    e.run = [](const Args& a) {
      const std::size_t d = a.count("d"), N = a.count("samples"), R = a.count("replicates");
      const auto A = probabilistic_detail::spd(d, a("cond"), 1);
      std::vector<double> b = {1.0, -0.5, 0.25, 2.0};  // the check's b, extended by draws when d > 4
      b.resize(std::min<std::size_t>(d, 4));
      calx::random::Stream brng(4, 0x726873u, 0, 0);
      while (b.size() < d) b.push_back(brng.normal());
      const double kT = physis::units::si::boltzmann * 300, kappa = a("signal") * kT;
      const bool under = a.count("regime") == 1;
      pr::ThermodynamicSolverOptions o;
      // the model's units: μκ = 1 per time unit, m = κ, γ = 2κ, so the dimensionless dynamics are the check's
      o.coupling = kappa, o.thermal_energy = kT, o.mobility = 1 / kappa, o.mass = kappa, o.friction = 2 * kappa;
      o.regime = under ? pr::LangevinRegime::underdamped : pr::LangevinRegime::overdamped;
      o.sample_interval = a("interval"), o.seed = a.count("seed") + (under ? 1 : 0);
      pr::ThermodynamicSolver s(A, o);
      s.set_right_hand_side(b);
      const auto x = s.solution(b);
      double xx = 0;
      for (double v : x) xx += v * v;
      std::vector<double> se2;
      for (std::size_t rep = 0; rep < R; rep++) {
        s.equilibrate();
        const auto run = s.solve(b, 0, N);
        double e2 = 0;
        for (std::size_t i = 0; i < d; i++) e2 += (run.mean[i] - x[i]) * (run.mean[i] - x[i]);
        se2.push_back(e2);
      }
      double mse = 0, var = 0;
      for (double v : se2) mse += v / static_cast<double>(R);
      for (double v : se2) var += (v - mse) * (v - mse) / static_cast<double>(R - 1);
      const double mse_se = std::sqrt(var / static_cast<double>(R));
      const double exact = s.expected_squared_error(N);
      const double eps2 = exact / xx;  // the solve's relative precision, squared
      const double heat = s.switch_heat(std::vector<double>(d, 0.0), b);
      const double floor = 2 * kT / heat;  // the TUR's floor on ε² for a current with this dissipation
      const auto ring = pr::ring_clock(3, a("affinity"));
      const double table[4][4] = {{0.5, 0.05562, 0.222994, 2.004627}, {1.0, 0.111626, 0.225316, 2.018485}, {2.0, 0.22636, 0.234683, 2.073531}, {4.0, 0.478106, 0.273461, 2.287872}};
      double dev = 0;
      for (const auto& row : table) {
        const auto cs = pr::ring_clock(3, row[0]);
        dev = std::max({dev, std::fabs(cs.mean_rate - row[1]), std::fabs(cs.variance_rate - row[2]), std::fabs(2 * cs.tur_ratio - row[3])});
      }
      std::vector<double> ns, curve;
      for (double k = 10; k <= 4 * static_cast<double>(N); k *= 1.5) ns.push_back(std::round(k)), curve.push_back(s.expected_squared_error(static_cast<std::size_t>(std::round(k))));

      const double unit = a("time_unit");
      Result r;
      r.summary = "Averaging " + std::to_string(N) + " samples solves the system to a relative error of " + sig(std::sqrt(eps2), 3) + " (squared error " + sig(mse, 3) + " against the exact " +
                  sig(exact, 3) + "), for a heat of " + sig(heat / kT, 3) + " k_BT; a time average is not a current, and beats the TUR's floor " + sig(floor, 3) + " on ε² by " +
                  sig(floor / eps2, 3) + "×.";
      r.values = {value("mse", "mean squared error of the average", mse, "", "± " + sig(mse_se, 2) + " over " + std::to_string(R) + " solves"),
                  value("exact", "its exact value (physis)", exact), value("precision", "relative error ε", std::sqrt(eps2)),
                  value("relaxation", "relaxation time", s.relaxation_time() * unit, "s"), value("condition", "condition number", s.condition_number()),
                  value("heat", "mean heat of loading b", heat, "J", sig(heat / kT, 3) + " k_BT"), value("tur_floor", "the TUR's floor on ε² at that heat", floor),
                  value("ring_q", "ring clock's uncertainty product Q", 2 * ring.tur_ratio, "", "(A/N)coth(A/2N) = " + sig(pr::ring_tur_product(3, a("affinity")), 6))};
      Series sc = series("averaging", "exact squared error of the average against the samples averaged", "samples", "", ns, "squared error", "", {"exact"}, {curve});
      sc.log_x = sc.log_y = true;
      r.series.push_back(sc);
      r.claims.push_back(claim("ec17.ring", "EC17 Part D's table: the ring of three states' current, variance rate and uncertainty product at A = 0.5, 1, 2, 4", "Huang 2026, ch. 80, EC17 Part D",
                               dev < 1e-5, "largest departure from physis's current statistics " + sig(dev, 2) + "; at A = " + fixed(a("affinity"), 2) + ", Q = " + fixed(2 * ring.tur_ratio, 6) + " ≥ 2"));
      r.claims.push_back(claim("ec17.tur-solver", "The uncertainty relation, ε² ≥ 2k_BT/Q, bounds a thermodynamic computer's precision by the heat it dissipates",
                               "Huang 2026, ch. 80, EC17 Part D", eps2 >= floor,
                               "the solve reaches ε² = " + sig(eps2, 3) + " for a heat of " + sig(heat / kT, 3) + " k_BT, whose floor would be " + sig(floor, 3) + ": the time average of a state carries no current"));

      oh::Workload& w = r.workload;
      w.duration = static_cast<double>(N) * a("interval") * unit;
      w.core_energy = heat;  // the mean heat of loading b (Sekimoto); in the stationary state no heat flows on average
      w.samples_in = static_cast<double>(d), w.bits_in = 8 * w.samples_in;  // b written by 8-bit DACs
      w.samples_out = static_cast<double>(N * d), w.bits_out = 8 * w.samples_out;  // every sample of every unit read at 8 bits
      w.erased_bits = 0;
      w.memory_bits = w.bits_out;
      // Cholesky's factorisation, d³/3 multiply–adds, and two triangular solves of d² operations each
      w.digital_operations = 2.0 * std::pow(static_cast<double>(d), 3) / 3.0 + 2.0 * static_cast<double>(d * d);
      w.digital_memory_bits = 32.0 * static_cast<double>(d * d + 2 * d);
      w.source = "probabilistic.thermodynamic-solver, seed " + std::to_string(o.seed);
      r.limits = {"a Gaussian device: no nonlinearity, no 1/f noise, no drift of A", "exact couplings: a fabricated A's errors are not modelled",
                  "the readout as perfect samples; the noise sources' and couplings' power declared in the profile, not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- Boltzmann learning ------------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "probabilistic.boltzmann-learning";
    e.family = "probabilistic", e.substrate = "Boltzmann machine on p-bits", e.title = "p-bits learn a Boltzmann law";
    e.header = "substrates/probabilistic/include/physical_computing/probabilistic/boltzmann_learning.hpp";
    e.model = "A Boltzmann machine trained by the difference of clamped and free correlations (Ackley, Hinton and Sejnowski 1985), both read from p-bit networks: a persistent free chain and clamped networks for the hidden units";
    e.about = "The machine learns either the visible law of a random five-unit Ising model (fully visible) or three-bit parity with "
              "hidden units, every gradient estimated on p-bits. The divergence from the data, computed exactly, is followed over the "
              "steps: parity cannot be held without hidden units, and with them the likelihood is no longer concave.";
    e.sources = {"Huang 2026, ch. 36", "Ackley, Hinton and Sejnowski 1985, Cognitive Science 9, 147", "Tieleman 2008, ICML"};
    e.task = "a Boltzmann law learned";
    e.profile = "probabilistic.boltzmann-learning";
    e.rule = "none";
    e.params = {
        {"task", "task (0 a random Ising law, 1 three-bit parity)", "", 0, 0, 1, true, false, "the check's target is a random five-unit model"},
        {"hidden", "hidden units (parity)", "", 1, 0, 3, true, false, "parity needs at least one"},
        {"steps", "steps of ascent", "", 400, 50, 2000, true, true, "the check's 400"},
        {"free_sweeps", "free sweeps per step", "", 200, 20, 1000, true, true, "the check's 200"},
        {"clamped_sweeps", "clamped sweeps per data state", "", 50, 10, 200, true, false, "hidden units only"},
        {"rate", "learning rate", "", 0.2, 0.01, 1, false, true, "quartered after half the steps"},
        {"beta", "β", "", 1, 0.2, 3, false, false, ""},
        {"target", "target model", "", 5, 1, 1000, true, false, "the check's 5 (the Ising task)"},
        {"seed", "seed", "", 77, 0, 100000, true, false, "the check's 77"},
    };
    e.run = [](const Args& a) {
      const bool parity = a.count("task") == 1;
      const double beta = a("beta");
      const std::size_t visible = parity ? 3 : 5, n = parity ? 3 + a.count("hidden") : 5;
      pr::VisibleLaw q;
      if (parity) {
        q.assign(8, 0.0);
        for (std::uint64_t v = 0; v < 8; v++) q[v] = (__builtin_popcountll(v) % 2 == 0) ? 0.25 : 0.0;
      } else {
        q = pr::visible_law(probabilistic_detail::random_model(5, 0.6, a.count("target")), beta, 5);
      }
      sm::IsingModel m = parity ? probabilistic_detail::random_model(n, 0.3, a.count("target")) : sm::IsingModel(n);
      const double start = pr::divergence(m, beta, visible, q);
      pr::SampledLearningOptions o;
      o.beta = beta, o.free_sweeps = a.count("free_sweeps"), o.clamped_sweeps = a.count("clamped_sweeps"), o.seed = a.count("seed");
      pr::SampledGradient sg(m, visible, o);
      const std::size_t steps = a.count("steps");
      std::vector<double> ks, kl;
      for (std::size_t k = 0; k < steps; k++) {
        pr::ascend(m, sg.estimate(m, q), k < steps / 2 ? a("rate") : a("rate") / 4);
        ks.push_back(static_cast<double>(k + 1)), kl.push_back(pr::divergence(m, beta, visible, q));
      }
      const double end = kl.back();
      std::size_t states = 0;
      for (double v : q) states += v > 0;
      // updates() counts every state accumulated: with hidden units it leaves out the clamped burn-in sweeps, and fully
      // visible it counts the data states, which are exact and no p-bit's
      const double burn = visible < n ? static_cast<double>(steps * states * o.burn * n) : 0.0;
      const double exact_reads = visible == n ? static_cast<double>(steps * states * n) : 0.0;
      const double updates = static_cast<double>(sg.updates()) + burn - exact_reads;
      double best = end;
      for (double v : kl) best = std::min(best, v);

      Result r;
      r.summary = std::string(parity ? "Parity" : "The Ising law") + " is learned on p-bits from " + fixed(start, 4) + " to " + fixed(end, 5) + " nats over " + std::to_string(steps) +
                  " steps (" + sig(updates, 3) + " p-bit updates)" + (parity && n == 3 ? "; without hidden units ln 2 = 0.6931 is the floor." : ".");
      r.values = {value("start", "divergence at the start", start, "nats"), value("end", "divergence at the end", end, "nats"), value("best", "least divergence met", best, "nats"),
                  value("updates", "p-bit updates", updates), value("units", "units (visible and hidden)", static_cast<double>(n))};
      if (parity) r.values.push_back(value("ln2", "the fully visible floor ln 2", std::numbers::ln2, "nats"));
      Series s = series("divergence", "the divergence from the data over the steps (exact)", "step", "", ks, "divergence", "nats", {"KL"}, {kl});
      s.log_y = true;
      r.series.push_back(s);
      r.claims.push_back(claim("ch36.learning", "A network of p-bits trains a Boltzmann machine by the difference of clamped and free correlations: the divergence falls below 0.02 nats",
                               "Huang 2026, ch. 36", end < 0.02, "from " + fixed(start, 4) + " to " + fixed(end, 5) + " nats" + (parity ? " on parity with " + std::to_string(n - 3) + " hidden units" : "")));

      oh::Workload& w = r.workload;
      w.duration = updates * 1e-9;  // the header's declared 1 ns per update
      w.operations = updates;
      const double params = static_cast<double>(n * (n - 1) / 2 + n);
      w.samples_in = static_cast<double>(steps) * params, w.bits_in = 8 * w.samples_in;  // the couplings and fields rewritten at each step, 8 bits
      w.samples_out = updates, w.bits_out = updates;  // every state read for the correlations
      w.erased_bits = updates;
      w.memory_bits = updates * static_cast<double>(n - 1) * 8;  // each update reads its unit's weights at 8 bits
      // the same ascent on the exact gradient in software, per step: the law of 2^n states (each energy n²/2 multiply–
      // adds and an exponential at 20 operations) and its moments (n² per state), twice when there are hidden units
      w.digital_operations = static_cast<double>(steps) * std::ldexp(static_cast<double>(n * n) * 1.5 + 20, static_cast<int>(n)) * (visible < n ? 2.0 : 1.0);
      w.digital_memory_bits = static_cast<double>(steps) * 32.0 * params * 2;
      w.source = "probabilistic.boltzmann-learning, target " + std::to_string(a.count("target")) + ", seed " + std::to_string(a.count("seed"));
      r.limits = {"couplings written exactly: no quantised synapse", "averages over sweeps of finite length; the divergence computed by enumeration for the report",
                  "the update's energy and time declared (EC6), not modelled"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
