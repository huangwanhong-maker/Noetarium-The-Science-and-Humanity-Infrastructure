#include <calx/verification/check.hpp>
#include <klimax/stochastic_thermo.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace klimax::stochastic_thermo;
  calx::verification::Suite s;

  // 1. Schnakenberg detailed balance vs driven 3-cycle exact edge-to-cycle entropy production identity.
  const std::vector<std::vector<double>> eq_W = {
      {0.0, 2.0, 1.0},
      {1.0, 0.0, 2.0},
      {0.5, 2.0, 0.0},  // product forward = 2*2*0.5 = 2, backward = 1*2*1 = 2 -> exact detailed balance!
  };
  const auto eq_rep = analyze_markov_network(eq_W);
  s.require("eq_detailed_balance_holds", eq_rep.detailed_balance_satisfied);
  s.check("eq_cycle_affinity_zero", std::fabs(cycle_affinity(eq_W, {0, 1, 2})), 1e-12);

  // Driven 3-state ring with k+ = 3.0, k- = 1.0: exact sigma = (k+ - k-) ln(k+/k-) = 2 ln 3.
  const std::vector<std::vector<double>> ring_W = {
      {0.0, 3.0, 1.0},
      {1.0, 0.0, 3.0},
      {3.0, 1.0, 0.0},
  };
  const auto ring_rep = analyze_markov_network(ring_W);
  const double expected_sigma = 2.0 * std::log(3.0);
  s.check("driven_ring_sigma_exact", std::fabs(ring_rep.total_entropy_production - expected_sigma), 1e-11);
  const double cyc_aff = cycle_affinity(ring_W, {0, 1, 2});
  const double cyc_curr = ring_rep.stationary_pi[0] * ring_W[0][1] - ring_rep.stationary_pi[1] * ring_W[1][0];
  s.check("schnakenberg_edge_equals_cycle_sigma",
          std::fabs(ring_rep.total_entropy_production - cyc_curr * cyc_aff), 1e-11);

  // 2. Thermodynamic Uncertainty Relation (TUR): Q >= 2 strictly for driven ring, Q -> 2 near equilibrium.
  const auto tur_driven = unicyclic_ring_tur(3, 3.0, 1.0);
  s.require("tur_Q_ge_2", tur_driven.tur_product_Q >= 2.0 - 1e-12);
  s.require("tur_lower_bound_valid", tur_driven.inferred_sigma_lower_bound <= tur_driven.entropy_production + 1e-12);
  const auto tur_near_eq = unicyclic_ring_tur(4, 1.001, 1.0);
  s.check("tur_saturates_to_2_near_eq", std::fabs(tur_near_eq.tur_product_Q - 2.0), 1e-4);

  // 3. Jarzynski equality & 2nd Law (W_diss >= 0).
  const auto jz = jarzynski_estimate({1.2, 1.5, 0.8, 2.1, 1.1, 1.4}, 1.0);
  s.require("jarzynski_second_law", jz.second_law_satisfied && jz.dissipated_work > 0.0);

  // 4. MaxCal tilting drives an equilibrium ring into a strictly dissipative current.
  const std::vector<std::vector<double>> sym_W = {
      {0.0, 1.0, 1.0},
      {1.0, 0.0, 1.0},
      {1.0, 1.0, 0.0},
  };
  const std::vector<std::vector<double>> cw_obs = {
      {0.0, +1.0, -1.0},
      {-1.0, 0.0, +1.0},
      {+1.0, -1.0, 0.0},
  };
  const auto tilted_W = maxcal_tilted_rates(sym_W, cw_obs, 0.5);
  const auto tilted_rep = analyze_markov_network(tilted_W);
  s.require("maxcal_breaks_detailed_balance", !tilted_rep.detailed_balance_satisfied);
  s.check("maxcal_exact_cycle_affinity_3", std::fabs(cycle_affinity(tilted_W, {0, 1, 2}) - 3.0), 1e-12);

  // 5. Fisher-Rao geodesic distance: d_FR(p, p) = 0, d_FR(orthogonal) = pi.
  s.check("fisher_rao_self_zero", fisher_rao_distance({0.3, 0.7}, {0.3, 0.7}), 1e-14);
  s.check("fisher_rao_orthogonal_pi",
          std::fabs(fisher_rao_distance({1.0, 0.0}, {0.0, 1.0}) - 3.14159265358979323846), 1e-12);

  // 6. Williams-Beer PID: exact XOR pure synergy (S=1, R=0) and exact COPY pure redundancy (R=1, S=0).
  std::vector<std::vector<std::vector<double>>> xor_j(2, std::vector<std::vector<double>>(2, std::vector<double>(2, 0.0)));
  xor_j[0][0][0] = 0.25;
  xor_j[0][1][1] = 0.25;
  xor_j[1][0][1] = 0.25;
  xor_j[1][1][0] = 0.25;
  const auto pid_xor = williams_beer_pid(xor_j);
  s.check("pid_xor_synergy_1bit", std::fabs(pid_xor.synergy - 1.0), 1e-12);
  s.check("pid_xor_redundancy_0", std::fabs(pid_xor.redundancy), 1e-12);

  std::vector<std::vector<std::vector<double>>> copy_j(2, std::vector<std::vector<double>>(2, std::vector<double>(2, 0.0)));
  copy_j[0][0][0] = 0.5;
  copy_j[1][1][1] = 0.5;
  const auto pid_copy = williams_beer_pid(copy_j);
  s.check("pid_copy_redundancy_1bit", std::fabs(pid_copy.redundancy - 1.0), 1e-12);
  s.check("pid_copy_synergy_0", std::fabs(pid_copy.synergy), 1e-12);

  // 7. Blahut-Arimoto on symmetric Bernoulli(1/2) Hamming distortion: R(D) = 1 - H2(D).
  const auto rd = blahut_arimoto({0.5, 0.5}, {{0.0, 1.0}, {1.0, 0.0}}, 2.0);
  const double h2 = -(rd.distortion * std::log2(rd.distortion) +
                      (1.0 - rd.distortion) * std::log2(1.0 - rd.distortion));
  s.check("blahut_arimoto_binary_hamming_exact", std::fabs(rd.rate_bits - (1.0 - h2)), 1e-6);

  return s.done();
}
