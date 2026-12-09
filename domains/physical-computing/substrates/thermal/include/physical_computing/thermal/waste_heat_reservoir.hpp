// A waste-heat reservoir: a lumped network of thermal nodes across a waste-heat stream and a sky-cooled sink, read by
// a linear readout (the monograph's ch17 §"Waste-Heat Physical Reservoir Computers", eq. ch17_whprc_ode), and the
// linear twin a claim of computation must beat (its Proposition "Anti-Readout-Illusion Volterra Attribution").
//
// The model (ch17, eq. ch17_whprc_ode). Node i has areal capacity C_i (J/(m² K)) and temperature T_i (K):
//
//   C_i dT_i/dt = −R_i(T_i) − Σ_j Φ_ij(T_i, T_j) + β_i u(t),
//
// with the sink R_i(T) = h_i (T − T_amb) + ε_i σ (T⁴ − T_sky⁴) (convection and grey radiation to the sky, W/m²), the
// input coupling β_i (W/m² per unit of input) and the bridges' fluxes Φ_ij = −Φ_ji. A bridge is either a plain
// conductor, Φ = g₀ Δ, or a bridge with negative differential thermal resistance (NDTR), Φ = g₀ Δ e^{−Δ²/(2w²)},
// Δ = T_i − T_j: its differential conductance a = g₀(1 − Δ²/w²) e^{−Δ²/(2w²)} is g₀ at Δ = 0 and falls to its least,
// −2g₀ e^{−3/2} ≈ −0.446 g₀, at |Δ| = √3 w. This flux law is a smooth stand-in chosen here: the monograph names NDTR
// bridges and gives no flux law for them (its "slope −1.47858" is EC1's phenomenological transistor, ch13).
//
// The echo-state theorem (ch17, Theorem "Echo-State Contractivity and NDTR Edge-of-Chaos Budget"). If at every node
// g_i(T) − 2 Σ_j a⁻_ij ≥ C_i μ > 0 on the domain visited, g_i = R_i′ and a⁻ = max(0, −a), then two trajectories
// driven alike contract as ‖T − T′‖_{C,1} ≤ e^{−μt} ‖T(0) − T′(0)‖_{C,1}, ‖v‖_{C,1} = Σ C_i |v_i|. The proof is sound
// (the conservation of Φ cancels every passive conductance in the column sums). For two equal nodes with linear sinks
// joined by one bridge the budget is sharp: the difference x = T₁ − T₂ obeys C ẋ = q − h x − 2Φ(x), which has
// several stable equilibria for some load q exactly when h + 2Φ′ < 0 somewhere, that is 2a⁻ > h.
//
// The linear twin. The same network linearised about its steady state T* under the mean input ū: C ė = −J e +
// β (u − ū), T = T* + e, with J the Jacobian of the right-hand side at T* (sinks g_i(T*_i), bridges a_ij(T*)). Its
// response is a first-order Volterra functional of the input, so its linear readout carries no quadratic kernel
// (the monograph's Proposition, part 1).
//
// Integration: classical Runge–Kutta of order four at a fixed step, the input held over each sample. Its error is
// O((λ_max Δt)⁴) per unit time, λ_max the largest rate (g + Σ conductances)/C, about 0.02 /s in the checks' network,
// so negligible at Δt = 2 s. No noise. Limits: lumped nodes (no diffusion within a node); the nodes hold sensible
// heat only (the latent delay lines of graded PCM capsules are the phase-change cell's, phase_change_cell.hpp);
// no thermosiphon advection and no VO₂ boundary gates; the NDTR law is a stand-in; one input channel. Checks:
// tests/check_waste_heat_reservoir.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/rectangular.hpp>

#include <physical_computing/runtime/backend.hpp>
#include <physical_computing/thermal/radiation.hpp>

namespace physical_computing::thermal {

struct ThermalBridge {
  enum class Kind { conductor, ndtr };
  std::size_t i = 0, j = 1;
  Kind kind = Kind::conductor;
  double g0 = 1;     // W/(m² K): the conductance at Δ = 0
  double width = 1;  // K: w of an NDTR bridge

  // Φ_ij(Δ) and dΦ/dΔ.
  double flux(double d) const { return kind == Kind::conductor ? g0 * d : g0 * d * std::exp(-0.5 * d * d / (width * width)); }
  double slope(double d) const {
    if (kind == Kind::conductor) return g0;
    const double r = d * d / (width * width);
    return g0 * (1 - r) * std::exp(-0.5 * r);
  }
  // The largest negative part of the slope, 2 g₀ e^{−3/2} for an NDTR bridge, 0 for a conductor.
  double worst_negative_slope() const { return kind == Kind::conductor ? 0.0 : 2 * g0 * std::exp(-1.5); }
};

class WasteHeatReservoir {
 public:
  struct Node {
    double capacity = 3400;    // C, J/(m² K)
    double convection = 8;     // h, W/(m² K)
    double emissivity = 0.9;   // ε toward the sky
    double coupling = 0;       // β, W/m² per unit of input
  };

  WasteHeatReservoir(std::vector<Node> nodes, std::vector<ThermalBridge> bridges, double T_ambient = 300, double T_sky = 280)
      : nodes_(std::move(nodes)), bridges_(std::move(bridges)), T_amb_(T_ambient), T_sky_(T_sky), T_(nodes_.size(), T_ambient) {
    if (nodes_.empty()) throw std::invalid_argument("WasteHeatReservoir: one node or more");
    for (const auto& n : nodes_)
      if (!(n.capacity > 0 && n.convection >= 0 && n.emissivity >= 0 && n.emissivity <= 1)) throw std::invalid_argument("WasteHeatReservoir: C > 0, h ≥ 0, ε in [0, 1]");
    for (const auto& b : bridges_)
      if (b.i >= nodes_.size() || b.j >= nodes_.size() || b.i == b.j || !(b.g0 > 0) || !(b.width > 0)) throw std::invalid_argument("WasteHeatReservoir: bridges join two distinct nodes, g₀ > 0, w > 0");
  }

  std::size_t size() const { return nodes_.size(); }
  const std::vector<Node>& nodes() const { return nodes_; }
  const std::vector<ThermalBridge>& bridges() const { return bridges_; }
  const std::vector<double>& state() const { return T_; }
  void set_state(std::vector<double> T) {
    if (T.size() != T_.size()) throw std::invalid_argument("WasteHeatReservoir::set_state: one temperature per node");
    T_ = std::move(T);
  }
  double time() const { return t_; }
  // Σ C_i T_i (J/m²), and the heat in through the inputs and out through the sinks since the start (J/m²), each
  // accumulated with the integrator's own weights, so that Σ C_i ΔT_i = in − out to rounding.
  double energy() const {
    double e = 0;
    for (std::size_t i = 0; i < T_.size(); i++) e += nodes_[i].capacity * T_[i];
    return e;
  }
  double heat_in() const { return in_; }
  double heat_out() const { return out_; }

  // R_i(T) and R_i′(T).
  double sink(std::size_t i, double T) const { return nodes_[i].convection * (T - T_amb_) + nodes_[i].emissivity * stefan_boltzmann() * (T * T * T * T - T_sky_ * T_sky_ * T_sky_ * T_sky_); }
  double sink_slope(std::size_t i, double T) const { return nodes_[i].convection + 4 * nodes_[i].emissivity * stefan_boltzmann() * T * T * T; }

  // dT/dt at T under the input u; with `in` and `out`, the total input and sink fluxes (W/m²).
  std::vector<double> rate(const std::vector<double>& T, double u, double* in = nullptr, double* out = nullptr) const {
    std::vector<double> q(T.size(), 0.0);
    double qi = 0, qo = 0;
    for (std::size_t i = 0; i < T.size(); i++) {
      const double s = sink(i, T[i]), b = nodes_[i].coupling * u;
      q[i] = b - s, qi += b, qo += s;
    }
    for (const auto& br : bridges_) {
      const double f = br.flux(T[br.i] - T[br.j]);
      q[br.i] -= f, q[br.j] += f;
    }
    for (std::size_t i = 0; i < T.size(); i++) q[i] /= nodes_[i].capacity;
    if (in) *in = qi;
    if (out) *out = qo;
    return q;
  }
  // The Jacobian of the heat fluxes, J_ij = −∂(C_i dT_i/dt)/∂T_j (W/(m² K)).
  calx::linalg::Matrix flux_jacobian(const std::vector<double>& T) const {
    calx::linalg::Matrix J(T.size());
    for (std::size_t i = 0; i < T.size(); i++) J(i, i) = sink_slope(i, T[i]);
    for (const auto& br : bridges_) {
      const double a = br.slope(T[br.i] - T[br.j]);
      J(br.i, br.i) += a, J(br.j, br.j) += a, J(br.i, br.j) -= a, J(br.j, br.i) -= a;
    }
    return J;
  }

  // One step of classical Runge–Kutta under the input u.
  void step(double u, double dt) {
    const std::size_t n = T_.size();
    double i1, o1, i2, o2, i3, o3, i4, o4;
    const auto k1 = rate(T_, u, &i1, &o1);
    std::vector<double> x(n);
    for (std::size_t i = 0; i < n; i++) x[i] = T_[i] + 0.5 * dt * k1[i];
    const auto k2 = rate(x, u, &i2, &o2);
    for (std::size_t i = 0; i < n; i++) x[i] = T_[i] + 0.5 * dt * k2[i];
    const auto k3 = rate(x, u, &i3, &o3);
    for (std::size_t i = 0; i < n; i++) x[i] = T_[i] + dt * k3[i];
    const auto k4 = rate(x, u, &i4, &o4);
    for (std::size_t i = 0; i < n; i++) T_[i] += dt / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
    in_ += dt / 6 * (i1 + 2 * i2 + 2 * i3 + i4), out_ += dt / 6 * (o1 + 2 * o2 + 2 * o3 + o4);
    t_ += dt;
  }
  // Holds u for `duration` in steps of at most dt.
  void hold(double u, double duration, double dt) {
    const auto steps = static_cast<std::size_t>(std::ceil(duration / dt - 1e-9));
    for (std::size_t k = 0; k < steps; k++) step(u, duration / static_cast<double>(steps));
  }

  // The steady state under a constant input: relaxation for `settle` seconds, then Newton's method on the fluxes.
  std::vector<double> steady_state(double u, double settle = 2e4, double dt = 2) const {
    WasteHeatReservoir r = *this;
    r.hold(u, settle, dt);
    std::vector<double> T = r.T_;
    for (int it = 0; it < 30; it++) {
      const auto q = rate(T, u);
      calx::linalg::Matrix b(T.size());
      double worst = 0;
      for (std::size_t i = 0; i < T.size(); i++) b(i, 0) = q[i] * nodes_[i].capacity, worst = std::fmax(worst, std::fabs(b(i, 0)));
      if (worst < 1e-12) break;
      const auto d = calx::linalg::solve(flux_jacobian(T), b);
      for (std::size_t i = 0; i < T.size(); i++) T[i] += d(i, 0);
    }
    return T;
  }

  // The echo-state margin of the theorem on the box [T_lo, T_hi]^N: min_i (min g_i − 2 Σ_j max a⁻_ij)/C_i (1/s);
  // the sink slope is least at T_lo, the NDTR bridges' negative part at most 2 g₀ e^{−3/2} (whatever the box).
  double echo_state_margin(double T_lo) const {
    std::vector<double> neg(nodes_.size(), 0.0);
    for (const auto& b : bridges_) neg[b.i] += b.worst_negative_slope(), neg[b.j] += b.worst_negative_slope();
    double mu = INFINITY;
    for (std::size_t i = 0; i < nodes_.size(); i++) mu = std::fmin(mu, (sink_slope(i, T_lo) - 2 * neg[i]) / nodes_[i].capacity);
    return mu;
  }

  // The node temperatures sampled at the end of each input sample of `period` seconds (rows: samples).
  calx::linalg::Rectangular drive(const std::vector<double>& u, double period, double dt) {
    calx::linalg::Rectangular X(u.size(), T_.size());
    for (std::size_t k = 0; k < u.size(); k++) {
      hold(u[k], period, dt);
      for (std::size_t i = 0; i < T_.size(); i++) X(k, i) = T_[i];
    }
    return X;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "waste-heat reservoir (lumped thermal network with NDTR bridges, sky-cooled)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"waste-heat flux fluctuation u", "W/m^2 per unit (scaled by β)"}};
    d.outputs.reserve(nodes_.size());
    for (std::size_t i = 0; i < nodes_.size(); i++) d.outputs.push_back({"node temperature", "K"});
    double slowest = 0;
    for (std::size_t i = 0; i < nodes_.size(); i++) slowest = std::fmax(slowest, nodes_[i].capacity / sink_slope(i, T_amb_));
    d.time_scale = slowest;
    d.materials.materials = {{"thermal masses (PCM laminate or ceramic)", "the nodes"},
                             {"a selective emitter toward the sky", "the sinks"},
                             {"bridges with negative differential thermal resistance", "the nonlinearity"}};
    d.model = "lumped nodes with convective and radiative sinks and NDTR bridges, RK4 (the monograph's ch17 eq. ch17_whprc_ode)";
    d.limits = {"lumped, sensible heat only", "the NDTR flux law is a stand-in chosen here", "no thermosiphon or VO2 gates", "no noise"};
    return d;
  }

 private:
  std::vector<Node> nodes_;
  std::vector<ThermalBridge> bridges_;
  double T_amb_, T_sky_;
  std::vector<double> T_;
  double t_ = 0, in_ = 0, out_ = 0;
};

// The linear twin: C ė = −J e + β (u − ū) about T* (the reservoir's steady state under ū), read as T* + e.
class LinearThermalTwin {
 public:
  LinearThermalTwin(const WasteHeatReservoir& r, double mean_input) : ubar_(mean_input), Tstar_(r.steady_state(mean_input)), J_(r.flux_jacobian(Tstar_)), e_(r.size(), 0.0) {
    for (const auto& n : r.nodes()) C_.push_back(n.capacity), beta_.push_back(n.coupling);
  }
  const std::vector<double>& operating_point() const { return Tstar_; }
  std::vector<double> state() const {
    std::vector<double> T(e_.size());
    for (std::size_t i = 0; i < e_.size(); i++) T[i] = Tstar_[i] + e_[i];
    return T;
  }
  void set_state(const std::vector<double>& T) {
    for (std::size_t i = 0; i < e_.size(); i++) e_[i] = T[i] - Tstar_[i];
  }
  std::vector<double> rate(const std::vector<double>& e, double u) const {
    std::vector<double> q(e.size(), 0.0);
    for (std::size_t i = 0; i < e.size(); i++) {
      double s = beta_[i] * (u - ubar_);
      for (std::size_t j = 0; j < e.size(); j++) s -= J_(i, j) * e[j];
      q[i] = s / C_[i];
    }
    return q;
  }
  void step(double u, double dt) {
    const std::size_t n = e_.size();
    const auto k1 = rate(e_, u);
    std::vector<double> x(n);
    for (std::size_t i = 0; i < n; i++) x[i] = e_[i] + 0.5 * dt * k1[i];
    const auto k2 = rate(x, u);
    for (std::size_t i = 0; i < n; i++) x[i] = e_[i] + 0.5 * dt * k2[i];
    const auto k3 = rate(x, u);
    for (std::size_t i = 0; i < n; i++) x[i] = e_[i] + dt * k3[i];
    const auto k4 = rate(x, u);
    for (std::size_t i = 0; i < n; i++) e_[i] += dt / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
  }
  void hold(double u, double duration, double dt) {
    const auto steps = static_cast<std::size_t>(std::ceil(duration / dt - 1e-9));
    for (std::size_t k = 0; k < steps; k++) step(u, duration / static_cast<double>(steps));
  }
  calx::linalg::Rectangular drive(const std::vector<double>& u, double period, double dt) {
    calx::linalg::Rectangular X(u.size(), e_.size());
    for (std::size_t k = 0; k < u.size(); k++) {
      hold(u[k], period, dt);
      for (std::size_t i = 0; i < e_.size(); i++) X(k, i) = Tstar_[i] + e_[i];
    }
    return X;
  }

 private:
  double ubar_;
  std::vector<double> Tstar_;
  calx::linalg::Matrix J_;
  std::vector<double> C_, beta_, e_;
};

}  // namespace physical_computing::thermal
