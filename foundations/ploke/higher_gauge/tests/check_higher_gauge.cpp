#include <calx/verification/check.hpp>
#include <ploke/higher_gauge.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace ploke::higher_gauge;
  calx::verification::Suite s;

  // 1. Crossed-module Peiffer identities for arbitrary non-commuting GL(2, R) matrices.
  const Mat g = {{1.4, 0.3}, {-0.2, 0.9}};
  const Mat h = {{0.8, 0.5}, {0.1, 1.2}};
  const Mat hp = {{1.1, -0.4}, {0.6, 0.7}};
  const auto pf = verify_peiffer_identities(g, h, hp);
  s.require("peiffer_identities_hold", pf.valid_crossed_module);
  s.check("peiffer_equivariance_zero", pf.equivariance_error, 1e-12);
  s.check("peiffer_identity_zero", pf.peiffer_identity_error, 1e-12);

  // 2. Fake-flat vs fake-curved discrete 2-gauge field + vertex gauge covariance.
  TwoGaugeField T;
  T.vertices = 3;
  T.rank = 2;
  T.edges = {
      {0, 1, {{1.2, 0.2}, {0.0, 0.9}}},
      {1, 2, {{0.9, -0.3}, {0.4, 1.1}}},
      {2, 0, {{1.0, 0.1}, {-0.2, 1.0}}},
  };
  const auto G1 = T.one_skeleton_field();
  const std::vector<OrientedStep> tri = {{0, +1}, {1, +1}, {2, +1}};
  const Mat W_tri = G1.holonomy(tri);
  // Setting H_surface == W_tri makes fake curvature vanish identically!
  T.faces = {{0, tri, W_tri, 1.0}};
  const auto flat_rep = audit_two_gauge(T);
  s.require("fake_flat_when_surface_matches_boundary", flat_rep.fake_flat);
  s.check("fake_flat_norm_zero", flat_rep.max_fake_curvature, 1e-12);
  s.check("two_gauge_covariance_exact", flat_rep.gauge_covariance_error, 1e-12);

  // Perturbing H_surface creates genuine fake curvature while preserving gauge covariance.
  T.faces[0].H_surface = {{0.0, -1.0}, {1.0, 0.0}};
  const auto curved_rep = audit_two_gauge(T);
  s.require("fake_curved_detected", !curved_rep.fake_flat && curved_rep.higher_yang_mills_action > 0.5);
  s.check("curved_two_gauge_covariance_exact", curved_rep.gauge_covariance_error, 1e-12);

  // 3. Temperley-Lieb TL_3 relations, Kauffman Yang-Baxter, and pseudo-Anosov braid entropy 2 ln(phi)!
  const auto br = audit_braid_action({1, -2}, 1.25);
  const double phi = 0.5 * (1.0 + std::sqrt(5.0));
  s.check("tl3_relations_exact", br.tl_relation_error, 1e-12);
  s.check("kauffman_yang_baxter_exact", br.yang_baxter_error, 1e-12);
  s.check("braid_conjugate_trace_invariant", br.conjugate_trace_diff, 1e-12);
  s.require("braid_reordering_noncommutative", br.reversed_commutator > 0.1);
  s.check("pseudo_anosov_entropy_is_2_ln_phi", std::fabs(br.topological_entropy - 2.0 * std::log(phi)), 1e-12);

  // Commuting / parabolic word {1, 1} has zero topological entropy.
  const auto br_triv = audit_braid_action({1, 1}, 1.25);
  s.check("parabolic_braid_zero_entropy", br_triv.topological_entropy, 1e-12);

  return s.done();
}
