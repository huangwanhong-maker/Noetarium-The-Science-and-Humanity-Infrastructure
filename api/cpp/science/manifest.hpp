// GR Manifestational IR, Representation Theory, Compilation, Model-Free Markers,
// Generativity Reconstruction / Oracle Tomography, Urban Scalar–Gauge Field Theory,
// and Plural Attractor-Metric Policy Evaluation for the Noetarium API (ADR 0188).
//
// Composes all six pure C++20 modules of `foundations/phainein` behind one JSON
// request/response interface (`science::manifest::answer`), driven from Python by
// `api/python/science/manifest.py`:
//
//   diagnose_complex          validate a ManifestComplex and return StructuralDiagnostics + ManifestBoundary
//   evaluate_representations  run GaugeFieldRep (Z2, U1, optional ZN), EpistemicLatticeRep,
//                             SpectralHodgeRep, ChartProjectionRep, and RepresentationRegistry
//   compile_evidence_snowflake lower an EvidenceEventSpec into a 3-primitive GRT snowflake and evaluate Z2/Epistemic/Hodge
//   compile_perturbation_loop lower a non-commutative perturbation quartet into a U(1) commutator plaquette
//   foam_move                 apply evolutionary local moves (flip, split, glue) on ManifestComplexes
//   analyze_markers           run shock-recovery, landscape/flux (I1/I2), cross-context invariance,
//                             plural-reading union (I3), and anti-manipulation safeguard (§3.6 / H7)
//   reconstruct_generativity  fit 5 competing generator families, construct equivalence class G_cons (I5),
//                             separate unforced vs decision-forced drift (I4), and emit discriminating probe
//   probe_builtin_oracle      run reproducible active perturbation tomography on parameterized C++ oracles
//                             and compile the measured [T_A, T_B] commutator loop through U(1) gauge theory
//   field_diagnose            evaluate coupled Ginzburg–Landau + Wilson gauge energy, domain walls,
//                             plaquette holonomies, correlation length, Hodge-decomposed Noether flux,
//                             and local SO(2)/Z2 gauge invariance on a ManifestComplex
//   field_evolve              integrate overdamped Langevin / T=0 gradient-flow scalar–gauge field
//                             dynamics honoring frozen_edges and return trajectories + susceptibility
//   evaluate_attractor_metrics evaluate candidate policy options across plural value attractors
//                             (§3.6 manipulation refusal, Pareto maximal set, leximin bridging,
//                             persistent-minority naming, and Quality-Diversity value-kind archive)

#pragma once

#include "json.hpp"

#include <phainein/compile/adapters.hpp>
#include <phainein/field/urban_field.hpp>
#include <phainein/generativity/reconstruction.hpp>
#include <phainein/ir/complex.hpp>
#include <phainein/markers/system_markers.hpp>
#include <phainein/rep/representations.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace science::manifest {

namespace detail {

inline std::string lower_copy(std::string s) {
  for (char& ch : s) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return s;
}

inline double json_double(const Json& obj, const char* key, double fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return v->as_number();
}

inline std::size_t parse_exact_size(double num, const char* key) {
  constexpr double kMaxExactInt = 9007199254740992.0;  // 2^53 (exact IEEE-754 integer bound)
  if (!std::isfinite(num) || num < 0.0 || num > kMaxExactInt || std::floor(num) != num) {
    throw std::invalid_argument(std::string("science::manifest: invalid non-negative integer for '") + key + "'");
  }
  return static_cast<std::size_t>(num);
}

inline std::uint64_t parse_exact_u64(double num, const char* key) {
  constexpr double kTwoPow64 = 18446744073709551616.0;  // 2^64 (exact in IEEE-754 double)
  if (!std::isfinite(num) || num < 0.0 || num >= kTwoPow64 || std::floor(num) != num) {
    throw std::invalid_argument(std::string("science::manifest: invalid uint64 integer for '") + key + "'");
  }
  return static_cast<std::uint64_t>(num);
}

inline int parse_exact_int(double num, const char* key) {
  if (!std::isfinite(num) || std::floor(num) != num ||
      num < static_cast<double>(std::numeric_limits<int>::min()) ||
      num > static_cast<double>(std::numeric_limits<int>::max())) {
    throw std::invalid_argument(std::string("science::manifest: invalid integer for '") + key + "'");
  }
  return static_cast<int>(num);
}

inline std::size_t json_size(const Json& obj, const char* key, std::size_t fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_size(v->as_number(), key);
}

inline std::uint64_t json_u64(const Json& obj, const char* key, std::uint64_t fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_u64(v->as_number(), key);
}

inline bool json_bool(const Json& obj, const char* key, bool fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return v->as_bool();
}

inline std::vector<double> parse_double_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(std::string("science::manifest: expected array for '") + field_name + "'");
  }
  std::vector<double> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(el.as_number());
  }
  return out;
}

inline std::vector<std::size_t> parse_size_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(std::string("science::manifest: expected array for '") + field_name + "'");
  }
  std::vector<std::size_t> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(parse_exact_size(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<std::vector<double>> parse_double_matrix(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(std::string("science::manifest: expected array of arrays for '") + field_name + "'");
  }
  std::vector<std::vector<double>> out;
  out.reserve(j.size());
  for (const auto& row : j.as_array()) {
    out.push_back(parse_double_vec(row, field_name));
  }
  return out;
}

inline std::vector<std::string> parse_string_vec(const Json& j) {
  std::vector<std::string> out;
  if (!j.is_array()) return out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(el.text());
  }
  return out;
}

inline phainein::ir::FaceKind parse_face_kind(const Json& j, phainein::ir::FaceKind fallback = phainein::ir::FaceKind::Coupling) {
  if (j.is_null()) return fallback;
  const std::string s = lower_copy(j.text());
  if (s == "coupling") return phainein::ir::FaceKind::Coupling;
  if (s == "stabilization") return phainein::ir::FaceKind::Stabilization;
  if (s == "boundaryexclusion" || s == "boundary_exclusion" || s == "exclusion") {
    return phainein::ir::FaceKind::BoundaryExclusion;
  }
  throw std::invalid_argument("science::manifest: unknown FaceKind '" + j.text() + "'");
}

inline phainein::ir::EpistemicGrade parse_grade(const Json& j, phainein::ir::EpistemicGrade fallback = phainein::ir::EpistemicGrade::C) {
  if (j.is_null()) return fallback;
  const std::string s = lower_copy(j.text());
  if (s == "a") return phainein::ir::EpistemicGrade::A;
  if (s == "b") return phainein::ir::EpistemicGrade::B;
  if (s == "c") return phainein::ir::EpistemicGrade::C;
  throw std::invalid_argument("science::manifest: unknown EpistemicGrade '" + j.text() + "'");
}

inline phainein::ir::Standing parse_standing(const Json& j, phainein::ir::Standing fallback = phainein::ir::Standing::Unknown) {
  if (j.is_null()) return fallback;
  const std::string s = lower_copy(j.text());
  if (s == "clear") return phainein::ir::Standing::Clear;
  if (s == "arguable") return phainein::ir::Standing::Arguable;
  if (s == "untenable") return phainein::ir::Standing::Untenable;
  if (s == "unknown") return phainein::ir::Standing::Unknown;
  throw std::invalid_argument("science::manifest: unknown Standing '" + j.text() + "'");
}

inline phainein::ir::Polarity parse_polarity(const Json& j, phainein::ir::Polarity fallback = phainein::ir::Polarity::Support) {
  if (j.is_null()) return fallback;
  if (j.is_number()) {
    const double v = j.as_number();
    if (!std::isfinite(v)) {
      throw std::invalid_argument("science::manifest: non-finite Polarity");
    }
    if (v > 0.0) return phainein::ir::Polarity::Support;
    if (v < 0.0) return phainein::ir::Polarity::Conflict;
    return phainein::ir::Polarity::Neutral;
  }
  const std::string s = lower_copy(j.text());
  if (s == "support" || s == "+1" || s == "1") return phainein::ir::Polarity::Support;
  if (s == "conflict" || s == "-1") return phainein::ir::Polarity::Conflict;
  if (s == "neutral" || s == "0") return phainein::ir::Polarity::Neutral;
  throw std::invalid_argument("science::manifest: unknown Polarity '" + j.text() + "'");
}

inline phainein::ir::BoundarySubkind parse_boundary_subkind(
    const Json& j,
    phainein::ir::BoundarySubkind fallback = phainein::ir::BoundarySubkind::None) {
  if (j.is_null()) return fallback;
  const std::string s = lower_copy(j.text());
  if (s == "none" || s.empty()) return phainein::ir::BoundarySubkind::None;
  if (s == "silentgap" || s == "silent_gap") return phainein::ir::BoundarySubkind::SilentGap;
  if (s == "defeatedrival" || s == "defeated_rival") return phainein::ir::BoundarySubkind::DefeatedRival;
  if (s == "deonticfence" || s == "deontic_fence") return phainein::ir::BoundarySubkind::DeonticFence;
  if (s == "partialidbound" || s == "partial_id_bound") return phainein::ir::BoundarySubkind::PartialIdBound;
  throw std::invalid_argument("science::manifest: unknown BoundarySubkind '" + j.text() + "'");
}

inline phainein::ir::DeonticScope parse_deontic_scope(
    const Json& j,
    phainein::ir::DeonticScope fallback = phainein::ir::DeonticScope::PublicInfrastructure) {
  if (j.is_null()) return fallback;
  const std::string s = lower_copy(j.text());
  if (s == "publicinfrastructure" || s == "public_infrastructure") return phainein::ir::DeonticScope::PublicInfrastructure;
  if (s == "voluntarypool" || s == "voluntary_pool") return phainein::ir::DeonticScope::VoluntaryPool;
  if (s == "unconditionalfloor" || s == "unconditional_floor") return phainein::ir::DeonticScope::UnconditionalFloor;
  if (s == "intimateidentity" || s == "intimate_identity") return phainein::ir::DeonticScope::IntimateIdentity;
  throw std::invalid_argument("science::manifest: unknown DeonticScope '" + j.text() + "'");
}

inline phainein::rep::ChartKind parse_chart_kind(
    const Json& j,
    phainein::rep::ChartKind fallback = phainein::rep::ChartKind::Euclidean) {
  if (j.is_null()) return fallback;
  const std::string s = lower_copy(j.text());
  if (s == "euclidean") return phainein::rep::ChartKind::Euclidean;
  if (s == "simplexilr" || s == "simplex_ilr" || s == "ilr") return phainein::rep::ChartKind::SimplexILR;
  if (s == "standingvector" || s == "standing_vector") return phainein::rep::ChartKind::StandingVector;
  throw std::invalid_argument("science::manifest: unknown ChartKind '" + j.text() + "'");
}

inline phainein::rep::CochainSource parse_cochain_source(
    const Json& j,
    phainein::rep::CochainSource fallback = phainein::rep::CochainSource::EdgeWeight) {
  if (j.is_null()) return fallback;
  const std::string s = lower_copy(j.text());
  if (s == "edgeweight" || s == "edge_weight") return phainein::rep::CochainSource::EdgeWeight;
  if (s == "transportphase" || s == "transport_phase") return phainein::rep::CochainSource::TransportPhase;
  if (s == "weightedphase" || s == "weighted_phase") return phainein::rep::CochainSource::WeightedPhase;
  throw std::invalid_argument("science::manifest: unknown CochainSource '" + j.text() + "'");
}

inline phainein::ir::WorldlineEdge parse_edge(const Json& ej) {
  phainein::ir::WorldlineEdge e;
  e.id = ej["id"].text("");
  e.label = ej["label"].text("");
  e.carrier_id = ej["carrier_id"].text("");
  e.carrier_kind = ej["carrier_kind"].text("");
  e.tail = json_size(ej, "tail", 0);
  e.head = json_size(ej, "head", 0);
  e.origin_id = ej["origin_id"].text("");
  e.is_boundary = json_bool(ej, "is_boundary", false);
  e.weight = json_double(ej, "weight", 1.0);
  e.transport_phase = json_double(ej, "transport_phase", 0.0);
  return e;
}

inline void apply_face_metadata(const Json& fj, phainein::ir::RelationalFace& f) {
  if (fj.has("id")) f.id = fj["id"].text(f.id);
  if (fj.has("label")) f.label = fj["label"].text(f.label);
  if (fj.has("kind")) f.kind = parse_face_kind(fj["kind"], f.kind);
  if (fj.has("mechanism")) f.mechanism = fj["mechanism"].text(f.mechanism);
  if (fj.has("grade")) f.grade = parse_grade(fj["grade"], f.grade);
  if (fj.has("standing")) f.standing = parse_standing(fj["standing"], f.standing);
  if (fj.has("polarity")) f.polarity = parse_polarity(fj["polarity"], f.polarity);
  if (fj.has("boundary_subkind")) f.boundary_subkind = parse_boundary_subkind(fj["boundary_subkind"], f.boundary_subkind);
  if (fj.has("scope")) f.scope = parse_deontic_scope(fj["scope"], f.scope);
  if (fj.has("vintage_lag")) f.vintage_lag = json_double(fj, "vintage_lag", f.vintage_lag);
  if (fj.has("origin_independent")) f.origin_independent = json_bool(fj, "origin_independent", f.origin_independent);
  if (fj.has("coupling_weight")) f.coupling_weight = json_double(fj, "coupling_weight", f.coupling_weight);
}

inline phainein::ir::RelationalFace parse_face(const Json& fj) {
  phainein::ir::RelationalFace f;
  apply_face_metadata(fj, f);
  f.base = json_size(fj, "base", 0);
  if (fj.has("boundary") && !fj["boundary"].is_null()) {
    if (!fj["boundary"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_face: 'boundary' must be an array");
    }
    for (const auto& sj : fj["boundary"].as_array()) {
      morphe::topology::Step step{};
      if (sj.is_array()) {
        if (sj.size() != 2) {
          throw std::invalid_argument(
              "science::manifest::parse_face: array boundary step must have exactly 2 elements [edge, sign]");
        }
        step.edge = parse_exact_size(sj[0].as_number(), "boundary[].edge");
        step.sign = parse_exact_int(sj[1].as_number(), "boundary[].sign");
      } else if (sj.is_object()) {
        step.edge = json_size(sj, "edge", 0);
        const Json* sign_v = sj.find("sign");
        step.sign = sign_v ? parse_exact_int(sign_v->as_number(), "sign") : 1;
      } else {
        throw std::invalid_argument(
            "science::manifest::parse_face: boundary step must be a 2-element array or object");
      }
      f.boundary.push_back(step);
    }
  }
  return f;
}

}  // namespace detail

// ============================================================================
// JSON Codecs (Parsers & Serializers)
// ============================================================================

inline phainein::ir::ManifestComplex parse_complex(const Json& j) {
  if (!j.is_object()) {
    throw std::invalid_argument("science::manifest::parse_complex: expected JSON object");
  }
  phainein::ir::ManifestComplex c;
  c.name = j["name"].text("");
  c.domain_tag = j["domain_tag"].text("");

  if (j.has("occasions") && !j["occasions"].is_null()) {
    if (!j["occasions"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_complex: 'occasions' must be an array");
    }
    c.occasions.reserve(j["occasions"].size());
    for (const auto& oj : j["occasions"].as_array()) {
      phainein::ir::Occasion o;
      o.id = oj["id"].text("");
      o.label = oj["label"].text("");
      o.kind = oj["kind"].text("");
      o.time = detail::json_double(oj, "time", 0.0);
      o.locus = oj["locus"].text("");
      o.is_boundary = detail::json_bool(oj, "is_boundary", false);
      c.occasions.push_back(std::move(o));
    }
  }

  if (j.has("edges") && !j["edges"].is_null()) {
    if (!j["edges"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_complex: 'edges' must be an array");
    }
    c.edges.reserve(j["edges"].size());
    for (const auto& ej : j["edges"].as_array()) {
      c.edges.push_back(detail::parse_edge(ej));
    }
  }

  if (j.has("faces") && !j["faces"].is_null()) {
    if (!j["faces"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_complex: 'faces' must be an array");
    }
    c.faces.reserve(j["faces"].size());
    for (const auto& fj : j["faces"].as_array()) {
      c.faces.push_back(detail::parse_face(fj));
    }
  }

  return c;
}

inline Json complex_json(const phainein::ir::ManifestComplex& c) {
  Json occasions = Json::array();
  for (const auto& o : c.occasions) {
    occasions.push(Json::object({
        {"id", o.id},
        {"label", o.label},
        {"kind", o.kind},
        {"time", o.time},
        {"locus", o.locus},
        {"is_boundary", o.is_boundary},
    }));
  }

  Json edges = Json::array();
  for (const auto& e : c.edges) {
    edges.push(Json::object({
        {"id", e.id},
        {"label", e.label},
        {"carrier_id", e.carrier_id},
        {"carrier_kind", e.carrier_kind},
        {"tail", e.tail},
        {"head", e.head},
        {"origin_id", e.origin_id},
        {"is_boundary", e.is_boundary},
        {"weight", e.weight},
        {"transport_phase", e.transport_phase},
    }));
  }

  Json faces = Json::array();
  for (const auto& f : c.faces) {
    Json bnd = Json::array();
    for (const auto& s : f.boundary) {
      bnd.push(Json::object({{"edge", s.edge}, {"sign", s.sign}}));
    }
    faces.push(Json::object({
        {"id", f.id},
        {"label", f.label},
        {"kind", phainein::ir::face_kind_name(f.kind)},
        {"base", f.base},
        {"boundary", std::move(bnd)},
        {"mechanism", f.mechanism},
        {"grade", phainein::ir::grade_name(f.grade)},
        {"standing", phainein::ir::standing_name(f.standing)},
        {"polarity", phainein::ir::polarity_name(f.polarity)},
        {"boundary_subkind", phainein::ir::boundary_subkind_name(f.boundary_subkind)},
        {"scope", phainein::ir::deontic_scope_name(f.scope)},
        {"vintage_lag", f.vintage_lag},
        {"origin_independent", f.origin_independent},
        {"coupling_weight", f.coupling_weight},
    }));
  }

  return Json::object({
      {"name", c.name},
      {"domain_tag", c.domain_tag},
      {"digest_hex", c.digest_hex()},
      {"occasions", std::move(occasions)},
      {"edges", std::move(edges)},
      {"faces", std::move(faces)},
  });
}

inline phainein::compile::EvidenceEventSpec parse_evidence_spec(const Json& j) {
  if (!j.is_object()) {
    throw std::invalid_argument("science::manifest::parse_evidence_spec: expected JSON object");
  }
  phainein::compile::EvidenceEventSpec spec;
  spec.event_id = j["event_id"].text("");
  spec.locus = j["locus"].text("");
  spec.time = detail::json_double(j, "time", 0.0);
  spec.claim_id = j["claim_id"].text("");

  if (j.has("sightings") && !j["sightings"].is_null()) {
    if (!j["sightings"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_evidence_spec: 'sightings' must be an array");
    }
    for (const auto& sj : j["sightings"].as_array()) {
      phainein::compile::SightingSpec s;
      s.channel = sj["channel"].text("");
      s.origin_id = sj["origin_id"].text("");
      s.polarity = detail::parse_polarity(sj["polarity"], phainein::ir::Polarity::Support);
      s.grade = detail::parse_grade(sj["grade"], phainein::ir::EpistemicGrade::B);
      s.vintage_lag = detail::json_double(sj, "vintage_lag", 0.0);
      s.credibility_weight = detail::json_double(sj, "credibility_weight", 1.0);
      spec.sightings.push_back(std::move(s));
    }
  }

  if (j.has("absences") && !j["absences"].is_null()) {
    if (!j["absences"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_evidence_spec: 'absences' must be an array");
    }
    for (const auto& aj : j["absences"].as_array()) {
      phainein::compile::AbsenceSpec a;
      a.expected_channel = aj["expected_channel"].text("");
      a.blindspot_weight = detail::json_double(aj, "blindspot_weight", 1.0);
      a.grade = detail::parse_grade(aj["grade"], phainein::ir::EpistemicGrade::B);
      a.vintage_lag = detail::json_double(aj, "vintage_lag", 0.0);
      spec.absences.push_back(std::move(a));
    }
  }

  if (j.has("stabilizations") && !j["stabilizations"].is_null()) {
    if (!j["stabilizations"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_evidence_spec: 'stabilizations' must be an array");
    }
    for (const auto& stj : j["stabilizations"].as_array()) {
      phainein::compile::StabilizationSpec st;
      st.kind = stj["kind"].text("corroboration");
      st.source_a = stj["source_a"].text("");
      st.source_b = stj["source_b"].text("");
      st.grade = detail::parse_grade(stj["grade"], phainein::ir::EpistemicGrade::B);
      st.lag = detail::json_double(stj, "lag", 0.0);
      st.origin_independent = detail::json_bool(stj, "origin_independent", true);
      st.weight = detail::json_double(stj, "weight", 1.0);
      spec.stabilizations.push_back(std::move(st));
    }
  }

  if (j.has("readings") && !j["readings"].is_null()) {
    if (!j["readings"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_evidence_spec: 'readings' must be an array");
    }
    for (const auto& rj : j["readings"].as_array()) {
      phainein::compile::ReadingSpec r;
      r.term = rj["term"].text("");
      r.reading_name = rj["reading_name"].text("");
      r.polarity = detail::parse_polarity(rj["polarity"], phainein::ir::Polarity::Support);
      r.standing = detail::parse_standing(rj["standing"], phainein::ir::Standing::Clear);
      r.grade = detail::parse_grade(rj["grade"], phainein::ir::EpistemicGrade::B);
      r.scope = detail::parse_deontic_scope(rj["scope"], phainein::ir::DeonticScope::PublicInfrastructure);
      r.weight = detail::json_double(rj, "weight", 1.0);
      spec.readings.push_back(std::move(r));
    }
  }

  return spec;
}

inline phainein::markers::SpacetimeStream parse_stream(const Json& j) {
  if (!j.is_object()) {
    throw std::invalid_argument("science::manifest::parse_stream: expected JSON object");
  }
  phainein::markers::SpacetimeStream stream;
  stream.name = j["name"].text("");
  if (j.has("coordinate_names") && !j["coordinate_names"].is_null()) {
    if (!j["coordinate_names"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_stream: 'coordinate_names' must be an array");
    }
    stream.coordinate_names = detail::parse_string_vec(j["coordinate_names"]);
  }

  if (j.has("samples") && !j["samples"].is_null()) {
    if (!j["samples"].is_array()) {
      throw std::invalid_argument("science::manifest::parse_stream: 'samples' must be an array");
    }
    stream.samples.reserve(j["samples"].size());
    for (const auto& sj : j["samples"].as_array()) {
      phainein::markers::SpacetimeSample sample;
      sample.time = detail::json_double(sj, "time", 0.0);
      sample.subject_id = sj["subject_id"].text("subject_0");
      sample.context_id = sj["context_id"].text("ctx_0");
      sample.state = detail::parse_double_vec(sj["state"], "sample.state");
      sample.forcing = detail::json_double(sj, "forcing", 0.0);
      sample.under_decision = detail::json_bool(sj, "under_decision", false);
      stream.samples.push_back(std::move(sample));
    }
  }
  return stream;
}

inline Json loss_manifest_json(const phainein::rep::LossManifest& m) {
  return Json::object({
      {"representation_name", m.representation_name},
      {"algebraic_target", m.algebraic_target},
      {"preserved", Json(m.preserved)},
      {"lost", Json(m.lost)},
      {"reversible", m.reversible},
  });
}

inline Json boundary_json(const phainein::ir::ManifestBoundary& b) {
  return Json::object({
      {"boundary_occasions", Json(b.boundary_occasions)},
      {"boundary_edges", Json(b.boundary_edges)},
      {"aggregate_grade", phainein::ir::grade_name(b.aggregate_grade)},
      {"aggregate_standing", phainein::ir::standing_name(b.aggregate_standing)},
      {"max_vintage_lag", b.max_vintage_lag},
      {"stabilized_fraction", b.stabilized_fraction},
      {"has_silent_gap", b.has_silent_gap},
      {"deontic_clean", b.deontic_clean},
      {"digest_hex", b.digest_hex},
  });
}

inline Json diagnostics_json(const phainein::ir::StructuralDiagnostics& d) {
  Json pairs = Json::array();
  for (const auto& [i, j] : d.shared_origin_face_pairs) {
    pairs.push(Json::array({Json(i), Json(j)}));
  }
  return Json::object({
      {"valid", d.valid},
      {"error", d.error},
      {"vertices", d.vertices},
      {"edges", d.edges},
      {"faces", d.faces},
      {"euler_chi", d.euler_chi},
      {"betti", Json(d.betti)},
      {"coupling_faces", d.coupling_faces},
      {"stabilization_faces", d.stabilization_faces},
      {"exclusion_faces", d.exclusion_faces},
      {"unstabilized_coupling_faces", Json(d.unstabilized_coupling_faces)},
      {"shared_origin_face_pairs", std::move(pairs)},
      {"digest_hex", d.digest_hex},
  });
}

inline Json gauge_result_json(const phainein::rep::GaugeFieldEvaluation& g) {
  Json faces = Json::array();
  for (const auto& f : g.faces) {
    faces.push(Json::object({
        {"face_index", f.face_index},
        {"face_id", f.face_id},
        {"holonomy_trace", f.holonomy_trace},
        {"holonomy_angle", f.holonomy_angle},
        {"coupling", f.coupling},
        {"frustrated", f.frustrated},
    }));
  }
  return Json::object({
      {"group_name", g.group_name},
      {"beta", g.beta},
      {"wilson_action", g.wilson_action},
      {"mean_plaquette", g.mean_plaquette},
      {"frustration_ratio", g.frustration_ratio},
      {"gauge_invariance_error", g.gauge_invariance_error},
      {"faces", std::move(faces)},
      {"frustrated_face_indices", Json(g.frustrated_face_indices)},
      {"loss_manifest", loss_manifest_json(g.loss_manifest)},
  });
}

inline Json epistemic_result_json(const phainein::rep::EpistemicLatticeEvaluation& e) {
  Json declared = Json::array();
  for (const auto g : e.declared_grades) declared.push(phainein::ir::grade_name(g));
  Json effective = Json::array();
  for (const auto g : e.effective_grades) effective.push(phainein::ir::grade_name(g));
  Json clusters = Json::array();
  for (const auto& cl : e.shared_origin_clusters) clusters.push(Json(cl));
  Json violations = Json::array();
  for (const auto& v : e.deontic_violations) {
    violations.push(Json::object({
        {"face_index", v.face_index},
        {"face_id", v.face_id},
        {"scope", phainein::ir::deontic_scope_name(v.scope)},
        {"reason", v.reason},
    }));
  }
  return Json::object({
      {"declared_grades", std::move(declared)},
      {"effective_grades", std::move(effective)},
      {"aggregate_grade", phainein::ir::grade_name(e.aggregate_grade)},
      {"standing", phainein::ir::standing_name(e.standing)},
      {"max_vintage_lag", e.max_vintage_lag},
      {"shared_origin_clusters", std::move(clusters)},
      {"independent_origin_count", e.independent_origin_count},
      {"unstabilized_faces", Json(e.unstabilized_faces)},
      {"silent_gap_faces", Json(e.silent_gap_faces)},
      {"deontic_violations", std::move(violations)},
      {"deontic_clean", e.deontic_clean},
      {"loss_manifest", loss_manifest_json(e.loss_manifest)},
  });
}

inline Json hodge_result_json(const phainein::rep::SpectralHodgeEvaluation& h) {
  return Json::object({
      {"boundary_squared_norm", h.boundary_squared_norm},
      {"eigenvalues_l0", Json(h.eigenvalues_l0)},
      {"eigenvalues_l1", Json(h.eigenvalues_l1)},
      {"eigenvalues_l2", Json(h.eigenvalues_l2)},
      {"harmonic_dim_h0", h.harmonic_dim_h0},
      {"harmonic_dim_h1", h.harmonic_dim_h1},
      {"harmonic_dim_h2", h.harmonic_dim_h2},
      {"spectral_gap_l0", h.spectral_gap_l0},
      {"spectral_gap_l1", h.spectral_gap_l1},
      {"cochain", Json(h.cochain)},
      {"w_gradient", Json(h.w_gradient)},
      {"w_curl", Json(h.w_curl)},
      {"w_harmonic", Json(h.w_harmonic)},
      {"total_energy", h.total_energy},
      {"gradient_fraction", h.gradient_fraction},
      {"curl_fraction", h.curl_fraction},
      {"harmonic_fraction", h.harmonic_fraction},
      {"orthogonality_error", h.orthogonality_error},
      {"harmonic_residual_norm", h.harmonic_residual_norm},
      {"loss_manifest", loss_manifest_json(h.loss_manifest)},
  });
}

inline Json chart_result_json(const phainein::rep::ProjectedChart& ch) {
  Json coords = Json::array();
  for (const auto& row : ch.coordinates) coords.push(Json(row));
  return Json::object({
      {"kind", phainein::rep::chart_kind_name(ch.kind)},
      {"times", Json(ch.times)},
      {"coordinates", std::move(coords)},
      {"coordinate_names", Json(ch.coordinate_names)},
      {"subject_ids", Json(ch.subject_ids)},
      {"context_ids", Json(ch.context_ids)},
      {"loss_manifest", loss_manifest_json(ch.loss_manifest)},
  });
}

inline Json registry_summary_json(const std::vector<phainein::rep::RepresentationSummary>& summaries) {
  Json arr = Json::array();
  for (const auto& s : summaries) {
    Json scalars = Json::object();
    for (const auto& [k, v] : s.scalar_metrics) scalars.set(k, v);
    Json cats = Json::object();
    for (const auto& [k, v] : s.categorical_metrics) cats.set(k, v);
    arr.push(Json::object({
        {"representation_name", s.representation_name},
        {"algebraic_target", s.algebraic_target},
        {"scalar_metrics", std::move(scalars)},
        {"categorical_metrics", std::move(cats)},
        {"loss_manifest", loss_manifest_json(s.loss_manifest)},
    }));
  }
  return arr;
}

inline Json shock_recovery_json(const phainein::markers::ShockRecoveryReport& r) {
  Json events = Json::array();
  for (const auto& ev : r.events) {
    events.push(Json::object({
        {"subject_id", ev.subject_id},
        {"index", ev.index},
        {"time", ev.time},
        {"jump_norm", ev.jump_norm},
        {"recovery_rate", ev.recovery_rate},
        {"return_fidelity", ev.return_fidelity},
        {"residual_shift", ev.residual_shift},
    }));
  }
  return Json::object({
      {"shocks_detected", r.shocks_detected},
      {"mean_recovery_rate", r.mean_recovery_rate},
      {"mean_return_fidelity", r.mean_return_fidelity},
      {"mean_hysteresis_residual", r.mean_hysteresis_residual},
      {"recovery_asymmetry", r.recovery_asymmetry},
      {"events", std::move(events)},
  });
}

inline Json landscape_flux_json(const phainein::markers::LandscapeFluxReport& r) {
  Json wells = Json::array();
  for (const auto& w : r.wells) {
    wells.push(Json::object({
        {"bin_index", w.bin_index},
        {"center", w.center},
        {"mass", w.mass},
        {"potential_depth", w.potential_depth},
        {"escape_to_relax_ratio", w.escape_to_relax_ratio},
        {"inward_drift_score", w.inward_drift_score},
    }));
  }
  return Json::object({
      {"wells", std::move(wells)},
      {"entropy_production_rate", r.entropy_production_rate},
      {"flux_to_gradient_ratio", r.flux_to_gradient_ratio},
      {"mixture_vs_attraction_score", r.mixture_vs_attraction_score},
      {"longitudinal_attraction_confirmed", r.longitudinal_attraction_confirmed},
      {"excluded_decision_transitions", r.excluded_decision_transitions},
      {"verdict", r.verdict},
  });
}

inline Json context_invariance_json(const phainein::markers::ContextInvarianceReport& r) {
  return Json::object({
      {"contexts_count", r.contexts_count},
      {"within_context_spread", r.within_context_spread},
      {"between_context_spread", r.between_context_spread},
      {"invariance_score", r.invariance_score},
      {"deep_invariance", r.deep_invariance},
  });
}

inline Json plural_reading_union_json(const phainein::markers::PluralReadingUnionReport& r) {
  return Json::object({
      {"standing", phainein::markers::attractor_standing_name(r.standing)},
      {"admissible_count", r.admissible_count},
      {"supporting_count", r.supporting_count},
      {"supporting_readings", Json(r.supporting_readings)},
      {"dissenting_pivot_readings", Json(r.dissenting_pivot_readings)},
      {"min_depth", r.min_depth},
      {"max_depth", r.max_depth},
      {"center_spread", r.center_spread},
  });
}

inline Json safeguard_verdict_json(const phainein::markers::SafeguardVerdict& v) {
  return Json::object({
      {"admitted", v.admitted},
      {"reason", v.reason},
  });
}

inline Json markers_json(
    const phainein::markers::ShockRecoveryReport* shock,
    const phainein::markers::LandscapeFluxReport* landscape,
    const phainein::markers::ContextInvarianceReport* invariance,
    const phainein::markers::PluralReadingUnionReport* plural = nullptr,
    const phainein::markers::SafeguardVerdict* guard = nullptr) {
  Json out = Json::object();
  if (shock) out.set("shock_recovery", shock_recovery_json(*shock));
  if (landscape) out.set("landscape_flux", landscape_flux_json(*landscape));
  if (invariance) out.set("context_invariance", context_invariance_json(*invariance));
  if (plural) out.set("plural_reading_union", plural_reading_union_json(*plural));
  if (guard) out.set("anti_manipulation_guard", safeguard_verdict_json(*guard));
  return out;
}

inline Json generativity_json(const phainein::generativity::GenerativityReport& r) {
  Json candidates = Json::array();
  for (const auto& c : r.candidates) {
    candidates.push(Json::object({
        {"family", phainein::generativity::family_name(c.family)},
        {"name", c.name},
        {"parameters", Json(c.parameters)},
        {"train_rmse", c.train_rmse},
        {"holdout_rmse", c.holdout_rmse},
        {"parsimony_score", c.parsimony_score},
        {"admissible", c.admissible},
    }));
  }
  Json probe = Json::object({
      {"available", r.recommended_probe.available},
      {"probe_state", Json(r.recommended_probe.probe_state)},
      {"perturbation_delta", Json(r.recommended_probe.perturbation_delta)},
      {"probe_forcing", r.recommended_probe.probe_forcing},
      {"predicted_divergence", r.recommended_probe.predicted_divergence},
      {"rival_a", r.recommended_probe.rival_a},
      {"rival_b", r.recommended_probe.rival_b},
  });
  return Json::object({
      {"status", phainein::generativity::identifiability_status_name(r.status)},
      {"candidates", std::move(candidates)},
      {"admissible_families", Json(r.admissible_families)},
      {"best_family", r.best_family},
      {"best_holdout_rmse", r.best_holdout_rmse},
      {"unforced_drift_estimate", r.unforced_drift_estimate},
      {"forcing_confound_estimate", r.forcing_confound_estimate},
      {"recommended_probe", std::move(probe)},
  });
}

inline Json oracle_report_json(const phainein::generativity::OracleTomographyReport& r) {
  return Json::object({
      {"classification", phainein::generativity::attractor_class_name(r.classification)},
      {"basin_stability_fraction", r.basin_stability_fraction},
      {"critical_escape_radius", r.critical_escape_radius},
      {"contraction_rate", r.contraction_rate},
      {"hysteresis_area", r.hysteresis_area},
      {"permanent_latch", r.permanent_latch},
      {"commutator_norm", r.commutator_norm},
      {"state_a", Json(r.state_a)},
      {"state_b", Json(r.state_b)},
      {"state_ab", Json(r.state_ab)},
      {"state_ba", Json(r.state_ba)},
      {"full_scaffolding_retention", r.full_scaffolding_retention},
      {"zero_scaffolding_retention", r.zero_scaffolding_retention},
      {"fading_test_ratio", r.fading_test_ratio},
  });
}

inline phainein::field::FieldState parse_field_state(
    const Json& j,
    const phainein::ir::ManifestComplex& complex) {
  if (!j.is_object()) {
    throw std::invalid_argument("science::manifest::parse_field_state: expected JSON object");
  }
  if (!j.has("phi") || j["phi"].is_null()) {
    throw std::invalid_argument("science::manifest::parse_field_state: missing required 'phi'");
  }
  phainein::field::FieldState st;
  st.phi = detail::parse_double_matrix(j["phi"], "state.phi");
  if (j.has("theta") && !j["theta"].is_null()) {
    st.theta = detail::parse_double_vec(j["theta"], "state.theta");
  } else {
    st.theta.resize(complex.edges.size());
    for (std::size_t e = 0; e < complex.edges.size(); ++e) {
      st.theta[e] = complex.edges[e].transport_phase;
    }
  }
  return st;
}

inline phainein::field::UrbanFieldParams parse_urban_field_params(
    const Json& j,
    const phainein::field::FieldState& state,
    std::size_t edge_count) {
  phainein::field::UrbanFieldParams p;
  if (!state.phi.empty() && !state.phi[0].empty()) {
    p.field_dim = state.phi[0].size();
  }
  if (j.is_null()) return p;
  if (!j.is_object()) {
    throw std::invalid_argument("science::manifest::parse_urban_field_params: expected JSON object");
  }

  if (j.has("field_dim") && !j["field_dim"].is_null()) {
    p.field_dim = detail::json_size(j, "field_dim", p.field_dim);
  }
  if (j.has("default_r")) {
    p.default_r = detail::json_double(j, "default_r", p.default_r);
  }
  if (j.has("vertex_r") && !j["vertex_r"].is_null()) {
    p.vertex_r = detail::parse_double_vec(j["vertex_r"], "params.vertex_r");
  }
  if (j.has("r")) {
    const Json& rj = j["r"];
    if (rj.is_array()) {
      p.vertex_r = detail::parse_double_vec(rj, "params.r");
    } else if (rj.is_number() || rj.is_null()) {
      p.default_r = rj.as_number();
    } else {
      throw std::invalid_argument("science::manifest::parse_urban_field_params: 'r' must be a number or array");
    }
  }

  if (j.has("default_u")) {
    p.default_u = detail::json_double(j, "default_u", p.default_u);
  }
  if (j.has("vertex_u") && !j["vertex_u"].is_null()) {
    p.vertex_u = detail::parse_double_vec(j["vertex_u"], "params.vertex_u");
  }
  if (j.has("u")) {
    const Json& uj = j["u"];
    if (uj.is_array()) {
      p.vertex_u = detail::parse_double_vec(uj, "params.u");
    } else if (uj.is_number() || uj.is_null()) {
      p.default_u = uj.as_number();
    } else {
      throw std::invalid_argument("science::manifest::parse_urban_field_params: 'u' must be a number or array");
    }
  }

  if (j.has("default_J")) {
    p.default_J = detail::json_double(j, "default_J", p.default_J);
  }
  if (j.has("edge_J") && !j["edge_J"].is_null()) {
    p.edge_J = detail::parse_double_vec(j["edge_J"], "params.edge_J");
  }
  const Json* jc = j.find("edge_coupling");
  if (!jc) jc = j.find("J");
  if (jc) {
    if (jc->is_array()) {
      p.edge_J = detail::parse_double_vec(*jc, "params.edge_coupling");
    } else if (jc->is_number() || jc->is_null()) {
      p.default_J = jc->as_number();
    } else {
      throw std::invalid_argument("science::manifest::parse_urban_field_params: 'edge_coupling' must be a number or array");
    }
  }

  if (j.has("beta")) {
    p.beta = detail::json_double(j, "beta", p.beta);
  }
  p.use_edge_weights = detail::json_bool(j, "use_edge_weights", p.use_edge_weights);
  p.use_face_weights = detail::json_bool(j, "use_face_weights", p.use_face_weights);

  if (j.has("face_w") && !j["face_w"].is_null()) {
    p.face_w = detail::parse_double_vec(j["face_w"], "params.face_w");
  } else if (j.has("face_weights") && !j["face_weights"].is_null()) {
    p.face_w = detail::parse_double_vec(j["face_weights"], "params.face_weights");
  }

  const Json* hj = j.find("external_field_h");
  if (!hj) hj = j.find("h");
  if (hj && !hj->is_null()) {
    if (!hj->is_array()) {
      throw std::invalid_argument("science::manifest::parse_urban_field_params: external field 'h' must be an array");
    }
    if (!hj->as_array().empty()) {
      if ((*hj)[0].is_array()) {
        p.external_field_h = detail::parse_double_matrix(*hj, "params.h");
      } else {
        const auto uniform_h = detail::parse_double_vec(*hj, "params.h");
        p.external_field_h.assign(state.phi.size(), uniform_h);
      }
    }
  }

  if (j.has("gauge_check_seed") && !j["gauge_check_seed"].is_null()) {
    p.gauge_check_seed = detail::json_u64(j, "gauge_check_seed", p.gauge_check_seed);
  } else if (j.has("seed") && !j["seed"].is_null()) {
    p.gauge_check_seed = detail::json_u64(j, "seed", p.gauge_check_seed);
  }

  if (j.has("frozen_edges") && !j["frozen_edges"].is_null()) {
    const auto frozen = detail::parse_size_vec(j["frozen_edges"], "params.frozen_edges");
    for (std::size_t idx : frozen) {
      if (idx >= edge_count) {
        throw std::invalid_argument("science::manifest::parse_urban_field_params: frozen_edges index out of range");
      }
    }
  }

  return p;
}

inline phainein::field::FieldEvolutionConfig parse_field_evolution_config(
    const Json& cfg_j,
    const Json* params_j = nullptr) {
  phainein::field::FieldEvolutionConfig cfg;
  if (!cfg_j.is_null() && !cfg_j.is_object()) {
    throw std::invalid_argument("science::manifest::parse_field_evolution_config: expected JSON object");
  }
  bool has_cfg_frozen = false;
  if (cfg_j.is_object()) {
    if (cfg_j.has("steps")) {
      cfg.steps = detail::json_size(cfg_j, "steps", cfg.steps);
    }
    if (cfg_j.has("dt")) {
      cfg.dt = detail::json_double(cfg_j, "dt", cfg.dt);
    }
    if (cfg_j.has("temperature")) {
      cfg.temperature = detail::json_double(cfg_j, "temperature", cfg.temperature);
    }
    if (cfg_j.has("matter_mobility")) {
      cfg.matter_mobility = detail::json_double(cfg_j, "matter_mobility", cfg.matter_mobility);
    }
    if (cfg_j.has("gauge_mobility")) {
      cfg.gauge_mobility = detail::json_double(cfg_j, "gauge_mobility", cfg.gauge_mobility);
    } else if (cfg_j.has("link_mobility")) {
      cfg.gauge_mobility = detail::json_double(cfg_j, "link_mobility", cfg.gauge_mobility);
    }
    if (cfg_j.has("evolve_gauge") && !cfg_j["evolve_gauge"].is_null()) {
      cfg.evolve_gauge = detail::json_bool(cfg_j, "evolve_gauge", cfg.evolve_gauge);
    } else if (cfg_j.has("evolve_links") && !cfg_j["evolve_links"].is_null()) {
      cfg.evolve_gauge = detail::json_bool(cfg_j, "evolve_links", cfg.evolve_gauge);
    }
    if (cfg_j.has("burn_in_fraction")) {
      cfg.burn_in_fraction = detail::json_double(cfg_j, "burn_in_fraction", cfg.burn_in_fraction);
    } else if (cfg_j.has("burn_in")) {
      cfg.burn_in_fraction = detail::json_double(cfg_j, "burn_in", cfg.burn_in_fraction);
    }
    if (cfg_j.has("adaptive_backtracking_at_zero_t") && !cfg_j["adaptive_backtracking_at_zero_t"].is_null()) {
      cfg.adaptive_backtracking_at_zero_t =
          detail::json_bool(cfg_j, "adaptive_backtracking_at_zero_t", cfg.adaptive_backtracking_at_zero_t);
    }
    if (cfg_j.has("frozen_edges") && !cfg_j["frozen_edges"].is_null()) {
      cfg.frozen_edges = detail::parse_size_vec(cfg_j["frozen_edges"], "config.frozen_edges");
      has_cfg_frozen = true;
    }
    if (cfg_j.has("seed") && !cfg_j["seed"].is_null()) {
      cfg.seed = detail::json_u64(cfg_j, "seed", cfg.seed);
    }
  }
  if (!has_cfg_frozen && params_j && params_j->is_object() &&
      params_j->has("frozen_edges") && !(*params_j)["frozen_edges"].is_null()) {
    cfg.frozen_edges = detail::parse_size_vec((*params_j)["frozen_edges"], "params.frozen_edges");
  }
  return cfg;
}

inline Json field_state_json(const phainein::field::FieldState& s) {
  Json phi = Json::array();
  for (const auto& row : s.phi) {
    phi.push(Json(row));
  }
  return Json::object({
      {"phi", std::move(phi)},
      {"theta", Json(s.theta)},
  });
}

inline Json field_energy_report_json(const phainein::field::FieldEnergyReport& r) {
  return Json::object({
      {"kinetic_coupling_energy", r.kinetic_coupling_energy},
      {"potential_energy", r.potential_energy},
      {"gauge_wilson_energy", r.gauge_wilson_energy},
      {"total_free_energy", r.total_free_energy},
      {"mean_order_parameter", r.mean_order_parameter},
      {"rms_field_amplitude", r.rms_field_amplitude},
      {"edge_covariant_tension", Json(r.edge_covariant_tension)},
      {"domain_wall_edges", Json(r.domain_wall_edges)},
      {"domain_wall_fraction", r.domain_wall_fraction},
      {"plaquette_holonomies", Json(r.plaquette_holonomies)},
      {"frustrated_plaquettes", Json(r.frustrated_plaquettes)},
      {"cultural_correlation_length", r.cultural_correlation_length},
      {"relational_flux_cochain", Json(r.relational_flux_cochain)},
      {"flux_total_squared_norm", r.flux_total_squared_norm},
      {"flux_gradient_share", r.flux_gradient_share},
      {"flux_curl_share", r.flux_curl_share},
      {"flux_harmonic_share", r.flux_harmonic_share},
      {"flux_orthogonality_error", r.flux_orthogonality_error},
      {"external_field_present", r.external_field_present},
      {"gauge_invariance_error", r.gauge_invariance_error},
      {"flux_gauge_invariance_error", r.flux_gauge_invariance_error},
  });
}

inline Json field_evolution_report_json(const phainein::field::FieldEvolutionReport& r) {
  return Json::object({
      {"initial_state", field_state_json(r.initial_state)},
      {"final_state", field_state_json(r.final_state)},
      {"initial_energy", r.initial_energy},
      {"final_energy", r.final_energy},
      {"energy_monotone_nonincreasing", r.energy_monotone_nonincreasing},
      {"energy_trajectory", Json(r.energy_trajectory)},
      {"order_parameter_trajectory", Json(r.order_parameter_trajectory)},
      {"susceptibility", r.susceptibility},
      {"final_report", field_energy_report_json(r.final_report)},
  });
}

inline std::vector<phainein::field::ValueAttractorSpec> parse_value_attractors(const Json& j) {
  if (!j.is_array()) {
    throw std::invalid_argument("science::manifest::parse_value_attractors: 'attractors' must be an array");
  }
  std::vector<phainein::field::ValueAttractorSpec> out;
  out.reserve(j.size());
  for (const auto& aj : j.as_array()) {
    if (!aj.is_object()) {
      throw std::invalid_argument("science::manifest::parse_value_attractors: each attractor must be an object");
    }
    phainein::field::ValueAttractorSpec a;
    a.id = aj["id"].text("");
    a.label = aj["label"].text("");
    a.mass = detail::json_double(aj, "mass", 0.0);
    a.barrier_depth = detail::json_double(aj, "barrier_depth", 0.0);
    if (aj.has("representative_profile") && !aj["representative_profile"].is_null()) {
      a.representative_profile =
          detail::parse_double_vec(aj["representative_profile"], "attractor.representative_profile");
    }
    out.push_back(std::move(a));
  }
  return out;
}

inline std::vector<phainein::field::PolicyOptionProfile> parse_policy_options(const Json& j) {
  if (!j.is_array()) {
    throw std::invalid_argument("science::manifest::parse_policy_options: 'options' must be an array");
  }
  std::vector<phainein::field::PolicyOptionProfile> out;
  out.reserve(j.size());
  for (const auto& oj : j.as_array()) {
    if (!oj.is_object()) {
      throw std::invalid_argument("science::manifest::parse_policy_options: each option must be an object");
    }
    phainein::field::PolicyOptionProfile opt;
    opt.id = oj["id"].text("");
    opt.label = oj["label"].text("");
    if (oj.has("fit_outcomes") && !oj["fit_outcomes"].is_null()) {
      opt.fit_outcomes = detail::parse_double_vec(oj["fit_outcomes"], "option.fit_outcomes");
    }
    if (oj.has("attractor_standings") && !oj["attractor_standings"].is_null()) {
      if (!oj["attractor_standings"].is_array()) {
        throw std::invalid_argument("science::manifest::parse_policy_options: 'attractor_standings' must be an array");
      }
      opt.attractor_standings.reserve(oj["attractor_standings"].size());
      for (const auto& sj : oj["attractor_standings"].as_array()) {
        if (!sj.is_string()) {
          throw std::invalid_argument("science::manifest::parse_policy_options: each standing must be a string");
        }
        opt.attractor_standings.push_back(detail::parse_standing(sj));
      }
    }
    opt.reading_robustness = detail::json_double(oj, "reading_robustness", 1.0);
    opt.targets_population_value_shift = detail::json_bool(oj, "targets_population_value_shift", false);
    out.push_back(std::move(opt));
  }
  return out;
}

inline phainein::field::AttractorMetricConfig parse_attractor_metric_config(const Json& j) {
  phainein::field::AttractorMetricConfig cfg;
  if (j.is_null()) return cfg;
  if (!j.is_object()) {
    throw std::invalid_argument("science::manifest::parse_attractor_metric_config: 'config' must be an object");
  }
  if (j.has("coverage_threshold") && !j["coverage_threshold"].is_null()) {
    cfg.coverage_threshold = detail::parse_standing(j["coverage_threshold"], cfg.coverage_threshold);
  }
  if (j.has("minority_persistence_floor")) {
    cfg.minority_persistence_floor =
        detail::json_double(j, "minority_persistence_floor", cfg.minority_persistence_floor);
  }
  return cfg;
}

inline Json attractor_policy_report_json(const phainein::field::AttractorPolicyReport& r) {
  Json opts = Json::array();
  for (const auto& ev : r.options) {
    opts.push(Json::object({
        {"id", ev.id},
        {"admitted", ev.admitted},
        {"refusal_reason", ev.refusal_reason},
        {"pareto_undominated", ev.pareto_undominated},
        {"is_bridging", ev.is_bridging},
        {"threshold_coverage", ev.threshold_coverage},
        {"reading_robustness", ev.reading_robustness},
        {"untenable_persistent_minorities", Json(ev.untenable_persistent_minorities)},
        {"value_kind_signature", ev.value_kind_signature},
        {"leximin_vector", Json(ev.leximin_vector)},
    }));
  }
  Json archive = Json::object();
  for (const auto& [sig, ids] : r.quality_diversity_archive) {
    archive.set(sig, Json(ids));
  }
  return Json::object({
      {"options", std::move(opts)},
      {"refused_manipulation_ids", Json(r.refused_manipulation_ids)},
      {"pareto_undominated_ids", Json(r.pareto_undominated_ids)},
      {"leximin_bridging_ranking", Json(r.leximin_bridging_ranking)},
      {"quality_diversity_archive", std::move(archive)},
  });
}

// ============================================================================
// Main JSON Operation Dispatcher (11 operations)
// ============================================================================

inline Json answer(const Json& req) {
  const std::string op = req["op"].text("");

  // 1. diagnose_complex
  if (op == "diagnose_complex") {
    const auto complex = parse_complex(req.has("complex") ? req["complex"] : req);
    const auto diag = complex.diagnose();
    const auto bnd = complex.boundary_manifest();
    return Json::object({
        {"diagnostics", diagnostics_json(diag)},
        {"boundary", boundary_json(bnd)},
    });
  }

  // 2. evaluate_representations
  if (op == "evaluate_representations") {
    const auto complex = parse_complex(req["complex"]);
    const double beta = detail::json_double(req, "beta", 1.0);
    const auto chart_kind = detail::parse_chart_kind(req["chart_kind"], phainein::rep::ChartKind::Euclidean);
    const double ilr_pseudocount = detail::json_double(req, "ilr_pseudocount", 0.5);
    const auto cochain_source = detail::parse_cochain_source(req["cochain_source"], phainein::rep::CochainSource::EdgeWeight);

    const auto z2 = phainein::rep::GaugeFieldRep(phainein::rep::GaugeGroupKind::Z2, 2, beta).evaluate(complex);
    const auto u1 = phainein::rep::GaugeFieldRep(phainein::rep::GaugeGroupKind::U1, 2, beta).evaluate(complex);
    const auto epi = phainein::rep::EpistemicLatticeRep{}.evaluate(complex);

    phainein::rep::SpectralHodgeRep hodge_rep(cochain_source);
    const auto hodge = (req.has("cochain") && req["cochain"].is_array())
                           ? hodge_rep.evaluate(complex, detail::parse_double_vec(req["cochain"], "cochain"))
                           : hodge_rep.evaluate(complex);

    const auto chart = phainein::rep::ChartProjectionRep(chart_kind, ilr_pseudocount).evaluate(complex);
    const auto summary = phainein::rep::RepresentationRegistry{}.evaluate_all(complex);

    Json out = Json::object({
        {"gauge_z2", gauge_result_json(z2)},
        {"gauge_u1", gauge_result_json(u1)},
        {"epistemic_lattice", epistemic_result_json(epi)},
        {"spectral_hodge", hodge_result_json(hodge)},
        {"chart_projection", chart_result_json(chart)},
        {"registry_summary", registry_summary_json(summary)},
    });

    Json manifests = Json::object({
        {"gauge_z2", loss_manifest_json(z2.loss_manifest)},
        {"gauge_u1", loss_manifest_json(u1.loss_manifest)},
        {"epistemic_lattice", loss_manifest_json(epi.loss_manifest)},
        {"spectral_hodge", loss_manifest_json(hodge.loss_manifest)},
        {"chart_projection", loss_manifest_json(chart.loss_manifest)},
    });

    if (req.has("order") && !req["order"].is_null()) {
      const std::size_t order = detail::json_size(req, "order", 2);
      if (order < 2) {
        throw std::invalid_argument("science::manifest::evaluate_representations: gauge_zn order must be >= 2");
      }
      const auto zn = phainein::rep::GaugeFieldRep(phainein::rep::GaugeGroupKind::ZN, order, beta).evaluate(complex);
      out.set("gauge_zn", gauge_result_json(zn));
      manifests.set("gauge_zn", loss_manifest_json(zn.loss_manifest));
    }

    out.set("loss_manifests", std::move(manifests));
    return out;
  }

  // 3. compile_evidence_snowflake
  if (op == "compile_evidence_snowflake") {
    const Json& spec_json = (req.has("spec") && req["spec"].is_object()) ? req["spec"] : req;
    const auto spec = parse_evidence_spec(spec_json);
    const double beta = detail::json_double(req, "beta", 1.0);
    const auto cochain_source = detail::parse_cochain_source(req["cochain_source"], phainein::rep::CochainSource::EdgeWeight);

    const auto compiled = phainein::compile::compile_evidence_snowflake(spec);
    const auto diag = compiled.complex.diagnose();
    const auto z2 = phainein::rep::GaugeFieldRep(phainein::rep::GaugeGroupKind::Z2, 2, beta).evaluate(compiled.complex);
    const auto epi = phainein::rep::EpistemicLatticeRep{}.evaluate(compiled.complex);
    const auto hodge = phainein::rep::SpectralHodgeRep(cochain_source).evaluate(compiled.complex);

    return Json::object({
        {"complex", complex_json(compiled.complex)},
        {"boundary", boundary_json(compiled.boundary)},
        {"diagnostics", diagnostics_json(diag)},
        {"loss_manifest", loss_manifest_json(compiled.manifest)},
        {"gauge_z2", gauge_result_json(z2)},
        {"epistemic_lattice", epistemic_result_json(epi)},
        {"spectral_hodge", hodge_result_json(hodge)},
    });
  }

  // 4. compile_perturbation_loop
  if (op == "compile_perturbation_loop") {
    const Json& qj = (req.has("quartet") && req["quartet"].is_object()) ? req["quartet"] : req;

    phainein::compile::PerturbationQuartet q;
    q.probe_id = qj.has("name") ? qj["name"].text("perturbation_loop") : qj["probe_id"].text("perturbation_loop");
    q.op_a_name = qj["op_a_name"].text("A");
    q.op_b_name = qj["op_b_name"].text("B");
    q.x0 = detail::parse_double_vec(qj["x0"], "x0");
    q.xA = detail::parse_double_vec(qj.has("xa") ? qj["xa"] : qj["xA"], "xa");
    q.xB = detail::parse_double_vec(qj.has("xb") ? qj["xb"] : qj["xB"], "xb");
    q.xAB = detail::parse_double_vec(qj.has("xab") ? qj["xab"] : qj["xAB"], "xab");
    q.xBA = detail::parse_double_vec(qj.has("xba") ? qj["xba"] : qj["xBA"], "xba");
    q.scale = detail::json_double(qj, "scale", 1.0);
    q.grade = detail::parse_grade(qj["grade"], phainein::ir::EpistemicGrade::B);

    auto compiled = phainein::compile::compile_perturbation_loop(q);
    double commutator_norm = phainein::compile::detail::l2_distance(q.xAB, q.xBA);
    double hysteresis_gap = commutator_norm;

    if (qj.has("hysteresis_gap") && !qj["hysteresis_gap"].is_null()) {
      const double supplied_gap = qj["hysteresis_gap"].as_number();
      if (!std::isfinite(supplied_gap) || supplied_gap < 0.0) {
        throw std::invalid_argument("science::manifest::compile_perturbation_loop: hysteresis_gap must be finite and non-negative");
      }
      hysteresis_gap = supplied_gap;
      // If xAB == xBA but an explicit positive hysteresis_gap was provided, encode it on the hysteresis edge.
      if (commutator_norm <= 1e-12 && supplied_gap > 1e-12 && compiled.complex.edges.size() >= 3 && !compiled.complex.faces.empty()) {
        const double theta = std::numbers::pi * std::min(1.0, supplied_gap / q.scale);
        compiled.complex.edges[2].weight = supplied_gap;
        compiled.complex.edges[2].transport_phase = theta;
        compiled.complex.faces[0].polarity = phainein::ir::Polarity::Conflict;
        compiled.complex.faces[0].standing = phainein::ir::Standing::Arguable;
        compiled.boundary = compiled.complex.boundary_manifest();
      }
    }

    const double beta = detail::json_double(req, "beta", 1.0);
    const auto diag = compiled.complex.diagnose();
    const auto u1 = phainein::rep::GaugeFieldRep(phainein::rep::GaugeGroupKind::U1, 2, beta).evaluate(compiled.complex);

    return Json::object({
        {"complex", complex_json(compiled.complex)},
        {"boundary", boundary_json(compiled.boundary)},
        {"diagnostics", diagnostics_json(diag)},
        {"loss_manifest", loss_manifest_json(compiled.manifest)},
        {"gauge_u1", gauge_result_json(u1)},
        {"commutator_norm", commutator_norm},
        {"hysteresis_gap", hysteresis_gap},
    });
  }

  // 5. foam_move
  if (op == "foam_move") {
    const std::string move = detail::lower_copy(req["move"].text(""));

    if (move == "flip") {
      auto complex = parse_complex(req["complex"]);
      const std::size_t face_idx = detail::json_size(req, "face_idx", 0);
      if (face_idx >= complex.faces.size()) {
        throw std::invalid_argument("science::manifest::foam_move(flip): face_idx out of range");
      }
      const auto& cur = complex.faces[face_idx];
      const auto new_grade = detail::parse_grade(
          req.has("new_grade") ? req["new_grade"] : req["grade"], cur.grade);
      const auto new_polarity = detail::parse_polarity(
          req.has("new_polarity") ? req["new_polarity"] : req["polarity"], cur.polarity);
      const auto new_standing = detail::parse_standing(
          req.has("new_standing") ? req["new_standing"] : req["standing"], cur.standing);
      complex.flip_face_annotation(face_idx, new_grade, new_polarity, new_standing);
      return Json::object({
          {"move", "flip"},
          {"complex", complex_json(complex)},
          {"boundary", boundary_json(complex.boundary_manifest())},
          {"diagnostics", diagnostics_json(complex.diagnose())},
      });
    }

    if (move == "split") {
      auto complex = parse_complex(req["complex"]);
      const std::size_t face_idx = detail::json_size(req, "face_idx", 0);
      if (face_idx >= complex.faces.size()) {
        throw std::invalid_argument("science::manifest::foam_move(split): face_idx out of range");
      }
      const std::size_t va = req.has("split_vertex_a")
                                 ? detail::json_size(req, "split_vertex_a", 0)
                                 : detail::json_size(req, "vertex_a", 0);
      const std::size_t vb = req.has("split_vertex_b")
                                 ? detail::json_size(req, "split_vertex_b", 0)
                                 : detail::json_size(req, "vertex_b", 0);

      phainein::ir::WorldlineEdge chord;
      if (req.has("chord") && req["chord"].is_object()) {
        chord = detail::parse_edge(req["chord"]);
      } else {
        chord.label = "chord";
        chord.tail = va;
        chord.head = vb;
        chord.weight = 1.0;
        chord.transport_phase = 0.0;
      }

      phainein::ir::RelationalFace left_meta = complex.faces[face_idx];
      left_meta.id.clear();
      if (req.has("left_meta") && req["left_meta"].is_object()) {
        detail::apply_face_metadata(req["left_meta"], left_meta);
      }

      phainein::ir::RelationalFace right_meta = complex.faces[face_idx];
      right_meta.id.clear();
      if (req.has("right_meta") && req["right_meta"].is_object()) {
        detail::apply_face_metadata(req["right_meta"], right_meta);
      }

      const auto [left_idx, right_idx] =
          complex.split_face(face_idx, va, vb, std::move(chord), std::move(left_meta), std::move(right_meta));

      return Json::object({
          {"move", "split"},
          {"left_face_index", left_idx},
          {"right_face_index", right_idx},
          {"complex", complex_json(complex)},
          {"boundary", boundary_json(complex.boundary_manifest())},
          {"diagnostics", diagnostics_json(complex.diagnose())},
      });
    }

    if (move == "glue") {
      const auto a = parse_complex(req.has("complex_a") ? req["complex_a"] : req["a"]);
      const auto b = parse_complex(req.has("complex_b") ? req["complex_b"] : req["b"]);
      std::vector<std::pair<std::string, std::string>> pairs;
      if (req.has("shared_occasion_ids") && !req["shared_occasion_ids"].is_null()) {
        if (!req["shared_occasion_ids"].is_array()) {
          throw std::invalid_argument("science::manifest::foam_move(glue): 'shared_occasion_ids' must be an array");
        }
        for (const auto& pj : req["shared_occasion_ids"].as_array()) {
          if (pj.is_array() && pj.size() == 2) {
            pairs.emplace_back(pj[0].text(), pj[1].text());
          } else if (pj.is_object()) {
            const std::string ida = pj.has("id_a") ? pj["id_a"].text() : pj["a"].text();
            const std::string idb = pj.has("id_b") ? pj["id_b"].text() : pj["b"].text();
            pairs.emplace_back(ida, idb);
          } else {
            throw std::invalid_argument("science::manifest::foam_move(glue): invalid shared_occasion_ids entry");
          }
        }
      }
      const std::string glued_name = req.has("glued_name") ? req["glued_name"].text("") : req["name"].text("");
      const auto glued = phainein::ir::ManifestComplex::glue(a, b, pairs, glued_name);
      return Json::object({
          {"move", "glue"},
          {"complex", complex_json(glued)},
          {"boundary", boundary_json(glued.boundary_manifest())},
          {"diagnostics", diagnostics_json(glued.diagnose())},
      });
    }

    throw std::invalid_argument("science::manifest::foam_move: unknown move '" + req["move"].text() + "' (expected flip, split, or glue)");
  }

  // 6. analyze_markers
  if (op == "analyze_markers") {
    const bool has_stream = req.has("stream") && !req["stream"].is_null();
    const bool has_readings = req.has("readings") && !req["readings"].is_null();
    const bool has_objective = req.has("objective") && !req["objective"].is_null();
    if (!has_stream && !has_readings && !has_objective) {
      throw std::invalid_argument("science::manifest::analyze_markers: supply at least one of 'stream', 'readings', or 'objective'");
    }

    phainein::markers::ShockRecoveryReport shock_rep;
    phainein::markers::LandscapeFluxReport landscape_rep;
    phainein::markers::ContextInvarianceReport inv_rep;
    if (has_stream) {
      const auto stream = parse_stream(req["stream"]);
      const double shock_sigma = detail::json_double(req, "shock_sigma", 3.0);
      const std::size_t horizon = detail::json_size(req, "horizon", 8);
      const double min_jump_floor = detail::json_double(req, "min_jump_floor", 0.25);
      const std::size_t num_bins = detail::json_size(req, "num_bins", 24);
      const double smoothing_eps = detail::json_double(req, "smoothing_eps", 1e-6);
      const double invariance_threshold = detail::json_double(req, "invariance_threshold", 0.70);

      shock_rep = phainein::markers::detect_shock_recovery(stream, shock_sigma, horizon, min_jump_floor);
      landscape_rep = phainein::markers::analyze_landscape_and_flux(stream, num_bins, smoothing_eps);
      inv_rep = phainein::markers::measure_cross_context_invariance(stream, invariance_threshold);
    }

    phainein::markers::PluralReadingUnionReport plural_rep;
    if (has_readings) {
      if (!req["readings"].is_array()) {
        throw std::invalid_argument("science::manifest::analyze_markers: 'readings' must be an array");
      }
      std::vector<phainein::markers::ReadingAttractorEstimate> estimates;
      estimates.reserve(req["readings"].size());
      for (const auto& rj : req["readings"].as_array()) {
        phainein::markers::ReadingAttractorEstimate est;
        est.reading_name = rj["reading_name"].text("");
        est.admissible = detail::json_bool(rj, "admissible", true);
        est.attractor_found = detail::json_bool(rj, "attractor_found", false);
        est.center = detail::json_double(rj, "center", 0.0);
        est.depth = detail::json_double(rj, "depth", 0.0);
        estimates.push_back(std::move(est));
      }
      plural_rep = phainein::markers::evaluate_plural_reading_union(estimates);
    }

    phainein::markers::SafeguardVerdict guard_rep;
    if (has_objective) {
      const Json& oj = req["objective"];
      if (!oj.is_object()) {
        throw std::invalid_argument("science::manifest::analyze_markers: 'objective' must be an object");
      }
      phainein::markers::SearchObjectiveSpec spec;
      spec.name = oj["name"].text("");
      spec.optimizes_policy_option = detail::json_bool(oj, "optimizes_policy_option", true);
      spec.targets_population_value_shift = detail::json_bool(oj, "targets_population_value_shift", false);
      spec.uses_post_decision_unmarked_records = detail::json_bool(oj, "uses_post_decision_unmarked_records", false);
      guard_rep = phainein::markers::check_anti_manipulation_guard(spec);
    }

    return markers_json(
        has_stream ? &shock_rep : nullptr,
        has_stream ? &landscape_rep : nullptr,
        has_stream ? &inv_rep : nullptr,
        has_readings ? &plural_rep : nullptr,
        has_objective ? &guard_rep : nullptr);
  }

  // 7. reconstruct_generativity
  if (op == "reconstruct_generativity") {
    const auto stream = parse_stream(req["stream"]);
    const double equivalence_tol = detail::json_double(req, "equivalence_tol", 0.10);
    const double abs_tol = detail::json_double(req, "abs_tol", 0.02);
    const double max_explainable_rmse = detail::json_double(req, "max_explainable_rmse", 5.0);
    const auto report =
        phainein::generativity::reconstruct_generativity(stream, equivalence_tol, abs_tol, max_explainable_rmse);
    return generativity_json(report);
  }

  // 8. probe_builtin_oracle
  if (op == "probe_builtin_oracle") {
    const std::string kind = detail::lower_copy(req["kind"].text("deep_well"));

    phainein::generativity::OracleProbeConfig cfg;
    phainein::generativity::StepOracle oracle;

    const bool is_2d = (kind == "noncommutative_2d" || kind == "commuting_2d");
    const bool is_bistable = (kind == "bistable_double_well");

    if (req.has("baseline_state") && !req["baseline_state"].is_null()) {
      cfg.baseline_state = detail::parse_double_vec(req["baseline_state"], "baseline_state");
    } else if (is_2d) {
      cfg.baseline_state = {0.0, 0.0};
    } else if (is_bistable) {
      cfg.baseline_state = {-1.0};
    } else {
      cfg.baseline_state = {0.0};
    }

    if (cfg.baseline_state.empty()) {
      throw std::invalid_argument("science::manifest::probe_builtin_oracle: baseline_state must be non-empty");
    }
    const std::size_t dim = cfg.baseline_state.size();
    if (is_2d && dim < 2) {
      throw std::invalid_argument("science::manifest::probe_builtin_oracle: " + kind + " requires baseline_state dim >= 2");
    }

    if (req.has("probe_a") && !req["probe_a"].is_null()) {
      cfg.probe_a = detail::parse_double_vec(req["probe_a"], "probe_a");
    } else {
      cfg.probe_a.assign(dim, 0.0);
      cfg.probe_a[0] = 1.0;
    }

    if (req.has("probe_b") && !req["probe_b"].is_null()) {
      cfg.probe_b = detail::parse_double_vec(req["probe_b"], "probe_b");
    } else {
      cfg.probe_b.assign(dim, 0.0);
      if (dim >= 2) {
        cfg.probe_b[1] = 1.0;
      } else {
        cfg.probe_b[0] = -1.0;
      }
    }

    cfg.return_tolerance = detail::json_double(req, "return_tolerance", 0.20);
    cfg.max_radius = detail::json_double(req, "max_radius", 2.0);
    cfg.radii_steps = detail::json_size(req, "radii_steps", 8);
    cfg.trials_per_radius = detail::json_size(req, "trials_per_radius", 12);
    cfg.settle_steps = detail::json_size(req, "settle_steps", is_bistable ? 18 : 12);
    cfg.hysteresis_max_force = detail::json_double(req, "hysteresis_max_force", 1.5);
    cfg.hysteresis_steps = detail::json_size(req, "hysteresis_steps", is_bistable ? 12 : 10);
    cfg.seed = detail::json_u64(req, "seed", 20261129ULL);

    const std::vector<double> x0_ref = cfg.baseline_state;
    const double dt = detail::json_double(req, "dt", is_bistable ? 0.15 : 0.25);
    if (!std::isfinite(dt)) {
      throw std::invalid_argument("science::manifest::probe_builtin_oracle: dt must be finite");
    }

    auto require_finite_param = [](double val, const char* name) {
      if (!std::isfinite(val)) {
        throw std::invalid_argument(std::string("science::manifest::probe_builtin_oracle: non-finite parameter '") + name + "'");
      }
      return val;
    };

    if (kind == "deep_well") {
      const double stiffness = require_finite_param(detail::json_double(req, "stiffness", 1.6), "stiffness");
      const double scaffolding = require_finite_param(detail::json_double(req, "scaffolding", 0.0), "scaffolding");
      oracle = [x0_ref, dt, stiffness, scaffolding](
                   const std::vector<double>& x,
                   const std::vector<double>& p,
                   double s) {
        std::vector<double> nxt(x.size(), 0.0);
        const double k_eff = stiffness + scaffolding * s;
        for (std::size_t d = 0; d < x.size(); ++d) {
          nxt[d] = x[d] + dt * (-k_eff * (x[d] - x0_ref[d]) + p[d]);
        }
        return nxt;
      };
    } else if (kind == "thin_compliance") {
      const double scaffolding = require_finite_param(detail::json_double(req, "scaffolding", 2.2), "scaffolding");
      const double stiffness = require_finite_param(detail::json_double(req, "stiffness", 0.0), "stiffness");
      const double drift = require_finite_param(detail::json_double(req, "drift", 0.45), "drift");
      oracle = [x0_ref, dt, scaffolding, stiffness, drift](
                   const std::vector<double>& x,
                   const std::vector<double>& p,
                   double s) {
        std::vector<double> nxt(x.size(), 0.0);
        for (std::size_t d = 0; d < x.size(); ++d) {
          const double pull = -(stiffness + scaffolding * s) * (x[d] - x0_ref[d]);
          const double faded_drift = drift * (1.0 - s);
          nxt[d] = x[d] + dt * (pull + faded_drift + p[d]);
        }
        return nxt;
      };
    } else if (kind == "bistable_double_well") {
      const double stiffness = require_finite_param(detail::json_double(req, "stiffness", 1.0), "stiffness");
      const double coupling = require_finite_param(detail::json_double(req, "coupling", 1.0), "coupling");
      oracle = [dt, stiffness, coupling](
                   const std::vector<double>& x,
                   const std::vector<double>& p,
                   double /*s*/) {
        std::vector<double> nxt(x.size(), 0.0);
        for (std::size_t d = 0; d < x.size(); ++d) {
          const double v = stiffness * (x[d] - coupling * x[d] * x[d] * x[d]) + p[d];
          nxt[d] = std::clamp(x[d] + dt * v, -5.0, 5.0);
        }
        return nxt;
      };
    } else if (kind == "unstable_drift") {
      const double drift = require_finite_param(detail::json_double(req, "drift", 0.35), "drift");
      oracle = [drift](
                   const std::vector<double>& x,
                   const std::vector<double>& p,
                   double /*s*/) {
        std::vector<double> nxt(x.size(), 0.0);
        for (std::size_t d = 0; d < x.size(); ++d) {
          nxt[d] = x[d] + drift + p[d];
        }
        return nxt;
      };
    } else if (kind == "noncommutative_2d") {
      const double coupling = require_finite_param(detail::json_double(req, "coupling", 0.8), "coupling");
      const double stiffness = require_finite_param(detail::json_double(req, "stiffness", 0.0), "stiffness");
      oracle = [dt, coupling, stiffness](
                   const std::vector<double>& x,
                   const std::vector<double>& p,
                   double /*s*/) {
        std::vector<double> nxt = x;
        const double decay = 1.0 - dt * stiffness;
        nxt[0] = decay * x[0] + p[0] * (1.0 + coupling * x[1]);
        nxt[1] = decay * x[1] + p[1] * (1.0 - coupling * x[0]);
        for (std::size_t d = 2; d < x.size(); ++d) {
          nxt[d] = decay * x[d] + p[d];
        }
        return nxt;
      };
    } else if (kind == "commuting_2d") {
      const double stiffness = require_finite_param(detail::json_double(req, "stiffness", 0.0), "stiffness");
      oracle = [dt, stiffness](
                   const std::vector<double>& x,
                   const std::vector<double>& p,
                   double /*s*/) {
        std::vector<double> nxt(x.size(), 0.0);
        const double decay = 1.0 - dt * stiffness;
        for (std::size_t d = 0; d < x.size(); ++d) {
          nxt[d] = decay * x[d] + p[d];
        }
        return nxt;
      };
    } else {
      throw std::invalid_argument(
          "science::manifest::probe_builtin_oracle: unknown kind '" + kind +
          "' (expected deep_well, thin_compliance, bistable_double_well, unstable_drift, noncommutative_2d, or commuting_2d)");
    }

    const auto tom = phainein::generativity::probe_attractor_oracle(oracle, cfg);

    // Use the safely finite-checked intermediate states state_a / state_b from probe_attractor_oracle
    // so exploding oracles never crash compile_perturbation_loop.
    phainein::compile::PerturbationQuartet quartet;
    quartet.probe_id = "oracle_commutator:" + kind;
    quartet.op_a_name = "T_A";
    quartet.op_b_name = "T_B";
    quartet.x0 = cfg.baseline_state;
    quartet.xA = tom.state_a;
    quartet.xB = tom.state_b;
    quartet.xAB = tom.state_ab;
    quartet.xBA = tom.state_ba;
    quartet.scale = detail::json_double(req, "scale", 1.0);
    quartet.grade = detail::parse_grade(req["grade"], phainein::ir::EpistemicGrade::B);

    const auto loop = phainein::compile::compile_perturbation_loop(quartet);
    const double beta = detail::json_double(req, "beta", 1.0);
    const auto u1 = phainein::rep::GaugeFieldRep(phainein::rep::GaugeGroupKind::U1, 2, beta).evaluate(loop.complex);

    return Json::object({
        {"kind", kind},
        {"report", oracle_report_json(tom)},
        {"commutator_loop", Json::object({
            {"complex", complex_json(loop.complex)},
            {"boundary", boundary_json(loop.boundary)},
            {"diagnostics", diagnostics_json(loop.complex.diagnose())},
            {"loss_manifest", loss_manifest_json(loop.manifest)},
            {"gauge_u1", gauge_result_json(u1)},
        })},
    });
  }

  // 9. field_diagnose
  if (op == "field_diagnose") {
    const auto complex = parse_complex(req["complex"]);
    const auto state = parse_field_state(req["state"], complex);
    const auto params = parse_urban_field_params(
        req.has("params") ? req["params"] : Json(), state, complex.edges.size());
    const auto report = phainein::field::compute_field_energy(complex, state, params);
    return field_energy_report_json(report);
  }

  // 10. field_evolve
  if (op == "field_evolve") {
    const auto complex = parse_complex(req["complex"]);
    const auto state = parse_field_state(req["state"], complex);
    const Json* params_ptr = req.find("params");
    const auto params = parse_urban_field_params(
        params_ptr ? *params_ptr : Json(), state, complex.edges.size());
    const auto config = parse_field_evolution_config(
        req.has("config") ? req["config"] : Json(), params_ptr);
    const auto report = phainein::field::evolve_urban_field(complex, state, params, config);
    return field_evolution_report_json(report);
  }

  // 11. evaluate_attractor_metrics
  if (op == "evaluate_attractor_metrics") {
    const auto attractors = parse_value_attractors(req["attractors"]);
    const auto options = parse_policy_options(req["options"]);
    const auto cfg = (req.has("config") && !req["config"].is_null())
                         ? parse_attractor_metric_config(req["config"])
                         : parse_attractor_metric_config(req);
    const auto report = phainein::field::evaluate_attractor_metrics(attractors, options, cfg);
    return attractor_policy_report_json(report);
  }

  throw std::invalid_argument("science::manifest: unknown operation '" + op + "'");
}

}  // namespace science::manifest
