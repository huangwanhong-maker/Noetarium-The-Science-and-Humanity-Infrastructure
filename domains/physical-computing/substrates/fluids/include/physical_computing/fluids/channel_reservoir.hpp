// A channel of water as a reservoir: a flume driven by the water level at one end and read by gauges along it,
// beside its matched linear twin (substrates/fluids/README.md; _additions-monograph-fluids.md).
//
// The substrate. A straight channel of length L holds water of rest depth h₀. The input is the water level imposed
// at its upstream end, one value per sample (a sluice, a tide, a rainfall hydrograph); the signals are the surface
// elevations η = h − h₀ at the gauges, one per cell; a linear readout of them is fitted to a target (tyche's
// learning). The monograph's Saint-Venant wave reservoir (ch. 19, the sections on Saint-Venant reservoirs and on
// defeating the readout illusion; its EC2 benchmark, L = 10 m, 32 gauges, h₀ = 0.5 m, c_f = 0.45, a sample of
// 0.015 s) is the default.
//
// The model. The one-dimensional Saint-Venant equations with quadratic bed friction,
//   h_t + q_x = 0,   q_t + (q²/h + g h²/2)_x = −C_f u|u|,
// solved by physis's SaintVenant1D (finite volumes with the HLL flux, Heun's method, friction implicit), the level
// imposed at the left through the outgoing Riemann invariant, the right end open (a copy of the last cell, which
// lets a wave leave with a small reflection). By default the scheme is first order (piecewise-constant
// reconstruction), so that its only nonlinearities are the physical ones: advection, the pressure g h²/2, the drag
// and the wave speeds of the flux; a second-order scheme's slope limiter would add a numerical one.
//
// The linear twin. The same channel with its nonlinearity removed: η_t + q_x = 0, q_t + c₀² η_x = −r q, c₀² = g h₀,
// on the same cells, with the same flux linearised (the HLL flux with speeds ±c₀, the Godunov flux of the linear
// system), the same Heun step and sample, the same boundary conditions linearised (left: η = the level,
// q = q₁ + c₀ (η − η₁); right: open). Its drag r is matched by Lorentz's equivalent linearisation (Lorentz 1926,
// the Zuiderzee report): a linear drag dissipating the same mean power as C_f u|u| over a sinusoid of velocity
// amplitude U is r = (8/(3π)) C_f U/h₀, with U = √2 times the nonlinear channel's root-mean-square velocity over the
// run (matched_damping()). A caller may scan r as well, and should report the twin at its best (the check does).
//
// The baselines and the verdict: tyche::learning::compare() gives the held-out errors of the channel, the twin and a
// tapped delay line on the input, with the same split and penalty (the monograph's anti-readout-illusion rule).
//
// Noise: none (a deterministic flume; gauge noise is the caller's to add to the signals).
//
// Limits: one dimension, hydrostatic (no dispersion, so no undular bores or solitons), a uniform rectangular
// channel on a flat bed, a constant drag coefficient, an open end that reflects a little, first-order numerical
// diffusion (≈ c₀ dx/2) that shortens the memory, and gauges at every cell centre.
//
// Checks: substrates/fluids/tests/check_channel_reservoir.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include <calx/linalg/rectangular.hpp>

#include <physis/continuum/shallow_water.hpp>

#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

class ChannelReservoir final : public runtime::Backend {
 public:
  using Rectangular = calx::linalg::Rectangular;

  struct Parameters {
    double length = 10;            // L, m (EC2)
    double depth = 0.5;            // h₀, m (EC2)
    std::size_t cells = 32;        // gauges, one per cell (EC2)
    double friction = 0.45;        // C_f, dimensionless (EC2)
    double sample = 0.015;         // s between input values and readings (EC2)
    double gravity = standard_gravity;
    bool second_order = false;
    double cfl = 0.45;
  };

  ChannelReservoir() : ChannelReservoir(Parameters{}) {}
  explicit ChannelReservoir(Parameters p) : p_(p), sv_(options()) {
    if (!(p_.depth > 0) || !(p_.sample > 0) || p_.friction < 0) throw std::invalid_argument("physical_computing::fluids::ChannelReservoir: positive depth and sample, non-negative friction");
    reset(0);
  }

  const Parameters& parameters() const { return p_; }
  double wave_speed() const { return physis::continuum::shallow_wave_speed(p_.depth, p_.gravity); }
  double dx() const { return p_.length / static_cast<double>(p_.cells); }

  // Lorentz's equivalent linear drag for a velocity amplitude U.
  static double equivalent_damping(double drag_coefficient, double velocity_amplitude, double depth) {
    return 8 / (3 * std::numbers::pi) * drag_coefficient * velocity_amplitude / depth;
  }

  struct Run {
    Rectangular eta;            // rows: samples; columns: gauges (m)
    double velocity_rms = 0;    // over every gauge and sample, m/s
  };

  // The nonlinear channel from rest (or from the elevations `initial`), driven by one level per sample (m above h₀).
  Run run(std::span<const double> levels, const std::vector<double>& initial = {}) const {
    physis::continuum::SaintVenant1D sv(options());
    std::vector<double> h(p_.cells, p_.depth);
    if (!initial.empty()) {
      if (initial.size() != p_.cells) throw std::invalid_argument("physical_computing::fluids::ChannelReservoir::run: one initial elevation per cell");
      for (std::size_t i = 0; i < p_.cells; i++) h[i] += initial[i];
    }
    sv.set(h);
    Run r{Rectangular(levels.size(), p_.cells), 0};
    double s2 = 0;
    for (std::size_t k = 0; k < levels.size(); k++) {
      sv.set_left_value(p_.depth + levels[k]);
      sv.advance(p_.sample);
      for (std::size_t i = 0; i < p_.cells; i++) {
        r.eta(k, i) = sv.depth()[i] - p_.depth;
        s2 += sv.velocity(i) * sv.velocity(i);
      }
    }
    r.velocity_rms = levels.empty() ? 0.0 : std::sqrt(s2 / static_cast<double>(levels.size() * p_.cells));
    return r;
  }

  // The linear twin from rest (or from `initial`), with linear drag r (1/s), the same steps as the channel's.
  Rectangular run_linear(std::span<const double> levels, double damping, const std::vector<double>& initial = {}) const {
    if (damping < 0) throw std::invalid_argument("physical_computing::fluids::ChannelReservoir::run_linear: a non-negative drag");
    const std::size_t n = p_.cells;
    std::vector<double> eta(n, 0.0), q(n, 0.0);
    if (!initial.empty()) {
      if (initial.size() != n) throw std::invalid_argument("physical_computing::fluids::ChannelReservoir::run_linear: one initial elevation per cell");
      eta = initial;
    }
    const double c = wave_speed(), h = dx();
    const double dt_max = p_.cfl * h / c;
    const auto steps = static_cast<std::size_t>(std::ceil(p_.sample / dt_max - 1e-12));
    const double dt = p_.sample / static_cast<double>(steps);
    Rectangular out(levels.size(), n);
    std::vector<double> de(n), dq(n), e0(n), q0(n);
    for (std::size_t k = 0; k < levels.size(); k++) {
      for (std::size_t s = 0; s < steps; s++) {
        e0 = eta, q0 = q;
        linear_tendency(eta, q, levels[k], de, dq);
        for (std::size_t i = 0; i < n; i++) eta[i] = e0[i] + dt * de[i], q[i] = q0[i] + dt * dq[i];
        linear_tendency(eta, q, levels[k], de, dq);
        const double decay = std::exp(-damping * dt);
        for (std::size_t i = 0; i < n; i++) {
          eta[i] = 0.5 * (e0[i] + eta[i] + dt * de[i]);
          q[i] = 0.5 * (q0[i] + q[i] + dt * dq[i]) * decay;
        }
      }
      for (std::size_t i = 0; i < n; i++) out(k, i) = eta[i];
    }
    return out;
  }

  // The twin's drag matched to a run of the channel by Lorentz's linearisation, U = √2 u_rms.
  double matched_damping(std::span<const double> levels) const {
    return equivalent_damping(p_.friction, std::sqrt(2.0) * run(levels).velocity_rms, p_.depth);
  }

  // The Backend interface: one input, the upstream level (m above h₀); the readings, η at every gauge.
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "channel reservoir";
    d.accepts = {tasks::Kind::filter};
    d.inputs = {{"upstream water level above rest", "m"}};
    d.outputs = {{"surface elevation at each gauge", "m"}};
    d.time_scale = p_.length / wave_speed();
    d.materials.materials = {{"water", "the medium whose waves compute"}, {"concrete", "the channel (declared)"}};
    d.model = "the one-dimensional Saint-Venant equations with quadratic drag, by physis's SaintVenant1D (the monograph's ch. 19 and EC2)";
    d.limits = {"one dimension, hydrostatic: no dispersion", "flat bed, constant drag, an open end that reflects a little",
                "first-order numerical diffusion shortens the memory", "no gauge noise"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed;
    sv_ = physis::continuum::SaintVenant1D(options());
    sv_.set(std::vector<double>(p_.cells, p_.depth));
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::fluids::ChannelReservoir::apply: one input, the upstream level");
    sv_.set_left_value(p_.depth + inputs[0]);
    sv_.advance(duration);
  }
  std::vector<double> read() const override {
    std::vector<double> e(p_.cells);
    for (std::size_t i = 0; i < p_.cells; i++) e[i] = sv_.depth()[i] - p_.depth;
    return e;
  }
  double time() const override { return sv_.time(); }
  runtime::Provenance provenance() const override {
    auto pr = simulator_provenance("channel reservoir", describe().model, seed_);
    pr.conditions = {{"rest depth (m)", p_.depth}, {"drag coefficient", p_.friction}, {"sample (s)", p_.sample}};
    return pr;
  }

 private:
  physis::continuum::SaintVenant1D::Options options() const {
    physis::continuum::SaintVenant1D::Options o;
    o.cells = p_.cells, o.length = p_.length, o.gravity = p_.gravity, o.second_order = p_.second_order, o.cfl = p_.cfl;
    o.friction = physis::continuum::ShallowFriction::quadratic, o.friction_coefficient = p_.friction;
    o.left = physis::continuum::ShallowBoundary::level, o.right = physis::continuum::ShallowBoundary::open;
    return o;
  }

  // The linear twin's semi-discretisation: Godunov fluxes of (η, q) with speeds ±c₀.
  void linear_tendency(const std::vector<double>& eta, const std::vector<double>& q, double level, std::vector<double>& de, std::vector<double>& dq) const {
    const std::size_t n = p_.cells;
    const double c = wave_speed(), c2 = c * c, h = dx();
    auto flux = [&](double el, double ql, double er, double qr, double& fe, double& fq) {
      fe = 0.5 * (ql + qr) - 0.5 * c * (er - el);
      fq = 0.5 * c2 * (el + er) - 0.5 * c * (qr - ql);
    };
    const double eg = level, qg = q[0] + c * (level - eta[0]);  // left ghost: the level, with the outgoing invariant q − c η kept
    double fe_prev, fq_prev, fe, fq;
    flux(eg, qg, eta[0], q[0], fe_prev, fq_prev);
    for (std::size_t i = 0; i < n; i++) {
      if (i + 1 < n) flux(eta[i], q[i], eta[i + 1], q[i + 1], fe, fq);
      else flux(eta[i], q[i], eta[i], q[i], fe, fq);  // right: open
      de[i] = -(fe - fe_prev) / h;
      dq[i] = -(fq - fq_prev) / h;
      fe_prev = fe, fq_prev = fq;
    }
  }

  Parameters p_;
  physis::continuum::SaintVenant1D sv_;
  std::uint64_t seed_ = 0;
};

}  // namespace physical_computing::fluids
