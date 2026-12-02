// Checks of phainein::rep: GaugeFieldRep (Z2, ZN, U1, frustration & exact gauge invariance),
// EpistemicLatticeRep (monotone grade meet propagation, shared-origin clustering, Care-Ethics
// Deontic Scope Firewall), SpectralHodgeRep (∂1∂2 = 0, Betti/harmonic match, orthogonal Hodge
// energy conservation), ChartProjectionRep (Euclidean, ILR Aitchison isometry, StandingVector),
// and extensible RepresentationRegistry.

#include <phainein/rep/representations.hpp>

#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

using namespace phainein::ir;
using namespace phainein::rep;

namespace {

// Two triangles sharing an interior chord (edge 0->2), plus an optional extra loop edge for beta_1 = 1.
ManifestComplex make_two_triangle_complex(double phase_e0, double phase_e4) {
  ManifestComplex c;
  c.name = "two_triangles";
  c.domain_tag = "gauge_test";
  c.add_occasion({"v0", "v0", "ev", 0.0, "L", true});
  c.add_occasion({"v1", "v1", "ev", 1.0, "L", false});
  c.add_occasion({"v2", "v2", "ev", 2.0, "L", true});
  c.add_occasion({"v3", "v3", "ev", 1.0, "L", false});

  c.add_edge({"e0", "e0", "cA", "k", 0, 1, "orig_A", true, 2.0, phase_e0});
  c.add_edge({"e1", "e1", "cA", "k", 1, 2, "orig_A", false, 1.5, 0.0});
  c.add_edge({"e2", "e2", "cB", "k", 2, 3, "orig_B", false, 1.0, 0.0});
  c.add_edge({"e3", "e3", "cB", "k", 3, 0, "orig_B", true, 0.5, 0.0});
  c.add_edge({"e4", "e4", "chord", "k", 0, 2, "orig_C", false, 3.0, phase_e4});

  RelationalFace f0;
  f0.id = "tri_top";
  f0.kind = FaceKind::Coupling;
  f0.base = 0;
  f0.boundary = {{0, 1}, {1, 1}, {4, -1}};
  f0.grade = EpistemicGrade::B;
  f0.polarity = Polarity::Support;
  f0.standing = Standing::Clear;
  f0.coupling_weight = 1.0;
  c.attach_face(f0);

  RelationalFace f1;
  f1.id = "tri_bot";
  f1.kind = FaceKind::Stabilization;
  f1.base = 0;
  f1.boundary = {{4, 1}, {2, 1}, {3, 1}};
  f1.grade = EpistemicGrade::A;
  f1.polarity = Polarity::Support;
  f1.standing = Standing::Clear;
  f1.coupling_weight = 2.0;
  c.attach_face(f1);

  return c;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. GaugeFieldRep Z2: flat plaquettes => S = 0, mean_plaquette = +1, zero frustration.
  const ManifestComplex flat_c = make_two_triangle_complex(0.0, 0.0);
  const auto z2_flat = GaugeFieldRep(GaugeGroupKind::Z2, 2, 1.5).evaluate(flat_c);
  s.require("GaugeFieldRep Z2 flat complex has S=0, mean_plaquette=+1, zero frustration",
            std::fabs(z2_flat.wilson_action) < 1e-12 &&
                std::fabs(z2_flat.mean_plaquette - 1.0) < 1e-12 &&
                z2_flat.frustrated_face_indices.empty() &&
                std::fabs(z2_flat.frustration_ratio) < 1e-12);

  // 2. GaugeFieldRep Z2: frustrated contradiction plaquette (phase = pi on e0 => face 0 has trace -1, face 1 flat).
  // Exact Wilson action: beta * (w0*(1 - (-1)) + w1*(1 - 1)) = 2.0 * (1.0 * 2.0 + 0.0) = 4.0.
  const ManifestComplex frust_c = make_two_triangle_complex(std::numbers::pi, 0.0);
  const auto z2_frust = GaugeFieldRep(GaugeGroupKind::Z2, 2, 2.0).evaluate(frust_c);
  s.require("GaugeFieldRep Z2 detects frustrated contradiction plaquette (trace=-1) and exact Wilson action S=4",
            z2_frust.frustrated_face_indices == std::vector<std::size_t>({0}) &&
                std::fabs(z2_frust.faces[0].holonomy_trace - (-1.0)) < 1e-12 &&
                std::fabs(z2_frust.faces[1].holonomy_trace - 1.0) < 1e-12 &&
                std::fabs(z2_frust.wilson_action - 4.0) < 1e-12 &&
                std::fabs(z2_frust.frustration_ratio - 0.5) < 1e-12);
  s.check("GaugeFieldRep Z2 exact gauge invariance |S[U^g] - S[U]|", z2_frust.gauge_invariance_error, 1e-10);

  // 3. GaugeFieldRep U1: continuous phase pi/3 on e0 and pi/2 on e4 =>
  // face 0 holonomy = pi/3 - pi/2 = -pi/6 => trace = cos(-pi/6) = sqrt(3)/2;
  // face 1 holonomy = +pi/2 => trace = cos(pi/2) = 0.
  const ManifestComplex u1_c = make_two_triangle_complex(std::numbers::pi / 3.0, std::numbers::pi / 2.0);
  const auto u1_eval = GaugeFieldRep(GaugeGroupKind::U1, 2, 1.0).evaluate(u1_c);
  const double expected_t0 = std::cos(-std::numbers::pi / 6.0);
  const double expected_t1 = 0.0;
  const double expected_action = 1.0 * (1.0 - expected_t0) + 2.0 * (1.0 - expected_t1);
  s.check("GaugeFieldRep U1 face 0 holonomy trace matches cos(-pi/6)",
          u1_eval.faces[0].holonomy_trace - expected_t0, 1e-12);
  s.check("GaugeFieldRep U1 weighted Wilson action matches analytical formula",
          u1_eval.wilson_action - expected_action, 1e-12);
  s.check("GaugeFieldRep U1 exact gauge invariance under Haar vertex transform",
          u1_eval.gauge_invariance_error, 1e-10);

  // 4. GaugeFieldRep ZN (Z4): phase pi/2 maps to element 1 => trace = cos(pi/2) = 0.
  const auto z4_eval = GaugeFieldRep(GaugeGroupKind::ZN, 4, 1.0).evaluate(
      make_two_triangle_complex(std::numbers::pi / 2.0, 0.0));
  s.require("GaugeFieldRep Z4 quantizes pi/2 cleanly with trace=0 and exact gauge invariance",
            z4_eval.group_name == "Z4" && std::fabs(z4_eval.faces[0].holonomy_trace) < 1e-12 &&
                z4_eval.gauge_invariance_error < 1e-10);

  // 5. EpistemicLatticeRep: monotone grade meet propagation (upstream C sharing carrier with downstream A -> C).
  ManifestComplex epi;
  epi.name = "epistemic_chain";
  epi.add_occasion({"o0", "o0", "ev", 0.0, "L", true});
  epi.add_occasion({"o1", "o1", "ev", 1.0, "L", false});
  epi.add_occasion({"o2", "o2", "ev", 2.0, "L", false});
  epi.add_occasion({"o3", "o3", "ev", 3.0, "L", true});
  epi.add_edge({"e0", "e0", "shared_carrier", "k", 0, 1, "origin_1", true, 1.0, 0.0});
  epi.add_edge({"e1", "e1", "aux_a", "k", 1, 0, "origin_1", false, 1.0, 0.0});
  epi.add_edge({"e2", "e2", "shared_carrier", "k", 1, 2, "origin_1", false, 1.0, 0.0});
  epi.add_edge({"e3", "e3", "aux_b", "k", 2, 1, "origin_2", false, 1.0, 0.0});
  epi.add_edge({"e4", "e4", "indep_carrier", "k", 2, 3, "origin_3", true, 1.0, 0.0});
  epi.add_edge({"e5", "e5", "indep_back", "k", 3, 2, "origin_3", false, 1.0, 0.0});

  RelationalFace f_c;
  f_c.id = "upstream_C";
  f_c.kind = FaceKind::Coupling;
  f_c.base = 0;
  f_c.boundary = {{0, 1}, {1, 1}};
  f_c.grade = EpistemicGrade::C;
  f_c.polarity = Polarity::Support;
  f_c.standing = Standing::Clear;
  f_c.vintage_lag = 3.0;
  epi.attach_face(f_c);

  RelationalFace f_a;
  f_a.id = "downstream_A";
  f_a.kind = FaceKind::Coupling;
  f_a.base = 1;
  f_a.boundary = {{2, 1}, {3, 1}};
  f_a.grade = EpistemicGrade::A;
  f_a.polarity = Polarity::Support;
  f_a.standing = Standing::Clear;
  f_a.vintage_lag = 7.0;
  epi.attach_face(f_a);

  RelationalFace f_ind;
  f_ind.id = "independent_B";
  f_ind.kind = FaceKind::Coupling;
  f_ind.base = 2;
  f_ind.boundary = {{4, 1}, {5, 1}};
  f_ind.grade = EpistemicGrade::B;
  f_ind.polarity = Polarity::Support;
  f_ind.standing = Standing::Clear;
  f_ind.vintage_lag = 1.0;
  epi.attach_face(f_ind);

  // Attach 1-cell Stabilization faces stabilizing Coupling faces {0, 1} and {2} cleanly.
  const std::size_t e6 = epi.add_edge({"e6", "e6", "stab_01", "k", 2, 0, "", false, 1.0, 0.0});
  const std::size_t e7 = epi.add_edge({"e7", "e7", "stab_2", "k", 3, 2, "", false, 1.0, 0.0});
  RelationalFace f_stab01;
  f_stab01.id = "stab_01";
  f_stab01.kind = FaceKind::Stabilization;
  f_stab01.base = 0;
  f_stab01.boundary = {{0, 1}, {2, 1}, {e6, 1}};
  f_stab01.grade = EpistemicGrade::A;
  f_stab01.polarity = Polarity::Support;
  f_stab01.standing = Standing::Clear;
  f_stab01.vintage_lag = 0.0;
  epi.attach_face(f_stab01);

  RelationalFace f_stab2;
  f_stab2.id = "stab_2";
  f_stab2.kind = FaceKind::Stabilization;
  f_stab2.base = 2;
  f_stab2.boundary = {{4, 1}, {e7, 1}};
  f_stab2.grade = EpistemicGrade::A;
  f_stab2.polarity = Polarity::Support;
  f_stab2.standing = Standing::Clear;
  f_stab2.vintage_lag = 0.0;
  epi.attach_face(f_stab2);

  const auto epi_eval = EpistemicLatticeRep{}.evaluate(epi);
  s.require("EpistemicLatticeRep propagates upstream C into downstream A sharing carrier while keeping independent B intact",
            epi_eval.declared_grades[1] == EpistemicGrade::A &&
                epi_eval.effective_grades[0] == EpistemicGrade::C &&
                epi_eval.effective_grades[1] == EpistemicGrade::C &&
                epi_eval.effective_grades[2] == EpistemicGrade::B &&
                epi_eval.aggregate_grade == EpistemicGrade::C &&
                std::fabs(epi_eval.max_vintage_lag - 7.0) < 1e-12);

  // 6. EpistemicLatticeRep: shared-origin clustering detects double-counted origin_1 across faces {0, 1}.
  s.require("EpistemicLatticeRep clusters shared origin {0, 1} and counts 2 independent origin classes",
            epi_eval.shared_origin_clusters == std::vector<std::vector<std::size_t>>({{0, 1}}) &&
                epi_eval.independent_origin_count == 2 &&
                epi_eval.standing == Standing::Clear && epi_eval.deontic_clean);

  // 7. Care-Ethics Deontic Scope Firewall: IntimateIdentity vetoed -> Untenable.
  ManifestComplex intimate = flat_c;
  intimate.faces[0].scope = DeonticScope::IntimateIdentity;
  const auto int_eval = EpistemicLatticeRep{}.evaluate(intimate);
  s.require("Care-Ethics Deontic Firewall vetoes IntimateIdentity scope as Untenable",
            !int_eval.deontic_clean && int_eval.deontic_violations.size() == 1 &&
                int_eval.deontic_violations[0].face_index == 0 &&
                int_eval.standing == Standing::Untenable);

  // 8. Care-Ethics Deontic Scope Firewall: coercive Conflict on UnconditionalFloor vetoed -> Untenable,
  //    while non-coercive Support on UnconditionalFloor is clean -> Clear!
  ManifestComplex floor_coercive = flat_c;
  floor_coercive.faces[0].scope = DeonticScope::UnconditionalFloor;
  floor_coercive.faces[0].polarity = Polarity::Conflict;
  const auto fc_eval = EpistemicLatticeRep{}.evaluate(floor_coercive);

  ManifestComplex floor_support = flat_c;
  floor_support.faces[0].scope = DeonticScope::UnconditionalFloor;
  floor_support.faces[0].polarity = Polarity::Support;
  const auto fs_eval = EpistemicLatticeRep{}.evaluate(floor_support);
  s.require("Care-Ethics Firewall vetoes coercive UnconditionalFloor conflict while admitting supportive floor",
            !fc_eval.deontic_clean && fc_eval.standing == Standing::Untenable &&
                fs_eval.deontic_clean && fs_eval.standing == Standing::Clear);

  // 9. Care-Ethics Deontic Scope Firewall: VoluntaryPool allows admissible Support+Conflict -> Arguable!
  ManifestComplex voluntary = flat_c;
  voluntary.faces[0].scope = DeonticScope::VoluntaryPool;
  voluntary.faces[0].polarity = Polarity::Conflict;
  voluntary.faces[1].scope = DeonticScope::VoluntaryPool;
  voluntary.faces[1].polarity = Polarity::Support;
  const auto vol_eval = EpistemicLatticeRep{}.evaluate(voluntary);
  s.require("VoluntaryPool permits admissible conflict without deontic violation, yielding Arguable standing",
            vol_eval.deontic_clean && vol_eval.deontic_violations.empty() &&
                vol_eval.standing == Standing::Arguable);

  // 10. SpectralHodgeRep: exact ∂1 ∂2 = 0, harmonic dimensions match Betti numbers, and orthogonal
  //     Hodge decomposition on a complex with non-trivial Gradient + Curl + Harmonic components!
  // Build two_triangles + an extra edge e5 (0 -> 2) creating a genuine 1-cycle (beta_1 = 1)!
  ManifestComplex hodge_c = flat_c;
  hodge_c.add_edge({"e5", "e5", "loop_bypass", "k", 0, 2, "orig_D", false, -2.5, 0.0});
  const auto hodge_diag = hodge_c.diagnose();
  const auto hodge = SpectralHodgeRep(CochainSource::EdgeWeight).evaluate(hodge_c);
  const double frac_sum = hodge.gradient_fraction + hodge.curl_fraction + hodge.harmonic_fraction;
  s.check("SpectralHodgeRep verifies exact topological identity ||d1 * d2||_F == 0",
          hodge.boundary_squared_norm, 1e-14);
  s.require("SpectralHodgeRep harmonic kernel dimensions match exact Betti numbers (1, 1, 0)",
            hodge.harmonic_dim_h0 == hodge_diag.betti[0] &&
                hodge.harmonic_dim_h1 == hodge_diag.betti[1] &&
                hodge.harmonic_dim_h2 == hodge_diag.betti[2] &&
                hodge.harmonic_dim_h0 == 1 && hodge.harmonic_dim_h1 == 1 && hodge.harmonic_dim_h2 == 0);
  s.check("SpectralHodgeRep Hodge energy conservation (grad + curl + harm == 1.0)",
          frac_sum - 1.0, 1e-12);
  s.check("SpectralHodgeRep pairwise orthogonality of Gradient, Curl, Harmonic components",
          hodge.orthogonality_error, 1e-12);
  s.check("SpectralHodgeRep harmonic component lies in ker(L1)",
          hodge.harmonic_residual_norm, 1e-11);
  s.require("SpectralHodgeRep captures non-zero Gradient, Curl, and Harmonic components simultaneously",
            hodge.gradient_fraction > 1e-4 && hodge.curl_fraction > 1e-4 && hodge.harmonic_fraction > 1e-4);

  // 11. ChartProjectionRep: Euclidean projection orders by time and extracts 4 features cleanly.
  const auto euclid_chart = ChartProjectionRep(ChartKind::Euclidean).evaluate(flat_c);
  s.require("ChartProjectionRep Euclidean produces time-ordered 4D coordinates with subject/context ids",
            euclid_chart.times.size() == 4 && euclid_chart.times[0] == 0.0 &&
                euclid_chart.times[3] == 2.0 && euclid_chart.coordinate_names.size() == 4 &&
                euclid_chart.coordinates[0].size() == 4 && euclid_chart.subject_ids.size() == 4);

  // 12. ChartProjectionRep: SimplexILR exact Aitchison-to-Euclidean isometry check.
  const std::array<double, 3> p = {0.6, 0.3, 0.1};
  const std::array<double, 3> q = {0.2, 0.5, 0.3};
  const auto zp = ilr_transform(p);
  const auto zq = ilr_transform(q);
  // Compute exact Aitchison distance d_A(p, q).
  auto clr = [](const std::array<double, 3>& x) {
    const double m = (std::log(x[0]) + std::log(x[1]) + std::log(x[2])) / 3.0;
    return std::array<double, 3>{std::log(x[0]) - m, std::log(x[1]) - m, std::log(x[2]) - m};
  };
  const auto cp = clr(p), cq = clr(q);
  const double d_aitchison = std::sqrt((cp[0] - cq[0]) * (cp[0] - cq[0]) +
                                       (cp[1] - cq[1]) * (cp[1] - cq[1]) +
                                       (cp[2] - cq[2]) * (cp[2] - cq[2]));
  const double d_euclid = std::hypot(zp[0] - zq[0], zp[1] - zq[1]);
  const auto ilr_chart = ChartProjectionRep(ChartKind::SimplexILR).evaluate(flat_c);
  s.check("ilr_transform preserves exact Aitchison distance isometrically",
          d_euclid - d_aitchison, 1e-12);
  s.require("ChartProjectionRep SimplexILR produces finite 2D coordinates",
            ilr_chart.coordinates.size() == 4 && ilr_chart.coordinates[0].size() == 2 &&
                std::isfinite(ilr_chart.coordinates[0][0]) && std::isfinite(ilr_chart.coordinates[0][1]));

  // 13. ChartProjectionRep: StandingVector produces normalized 4-valued simplex vectors.
  const auto stand_chart = ChartProjectionRep(ChartKind::StandingVector).evaluate(voluntary);
  const double sv_sum = stand_chart.coordinates[0][0] + stand_chart.coordinates[0][1] +
                        stand_chart.coordinates[0][2] + stand_chart.coordinates[0][3];
  s.require("ChartProjectionRep StandingVector produces normalized 4-valued standing vectors",
            stand_chart.coordinates.size() == 4 && stand_chart.coordinate_names.size() == 4 &&
                std::fabs(sv_sum - 1.0) < 1e-12);

  // 14. RepresentationRegistry: built-ins + custom plugin registration + evaluate_all bundle.
  RepresentationRegistry reg;
  reg.register_representation("custom_euler_rep", [](const ManifestComplex& c) {
    const auto d = c.diagnose();
    RepresentationSummary sum;
    sum.representation_name = "custom_euler_rep";
    sum.algebraic_target = "Euler characteristic scalar invariant Z";
    sum.scalar_metrics["euler_chi"] = static_cast<double>(d.euler_chi);
    sum.loss_manifest = {"custom_euler_rep", "Z", {"Euler characteristic chi"}, {"everything else"}, false};
    return sum;
  });
  const auto bundle = reg.evaluate_all(frust_c);
  const auto custom_res = reg.evaluate("custom_euler_rep", frust_c);
  s.require("RepresentationRegistry pre-registers 5 built-ins, accepts custom plugin, and runs evaluate_all",
            reg.has("gauge_z2") && reg.has("gauge_u1") && reg.has("epistemic_lattice") &&
                reg.has("spectral_hodge") && reg.has("chart_projection") &&
                reg.has("custom_euler_rep") && bundle.size() == 6 &&
                std::fabs(custom_res.scalar_metrics.at("euler_chi") - 1.0) < 1e-12);

  // 15. C2 regression: two independent-origin Coupling faces corroborated by a Stabilization bridge
  //     yield independent_origin_count == 2 (not collapsed to 1!).
  {
    ManifestComplex labs;
    labs.name = "two_labs_corroborated";
    labs.add_occasion({"ev", "ev", "event", 0.0, "L", true});
    labs.add_occasion({"cl", "cl", "claim", 0.0, "L", true});
    labs.add_occasion({"a", "a", "chan", 0.0, "L", true});
    labs.add_occasion({"b", "b", "chan", 0.0, "L", true});
    const std::size_t e_sp = labs.add_edge({"sp", "sp", "sp", "k", 0, 1, "", true, 1.0, 0.0});
    const std::size_t e_a0 = labs.add_edge({"a0", "a0", "cA", "k", 0, 2, "lab_1", true, 1.0, 0.0});
    const std::size_t e_a1 = labs.add_edge({"a1", "a1", "cA", "k", 2, 1, "lab_1", false, 1.0, 0.0});
    const std::size_t e_b0 = labs.add_edge({"b0", "b0", "cB", "k", 0, 3, "lab_2", true, 1.0, 0.0});
    const std::size_t e_b1 = labs.add_edge({"b1", "b1", "cB", "k", 3, 1, "lab_2", false, 1.0, 0.0});
    const std::size_t e_br = labs.add_edge({"br", "br", "st", "k", 2, 3, "", false, 1.0, 0.0});
    labs.attach_face({"fa", "A", FaceKind::Coupling, 0, {{e_a0, 1}, {e_a1, 1}, {e_sp, -1}}, "m",
                      EpistemicGrade::A, Standing::Clear, Polarity::Support});
    labs.attach_face({"fb", "B", FaceKind::Coupling, 0, {{e_b0, 1}, {e_b1, 1}, {e_sp, -1}}, "m",
                      EpistemicGrade::B, Standing::Clear, Polarity::Support});
    labs.attach_face({"fs", "S", FaceKind::Stabilization, 2, {{e_br, 1}, {e_b1, 1}, {e_a1, -1}}, "m",
                      EpistemicGrade::A, Standing::Clear, Polarity::Support});
    const auto lab_eval = EpistemicLatticeRep{}.evaluate(labs);
    s.require("C2: EpistemicLatticeRep counts 2 independent origins for two corroborated labs",
              lab_eval.shared_origin_clusters.empty() && lab_eval.independent_origin_count == 2 &&
                  lab_eval.unstabilized_faces.empty() && lab_eval.standing == Standing::Clear);
  }

  // 16. C4 regression: GaugeFieldRep Z2 parity (theta <-> -theta), 2*pi periodicity, Z2 == ZN(2), and order validation.
  {
    const std::vector<double> test_phases = {
        -0.1, 0.1, 2.0 * std::numbers::pi - 0.1,
        -0.75 * std::numbers::pi, 0.75 * std::numbers::pi,
        0.5 * std::numbers::pi, -0.5 * std::numbers::pi};
    bool z2_laws_ok = true;
    for (double ph : test_phases) {
      const auto c_pos = make_two_triangle_complex(ph, 0.0);
      const auto c_neg = make_two_triangle_complex(-ph, 0.0);
      const auto r_z2 = GaugeFieldRep(GaugeGroupKind::Z2, 2, 1.0).evaluate(c_pos);
      const auto r_z2_neg = GaugeFieldRep(GaugeGroupKind::Z2, 2, 1.0).evaluate(c_neg);
      const auto r_zn2 = GaugeFieldRep(GaugeGroupKind::ZN, 2, 1.0).evaluate(c_pos);
      if (std::fabs(r_z2.faces[0].holonomy_trace - r_z2_neg.faces[0].holonomy_trace) > 1e-12) z2_laws_ok = false;
      if (std::fabs(r_z2.faces[0].holonomy_trace - r_zn2.faces[0].holonomy_trace) > 1e-12) z2_laws_ok = false;
      if (std::fabs(r_z2.wilson_action - r_zn2.wilson_action) > 1e-12) z2_laws_ok = false;
    }
    const auto r_small_neg = GaugeFieldRep(GaugeGroupKind::Z2, 2, 1.0).evaluate(make_two_triangle_complex(-0.1, 0.0));
    const auto r_period = GaugeFieldRep(GaugeGroupKind::Z2, 2, 1.0).evaluate(
        make_two_triangle_complex(2.0 * std::numbers::pi - 0.1, 0.0));
    z2_laws_ok = z2_laws_ok && std::fabs(r_small_neg.faces[0].holonomy_trace - 1.0) < 1e-12 &&
                 std::fabs(r_period.faces[0].holonomy_trace - 1.0) < 1e-12;

    bool threw_order_1 = false;
    try {
      (void)GaugeFieldRep(GaugeGroupKind::ZN, 1, 1.0);
    } catch (const std::invalid_argument&) {
      threw_order_1 = true;
    }
    bool threw_order_big = false;
    try {
      const std::size_t too_big = static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()) + 1ULL;
      (void)GaugeFieldRep(GaugeGroupKind::ZN, too_big, 1.0);
    } catch (const std::invalid_argument&) {
      threw_order_big = true;
    }
    s.require("C4: GaugeFieldRep Z2 satisfies parity, 2*pi-periodicity, Z2==ZN(2), and validates order bounds",
              z2_laws_ok && threw_order_1 && threw_order_big);
  }

  // 17. C7 regression: DefeatedRival excluded from conflict/grade/lag/UnconditionalFloor violation in EpistemicLatticeRep.
  {
    ManifestComplex c_def = flat_c;
    RelationalFace rival;
    rival.id = "defeated_rival";
    rival.kind = FaceKind::BoundaryExclusion;
    rival.boundary_subkind = BoundarySubkind::DefeatedRival;
    rival.base = 0;
    rival.boundary = {{0, 1}, {1, 1}, {4, -1}};
    rival.grade = EpistemicGrade::C;
    rival.polarity = Polarity::Conflict;
    rival.standing = Standing::Untenable;
    rival.scope = DeonticScope::UnconditionalFloor;
    rival.vintage_lag = 50.0;
    c_def.attach_face(rival);
    const auto def_eval = EpistemicLatticeRep{}.evaluate(c_def);
    s.require("C7: EpistemicLatticeRep isolates DefeatedRival from conflict, grade, lag, and UnconditionalFloor firewall",
              def_eval.deontic_clean && def_eval.deontic_violations.empty() &&
                  def_eval.standing == Standing::Clear &&
                  def_eval.aggregate_grade == EpistemicGrade::B &&
                  std::fabs(def_eval.max_vintage_lag) < 1e-12);
  }

  // 18. C8 & M5 regression: SpectralHodgeRep rejects NaN/Inf cochain & invalid zero_tolerance; Q_r Q_r^T projection
  //     remains exact on rank-deficient duplicate-edge / dependent-face complexes.
  {
    bool threw_nan_cochain = false;
    try {
      const std::vector<double> bad_w = {1.0, std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0, 0.0};
      (void)SpectralHodgeRep{}.evaluate(flat_c, bad_w);
    } catch (const std::invalid_argument&) {
      threw_nan_cochain = true;
    }
    bool threw_bad_tol = false;
    try {
      (void)SpectralHodgeRep(CochainSource::EdgeWeight, 0.0).evaluate(flat_c);
    } catch (const std::invalid_argument&) {
      threw_bad_tol = true;
    }
    // Duplicate face (linearly dependent d2 columns) + disconnected extra vertex (rank-deficient d1^T).
    ManifestComplex dep = hodge_c;
    dep.add_occasion({"v_iso", "iso", "ev", 3.0, "L", false});
    dep.attach_face(dep.faces[0]);  // exact duplicate column in d2!
    const auto dep_hodge = SpectralHodgeRep(CochainSource::EdgeWeight).evaluate(dep);
    const double dep_sum = dep_hodge.gradient_fraction + dep_hodge.curl_fraction + dep_hodge.harmonic_fraction;
    s.require("C8 & M5: SpectralHodgeRep rejects NaN cochain / bad tol and stays exact on rank-deficient d1/d2",
              threw_nan_cochain && threw_bad_tol &&
                  dep_hodge.harmonic_dim_h0 == 2 && dep_hodge.harmonic_dim_h1 == 1 &&
                  dep_hodge.harmonic_dim_h2 == 1 &&
                  std::fabs(dep_sum - 1.0) < 1e-12 &&
                  dep_hodge.orthogonality_error < 1e-12 &&
                  dep_hodge.harmonic_residual_norm < 1e-11);
  }

  // 19. M6 regression: 2-vertex abelian gauge invariance self-check guarantees non-constant transform g[0] != g[1].
  {
    ManifestComplex two_v;
    two_v.name = "two_vertex_digon";
    two_v.add_occasion({"u", "u", "ev", 0.0, "L", true});
    two_v.add_occasion({"v", "v", "ev", 1.0, "L", true});
    two_v.add_edge({"e0", "e0", "c", "k", 0, 1, "o", true, 1.0, std::numbers::pi});
    two_v.add_edge({"e1", "e1", "c", "k", 1, 0, "o", true, 1.0, 0.0});
    two_v.attach_face({"f0", "digon", FaceKind::Coupling, 0, {{0, 1}, {1, 1}}, "m",
                       EpistemicGrade::A, Standing::Clear, Polarity::Support});
    const auto g_z2 = GaugeFieldRep(GaugeGroupKind::Z2, 2, 1.0).evaluate(two_v);
    const auto g_u1 = GaugeFieldRep(GaugeGroupKind::U1, 2, 1.0).evaluate(two_v);
    s.require("M6: V=2 abelian gauge invariance check executes cleanly for Z2 and U1",
              g_z2.gauge_invariance_error < 1e-12 && g_u1.gauge_invariance_error < 1e-12 &&
                  std::fabs(g_z2.faces[0].holonomy_trace - (-1.0)) < 1e-12);
  }

  return s.done();
}
