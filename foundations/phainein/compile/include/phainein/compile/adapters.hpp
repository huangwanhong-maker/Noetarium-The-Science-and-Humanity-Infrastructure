// Optional Compilation & Translation Layer for phainein:
// Non-invasive adapters lowering domain events, live syntaxis::foams::Foam structures,
// and non-commutative perturbation quartets into phainein::ir::ManifestComplex without
// modifying any upstream foundation, plus explicit lossy translators between representations.
//
// Pure header-only C++20; zero file, network, or stdout I/O.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <phainein/ir/complex.hpp>
#include <phainein/rep/representations.hpp>
#include <syntaxis/foams/foams.hpp>

namespace phainein::compile {

// Unified output of every compiler adapter: the lowered IR complex, its explicit
// LossManifest, and its sealed Bulk-Boundary readout.
struct CompilationOutput {
  ir::ManifestComplex complex;
  rep::LossManifest manifest;
  ir::ManifestBoundary boundary;
};

// ============================================================================
// Adapter 1: EvidenceEventSpec -> ManifestComplex Snowflake
// ============================================================================

struct SightingSpec {
  std::string channel;
  std::string origin_id;
  ir::Polarity polarity = ir::Polarity::Support;
  ir::EpistemicGrade grade = ir::EpistemicGrade::B;
  double vintage_lag = 0.0;
  double credibility_weight = 1.0;
};

struct AbsenceSpec {
  std::string expected_channel;
  double blindspot_weight = 1.0;
  ir::EpistemicGrade grade = ir::EpistemicGrade::B;
  double vintage_lag = 0.0;
};

struct StabilizationSpec {
  std::string kind;  // e.g. "corroboration", "custody", "replication"
  std::string source_a;
  std::string source_b;
  ir::EpistemicGrade grade = ir::EpistemicGrade::B;
  double lag = 0.0;
  bool origin_independent = true;
  double weight = 1.0;
};

struct ReadingSpec {
  std::string term;
  std::string reading_name;
  ir::Polarity polarity = ir::Polarity::Support;
  ir::Standing standing = ir::Standing::Clear;
  ir::EpistemicGrade grade = ir::EpistemicGrade::B;
  ir::DeonticScope scope = ir::DeonticScope::PublicInfrastructure;
  double weight = 1.0;
};

struct EvidenceEventSpec {
  std::string event_id;
  std::string locus;
  double time = 0.0;
  std::string claim_id;
  std::vector<SightingSpec> sightings;
  std::vector<AbsenceSpec> absences;
  std::vector<StabilizationSpec> stabilizations;
  std::vector<ReadingSpec> readings;
};

inline CompilationOutput compile_evidence_snowflake(const EvidenceEventSpec& spec) {
  if (!std::isfinite(spec.time)) {
    throw std::invalid_argument("phainein::compile::compile_evidence_snowflake: non-finite event time");
  }

  ir::ManifestComplex c;
  c.name = spec.event_id.empty() ? "evidence_snowflake" : spec.event_id;
  c.domain_tag = "evidence_snowflake";

  const std::string ev_id = spec.event_id.empty() ? "event_0" : spec.event_id;
  const std::string cl_id = spec.claim_id.empty() ? (ev_id + ":claim") : spec.claim_id;

  const std::size_t v_event = c.add_occasion({ev_id, ev_id, "event", spec.time, spec.locus, true});
  const std::size_t v_claim = c.add_occasion({cl_id, cl_id, "claim", spec.time, spec.locus, true});
  const std::size_t e_spine = c.add_edge({
      ev_id + "->" + cl_id,
      "claim_spine",
      cl_id,
      "claim_spine",
      v_event,
      v_claim,
      "",
      true,
      1.0,
      0.0,
  });

  // Track channel name -> (occasion index, edge from channel -> claim) so stabilizations
  // attach directly to existing sighting/absence channels cleanly.
  std::map<std::string, std::size_t> channel_vertex;
  std::map<std::string, std::size_t> channel_to_claim_edge;

  // 1. Sightings -> Coupling faces (event -> sighting_channel -> claim -> event).
  for (std::size_t i = 0; i < spec.sightings.size(); i++) {
    const auto& s = spec.sightings[i];
    const std::string ch = s.channel.empty() ? ("channel_" + std::to_string(i)) : s.channel;
    const std::string vid = "sighting:" + ch + "#" + std::to_string(i);
    const std::size_t vs = c.add_occasion({vid, ch, "sighting_channel", spec.time, spec.locus, true});

    const double phase = (s.polarity == ir::Polarity::Conflict) ? std::numbers::pi : 0.0;
    const std::size_t e_in = c.add_edge({
        "e_sight_in_" + std::to_string(i),
        ch + "_observe",
        ch,
        "observation_channel",
        v_event,
        vs,
        s.origin_id,
        true,
        s.credibility_weight,
        0.0,
    });
    const std::size_t e_out = c.add_edge({
        "e_sight_out_" + std::to_string(i),
        ch + "_to_claim",
        ch,
        "evidence_link",
        vs,
        v_claim,
        s.origin_id,
        false,
        s.credibility_weight,
        phase,
    });

    ir::RelationalFace f;
    f.id = "face_sighting_" + std::to_string(i);
    f.label = ch;
    f.kind = ir::FaceKind::Coupling;
    f.base = v_event;
    f.boundary = {{e_in, 1}, {e_out, 1}, {e_spine, -1}};
    f.mechanism = "sighting:" + ch;
    f.grade = s.grade;
    f.polarity = s.polarity;
    f.standing = (s.polarity == ir::Polarity::Support)
                     ? ir::Standing::Clear
                     : (s.polarity == ir::Polarity::Conflict ? ir::Standing::Arguable : ir::Standing::Unknown);
    f.scope = ir::DeonticScope::PublicInfrastructure;
    f.vintage_lag = s.vintage_lag;
    f.coupling_weight = s.credibility_weight;
    c.attach_face(std::move(f));

    if (!channel_vertex.count(ch)) {
      channel_vertex[ch] = vs;
      channel_to_claim_edge[ch] = e_out;
    }
  }

  // 2. Absences -> BoundaryExclusion(SilentGap) faces with frustrated pi phase.
  for (std::size_t j = 0; j < spec.absences.size(); j++) {
    const auto& a = spec.absences[j];
    const std::string ch = a.expected_channel.empty() ? ("expected_" + std::to_string(j)) : a.expected_channel;
    const std::string vid = "absence:" + ch + "#" + std::to_string(j);
    const std::size_t va = c.add_occasion({vid, ch, "expected_channel_absence", spec.time, spec.locus, true});

    const std::size_t e_in = c.add_edge({
        "e_abs_in_" + std::to_string(j),
        ch + "_expected",
        ch,
        "expected_channel",
        v_event,
        va,
        "",
        true,
        a.blindspot_weight,
        0.0,
    });
    const std::size_t e_out = c.add_edge({
        "e_abs_out_" + std::to_string(j),
        ch + "_silent_gap",
        ch,
        "silent_gap_link",
        va,
        v_claim,
        "",
        false,
        a.blindspot_weight,
        std::numbers::pi,
    });

    ir::RelationalFace f;
    f.id = "face_absence_" + std::to_string(j);
    f.label = "silent_gap:" + ch;
    f.kind = ir::FaceKind::BoundaryExclusion;
    f.boundary_subkind = ir::BoundarySubkind::SilentGap;
    f.base = v_event;
    f.boundary = {{e_in, 1}, {e_out, 1}, {e_spine, -1}};
    f.mechanism = "absence:" + ch;
    f.grade = a.grade;
    f.polarity = ir::Polarity::Conflict;
    f.standing = ir::Standing::Arguable;
    f.scope = ir::DeonticScope::PublicInfrastructure;
    f.vintage_lag = a.vintage_lag;
    f.coupling_weight = a.blindspot_weight;
    c.attach_face(std::move(f));

    if (!channel_vertex.count(ch)) {
      channel_vertex[ch] = va;
      channel_to_claim_edge[ch] = e_out;
    }
  }

  // Helper to resolve or synthesize a stabilization endpoint connected to event and claim.
  auto ensure_channel = [&](const std::string& name, const std::string& suffix) -> std::pair<std::size_t, std::size_t> {
    const auto it = channel_vertex.find(name);
    if (it != channel_vertex.end()) {
      return {it->second, channel_to_claim_edge.at(name)};
    }
    const std::string key = name.empty() ? ("witness_" + suffix) : name;
    const std::size_t vw = c.add_occasion({"witness:" + key + ":" + suffix, key, "stabilization_anchor", spec.time, spec.locus, false});
    c.add_edge({"e_wit_in_" + suffix, key + "_in", key, "stabilization_anchor", v_event, vw, "", false, 1.0, 0.0});
    const std::size_t e_out =
        c.add_edge({"e_wit_out_" + suffix, key + "_out", key, "stabilization_anchor", vw, v_claim, "", false, 1.0, 0.0});
    channel_vertex[key] = vw;
    channel_to_claim_edge[key] = e_out;
    return {vw, e_out};
  };

  // 3. Stabilizations -> Stabilization triangles (va -> vb -> claim -> va).
  //    Automatically flat when source_a and source_b agree, and frustrated when they conflict!
  for (std::size_t k = 0; k < spec.stabilizations.size(); k++) {
    const auto& st = spec.stabilizations[k];
    const auto [va, e_out_a] = ensure_channel(st.source_a, "a_" + std::to_string(k));
    std::pair<std::size_t, std::size_t> pb;
    if (st.source_b == st.source_a) {
      const std::string cp = st.source_b + "_checkpoint_" + std::to_string(k);
      const std::size_t vw = c.add_occasion({"checkpoint:" + cp, cp, "custody_checkpoint", spec.time, spec.locus, false});
      c.add_edge({"e_cp_in_" + std::to_string(k), cp + "_in", cp, "custody_anchor", v_event, vw, "", false, st.weight, 0.0});
      const std::size_t e_cp_out =
          c.add_edge({"e_cp_out_" + std::to_string(k), cp + "_out", cp, "custody_anchor", vw, v_claim, "", false, st.weight, 0.0});
      pb = {vw, e_cp_out};
    } else {
      pb = ensure_channel(st.source_b, "b_" + std::to_string(k));
    }
    const auto [vb, e_out_b] = pb;

    const std::string skind = st.kind.empty() ? "corroboration" : st.kind;
    const std::size_t e_bridge = c.add_edge({
        "e_stab_" + std::to_string(k),
        skind + ":" + st.source_a + "<->" + st.source_b,
        "stab:" + skind,
        "stabilization:" + skind,
        va,
        vb,
        "",
        false,
        st.weight,
        0.0,
    });

    ir::RelationalFace f;
    f.id = "face_stab_" + std::to_string(k);
    f.label = skind;
    f.kind = ir::FaceKind::Stabilization;
    f.base = va;
    f.boundary = {{e_bridge, 1}, {e_out_b, 1}, {e_out_a, -1}};
    f.mechanism = "stabilization:" + skind;
    f.grade = st.grade;
    f.polarity = ir::Polarity::Support;
    f.standing = ir::Standing::Clear;
    f.scope = ir::DeonticScope::PublicInfrastructure;
    f.vintage_lag = st.lag;
    f.origin_independent = st.origin_independent;
    f.coupling_weight = st.weight;
    c.attach_face(std::move(f));
  }

  // 4. Interpretive Readings -> Coupling or BoundaryExclusion(DeonticFence / DefeatedRival).
  for (std::size_t m = 0; m < spec.readings.size(); m++) {
    const auto& r = spec.readings[m];
    const std::string rterm = r.term.empty() ? ("term_" + std::to_string(m)) : r.term;
    const std::string rname = r.reading_name.empty() ? ("reading_" + std::to_string(m)) : r.reading_name;
    const std::size_t vr = c.add_occasion({
        "reading:" + rterm + ":" + rname + "#" + std::to_string(m),
        rname,
        "interpretive_reading",
        spec.time,
        spec.locus,
        true,
    });

    const bool deontic_fenced =
        (r.scope == ir::DeonticScope::IntimateIdentity) ||
        (r.scope == ir::DeonticScope::UnconditionalFloor && r.polarity == ir::Polarity::Conflict);

    const double phase =
        (deontic_fenced || r.polarity == ir::Polarity::Conflict || r.standing == ir::Standing::Untenable)
            ? std::numbers::pi
            : 0.0;

    const std::size_t e_r1 = c.add_edge({
        "e_read_in_" + std::to_string(m),
        rterm,
        rterm,
        "reading_term",
        v_event,
        vr,
        "",
        true,
        r.weight,
        0.0,
    });
    const std::size_t e_r2 = c.add_edge({
        "e_read_out_" + std::to_string(m),
        rterm + ":" + rname,
        rterm + ":" + rname,
        "reading_projection",
        vr,
        v_claim,
        "",
        false,
        r.weight,
        phase,
    });

    ir::RelationalFace f;
    f.id = "face_reading_" + std::to_string(m);
    f.label = rterm + "=" + rname;
    f.base = v_event;
    f.boundary = {{e_r1, 1}, {e_r2, 1}, {e_spine, -1}};
    f.mechanism = "reading:" + rterm;
    f.grade = r.grade;
    f.polarity = r.polarity;
    f.scope = r.scope;
    f.coupling_weight = r.weight;
    if (deontic_fenced) {
      f.kind = ir::FaceKind::BoundaryExclusion;
      f.boundary_subkind = ir::BoundarySubkind::DeonticFence;
      f.standing = ir::Standing::Untenable;
    } else if (r.standing == ir::Standing::Untenable) {
      f.kind = ir::FaceKind::BoundaryExclusion;
      f.boundary_subkind = ir::BoundarySubkind::DefeatedRival;
      f.standing = ir::Standing::Untenable;
    } else {
      f.kind = ir::FaceKind::Coupling;
      f.boundary_subkind = ir::BoundarySubkind::None;
      f.standing = r.standing;
    }
    c.attach_face(std::move(f));
  }

  rep::LossManifest manifest;
  manifest.representation_name = "compile_evidence_snowflake";
  manifest.algebraic_target = "phainein::ir::ManifestComplex (3-primitive GRT snowflake)";
  manifest.preserved = {
      "all sightings as Coupling 2-cells with origin_id, grade, lag, and polarity phase",
      "all absences as BoundaryExclusion(SilentGap) 2-cells with frustrated pi phase",
      "all stabilizations as Stabilization 2-cells anchoring source channels",
      "all readings as Coupling or BoundaryExclusion(DeonticFence/DefeatedRival) faces",
      "Care-Ethics DeonticScope tags and Bulk-Boundary interface",
  };
  manifest.lost = {
      "raw narrative text outside structured spec fields",
  };
  manifest.reversible = true;

  CompilationOutput out;
  out.boundary = c.boundary_manifest();
  out.complex = std::move(c);
  out.manifest = std::move(manifest);
  return out;
}

// ============================================================================
// Adapter 2: live syntaxis::foams::Foam -> ManifestComplex (exact CW isomorphism)
// ============================================================================

inline CompilationOutput compile_foam(const syntaxis::foams::Foam& foam, const std::string& name = "") {
  ir::ManifestComplex c;
  c.name = name.empty() ? "syntaxis_foam_ir" : name;
  c.domain_tag = "syntaxis_foam";

  const std::size_t V = foam.size();
  for (std::size_t v = 0; v < V; v++) {
    c.add_occasion({
        "v" + std::to_string(v),
        foam.vertex[v],
        foam.vertex[v],
        foam.time[v],
        "foam",
        foam.boundary[v] != 0,
    });
  }

  for (std::size_t e = 0; e < foam.W.segments.size(); e++) {
    const auto& seg = foam.W.segments[e];
    const std::string& pkind = foam.participant[seg.participant];
    c.add_edge({
        "seg" + std::to_string(e),
        pkind,
        "p" + std::to_string(seg.participant),
        pkind,
        seg.from,
        seg.to,
        "participant:" + std::to_string(seg.participant),
        foam.boundary[seg.from] != 0 || foam.boundary[seg.to] != 0,
        1.0,
        0.0,
    });
  }

  for (std::size_t f = 0; f < foam.W.lenses.size(); f++) {
    const auto& lens = foam.W.lenses[f];
    const auto& cw_face = foam.W.cw.faces[f];
    const std::string& pair_kind = foam.pair[lens.pair];

    ir::RelationalFace rf;
    rf.id = "lens" + std::to_string(f);
    rf.label = pair_kind;
    rf.kind = ir::FaceKind::Coupling;
    rf.base = cw_face.base;
    rf.boundary = cw_face.boundary;
    rf.mechanism = "foam_lens:" + pair_kind;
    rf.grade = ir::EpistemicGrade::B;
    rf.standing = ir::Standing::Clear;
    rf.polarity = ir::Polarity::Support;
    rf.scope = ir::DeonticScope::PublicInfrastructure;
    rf.vintage_lag = std::max(0.0, foam.time[lens.to] - foam.time[lens.from]);
    rf.coupling_weight = 1.0;
    c.attach_face(std::move(rf));
  }

  bool has_states = false;
  for (const auto& st : foam.states) {
    if (!st.empty()) {
      has_states = true;
      break;
    }
  }

  rep::LossManifest manifest;
  manifest.representation_name = "compile_foam";
  manifest.algebraic_target = "phainein::ir::ManifestComplex (exact CW isomorphism of syntaxis::foams::Foam)";
  manifest.preserved = {
      "exact vertex, segment, and pair-lens CWComplex cells and attaching words",
      "exact Euler characteristic chi = V - E + F and homology Betti numbers",
      "vertex timestamps, boundary flags, participant kinds, and pair kinds",
  };
  if (has_states) {
    manifest.lost.push_back("per-participant mutable state transition maps (foam.states)");
  }
  manifest.reversible = !has_states;

  CompilationOutput out;
  out.boundary = c.boundary_manifest();
  out.complex = std::move(c);
  out.manifest = std::move(manifest);
  return out;
}

// ============================================================================
// Adapter 3: Non-Commutative Perturbation Probe Quartet -> U(1) Holonomy Loop
// ============================================================================

struct PerturbationQuartet {
  std::string probe_id = "perturbation_loop";
  std::string op_a_name = "A";
  std::string op_b_name = "B";
  std::vector<double> x0;
  std::vector<double> xA;
  std::vector<double> xB;
  std::vector<double> xAB;
  std::vector<double> xBA;
  double scale = 1.0;
  ir::EpistemicGrade grade = ir::EpistemicGrade::B;
};

namespace detail {
inline double l2_distance(const std::vector<double>& a, const std::vector<double>& b) {
  if (a.size() != b.size()) {
    throw std::invalid_argument("phainein::compile::compile_perturbation_loop: state vectors must share dimension");
  }
  double max_abs = 0.0;
  for (std::size_t i = 0; i < a.size(); i++) {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i])) {
      throw std::invalid_argument("phainein::compile::compile_perturbation_loop: non-finite state coordinate");
    }
    const double d = std::fabs(a[i] - b[i]);
    if (!std::isfinite(d)) {
      throw std::invalid_argument("phainein::compile::compile_perturbation_loop: state coordinate difference overflow");
    }
    if (d > max_abs) max_abs = d;
  }
  if (max_abs == 0.0) return 0.0;
  double ssq = 0.0;
  for (std::size_t i = 0; i < a.size(); i++) {
    const double r = (a[i] - b[i]) / max_abs;
    ssq += r * r;
  }
  return max_abs * std::sqrt(ssq);
}
}  // namespace detail

inline CompilationOutput compile_perturbation_loop(const PerturbationQuartet& q) {
  if (!std::isfinite(q.scale) || q.scale <= 0.0) {
    throw std::invalid_argument("phainein::compile::compile_perturbation_loop: scale must be finite and positive");
  }
  const double d0A = detail::l2_distance(q.x0, q.xA);
  const double dAB = detail::l2_distance(q.xA, q.xAB);
  const double d0B = detail::l2_distance(q.x0, q.xB);
  const double dBA = detail::l2_distance(q.xB, q.xBA);
  const double commutator = detail::l2_distance(q.xAB, q.xBA);
  const double theta = std::numbers::pi * std::min(1.0, commutator / q.scale);

  ir::ManifestComplex c;
  c.name = q.probe_id.empty() ? "perturbation_loop" : q.probe_id;
  c.domain_tag = "perturbation_commutator";

  const std::size_t v0 = c.add_occasion({"x0", "initial", "state", 0.0, "probe", true});
  const std::size_t vA = c.add_occasion({"xA", q.op_a_name + "(x0)", "state", 1.0, "probe", false});
  const std::size_t vAB = c.add_occasion({"xAB", q.op_b_name + "(" + q.op_a_name + "(x0))", "state", 2.0, "probe", true});
  const std::size_t vBA = c.add_occasion({"xBA", q.op_a_name + "(" + q.op_b_name + "(x0))", "state", 2.0, "probe", true});
  const std::size_t vB = c.add_occasion({"xB", q.op_b_name + "(x0)", "state", 1.0, "probe", false});

  const std::size_t e0 = c.add_edge({"e_0_A", q.op_a_name, q.op_a_name, "operator", v0, vA, "path_AB", true, d0A, 0.0});
  const std::size_t e1 = c.add_edge({"e_A_AB", q.op_b_name, q.op_b_name, "operator", vA, vAB, "path_AB", false, dAB, 0.0});
  const std::size_t e2 = c.add_edge({"e_hysteresis", "hysteresis_gap", "commutator", "hysteresis", vAB, vBA, "commutator", true, commutator, theta});
  const std::size_t e3 = c.add_edge({"e_B_BA", q.op_a_name, q.op_a_name, "operator", vB, vBA, "path_BA", false, dBA, 0.0});
  const std::size_t e4 = c.add_edge({"e_0_B", q.op_b_name, q.op_b_name, "operator", v0, vB, "path_BA", true, d0B, 0.0});

  ir::RelationalFace f;
  f.id = "commutator_face";
  f.label = "[" + q.op_a_name + "," + q.op_b_name + "]";
  f.kind = ir::FaceKind::Coupling;
  f.base = v0;
  f.boundary = {{e0, 1}, {e1, 1}, {e2, 1}, {e3, -1}, {e4, -1}};
  f.mechanism = "perturbation_commutator:" + q.op_a_name + "," + q.op_b_name;
  f.grade = q.grade;
  const bool commutes = (commutator <= 1e-12);
  f.polarity = commutes ? ir::Polarity::Support : ir::Polarity::Conflict;
  f.standing = commutes ? ir::Standing::Clear : ir::Standing::Arguable;
  f.scope = ir::DeonticScope::PublicInfrastructure;
  f.coupling_weight = 1.0;
  c.attach_face(std::move(f));

  rep::LossManifest manifest;
  manifest.representation_name = "compile_perturbation_loop";
  manifest.algebraic_target = "phainein::ir::ManifestComplex (U(1) commutator plaquette)";
  manifest.preserved = {
      "non-commutativity magnitude ||x_AB - x_BA|| encoded as U(1) holonomy angle theta = pi * min(1, ||x_AB - x_BA|| / scale)",
      "exact zero-commutator <=> zero-holonomy equivalence",
      "operator step path lengths on worldline edges",
  };
  manifest.lost = {
      "ambient state vector coordinates and directional orientation of (x_AB - x_BA) beyond Euclidean norm",
      "commutator excess above scale saturated at theta = pi",
  };
  manifest.reversible = false;

  CompilationOutput out;
  out.boundary = c.boundary_manifest();
  out.complex = std::move(c);
  out.manifest = std::move(manifest);
  return out;
}

inline CompilationOutput compile_perturbation_loop(
    const std::vector<double>& x0,
    const std::vector<double>& xA,
    const std::vector<double>& xB,
    const std::vector<double>& xAB,
    const std::vector<double>& xBA,
    double scale = 1.0,
    std::string probe_id = "perturbation_loop",
    std::string op_a_name = "A",
    std::string op_b_name = "B") {
  PerturbationQuartet q;
  q.probe_id = std::move(probe_id);
  q.op_a_name = std::move(op_a_name);
  q.op_b_name = std::move(op_b_name);
  q.x0 = x0;
  q.xA = xA;
  q.xB = xB;
  q.xAB = xAB;
  q.xBA = xBA;
  q.scale = scale;
  return compile_perturbation_loop(q);
}

// ============================================================================
// Explicit Translators Between Representations
// ============================================================================

struct GaugeTranslationOutput {
  ir::ManifestComplex complex;
  rep::GaugeFieldEvaluation gauge;
  rep::LossManifest manifest;
  ir::ManifestBoundary boundary;
};

// Explicitly translates epistemic conflict and grade structure into gauge link
// transport phases and face couplings, returning an honest LossManifest naming
// every coarsened epistemic distinction.
inline GaugeTranslationOutput translate_epistemic_to_gauge(
    const ir::ManifestComplex& source,
    rep::GaugeGroupKind target_group = rep::GaugeGroupKind::Z2) {
  std::string reason;
  if (!source.validate(&reason)) {
    throw std::invalid_argument("phainein::compile::translate_epistemic_to_gauge: invalid ManifestComplex: " + reason);
  }

  ir::ManifestComplex translated = source;
  translated.name = source.name.empty() ? "epistemic_to_gauge" : (source.name + "_gauge");

  auto grade_scale = [](ir::EpistemicGrade g) {
    switch (g) {
      case ir::EpistemicGrade::A: return 1.0;
      case ir::EpistemicGrade::B: return 2.0 / 3.0;
      case ir::EpistemicGrade::C: return 1.0 / 3.0;
    }
    return 1.0 / 3.0;
  };

  auto face_is_conflicted = [](const ir::RelationalFace& f) {
    return f.polarity == ir::Polarity::Conflict ||
           f.standing == ir::Standing::Untenable ||
           (f.kind == ir::FaceKind::BoundaryExclusion && f.boundary_subkind != ir::BoundarySubkind::None) ||
           ir::detail::is_deontic_violation(f);
  };

  // Count how many non-conflicted faces use each edge so phase injection avoids perturbing flat faces.
  std::vector<std::size_t> support_edge_use(translated.edges.size(), 0);
  for (const auto& f : translated.faces) {
    if (!face_is_conflicted(f)) {
      for (const auto& s : f.boundary) support_edge_use[s.edge]++;
    }
  }

  for (std::size_t fi = 0; fi < translated.faces.size(); fi++) {
    auto& f = translated.faces[fi];
    f.coupling_weight = std::max(0.0, f.coupling_weight) * grade_scale(f.grade);

    if (face_is_conflicted(f) && !f.boundary.empty()) {
      double net_phase = 0.0;
      std::map<std::size_t, long long> edge_mult;
      for (const auto& s : f.boundary) {
        net_phase += static_cast<double>(s.sign) * translated.edges[s.edge].transport_phase;
        edge_mult[s.edge] += static_cast<long long>(s.sign);
      }
      const double wrapped = std::fabs(physis::symmetry::wrap_angle(net_phase));
      if (std::cos(wrapped) > 0.0) {
        // Choose an edge with odd net multiplicity in f.boundary, least shared with supporting faces,
        // so injecting pi genuinely flips Z2 holonomy even when small pre-existing phases exist.
        bool found = false;
        std::size_t chosen = 0;
        std::size_t best_use = 0;
        for (const auto& s : f.boundary) {
          if ((std::llabs(edge_mult[s.edge]) % 2) == 0) continue;
          if (!found || support_edge_use[s.edge] < best_use) {
            found = true;
            best_use = support_edge_use[s.edge];
            chosen = s.edge;
          }
        }
        if (found) {
          translated.edges[chosen].transport_phase += std::numbers::pi;
        }
      }
    }
  }

  const std::size_t order = (target_group == rep::GaugeGroupKind::ZN) ? 4 : 2;
  const rep::GaugeFieldRep rep_fn(target_group, order, 1.0);
  const auto gauge_eval = rep_fn.evaluate(translated);

  rep::LossManifest manifest;
  manifest.representation_name = "translate_epistemic_to_gauge";
  manifest.algebraic_target = gauge_eval.group_name + " lattice gauge representation";
  manifest.preserved = {
      "CW 2-skeleton connectivity and closed face boundaries",
      "epistemic conflict and exclusion signatures mapped to frustrated holonomy plaquettes",
      "ordinal grade weighting reflected in Wilson face couplings (A > B > C)",
      "local vertex gauge invariance",
  };
  manifest.lost = {
      "vintage_lag (tau_G) staleness timestamps",
      "granular Standing labels (Clear, Arguable, Untenable, Unknown)",
      "non-scalar EpistemicGrade meet-semilattice structure (coarsened to scalar face couplings)",
      "origin_id provenance and double-counting equivalence classes",
      "Care-Ethics DeonticScope constitutional firewall semantics",
  };
  if (target_group == rep::GaugeGroupKind::Z2) {
    manifest.lost.push_back("continuous U(1) link phase angles projected onto Z2 {+1, -1}");
  } else if (target_group == rep::GaugeGroupKind::ZN) {
    manifest.lost.push_back("continuous U(1) link phase angles quantized onto Z4");
  }
  manifest.reversible = false;

  GaugeTranslationOutput out;
  out.boundary = translated.boundary_manifest();
  out.complex = std::move(translated);
  out.gauge = gauge_eval;
  out.manifest = std::move(manifest);
  return out;
}

// Lowers any ManifestComplex into a coordinate ProjectedChart ready for
// phainein::markers and phainein::generativity.
inline rep::ProjectedChart translate_complex_to_chart(
    const ir::ManifestComplex& complex,
    rep::ChartKind kind = rep::ChartKind::Euclidean) {
  return rep::ChartProjectionRep(kind).evaluate(complex);
}

}  // namespace phainein::compile
