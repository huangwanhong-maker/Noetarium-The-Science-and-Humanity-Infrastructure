// A neoclassical tearing mode in a tokamak, its detection by magnetic coils and the time left to act: the
// "disruption precursor co-computation" of *Emerging Computing for Climate Changes* (ch. 60, suite EC11).
//
// The model. The full width w of the m = 2, n = 1 magnetic island grows by the modified Rutherford equation
// dw/dt = k_R G(w) (physis::continuum::magnetohydrodynamics: Rutherford 1973; the bootstrap drive with Fitzpatrick's
// 1995 transport threshold; the regularised polarisation term), with
//   G(w) = Δ'₀ + a_bs w/(w² + w_d²) − a_pol w/(w⁴ + w_p⁴) [− a_cd/(w² + w_dep²) while current drive is on].
// The monograph's suite EC11 integrates this equation with k_R = 95 cm²/s, Δ'₀ = −0.25 cm⁻¹, a_bs = 5.4,
// w_d = 1.2 cm, a_pol = 0.40 cm² (its text says cm³, which would not give G in cm⁻¹), w_p = 0.8 cm, from a seed of
// 1.6 cm, detected at 4 cm and disrupting at a wall of 12 cm, and adds a linear term +c_lock w with
// c_lock = 0.38 cm⁻² ("locked-mode destabilisation"), which is not part of the modified Rutherford equation of the
// literature (La Haye 2006, Phys. Plasmas 13, 055501, reviews it): the terms of the standard form all fall at large w,
// so the island saturates; the added term grows without bound. ec11() builds either form, so that the two can be
// compared; added_linear holds c_lock (m⁻²), zero for the standard form.
//
// k_R = 1.22 η/μ₀ (Rutherford's coefficient): 95 cm²/s is η ≈ 9.8 × 10⁻⁹ Ω m, which the checks convert to the
// electron temperature at which Spitzer's parallel resistivity has that value (physis::continuum, lnΛ = 17).
//
// What is computed. The times to grow from the seed to the detection width and from there to the wall are the
// quadratures ∫ dw/(k_R G) (rutherford_time(), exact up to the adaptive Gauss–Kronrod error); their difference is
// the lead time a detector has. With a declared current-drive strength a_cd and deposition width w_dep, the island
// heals from any width below heal_width(), the smallest zero of the controlled bracket; a controller whose latency
// from detection to full drive is below latency_budget() (the time to grow from the detection width to that width)
// heals it, and one slower does not. This is the schedulability statement: a deadline set by the plasma's own law,
// against which a controller's latency is compared, with the plasma's drive and the controller's strength both
// declared. simulate() integrates the equation by RK4 with the drive switched on at a chosen latency after detection,
// and with the coils' signal (∝ w², normalised to 1 at the detection width) sampled with optional Gaussian noise from
// calx's keyed streams and detected when it stays above 1 for a declared number of samples.
//
// Limits: one island, no rotation, no locking to the wall or error fields, no coupling to other modes; the
// Rutherford regime only (w above the resistive layer, below the wall); the drive acts at once at full strength; the
// coils see w² without the vacuum's attenuation (a constant factor, absorbed in the threshold). Checks:
// tests/check_tearing_mode.cpp.
#pragma once

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include <calx/random/stream.hpp>
#include <physis/continuum/magnetohydrodynamics.hpp>
#include <physis/dynamics/flows.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::plasma {

struct TearingRun {
  std::vector<double> time, width;
  double detected = std::numeric_limits<double>::quiet_NaN();   // s
  double disrupted = std::numeric_limits<double>::quiet_NaN();  // s, when w reached the wall
  bool healed = false;                                          // w fell below a tenth of the seed
};

class TearingMode {
 public:
  physis::continuum::ModifiedRutherford mre;  // without its current drive: a_cd here is the declared strength
  double added_linear = 0;                    // the monograph's c_lock (m⁻²); 0 for the standard form
  double seed = 0, detection = 0, wall = 0;   // m

  // The monograph's EC11 parameters in SI; with_added_term adds its +c_lock w.
  static TearingMode ec11(bool with_added_term) {
    TearingMode t;
    t.mre.rate_coefficient = 95e-4;  // 95 cm²/s
    t.mre.delta0 = -25.0;            // −0.25 cm⁻¹
    t.mre.a_bs = 5.4, t.mre.w_d = 0.012;
    t.mre.a_pol = 0.40e-4, t.mre.w_p = 0.008;
    t.added_linear = with_added_term ? 3800.0 : 0.0;  // 0.38 cm⁻²
    t.seed = 0.016, t.detection = 0.04, t.wall = 0.12;
    return t;
  }

  double bracket(double w, bool drive_on = false) const {
    auto m = mre;
    if (!drive_on) m.a_cd = 0;
    return m.bracket(w) + added_linear * w;
  }
  double rate(double w, bool drive_on = false) const { return mre.rate_coefficient * bracket(w, drive_on); }

  double warning_time() const { return physis::continuum::rutherford_time([&](double w) { return rate(w); }, seed, detection); }
  double lead_time() const { return physis::continuum::rutherford_time([&](double w) { return rate(w); }, detection, wall); }

  std::vector<physis::continuum::IslandEquilibrium> equilibria(double w_hi = 1.0) const {
    return physis::continuum::rutherford_equilibria([&](double w) { return bracket(w); }, 1e-5, w_hi);
  }

  // The smallest positive zero of the controlled bracket: below it the driven island shrinks. NaN when the controlled
  // bracket is positive near zero (the drive cannot even hold a small island).
  double heal_width(double w_hi = 1.0) const {
    if (mre.a_cd == 0 || bracket(1e-6, true) >= 0) return std::numeric_limits<double>::quiet_NaN();
    const auto z = physis::continuum::rutherford_equilibria([&](double w) { return bracket(w, true); }, 1e-6, w_hi);
    return z.empty() ? std::numeric_limits<double>::infinity() : z.front().width;
  }

  // The longest latency from detection to full drive that still heals the island (0 if it cannot be healed from
  // the detection width, NaN if never).
  double latency_budget() const {
    const double h = heal_width();
    if (std::isnan(h)) return h;
    const double target = std::min(h, wall);
    if (target <= detection) return 0.0;
    return physis::continuum::rutherford_time([&](double w) { return rate(w); }, detection, target);
  }

  // RK4 at step dt to t_end; the drive switched on `latency` after detection (∞: never); the coils' signal sampled
  // every `sample` seconds with noise of standard deviation `noise` (0: none), detected after `persistence`
  // consecutive samples above 1.
  TearingRun simulate(double dt, double t_end, double latency = std::numeric_limits<double>::infinity(), double noise = 0, double sample = 1e-5,
                      int persistence = 1, std::uint64_t key = 0) const {
    TearingRun run;
    calx::random::Stream rng(key, 60, 1, 0);
    physis::dynamics::State x{seed};
    double t = 0, next_sample = 0;
    int above = 0;
    bool on = false;
    auto f = [&](double, const physis::dynamics::State& y, physis::dynamics::State& dy) { dy[0] = rate(std::max(y[0], 1e-6), on); };
    run.time.push_back(0), run.width.push_back(seed);
    while (t < t_end - 1e-15) {
      if (t >= next_sample - 1e-15) {
        const double y = (x[0] / detection) * (x[0] / detection) + (noise > 0 ? noise * rng.normal() : 0.0);
        above = y >= 1 ? above + 1 : 0;
        if (above >= persistence && std::isnan(run.detected)) run.detected = t;
        next_sample += sample;
      }
      if (!std::isnan(run.detected) && t >= run.detected + latency - 1e-15) on = true;
      physis::dynamics::rk4_step(f, t, x, std::min(dt, t_end - t));
      t += std::min(dt, t_end - t);
      run.time.push_back(t), run.width.push_back(x[0]);
      if (x[0] >= wall && std::isnan(run.disrupted)) {
        run.disrupted = t;
        break;
      }
      if (x[0] < 0.1 * seed) {
        run.healed = true;
        break;
      }
    }
    return run;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "plasma", d.substrate = "neoclassical tearing mode in a tokamak, read by magnetic coils";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::flow};
    d.inputs = {{"electron cyclotron current drive (on/off at declared strength)", "1"}};
    d.outputs = {{"island width", "m"}, {"coil signal (normalised to the detection width)", "1"}};
    d.time_scale = lead_time();
    d.materials.materials = {{"niobium", "Nb₃Sn or NbTi superconducting coils"}, {"helium", "cryogenic coolant"}, {"tungsten", "divertor and first wall"}, {"copper", "Mirnov coils and stabiliser"}};
    d.materials.hazards = {"tritium (radioactive) where deuterium–tritium is burnt", "neutron activation of structures", "a disruption's forces and runaway electrons"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.materials.operating_temperature = 4.5;
    d.materials.vacuum = true;
    d.model = "modified Rutherford equation (physis::continuum::magnetohydrodynamics), optionally with the monograph's added +c_lock w";
    d.limits = {"one island, no rotation or locking", "Rutherford regime only", "drive at once at full strength", "coils see w², attenuation absorbed in the threshold"};
    return d;
  }
};

}  // namespace physical_computing::plasma
