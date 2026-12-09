// The snap-through latch: a bistable origami or curved-shell cell as a non-volatile bit, its switching energy
// under each way of loading it, Boolean gates of coupled cells and a three-phase clocked shift register
// (monograph ch. 25, the snap-through latch, its gates and its shift register; ch. 29, its thermodynamics;
// suite EC4, origami_snap_latch).
//
// The cell. Its soft coordinate q (dimensionless, the displacement being q L₀ at the length scale L₀) moves
// in the quartic double well U(q; F) = k₄q⁴/4 − k₂q²/2 − Fq (the Landau normal form of a pre-compressed arch
// or a bistable crease, the monograph's eq. for the canonical potential), with k₂, k₄ and F in newtons and
// energies U L₀ in joules, the monograph's convention. Closed forms (elementary): wells ±q_eq = ±√(k₂/k₄),
// barrier ΔU = k₂²/(4k₄); spinodals ±q_s = ±q_eq/√3 at the snap force F_c = (2/(3√3)) k₂^{3/2}/√k₄; a cell
// that snaps at F_c lands at 2q_s. Near the snap the barrier closes as (32√6/81) ΔU ε^{3/2}, ε = 1 − F/F_c.
//
// What a switch costs depends on how the cell is loaded, and the model gives it exactly:
//   - under a dead load raised quasistatically, the snap releases U(−q_s; F_c) − U(2q_s; F_c) = 3ΔU, which
//     damping dissipates whatever its size, and a full cycle of the load dissipates 6ΔU, the loop's area;
//   - through a spring of stiffness k_l whose far end is moved, the cell sees k₂ − k_l in place of k₂: it
//     dissipates 3(k₂ − k_l)²/(4k₄) per snap when k_l < k₂, and nothing in the quasistatic limit when
//     k_l ≥ k₂ (the cell is carried over its barrier and the energy returns);
//   - the monograph's switching energy E_sw = F_c q_eq L₀ (ch. 25) is half the product of the snap force and
//     the travel, not the work of any loading path of this model.
//
// Dynamics: m q̈ + γ q̇ + ∂U/∂q = F(t) (the monograph's Langevin equation without its noise here), by
// fourth-order Runge–Kutta. Retention: Kramers's rate at moderate to high friction (Kramers 1940; Hänggi,
// Talkner and Borkovec 1990, eq. 4.56), with the barrier ΔU L₀ and the curvatures in physical units.
//
// Networks. Cells coupled by links of stiffness J and sign σ (σ = −1 a rocker that inverts), each link
// counted once with energy (J/2)(q_i − σq_j)², with static biases h_i and clocked k₂,i(t) (ch. 25, the network
// energy): a link pushes cell i with Jσq_j and softens it to k₂ − ΣJ. The NAND gate clamps its inputs at
// ±q_eq and biases its output by h_Y = J₀q_eq; it evaluates its table from either prior state of the output
// exactly when J₀q_eq exceeds the softened snap force F_c(k₂ − 2J₀) (ch. 25). The shift register is a chain
// in three clock phases: each cell's k₂ is ramped down to −k_r (erased), up through zero to +k₂ (set, its
// upstream neighbour holding and its downstream neighbour erased) and held, so that a bit advances one cell
// per phase. Overdamped relaxation γq̇ = −∂U/∂q, by Runge–Kutta.
//
// Limits: one soft coordinate per cell (no shell or crease mechanics); linear links; no fatigue (ch. 29's
// methods are elsewhere); thermal noise only in the retention law; clamped inputs are ideal actuators; the
// clock's own drive and its losses are outside the cell's energy. Checks: tests/check_snap_latch.cpp.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <physical_computing/computer/cost.hpp>
#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::mechanical {

// ---- one cell --------------------------------------------------------------------------------------------------------------------

struct QuarticWell {
  double k2 = 4.2, k4 = 8.5;  // N (EC4's values)
  double length = 0.01;       // L₀, m (EC4's centimetre scale)

  double potential(double q, double F = 0) const { return 0.25 * k4 * q * q * q * q - 0.5 * k2 * q * q - F * q; }
  double slope(double q, double F = 0) const { return k4 * q * q * q - k2 * q - F; }
  double curvature(double q) const { return 3 * k4 * q * q - k2; }
  double well() const { return std::sqrt(k2 / k4); }
  double barrier() const { return k2 * k2 / (4 * k4); }
  double spinodal() const { return std::sqrt(k2 / (3 * k4)); }
  double snap_force() const { return 2 / (3 * std::sqrt(3.0)) * std::pow(k2, 1.5) / std::sqrt(k4); }
  double landing() const { return 2 * spinodal(); }

  // The real roots of k₄q³ − k₂q − F = 0, ascending (one or three).
  std::vector<double> equilibria(double F) const {
    const double p = -k2 / k4, r = -F / k4;  // q³ + p q + r = 0
    const double disc = -(4 * p * p * p + 27 * r * r);
    if (disc > 0) {
      const double m = 2 * std::sqrt(-p / 3);
      const double th = std::acos(3 * r / (p * m)) / 3;
      std::vector<double> q{m * std::cos(th), m * std::cos(th - 2 * std::numbers::pi / 3), m * std::cos(th - 4 * std::numbers::pi / 3)};
      std::sort(q.begin(), q.end());
      return q;
    }
    const double s = std::sqrt(r * r / 4 + p * p * p / 27);
    return {std::cbrt(-r / 2 + s) + std::cbrt(-r / 2 - s)};
  }
  // The barrier from the lower well over the saddle at load F (0 when the lower well is gone).
  double barrier_at(double F) const {
    const auto q = equilibria(F);
    return q.size() == 3 ? potential(q[1], F) - potential(q[0], F) : 0.0;
  }
  // The monograph's law near the snap: (32√6/81) ΔU ε^{3/2}.
  double barrier_law(double eps) const { return 32 * std::sqrt(6.0) / 81 * barrier() * std::pow(eps, 1.5); }

  // Energies in joules (× L₀).
  double dead_load_snap_dissipation() const { return 3 * barrier() * length; }
  double spring_snap_dissipation(double k_load) const {
    const double k = k2 - k_load;
    return k > 0 ? 0.75 * k * k / k4 * length : 0.0;
  }
  double monograph_switching_energy() const { return snap_force() * well() * length; }

  // Kramers's mean retention time (s) at temperature T for an effective mass m (kg) and friction γ (kg/s) of
  // the physical coordinate x = q L₀, at load F.
  double retention_time(double mass, double friction, double temperature, double F = 0) const {
    const auto q = equilibria(F);
    if (q.size() < 3) return 0;
    const double wa = std::sqrt(curvature(q[0]) / (length * mass));
    const double wb = std::sqrt(-curvature(q[1]) / (length * mass));
    const double g = friction / (2 * mass);
    // √(g² + ω_b²) − g written as ω_b² / (√(g² + ω_b²) + g), which does not cancel at high friction.
    const double rate = wa / (2 * std::numbers::pi * wb) * (wb * wb / (std::sqrt(g * g + wb * wb) + g)) *
                        std::exp(-barrier_at(F) * length / (1.380649e-23 * temperature));
    return 1 / rate;
  }
};

// The cell's motion m q̈ + γ q̇ + ∂U/∂q = F(t), and the work its load does.
class SnapLatch {
 public:
  SnapLatch(QuarticWell well, double mass, double damping) : w_(well), m_(mass), g_(damping) {
    if (!(mass > 0) || !(damping > 0)) throw std::invalid_argument("physical_computing::mechanical::SnapLatch: positive mass and damping");
    q_ = -w_.well();
  }
  const QuarticWell& well() const { return w_; }
  double position() const { return q_; }
  double velocity() const { return v_; }
  int bit() const { return q_ > 0 ? 1 : 0; }
  void set(double q, double v = 0) {
    q_ = q;
    v_ = v;
  }

  // One RK4 step under the dead load F (held over the step); returns the work F Δq (N, × L₀ for joules).
  double step_dead(double dt, double F) {
    auto acc = [&](double q, double v) { return (F - w_.slope(q) - g_ * v) / m_; };
    const double q0 = q_, v0 = v_;
    const double k1q = v0, k1v = acc(q0, v0);
    const double k2q = v0 + 0.5 * dt * k1v, k2v = acc(q0 + 0.5 * dt * k1q, v0 + 0.5 * dt * k1v);
    const double k3q = v0 + 0.5 * dt * k2v, k3v = acc(q0 + 0.5 * dt * k2q, v0 + 0.5 * dt * k2v);
    const double k4q = v0 + dt * k3v, k4v = acc(q0 + dt * k3q, v0 + dt * k3v);
    q_ += dt / 6 * (k1q + 2 * k2q + 2 * k3q + k4q);
    v_ += dt / 6 * (k1v + 2 * k2v + 2 * k3v + k4v);
    return F * (q_ - q0);
  }
  // One RK4 step with a spring k_l to a support at X (held over the step); the work the support does when it
  // then moves by dX is k_l (X − q) dX, returned for the caller's move.
  void step_spring(double dt, double k_load, double X) {
    auto acc = [&](double q, double v) { return (k_load * (X - q) - w_.slope(q) - g_ * v) / m_; };
    const double q0 = q_, v0 = v_;
    const double k1q = v0, k1v = acc(q0, v0);
    const double k2q = v0 + 0.5 * dt * k1v, k2v = acc(q0 + 0.5 * dt * k1q, v0 + 0.5 * dt * k1v);
    const double k3q = v0 + 0.5 * dt * k2v, k3v = acc(q0 + 0.5 * dt * k2q, v0 + 0.5 * dt * k2v);
    const double k4q = v0 + dt * k3v, k4v = acc(q0 + dt * k3q, v0 + dt * k3v);
    q_ += dt / 6 * (k1q + 2 * k2q + 2 * k3q + k4q);
    v_ += dt / 6 * (k1v + 2 * k2v + 2 * k3v + k4v);
  }

  // The work (J) of a dead load ramped linearly from F0 to F1 over `duration`, in `steps` steps.
  double ramp_dead(double F0, double F1, double duration, std::size_t steps) {
    double w = 0;
    const double dt = duration / steps;
    for (std::size_t k = 0; k < steps; k++) w += step_dead(dt, F0 + (F1 - F0) * (k + 0.5) / steps);
    return w * w_.length;
  }
  // The work (J) of a support moved linearly from X0 to X1 through a spring k_l.
  double ramp_spring(double k_load, double X0, double X1, double duration, std::size_t steps) {
    double w = 0;
    const double dt = duration / steps, dX = (X1 - X0) / steps;
    for (std::size_t k = 0; k < steps; k++) {
      const double X = X0 + dX * k;
      step_spring(dt, k_load, X + 0.5 * dX);
      w += k_load * (X + 0.5 * dX - q_) * dX;
    }
    return w * w_.length;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "mechanical", d.substrate = "snap-through latch (bistable origami or curved shell)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"load on the soft coordinate", "N"}};
    d.outputs = {{"fold coordinate q (displacement q L0)", "1"}, {"bit", "1"}};
    d.time_scale = std::sqrt(m_ / (2 * w_.k2));
    d.materials.materials = {{"polyethylene terephthalate", "the folded sheet"}, {"steel", "flexures at civil scale (ch. 29)"}};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "quartic double well with inertia and damping (Landau normal form; monograph ch. 25, EC4); Kramers retention";
    d.limits = {"one soft coordinate", "no fatigue", "no noise in the dynamics", "ideal loading device"};
    return d;
  }

 private:
  QuarticWell w_;
  double m_, g_;
  double q_ = 0, v_ = 0;
};

// ---- networks of cells -----------------------------------------------------------------------------------------------------------

struct Link {
  std::size_t i, j;
  double stiffness;  // J, N
  int sign;          // σ: +1 a push-pull flexure, −1 an inverting rocker
};

class CellNetwork {
 public:
  CellNetwork(QuarticWell well, std::size_t cells, double damping = 1.0)
      : w_(well), g_(damping), q_(cells, -well.well()), h_(cells, 0.0), clamped_(cells, false), k2_(cells, well.k2) {}

  std::size_t size() const { return q_.size(); }
  std::vector<double>& positions() { return q_; }
  const std::vector<double>& positions() const { return q_; }
  void link(Link l) { links_.push_back(l); }
  void bias(std::size_t i, double h) { h_.at(i) = h; }
  void clamp(std::size_t i, double q) {
    clamped_.at(i) = true;
    q_[i] = q;
  }
  void release(std::size_t i) { clamped_.at(i) = false; }
  void stiffness(std::size_t i, double k2) { k2_.at(i) = k2; }
  int bit(std::size_t i) const { return q_.at(i) > 0 ? 1 : 0; }

  // −∂U/∂q_i for every cell (0 on clamped cells).
  std::vector<double> forces(const std::vector<double>& q) const {
    std::vector<double> f(q.size());
    for (std::size_t i = 0; i < q.size(); i++) f[i] = -(w_.k4 * q[i] * q[i] * q[i] - k2_[i] * q[i]) + h_[i];
    for (const auto& l : links_) {
      const double stretch = q[l.i] - l.sign * q[l.j];
      f[l.i] -= l.stiffness * stretch;
      f[l.j] += l.stiffness * l.sign * stretch;
    }
    for (std::size_t i = 0; i < q.size(); i++)
      if (clamped_[i]) f[i] = 0;
    return f;
  }
  // U = Σ [k₄q⁴/4 − k₂,i q²/2 − h_i q] + Σ_links (J/2)(q_i − σq_j)² (N; × L₀ for joules).
  double energy() const {
    double u = 0;
    for (std::size_t i = 0; i < q_.size(); i++) u += 0.25 * w_.k4 * std::pow(q_[i], 4) - 0.5 * k2_[i] * q_[i] * q_[i] - h_[i] * q_[i];
    for (const auto& l : links_) u += 0.5 * l.stiffness * std::pow(q_[l.i] - l.sign * q_[l.j], 2);
    return u;
  }

  // Overdamped relaxation γq̇ = −∂U/∂q by RK4 for `duration`.
  void relax(double duration, double dt = 0.005) {
    const auto steps = static_cast<std::size_t>(std::ceil(duration / dt));
    const double h = duration / steps;
    const std::size_t n = q_.size();
    std::vector<double> x(n);
    for (std::size_t s = 0; s < steps; s++) {
      const auto k1 = forces(q_);
      for (std::size_t i = 0; i < n; i++) x[i] = q_[i] + 0.5 * h * k1[i] / g_;
      const auto k2 = forces(x);
      for (std::size_t i = 0; i < n; i++) x[i] = q_[i] + 0.5 * h * k2[i] / g_;
      const auto k3 = forces(x);
      for (std::size_t i = 0; i < n; i++) x[i] = q_[i] + h * k3[i] / g_;
      const auto k4 = forces(x);
      for (std::size_t i = 0; i < n; i++) q_[i] += h / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]) / g_;
    }
  }

  const QuarticWell& well() const { return w_; }

 private:
  QuarticWell w_;
  double g_;
  std::vector<double> q_, h_;
  std::vector<bool> clamped_;
  std::vector<double> k2_;
  std::vector<Link> links_;
};

// The two-input gate of ch. 25: inputs A, B (cells 0, 1) clamped at ±q_eq, output Y (cell 2) through rockers
// of stiffness J₀ and sign σ, with bias h_Y = bias_sign · J₀ q_eq. σ = −1 with +1 bias is NAND, with −1 bias
// NOR; σ = +1 with −1 bias is AND, with +1 bias OR.
class Gate {
 public:
  Gate(QuarticWell well, double J0, int sign, int bias_sign) : w_(well), J0_(J0), sign_(sign), bias_(bias_sign) {}
  int evaluate(int a, int b, int y_before) const {
    CellNetwork net(w_, 3);
    const double qe = w_.well();
    net.clamp(0, (2 * a - 1) * qe);
    net.clamp(1, (2 * b - 1) * qe);
    net.positions()[2] = (2 * y_before - 1) * qe;
    net.link({2, 0, J0_, sign_});
    net.link({2, 1, J0_, sign_});
    net.bias(2, bias_ * J0_ * qe);
    net.relax(60.0);
    return net.bit(2);
  }
  // Whether the table of f holds from both prior states of Y.
  bool realises(const std::function<int(int, int)>& f) const {
    for (int a = 0; a < 2; a++)
      for (int b = 0; b < 2; b++)
        for (int y = 0; y < 2; y++)
          if (evaluate(a, b, y) != f(a, b)) return false;
    return true;
  }
  // The coupling at which J₀ q_eq = F_c(k₂ − 2J₀): the gate's threshold (ch. 25's condition).
  static double threshold(const QuarticWell& w) {
    double lo = 0, hi = w.k2 / 2;
    for (int i = 0; i < 200; i++) {
      const double J = 0.5 * (lo + hi);
      QuarticWell soft = w;
      soft.k2 = w.k2 - 2 * J;
      if (J * w.well() > soft.snap_force()) hi = J;
      else lo = J;
    }
    return 0.5 * (lo + hi);
  }

 private:
  QuarticWell w_;
  double J0_;
  int sign_, bias_;
};

// The three-phase clocked shift register of ch. 25: cell 0 is the input, written by an actuator; cell i has
// phase i mod 3. Each slot of duration T/3: cells erasing ramp k₂ from +k₂ to −k_r in the first 30% of it,
// cells setting ramp k₂ from −k_r to +k₂ between 40% and 90% of it, cells holding keep +k₂.
class ShiftRegister {
 public:
  ShiftRegister(QuarticWell well, std::size_t cells, double J0, double reset_depth, double slot)
      : net_(well, cells), w_(well), kr_(reset_depth), slot_(slot) {
    for (std::size_t i = 1; i < cells; i++) net_.link({i, i - 1, J0, +1});
    for (std::size_t i = 0; i < cells; i++) net_.positions()[i] = 0;
  }
  CellNetwork& network() { return net_; }

  // k₂ of a cell of phase φ at fraction u of slot s.
  double clock(std::size_t phase, std::size_t slot, double u) const {
    const std::size_t role = (slot + 3 - phase % 3) % 3;  // 0 setting, 1 holding, 2 erasing
    auto ramp = [](double x) { return x <= 0 ? 0.0 : x >= 1 ? 1.0 : 0.5 - 0.5 * std::cos(std::numbers::pi * x); };
    const double up = w_.k2, down = -kr_;
    if (role == 1) return up;
    if (role == 2) return up + (down - up) * ramp(u / 0.3);
    return down + (up - down) * ramp((u - 0.4) / 0.5);
  }

  // Runs `slots` slots; `input(s)` gives the bit written into cell 0 when it sets in slot s; returns, for
  // each slot, the bits of every cell at the slot's end. Also accumulates the clock's work (N, × L₀).
  std::vector<std::vector<int>> run(std::size_t slots, const std::function<int(std::size_t)>& input, std::size_t substeps = 200) {
    std::vector<std::vector<int>> out;
    const std::size_t n = net_.size();
    std::vector<double> k(n);
    for (std::size_t s = 0; s < slots; s++) {
      for (std::size_t m = 0; m < substeps; m++) {
        const double u = (m + 0.5) / substeps;
        for (std::size_t i = 1; i < n; i++) {
          const double kn = clock(i, s, u);
          const double ko = clock(i, s, static_cast<double>(m) / substeps);
          work_ += -0.5 * net_.positions()[i] * net_.positions()[i] * (clock(i, s, (m + 1.0) / substeps) - ko);
          net_.stiffness(i, kn);
        }
        // The input cell: driven to its bit while it sets and holds, erased otherwise.
        const std::size_t role0 = s % 3;
        if (role0 == 0 && u > 0.4) net_.clamp(0, (2 * input(s / 3) - 1) * w_.well());
        else if (role0 == 1) net_.clamp(0, net_.positions()[0]);
        else net_.clamp(0, 0.0);
        net_.relax(slot_ / substeps, std::min(0.005, slot_ / substeps));
      }
      std::vector<int> bits(n);
      for (std::size_t i = 0; i < n; i++) bits[i] = net_.positions()[i] > 0 ? 1 : 0;
      out.push_back(bits);
    }
    return out;
  }
  double clock_work() const { return work_; }

 private:
  CellNetwork net_;
  QuarticWell w_;
  double kr_, slot_;
  double work_ = 0;
};

// ---- energy against a digital controller -----------------------------------------------------------------------------------------

// ch. 29's break-even event rate: an electrically driven latch (E_elec per event, supervisory power P_sup) beats
// a controller idling at P_idle with E_cmos per event below f = (P_idle − P_sup)/(E_elec − E_cmos).
inline double breakeven_rate(double P_idle, double P_sup, double E_elec, double E_cmos) {
  if (!(E_elec > E_cmos)) return INFINITY;
  return (P_idle - P_sup) / (E_elec - E_cmos);
}

// The wall-plug account of `events` switches over `seconds`, the latch driven electrically through an actuator
// of efficiency η (every snap's dissipation drawn from the wall), against a controller idling at P_idle and
// spending E_cmos per event. The latch's control (supervision) and the controller's sensing are declared by the
// caller; sources in the check.
struct LatchVersusController {
  computer::WallPlugAccount latch, controller;
};
inline LatchVersusController latch_versus_controller(const QuarticWell& w, double events, double seconds, double efficiency,
                                                     double P_sup, double P_idle, double E_cmos) {
  LatchVersusController r{computer::WallPlugAccount(1.0, 1.0), computer::WallPlugAccount(1.0, 1.0)};
  r.latch.add({"snaps (dead-load dissipation 3 dU L0 per event)", computer::Boundary::core, events * w.dead_load_snap_dissipation(),
               computer::Basis::derived, "the quartic latch"});
  r.latch.add({"actuator losses", computer::Boundary::drive, events * w.dead_load_snap_dissipation() * (1 / efficiency - 1),
               computer::Basis::declared, "efficiency declared by the caller"});
  r.latch.add({"supervision", computer::Boundary::control, P_sup * seconds, computer::Basis::declared, "declared"});
  for (auto b : {computer::Boundary::conversion, computer::Boundary::memory_io, computer::Boundary::cooling, computer::Boundary::consumables})
    r.latch.add({"none: a passive latch", b, 0.0, computer::Basis::derived, "the latch holds its bit at zero power"});
  r.controller.add({"switching", computer::Boundary::core, events * E_cmos, computer::Basis::declared, "declared"});
  r.controller.add({"idle", computer::Boundary::control, P_idle * seconds, computer::Basis::declared, "declared"});
  return r;
}

}  // namespace physical_computing::mechanical
