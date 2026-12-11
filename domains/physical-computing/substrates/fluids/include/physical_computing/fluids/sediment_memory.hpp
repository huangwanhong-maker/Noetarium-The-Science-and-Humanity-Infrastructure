// A flow network that remembers in its walls: pipes of stone, mud and dust, after the three-timescale composite
// geography of the author's manuscript "Programming geography: fluid computing materials" (its §3: stone with a
// Deborah number De ≫ 1, a Shields-thresholded bed with De ~ 1, suspended dust with De ≪ 1).
//
// The network is a graph of tubes carrying a slow viscous flow: each tube of radius r and length ℓ has the
// Hagen–Poiseuille conductance g = π r⁴/(8 μ ℓ), the flows solve Kirchhoff's laws (physis's kirchhoff.hpp), and the
// wall shear stress of a tube carrying Q is τ_w = 4 μ |Q|/(π r³) = r |Δp|/(2ℓ). Three kinds of wall:
//
// - Stone: r fixed (De → ∞).
// - Mud: a cohesive wall eroded where the shear exceeds a critical stress, at the excess-shear rate of
//   Partheniades (1965, J. Hydraulics Division ASCE 91; written from memory), E = M (τ_w/τ_c − 1) kg m⁻² s⁻¹ for
//   τ_w > τ_c and nothing below, so that dr/dt = (M/(ρ_bed τ_c)) (τ_w − τ_c)₊ (no deposition: a mud wall only
//   opens). Two closed forms follow and are checked. A tube held at a flow Q opens until its shear falls to τ_c,
//   r* = (4 μ Q/(π τ_c))^{1/3}, and stops: a peak-hold memory of the largest flow it has carried. A tube held at a
//   pressure difference Δp has τ_w = r Δp/(2ℓ), which grows as it opens: above r_c = 2ℓτ_c/Δp it runs away,
//   r(t) = r_c + (r₀ − r_c) e^{κ Δp t/(2ℓ)} with κ = M/(ρ_bed τ_c). Below τ_c nothing moves at all: a read whose
//   shear stays below the threshold leaves the program exactly as it was (the manuscript's non-destructive read,
//   its Theorem on the Shields-thresholded margin, part (b)). A write is therefore addressed: a program of
//   conductances g_ij ∝ Q_ij^{4/3} is written tube by tube at the flows Q_ij. An unaddressed write through tubes in
//   parallel from a source of fixed flow is a competition: all open at first, the widest carrying the most shear
//   opens furthest and draws flow from the others, which freeze below τ_c; it stops when its own shear falls to τ_c
//   (a check; the losers keep a share of the flow, which the check prints).
// - Dust: a deposit of thickness δ on the wall (effective radius r − δ) that settles and is resuspended quickly,
//   relaxing to a deposit set by the shear, τ_d dδ/dt = δ_eq(τ_w) − δ with δ_eq = δ_max (1 − τ_w/τ_s)₊ (a
//   first-order relaxer, declared). Driven at the flow's angular frequency ω it follows with amplitude
//   1/√(1 + De²), De = ω τ_d: the manuscript's responsiveness R(De). Its memory M(De) = De/√(1 + De²) and the
//   single-material ceiling min(R, M) ≤ 1/√2 are the identity R² + M² = 1 of a first-order relaxer; the composite's
//   min(R(De_fast), M(De_slow)) is arithmetic and needs no simulation.
//
// The integrator is the classical Runge–Kutta method on the radii (and deposits), Kirchhoff's flows re-solved at
// every stage; the step is the caller's.
//
// Declared values (illustrative; each a typical figure, not a measurement): water at 20 °C (fluid.hpp);
// τ_c = 0.1 Pa and M = 10⁻⁴ kg m⁻² s⁻¹ for a soft cohesive bed, ρ_bed = 1500 kg/m³; τ_s = 0.5 Pa and
// τ_d = 1 s for the dust. Limits: laminar Poiseuille flow in straight tubes (the Reynolds number is reported, the
// flow is not checked against it); a mud wall erodes uniformly along its tube; no deposition in mud, no
// consolidation or swelling; the dust's law is a declared relaxer. The general part (a network whose conductances
// change by a thresholded, non-decaying law) is provisional: to move to physis beside
// discretisation/adaptive_networks.hpp. Checks: tests/check_sediment_memory.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include <physis/discretisation/kirchhoff.hpp>

#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

enum class Wall { stone, mud, dust };

struct SedimentTube {
  std::size_t a = 0, b = 0;
  double length = 0.1;   // m
  double radius = 1e-3;  // m (the wall; dust narrows it by its deposit)
  Wall wall = Wall::stone;
  double deposit = 0;    // δ, m (dust only)
};

struct SedimentMemoryOptions {
  double viscosity = Fluid::water().density * Fluid::water().kinematic_viscosity;  // μ, Pa s
  double critical_shear = 0.1;      // τ_c, Pa (declared)
  double erosion_rate = 1e-4;       // M, kg m⁻² s⁻¹ at τ_w = 2 τ_c (declared)
  double bed_density = 1500;        // ρ_bed, kg/m³ (declared)
  double dust_time = 1.0;           // τ_d, s (declared)
  double dust_max = 1e-4;           // δ_max, m (declared)
  double dust_shear = 0.5;          // τ_s, Pa (declared)
};

class SedimentMemory {
 public:
  using Vector = std::vector<double>;
  using Fixed = std::vector<std::pair<std::size_t, double>>;

  SedimentMemory(const SedimentMemoryOptions& o, std::size_t vertices, std::vector<SedimentTube> tubes) : o_(o), n_(vertices), tubes_(std::move(tubes)) {
    if (!(o.viscosity > 0) || !(o.critical_shear >= 0) || !(o.erosion_rate >= 0) || !(o.bed_density > 0) || !(o.dust_time > 0))
      throw std::invalid_argument("physical_computing::fluids::SedimentMemory: positive viscosity, bed density and dust time");
    for (const auto& t : tubes_)
      if (t.a >= n_ || t.b >= n_ || !(t.length > 0) || !(t.radius > t.deposit) || t.deposit < 0)
        throw std::invalid_argument("physical_computing::fluids::SedimentMemory: tubes between vertices, with positive length and open bore");
  }

  const std::vector<SedimentTube>& tubes() const { return tubes_; }
  std::vector<SedimentTube>& tubes() { return tubes_; }
  const SedimentMemoryOptions& options() const { return o_; }

  double bore(const SedimentTube& t) const { return t.radius - t.deposit; }
  double conductance(const SedimentTube& t) const {
    const double r = bore(t);
    return 3.14159265358979323846 * r * r * r * r / (8 * o_.viscosity * t.length);
  }
  double wall_shear(const SedimentTube& t, double Q) const {
    const double r = bore(t);
    return 4 * o_.viscosity * std::abs(Q) / (3.14159265358979323846 * r * r * r);
  }
  // κ = M/(ρ_bed τ_c), so that dr/dt = κ (τ_w − τ_c)₊; with τ_c = 0 (an unthresholded wall) κ = M/(ρ_bed · 1 Pa).
  double erodibility() const { return o_.erosion_rate / (o_.bed_density * (o_.critical_shear > 0 ? o_.critical_shear : 1.0)); }

  // Kirchhoff's flows under fixed pressures (vertex, Pa) and injections (m³/s per vertex).
  physis::discretisation::KirchhoffSolution flows(const Fixed& pressures, const Vector& injection = {}) const {
    physis::discretisation::ConductanceNetwork net;
    net.vertices = n_;
    for (const auto& t : tubes_) net.add(t.a, t.b, conductance(t));
    return physis::discretisation::solve_kirchhoff(net, pressures, injection);
  }

  // The rates of the radii and deposits under given flows.
  void rates(const Vector& Q, Vector& dr, Vector& dd) const {
    dr.assign(tubes_.size(), 0.0), dd.assign(tubes_.size(), 0.0);
    for (std::size_t k = 0; k < tubes_.size(); k++) {
      const auto& t = tubes_[k];
      const double tau = wall_shear(t, Q[k]);
      if (t.wall == Wall::mud) dr[k] = erodibility() * std::max(0.0, tau - o_.critical_shear);
      if (t.wall == Wall::dust) dd[k] = (o_.dust_max * std::max(0.0, 1 - tau / o_.dust_shear) - t.deposit) / o_.dust_time;
    }
  }

  // One Runge–Kutta step of length h under fixed pressures and injections (re-solved at every stage).
  void step(double h, const Fixed& pressures, const Vector& injection = {}) {
    stage_step(h, [&] { return flows(pressures, injection).flow; });
  }
  // One step with every tube's flow imposed (an addressed write: each tube driven alone at its own flow).
  void step_imposed(double h, const Vector& Q) {
    stage_step(h, [&] { return Q; });
  }

  // The read: outflow at each `outputs` vertex (held at 0 Pa) for pressures at the `inputs`, the network unchanged.
  Vector read(const std::vector<std::size_t>& inputs, const Vector& pressures, const std::vector<std::size_t>& outputs) const {
    Fixed fixed;
    for (std::size_t k = 0; k < inputs.size(); k++) fixed.push_back({inputs[k], pressures[k]});
    for (std::size_t v : outputs) fixed.push_back({v, 0.0});
    physis::discretisation::ConductanceNetwork net;
    net.vertices = n_;
    for (const auto& t : tubes_) net.add(t.a, t.b, conductance(t));
    const auto sol = physis::discretisation::solve_kirchhoff(net, fixed);
    const auto div = physis::discretisation::divergence(net, sol.flow);
    Vector out;
    for (std::size_t v : outputs) out.push_back(-div[v]);  // what leaves the network there
    return out;
  }
  // The largest wall shear of a read (to keep reads below τ_c).
  double max_shear(const Fixed& pressures, const Vector& injection = {}) const {
    const auto Q = flows(pressures, injection).flow;
    double m = 0;
    for (std::size_t k = 0; k < tubes_.size(); k++) m = std::max(m, wall_shear(tubes_[k], Q[k]));
    return m;
  }

  // The radius at which a mud tube held at flow Q stops opening: (4 μ Q/(π τ_c))^{1/3}.
  double peak_radius(double Q) const { return std::cbrt(4 * o_.viscosity * std::abs(Q) / (3.14159265358979323846 * o_.critical_shear)); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "flow network with stone, mud and dust walls (a memory written by flow)";
    d.accepts = {tasks::Kind::flow, tasks::Kind::function};
    d.inputs = {{"write flows (one per tube, addressed)", "m³/s"}, {"read pressures", "Pa"}};
    d.outputs = {{"outflows", "m³/s"}};
    d.time_scale = o_.bed_density * o_.critical_shear * 1e-3 / o_.erosion_rate;  // s to open 1 mm at twice τ_c
    d.materials.materials = {{"water", "the medium"}, {"fired clay or stone", "the fixed tubes"}, {"cohesive mud (clay and silt)", "the erodible walls"},
                             {"fine silt in suspension", "the dust deposits"}};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "Hagen–Poiseuille tubes on Kirchhoff's network; mud walls eroded at Partheniades's excess-shear rate above τ_c; dust as a relaxing deposit";
    d.limits = {"laminar Poiseuille flow", "uniform erosion along a tube", "no deposition in mud, no consolidation", "the dust's law declared"};
    return d;
  }

 private:
  template <class FlowsOf>
  void stage_step(double h, FlowsOf&& flows_of) {
    const std::size_t m = tubes_.size();
    const auto saved = tubes_;
    Vector kr[4], kd[4];
    const double weights[4] = {0, 0.5, 0.5, 1};
    for (int s = 0; s < 4; s++) {
      tubes_ = saved;
      if (s > 0)
        for (std::size_t k = 0; k < m; k++) tubes_[k].radius += weights[s] * h * kr[s - 1][k], tubes_[k].deposit += weights[s] * h * kd[s - 1][k];
      rates(flows_of(), kr[s], kd[s]);
    }
    tubes_ = saved;
    for (std::size_t k = 0; k < m; k++) {
      tubes_[k].radius += h / 6 * (kr[0][k] + 2 * kr[1][k] + 2 * kr[2][k] + kr[3][k]);
      tubes_[k].deposit += h / 6 * (kd[0][k] + 2 * kd[1][k] + 2 * kd[2][k] + kd[3][k]);
    }
  }

  SedimentMemoryOptions o_;
  std::size_t n_ = 0;
  std::vector<SedimentTube> tubes_;
};

}  // namespace physical_computing::fluids
