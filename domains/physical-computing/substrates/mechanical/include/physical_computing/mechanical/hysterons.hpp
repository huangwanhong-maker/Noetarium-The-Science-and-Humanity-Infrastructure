// Hysterons: bistable mechanical elements as a memory and a counter (substrates/mechanical/README.md,
// simulator 1; monograph ch. 25, the non-volatile bistable cell and the counting of snap events, which the
// monograph assigns to a ratchet and which interacting hysterons do without one).
//
// The element. A bistable element has two linear branches, f = k(ε − s a), s ∈ {0, 1}, k its stiffness
// (N/m) and a the extension (m) by which branch 1 is shifted: a buckled beam or a snapping shell reduced to
// its two stable branches (Puglisi and Truskinovsky 2000). It leaves branch 0 when its force reaches
// f_up and branch 1 when its force falls to f_down < f_up. Driven quasistatically (slower than the
// snap), it is a hysteron in the sense of physis::statistical_mechanics (hysteresis.hpp).
//
// Elements in parallel under an imposed extension x all see x, so they do not interact: element i is a
// hysteron with thresholds x⁺ = f_up/k, x⁻ = f_down/k + a, and the force on the bank is
//
//   F(x) = (Σ k_i) x − Σ k_i a_i s_i,
//
// a linear spring less a Preisach output with weights k_i a_i (x⁺ > x⁻ needs f_up − f_down > k a). The bank therefore has return-point memory
// and congruent minor loops (Mayergoyz 1991): its state records the extensions at which the drive
// reversed, as the wiping-out rule leaves them, and nothing else of the history. The elastic energy
// returns, so a closed cycle that switches element i up and down dissipates the loop area
// a_i(f_up,i − f_down,i) − k_i a_i².
//
// Elements in series under an imposed total extension L carry one force,
// f = (L − Σ_j a_j s_j)/C, C = Σ 1/k_i, so that element i switches up at L = C f_up,i + Σ_{j≠i} a_j s_j
// and down at L = C f_down,i + a_i + Σ_{j≠i} a_j s_j: interacting hysterons with thresholds
// h⁺_i = C f_up,i, h⁻_i = C f_down,i + a_i and couplings c_ij = −a_j (a switch elsewhere unloads the
// element). Identical elements, N of them, snap one at a time and give the sawtooth force of Puglisi and
// Truskinovsky (2000). An element stays bistable in the chain only if f_up − f_down > a/C: otherwise the
// rest of the chain is too stiff to let its snap settle, and the chain is refused. A full cycle of N identical
// elements dissipates N a (f_up − f_down) − N a²/C.
//
// Counting. Interacting hysterons with couplings of both signs can respond to a repeated cycle of the
// drive with a sequence of states before they settle, so that the state after k cycles reads k (a
// counter), or with an orbit of period 2 (a toggle, counting cycles modulo 2) (van Hecke 2021; Keim and
// Paulsen 2021). Two such designs of three hysterons are declared here, found by a seeded random search
// over thresholds and couplings drawn uniformly (down in [−1, 0.5], width in [0.1, 1], couplings in
// [−0.6, 0.6], the bounds of the cycle at random) and rounded to four decimals; each keeps its behaviour
// under random perturbations of every parameter by 10⁻³ (measured in the check). No mechanical layout
// realising their couplings is constructed: they are designs in the hysteron model, not in steel.
//
// Limits. Quasistatic: no inertia, so no dynamic overshoot of a snap and no rate dependence; no thermal or
// mechanical noise; linear branches; avalanches resolved by the most-unstable-first rule; the element's
// thresholds are inputs, not derived from a beam's geometry; the counter's couplings are abstract.
// Checks: tests/check_hysterons.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

#include <physis/statistical_mechanics/hysteresis.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::mechanical {

namespace sm = physis::statistical_mechanics;

struct BistableElement {
  double stiffness = 1;  // k, N/m
  double shift = 0.1;    // a, m: branch 1 is shifted by a
  double f_up = 1;       // N: leaves branch 0 when its force reaches f_up
  double f_down = 0;     // N: leaves branch 1 when its force falls to f_down
};

inline void validate(const std::vector<BistableElement>& e) {
  if (e.empty()) throw std::invalid_argument("physical_computing::mechanical: at least one element");
  for (const auto& x : e)
    if (!(x.stiffness > 0) || !(x.shift > 0) || !(x.f_up > x.f_down))
      throw std::invalid_argument("physical_computing::mechanical: positive stiffness and shift, f_up > f_down");
}

// Elements side by side under one imposed extension x: a Preisach model in x.
class ParallelBank {
 public:
  explicit ParallelBank(std::vector<BistableElement> elements) : e_(std::move(elements)), model_(make(e_)) {}

  const std::vector<BistableElement>& elements() const { return e_; }
  const sm::Preisach& preisach() const { return model_; }
  const sm::TurningPoints& memory() const { return memory_; }
  double extension() const { return x_; }

  void drive(double x) {
    x_ = x;
    model_.drive(x);
    memory_.drive(x);
  }
  // F = (Σ k) x − Σ k a s, N.
  double force() const {
    double k = 0;
    for (const auto& x : e_) k += x.stiffness;
    return k * x_ - model_.output();
  }
  // The area of the loop of element i, J.
  double loop_area(std::size_t i) const {
    const auto& x = e_.at(i);
    return x.shift * (x.f_up - x.f_down) - x.stiffness * x.shift * x.shift;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "mechanical", d.substrate = "bistable elements in parallel (a Preisach memory)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"imposed extension", "m"}};
    d.outputs = {{"force", "N"}, {"elements' branches", "1"}};
    d.materials.materials = {{"thermoplastic polyurethane", "the bistable beams"}, {"steel", "the loading frame"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "two-branch bistable elements under displacement control (Puglisi and Truskinovsky 2000) as the Preisach model "
              "(physis::statistical_mechanics::Preisach; Mayergoyz 1991)";
    d.limits = {"quasistatic, no inertia", "no noise", "linear branches", "thresholds given, not derived from geometry"};
    return d;
  }

 private:
  static sm::Preisach make(const std::vector<BistableElement>& e) {
    validate(e);
    for (const auto& x : e)
      if (!(x.f_up - x.f_down > x.stiffness * x.shift))
        throw std::invalid_argument("physical_computing::mechanical::ParallelBank: an element alone needs f_up - f_down > k a");
    std::vector<sm::Hysteron> h;
    std::vector<double> w;
    for (const auto& x : e) {
      h.push_back({x.f_up / x.stiffness, x.f_down / x.stiffness + x.shift});
      w.push_back(x.stiffness * x.shift);
    }
    return sm::Preisach(h, w);
  }
  std::vector<BistableElement> e_;
  sm::Preisach model_;
  sm::TurningPoints memory_;
  double x_ = 0;
};

// Elements end to end under one imposed total extension L: interacting hysterons with c_ij = −a_j.
class SeriesChain {
 public:
  explicit SeriesChain(std::vector<BistableElement> elements) : e_(std::move(elements)), model_(make(e_)) {}

  const std::vector<BistableElement>& elements() const { return e_; }
  const sm::InteractingHysterons& hysterons() const { return model_; }
  sm::Bits state() const { return s_; }
  double extension() const { return L_; }
  double compliance() const {
    double c = 0;
    for (const auto& x : e_) c += 1 / x.stiffness;
    return c;
  }
  // f = (L − Σ a_j s_j)/C, N.
  double force(double L, sm::Bits s) const {
    double shift = 0;
    for (std::size_t j = 0; j < e_.size(); j++)
      if (sm::bit(s, j)) shift += e_[j].shift;
    return (L - shift) / compliance();
  }
  double force() const { return force(L_, s_); }

  // Starts at extension L with every element on branch 0 (which must be stable there).
  void reset(double L) {
    s_ = 0;
    L_ = L;
    if (model_.range(0).high <= L) throw std::invalid_argument("physical_computing::mechanical::SeriesChain: branch 0 unstable at the start");
  }
  // Moves the extension quasistatically to L; the snaps on the way, as (L, state after).
  std::vector<std::pair<double, sm::Bits>> drive(double L) {
    const auto r = model_.sweep(s_, L_, L);
    if (!r.state) throw std::runtime_error("physical_computing::mechanical::SeriesChain: an avalanche that never ends");
    s_ = *r.state;
    L_ = L;
    return r.events;
  }
  // ∮ f dL over the path L_from → L_to (quasistatic), exact between snaps (f is linear in L there), J.
  double work(double L_to) {
    const double L0 = L_;
    const sm::Bits s0 = s_;
    const auto ev = drive(L_to);
    double w = 0, at = L0;
    sm::Bits s = s0;
    for (const auto& [L, after] : ev) {
      w += 0.5 * (force(at, s) + force(L, s)) * (L - at);
      at = L;
      s = after;
    }
    w += 0.5 * (force(at, s) + force(L_to, s)) * (L_to - at);
    return w;
  }
  // Identical elements: the dissipation of a full cycle, N a (f_up − f_down) − N a²/C.
  double identical_cycle_dissipation() const {
    const auto& x = e_.front();
    const double N = static_cast<double>(e_.size());
    return N * x.shift * (x.f_up - x.f_down) - N * x.shift * x.shift / compliance();
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "mechanical", d.substrate = "bistable elements in series (interacting hysterons)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"imposed total extension", "m"}};
    d.outputs = {{"force", "N"}, {"elements' branches", "1"}};
    d.materials.materials = {{"thermoplastic polyurethane", "the bistable cells"}, {"steel", "the loading frame"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "a chain of two-branch bistable elements in a hard device (Puglisi and Truskinovsky 2000) as interacting hysterons "
              "with c_ij = -a_j (physis::statistical_mechanics::InteractingHysterons; van Hecke 2021)";
    d.limits = {"quasistatic, no inertia", "no noise", "linear branches", "most-unstable-first avalanches"};
    return d;
  }

 private:
  static sm::InteractingHysterons make(const std::vector<BistableElement>& e) {
    validate(e);
    if (e.size() > 63) throw std::invalid_argument("physical_computing::mechanical::SeriesChain: at most 63 elements");
    double C = 0;
    for (const auto& x : e) C += 1 / x.stiffness;
    std::vector<sm::Hysteron> h;
    std::vector<std::vector<double>> c(e.size(), std::vector<double>(e.size(), 0.0));
    for (std::size_t i = 0; i < e.size(); i++) {
      if (!(C * (e[i].f_up - e[i].f_down) > e[i].shift))
        throw std::invalid_argument("physical_computing::mechanical::SeriesChain: an element needs f_up - f_down > a/C to stay bistable in the chain");
      h.push_back({C * e[i].f_up, C * e[i].f_down + e[i].shift});
      for (std::size_t j = 0; j < e.size(); j++)
        if (j != i) c[i][j] = -e[j].shift;
    }
    return sm::InteractingHysterons(h, c);
  }
  std::vector<BistableElement> e_;
  sm::InteractingHysterons model_;
  sm::Bits s_ = 0;
  double L_ = 0;
};

// A design of interacting hysterons driven by cycles between two bounds of the field.
struct CyclicDesign {
  std::vector<sm::Hysteron> hysterons;
  std::vector<std::vector<double>> couplings;
  double low = 0, high = 0;  // the bounds of each cycle
  sm::InteractingHysterons model() const { return sm::InteractingHysterons(hysterons, couplings); }
  // The states at `low` after 0, 1, ..., cycles, from the state reached by coming from −∞ to `low`.
  std::vector<sm::Bits> run(std::size_t cycles) const {
    const auto m = model();
    const auto start = m.sweep(0, -1e9, low);
    if (!start.state) return {};
    return sm::cycle_states(m, *start.state, low, high, cycles);
  }
};

// A counter: states 000, 001, 100, 110 after 0, 1, 2, 3 cycles, then 110 for ever (bit i = hysteron i).
inline CyclicDesign three_cycle_counter() {
  return {{{-0.0112, -0.9173}, {-0.0969, -0.6846}, {-0.0594, -0.8084}},
          {{0, 0.0325, -0.3942}, {-0.4268, 0, 0.0447}, {-0.1018, -0.2543, 0}},
          -0.5493,
          0.0572};
}

// A toggle: 000, then 100 and 001 alternately, cycle after cycle: a period-2 orbit.
inline CyclicDesign period_two_toggle() {
  return {{{0.3616, -0.1849}, {1.1637, 0.4658}, {0.3739, -0.2760}},
          {{0, -0.4074, -0.2419}, {0.4126, 0, -0.1301}, {-0.4927, 0.4232, 0}},
          0.0302,
          0.8675};
}

}  // namespace physical_computing::mechanical
