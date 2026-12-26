#include <calx/verification/check.hpp>
#include <markets/sheaf_observers/observers.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace markets::sheaf_observers;
  calx::verification::Suite s;

  // 1. Observer Sheaf (H2): unit-rescaled consistent observers (H^0 = 1) vs frustrated loop (H^0 = 0).
  const std::vector<ObserverLink> consistent_links = {
      {0, 1, 2.0, 1.0, 1.0},  // 2*p0 == p1
      {1, 2, 1.5, 1.0, 1.0},  // 1.5*p1 == p2 -> 3*p0 == p2
      {2, 0, 1.0, 3.0, 1.0},  // p2 == 3*p0 -> consistent cycle!
  };
  const auto ok_obs = evaluate_observer_sheaf(3, consistent_links, {1.0, 2.5, 2.8}, 300);
  s.require("observer_sheaf_consistent_h0_1", ok_obs.globally_consistent && ok_obs.dim_h0_consensus == 1);
  s.check("observer_sheaf_diffuses_to_agreement", ok_obs.post_diffusion_disagreement, 1e-8);

  auto frustrated_links = consistent_links;
  frustrated_links[2].scale_b = 4.0;  // 3 != 4 around cycle -> zero global consensus!
  const auto bad_obs = evaluate_observer_sheaf(3, frustrated_links, {1.0, 2.0, 3.0}, 100);
  s.require("observer_sheaf_frustrated_no_consensus", !bad_obs.globally_consistent && bad_obs.dim_h0_consensus == 0);

  // 2. Reflexive Extension (U §6.1): observation-transition commutator nonzero under nonlinear feedback.
  const auto refl = audit_reflexive_extension(1.5, 1.0, 0.4, 0.3, 0.25);
  s.require("reflexive_commutator_strictly_nonzero", refl.strictly_reflexive && refl.commutator_magnitude > 1e-3);

  // 3. Consent Factorisation (U §7.2) & Kind-Creation Move (F §10).
  const auto consent_ok = audit_consent_factorisation({{{10.0, 12.0}}, {{11.0, 13.0}}}, {9.0, 10.0});
  const auto consent_bad = audit_consent_factorisation({{{10.0, 12.0}}, {{8.0, 15.0}}}, {9.0, 10.0});
  s.require("consent_factorisation_passes", consent_ok.fully_consent_factored);
  s.require("consent_factorisation_catches_coercion",
            !consent_bad.fully_consent_factored && consent_bad.first_coercive_step == 1 &&
            consent_bad.coerced_agent == 0);

  morphe::topology::CWComplex foam;
  foam.vertices = 2;
  foam.edges = {{0, 1}};
  const auto delta_open = apply_kind_creation_move(foam, 0, 1, /*attach_settlement_face=*/false);
  s.require("kind_creation_without_face_opens_cycle", delta_open.delta_betti1 == 1 && delta_open.delta_euler == -1);

  morphe::topology::CWComplex foam2;
  foam2.vertices = 2;
  foam2.edges = {{0, 1}};
  const auto delta_closed = apply_kind_creation_move(foam2, 0, 1, /*attach_settlement_face=*/true);
  s.require("kind_creation_with_face_preserves_euler", delta_closed.delta_betti1 == 0 && delta_closed.delta_euler == 0);

  // 4. Classical U §9 cases: deposit run, cobweb bifurcation, Price equation belief selection.
  const auto run = simulate_deposit_run(50.0, 10.0, {0.0, 0.0, 0.20, 0.30, 0.40, 0.50, 0.80, 0.90}, 2);
  s.require("deposit_run_cascades_to_insolvency", run.bank_insolvent && run.depositors_withdrawn == 6);

  const auto cw_stable = simulate_cobweb(100.0, 2.0, 10.0, 1.0, 20.0, 30);
  const auto cw_explosive = simulate_cobweb(100.0, 1.0, 10.0, 1.5, 20.0, 10);
  s.require("cobweb_converges_when_ratio_lt_1",
            cw_stable.convergent &&
            std::fabs(cw_stable.price_trajectory.back() - cw_stable.equilibrium_price) < 1e-6);
  s.require("cobweb_diverges_when_ratio_gt_1",
            !cw_explosive.convergent &&
            std::fabs(cw_explosive.price_trajectory.back() - cw_explosive.equilibrium_price) > 100.0);

  const auto pr = price_equation_belief_selection({0.2, 0.5, 0.8, 0.9}, {0.25, 0.45, 0.85, 0.95},
                                                  {0.8, 1.0, 1.3, 1.5});
  s.check("price_equation_exact_identity", pr.identity_residual, 1e-14);
  s.require("price_equation_positive_selection", pr.selection_term > 0.0);

  return s.done();
}
