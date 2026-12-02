// Coupled Earth-System Tipping-Cascade Networks, Isolated vs. Domino Critical
// Thresholds, Overshoot-Rescue Trajectory Integration, and Live Snowball-Loop
// Detection via klimax::cycles (climate::cascades, ADR 0197).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O; zero raw
// new/delete; built directly atop klimax::cycles::{analyze_cycle_circulation,
// analyze_nonhermitian_holonomy, plan_early_intervention}.
//
// Governing coupled double-well cusp dynamics (Wunderling et al. 2021; Lenton
// et al. 2008):
//   tau_i * dx_i/dt = -x_i^3 + x_i + sqrt(4/27) * (T(t) - T_base) / (T_crit_i - T_base)
//                     + sum_{j != i} d_{ij} * (x_j + 1) / 2
// where x_i ~ -1 is the baseline untipped state and x_i ~ +1 is the tipped state.
//
// Core capabilities:
//   1. earth_system_6_preset: Canonical 6-element Earth-system tipping network
//      (GIS, WAIS, AMOC, AMAZ, PERM, MONS) with published physical critical ranges,
//      timescales tau_i, and asymmetric destabilizing/stabilizing couplings d_{ij},
//      plus full support for arbitrary custom N-element networks.
//   2. compute_domino_thresholds: Exact isolated vs. coupled domino critical
//      temperatures T_crit_i^{coupled} and shifts Delta T_domino_i via bracketed
//      bisection over quasistatic relaxation trajectories.
//   3. simulate_tipping_cascade: Deterministic RK4 integration under Constant,
//      LinearRamp, or OvershootAndDecline warming trajectories T(t), tracking
//      exact interpolated tipping onset times t_tip_i, initiator element, domino
//      order, and avalanche size.
//   4. analyze_cascade_snowball_loops: Constructs the local linearized coupling &
//      non-Hermitian timescale-lag transfer network along a state/trajectory and
//      invokes klimax::cycles::{analyze_cycle_circulation,
//      analyze_nonhermitian_holonomy, plan_early_intervention} live.

#pragma once

#include <klimax/cycles.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace climate::cascades {

inline constexpr double kCuspFoldConstant = 0.38490017945975050967;  // sqrt(4.0 / 27.0)

// ============================================================================
// Network & Forcing Configuration Data Structures
// ============================================================================

struct TippingElementSpec {
  std::string id;
  std::string name;
  double T_crit_C = 2.0;          // Isolated critical warming threshold (> T_base)
  double T_crit_min_C = 1.0;      // Published lower uncertainty bound
  double T_crit_max_C = 3.0;      // Published upper uncertainty bound
  double tau_yr = 100.0;          // Characteristic tipping timescale tau_i > 0 (yr)
  double initial_state = -1.0;    // Baseline untipped state (default -1.0)
};

struct CascadeCoupling {
  int from = 0;                   // Source element index j
  int to = 0;                     // Target element index i (appears in dx_i/dt)
  double strength = 0.0;          // Coupling d_{ij}: > 0 destabilizing, < 0 stabilizing
  double intervention_cost = 1.0; // Relative cost c_e > 0 to damp/stabilize this link
  double damped_gain_factor = 0.0;// Residual coupling multiplier after intervention (0 = full cut)
};

struct CascadeNetworkConfig {
  double T_base_C = 0.0;          // Baseline pre-industrial temperature anomaly (C)
  std::vector<TippingElementSpec> elements;
  std::vector<CascadeCoupling> couplings;
};

// Canonical 6-Element Earth-System Tipping Cascade Preset (Wunderling et al. 2021;
// Lenton et al. 2008; Armstrong McKay et al. 2022):
//   0: GIS  (Greenland Ice Sheet)
//   1: WAIS (West Antarctic Ice Sheet)
//   2: AMOC (Atlantic Meridional Overturning Circulation)
//   3: AMAZ (Amazon Rainforest)
//   4: PERM (Boreal Permafrost)
//   5: MONS (South Asian Monsoon)
inline CascadeNetworkConfig earth_system_6_preset() {
  CascadeNetworkConfig cfg;
  cfg.T_base_C = 0.0;
  cfg.elements = {
      {"GIS",  "Greenland Ice Sheet",                       1.6, 0.8, 3.0, 300.0, -1.0},
      {"WAIS", "West Antarctic Ice Sheet",                  1.8, 1.0, 3.0, 200.0, -1.0},
      {"AMOC", "Atlantic Meridional Overturning Circulation", 3.5, 1.4, 8.0,  50.0, -1.0},
      {"AMAZ", "Amazon Rainforest",                         3.5, 2.0, 6.0,  30.0, -1.0},
      {"PERM", "Boreal Permafrost",                         2.0, 1.5, 4.0,  60.0, -1.0},
      {"MONS", "South Asian Monsoon",                       3.2, 2.0, 5.0,  20.0, -1.0}
  };
  cfg.couplings = {
      // Cryosphere-ocean reinforcing loop: GIS -> AMOC -> WAIS -> GIS
      {0, 2, +0.26, 2.0, 0.0},  // GIS -> AMOC: destabilizing freshwater hosing
      {2, 1, +0.16, 2.5, 0.0},  // AMOC -> WAIS: Southern Ocean warming under AMOC slowdown
      {1, 0, +0.12, 3.0, 0.0},  // WAIS -> GIS: sea-level rise destabilizing marine margins
      // Stabilizing / ambiguous feedback & sea-level link
      {1, 2, -0.05, 3.5, 0.0},  // WAIS -> AMOC: weak stabilizing / ambiguous Antarctic freshwater
      {0, 1, +0.10, 2.5, 0.0},  // GIS -> WAIS: direct sea-level rise coupling
      // AMOC atmospheric teleconnections
      {2, 3, +0.18, 2.2, 0.0},  // AMOC -> AMAZ: southward ITCZ shift drying Amazon
      {2, 5, +0.14, 2.4, 0.0},  // AMOC -> MONS: weakened monsoon circulation
      // Carbon-climate permafrost <-> biosphere reinforcing loop: PERM <-> AMAZ (+ ice)
      {4, 0, +0.11, 2.8, 0.0},  // PERM -> GIS: greenhouse warming amplification
      {4, 1, +0.10, 2.8, 0.0},  // PERM -> WAIS: greenhouse warming amplification
      {4, 3, +0.15, 1.8, 0.0},  // PERM -> AMAZ: warming/drying feedback
      {3, 4, +0.14, 1.6, 0.0},  // AMAZ -> PERM: Amazon dieback carbon release accelerating thaw
      {5, 3, +0.08, 2.6, 0.0}   // MONS -> AMAZ: tropical moisture teleconnection
  };
  return cfg;
}

enum class ForcingProfile {
  Constant,
  LinearRamp,
  OvershootAndDecline
};

struct ForcingTrajectoryConfig {
  ForcingProfile profile = ForcingProfile::LinearRamp;
  double T_start_C = 0.0;
  double T_peak_C = 2.5;          // Constant value (Constant), final value (LinearRamp), or peak (Overshoot)
  double T_final_C = 1.0;         // Post-overshoot target (used by OvershootAndDecline)
  double t_peak_yr = 100.0;       // Time reaching T_peak_C
  double t_dwell_yr = 0.0;        // Dwell duration at T_peak_C before decline (OvershootAndDecline)
  double t_return_yr = 200.0;     // Time returning to T_final_C (OvershootAndDecline)
  double t_end_yr = 1500.0;       // Total simulation horizon (yr)
  double dt_yr = 1.0;             // Output time step (yr)
  double tipping_threshold_x = 0.0;  // Crossing x_i > tipping_threshold_x marks element as tipped
};

namespace detail {

inline bool validate_network(const CascadeNetworkConfig& net) noexcept {
  if (!std::isfinite(net.T_base_C) || net.elements.empty()) return false;
  const int n = static_cast<int>(net.elements.size());
  for (const auto& el : net.elements) {
    if (!std::isfinite(el.T_crit_C) || el.T_crit_C <= net.T_base_C + 1e-9 ||
        !std::isfinite(el.tau_yr) || el.tau_yr <= 0.0 ||
        !std::isfinite(el.initial_state)) {
      return false;
    }
  }
  for (const auto& c : net.couplings) {
    if (c.from < 0 || c.from >= n || c.to < 0 || c.to >= n || c.from == c.to ||
        !std::isfinite(c.strength) || !std::isfinite(c.intervention_cost) ||
        c.intervention_cost <= 0.0 || !std::isfinite(c.damped_gain_factor) ||
        c.damped_gain_factor < 0.0) {
      return false;
    }
  }
  return true;
}

inline double eval_forcing_T(const ForcingTrajectoryConfig& f, double t) noexcept {
  switch (f.profile) {
    case ForcingProfile::Constant:
      return f.T_peak_C;
    case ForcingProfile::LinearRamp: {
      if (f.t_peak_yr <= 0.0) return f.T_peak_C;
      const double u = std::clamp(t / f.t_peak_yr, 0.0, 1.0);
      return f.T_start_C + (f.T_peak_C - f.T_start_C) * u;
    }
    case ForcingProfile::OvershootAndDecline: {
      const double t_p = std::max(0.0, f.t_peak_yr);
      const double t_d = t_p + std::max(0.0, f.t_dwell_yr);
      const double t_r = std::max(t_d, f.t_return_yr);
      if (t <= t_p) {
        if (t_p <= 0.0) return f.T_peak_C;
        return f.T_start_C + (f.T_peak_C - f.T_start_C) * std::clamp(t / t_p, 0.0, 1.0);
      }
      if (t <= t_d) return f.T_peak_C;
      if (t <= t_r && t_r > t_d) {
        const double u = std::clamp((t - t_d) / (t_r - t_d), 0.0, 1.0);
        return f.T_peak_C + (f.T_final_C - f.T_peak_C) * u;
      }
      return f.T_final_C;
    }
  }
  return f.T_peak_C;
}

// Compute dx/dt for the coupled double-well cusp network at temperature T.
inline void cascade_rhs(const CascadeNetworkConfig& net,
                        const std::vector<double>& x,
                        double T,
                        bool include_couplings,
                        std::vector<double>& dx_out) {
  const std::size_t n = net.elements.size();
  dx_out.assign(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    const auto& el = net.elements[i];
    const double xi = x[i];
    const double mu = kCuspFoldConstant * (T - net.T_base_C) / (el.T_crit_C - net.T_base_C);
    dx_out[i] = -xi * xi * xi + xi + mu;
  }
  if (include_couplings) {
    for (const auto& c : net.couplings) {
      const std::size_t j = static_cast<std::size_t>(c.from);
      const std::size_t i = static_cast<std::size_t>(c.to);
      dx_out[i] += c.strength * 0.5 * (x[j] + 1.0);
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    dx_out[i] /= net.elements[i].tau_yr;
  }
}

// Relax from initial baseline states at constant T to test which elements tip.
inline std::vector<bool> test_tipping_at_constant_T(const CascadeNetworkConfig& net,
                                                    double T,
                                                    bool include_couplings,
                                                    double relax_factor = 140.0,
                                                    double tip_x = 0.0) {
  const std::size_t n = net.elements.size();
  std::vector<double> x(n, -1.0);
  double min_tau = std::numeric_limits<double>::infinity();
  double max_tau = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    x[i] = net.elements[i].initial_state;
    min_tau = std::min(min_tau, net.elements[i].tau_yr);
    max_tau = std::max(max_tau, net.elements[i].tau_yr);
  }

  const double h = std::min(0.25 * min_tau, 5.0);
  const double t_max = relax_factor * max_tau;
  const int max_steps = std::min(250000, std::max(200, static_cast<int>(std::ceil(t_max / h))));

  std::vector<double> k1(n), k2(n), k3(n), k4(n), xt(n);
  for (int step = 0; step < max_steps; ++step) {
    cascade_rhs(net, x, T, include_couplings, k1);
    double max_scaled_rhs = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      max_scaled_rhs = std::max(max_scaled_rhs, std::fabs(k1[i] * net.elements[i].tau_yr));
    }
    if (step > 10 && max_scaled_rhs < 1e-8) break;

    for (std::size_t i = 0; i < n; ++i) xt[i] = x[i] + 0.5 * h * k1[i];
    cascade_rhs(net, xt, T, include_couplings, k2);
    for (std::size_t i = 0; i < n; ++i) xt[i] = x[i] + 0.5 * h * k2[i];
    cascade_rhs(net, xt, T, include_couplings, k3);
    for (std::size_t i = 0; i < n; ++i) xt[i] = x[i] + h * k3[i];
    cascade_rhs(net, xt, T, include_couplings, k4);
    for (std::size_t i = 0; i < n; ++i) {
      x[i] += (h / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
      if (!std::isfinite(x[i])) x[i] = 2.0;
    }
  }

  std::vector<bool> tipped(n, false);
  for (std::size_t i = 0; i < n; ++i) tipped[i] = (x[i] > tip_x);
  return tipped;
}

}  // namespace detail

// ============================================================================
// 1. Isolated vs. Coupled Domino Critical Temperature Analysis
// ============================================================================

struct DominoThresholdConfig {
  double T_scan_min_C = 0.0;
  double T_scan_max_C = 8.0;
  int n_coarse_grid = 64;
  int bisection_iters = 26;
  double relax_factor = 140.0;
};

struct ElementDominoThreshold {
  int index = 0;
  std::string id;
  double T_crit_isolated_C = 0.0;
  double T_crit_coupled_C = 0.0;
  double domino_shift_C = 0.0;   // T_crit_coupled - T_crit_isolated (< 0 destabilized, > 0 stabilized)
  bool bracketed = false;
};

struct DominoThresholdReport {
  bool ok = true;
  std::vector<ElementDominoThreshold> elements;
  double min_isolated_T_crit_C = 0.0;
  double min_coupled_T_crit_C = 0.0;
  double max_destabilizing_shift_C = 0.0;  // most negative shift (<= 0)
  double max_stabilizing_shift_C = 0.0;    // most positive shift (>= 0)
  int first_element_to_tip = -1;
};

inline DominoThresholdReport compute_domino_thresholds(const CascadeNetworkConfig& net,
                                                       const DominoThresholdConfig& cfg = {}) {
  DominoThresholdReport rep;
  if (!detail::validate_network(net) || !std::isfinite(cfg.T_scan_min_C) ||
      !std::isfinite(cfg.T_scan_max_C) || cfg.T_scan_max_C <= cfg.T_scan_min_C ||
      !std::isfinite(cfg.relax_factor) || cfg.relax_factor <= 0.0) {
    rep.ok = false;
    return rep;
  }

  const std::size_t n = net.elements.size();
  const int ng = std::max(8, cfg.n_coarse_grid);
  double t_hi_auto = cfg.T_scan_max_C;
  for (const auto& el : net.elements) {
    t_hi_auto = std::max(t_hi_auto, el.T_crit_C + 2.5);
  }
  const double t_lo_scan = std::min(cfg.T_scan_min_C, net.T_base_C);

  // Coarse sweep once for all N elements simultaneously.
  std::vector<double> grid_T(static_cast<std::size_t>(ng) + 1, 0.0);
  std::vector<std::vector<bool>> grid_tipped(static_cast<std::size_t>(ng) + 1);
  for (int g = 0; g <= ng; ++g) {
    const double T = t_lo_scan + (t_hi_auto - t_lo_scan) * static_cast<double>(g) /
                                     static_cast<double>(ng);
    grid_T[static_cast<std::size_t>(g)] = T;
    grid_tipped[static_cast<std::size_t>(g)] =
        detail::test_tipping_at_constant_T(net, T, true, cfg.relax_factor);
  }

  rep.elements.resize(n);
  rep.min_isolated_T_crit_C = std::numeric_limits<double>::infinity();
  rep.min_coupled_T_crit_C = std::numeric_limits<double>::infinity();

  for (std::size_t i = 0; i < n; ++i) {
    auto& rec = rep.elements[i];
    rec.index = static_cast<int>(i);
    rec.id = net.elements[i].id;
    rec.T_crit_isolated_C = net.elements[i].T_crit_C;
    rep.min_isolated_T_crit_C = std::min(rep.min_isolated_T_crit_C, rec.T_crit_isolated_C);

    // Find first coarse bracket where element i transitions from untipped -> tipped.
    int br_idx = -1;
    for (int g = 1; g <= ng; ++g) {
      if (!grid_tipped[static_cast<std::size_t>(g - 1)][i] &&
          grid_tipped[static_cast<std::size_t>(g)][i]) {
        br_idx = g;
        break;
      }
    }

    if (br_idx > 0) {
      rec.bracketed = true;
      double lo = grid_T[static_cast<std::size_t>(br_idx - 1)];
      double hi = grid_T[static_cast<std::size_t>(br_idx)];
      const int n_bis = std::clamp(cfg.bisection_iters, 8, 45);
      for (int it = 0; it < n_bis; ++it) {
        const double mid = 0.5 * (lo + hi);
        const auto st = detail::test_tipping_at_constant_T(net, mid, true, cfg.relax_factor);
        if (st[i]) hi = mid;
        else lo = mid;
      }
      rec.T_crit_coupled_C = 0.5 * (lo + hi);
    } else if (grid_tipped[0][i]) {
      rec.bracketed = true;
      rec.T_crit_coupled_C = grid_T[0];
    } else {
      rec.bracketed = false;
      rec.T_crit_coupled_C = t_hi_auto;
    }

    rec.domino_shift_C = rec.T_crit_coupled_C - rec.T_crit_isolated_C;
    if (rec.T_crit_coupled_C < rep.min_coupled_T_crit_C) {
      rep.min_coupled_T_crit_C = rec.T_crit_coupled_C;
      rep.first_element_to_tip = static_cast<int>(i);
    }
    rep.max_destabilizing_shift_C = std::min(rep.max_destabilizing_shift_C, rec.domino_shift_C);
    rep.max_stabilizing_shift_C = std::max(rep.max_stabilizing_shift_C, rec.domino_shift_C);
  }

  return rep;
}

// ============================================================================
// 2. Cascade Propagation Timeline & Avalanche Integration (RK4)
// ============================================================================

struct ElementCascadeOutcome {
  int index = 0;
  std::string id;
  bool tipped = false;
  std::optional<double> tipping_time_yr;
  double peak_state = -1.0;
  double final_state = -1.0;
};

struct CascadeSimulationReport {
  bool ok = true;
  int n_elements = 0;
  int avalanche_size = 0;
  double cascade_fraction = 0.0;
  int initiator_index = -1;
  std::string initiator_id;
  std::vector<int> cascade_order;  // indices sorted by tipping_time_yr ascending
  std::vector<ElementCascadeOutcome> outcomes;

  std::vector<double> t_yr;
  std::vector<double> T_forcing_C;
  std::vector<std::vector<double>> states;  // states[step][elem]
};

inline CascadeSimulationReport simulate_tipping_cascade(const CascadeNetworkConfig& net,
                                                        const ForcingTrajectoryConfig& forcing,
                                                        bool include_couplings = true) {
  CascadeSimulationReport rep;
  if (!detail::validate_network(net) || !std::isfinite(forcing.T_start_C) ||
      !std::isfinite(forcing.T_peak_C) || !std::isfinite(forcing.T_final_C) ||
      !std::isfinite(forcing.t_end_yr) || forcing.t_end_yr <= 0.0 ||
      !std::isfinite(forcing.dt_yr) || forcing.dt_yr <= 0.0) {
    rep.ok = false;
    return rep;
  }

  const std::size_t n = net.elements.size();
  rep.n_elements = static_cast<int>(n);

  double min_tau = std::numeric_limits<double>::infinity();
  std::vector<double> x(n, -1.0);
  for (std::size_t i = 0; i < n; ++i) {
    x[i] = net.elements[i].initial_state;
    min_tau = std::min(min_tau, net.elements[i].tau_yr);
  }

  const int n_steps = std::max(1, static_cast<int>(std::ceil(forcing.t_end_yr / forcing.dt_yr - 1e-12)));
  const double h_out = forcing.t_end_yr / static_cast<double>(n_steps);
  int substeps = 1;
  if (h_out > 0.2 * min_tau) {
    substeps = std::min(200, static_cast<int>(std::ceil(h_out / (0.2 * min_tau))));
  }
  const double h_sub = h_out / static_cast<double>(substeps);

  rep.t_yr.reserve(static_cast<std::size_t>(n_steps) + 1);
  rep.T_forcing_C.reserve(static_cast<std::size_t>(n_steps) + 1);
  rep.states.reserve(static_cast<std::size_t>(n_steps) + 1);

  rep.outcomes.resize(n);
  for (std::size_t i = 0; i < n; ++i) {
    rep.outcomes[i].index = static_cast<int>(i);
    rep.outcomes[i].id = net.elements[i].id;
    rep.outcomes[i].peak_state = x[i];
    if (x[i] > forcing.tipping_threshold_x) {
      rep.outcomes[i].tipped = true;
      rep.outcomes[i].tipping_time_yr = 0.0;
    }
  }

  rep.t_yr.push_back(0.0);
  rep.T_forcing_C.push_back(detail::eval_forcing_T(forcing, 0.0));
  rep.states.push_back(x);

  std::vector<double> k1(n), k2(n), k3(n), k4(n), xt(n), x_prev(n);
  for (int step = 0; step < n_steps; ++step) {
    const double t_start = static_cast<double>(step) * h_out;
    for (int sub = 0; sub < substeps; ++sub) {
      const double ts = t_start + static_cast<double>(sub) * h_sub;
      const double tm = ts + 0.5 * h_sub;
      const double te = ts + h_sub;
      const double T0 = detail::eval_forcing_T(forcing, ts);
      const double Tm = detail::eval_forcing_T(forcing, tm);
      const double T1 = detail::eval_forcing_T(forcing, te);

      x_prev = x;
      detail::cascade_rhs(net, x, T0, include_couplings, k1);
      for (std::size_t i = 0; i < n; ++i) xt[i] = x[i] + 0.5 * h_sub * k1[i];
      detail::cascade_rhs(net, xt, Tm, include_couplings, k2);
      for (std::size_t i = 0; i < n; ++i) xt[i] = x[i] + 0.5 * h_sub * k2[i];
      detail::cascade_rhs(net, xt, Tm, include_couplings, k3);
      for (std::size_t i = 0; i < n; ++i) xt[i] = x[i] + h_sub * k3[i];
      detail::cascade_rhs(net, xt, T1, include_couplings, k4);

      for (std::size_t i = 0; i < n; ++i) {
        x[i] += (h_sub / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
        if (!std::isfinite(x[i])) {
          rep.ok = false;
          return rep;
        }
        rep.outcomes[i].peak_state = std::max(rep.outcomes[i].peak_state, x[i]);
        if (!rep.outcomes[i].tipped && x[i] > forcing.tipping_threshold_x) {
          rep.outcomes[i].tipped = true;
          const double denom = std::max(x[i] - x_prev[i], 1e-15);
          const double frac = std::clamp((forcing.tipping_threshold_x - x_prev[i]) / denom, 0.0, 1.0);
          rep.outcomes[i].tipping_time_yr = ts + frac * h_sub;
        }
      }
    }

    const double t_now = (step + 1 == n_steps) ? forcing.t_end_yr : (t_start + h_out);
    rep.t_yr.push_back(t_now);
    rep.T_forcing_C.push_back(detail::eval_forcing_T(forcing, t_now));
    rep.states.push_back(x);
  }

  // Finalize avalanche count & cascade order.
  std::vector<std::pair<double, int>> tipped_pairs;
  for (std::size_t i = 0; i < n; ++i) {
    rep.outcomes[i].final_state = x[i];
    // An element that crossed threshold and remained tipped at the end counts in final avalanche.
    if (x[i] > forcing.tipping_threshold_x) {
      ++rep.avalanche_size;
      const double t_tip = rep.outcomes[i].tipping_time_yr.value_or(0.0);
      tipped_pairs.push_back({t_tip, static_cast<int>(i)});
    }
  }
  std::sort(tipped_pairs.begin(), tipped_pairs.end());
  for (const auto& [tt, idx] : tipped_pairs) {
    (void)tt;
    rep.cascade_order.push_back(idx);
  }
  rep.cascade_fraction = static_cast<double>(rep.avalanche_size) / static_cast<double>(n);
  if (!rep.cascade_order.empty()) {
    rep.initiator_index = rep.cascade_order.front();
    rep.initiator_id = net.elements[static_cast<std::size_t>(rep.initiator_index)].id;
  }

  return rep;
}

// ============================================================================
// 3. Inter-Element Snowball Loop Detection & Early Intervention
//    (Live klimax::cycles Calls)
// ============================================================================

struct CascadeLoopAnalysisConfig {
  double stiffness_floor = 0.06;          // floor on k_i = max(3*x_i^2 - 1, floor) near fold
  double target_gain_threshold = 0.95;    // rho_target for early-intervention planner
  double target_circulation_threshold = 0.0;
  double intervention_time_yr = -1.0;     // optional T_intervene
  double time_to_irreversibility_yr = -1.0;  // optional T_crit
  double nonnormal_shear_scale = 0.35;    // timescale-mismatch non-normal shear weight
};

struct CascadeLoopAnalysisReport {
  bool ok = true;
  std::vector<double> evaluated_state;
  std::vector<double> local_stiffness;        // k_i = max(3 x_i^2 - 1, stiffness_floor)
  std::vector<double> linearized_edge_gains;  // g_e = d_{ij} / (2 * k_i)

  // Live klimax::cycles reports:
  klimax::cycles::CycleCirculationReport circulation;
  klimax::cycles::NonHermitianHolonomyReport dominant_loop_holonomy;
  klimax::cycles::EarlyInterventionReport intervention;

  // High-level Earth-system cascade loop summary:
  bool has_dominant_loop = false;
  std::vector<std::string> dominant_loop_ids;
  double dominant_loop_gain = 0.0;            // spectral radius rho(M_gamma)
  double dominant_loop_phase = 0.0;           // monodromy geometric phase
  double dominant_loop_petermann = 1.0;       // non-normal Petermann amplification
  int highest_leverage_coupling_index = -1;
  std::string highest_leverage_from_id;
  std::string highest_leverage_to_id;
};

inline CascadeLoopAnalysisReport analyze_cascade_snowball_loops(
    const CascadeNetworkConfig& net,
    const std::vector<double>& state_x,
    const CascadeLoopAnalysisConfig& cfg = {}) {
  CascadeLoopAnalysisReport rep;
  if (!detail::validate_network(net) || state_x.size() != net.elements.size() ||
      !std::isfinite(cfg.stiffness_floor) || cfg.stiffness_floor <= 0.0) {
    rep.ok = false;
    return rep;
  }
  for (double x : state_x) {
    if (!std::isfinite(x)) {
      rep.ok = false;
      return rep;
    }
  }

  const std::size_t n = net.elements.size();
  const std::size_t m = net.couplings.size();
  rep.evaluated_state = state_x;
  rep.local_stiffness.resize(n);
  for (std::size_t i = 0; i < n; ++i) {
    rep.local_stiffness[i] = std::max(3.0 * state_x[i] * state_x[i] - 1.0, cfg.stiffness_floor);
  }

  // 1. Build directed cycle circulation & early-intervention inputs from local Jacobian gains.
  klimax::cycles::CycleCirculationConfig circ_cfg;
  circ_cfg.n_vertices = static_cast<int>(n);
  circ_cfg.edges.reserve(m);

  klimax::cycles::EarlyInterventionConfig int_cfg;
  int_cfg.n_vertices = static_cast<int>(n);
  int_cfg.target_gain_threshold = cfg.target_gain_threshold;
  int_cfg.target_circulation_threshold = cfg.target_circulation_threshold;
  int_cfg.intervention_time = cfg.intervention_time_yr;
  int_cfg.time_to_irreversibility = cfg.time_to_irreversibility_yr;
  int_cfg.edges.reserve(m);

  rep.linearized_edge_gains.resize(m, 0.0);
  std::vector<int> active_to_orig_coupling;
  active_to_orig_coupling.reserve(m);
  for (std::size_t e = 0; e < m; ++e) {
    const auto& c = net.couplings[e];
    const double k_to = rep.local_stiffness[static_cast<std::size_t>(c.to)];
    const double g_e = c.strength / (2.0 * k_to);
    rep.linearized_edge_gains[e] = g_e;
    if (std::fabs(c.strength) <= 1e-15) continue;

    active_to_orig_coupling.push_back(static_cast<int>(e));

    // Destabilizing cascade damage 1-form weight omega_e along j -> i:
    const double activity = std::clamp(0.5 * (state_x[static_cast<std::size_t>(c.from)] + 1.0), 0.25, 1.5);
    const double omega_e = (c.strength / kCuspFoldConstant) * activity;
    circ_cfg.edges.push_back({c.from, c.to, omega_e});

    klimax::cycles::FeedbackEdgeSpec fspec;
    fspec.from = c.from;
    fspec.to = c.to;
    fspec.gain = g_e;
    fspec.damage_weight = omega_e;
    fspec.intervention_cost = c.intervention_cost;
    fspec.damped_gain_factor = c.damped_gain_factor;
    fspec.damped_damage_factor = c.damped_gain_factor;
    int_cfg.edges.push_back(fspec);
  }

  // Live calls to klimax::cycles::analyze_cycle_circulation and plan_early_intervention.
  rep.circulation = klimax::cycles::analyze_cycle_circulation(circ_cfg);
  rep.intervention = klimax::cycles::plan_early_intervention(int_cfg);
  if (!rep.circulation.ok || !rep.intervention.ok) {
    rep.ok = false;
    return rep;
  }

  // 2. Identify the highest-gain / dominant reinforcing loop and run analyze_nonhermitian_holonomy.
  if (!rep.circulation.cycles.empty()) {
    // Select the directed cycle with highest multiplicative loop gain (tie-break: highest circulation).
    int best_cyc = -1;
    double best_gain = -1.0;
    double best_circ = -std::numeric_limits<double>::infinity();
    for (std::size_t c_idx = 0; c_idx < rep.circulation.cycles.size(); ++c_idx) {
      const auto& cyc = rep.circulation.cycles[c_idx];
      if (!cyc.is_directed_cycle || cyc.edge_indices.empty()) continue;
      double prod = 1.0;
      for (int ae_i : cyc.edge_indices) {
        const int orig_e = active_to_orig_coupling[static_cast<std::size_t>(ae_i)];
        prod *= std::fabs(rep.linearized_edge_gains[static_cast<std::size_t>(orig_e)]);
      }
      if (prod > best_gain + 1e-12 ||
          (std::fabs(prod - best_gain) <= 1e-12 && cyc.circulation > best_circ)) {
        best_gain = prod;
        best_circ = cyc.circulation;
        best_cyc = static_cast<int>(c_idx);
      }
    }

    if (best_cyc >= 0) {
      const auto& dom = rep.circulation.cycles[static_cast<std::size_t>(best_cyc)];
      rep.has_dominant_loop = true;
      for (int v : dom.vertices) {
        rep.dominant_loop_ids.push_back(net.elements[static_cast<std::size_t>(v)].id);
      }

      // Construct 2x2 non-Hermitian complex phase-lag edge transfer matrices along the loop:
      //   T_e = exp(i * phi_e) * [[g_e, shear_e], [0.05 * g_e, 0.65 * g_e]]
      // where phi_e encodes the first-order relaxation phase lag of target element tau_to
      // and shear_e encodes non-normal timescale-separation amplification |tau_to - tau_from|.
      klimax::cycles::NonHermitianHolonomyConfig hcfg;
      hcfg.dim = 2;
      double total_tau = 0.0;
      for (int ae_i : dom.edge_indices) {
        const int orig_e = active_to_orig_coupling[static_cast<std::size_t>(ae_i)];
        const auto& c = net.couplings[static_cast<std::size_t>(orig_e)];
        const double g_e = rep.linearized_edge_gains[static_cast<std::size_t>(orig_e)];
        const double tau_from = net.elements[static_cast<std::size_t>(c.from)].tau_yr;
        const double tau_to = net.elements[static_cast<std::size_t>(c.to)].tau_yr;
        total_tau += tau_to;

        const double sgn = (c.strength >= 0.0) ? 1.0 : -1.0;
        const double phi = (std::numbers::pi / 8.0) * (tau_to / (tau_from + tau_to)) * sgn;
        const double asym = std::fabs(tau_to - tau_from) / (tau_to + tau_from);
        const double shear = cfg.nonnormal_shear_scale * std::fabs(g_e) * asym;
        const double cp = std::cos(phi);
        const double sp = std::sin(phi);
        const double a00 = g_e;
        const double a01 = shear;
        const double a10 = 0.05 * g_e;
        const double a11 = 0.65 * g_e;
        hcfg.edges.push_back({{a00 * cp, a01 * cp, a10 * cp, a11 * cp},
                              {a00 * sp, a01 * sp, a10 * sp, a11 * sp}});
      }
      hcfg.cycle_period = std::max(total_tau, 1.0);

      rep.dominant_loop_holonomy = klimax::cycles::analyze_nonhermitian_holonomy(hcfg);
      if (rep.dominant_loop_holonomy.ok) {
        rep.dominant_loop_gain = rep.dominant_loop_holonomy.spectral_radius;
        rep.dominant_loop_phase = rep.dominant_loop_holonomy.monodromy_phase;
        rep.dominant_loop_petermann = rep.dominant_loop_holonomy.petermann_factor;
      }
    }
  }

  if (!rep.intervention.ranked_edges.empty()) {
    const auto& top = rep.intervention.ranked_edges.front();
    rep.highest_leverage_coupling_index =
        active_to_orig_coupling[static_cast<std::size_t>(top.edge_index)];
    rep.highest_leverage_from_id = net.elements[static_cast<std::size_t>(top.from)].id;
    rep.highest_leverage_to_id = net.elements[static_cast<std::size_t>(top.to)].id;
  }

  return rep;
}

// Convenience overload: automatically picks the peak-vulnerability active snapshot
// along a simulated cascade trajectory (minimizing mean restoring stiffness) and runs
// full klimax::cycles loop & early-intervention diagnostics.
inline CascadeLoopAnalysisReport analyze_cascade_snowball_loops(
    const CascadeNetworkConfig& net,
    const CascadeSimulationReport& sim,
    const CascadeLoopAnalysisConfig& cfg = {}) {
  CascadeLoopAnalysisReport rep;
  if (!sim.ok || sim.states.empty()) {
    rep.ok = false;
    return rep;
  }
  std::size_t best_step = 0;
  double lowest_mean_stiffness = std::numeric_limits<double>::infinity();
  for (std::size_t s = 0; s < sim.states.size(); ++s) {
    double k_sum = 0.0;
    for (double x : sim.states[s]) {
      k_sum += std::max(3.0 * x * x - 1.0, cfg.stiffness_floor);
    }
    const double k_mean = k_sum / static_cast<double>(sim.states[s].size());
    if (k_mean < lowest_mean_stiffness) {
      lowest_mean_stiffness = k_mean;
      best_step = s;
    }
  }
  return analyze_cascade_snowball_loops(net, sim.states[best_step], cfg);
}

}  // namespace climate::cascades
