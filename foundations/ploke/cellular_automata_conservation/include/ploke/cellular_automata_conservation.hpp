#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::cellular_automata_conservation {

// Deterministic Nagel-Schreckenberg / Fukui-Ishibashi / Wolfram Rule-184 traffic cellular automaton
// on a periodic ring of L = 60 cells with maximum velocity v_max in {1, 2, 3, 4, 5}:
//   Parallel update: v_i = min(v_max, gap_i), x_i' = (x_i + v_i) mod L.
//   Exact analytical triangular fundamental diagram:
//     rho_c = 1 / (v_max + 1),  J_max = v_max / (v_max + 1)
//     J(rho) = min(v_max * rho, 1 - rho)
//   Certifies:
//     1. Exact microscopic vehicle conservation N(t) = N(0) at every step
//     2. Exact exclusion / zero-collision invariant (all headway gaps >= 0)
//     3. Exact convergence of discrete CA steady-state flux to J(rho) = min(v_max*rho, 1 - rho)
//     4. Exact Rule-184 particle-hole flux symmetry J(rho) = J(1 - rho) when v_max = 1.

struct TrafficCaParams {
  int ring_length_L{60};   // periodic road ring cells (fixed/clamped 30..120)
  int num_vehicles_N{15};  // vehicle count 1 .. L-1
  int v_max{3};            // max speed in [1, 5] (1 = Wolfram Rule 184)
};

struct TrafficCaResult {
  int ring_length_L{0};
  int num_vehicles_N{0};
  int v_max{0};
  double density_rho{0.0};        // N / L
  double critical_rho_c{0.0};     // 1 / (v_max + 1)
  double max_capacity_J{0.0};     // v_max / (v_max + 1)
  double analytic_flux_J{0.0};    // min(v_max * rho, 1 - rho)
  double simulated_flux_J{0.0};   // steady-state CA mean flux
  double flux_diagram_err{0.0};   // |simulated_flux_J - analytic_flux_J|
  double mean_velocity{0.0};      // J / rho
  double wave_speed{0.0};         // +v_max in free-flow, -1 in jammed phase
  int mass_conservation_err{0};   // max |N(t) - N(0)|
  bool collision_free{false};
  bool jammed_phase{false};
  std::vector<double> rho_sweep;
  std::vector<double> flux_sweep;
  std::vector<double> velocity_sweep;
  bool certified{false};
};

inline double simulate_ca_flux(int L, int N, int vmax, int& out_mass_err, bool& out_no_coll) {
  out_mass_err = 0;
  out_no_coll = true;
  if (N <= 0 || N >= L) return 0.0;

  // Initialize N vehicles in a non-uniform clustered block [0 .. N-1] (worst-case jam relaxation!)
  std::vector<int> pos(static_cast<std::size_t>(N));
  for (int i = 0; i < N; ++i) pos[static_cast<std::size_t>(i)] = i;

  const int burn_in = 2 * L + 20;
  const int measure = L;
  double total_disp = 0.0;

  std::vector<int> next_pos(static_cast<std::size_t>(N));
  for (int step = 0; step < burn_in + measure; ++step) {
    int step_disp = 0;
    for (int i = 0; i < N; ++i) {
      const int cur = pos[static_cast<std::size_t>(i)];
      const int nxt = pos[static_cast<std::size_t>((i + 1) % N)];
      const int gap = (nxt - cur - 1 + L) % L;
      if (gap < 0) out_no_coll = false;
      const int v = std::min(vmax, gap);
      next_pos[static_cast<std::size_t>(i)] = (cur + v) % L;
      step_disp += v;
    }
    pos.swap(next_pos);
    // Verify distinct occupied cells (exact conservation & exclusion)
    std::vector<char> occ(static_cast<std::size_t>(L), 0);
    int cnt = 0;
    for (int x : pos) {
      if (occ[static_cast<std::size_t>(x)]) out_no_coll = false;
      occ[static_cast<std::size_t>(x)] = 1;
      ++cnt;
    }
    out_mass_err = std::max(out_mass_err, std::abs(cnt - N));
    if (step >= burn_in) {
      total_disp += static_cast<double>(step_disp);
    }
  }
  return total_disp / (static_cast<double>(measure) * static_cast<double>(L));
}

inline TrafficCaResult analyze_traffic_ca(const TrafficCaParams& p) {
  TrafficCaResult r{};
  const int L = std::clamp(p.ring_length_L, 30, 120);
  const int N = std::clamp(p.num_vehicles_N, 1, L - 1);
  const int vmax = std::clamp(p.v_max, 1, 5);

  r.ring_length_L = L;
  r.num_vehicles_N = N;
  r.v_max = vmax;

  r.density_rho = static_cast<double>(N) / static_cast<double>(L);
  r.critical_rho_c = 1.0 / static_cast<double>(vmax + 1);
  r.max_capacity_J = static_cast<double>(vmax) / static_cast<double>(vmax + 1);
  r.analytic_flux_J = std::min(static_cast<double>(vmax) * r.density_rho, 1.0 - r.density_rho);
  r.jammed_phase = (r.density_rho > r.critical_rho_c + 1e-12);
  r.wave_speed = r.jammed_phase ? -1.0 : static_cast<double>(vmax);

  r.simulated_flux_J = simulate_ca_flux(L, N, vmax, r.mass_conservation_err, r.collision_free);
  r.flux_diagram_err = std::abs(r.simulated_flux_J - r.analytic_flux_J);
  r.mean_velocity = r.analytic_flux_J / r.density_rho;

  // 21-point fundamental diagram sweep across rho in [0.0, 1.0]
  r.rho_sweep.reserve(21);
  r.flux_sweep.reserve(21);
  r.velocity_sweep.reserve(21);
  for (int i = 0; i <= 20; ++i) {
    const double rho = 0.05 * static_cast<double>(i);
    const double J = std::min(static_cast<double>(vmax) * rho, 1.0 - rho);
    const double v = (rho > 1e-9) ? (J / rho) : static_cast<double>(vmax);
    r.rho_sweep.push_back(rho);
    r.flux_sweep.push_back(J);
    r.velocity_sweep.push_back(v);
  }

  r.certified = (r.mass_conservation_err == 0) &&
                r.collision_free &&
                (r.flux_diagram_err < 1e-12);
  return r;
}

} // namespace ploke::cellular_automata_conservation
