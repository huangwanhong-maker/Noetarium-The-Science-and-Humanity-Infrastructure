#include <calx/verification/check.hpp>
#include <ploke/sheaf_gauge.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace ploke::sheaf_gauge;
  calx::verification::Suite s;

  // 1. Cellular sheaf on a 3-cycle: flat scalar sheaf (H^0 = 1) vs frustrated Z2 twisted sheaf (H^0 = 0, H^1 = 1).
  CellularSheaf flat;
  flat.vertex_dims = {1, 1, 1};
  flat.edges = {
      {0, 1, 1, 1.0, {{1.0}}, {{1.0}}},
      {1, 2, 1, 1.0, {{1.0}}, {{1.0}}},
      {2, 0, 1, 1.0, {{1.0}}, {{1.0}}},
  };
  const auto flat_coh = analyze_sheaf(flat);
  s.require("flat_sheaf_h0_is_1", flat_coh.dim_h0 == 1);
  s.require("flat_sheaf_h1_is_1", flat_coh.dim_h1 == 1);

  CellularSheaf twisted = flat;
  twisted.edges[2].restrict_head = {{-1.0}};  // antiparallel twist around loop -> irreconcilable!
  const auto tw_coh = analyze_sheaf(twisted);
  s.require("twisted_sheaf_no_global_section", tw_coh.dim_h0 == 0);
  s.require("twisted_sheaf_zero_h1_on_3edge_rank3", tw_coh.dim_h1 == 0);

  // Harmonic diffusion on flat sheaf converges monotonically to mean consensus (1+4+7)/3 = 4.
  const auto diff = diffuse_sheaf(flat, {1.0, 4.0, 7.0}, 200, 0.1);
  s.require("sheaf_diffusion_monotone", diff.energy_monotone_nonincreasing);
  s.check("sheaf_diffusion_reaches_consensus", diff.final_disagreement_energy, 1e-10);
  s.check("sheaf_consensus_value_4", std::fabs(diff.final_section[0] - 4.0), 1e-5);
  s.check("robinson_distance_exact", std::fabs(diff.robinson_consistency_distance - std::sqrt(18.0)), 1e-8);

  // 2. Non-Abelian GL(2, R) lattice gauge invariance of Wilson loop trace & determinant.
  NonAbelianGaugeField G;
  G.vertices = 3;
  G.rank = 2;
  G.edges = {
      {0, 1, {{1.2, 0.3}, {0.1, 0.9}}},
      {1, 2, {{0.8, -0.4}, {0.5, 1.1}}},
      {2, 0, {{1.0, 0.2}, {-0.3, 1.3}}},
  };
  G.faces = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};

  const std::vector<DenseMat> g = {
      {{2.0, 0.5}, {-0.2, 1.5}},
      {{0.7, -0.3}, {0.4, 1.2}},
      {{1.3, 0.8}, {0.1, 0.6}},
  };
  const auto Gp = G.regauged(g);
  const auto wl1 = wilson_loop(G, G.faces[0].boundary);
  const auto wl2 = wilson_loop(Gp, Gp.faces[0].boundary);
  s.check("nonabelian_wilson_trace_gauge_invariant", std::fabs(wl1.trace - wl2.trace), 1e-12);
  s.check("nonabelian_wilson_det_gauge_invariant", std::fabs(wl1.determinant - wl2.determinant), 1e-12);
  s.check("nonabelian_abelianized_deficit_invariant",
          std::fabs(wl1.abelian_log_deficit - wl2.abelian_log_deficit), 1e-12);

  // Rung 4 fault localization on two triangles sharing edge 1, with edge 1 perturbed.
  NonAbelianGaugeField diamond;
  diamond.vertices = 4;
  diamond.rank = 2;
  const DenseMat I2 = {{1.0, 0.0}, {0.0, 1.0}};
  const DenseMat fault = {{0.0, -1.0}, {1.0, 0.0}};  // 90-degree SO(2) fault on shared diagonal edge 1
  diamond.edges = {
      {0, 1, I2},     // 0
      {1, 2, fault},  // 1 (shared fault edge)
      {2, 0, I2},     // 2
      {1, 3, I2},     // 3
      {3, 2, I2},     // 4
  };
  diamond.faces = {
      {{{0, +1}, {1, +1}, {2, +1}}, 1.0},
      {{{3, +1}, {4, +1}, {1, -1}}, 1.0},
  };
  const auto ym = audit_yang_mills(diamond, 1.0);
  s.require("ym_both_faces_frustrated", ym.frustrated_faces.size() == 2);
  s.require("rung4_localizes_exact_fault_edge_1",
            ym.fault_suspect_edges.size() == 1 && ym.fault_suspect_edges[0] == 1);

  // 3. ADR 0281 Simplicial Hodge-Dirac D^2 == diag(L0, L1, L2) on filled triangle vs hollow triangle.
  morphe::topology::CWComplex filled;
  filled.vertices = 3;
  filled.edges = {{0, 1}, {1, 2}, {2, 0}};
  filled.faces = {{0, {{0, +1}, {1, +1}, {2, +1}}}};
  const auto hd_filled = build_hodge_dirac(filled);
  s.check("hodge_dirac_squaring_filled", hd_filled.squaring_error, 1e-12);
  s.require("filled_triangle_betti_1_0_0",
            hd_filled.betti0 == 1 && hd_filled.betti1 == 0 && hd_filled.betti2 == 0);

  morphe::topology::CWComplex hollow = filled;
  hollow.faces.clear();
  const auto hd_hollow = build_hodge_dirac(hollow);
  s.check("hodge_dirac_squaring_hollow", hd_hollow.squaring_error, 1e-12);
  s.require("hollow_triangle_betti_1_1_0",
            hd_hollow.betti0 == 1 && hd_hollow.betti1 == 1 && hd_hollow.betti2 == 0);

  // 4. Dual-Place Mod-p ATF: det_R(A) = 6 != 0 yet singular at p=2 and p=3, invertible at p=5,7,11,13!
  const auto atf = audit_dual_place_atf({{3, 0}, {0, 2}});
  s.check("atf_real_det_is_6", std::fabs(atf.real_determinant - 6.0), 1e-12);
  s.require("atf_singular_at_2_and_3",
            atf.singular_primes.size() == 2 && atf.singular_primes[0] == 2 && atf.singular_primes[1] == 3);

  return s.done();
}
