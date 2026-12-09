// A coherent Ising machine: a ring of degenerate optical parametric oscillators whose in-phase amplitudes c_i settle
// to the signs of an Ising state (substrates/photonics/README.md, simulator 3; the monograph's ch. 31,
// eq. ch31_cim_canonical and Theorem ch31_dopo_pitchfork).
//
// The model. The canonical amplitude equations of a measurement-feedback machine (Wang et al. 2013, the pump
// adiabatically eliminated; McMahon et al. 2016 for measurement feedback), in time scaled by the signal's decay rate:
//     dc_i/dt = (−1 + p(t) − c_i²) c_i + ξ Σ_j J_ij c̃_j + ξ h_i + √D η_i(t),
// with c̃_j = c_j + σ_m ν_j the homodyne measurement the feedback is computed from, p(t) the pump ramped linearly,
// D ∝ 1/N_sat the quantum noise (Euler–Maruyama, one step per round trip of the cavity) and the spins read as
// sgn(c_i). The Ising energy is H(σ) = −½ σᵀJσ − hᵀσ (eq. ch31_ising_hamiltonian), so the coupling favours
// configurations that H ranks low. The vacuum loses stability at p_th = 1 − ξ λ_max(J) (eq. ch31_p_threshold), the
// dominant eigenvector growing first.
//
// Chaotic amplitude control (Leleu et al. 2019; the monograph's eq. ch31_cac_system), switchable: each feedback is
// weighted by e_i with de_i/dt = −β (c_i² − a₀) e_i at a fixed pump, and the machine reports the best state it has
// read along the run. A fixed point with every e_i > 0 has |c_i| = √a₀ and σ_i h_i^eff > 0 for every i, so it is a
// strict local minimum of H whenever a₀ > p − 1 (cac_fixed_point() constructs it, checked).
//
// What the machine is compared with: exhaustive enumeration (ground states, for N ≤ 24), and a digital baseline of
// single-flip descent from random starts, given the same number of attempts.
//
// Energy (declared figures, CimDevice, from ch. 31's §ch31_wallplug_feedback_wall unless marked): per round trip,
// the pump's wall-plug power, the fixed overhead (oven, servo), the homodyne detection and converters, over the
// round trip τ_RT = max(τ_pipe, N/f_rep) (eq. ch31_cavity_bound), and the feedback's N² multiply–accumulates on an
// FPGA. wall_plug() places them at the boundaries of computer::WallPlugAccount.
//
// Limits: the in-phase quadrature only (the out-of-phase one is squeezed at rate 2p near the attractors, which the
// monograph's Theorem part 1 states, and is left out); no pump depletion beyond the cubic term; noise white and
// Gaussian; the feedback acts within one round trip; the energy's figures are declared, not measured.
//
// Checks: tests/check_coherent_ising.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/random/stream.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::photonics {

using Spins = std::vector<int>;

// The Ising model on a graph, its exhaustive enumeration and single-flip descent (provisional: to move to physis
// statistical_mechanics, which holds no Ising model on graphs yet).

// H(σ) = −½ σᵀJσ − hᵀσ.
inline double ising_energy(const calx::linalg::Matrix& J, std::span<const double> h, const Spins& s) {
  double e = 0;
  for (std::size_t i = 0; i < J.n; i++) {
    double f = 0;
    for (std::size_t j = 0; j < J.n; j++) f += J(i, j) * s[j];
    e -= 0.5 * s[i] * f + (h.empty() ? 0.0 : h[i] * s[i]);
  }
  return e;
}
// The local field of spin i: Σ_j J_ij σ_j + h_i. Flipping i changes H by 2σ_i times it.
inline double local_field(const calx::linalg::Matrix& J, std::span<const double> h, const Spins& s, std::size_t i) {
  double f = h.empty() ? 0.0 : h[i];
  for (std::size_t j = 0; j < J.n; j++) f += J(i, j) * s[j];
  return f;
}
inline bool strict_local_minimum(const calx::linalg::Matrix& J, std::span<const double> h, const Spins& s) {
  for (std::size_t i = 0; i < J.n; i++)
    if (!(s[i] * local_field(J, h, s, i) > 0)) return false;
  return true;
}

struct GroundStates {
  double energy = 0;
  std::vector<Spins> states;
  std::size_t local_minima = 0;  // strict local minima among all 2^N states
};
// Exhaustive enumeration in Gray-code order (one flip per state); N ≤ 24.
inline GroundStates brute_force(const calx::linalg::Matrix& J, std::span<const double> h = {}, double tolerance = 1e-9) {
  const std::size_t n = J.n;
  if (n == 0 || n > 24) throw std::invalid_argument("physical_computing::photonics::brute_force: 1 to 24 spins");
  Spins s(n, -1);
  double e = ising_energy(J, h, s);
  GroundStates g;
  g.energy = std::numeric_limits<double>::infinity();
  const std::uint64_t total = std::uint64_t{1} << n;
  for (std::uint64_t k = 0; k < total; k++) {
    if (k > 0) {
      const std::size_t i = static_cast<std::size_t>(__builtin_ctzll(k));
      e += 2 * s[i] * local_field(J, h, s, i);
      s[i] = -s[i];
    }
    if (e < g.energy - tolerance) g.energy = e, g.states.assign(1, s);
    else if (std::fabs(e - g.energy) <= tolerance) g.states.push_back(s);
    if (strict_local_minimum(J, h, s)) g.local_minima++;
  }
  return g;
}
// Single-flip descent: the flip that lowers H most, until none does. Returns the number of sweeps of N fields.
inline std::size_t greedy_descent(const calx::linalg::Matrix& J, std::span<const double> h, Spins& s) {
  std::size_t sweeps = 0;
  for (;;) {
    sweeps++;
    double best = 0;
    std::size_t at = J.n;
    for (std::size_t i = 0; i < J.n; i++) {
      const double d = 2 * s[i] * local_field(J, h, s, i);
      if (d < best) best = d, at = i;
    }
    if (at == J.n) return sweeps;
    s[at] = -s[at];
  }
}

struct CimParameters {
  double xi = 0.1;            // coupling ξ
  double p_start = 0.0, p_end = 1.5;  // the pump's linear ramp (a fixed pump for CAC: p_start)
  double duration = 50;       // in units of the signal's decay time
  double dt = 0.01;           // one round trip of the cavity, in the same unit
  double noise = 1e-4;        // D: the quantum noise's intensity, ∝ 1/N_sat (declared, N_sat ~ 10^4)
  double measurement_noise = 0;  // σ_m on each homodyne reading that feeds back
  double initial = 1e-3;      // standard deviation of the amplitudes at the start (near vacuum)
  bool cac = false;
  double cac_rate = 0.3;      // β of CAC
  double cac_target = 1.0;    // a₀
};

struct CimDevice {
  double pump_power = 1.0;          // W optical: declared within ch. 31's 0.5–2 W
  double pump_efficiency = 0.25;    // within ch. 31's 0.15–0.35
  double fixed_power = 10;          // W: oven, cavity servo: declared within ch. 31's 8–25 W
  double conversion_power = 5;      // W: homodyne detectors, ADC and DAC with driver: within ch. 31's 1–4 W + 2–8 W
  double fpga_energy_per_mac = 150e-12;  // J: ch. 31's lower figure, 15 W at 10^11 MAC/s, static power included
  double repetition_rate = 1e9;     // pulses per second
  double pipeline_latency = 1e-6;   // s: ADC, FPGA and DAC: declared
};

struct CimRun {
  Spins spins;          // the final state, or for CAC the best state read
  double energy = 0;    // its Ising energy
  std::vector<double> amplitudes;  // the final c
  std::size_t round_trips = 0;
};

class CoherentIsingMachine {
 public:
  CoherentIsingMachine(calx::linalg::Matrix J, std::vector<double> h = {}, CimParameters params = {}, CimDevice device = {})
      : J_(std::move(J)), h_(std::move(h)), p_(params), dev_(device) {
    for (std::size_t i = 0; i < J_.n; i++)
      for (std::size_t j = 0; j < J_.n; j++)
        if (J_(i, j) != J_(j, i) || (i == j && J_(i, i) != 0)) throw std::invalid_argument("physical_computing::photonics::CoherentIsingMachine: a symmetric coupling with zero diagonal");
    if (!h_.empty() && h_.size() != J_.n) throw std::invalid_argument("physical_computing::photonics::CoherentIsingMachine: one field per spin");
    const auto eig = calx::linalg::symmetric_eigen(J_);
    lambda_max_ = eig.values.back();
    leading_.resize(J_.n);
    for (std::size_t i = 0; i < J_.n; i++) leading_[i] = eig.vectors(i, J_.n - 1);
  }

  std::size_t spins() const { return J_.n; }
  double lambda_max() const { return lambda_max_; }
  const std::vector<double>& leading_eigenvector() const { return leading_; }
  // The vacuum's threshold p_th = 1 − ξ λ_max (eq. ch31_p_threshold).
  double threshold() const { return 1 - p_.xi * lambda_max_; }
  double pump(double t) const { return p_.cac ? p_.p_start : p_.p_start + (p_.p_end - p_.p_start) * std::min(1.0, t / p_.duration); }

  // One run from near vacuum, keyed by its seed.
  CimRun run(std::uint64_t seed) const {
    calx::random::Stream z(seed, 0xc1a, 1, 0);
    const std::size_t n = J_.n;
    std::vector<double> c(n), e(n, 1.0), m(n), dc(n);
    for (auto& v : c) v = p_.initial * z.normal();
    const auto steps = static_cast<std::size_t>(std::llround(p_.duration / p_.dt));
    const double sq = std::sqrt(p_.noise * p_.dt);
    CimRun best;
    best.energy = std::numeric_limits<double>::infinity();
    Spins s(n);
    for (std::size_t k = 0; k < steps; k++) {
      const double pk = pump(static_cast<double>(k) * p_.dt);
      for (std::size_t j = 0; j < n; j++) m[j] = c[j] + (p_.measurement_noise > 0 ? p_.measurement_noise * z.normal() : 0.0);
      for (std::size_t i = 0; i < n; i++) {
        double f = h_.empty() ? 0.0 : h_[i];
        for (std::size_t j = 0; j < n; j++) f += J_(i, j) * m[j];
        dc[i] = (-1 + pk - c[i] * c[i]) * c[i] + p_.xi * e[i] * f;
      }
      for (std::size_t i = 0; i < n; i++) {
        if (p_.cac) e[i] += p_.dt * (-p_.cac_rate * (c[i] * c[i] - p_.cac_target) * e[i]);
        c[i] += p_.dt * dc[i] + (p_.noise > 0 ? sq * z.normal() : 0.0);
      }
      if (p_.cac) {
        for (std::size_t i = 0; i < n; i++) s[i] = c[i] >= 0 ? 1 : -1;
        const double en = ising_energy(J_, h_, s);
        if (en < best.energy) best.energy = en, best.spins = s;
      }
    }
    if (!p_.cac) {
      for (std::size_t i = 0; i < n; i++) s[i] = c[i] >= 0 ? 1 : -1;
      best.spins = s, best.energy = ising_energy(J_, h_, s);
    }
    best.amplitudes = c, best.round_trips = steps;
    return best;
  }

  // The linear growth rate of |c| from near vacuum at a fixed pump, noiseless: tends to p − 1 + ξ λ_max. The Euler
  // map multiplies the leading mode by 1 + r dt per round trip, so r is read from the ratio of |c| at the end to |c|
  // halfway, which removes the initial overlap with the mode.
  double vacuum_growth_rate(double p, double duration, std::uint64_t seed) const {
    calx::random::Stream z(seed, 0xc1a, 2, 0);
    const std::size_t n = J_.n;
    std::vector<double> c(n), dc(n);
    for (auto& v : c) v = 1e-12 * z.normal();
    const auto steps = static_cast<std::size_t>(std::llround(duration / p_.dt));
    double half = 0;
    for (std::size_t k = 0; k < steps; k++) {
      if (k == steps / 2)
        for (double v : c) half += v * v;
      for (std::size_t i = 0; i < n; i++) {
        double f = 0;
        for (std::size_t j = 0; j < n; j++) f += J_(i, j) * c[j];
        dc[i] = (-1 + p - c[i] * c[i]) * c[i] + p_.xi * f;
      }
      for (std::size_t i = 0; i < n; i++) c[i] += p_.dt * dc[i];
    }
    double end = 0;
    for (double v : c) end += v * v;
    const double factor = std::pow(std::sqrt(end / half), 1.0 / static_cast<double>(steps - steps / 2));
    return (factor - 1) / p_.dt;
  }

  // The fixed point of CAC at a strict local minimum σ: c = √a₀ σ, e_i = (1 − p + a₀) √a₀ σ_i / (ξ h_i^eff), where
  // h^eff = J c + h. Returns e (every entry positive exactly when σ is a strict local minimum and a₀ > p − 1).
  std::vector<double> cac_fixed_point(const Spins& s) const {
    const std::size_t n = J_.n;
    const double a = std::sqrt(p_.cac_target), p = p_.p_start;
    std::vector<double> e(n);
    for (std::size_t i = 0; i < n; i++) {
      double f = h_.empty() ? 0.0 : h_[i];
      for (std::size_t j = 0; j < n; j++) f += J_(i, j) * a * s[j];
      e[i] = (1 - p + p_.cac_target) * a * s[i] / (p_.xi * f);
    }
    return e;
  }
  // The CAC drift at (c, e): both derivatives, for checking a fixed point.
  double cac_drift_norm(const std::vector<double>& c, const std::vector<double>& e) const {
    double s = 0;
    for (std::size_t i = 0; i < J_.n; i++) {
      double f = h_.empty() ? 0.0 : h_[i];
      for (std::size_t j = 0; j < J_.n; j++) f += J_(i, j) * c[j];
      const double dc = (-1 + p_.p_start - c[i] * c[i]) * c[i] + p_.xi * e[i] * f;
      const double de = -p_.cac_rate * (c[i] * c[i] - p_.cac_target) * e[i];
      s = std::max({s, std::fabs(dc), std::fabs(de)});
    }
    return s;
  }

  // --- energy ---
  double round_trip_time() const { return std::max(dev_.pipeline_latency, static_cast<double>(J_.n) / dev_.repetition_rate); }
  // The wall-plug account of `round_trips` round trips (runs × round trips per run).
  computer::WallPlugAccount wall_plug(double round_trips) const {
    using computer::Boundary;
    const double t = round_trip_time() * round_trips, n = static_cast<double>(J_.n);
    computer::WallPlugAccount a;
    a.add({"pump laser, wall plug", Boundary::core, dev_.pump_power / dev_.pump_efficiency * t, computer::Basis::declared, "ch. 31: 0.5-2 W optical at 15-35%"});
    a.add({"homodyne detection, ADC and DAC", Boundary::conversion, dev_.conversion_power * t, computer::Basis::declared, "ch. 31: 1-4 W ADC, 2-8 W DAC and driver"});
    a.add({"feedback J c on an FPGA", Boundary::memory_io, n * n * dev_.fpga_energy_per_mac * round_trips, computer::Basis::declared, "ch. 31: 15-40 W at 1e11 MAC/s"});
    a.add({"oven and cavity servo", Boundary::control, dev_.fixed_power * t, computer::Basis::declared, "ch. 31: 8-25 W"});
    a.add({"refrigeration", Boundary::cooling, 0.0, computer::Basis::declared, "room temperature; the oven is counted under control"});
    a.add({"pump drive", Boundary::drive, 0.0, computer::Basis::declared, "inside the pump's wall-plug efficiency"});
    a.add({"consumables", Boundary::consumables, 0.0, computer::Basis::declared, "none"});
    return a;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "photonics", d.substrate = p_.cac ? "coherent Ising machine with chaotic amplitude control" : "coherent Ising machine (measurement feedback)";
    d.accepts = {tasks::Kind::energy};
    d.inputs = {{"coupling matrix J and field h", "1"}};
    d.outputs = {{"spins", "1"}, {"Ising energy", "1"}};
    d.time_scale = round_trip_time() * p_.duration / p_.dt;
    d.power = dev_.pump_power / dev_.pump_efficiency + dev_.fixed_power + dev_.conversion_power;
    d.materials.materials = {{"lithium", "periodically poled lithium niobate"},
                             {"niobium", "periodically poled lithium niobate"},
                             {"silica", "the fibre cavity"},
                             {"silicon metal", "the FPGA and converters"},
                             {"gallium", "photodiodes (indium gallium arsenide)"},
                             {"arsenic", "photodiodes (indium gallium arsenide)"},
                             {"indium", "photodiodes and the pump's seed laser"}};
    d.materials.hazards = {"pulsed laser radiation at 1550 and 775 nm: an eye hazard by its class (IEC 60825-1)"};
    d.materials.operating_temperature = 293.15;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "canonical amplitude equations of degenerate optical parametric oscillators with measurement feedback (Wang et al. 2013; McMahon et al. 2016), CAC after Leleu et al. 2019";
    d.limits = {"in-phase quadrature only", "white Gaussian noise", "feedback within one round trip", "declared energy figures"};
    return d;
  }

 private:
  calx::linalg::Matrix J_;
  std::vector<double> h_;
  CimParameters p_;
  CimDevice dev_;
  double lambda_max_ = 0;
  std::vector<double> leading_;
};

// The runs needed for a success probability q at a per-run probability P: ⌈ln(1 − q)/ln(1 − P)⌉, at least 1.
inline double runs_to_success(double per_run, double target = 0.99) {
  if (per_run <= 0) return std::numeric_limits<double>::infinity();
  if (per_run >= 1) return 1;
  return std::max(1.0, std::ceil(std::log(1 - target) / std::log(1 - per_run)));
}

}  // namespace physical_computing::photonics
