// Checks of phainein::ir: ManifestComplex CW validity, Euler characteristic and Betti numbers,
// SHA-256 fixity sensitivity, split_face retriangulation, flip_face_annotation, topological gluing,
// unstabilized coupling detection, shared-origin pair detection, and Bulk-Boundary readout.

#include <phainein/ir/complex.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace phainein::ir;

namespace {

ManifestComplex make_square_disk(const std::string& prefix, const std::string& origin) {
  ManifestComplex c;
  c.name = prefix + "_square";
  c.domain_tag = "test";
  c.add_occasion({prefix + "_v0", "v0", "event", 0.0, "L0", true});
  c.add_occasion({prefix + "_v1", "v1", "obs", 1.0, "L0", false});
  c.add_occasion({prefix + "_v2", "v2", "claim", 2.0, "L0", true});
  c.add_occasion({prefix + "_v3", "v3", "audit", 1.0, "L0", false});

  c.add_edge({prefix + "_e0", "e0", "c0", "chan", 0, 1, origin, true, 1.0, 0.0});
  c.add_edge({prefix + "_e1", "e1", "c1", "chan", 1, 2, origin, false, 1.0, 0.0});
  c.add_edge({prefix + "_e2", "e2", "c2", "chan", 2, 3, origin, false, 1.0, 0.0});
  c.add_edge({prefix + "_e3", "e3", "c3", "chan", 3, 0, origin, true, 1.0, 0.0});

  RelationalFace f;
  f.id = prefix + "_f0";
  f.label = "square_face";
  f.kind = FaceKind::Coupling;
  f.base = 0;
  f.boundary = {{0, 1}, {1, 1}, {2, 1}, {3, 1}};
  f.mechanism = "direct_coupling";
  f.grade = EpistemicGrade::A;
  f.standing = Standing::Clear;
  f.polarity = Polarity::Support;
  f.vintage_lag = 1.5;
  f.coupling_weight = 1.0;
  c.attach_face(f);
  return c;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. Epistemic grade meet-semilattice laws.
  s.require("grade_meet satisfies C < B < A meet-semilattice ordering",
            grade_meet(EpistemicGrade::A, EpistemicGrade::B) == EpistemicGrade::B &&
                grade_meet(EpistemicGrade::B, EpistemicGrade::C) == EpistemicGrade::C &&
                grade_meet(EpistemicGrade::A, EpistemicGrade::A) == EpistemicGrade::A &&
                std::string(grade_name(EpistemicGrade::B)) == "B" &&
                std::string(standing_name(Standing::Arguable)) == "Arguable");

  // 2. Filled square disk: V=4, E=4, F=1 => chi=1, Betti=(1, 0, 0).
  ManifestComplex sq = make_square_disk("sq", "orig_alpha");
  std::string err;
  const auto diag_sq = sq.diagnose();
  s.require("filled square ManifestComplex validates cleanly with lossless CWComplex",
            sq.validate(&err) && diag_sq.valid && diag_sq.vertices == 4 && diag_sq.edges == 4 &&
                diag_sq.faces == 1 && diag_sq.euler_chi == 1);
  s.require("filled square Betti numbers match contractible disk (1, 0, 0)",
            diag_sq.betti == std::vector<std::size_t>({1, 0, 0}));

  // 3. Unfilled hollow loop: V=3, E=3, F=0 => chi=0, Betti=(1, 1).
  ManifestComplex loop;
  loop.name = "hollow_triangle";
  loop.add_occasion({"a", "a", "ev", 0.0, "L", true});
  loop.add_occasion({"b", "b", "ev", 1.0, "L", false});
  loop.add_occasion({"c", "c", "ev", 2.0, "L", true});
  loop.add_edge({"e0", "e0", "ch", "k", 0, 1, "", false, 1.0, 0.0});
  loop.add_edge({"e1", "e1", "ch", "k", 1, 2, "", false, 1.0, 0.0});
  loop.add_edge({"e2", "e2", "ch", "k", 2, 0, "", false, 1.0, 0.0});
  const auto diag_loop = loop.diagnose();
  s.require("hollow 1-cycle loop has chi=0 and Betti=(1, 1)",
            diag_loop.valid && diag_loop.euler_chi == 0 &&
                diag_loop.betti == std::vector<std::size_t>({1, 1}));

  // 4. Open face boundary rejected by attach_face and validate().
  bool threw_open = false;
  try {
    RelationalFace bad;
    bad.id = "open_face";
    bad.base = 0;
    bad.boundary = {{0, 1}, {1, 1}};  // ends at 2 != 0
    loop.attach_face(bad);
  } catch (const std::invalid_argument&) {
    threw_open = true;
  }
  ManifestComplex broken = loop;
  RelationalFace raw_bad;
  raw_bad.id = "raw_open";
  raw_bad.base = 0;
  raw_bad.boundary = {{0, 1}, {1, 1}};
  broken.faces.push_back(raw_bad);
  std::string broken_reason;
  s.require("open face boundary is rejected by both attach_face and validate",
            threw_open && !broken.validate(&broken_reason) && !broken_reason.empty());

  // 5. SHA-256 fixity determinism & sensitivity.
  const std::string d_orig = sq.digest_hex();
  const std::string d_same = make_square_disk("sq", "orig_alpha").digest_hex();
  ManifestComplex sq_perturbed = sq;
  sq_perturbed.edges[1].transport_phase = 0.25;
  s.require("SHA-256 digest is 64 hex chars, deterministic, and sensitive to edge phase",
            d_orig.size() == 64 && d_orig == d_same && sq_perturbed.digest_hex() != d_orig);

  // 6. split_face retriangulation: splits square (0-1-2-3-0) along chord (0 -> 2).
  ManifestComplex split_sq = sq;
  const auto orig_chain = morphe::topology::CWComplex::abelianise(split_sq.faces[0].boundary);
  WorldlineEdge chord;
  chord.id = "diag_0_2";
  chord.carrier_id = "fold_split";
  chord.origin_id = "orig_alpha";
  RelationalFace left_meta;
  left_meta.id = "left_basin";
  left_meta.kind = FaceKind::Coupling;
  left_meta.grade = EpistemicGrade::B;
  left_meta.polarity = Polarity::Support;
  left_meta.standing = Standing::Clear;
  RelationalFace right_meta;
  right_meta.id = "right_basin";
  right_meta.kind = FaceKind::Stabilization;
  right_meta.grade = EpistemicGrade::B;
  right_meta.polarity = Polarity::Support;
  right_meta.standing = Standing::Clear;

  const auto [l_idx, r_idx] = split_sq.split_face(0, 0, 2, chord, left_meta, right_meta);
  const auto diag_split = split_sq.diagnose();

  // Verify exact cellular boundary sum: ∂F_L + ∂F_R == ∂F_orig (chord cancels).
  std::map<std::size_t, long long> sum_coeff;
  for (const auto& step : split_sq.faces[l_idx].boundary) sum_coeff[step.edge] += step.sign;
  for (const auto& step : split_sq.faces[r_idx].boundary) sum_coeff[step.edge] += step.sign;
  bool boundary_sum_exact = (sum_coeff[4] == 0);  // chord edge 4 cancels identically
  for (const auto& e : orig_chain) {
    if (sum_coeff[e.index] != e.value) boundary_sum_exact = false;
  }
  s.require("split_face retriangulation preserves validity, chi=1, Betti=(1,0,0), and exact boundary sum",
            l_idx == 0 && r_idx == 1 && diag_split.valid && diag_split.vertices == 4 &&
                diag_split.edges == 5 && diag_split.faces == 2 && diag_split.euler_chi == 1 &&
                diag_split.betti == std::vector<std::size_t>({1, 0, 0}) && boundary_sum_exact);

  // 7. flip_face_annotation updates face fields and changes SHA-256 digest.
  const std::string before_flip = split_sq.digest_hex();
  split_sq.flip_face_annotation(l_idx, EpistemicGrade::C, Polarity::Conflict, Standing::Arguable);
  const std::string after_flip = split_sq.digest_hex();
  s.require("flip_face_annotation mutates grade/polarity/standing and updates SHA-256 digest",
            split_sq.faces[l_idx].grade == EpistemicGrade::C &&
                split_sq.faces[l_idx].polarity == Polarity::Conflict &&
                split_sq.faces[l_idx].standing == Standing::Arguable &&
                before_flip != after_flip);

  // 8. Unstabilized coupling face detection: before vs after adding Stabilization face.
  s.require("single uncorroborated Coupling face is flagged in unstabilized_coupling_faces",
            diag_sq.coupling_faces == 1 && diag_sq.stabilization_faces == 0 &&
                diag_sq.unstabilized_coupling_faces == std::vector<std::size_t>({0}));
  s.require("Coupling face sharing chord with Stabilization face is stabilized",
            diag_split.coupling_faces == 1 && diag_split.stabilization_faces == 1 &&
                diag_split.unstabilized_coupling_faces.empty());

  // 9. Topological gluing along 1 shared occasion (wedge of two disks): chi = 1 + 1 - 1 = 1, Betti=(1,0,0).
  ManifestComplex sq_a = make_square_disk("A", "shared_origin_42");
  ManifestComplex sq_b = make_square_disk("B", "shared_origin_42");
  const ManifestComplex wedge = ManifestComplex::glue(sq_a, sq_b, {{"A_v0", "B_v0"}}, "wedge_ab");
  const auto diag_wedge = wedge.diagnose();
  s.require("gluing two disks at 1 occasion yields valid complex with chi=1 and Betti=(1,0,0)",
            diag_wedge.valid && diag_wedge.vertices == 7 && diag_wedge.edges == 8 &&
                diag_wedge.faces == 2 && diag_wedge.euler_chi == 1 &&
                diag_wedge.betti == std::vector<std::size_t>({1, 0, 0}));

  // 10. Topological gluing along 2 shared occasions creates a genuine non-contractible loop (beta_1 = 1, chi = 0).
  const ManifestComplex glued_ring =
      ManifestComplex::glue(sq_a, sq_b, {{"A_v0", "B_v0"}, {"A_v2", "B_v2"}}, "ring_ab");
  const auto diag_ring = glued_ring.diagnose();
  s.require("gluing two disks at 2 occasions creates beta_1=1 loop with chi=0",
            diag_ring.valid && diag_ring.vertices == 6 && diag_ring.edges == 8 &&
                diag_ring.faces == 2 && diag_ring.euler_chi == 0 &&
                diag_ring.betti == std::vector<std::size_t>({1, 1, 0}));

  // 11. Shared-origin face pair detection across glued snowflakes vs distinct origins.
  ManifestComplex sq_c = make_square_disk("C", "distinct_origin_99");
  const ManifestComplex glued_distinct =
      ManifestComplex::glue(sq_a, sq_c, {{"A_v0", "C_v0"}}, "distinct_ac");
  const auto diag_distinct = glued_distinct.diagnose();
  s.require("shared_origin_face_pairs detects shared origin_id across glued complexes and ignores distinct origins",
            diag_ring.shared_origin_face_pairs == std::vector<std::pair<std::size_t, std::size_t>>({{0, 1}}) &&
                diag_distinct.shared_origin_face_pairs.empty());

  // 12. Bulk-Boundary Duality readout on stabilized unanimous-support complex -> Clear.
  ManifestComplex stabilized = sq;
  stabilized.split_face(0, 0, 2, chord, left_meta, right_meta);
  const auto mb_clean = stabilized.boundary_manifest();
  s.require("boundary_manifest reports Clear standing, stabilized_fraction=1, deontic_clean, and 64-hex digest",
            mb_clean.boundary_occasions == std::vector<std::size_t>({0, 2}) &&
                mb_clean.boundary_edges == std::vector<std::size_t>({0, 3}) &&
                mb_clean.aggregate_grade == EpistemicGrade::B &&
                mb_clean.aggregate_standing == Standing::Clear &&
                std::fabs(mb_clean.stabilized_fraction - 1.0) < 1e-12 &&
                !mb_clean.has_silent_gap && mb_clean.deontic_clean &&
                mb_clean.digest_hex.size() == 64);

  // 13. Boundary readout detects SilentGap and worst vintage lag -> Arguable.
  ManifestComplex with_gap = stabilized;
  RelationalFace gap_face;
  gap_face.id = "gap_face";
  gap_face.kind = FaceKind::BoundaryExclusion;
  gap_face.boundary_subkind = BoundarySubkind::SilentGap;
  gap_face.base = 0;
  gap_face.boundary = {{0, 1}, {1, 1}, {4, -1}};
  gap_face.grade = EpistemicGrade::C;
  gap_face.polarity = Polarity::Conflict;
  gap_face.standing = Standing::Arguable;
  gap_face.vintage_lag = 14.0;
  with_gap.attach_face(gap_face);
  const auto mb_gap = with_gap.boundary_manifest();
  s.require("boundary_manifest surfaces SilentGap, meet grade C, max vintage lag, Arguable standing, and new digest",
            mb_gap.has_silent_gap && mb_gap.aggregate_grade == EpistemicGrade::C &&
                std::fabs(mb_gap.max_vintage_lag - 14.0) < 1e-12 &&
                mb_gap.aggregate_standing == Standing::Arguable && mb_gap.deontic_clean &&
                mb_gap.digest_hex != mb_clean.digest_hex);

  // 14. Boundary readout enforces Deontic Firewall veto on IntimateIdentity -> Untenable.
  ManifestComplex deontic_bad = stabilized;
  deontic_bad.faces[0].scope = DeonticScope::IntimateIdentity;
  const auto mb_veto = deontic_bad.boundary_manifest();
  s.require("boundary_manifest vetoes IntimateIdentity scope as !deontic_clean and Untenable",
            !mb_veto.deontic_clean && mb_veto.aggregate_standing == Standing::Untenable);

  // 15. Disjoint unstabilized Coupling face remains reported alongside a stabilized pair.
  ManifestComplex two_comp = ManifestComplex::glue(stabilized, sq_c, {}, "disjoint_two");
  const auto diag_two = two_comp.diagnose();
  const auto mb_two = two_comp.boundary_manifest();
  s.require("disjoint components yield beta_0=2, partial stabilized_fraction=0.5, and exact unstabilized index",
            diag_two.valid && diag_two.betti == std::vector<std::size_t>({2, 0, 0}) &&
                diag_two.unstabilized_coupling_faces == std::vector<std::size_t>({2}) &&
                std::fabs(mb_two.stabilized_fraction - 0.5) < 1e-12);

  // 16. C2 regression: Stabilization face bridging two independent-origin Coupling faces must NOT
  //     merge them into shared_origin_face_pairs.
  {
    ManifestComplex bridge;
    bridge.name = "corroborated_independent_labs";
    bridge.add_occasion({"ev", "ev", "event", 0.0, "L", true});
    bridge.add_occasion({"cl", "cl", "claim", 0.0, "L", true});
    bridge.add_occasion({"sA", "sA", "channel", 0.0, "L", true});
    bridge.add_occasion({"sB", "sB", "channel", 0.0, "L", true});
    const std::size_t e_spine = bridge.add_edge({"sp", "sp", "cl", "spine", 0, 1, "", true, 1.0, 0.0});
    const std::size_t e_a_in = bridge.add_edge({"a_in", "a_in", "cA", "obs", 0, 2, "lab_1", true, 1.0, 0.0});
    const std::size_t e_a_out = bridge.add_edge({"a_out", "a_out", "cA", "link", 2, 1, "lab_1", false, 1.0, 0.0});
    const std::size_t e_b_in = bridge.add_edge({"b_in", "b_in", "cB", "obs", 0, 3, "lab_2", true, 1.0, 0.0});
    const std::size_t e_b_out = bridge.add_edge({"b_out", "b_out", "cB", "link", 3, 1, "lab_2", false, 1.0, 0.0});
    const std::size_t e_stab = bridge.add_edge({"st", "st", "stab", "corrob", 2, 3, "", false, 1.0, 0.0});

    RelationalFace fa{"fA", "A", FaceKind::Coupling, 0, {{e_a_in, 1}, {e_a_out, 1}, {e_spine, -1}}, "m",
                      EpistemicGrade::A, Standing::Clear, Polarity::Support};
    RelationalFace fb{"fB", "B", FaceKind::Coupling, 0, {{e_b_in, 1}, {e_b_out, 1}, {e_spine, -1}}, "m",
                      EpistemicGrade::A, Standing::Clear, Polarity::Support};
    RelationalFace fs{"fS", "S", FaceKind::Stabilization, 2, {{e_stab, 1}, {e_b_out, 1}, {e_a_out, -1}}, "m",
                      EpistemicGrade::A, Standing::Clear, Polarity::Support};
    bridge.attach_face(fa);
    bridge.attach_face(fb);
    bridge.attach_face(fs);

    const auto d = bridge.diagnose();
    s.require("C2: Stabilization face bridging lab_1 and lab_2 yields empty shared_origin_face_pairs",
              d.valid && d.shared_origin_face_pairs.empty() && d.unstabilized_coupling_faces.empty());

    // 17. C3 regression: Add a third sighting C sharing hub vertex v_claim (and e_spine),
    //     NOT sharing any 1-cell with the A-B Stabilization face -> C stays unstabilized!
    const std::size_t vC = bridge.add_occasion({"sC", "sC", "channel", 0.0, "L", true});
    const std::size_t e_c_in = bridge.add_edge({"c_in", "c_in", "cC", "obs", 0, vC, "lab_3", true, 1.0, 0.0});
    const std::size_t e_c_out = bridge.add_edge({"c_out", "c_out", "cC", "link", vC, 1, "lab_3", false, 1.0, 0.0});
    RelationalFace fc{"fC", "C", FaceKind::Coupling, 0, {{e_c_in, 1}, {e_c_out, 1}, {e_spine, -1}}, "m",
                      EpistemicGrade::A, Standing::Clear, Polarity::Support};
    bridge.attach_face(fc);

    const auto d3 = bridge.diagnose();
    const auto mb3 = bridge.boundary_manifest();
    s.require("C3: hub-vertex contact at v_claim does NOT stabilize sighting C (1-cell incidence required)",
              d3.valid && d3.unstabilized_coupling_faces == std::vector<std::size_t>({3}) &&
                  std::fabs(mb3.stabilized_fraction - (2.0 / 3.0)) < 1e-12);
  }

  // 18. C5 regression: split_face strong exception safety on invalid metadata leaves complex untouched.
  {
    ManifestComplex intact = sq;
    const std::size_t edges_before = intact.edges.size();
    const std::size_t faces_before = intact.faces.size();
    const std::string digest_before = intact.digest_hex();

    RelationalFace bad_right = right_meta;
    bad_right.vintage_lag = -2.0;
    bool threw_split = false;
    try {
      intact.split_face(0, 0, 2, chord, left_meta, bad_right);
    } catch (const std::invalid_argument&) {
      threw_split = true;
    }
    s.require("C5: split_face rejects invalid metadata before mutating edges/faces (strong exception safety)",
              threw_split && intact.edges.size() == edges_before &&
                  intact.faces.size() == faces_before && intact.digest_hex() == digest_before);
  }

  // 19. C6 regression: concurrent const calls to digest_hex / diagnose / boundary_manifest are race-free.
  {
    const ManifestComplex shared = stabilized;
    const std::string expected_digest = shared.digest_hex();
    std::vector<std::string> results(4);
    std::vector<std::thread> threads;
    for (std::size_t t = 0; t < 4; ++t) {
      threads.emplace_back([&, t]() {
        for (int iter = 0; iter < 16; ++iter) {
          const auto d = shared.diagnose();
          const auto mb = shared.boundary_manifest();
          results[t] = d.digest_hex;
          (void)mb;
        }
      });
    }
    for (auto& th : threads) th.join();
    bool all_match = true;
    for (const auto& r : results) {
      if (r != expected_digest) all_match = false;
    }
    s.require("C6: concurrent const digest_hex/diagnose/boundary_manifest calls agree deterministically", all_match);
  }

  // 20. C7 regression: corrupt complex short-circuits boundary_manifest; DefeatedRival is cleanly isolated.
  {
    const auto mb_broken = broken.boundary_manifest();
    s.require("C7: invalid complex boundary_manifest short-circuits to Unknown, stabilized_fraction=0, !deontic_clean",
              mb_broken.aggregate_standing == Standing::Unknown &&
                  mb_broken.stabilized_fraction == 0.0 && !mb_broken.deontic_clean);

    ManifestComplex with_defeated = stabilized;
    RelationalFace rival;
    rival.id = "defeated_rival_floor";
    rival.kind = FaceKind::BoundaryExclusion;
    rival.boundary_subkind = BoundarySubkind::DefeatedRival;
    rival.base = 0;
    rival.boundary = {{0, 1}, {1, 1}, {4, -1}};
    rival.grade = EpistemicGrade::C;
    rival.polarity = Polarity::Conflict;
    rival.standing = Standing::Untenable;
    rival.scope = DeonticScope::UnconditionalFloor;
    rival.vintage_lag = 99.0;
    with_defeated.attach_face(rival);

    const auto mb_def = with_defeated.boundary_manifest();
    s.require("C7: DefeatedRival does not set conflict, degrade grade/lag, or trigger UnconditionalFloor violation",
              mb_def.deontic_clean && mb_def.aggregate_standing == Standing::Clear &&
                  mb_def.aggregate_grade == EpistemicGrade::B &&
                  std::fabs(mb_def.max_vintage_lag - mb_clean.max_vintage_lag) < 1e-12);
  }

  // 21. M9 regression: add_occasion rejects non-finite time; glue rejects out-of-range face boundary edge in b.
  {
    bool threw_nan_time = false;
    try {
      ManifestComplex tmp;
      tmp.add_occasion({"bad_t", "bad", "ev", std::numeric_limits<double>::quiet_NaN(), "L", false});
    } catch (const std::invalid_argument&) {
      threw_nan_time = true;
    }

    bool threw_bad_glue = false;
    try {
      ManifestComplex bad_b = sq_c;
      bad_b.faces[0].boundary[0].edge = 999;
      (void)ManifestComplex::glue(sq_a, bad_b, {});
    } catch (const std::invalid_argument&) {
      threw_bad_glue = true;
    }
    s.require("M9: add_occasion rejects NaN time and glue rejects out-of-range face edge in b",
              threw_nan_time && threw_bad_glue);
  }

  return s.done();
}
