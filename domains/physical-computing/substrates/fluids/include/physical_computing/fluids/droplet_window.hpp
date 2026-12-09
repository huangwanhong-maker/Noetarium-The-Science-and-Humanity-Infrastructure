// The resistance window of a droplet AND/OR junction under fabrication tolerances (substrates/fluids/README.md;
// _additions-monograph-fluids.md). Provisional.
//
// The junction is bubble_logic.hpp's: a stem splits into a bypass branch of resistance R_b and a main branch R_m > R_b,
// each droplet (or bubble) in a branch adding ΔR; a droplet follows the stronger stream, so a lone droplet takes the
// bypass and a second, arriving while the first is still in it, takes the main branch (OR and AND). bubble_logic.hpp
// runs the junction; what it leaves out, and what is added here, is the margin the monograph's chapter 19 asks of each
// choice and its tolerances: the normalised flow asymmetry |Q_b − Q_m|/(Q_b + Q_m) = |R_m,eff − R_b,eff|/(R_b,eff +
// R_m,eff) must be at least η so that the meniscus does not break at the cusp, with the bare resistances known to
// ±δ_R and the droplets' increment to ±δ_ΔR.
//
// The exact window. The first choice's margin (R_m − R_b)/(R_m + R_b) increases with R_m and decreases with R_b, so its
// worst case is the corner (R_b + δ_R, R_m − δ_R); the second's, (R_b + ΔR − R_m)/(R_b + ΔR + R_m), is worst at
// (R_b − δ_R, ΔR − δ_ΔR, R_m + δ_R). Both are at least η exactly when
//   R_b (1 + η)/(1 − η) + 2δ_R/(1 − η) ≤ R_m ≤ (R_b + ΔR − δ_ΔR)(1 − η)/(1 + η) − 2δ_R/(1 + η).
// The monograph's theorem on the routing window states the bounds with 2δ_R in place of 2δ_R/(1 ∓ η) and calls the
// window necessary and sufficient; for η > 0 its lower bound is short by 2δ_R η/(1 − η) (a design just inside it can
// fall below the margin at the worst corner) and its upper bound is conservative by 2δ_R η/(1 + η).
//
// Limits: the resistances' tolerances as independent intervals; the margin η a declared criterion for break-up, not
// a model of it; timing (the arrival window) is not treated here.
//
// Checks: substrates/fluids/tests/check_droplet_window.cpp.
#pragma once

#include <stdexcept>
#include <utility>

namespace physical_computing::fluids {

struct DropletJunction {
  double bypass = 1.0;          // R_b
  double main = 1.4;            // R_m
  double increment = 0.9;       // ΔR per droplet
  double tolerance = 0;         // δ_R on each bare resistance
  double increment_tolerance = 0;  // δ_ΔR
  double margin = 0;            // η, the least flow asymmetry at the cusp

  // The flow asymmetry at the cusp with resistances b and m: positive when the bypass carries more.
  static double asymmetry(double b, double m) { return (m - b) / (m + b); }
  // The share of the flow the bypass carries.
  static double bypass_share(double b, double m) { return m / (b + m); }

  double first_margin() const { return asymmetry(bypass, main); }
  double second_margin() const { return -asymmetry(bypass + increment, main); }
  double worst_first_margin() const { return asymmetry(bypass + tolerance, main - tolerance); }
  double worst_second_margin() const { return -asymmetry(bypass - tolerance + increment - increment_tolerance, main + tolerance); }
  bool deterministic() const { return worst_first_margin() >= margin && worst_second_margin() >= margin; }

  // The window of R_m: exact, and as the monograph states it.
  std::pair<double, double> window() const {
    check();
    const double e = margin;
    return {bypass * (1 + e) / (1 - e) + 2 * tolerance / (1 - e), (bypass + increment - increment_tolerance) * (1 - e) / (1 + e) - 2 * tolerance / (1 + e)};
  }
  std::pair<double, double> monograph_window() const {
    check();
    const double e = margin;
    return {bypass * (1 + e) / (1 - e) + 2 * tolerance, (bypass + increment - increment_tolerance) * (1 - e) / (1 + e) - 2 * tolerance};
  }

 private:
  void check() const {
    if (!(margin >= 0 && margin < 1) || !(tolerance >= 0) || !(increment_tolerance >= 0)) throw std::invalid_argument("physical_computing::fluids::DropletJunction: 0 ≤ η < 1 and non-negative tolerances");
  }
};

}  // namespace physical_computing::fluids
