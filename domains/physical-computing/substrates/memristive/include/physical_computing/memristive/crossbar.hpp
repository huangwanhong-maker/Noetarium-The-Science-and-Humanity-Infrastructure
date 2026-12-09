#pragma once
// physical_computing::memristive: a crossbar of memristors, which multiplies a vector by a matrix in one step.
//
// The substrate. M wordlines (rows) cross N bitlines (columns); a memristor of conductance G_rc joins row r to
// column c. Voltages V_r on the rows and virtual grounds at the columns' ends give column currents
// I_c = Σ_r G_rc V_r by Ohm's and Kirchhoff's laws: a matrix–vector product computed where the matrix is stored.
//
// The model. The tile is a resistor network (the monograph's ch. 38, its definition of the crossbar operator with a
// parasitic wire graph): a wire segment of resistance r_w between neighbouring crosspoints on every line, the row
// driven at one end (single-sided) or both (dual-sided), the column held at virtual ground at one end or both. The
// network is solved exactly by physis's Kirchhoff solver (dense up to 128 crosspoints, conjugate gradients beyond);
// with r_w = 0 the product is the ideal Gᵀ V. Closed forms held beside it:
//   - the first-order IR drop of a uniform tile (all cells G, all rows V), relative to ‖G‖_∞ ‖V‖_∞ = M G V at the
//     worst column, derived here by summing the downstream currents through each segment:
//       single-sided:  ε₁ = r_w G [N(N + 1)/2 + (M + 1)(2M + 1)/6]      (the farthest column, c = N),
//       dual-sided:    ε₂ = (r_w G/2) [c(N + 1 − c) + (M + 1)(M + 2)/6], c = ⌊(N + 1)/2⌋,
//     for a square tile (N + 1)(5N + 1)/6 · r_w G and, for odd N, (N + 1)(5N + 7)/24 · r_w G;
//   - the sneak path of a selectorless read (one row driven, one column grounded, the other lines floating, no wire
//     resistance, every unselected cell G): G_eff = G_sel + [1/((N−1)G) + 1/((M−1)(N−1)G) + 1/((M−1)G)]⁻¹, since by
//     symmetry the floating rows share one potential and the floating columns another.
// Signed weights by a differential pair W = γ (G⁺ − G⁻), γ = W_max/(g_max − g_min). Stuck-at faults (the monograph's
// ch. 39): a cell stuck at g_max (SA1) or g_min (SA0) is neutralised when the healthy partner can be reprogrammed to
// realise W exactly; that is possible in four cases of sign (SA1 on G⁺ with W ≥ 0, SA1 on G⁻ with W ≤ 0, SA0 on G⁺
// with W ≤ 0, SA0 on G⁻ with W ≥ 0), so a single-branch fault on either branch with equal chance is absorbed with
// probability (1 + P(W = 0))/2 whatever the law of the sign: one half for weights with no atom at zero.
// Non-idealities, each switchable:
//   - cycle-to-cycle spread, ln G = ln G_nom + σ Z (the monograph's eq. for C2C scatter), applied per programming;
//   - drift G(t) = G(t₀)(t/t₀)^(−ν), ν per device ~ N(ν̄, σ_ν) (the monograph's power law), with
//     E[(t/t₀)^(−ν)] = exp(−ν̄ L + σ_ν² L²/2), L = ln(t/t₀), and ratiometric compensation by a reference column;
//   - Johnson noise at the virtual ground, σ_I² = 4 k_B T B Σ_r G_rc, B = 1/(2τ) for integration over τ;
//   - an ADC of b bits over ±I_FS, mid-tread, error ≤ LSB/2 in range;
//   - endurance by Weibull's law F(n) = 1 − exp[−(n/N₆₃)^k] (the monograph's ch. 39), N₆₃ scaled by the write energy
//     and an Arrhenius factor; a worn cell sticks at g_max with a declared probability, else at g_min.
// Defaults: g_max = 2.5 µS and r_w = 1.5 Ω are the monograph's ch. 39 design, the read window 20 ns its ch. 38 EC6
// operating point; g_min = g_max/10 is declared here, illustrative. Noise: calx keyed streams only.
// Limits: linear cells (no I–V nonlinearity, no selector), static conductances during a read, uniform wires, no
// capacitance (DC solution), no thermal crosstalk, no write disturb.
// Checks: tests/check_crossbar.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>
#include <physis/discretisation/kirchhoff.hpp>
#include <physis/units/constants.hpp>

#include "physical_computing/runtime/backend.hpp"

namespace physical_computing::memristive {

struct CrossbarParameters {
  std::size_t rows = 8, columns = 8;  // M wordlines (inputs), N bitlines (outputs)
  double g_min = 2.5e-7;              // S, declared (on/off ratio 10)
  double g_max = 2.5e-6;              // S, the monograph's ch. 39 design
  double wire_resistance = 1.5;       // r_w, Ω per segment, the monograph's ch. 39 design; 0 for ideal wires
  bool dual_sided = false;            // rows driven and columns grounded at both ends
  double temperature = 300;           // K, for Johnson noise
  double read_time = 20e-9;           // τ, s: the integration window of one read (the monograph's ch. 38 EC6 operating point)
  bool johnson_noise = false;
};

enum class Stuck { none, low, high };  // healthy, SA0 (g_min), SA1 (g_max)

struct ArrayRead {
  std::vector<double> currents;         // A, one per column, into the virtual grounds
  std::vector<double> driver_currents;  // A, one per row, out of the drivers
  double power = 0;                     // W dissipated in the cells and wires
};

class Crossbar {
 public:
  explicit Crossbar(CrossbarParameters p = {}) : p_(p) {
    if (p_.rows < 1 || p_.columns < 1 || !(p_.g_min > 0) || !(p_.g_max > p_.g_min) || !(p_.wire_resistance >= 0))
      throw std::invalid_argument("physical_computing::memristive::Crossbar: a non-empty tile, 0 < g_min < g_max, r_w ≥ 0");
    g_.assign(p_.rows * p_.columns, p_.g_min);
    stuck_.assign(g_.size(), Stuck::none);
  }
  const CrossbarParameters& parameters() const { return p_; }
  std::size_t rows() const { return p_.rows; }
  std::size_t columns() const { return p_.columns; }
  double conductance(std::size_t r, std::size_t c) const { return g_[r * p_.columns + c]; }
  Stuck stuck(std::size_t r, std::size_t c) const { return stuck_[r * p_.columns + c]; }
  void set_stuck(std::size_t r, std::size_t c, Stuck s) {
    stuck_[r * p_.columns + c] = s;
    if (s != Stuck::none) g_[r * p_.columns + c] = s == Stuck::high ? p_.g_max : p_.g_min;
  }
  // Programs a cell to g, clamped to [g_min, g_max]; a stuck cell keeps its value. Returns the value held.
  double program(std::size_t r, std::size_t c, double g) {
    const std::size_t k = r * p_.columns + c;
    if (stuck_[k] == Stuck::none) g_[k] = std::clamp(g, p_.g_min, p_.g_max);
    return g_[k];
  }
  // Sets a conductance with no clamp (for spread and drift, which may leave the programming window).
  void set_conductance(std::size_t r, std::size_t c, double g) {
    if (!(g > 0)) throw std::invalid_argument("physical_computing::memristive::Crossbar::set_conductance: a positive conductance");
    g_[r * p_.columns + c] = g;
  }

  // The ideal product I_c = Σ_r G_rc V_r.
  std::vector<double> ideal(std::span<const double> v) const {
    check_inputs(v);
    std::vector<double> out(p_.columns, 0.0);
    for (std::size_t r = 0; r < p_.rows; r++)
      for (std::size_t c = 0; c < p_.columns; c++) out[c] += g_[r * p_.columns + c] * v[r];
    return out;
  }

  // The exact DC solution of the tile with its wires.
  ArrayRead solve(std::span<const double> v) const {
    check_inputs(v);
    ArrayRead out;
    if (p_.wire_resistance == 0) {
      out.currents = ideal(v);
      out.driver_currents.assign(p_.rows, 0.0);
      for (std::size_t r = 0; r < p_.rows; r++)
        for (std::size_t c = 0; c < p_.columns; c++) {
          const double i = g_[r * p_.columns + c] * v[r];
          out.driver_currents[r] += i, out.power += i * v[r];
        }
      return out;
    }
    const std::size_t m = p_.rows, n = p_.columns, cells = m * n;
    const double gw = 1.0 / p_.wire_resistance;
    // Vertices: u(r,c) = r n + c; w(r,c) = cells + r n + c; drivers 2 cells + r; ground 2 cells + m.
    auto u = [&](std::size_t r, std::size_t c) { return r * n + c; };
    auto w = [&](std::size_t r, std::size_t c) { return cells + r * n + c; };
    const std::size_t ground = 2 * cells + m;
    physis::discretisation::ConductanceNetwork net;
    net.vertices = ground + 1;
    std::vector<std::vector<std::size_t>> driver_edges(m), ground_edges(n);
    for (std::size_t r = 0; r < m; r++) {
      driver_edges[r].push_back(net.add(2 * cells + r, u(r, 0), gw));
      for (std::size_t c = 0; c + 1 < n; c++) net.add(u(r, c), u(r, c + 1), gw);
      if (p_.dual_sided) driver_edges[r].push_back(net.add(2 * cells + r, u(r, n - 1), gw));
    }
    for (std::size_t c = 0; c < n; c++) {
      for (std::size_t r = 0; r + 1 < m; r++) net.add(w(r, c), w(r + 1, c), gw);
      ground_edges[c].push_back(net.add(w(m - 1, c), ground, gw));
      if (p_.dual_sided) ground_edges[c].push_back(net.add(w(0, c), ground, gw));
    }
    for (std::size_t r = 0; r < m; r++)
      for (std::size_t c = 0; c < n; c++) net.add(u(r, c), w(r, c), g_[r * n + c]);
    std::vector<std::pair<std::size_t, double>> fixed;
    for (std::size_t r = 0; r < m; r++) fixed.push_back({2 * cells + r, v[r]});
    fixed.push_back({ground, 0.0});
    const auto sol = physis::discretisation::solve_kirchhoff(net, fixed);
    out.currents.assign(n, 0.0), out.driver_currents.assign(m, 0.0);
    for (std::size_t c = 0; c < n; c++)
      for (auto k : ground_edges[c]) out.currents[c] += sol.flow[k];
    for (std::size_t r = 0; r < m; r++)
      for (auto k : driver_edges[r]) out.driver_currents[r] += sol.flow[k];
    out.power = sol.dissipation;
    return out;
  }

  // The relative ℓ∞ error of the wired tile against the ideal product, ‖I − Gᵀ V‖_∞ / (‖G‖_∞ ‖V‖_∞), with ‖G‖_∞ the
  // largest column sum (the operator's row sum, V ↦ I).
  double ir_error(std::span<const double> v) const {
    const auto exact = solve(v).currents;
    const auto ideal_i = ideal(v);
    double err = 0, gnorm = 0, vnorm = 0;
    for (std::size_t c = 0; c < p_.columns; c++) {
      err = std::max(err, std::abs(exact[c] - ideal_i[c]));
      double s = 0;
      for (std::size_t r = 0; r < p_.rows; r++) s += g_[r * p_.columns + c];
      gnorm = std::max(gnorm, s);
    }
    for (double x : v) vnorm = std::max(vnorm, std::abs(x));
    return err / (gnorm * vnorm);
  }

  // Applies cycle-to-cycle spread ln G ← ln G + σ Z to every healthy cell.
  void spread(double sigma, calx::random::Stream& rng) {
    for (std::size_t k = 0; k < g_.size(); k++)
      if (stuck_[k] == Stuck::none) g_[k] *= std::exp(sigma * rng.normal());
  }
  // Drift to time t from t0: G ← G (t/t0)^(−ν), ν ~ N(ν̄, σ_ν) per healthy cell; returns the exponents drawn.
  std::vector<double> drift(double t, double t0, double nu_mean, double nu_sd, calx::random::Stream& rng) {
    if (!(t >= t0) || !(t0 > 0)) throw std::invalid_argument("physical_computing::memristive::Crossbar::drift: t ≥ t0 > 0");
    std::vector<double> nus(g_.size(), 0.0);
    const double l = std::log(t / t0);
    for (std::size_t k = 0; k < g_.size(); k++)
      if (stuck_[k] == Stuck::none) nus[k] = nu_mean + nu_sd * rng.normal(), g_[k] *= std::exp(-nus[k] * l);
    return nus;
  }
  // Wears every healthy cell by n write cycles under Weibull's law (characteristic life n63, shape k); a cell whose
  // lifetime is spent sticks at g_max with probability p_high, else at g_min. Returns the number newly stuck.
  std::size_t wear(double n, double n63, double k, double p_high, calx::random::Stream& rng) {
    std::size_t count = 0;
    for (std::size_t i = 0; i < g_.size(); i++) {
      if (stuck_[i] != Stuck::none) continue;
      const double life = n63 * std::pow(rng.exponential(), 1.0 / k);  // inversion of F
      if (life <= n) {
        stuck_[i] = rng.uniform() < p_high ? Stuck::high : Stuck::low;
        g_[i] = stuck_[i] == Stuck::high ? p_.g_max : p_.g_min;
        count++;
      }
    }
    return count;
  }

  // The standard deviation of Johnson noise at column c's virtual ground over the read window.
  double johnson_sigma(std::size_t c) const {
    double s = 0;
    for (std::size_t r = 0; r < p_.rows; r++) s += g_[r * p_.columns + c];
    const double bandwidth = 1.0 / (2 * p_.read_time);
    return std::sqrt(4 * physis::units::si::boltzmann * p_.temperature * bandwidth * s);
  }

  // The first-order IR coefficient ε/(r_w G) of a uniform M × N tile at its worst column.
  static double ir_coefficient(std::size_t m, std::size_t n, bool dual) {
    const double M = static_cast<double>(m), N = static_cast<double>(n);
    if (!dual) return N * (N + 1) / 2 + (M + 1) * (2 * M + 1) / 6;
    const double c = std::floor((N + 1) / 2);
    return 0.5 * (c * (N + 1 - c) + (M + 1) * (M + 2) / 6);
  }
  // The monograph's ch. 38 bounds on the same quantity: single-sided N(N+1)/2 · 2/(1 − η), dual-sided N²/4 (square tile,
  // its leading order), η = N² r_w G_max.
  static double monograph_single_bound(std::size_t n, double eta) {
    const double N = static_cast<double>(n);
    return N * (N + 1) / 2 * 2 / (1 - eta);
  }
  static double monograph_dual_bound(std::size_t n) { return static_cast<double>(n) * static_cast<double>(n) / 4; }

  // The conductance seen by a selectorless read of one cell with the other lines floating (closed form, uniform G).
  static double sneak_conductance(std::size_t m, std::size_t n, double g, double g_selected) {
    if (m < 2 || n < 2) return g_selected;
    const double a = static_cast<double>(n - 1) * g, b = static_cast<double>((m - 1) * (n - 1)) * g, c = static_cast<double>(m - 1) * g;
    return g_selected + 1.0 / (1 / a + 1 / b + 1 / c);
  }
  // The same read solved exactly on this tile's conductances (no wire resistance): row r driven at 1 V, column c
  // grounded, every other line floating.
  double floating_read(std::size_t r, std::size_t c) const {
    physis::discretisation::ConductanceNetwork net;
    net.vertices = p_.rows + p_.columns;
    for (std::size_t i = 0; i < p_.rows; i++)
      for (std::size_t j = 0; j < p_.columns; j++) net.add(i, p_.rows + j, g_[i * p_.columns + j]);
    return physis::discretisation::effective_conductance(net, r, p_.rows + c);
  }

 private:
  void check_inputs(std::span<const double> v) const {
    if (v.size() != p_.rows) throw std::invalid_argument("physical_computing::memristive::Crossbar: one voltage per row");
  }
  CrossbarParameters p_;
  std::vector<double> g_;
  std::vector<Stuck> stuck_;
};

// A signed weight held by a differential pair.
struct PairState {
  double plus = 0, minus = 0;  // S
  bool exact = true;           // W realised exactly
};

// W = γ (G⁺ − G⁻): the healthy encoding, and the best realisable one when a branch is stuck (the partner reprogrammed
// to compensate; clamped, and flagged inexact, when the compensation leaves [g_min, g_max]).
inline PairState program_pair(double weight, double w_max, double g_min, double g_max, Stuck plus, Stuck minus) {
  if (!(w_max > 0) || std::abs(weight) > w_max * (1 + 1e-12))
    throw std::invalid_argument("physical_computing::memristive::program_pair: |W| ≤ W_max");
  const double inv_gamma = (g_max - g_min) / w_max, d = weight * inv_gamma;  // the target G⁺ − G⁻
  auto stuck_value = [&](Stuck s) { return s == Stuck::high ? g_max : g_min; };
  PairState out;
  if (plus == Stuck::none && minus == Stuck::none) {
    out.plus = g_min + std::max(d, 0.0), out.minus = g_min + std::max(-d, 0.0);
  } else if (plus != Stuck::none && minus != Stuck::none) {
    out.plus = stuck_value(plus), out.minus = stuck_value(minus);
    out.exact = out.plus - out.minus == d;
  } else if (plus != Stuck::none) {
    out.plus = stuck_value(plus);
    const double want = out.plus - d;
    out.minus = std::clamp(want, g_min, g_max), out.exact = want >= g_min && want <= g_max;
  } else {
    out.minus = stuck_value(minus);
    const double want = out.minus + d;
    out.plus = std::clamp(want, g_min, g_max), out.exact = want >= g_min && want <= g_max;
  }
  return out;
}

// The monograph's ch. 39 probability that a weight cannot be realised when each branch fails independently with
// probability p_f and half of the single-branch faults are absorbed: p_f (1 − p_f) + p_f² = p_f.
inline double hard_fault_probability(double p_f) { return p_f * (1 - p_f) + p_f * p_f; }

// Weibull endurance: the fraction failed after n cycles, the cycles at which a fraction p has failed, and the
// characteristic life scaled by write energy and temperature,
// N₆₃ = N_ref (E_w/E_ref)^(−γ_wear) exp[(E_deg/k_B)(1/T_peak − 1/T_ref)] (the monograph's ch. 39).
inline double weibull_failure(double n, double n63, double shape) { return 1 - std::exp(-std::pow(n / n63, shape)); }
inline double cycles_to_failure(double p, double n63, double shape) { return n63 * std::pow(-std::log1p(-p), 1.0 / shape); }
inline double characteristic_life(double n_ref, double write_energy, double reference_energy, double wear_exponent,
                                  double degradation_energy, double peak_temperature, double reference_temperature) {
  return n_ref * std::pow(write_energy / reference_energy, -wear_exponent) *
         std::exp(degradation_energy / physis::units::si::boltzmann * (1 / peak_temperature - 1 / reference_temperature));
}

// Drift: the factor (t/t₀)^(−ν), its mean over ν ~ N(ν̄, σ_ν²), and the monograph's thermally activated exponent
// ν(T) = ν₀ exp[−(E_dr/k_B)(1/T − 1/T₀)].
inline double drift_factor(double t, double t0, double nu) { return std::pow(t / t0, -nu); }
inline double mean_drift_factor(double t, double t0, double nu_mean, double nu_sd) {
  const double l = std::log(t / t0);
  return std::exp(-nu_mean * l + 0.5 * nu_sd * nu_sd * l * l);
}
inline double drift_exponent(double nu0, double activation_energy, double temperature, double reference_temperature) {
  return nu0 * std::exp(-activation_energy / physis::units::si::boltzmann * (1 / temperature - 1 / reference_temperature));
}

// An ADC of b bits over ±I_FS, mid-tread, saturating.
struct Adc {
  int bits = 8;
  double full_scale = 1e-6;  // A
  double lsb() const { return 2 * full_scale / std::ldexp(1.0, bits); }
  double quantise(double x) const {
    const double q = lsb();
    const double hi = (std::ldexp(1.0, bits - 1) - 1), lo = -std::ldexp(1.0, bits - 1);
    return q * std::clamp(std::round(x / q), lo, hi);
  }
};

// A tile as a backend: inputs are the row voltages, outputs the column currents (with Johnson noise if asked, and
// quantised if an ADC is set); energy accumulates as the dissipation times the time held.
class CrossbarBackend final : public runtime::Backend {
 public:
  explicit CrossbarBackend(Crossbar tile, int adc_bits = 0, double adc_full_scale = 0) : tile_(std::move(tile)) {
    if (adc_bits > 0) adc_ = Adc{adc_bits, adc_full_scale}, use_adc_ = true;
    out_.assign(tile_.columns(), 0.0);
  }
  Crossbar& tile() { return tile_; }
  double energy() const { return energy_; }
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "memristive", d.substrate = "memristor crossbar tile";
    d.accepts = {tasks::Kind::function};
    for (std::size_t r = 0; r < tile_.rows(); r++) d.inputs.push_back({"row voltage", "V"});
    for (std::size_t c = 0; c < tile_.columns(); c++) d.outputs.push_back({"column current", "A"});
    d.time_scale = tile_.parameters().read_time;
    d.materials.materials = {{"hafnium", "the switching layer, HfO2-x (declared)"}, {"tantalum", "TaOx alternative"},
                             {"copper", "wordlines and bitlines"}, {"tungsten", "vias and electrodes"}, {"silicon metal", "CMOS periphery"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "resistor network solved by physis's Kirchhoff solver; lognormal spread, power-law drift, Weibull endurance, Johnson noise";
    d.limits = {"linear cells", "no selector", "DC solution (no line capacitance)", "uniform wires", "no thermal crosstalk"};
    return d;
  }
  void reset(std::uint64_t seed) override { seed_ = seed, t_ = 0, energy_ = 0, rng_ = calx::random::Stream(seed, 0x4378, 0, 0); }
  void apply(std::span<const double> inputs, double duration) override {
    const auto sol = tile_.solve(inputs);
    for (std::size_t c = 0; c < tile_.columns(); c++) {
      double i = sol.currents[c];
      if (tile_.parameters().johnson_noise) i += tile_.johnson_sigma(c) * rng_.normal();
      out_[c] = use_adc_ ? adc_.quantise(i) : i;
    }
    energy_ += sol.power * duration, t_ += duration;
  }
  std::vector<double> read() const override { return out_; }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance pr;
    pr.kind = runtime::BackendKind::simulator, pr.family = "memristive", pr.substrate = "memristor crossbar tile";
    pr.model = "Kirchhoff network of the tile", pr.version = "0.1 (ADR 0076)", pr.seed = seed_;
    pr.conditions = {{"rows", static_cast<double>(tile_.rows())}, {"columns", static_cast<double>(tile_.columns())},
                     {"wire resistance (ohm)", tile_.parameters().wire_resistance}};
    return pr;
  }

 private:
  Crossbar tile_;
  Adc adc_;
  bool use_adc_ = false;
  std::vector<double> out_;
  double t_ = 0, energy_ = 0;
  std::uint64_t seed_ = 0;
  calx::random::Stream rng_{0, 0x4378, 0, 0};
};

}  // namespace physical_computing::memristive
