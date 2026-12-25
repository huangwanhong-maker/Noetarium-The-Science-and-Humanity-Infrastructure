// Checks of cell_biology::regulation: Thomas's circuit rules, Gardner toggle switch bistability, Elowitz repressilator
// limit-cycle oscillation, exact telegraph bursting moments vs. Gillespie SSA, and Boolean network attractors.

#include <cell_biology/regulation/regulation.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace cr = cell_biology::regulation;

int main() {
  calx::verification::Suite s;

  // ---- 1. Thomas's Circuit Rules
  // Mutual repression toggle (0 -| 1 -| 0): product (-1)*(-1) = +1 (positive circuit => multistationarity admissible, not oscillation)
  const auto th_toggle = cr::thomas_circuit_analysis(2, {{0, 1, -1}, {1, 0, -1}});
  s.require("mutual-repression toggle has 1 positive circuit, 0 negative circuits (Thomas Rule 1)",
            th_toggle.positive_count == 1 && th_toggle.negative_count == 0 &&
                th_toggle.multistationarity_necessary_met && !th_toggle.oscillation_necessary_met);

  // 3-gene repressilator (0 -| 1 -| 2 -| 0): product (-1)^3 = -1 (negative circuit => oscillation admissible)
  const auto th_rep = cr::thomas_circuit_analysis(3, {{0, 1, -1}, {1, 2, -1}, {2, 0, -1}});
  s.require("repressilator ring has 0 positive circuits, 1 negative circuit (Thomas Rule 2)",
            th_rep.positive_count == 0 && th_rep.negative_count == 1 &&
                !th_rep.multistationarity_necessary_met && th_rep.oscillation_necessary_met);

  // ---- 2. Gardner Toggle Switch Bistability
  const auto high_u = cr::simulate_toggle_switch(4.0, 0.2);
  const auto high_v = cr::simulate_toggle_switch(0.2, 4.0);
  s.require("toggle switch settles into two distinct symmetric stable steady states",
            high_u.final_u > 3.5 && high_u.final_v < 0.2 && high_v.final_v > 3.5 && high_v.final_u < 0.2);
  s.check("symmetric toggle branches are exact mirror images", high_u.final_u - high_v.final_v, 1e-10);

  // ---- 3. Elowitz-Leibler Repressilator Limit Cycle
  const auto rep = cr::simulate_repressilator();
  s.require("repressilator sustains large-amplitude periodic oscillations",
            rep.amplitude_p0 > 50.0 && rep.period_estimate > 2.0 && rep.period_estimate < 20.0);

  // ---- 4. Telegraph Bursting Exact Moments vs. Ergodic Gillespie SSA
  const cr::TelegraphParams tp{0.4, 1.6, 20.0, 1.0};
  const auto mom = cr::telegraph_exact_moments(tp);
  // Exact closed forms: p_on = 0.2, mean = 4.0, Fano = 1 + (20*1.6)/(2*3) = 1 + 32/6 = 19/3 = 6.333333...
  s.check("telegraph exact mean is 4.0 mRNAs", mom.mean_mrna - 4.0, 1e-12);
  s.check("telegraph exact Fano factor is 19/3 (super-Poissonian bursting)", mom.fano_factor - (19.0 / 3.0), 1e-12);
  const auto ssa = cr::telegraph_gillespie_ssa(tp, 50.0, 4000.0, 20261225ULL);
  s.require("Gillespie SSA mean and Fano match analytical telegraph moments within Monte Carlo tolerance",
            std::fabs(ssa.empirical_mean - mom.mean_mrna) < 0.35 && std::fabs(ssa.empirical_fano - mom.fano_factor) < 0.9);

  // ---- 5. Synchronous Boolean Network Attractors (2-gene mutual repression: u' = !v, v' = !u)
  // Fixed points: (1,0)=1 and (0,1)=2; 2-cycle: (0,0)=0 <-> (1,1)=3. Sum of basins = 4.
  const auto attrs = cr::boolean_attractors(2, [](std::uint32_t st) -> std::uint32_t {
    const std::uint32_t u = st & 1u, v = (st >> 1u) & 1u;
    return ((v ^ 1u) | ((u ^ 1u) << 1u));
  });
  std::size_t basin_sum = 0, fixed_pts = 0, two_cycles = 0;
  for (const auto& a : attrs) {
    basin_sum += a.basin_size;
    if (a.states.size() == 1) ++fixed_pts;
    if (a.states.size() == 2) ++two_cycles;
  }
  s.require("Boolean toggle has 2 fixed points, 1 synchronous 2-cycle, and basin sum = 4",
            fixed_pts == 2 && two_cycles == 1 && basin_sum == 4);

  return s.done();
}
