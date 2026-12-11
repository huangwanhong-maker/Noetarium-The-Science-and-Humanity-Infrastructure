// The spintronics family's experiments (substrates/spintronics/; ADR 0223), after the photonics adapter.
//
//   spintronics.oscillator-reservoir  a spin-torque oscillator with virtual nodes on NARMA, beside its linear twin and a
//                                     delay line (tyche::learning::compare); the injection-locking range against
//                                     Adler's widened by √(1 + ν²); the workload of one input sample.
//   spintronics.memory-cell           an STT-MRAM junction written by thermal pulses: the write error rate against the
//                                     Boltzmann probability, retention and read disturbance; one verified write.
//   spintronics.stochastic-junction   a junction of a few k_B T flipping by itself: its mean state against Boltzmann's
//                                     and tanh(2Δh), its dwells against the exact first passage; one random bit.
//   spintronics.majority-gate         a YIG waveguide's majority gate by spin-wave superposition: the truth table and
//                                     the energy its waves carry; one majority operation.
//   spintronics.skyrmion-track        a racetrack of notched slots: the window of pulses that shifts one slot, a
//                                     pattern shifted, the heat of a shift; one shift of the register.
//
// The adapter computes nothing of its own: the runs are the domain's, the readout tyche's, the floors physis's.
#pragma once

#include "experiment.hpp"

#include <physical_computing/spintronics/macrospin.hpp>
#include <physical_computing/spintronics/magnonic.hpp>
#include <physical_computing/spintronics/skyrmion_track.hpp>
#include <physical_computing/spintronics/spin_torque_oscillator.hpp>
#include <physical_computing/spintronics/stochastic_junction.hpp>

#include <calx/random/stream.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <complex>
#include <numbers>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace spintronics_detail {

struct Batches {
  double mean = 0, se = 0;
};

inline Batches batch(const std::vector<double>& v) {
  Batches b;
  if (v.empty()) return b;
  for (double x : v) b.mean += x;
  b.mean /= static_cast<double>(v.size());
  double var = 0;
  for (double x : v) var += (x - b.mean) * (x - b.mean);
  b.se = v.size() > 1 ? std::sqrt(var / static_cast<double>(v.size() - 1) / static_cast<double>(v.size())) : 0.0;
  return b;
}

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

}  // namespace spintronics_detail

inline void add_spintronics(Catalogue& c) {
  namespace sp = ::physical_computing::spintronics;
  namespace tl = ::tyche::learning;
  using spintronics_detail::batch;
  using spintronics_detail::fixed;
  using spintronics_detail::sig;

  // ---- the spin-torque oscillator as a reservoir ------------------------------------------------------------------
  {
    Experiment e;
    e.id = "spintronics.oscillator-reservoir";
    e.family = "spintronics", e.substrate = "spin-torque nano-oscillator", e.title = "A spin-torque oscillator learns NARMA";
    e.header = "substrates/spintronics/include/physical_computing/spintronics/spin_torque_oscillator.hpp";
    e.model = "Slavin and Tiberkevich's universal auto-oscillator (2009) driven as a reservoir with virtual nodes after Torrejon et al. (2017), integrated by Runge–Kutta in the frame rotating at ω₀";
    e.about = "One oscillator's amplitude, driven by a masked current, holds N virtual nodes; a linear readout is trained on "
              "NARMA, and the same readout on the oscillator's linear twin and on a delay line of N taps. Beside it, the edge "
              "of injection locking is found by bisection and set against Adler's range widened by √(1 + ν²).";
    e.sources = {"Torrejon et al. 2017, Nature 547, 428", "Slavin and Tiberkevich 2009, IEEE Trans. Magn. 45, 1875", "substrates/spintronics/README.md, §5"};
    e.task = "NARMA, one step ahead";
    e.profile = "spintronics.oscillator-reservoir";
    e.rule = "none";
    e.params = {
        {"nodes", "virtual nodes N", "", 24, 5, 40, true, false, "the slots of one input sample"},
        {"zeta", "supercriticality I/I_th", "", 2.0, 1.5, 4.0, false, false, "the bias current over the threshold of 2 mA"},
        {"depth", "modulation depth ε", "", 0.3, 0.01, 0.6, false, false, "I_dc (1 + ε m_k u_n)"},
        {"theta", "node time θ", "1/Γ_p", 0.4, 0.1, 0.8, false, false, "in units of the power's relaxation time"},
        {"samples", "input samples", "", 1600, 600, 2400, true, false, "the first 100 wash out; two thirds of the rest train"},
        {"order", "NARMA order", "", 2, 2, 10, true, false, ""},
        {"noise", "noise D / Γ_G", "", 0.0, 0.0, 0.01, false, false, "thermal noise of the amplitude; 0 switches it off"},
        {"resistance", "pillar resistance R", "Ω", 100, 20, 1000, false, true, "declared; sets the Joule energy I² R"},
        {"seed", "seed", "", 5, 0, 1000, true, false, "the mask's; the input's stream is keyed by 94 + seed (99 at the default, as the check)"},
    };
    e.run = [](const Args& a) {
      sp::AutoOscillatorParameters p;
      p.resistance = a("resistance");
      sp::SpinTorqueOscillator o(p);
      const double I = a("zeta") * o.threshold_current();
      p.noise = a("noise") * p.damping_rate;
      const std::size_t nodes = a.count("nodes"), rows = a.count("samples"), order = a.count("order");
      const std::uint64_t seed = a.count("seed");
      calx::random::Stream rng(94 + seed, 2, 0, 0);
      std::vector<double> u(rows), drive(rows);
      for (std::size_t t = 0; t < rows; t++) u[t] = 0.5 * rng.uniform(), drive[t] = 4 * (u[t] - 0.25);
      const auto y = tl::narma(u, order);
      const tl::Split split{100, 100 + (rows - 100) * 2 / 3};
      const double theta = a("theta") / o.power_relaxation_rate(I);
      const auto st = sp::virtual_node_states(p, drive, I, a("depth"), nodes, theta, seed);
      const auto cmp = tl::compare(st.oscillator, st.linear_twin, u, y.y, split, nodes, 1e-8);
      const auto mc = tl::memory_capacity(st.oscillator, drive, {30, split.train_end}, 30, 1e-8);
      const auto fit = tl::fit_readout(st.oscillator, y.y, split.washout, split.train_end, 1e-8);
      const auto yhat = tl::apply_readout(fit, st.oscillator);

      // Injection locking: the edge of the detuning at which a weak signal still holds the phase, by bisection (the
      // check's procedure, noise off).
      sp::AutoOscillatorParameters q = p;
      q.noise = 0;
      const double p0 = o.stationary_power(I), f = 0.01 * o.power_relaxation_rate(I) * std::sqrt(p0), w0 = o.frequency(p0);
      const double pi = std::numbers::pi;
      auto drift = [&](double detuning) {
        sp::SpinTorqueOscillator z(q);
        z.set_amplitude({std::sqrt(p0), 0});
        const double we = w0 + detuning;
        auto g = [&](double t) { return std::polar(f, -(we - q.resonance) * t); };
        const long n = static_cast<long>(400 / o.power_relaxation_rate(I) / z.step_size());
        double prev = std::arg(z.amplitude() * std::conj(g(0))), turned = 0, half = 0;
        for (long k = 0; k < n; k++) {
          z.step(I, g, nullptr);
          const double now = std::arg(z.amplitude() * std::conj(g(static_cast<double>(k + 1) * z.step_size())));
          double d = now - prev;
          if (d > pi) d -= 2 * pi;
          if (d < -pi) d += 2 * pi;
          turned += d, prev = now;
          if (k == n / 2) half = turned;
        }
        return std::fabs(turned - half) / (static_cast<double>(n - n / 2) * z.step_size());
      };
      const double widened = o.locking_half_range(I, f), adler = f / std::sqrt(p0);
      double lo = 0.5 * widened, hi = 1.5 * widened;
      for (int it = 0; it < 7; it++) {  // to 1/128 of the bracket: well inside the claim's 5%
        const double mid = 0.5 * (lo + hi);
        (drift(mid) < 1e-3 * widened ? lo : hi) = mid;
      }
      const double edge = 0.5 * (lo + hi);

      Result r;
      r.summary = cmp.system_wins() ? "The oscillator beats its linear twin and the delay line on NARMA" + std::to_string(order) + "."
                                    : "A baseline does as well as the oscillator or better: on NARMA" + std::to_string(order) + " the oscillator does not compute beyond them.";
      const double energy = o.joule_energy(I, static_cast<double>(nodes) * theta);
      r.values = {value("nrmse", "NRMSE of the oscillator", cmp.system), value("twin", "NRMSE of the linear twin", cmp.linear_twin),
                  value("line", "NRMSE of a delay line of N taps", cmp.delay_line), value("gain", "best baseline / oscillator", cmp.gain()),
                  value("mc", "memory capacity", mc.total, "", "summed over delays 1 to 30"),
                  value("p0", "stationary power p₀", p0), value("sample_time", "time of one input sample", static_cast<double>(nodes) * theta, "s"),
                  value("energy", "Joule energy per input sample", energy, "J", "I² R over N θ, as spin_torque_oscillator.hpp declares it")};
      std::vector<double> t, y1, y2;
      for (std::size_t n = split.train_end; n < std::min(rows, split.train_end + 300); n++)
        t.push_back(static_cast<double>(n)), y1.push_back(y.y[n]), y2.push_back(yhat[n]);
      r.series.push_back(series("narma", "NARMA held out: the target and the oscillator's readout", "sample", "", t, "y", "", {"target", "oscillator"}, {y1, y2}));
      std::vector<double> kd, mk;
      for (std::size_t k = 0; k < mc.by_delay.size(); k++) kd.push_back(static_cast<double>(k + 1)), mk.push_back(mc.by_delay[k]);
      r.series.push_back(series("memory", "memory capacity by delay", "delay", "samples", kd, "MC_k", "", {"MC_k"}, {mk}));
      Series bars;
      bars.id = "errors", bars.title = "held-out error: the oscillator against its baselines", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"NRMSE"}, bars.ys = {{cmp.system, cmp.linear_twin, cmp.delay_line}};
      bars.x_label = "oscillator · linear twin · delay line", bars.y_label = "NRMSE";
      r.series.push_back(bars);
      r.claims.push_back(claim("torrejon.narma", "A spin-torque oscillator with virtual nodes computes beyond a linear system and a delay line of the same size",
                               "Torrejon et al. 2017; the family's plan (substrates/spintronics/README.md)", cmp.system_wins(),
                               "oscillator " + fixed(cmp.system) + ", linear twin " + fixed(cmp.linear_twin) + ", delay line " + fixed(cmp.delay_line)));
      r.claims.push_back(claim("slavin.locking", "The injection-locking range is Adler's widened by √(1 + ν²), within 5%",
                               "Slavin and Tiberkevich 2009, §VI", std::fabs(edge / widened - 1) < 0.05,
                               "ν = " + fixed(o.nu(I), 3) + "; the edge at " + sig(edge) + " rad/s against the widened " + sig(widened) +
                                   " and Adler's " + sig(adler)));
      oh::Workload& w = r.workload;
      w.duration = static_cast<double>(nodes) * theta;
      w.samples_in = static_cast<double>(nodes);   // the masked current written node by node
      w.samples_out = static_cast<double>(nodes);  // each node's amplitude read once
      w.bits_in = 8.0 * static_cast<double>(nodes);
      w.bits_out = 8.0 * static_cast<double>(nodes);
      // the core: the Joule heat of the bias current in the pillar over the sample; the current source's own losses are
      // the drive's, by the profile's core_efficiency
      w.core_energy = energy;
      w.run_error = cmp.system;
      w.memory_bits = 32.0 * static_cast<double>(nodes);  // the readout's weights read once a sample
      // a digital machine computing the same reservoir: N updates of the power equation (about ten flops each) and the
      // readout's N multiply–accumulates
      w.digital_operations = 12.0 * static_cast<double>(nodes);
      w.digital_memory_bits = 2 * 32.0 * static_cast<double>(nodes);
      w.source = "spintronics.oscillator-reservoir, seed " + std::to_string(seed);
      r.limits = {"a single-mode auto-oscillator near threshold: no angle dependence of the torque, no 1/f noise, no vortex core",
                  "the readout's multiply–accumulates run on a digital machine and are booked at memory, not at the core"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the memory cell --------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "spintronics.memory-cell";
    e.family = "spintronics", e.substrate = "STT-MRAM junction", e.title = "A magnetic junction is written, kept and read";
    e.header = "substrates/spintronics/include/physical_computing/spintronics/macrospin.hpp";
    e.model = "A perpendicular CoFeB/MgO junction as one macrospin under the Landau–Lifshitz–Gilbert equation with Slonczewski's torque (Sun 2000), written from thermal initial states; retention by the exact Néel–Brown first passage";
    e.about = "Pulses of a set length and current write cells whose initial angles are drawn from Boltzmann's law; the share "
              "that fails to switch is set against the probability of an initial angle the pulse cannot switch. A write that "
              "fails is read and repeated, so a verified write costs the expected number of attempts.";
    e.sources = {"Huang 2026, ch. 35 (the materials)", "Sun 2000, Phys. Rev. B 62, 570", "Brown 1963, Phys. Rev. 130, 1677"};
    e.task = "a verified write of one bit";
    e.profile = "spintronics.memory-cell";
    e.baseline = "digital.int8-45nm";
    e.rule = "success";  // write and verify: a failed write is read and written again
    e.params = {
        {"current", "write current I/I_c0", "", 2.0, 1.2, 5.0, false, false, "I_c0 = 30.2 µA at the declared cell"},
        {"pulse", "pulse length", "ns", 4.68626, 0.5, 10, false, true, "the default is the check's, near a write error rate of 0.33"},
        {"writes", "writes simulated", "", 500, 100, 2000, true, false, "each from a Boltzmann initial angle; the check simulates 1000"},
        {"read_current", "read current I_r/I_c0", "", 0.2, 0.05, 0.6, false, false, "for the read disturbance"},
        {"read_time", "read time", "ns", 10, 1, 100, false, true, ""},
        {"seed", "seed", "", 2026, 0, 100000, true, false, "the initial angles' stream, (seed, 12, 9, 1) as the check"},
    };
    e.run = [](const Args& a) {
      const sp::JunctionParameters p;
      const double ic = p.critical_current(), I = a("current") * ic, tp = a("pulse") * 1e-9;
      sp::MemoryJunction j(p, 5e-13);
      const double predicted = j.write_error_rate(I, tp);
      const std::size_t N = a.count("writes");
      const std::uint64_t seed = a.count("seed");
      calx::random::Stream rng(seed, 12, 9, 1);
      std::size_t fails = 0;
      double energy = 0;
      for (std::size_t n = 0; n < N; n++) {
        j.set_magnetisation(j.thermal_state(false, rng));
        const auto w = j.write(I, tp);
        energy += w.energy;
        if (!w.switched) fails++;
      }
      const double wer = static_cast<double>(fails) / static_cast<double>(N), se = std::sqrt(predicted * (1 - predicted) / static_cast<double>(N));
      const double mean_energy = energy / static_cast<double>(N);
      const double year = 365.25 * 86400;
      const double retention = j.retention_time(), loss10 = j.retention_failure(10 * year);
      const double disturb = j.read_disturbance(a("read_current") * ic, a("read_time") * 1e-9);
      const double brown = 2 * physis::electromagnetism::brown_escape_time(p.stability(), p.neel_time());
      // the error rate against the pulse length, at this current (the header's closed form)
      std::vector<double> xs, ys;
      for (int k = 0; k <= 60; k++) {
        const double t = tp * std::pow(4.0, (k - 30) / 30.0);
        xs.push_back(t * 1e9), ys.push_back(std::max(1e-300, j.write_error_rate(I, t)));
      }

      Result r;
      r.summary = "At " + fixed(a("current"), 2) + " I_c0 for " + fixed(a("pulse"), 3) + " ns, " + std::to_string(fails) + " of " + std::to_string(N) +
                  " writes fail against a predicted " + fixed(predicted) + "; a write costs " + sig(mean_energy) + " J.";
      r.values = {value("stability", "thermal stability Δ", p.stability()), value("ic0", "threshold current I_c0", ic, "A"),
                  value("wer", "measured write error rate", wer), value("predicted", "Boltzmann write error rate", predicted),
                  value("energy", "mean energy of a write", mean_energy, "J", "∫ I V dt over the pulse, from the run"),
                  value("retention", "mean time between reversals", retention / year, "yr"), value("loss10", "loss within ten years", loss10),
                  value("disturb", "read disturbance per read", disturb)};
      Series s = series("wer", "write error rate against the pulse length, at this current", "pulse", "ns", xs, "WER", "", {"Boltzmann"}, {ys});
      s.log_x = true, s.log_y = true;
      r.series.push_back(s);
      Series bars;
      bars.id = "outcomes", bars.title = "writes that switched and that failed", bars.kind = "bars";
      bars.x = {0, 1}, bars.names = {"writes"}, bars.ys = {{static_cast<double>(N - fails), static_cast<double>(fails)}};
      bars.x_label = "switched · failed", bars.y_label = "writes";
      r.series.push_back(bars);
      r.claims.push_back(claim("sun.wer", "Write errors occur at the Boltzmann probability of an initial angle the pulse cannot switch (within 3 standard errors)",
                               "macrospin.hpp's model (Sun 2000; Brown 1963)", std::fabs(wer - predicted) <= 3 * se,
                               std::to_string(fails) + " of " + std::to_string(N) + " against " + fixed(predicted) + " ± " + fixed(se)));
      r.claims.push_back(claim("brown.retention", "The mean time between reversals is twice Brown's asymptotic escape time, to O(1/Δ)",
                               "Brown 1963", std::fabs(retention / brown - 1) <= 3 / p.stability(),
                               "exact " + sig(retention) + " s against 2 τ_Brown " + sig(brown) + " s"));
      oh::Workload& w = r.workload;
      w.duration = tp + a("read_time") * 1e-9;  // a write and its verifying read
      w.samples_in = 1, w.bits_in = 1;          // the bit to write
      w.samples_out = 1, w.bits_out = 1;        // the verifying read
      w.core_energy = mean_energy;              // the write's ∫ I V dt; the driver's losses by the profile's core_efficiency
      w.erased_bits = 1;                        // the bit overwritten
      if (fails < N) w.success = 1 - wer;       // a run in which every write failed gives no probability of success
      w.memory_bits = 2;                        // the bit passing to and from the host
      // a digital memory doing the same: one store of one bit into SRAM, the bit moved there and back
      w.digital_operations = 1;
      w.digital_memory_bits = 2;
      w.source = "spintronics.memory-cell, seed " + std::to_string(seed);
      r.limits = {"one macrospin: no domains, no field-like torque, no heating by the current, the TMR independent of the bias",
                  "the write is in the precessional regime: no thermal field during the pulse"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the stochastic junction ------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "spintronics.stochastic-junction";
    e.family = "spintronics", e.substrate = "stochastic magnetic tunnel junction", e.title = "A junction of a few k_B T flips by itself";
    e.header = "substrates/spintronics/include/physical_computing/spintronics/stochastic_junction.hpp";
    e.model = "The macrospin under the Landau–Lifshitz–Gilbert equation with Brown's thermal field (physis), read with hysteresis at ±x_t: a renewal process whose dwells are the exact Néel–Brown first passages";
    e.about = "The junction is biased by a field h and run for many Néel times; the time averages of m_z and of the "
              "thresholded state, and its mean dwell, are set against the exact equilibrium and first passage. Its mean "
              "state is the random bit a p-bit uses, and it is compared with the sigmoid tanh(2Δh) the p-bit is said to follow.";
    e.sources = {"Huang 2026, ch. 36", "Brown 1963, Phys. Rev. 130, 1677", "Camsari et al. 2017, Phys. Rev. X 7, 031014"};
    e.task = "a random bit of a set bias";
    e.profile = "spintronics.stochastic-junction";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";  // a source of random bits reaches no ground state: one decorrelated bit is the result
    e.params = {
        {"stability", "barrier Δ", "k_B T", 1.5, 0.5, 4.0, false, false, "set by lowering B_K"},
        {"damping", "damping α", "", 0.05, 0.05, 0.2, false, true, "larger damping takes fewer steps per Néel time"},
        {"bias", "bias h", "", 0.3, -0.6, 0.6, false, false, "B_a/B_K + I/I_c0"},
        {"threshold", "read threshold x_t", "", 0.5, 0.1, 0.9, false, false, "the state flips when m_z crosses ∓x_t"},
        {"batch", "batch length", "τ_N", 300, 100, 1000, true, false, "twenty batches; the check runs 800"},
        {"seed", "seed", "", 11, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      auto cell = sp::low_barrier_junction(a("stability"));
      cell.damping = a("damping");
      sp::StochasticJunction j(cell, a("threshold"));
      const std::uint64_t seed = a.count("seed");
      j.reset(seed);
      const auto& p = j.parameters();
      const double h = a("bias"), D = p.stability(), len = a("batch") * p.neel_time();
      j.evolve(0, h * p.anisotropy_field, 20 * p.neel_time());
      std::vector<double> mz, st, up;
      for (int b = 0; b < 20; b++) {
        sp::TelegraphRecord rec;
        j.evolve(0, h * p.anisotropy_field, len, &rec);
        mz.push_back(rec.integral_projection / rec.duration), st.push_back(rec.integral_state / rec.duration);
        up.insert(up.end(), rec.dwell_up.begin(), rec.dwell_up.end());
      }
      const auto bm = batch(mz), bs = batch(st);
      double du = 0, vu = 0;
      for (double x : up) du += x;
      if (!up.empty()) du /= static_cast<double>(up.size());
      for (double x : up) vu += (x - du) * (x - du);
      const double se_du = up.size() > 1 ? std::sqrt(vu / static_cast<double>(up.size() - 1) / static_cast<double>(up.size())) : 0.0;
      const double exact_m = j.exact_mean_projection(h), exact_s = j.exact_mean_state(h), sigmoid = std::tanh(2 * D * h);
      const double tu = j.exact_dwell(h, true), td = j.exact_dwell(h, false);
      const double corr = tu * td / (tu + td);  // the telegraph's correlation time 1/(1/τ₊ + 1/τ₋)
      const double dh = 1e-3, slope = (std::log(j.exact_dwell(dh, true)) - std::log(j.exact_dwell(-dh, true))) / (2 * dh);
      // a short trace
      std::vector<double> tt, tm, ts;
      for (int k = 0; k < 600; k++) {
        j.evolve(0, h * p.anisotropy_field, 30 * p.neel_time() / 600);
        tt.push_back((k + 1) * 30.0 / 600), tm.push_back(j.projection()), ts.push_back(j.state());
      }
      // the sigmoid by the exact forms
      std::vector<double> hs, s_exact, s_sign, s_tanh;
      for (int k = -12; k <= 12; k++) {
        const double x = 0.05 * k;
        hs.push_back(x), s_exact.push_back(j.exact_mean_state(x)), s_sign.push_back(j.exact_mean_sign(x)), s_tanh.push_back(std::tanh(2 * D * x));
      }

      Result r;
      r.summary = "At Δ = " + fixed(D, 2) + " and h = " + fixed(h, 2) + " the junction's mean state is " + fixed(bs.mean) + " ± " + fixed(bs.se) +
                  " against the renewal law's " + fixed(exact_s) + " and tanh(2Δh) = " + fixed(sigmoid) + ".";
      r.values = {value("mean_state", "⟨s⟩ measured", bs.mean), value("exact_state", "⟨s⟩ exact (τ₊ − τ₋)/(τ₊ + τ₋)", exact_s),
                  value("tanh", "tanh(2Δh)", sigmoid), value("mean_mz", "⟨m_z⟩ measured", bm.mean), value("exact_mz", "⟨m_z⟩ Boltzmann", exact_m),
                  value("dwell_up", "mean dwell in s = +1", du, "s", std::to_string(up.size()) + " dwells, standard error " + sig(se_du) + " s"), value("exact_dwell", "exact first passage +x_t → −x_t", tu, "s"),
                  value("neel", "Néel time τ_N", p.neel_time(), "s")};
      r.series.push_back(series("sigmoid", "the mean state against the bias (exact forms)", "h", "", hs, "⟨s⟩", "", {"thresholded state (renewal)", "sign of m_z (Boltzmann)", "tanh(2Δh)"},
                                {s_exact, s_sign, s_tanh}));
      Series tr = series("trace", "thirty Néel times of the junction", "t", "τ_N", tt, "", "", {"m_z", "state s"}, {tm, ts});
      tr.kind = "steps";
      r.series.push_back(tr);
      r.claims.push_back(claim("brown.equilibrium", "The time average of m_z is Boltzmann's equilibrium mean (within 4 batch standard errors)",
                               "Brown 1963", std::fabs(bm.mean - exact_m) <= 4 * bm.se, fixed(bm.mean) + " ± " + fixed(bm.se) + " against " + fixed(exact_m)));
      r.claims.push_back(claim("ch36.sigmoid", "A stochastic junction's mean state follows tanh(2Δh) (within 4 batch standard errors)", "Huang 2026, ch. 36",
                               std::fabs(bs.mean - sigmoid) <= 4 * bs.se,
                               "measured " + fixed(bs.mean) + " ± " + fixed(bs.se) + "; tanh(2Δh) " + fixed(sigmoid) + "; the renewal law " + fixed(exact_s)));
      r.claims.push_back(claim("ch36.slope", "The dwell's response to the bias, c = d ln τ₊/dh at h = 0, is 2Δ (within 5%)", "Huang 2026, ch. 36",
                               std::fabs(slope / (2 * D) - 1) <= 0.05, "c = " + fixed(slope, 3) + " against 2Δ = " + fixed(2 * D, 3)));
      oh::Workload& w = r.workload;
      w.duration = corr;  // one decorrelated bit per correlation time of the telegraph
      w.samples_in = 1, w.bits_in = 8;    // the bias set through a converter
      w.samples_out = 1, w.bits_out = 1;  // the bit read
      w.operations = 1;                   // one p-bit update; its energy is the profile's core_energy_per_operation
      // what holds the junction at its bias: the bias current's Joule heat at the mean resistance (zero under a field)
      const double ib = h * p.critical_current();
      w.delivered_power = ib * ib * p.resistance(exact_m);
      w.erased_bits = 1;                  // the previous bit forgotten
      w.memory_bits = 1;
      // a digital machine drawing the same bit: a xorshift step (three shifts, three xors) and a compare against the bias
      w.digital_operations = 7;
      w.digital_memory_bits = 8;
      w.source = "spintronics.stochastic-junction, seed " + std::to_string(seed);
      r.limits = {"one axially symmetric macrospin: no 1/f noise, no variation between junctions, no correlations between them",
                  "the bias is applied as a field in the run; the Joule heat booked is that of the equivalent current"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the magnonic majority gate ---------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "spintronics.majority-gate";
    e.family = "spintronics", e.substrate = "magnonic waveguide", e.title = "Spin waves vote: a majority gate";
    e.header = "substrates/spintronics/include/physical_computing/spintronics/magnonic.hpp";
    e.model = "An exchange chain of macrospins in YIG under the Landau–Lifshitz–Gilbert equation with absorbing ends (physis), three sources whose phases carry the bits and a lock-in at the output (Khitun and Wang 2005)";
    e.about = "Three antennas drive spin waves whose phases (0 or π) are the input bits; their superposition at the output "
              "gives the majority's phase. All eight inputs are run and set against ideal superposition. The energy the "
              "waves carry through the output in the read window is the core's; the transducers are not modelled.";
    e.sources = {"Huang 2026, ch. 35", "Khitun and Wang 2005, Superlattices Microstruct. 38, 184"};
    e.task = "a majority of three bits";
    e.profile = "spintronics.majority-gate";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"drive", "source amplitude b₀", "T", 2e-4, 2e-5, 2e-3, false, true, "the regime stays linear to O(θ²)"},
        {"field", "bias field", "T", 0.1, 0.03, 0.5, false, true, ""},
        {"damping", "damping α", "", 5e-5, 1e-5, 1e-3, false, true, "YIG's 5 × 10⁻⁵ (ch. 35)"},
        {"cells", "cells per wavelength", "", 10, 6, 16, true, false, "the wavelength is cells × 10 nm"},
        {"distance", "output distance", "λ", 4, 2, 8, true, false, "from the third source"},
        {"window", "read window", "periods", 8, 2, 16, true, false, "the lock-in's"},
    };
    e.run = [](const Args& a) {
      sp::WaveguideParameters wp;
      wp.field = a("field"), wp.damping = a("damping"), wp.cells_per_wavelength = a.count("cells");
      sp::MajorityGate gate(wp, a("drive"), 20, a.count("distance"));
      auto& g = gate.guide();
      const auto src = gate.sources();
      const std::size_t out = gate.output();
      const double window = a("window"), ramp = 8;
      const double settle = std::ceil(2 * static_cast<double>(out - src[0]) * wp.cell_size / g.group_velocity() / g.period()) + 4;
      const double pi = std::numbers::pi;
      const std::complex<double> z000 = gate.respond(0, 0, 0, ramp, settle, window);
      bool all = true;
      double worst_mod = 0, worst_phase = 0;
      std::vector<double> idx, re, ideal_re;
      for (int bits = 0; bits < 8; bits++) {
        const int b1 = bits & 1, b2 = (bits >> 1) & 1, b3 = (bits >> 2) & 1;
        const std::complex<double> z = bits == 0 ? z000 : gate.respond(b1 * pi, b2 * pi, b3 * pi, ramp, settle, window);
        const bool maj = (b1 + b2 + b3) >= 2;
        all = all && (sp::MajorityGate::bit(z, z000) == maj);
        const std::complex<double> ideal = z000 * ((b1 ? -1.0 : 1.0) + (b2 ? -1.0 : 1.0) + (b3 ? -1.0 : 1.0)) / 3.0;
        worst_mod = std::max(worst_mod, std::fabs(std::abs(z) / std::abs(ideal) - 1));
        worst_phase = std::max(worst_phase, std::fabs(std::arg(z / ideal)));
        idx.push_back(bits), re.push_back(std::real(z / z000)), ideal_re.push_back(std::real(ideal / z000));
      }
      const double cone = std::abs(z000), t_read = window * g.period();
      const double wave_energy = g.wave_power(cone) * t_read;  // the energy the output's wave carries in the read window
      const double table_lo = 0.05e-15, table_hi = 1e-15;

      Result r;
      r.summary = std::string(all ? "All eight inputs give the majority's bit" : "Some input gives the wrong bit") + "; the output wave carries " +
                  sig(wave_energy) + " J in the read window.";
      r.values = {value("frequency", "wave frequency", g.frequency() / (2 * pi), "Hz"), value("group_velocity", "group velocity", g.group_velocity(), "m/s"),
                  value("decay", "decay length", g.decay_length(), "m"), value("cone", "output cone angle (unanimous)", cone, "rad"),
                  value("worst_modulus", "worst modulus against ideal superposition", worst_mod), value("worst_phase", "worst phase against ideal superposition", worst_phase, "rad"),
                  value("wave_energy", "wave energy through the output per operation", wave_energy, "J", "the wave's power at the output's cone angle over the read window")};
      Series s;
      s.id = "truth", s.title = "the output's real part (in units of the unanimous response) for each input, against ideal superposition", s.kind = "bars";
      s.x = idx, s.names = {"waveguide", "ideal"}, s.ys = {re, ideal_re};
      s.x_label = "input b₃b₂b₁", s.y_label = "Re(z / z₀₀₀)";
      r.series.push_back(s);
      r.claims.push_back(claim("ch35.majority", "Three spin waves superpose into the majority of their phases, for every input", "Huang 2026, ch. 35", all,
                               "worst modulus " + sig(worst_mod) + ", worst phase " + sig(worst_phase) + " rad against ideal superposition"));
      r.claims.push_back(claim("ch35.tolerance", "The gate tolerates amplitude errors below ε_max = 1/3: the outputs depart from ideal superposition by less", "Huang 2026, ch. 35",
                               worst_mod < 1.0 / 3.0, "worst relative modulus " + sig(worst_mod)));
      if (wave_energy > table_hi)
        r.claims.push_back(claim("ch35.energy", "A magnonic majority operation costs 0.05–1 fJ", "Huang 2026, ch. 35 (table)", false,
                                 "the waves alone carry " + sig(wave_energy) + " J, above the table's range"));
      else
        r.claims.push_back(undecided("ch35.energy", "A magnonic majority operation costs 0.05–1 fJ", "Huang 2026, ch. 35 (table)",
                                     "the waves carry " + sig(wave_energy) + " J, " + fixed(table_lo / wave_energy, 1) +
                                         " times below the table's lower end; the rest would be the transducers', which are not modelled"));
      oh::Workload& w = r.workload;
      w.duration = (settle + window) * g.period();  // the transit to the output and the read window, the gate not pipelined
      w.samples_in = 3, w.bits_in = 3;              // three phases launched by three transducers
      w.samples_out = 1, w.bits_out = 1;            // one phase read
      w.core_energy = wave_energy;
      w.erased_bits = 0;  // the superposition is linear and erases nothing; what a majority discards is lost in the absorbers and the detector
      w.memory_bits = 4;
      // a digital machine: (a ∧ b) ∨ (b ∧ c) ∨ (a ∧ c), five bitwise operations
      w.digital_operations = 5;
      w.digital_memory_bits = 4;
      w.source = "spintronics.majority-gate";
      r.limits = {"exchange waves in a thin guide: no dipolar (Damon–Eshbach) branch, no width modes",
                  "the transducers (antennas and pick-ups) are not modelled; their cost is the profile's"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- the skyrmion racetrack -------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "spintronics.skyrmion-track";
    e.family = "spintronics", e.substrate = "skyrmion racetrack", e.title = "Skyrmions shifted along a notched track";
    e.header = "substrates/spintronics/include/physical_computing/spintronics/skyrmion_track.hpp";
    e.model = "Rigid Néel skyrmions moving by Thiele's equation under spin–orbit torque, held by notches and repelled by the edges (Thiele 1973; Fert, Cros and Sampaio 2013), by RK4 (physis)";
    e.about = "Pulse lengths are scanned for the window that moves a skyrmion exactly one slot at each of three pulses; at its "
              "middle a register is shifted and checked. The heat of a shift is the heavy metal's Joule heat; a free skyrmion's "
              "speed at the same force is measured with edges and notches removed.";
    e.sources = {"Huang 2026, ch. 35", "Fert, Cros and Sampaio 2013, Nat. Nanotechnol. 8, 152"};
    e.task = "one shift of a register";
    e.profile = "spintronics.skyrmion-track";
    e.baseline = "digital.int8-45nm";
    e.rule = "none";
    e.params = {
        {"force", "drive force F/F_c", "", 1.3, 1.05, 2.0, false, false, "F_c the notches' depinning force"},
        {"bits", "register length", "slots", 4, 2, 32, true, false, ""},
        {"shifts", "shifts", "", 3, 1, 10, true, false, ""},
        {"rest", "rest after a pulse", "ns", 5, 1, 20, false, false, ""},
        {"notch", "notch depth V₀", "k_B T", 40, 10, 100, false, false, "at 300 K"},
        {"damping", "damping α", "", 0.08, 0.03, 0.3, false, true, "Pt/Co/Ir's 0.08 (ch. 35)"},
        {"seed", "seed", "", 0, 0, 1000, true, false, "0: the check's pattern 1011 repeated; otherwise a random pattern"},
    };
    e.run = [](const Args& a) {
      sp::SkyrmionTrackParameters tpar;
      tpar.notch_depth = a("notch") * physis::units::si::boltzmann * 300, tpar.damping = a("damping");
      const sp::SkyrmionTrack tr(tpar);
      const auto& p = tr.parameters();
      const double Fc = tr.depinning_force(), F = a("force") * Fc, rest = a("rest") * 1e-9;
      const std::size_t bits = a.count("bits"), shifts = a.count("shifts");
      const std::uint64_t seed = a.count("seed");
      auto slots_after = [&](double tp, int k) {
        std::vector<sp::Skyrmion> one{{0, 0, true}};
        std::vector<int> out;
        for (int i = 0; i < k; i++) {
          tr.evolve(one, F, tp), tr.evolve(one, 0, rest);
          out.push_back(one[0].alive ? static_cast<int>(std::lround(one[0].x / p.slot)) : -1);
        }
        return out;
      };
      // the window on the check's grid of 5 ps, up to 4 ns
      double first = 0, last = 0;
      std::vector<double> scan_t, scan_s;
      for (int k = 1; k <= 800; k++) {
        const double tp = k * 5e-12;
        const auto o1 = slots_after(tp, 1);
        if (k % 4 == 0 || (o1[0] == 1)) scan_t.push_back(tp * 1e9), scan_s.push_back(o1[0]);
        bool ok = false;
        if (o1[0] == 1) {
          const auto o = slots_after(tp, 3);
          ok = o[0] == 1 && o[1] == 2 && o[2] == 3;
        }
        if (ok) {
          if (first == 0) first = tp;
          last = tp;
        } else if (first > 0 || o1[0] > 1 || o1[0] < 0) {
          break;
        }
      }
      const bool found = first > 0;
      const double tp = found ? 0.5 * (first + last) : 0.0;
      // the register
      calx::random::Stream z(seed, 0x736b79, 0, 0);
      std::vector<int> pattern(bits);
      const int check_pattern[4] = {1, 0, 1, 1};
      for (std::size_t k = 0; k < bits; k++) pattern[k] = seed == 0 ? check_pattern[k % 4] : (z.uniform() < 0.5 ? 1 : 0);
      std::vector<sp::Skyrmion> reg;
      for (std::size_t k = 0; k < bits; k++)
        if (pattern[k]) reg.push_back({static_cast<double>(k) * p.slot, 0, true});
      bool shifted = found;
      if (found) {
        for (std::size_t s = 0; s < shifts; s++) tr.evolve(reg, F, tp), tr.evolve(reg, 0, rest);
        std::size_t jj = 0;
        for (std::size_t k = 0; k < bits; k++)
          if (pattern[k]) shifted = shifted && reg[jj].alive && std::fabs(reg[jj].x - static_cast<double>(k + shifts) * p.slot) < p.slot / 20, jj++;
      }
      Field f;
      f.id = "register", f.title = "the register before (top) and after the shifts (bottom): a skyrmion in each lit slot", f.rows = 2, f.cols = bits + shifts;
      f.values.assign(2 * (bits + shifts), 0.0);
      for (std::size_t k = 0; k < bits; k++) f.values[k] = pattern[k];
      for (const auto& s : reg)
        if (s.alive) {
          const long slot = std::lround(s.x / p.slot);
          if (slot >= 0 && static_cast<std::size_t>(slot) < bits + shifts) f.values[(bits + shifts) + static_cast<std::size_t>(slot)] = 1;
        }
      // a free skyrmion at the same force
      std::vector<sp::Skyrmion> free{{0, 0, true}};
      const double t_free = 1e-9;
      tr.evolve(free, F, t_free, false, false);
      const double v_free = std::hypot(free[0].x, free[0].y) / t_free, v_along = free[0].x / t_free;
      const double J = tr.current_for_force(F);
      const double heat_slot = found ? tr.joule_energy_per_slot(J, tp) : 0.0;

      Result r;
      r.summary = found ? "Pulses of " + fixed(first * 1e9, 3) + "–" + fixed(last * 1e9, 3) + " ns move a skyrmion one slot; at " + fixed(tp * 1e9, 4) +
                              " ns the register " + (shifted ? "is" : "is not") + " shifted " + std::to_string(shifts) + " slots, at " + sig(heat_slot) + " J per slot."
                        : "No pulse up to 4 ns moves a skyrmion exactly one slot at each of three pulses.";
      r.values = {value("fc", "depinning force F_c", Fc, "N"), value("j", "current density", J, "A/m²"),
                  value("first", "window's shortest pulse", first * 1e9, "ns"), value("last", "window's longest pulse", last * 1e9, "ns"),
                  value("width", "window's width relative to its middle", found ? (last - first) / tp : 0.0),
                  value("heat", "Joule heat per slot per shift", heat_slot, "J", "ρ J² (w t_HM d) t_pulse"),
                  value("v_along", "free skyrmion's velocity along the track at F", v_along, "m/s", "F αD/(α²D² + G²): the Hall angle sends it sideways"),
                  value("v_free", "free skyrmion's speed at F", v_free, "m/s"), value("v_edge", "edge-guided speed F/(αD)", tr.edge_velocity(F), "m/s")};
      Series sc = series("scan", "slots moved by one pulse against its length", "pulse", "ns", scan_t, "slots", "", {"slots after one pulse"}, {scan_s});
      sc.kind = "steps";
      r.series.push_back(sc);
      r.fields.push_back(f);
      r.claims.push_back(claim("fert.shift", "A pulse of the right length shifts every skyrmion of a register by one slot", "Fert, Cros and Sampaio 2013",
                               shifted, found ? "the pattern after " + std::to_string(shifts) + " shifts, each to within d/20" : "no window found"));
      if (found) {
        r.claims.push_back(claim("ch35.shift-energy", "A shift costs 5–40 fJ per slot", "Huang 2026, ch. 35 (table, for SAF tracks)",
                                 heat_slot >= 5e-15 && heat_slot <= 40e-15, sig(heat_slot) + " J per slot at " + fixed(a("force"), 2) + " F_c"));
        r.claims.push_back(claim("ch35.shift-time", "A shift takes 0.2–2 ns", "Huang 2026, ch. 35 (table, for SAF tracks)", first >= 0.2e-9 && last <= 2e-9,
                                 "the window " + fixed(first * 1e9, 3) + "–" + fixed(last * 1e9, 3) + " ns"));
      } else {
        r.claims.push_back(undecided("ch35.shift-energy", "A shift costs 5–40 fJ per slot", "Huang 2026, ch. 35 (table, for SAF tracks)", "no shifting pulse found"));
      }
      // judged on the velocity along the track, as the family's README reads the cap; the speed itself is given beside it
      r.claims.push_back(claim("ch35.speed", "A free ferromagnetic skyrmion moves along its track below 50 m/s", "Huang 2026, ch. 35", v_along < 50,
                               fixed(v_along, 2) + " m/s along the track (a speed of " + fixed(v_free, 1) + " m/s at the Hall angle), against " +
                                   fixed(tr.edge_velocity(F), 1) + " m/s guided by the edge"));
      oh::Workload& w = r.workload;
      w.duration = tp + rest;
      w.samples_in = 1, w.bits_in = 1;    // a bit written at the write head per shift
      w.samples_out = 1, w.bits_out = 1;  // a bit read at the read head per shift
      if (found) w.core_energy = heat_slot * static_cast<double>(bits);  // the current flows under every slot of the register
      w.erased_bits = 1;                  // the bit shifted past the read head
      w.memory_bits = 2;
      // a digital register of the same length: one shift instruction, the register read and written
      w.digital_operations = 1;
      w.digital_memory_bits = 2.0 * static_cast<double>(bits);
      w.source = "spintronics.skyrmion-track, seed " + std::to_string(seed);
      r.limits = {"rigid skyrmions: no breathing, no deformation near the edge, no forces between them",
                  "no thermal hopping over the notches; retention rests on the declared depth"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
