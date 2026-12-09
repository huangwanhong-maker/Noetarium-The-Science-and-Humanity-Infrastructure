// A passive hydraulic computer after Dujiangyan, the irrigation works on the Min River (third century BCE): a
// division by stage, a spillway and a choke that together compute, with no power and no part that moves, how much
// of a flood reaches the protected canal; and the manuscript's theorem that such a geography is a floor under any
// active control that may fail (the author's "Towards programmable fluid computation", §7, its Theorem 7.1).
//
// The works, as a network of steady hydraulic laws solved at each instant (quasi-steady: no storage, no routing):
//
// - The Fish Mouth divides the river at a common upstream stage h into the inner channel (narrower, its bed d
//   lower) and the outer channel (wider). Each carries its normal discharge by Manning's formula for a rectangular
//   section, Q = (1/n) A R^{2/3} √S, A = b y, R = b y/(b + 2y) (Manning 1891; Chow 1959, Open-Channel Hydraulics,
//   ch. 5; written from memory), with y = h + d in the inner channel and y = h in the outer. The stage solves
//   Q_in = Q_inner(h) + Q_outer(h) (monotone; calx's Brent). Below the outer bed (h ≤ 0) all water goes inner;
//   at high stage the inner share tends to its share of conveyance, b_i/(b_i + b_o) for equal roughness, slope and
//   wide channels: the "four to six" of the works' tradition (sixty per cent inner at low water, forty at flood)
//   with the declared widths b_i/b_o = 2/3.
// - The inner channel fills a pool whose level h_p (above the pool's floor) solves
//   Q_inner = Q_spill(h_p) + Q_neck(h_p): the Flying-Sand spillway, a broad-crested weir of length L and crest z
//   returning water to the outer river, and the Bottle-Neck, a cut of width b_k through which the canal is fed at
//   critical flow. A broad-crested weir passes Q = C L (h − z)^{3/2} with C = (2/3)^{3/2} √g, the critical flow
//   over a crest with the approach velocity neglected (Henderson 1966, Open Channel Flow; written from memory);
//   the neck passes Q = b_k √g (2 h_p/3)^{3/2}, the same law with crest at the floor. Below the crest everything
//   goes to the canal; at flood the canal's share of the inner flow tends to b_k/(b_k + L), the rest spilling.
// - The canal (width b_c, roughness n, its own slope S_c) carries what the neck passes; its Froude number
//   Fr = u/√(g y) at the normal depth rises with its discharge only while the depth is below b_c/6, where it is
//   greatest (Manning's law for a rectangular section; derived in canal_froude()). Beyond that depth less water
//   means a higher Froude number.
//
// The theorem. An active controller C* (a sluice that, when online, diverts up to u_max from the canal) is online
// at each instant with probability 1 − p_fail, independently. The canal receives Q_A = Q_G − ξ(t) Q_act, with Q_G
// the passive works' output (Q_in itself without the works) and ξ ∈ {0, 1}. Where Fr rises with Q_A (every flow
// below froude_limit(), the manuscript's hypothesis of a monotone stage–discharge map), on every episode and every
// instant Fr(ξ ≡ 1) ≤ Fr(ξ) ≤ Fr(ξ ≡ 0), the last being the passive works alone; coupling ξ at two failure
// probabilities by one uniform draw per instant (ξ = 1{U > p}) makes the peak monotone in p; at p = 1 the co-designed system is exactly the passive works and the active system alone is exactly the
// uncontrolled canal. These are sample-path consequences of monotonicity, checked exactly on an ensemble of
// hydrographs: they hold whatever the numbers, and the manuscript's proof is sound under its hypothesis. The
// hypothesis is not free: in a canal whose floods run deeper than b_c/6, diverting water raises the Froude number,
// the sandwich can fail, and every flood's peak Froude number is capped near the same maximum (a check shows the
// first). What the numbers add is the size of the margin Fr_un − Fr_peak(G*), which the check prints.
//
// Declared, illustrative geometry (not the surveyed works): slope 0.002, n = 0.03 s/m^{1/3} (Chow's range for clean
// natural channels with stones, from memory), outer width 60 m, inner 40 m, inner bed 1 m lower, spillway 200 m
// long with crest 2 m above the pool's floor, neck 20 m, canal 100 m wide on a slope of 0.01. Hydrographs are
// gamma-shaped, Q_in(t) = Q_b + Q_p (t/t_p)^k e^{k(1 − t/t_p)}, peaks lognormal from calx's keyed stream.
//
// Limits: steady laws at every instant (no storage in the pool, no wave routing, no backwater from the neck into
// the inner channel); rectangular sections; approach velocity neglected at the weirs; no sediment (the works' other
// function, the vortex that throws sand over the spillway, is not modelled). Checks: tests/check_dujiangyan.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include <calx/solvers/roots.hpp>

#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

// Manning's discharge of a rectangular channel of width b at depth y (SI; n in s/m^{1/3}).
inline double manning_discharge(double b, double n, double slope, double y) {
  if (y <= 0) return 0;
  const double A = b * y, R = A / (b + 2 * y);
  return A * std::pow(R, 2.0 / 3.0) * std::sqrt(slope) / n;
}
// The normal depth at which Manning's discharge is Q.
inline double normal_depth(double b, double n, double slope, double Q) {
  if (Q <= 0) return 0;
  double hi = 1;
  while (manning_discharge(b, n, slope, hi) < Q) hi *= 2;
  return calx::solvers::brent([&](double y) { return manning_discharge(b, n, slope, y) - Q; }, 0.0, hi, 1e-15 * hi).x;
}
// The broad-crested weir's coefficient (2/3)^{3/2} √g (m^{1/2}/s) and its discharge over a crest of length L with
// head H above the crest.
inline double broad_crest_coefficient() { return std::pow(2.0 / 3.0, 1.5) * std::sqrt(standard_gravity); }
inline double weir_discharge(double L, double head) { return head > 0 ? broad_crest_coefficient() * L * std::pow(head, 1.5) : 0.0; }

struct DujiangyanOptions {
  double slope = 0.002, roughness = 0.03;          // S, n (s/m^{1/3}) for every channel
  double outer_width = 60, inner_width = 40;       // m
  double inner_drop = 1.0;                         // m, the inner bed below the outer
  double spill_length = 200, spill_crest = 2.0;    // m, m above the pool's floor
  double neck_width = 20;                          // m
  double canal_width = 100;                        // m: wide enough that floods stay below the depth b/6 (see canal_froude)
  double canal_slope = 0.01;                       // a steep canal, so that floods run supercritical in it
};

class Dujiangyan {
 public:
  explicit Dujiangyan(const DujiangyanOptions& o) : o_(o) {
    if (!(o.slope > 0) || !(o.roughness > 0) || !(o.outer_width > 0) || !(o.inner_width > 0) || !(o.inner_drop >= 0) || !(o.spill_length >= 0) ||
        !(o.spill_crest >= 0) || !(o.neck_width > 0) || !(o.canal_width > 0) || !(o.canal_slope > 0))
      throw std::invalid_argument("physical_computing::fluids::Dujiangyan: positive slope, roughness and widths");
  }
  const DujiangyanOptions& options() const { return o_; }

  double inner_discharge(double h) const { return manning_discharge(o_.inner_width, o_.roughness, o_.slope, h + o_.inner_drop); }
  double outer_discharge(double h) const { return manning_discharge(o_.outer_width, o_.roughness, o_.slope, h); }
  double spill(double hp) const { return weir_discharge(o_.spill_length, hp - o_.spill_crest); }
  double neck(double hp) const { return weir_discharge(o_.neck_width, hp); }

  struct Division {
    double stage = 0;                        // h, m above the outer bed (negative: below it)
    double outer = 0, inner = 0;             // m³/s
    double pool = 0;                         // h_p, m above the pool's floor
    double spilled = 0, canal = 0;           // m³/s
  };

  Division divide(double Q) const {
    Division d;
    if (!(Q > 0)) return d;
    // The stage: Q_inner(h) + Q_outer(h) = Q, bracketed from below the outer bed (h = −d) upward.
    // Below the outer bed the inner channel takes everything (exactly).
    if (Q <= inner_discharge(0.0)) {
      d.stage = normal_depth(o_.inner_width, o_.roughness, o_.slope, Q) - o_.inner_drop, d.inner = Q, d.outer = 0;
    } else {
      auto total = [&](double h) { return inner_discharge(h) + outer_discharge(h) - Q; };
      double hi = 1;
      while (total(hi) < 0) hi *= 2;
      d.stage = calx::solvers::brent(total, 0.0, hi, 1e-15 * hi).x;
      d.inner = inner_discharge(d.stage), d.outer = Q - d.inner;  // the outer by continuity, so that mass is exact
    }
    // Below the spillway's crest the neck takes everything: h_p = (Q_inner/(C b_k))^{2/3} in closed form.
    const double below = std::pow(d.inner / (broad_crest_coefficient() * o_.neck_width), 2.0 / 3.0);
    if (below <= o_.spill_crest) {
      d.pool = below, d.canal = d.inner, d.spilled = 0;
      return d;
    }
    auto pool = [&](double hp) { return spill(hp) + neck(hp) - d.inner; };
    double top = 2 * below;
    while (pool(top) < 0) top *= 2;
    d.pool = calx::solvers::brent(pool, o_.spill_crest, top, 1e-15 * top).x;
    d.canal = neck(d.pool), d.spilled = d.inner - d.canal;
    return d;
  }

  // The canal's Froude number at the normal depth of discharge Q. For a rectangular section Manning's law gives
  // Fr ∝ R^{2/3}/√y with R = b y/(b + 2y), which is greatest at y = b/6 and falls beyond it: deeper flow in a
  // narrow canal has a lower Froude number, so the number rises with the discharge only below the discharge of
  // depth b/6 (froude_limit()).
  double canal_froude(double Q) const {
    if (!(Q > 0)) return 0;
    const double y = normal_depth(o_.canal_width, o_.roughness, o_.canal_slope, Q);
    return Q / (o_.canal_width * y * std::sqrt(standard_gravity * y));
  }

  // The discharge at which the canal's normal depth is b/6, where its Froude number is greatest.
  double froude_limit() const { return manning_discharge(o_.canal_width, o_.roughness, o_.canal_slope, o_.canal_width / 6); }

  // A gamma-shaped hydrograph sampled hourly over `hours`.
  static std::vector<double> hydrograph(double base, double peak, double peak_hour, double shape, std::size_t hours) {
    std::vector<double> q(hours);
    for (std::size_t t = 0; t < hours; t++) {
      const double r = static_cast<double>(t) / peak_hour;
      q[t] = base + peak * std::pow(r, shape) * std::exp(shape * (1 - r));
    }
    return q;
  }

  enum class Architecture { uncontrolled, active, passive, codesigned };

  // The canal's peak Froude number over a hydrograph under an architecture: the controller, when online at hour t
  // (u[t] > p_fail, u a uniform draw per hour), diverts min(u_max, Q_A) from the canal.
  double peak_froude(const std::vector<double>& Q_in, Architecture a, double u_max, double p_fail, const std::vector<double>& u) const {
    double peak = 0;
    for (std::size_t t = 0; t < Q_in.size(); t++) {
      double QA = (a == Architecture::passive || a == Architecture::codesigned) ? divide(Q_in[t]).canal : Q_in[t];
      const bool online = (a == Architecture::active || a == Architecture::codesigned) && u[t] > p_fail;
      if (online) QA -= std::min(u_max, QA);
      peak = std::max(peak, canal_froude(QA));
    }
    return peak;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "passive hydraulic works after Dujiangyan (division, spillway, choke)";
    d.accepts = {tasks::Kind::flow, tasks::Kind::function};
    d.inputs = {{"river discharge", "m³/s"}};
    d.outputs = {{"canal discharge", "m³/s"}, {"outer river discharge", "m³/s"}, {"canal Froude number", "1"}};
    d.time_scale = 3600;  // hourly hydrographs; the laws are steady
    d.power = 0;          // no power: gravity and the river's head
    d.materials.materials = {{"river water", "the medium and the energy"}, {"stone (gabions of river cobbles in bamboo baskets)", "the Fish Mouth and the spillway"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "Manning's normal flow, broad-crested weirs and critical flow at a choke, solved quasi-steadily at each instant";
    d.limits = {"quasi-steady (no storage or routing)", "rectangular sections", "no backwater from the neck", "no sediment"};
    return d;
  }

 private:
  DujiangyanOptions o_;
};

}  // namespace physical_computing::fluids
