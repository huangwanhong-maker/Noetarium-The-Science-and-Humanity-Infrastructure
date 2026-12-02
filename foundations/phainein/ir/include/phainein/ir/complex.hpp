// GR Manifestational Intermediate Representation (IR): typed 2-dimensional CW complexes
// carrying Bulk–Boundary Duality, three pure GRT primitive face kinds (Coupling,
// Stabilization, BoundaryExclusion), evolutionary local foam moves (split_face,
// flip_face_annotation, glue), structural diagnostics, and SHA-256 fixity sealing.
//
// Pure header-only C++20; zero file, network, or stdout I/O.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <archeion/fixity/sha256.hpp>
#include <morphe/topology/cw_complex.hpp>
#include <morphe/topology/invariants.hpp>

namespace phainein::ir {

// The three pure GRT primitive 2-cell kinds.
enum class FaceKind {
  Coupling,
  Stabilization,
  BoundaryExclusion,
};

inline const char* face_kind_name(FaceKind k) {
  switch (k) {
    case FaceKind::Coupling: return "Coupling";
    case FaceKind::Stabilization: return "Stabilization";
    case FaceKind::BoundaryExclusion: return "BoundaryExclusion";
  }
  return "Unknown";
}

// Monotone epistemic grade meet-semilattice: C < B < A.
enum class EpistemicGrade {
  C = 1,
  B = 2,
  A = 3,
};

inline EpistemicGrade grade_meet(EpistemicGrade a, EpistemicGrade b) {
  return static_cast<int>(a) <= static_cast<int>(b) ? a : b;
}

inline const char* grade_name(EpistemicGrade g) {
  switch (g) {
    case EpistemicGrade::C: return "C";
    case EpistemicGrade::B: return "B";
    case EpistemicGrade::A: return "A";
  }
  return "C";
}

// 4-valued cautious epistemic standing.
enum class Standing {
  Clear,
  Arguable,
  Untenable,
  Unknown,
};

inline const char* standing_name(Standing s) {
  switch (s) {
    case Standing::Clear: return "Clear";
    case Standing::Arguable: return "Arguable";
    case Standing::Untenable: return "Untenable";
    case Standing::Unknown: return "Unknown";
  }
  return "Unknown";
}

enum class Polarity {
  Conflict = -1,
  Neutral = 0,
  Support = 1,
};

inline const char* polarity_name(Polarity p) {
  switch (p) {
    case Polarity::Conflict: return "Conflict";
    case Polarity::Neutral: return "Neutral";
    case Polarity::Support: return "Support";
  }
  return "Neutral";
}

enum class BoundarySubkind {
  None,
  SilentGap,
  DefeatedRival,
  DeonticFence,
  PartialIdBound,
};

inline const char* boundary_subkind_name(BoundarySubkind b) {
  switch (b) {
    case BoundarySubkind::None: return "None";
    case BoundarySubkind::SilentGap: return "SilentGap";
    case BoundarySubkind::DefeatedRival: return "DefeatedRival";
    case BoundarySubkind::DeonticFence: return "DeonticFence";
    case BoundarySubkind::PartialIdBound: return "PartialIdBound";
  }
  return "None";
}

// Care-Ethics Deontic Scope tiers for constitutional firewall enforcement.
enum class DeonticScope {
  PublicInfrastructure,
  VoluntaryPool,
  UnconditionalFloor,
  IntimateIdentity,
};

inline const char* deontic_scope_name(DeonticScope s) {
  switch (s) {
    case DeonticScope::PublicInfrastructure: return "PublicInfrastructure";
    case DeonticScope::VoluntaryPool: return "VoluntaryPool";
    case DeonticScope::UnconditionalFloor: return "UnconditionalFloor";
    case DeonticScope::IntimateIdentity: return "IntimateIdentity";
  }
  return "PublicInfrastructure";
}

// 0-cell: an actual occasion / event locus.
struct Occasion {
  std::string id;
  std::string label;
  std::string kind;
  double time = 0.0;
  std::string locus;
  bool is_boundary = false;
};

// 1-cell: a directed worldline / carrier channel with transport phase and provenance origin.
struct WorldlineEdge {
  std::string id;
  std::string label;
  std::string carrier_id;
  std::string carrier_kind;
  std::size_t tail = 0;
  std::size_t head = 0;
  std::string origin_id;
  bool is_boundary = false;
  double weight = 1.0;
  double transport_phase = 0.0;
};

// 2-cell: a relational face attached along a closed edge walk in the 1-skeleton.
struct RelationalFace {
  std::string id;
  std::string label;
  FaceKind kind = FaceKind::Coupling;
  std::size_t base = 0;
  morphe::topology::Path boundary;
  std::string mechanism;
  EpistemicGrade grade = EpistemicGrade::C;
  Standing standing = Standing::Unknown;
  Polarity polarity = Polarity::Support;
  BoundarySubkind boundary_subkind = BoundarySubkind::None;
  DeonticScope scope = DeonticScope::PublicInfrastructure;
  double vintage_lag = 0.0;
  bool origin_independent = false;
  double coupling_weight = 1.0;
};

// Operational readout of the open boundary ∂E (Bulk–Boundary Duality).
struct ManifestBoundary {
  std::vector<std::size_t> boundary_occasions;
  std::vector<std::size_t> boundary_edges;
  EpistemicGrade aggregate_grade = EpistemicGrade::C;
  Standing aggregate_standing = Standing::Unknown;
  double max_vintage_lag = 0.0;
  double stabilized_fraction = 0.0;
  bool has_silent_gap = false;
  bool deontic_clean = true;
  std::string digest_hex;
};

// Complete topological, relational, and provenance diagnostic bundle.
struct StructuralDiagnostics {
  bool valid = false;
  std::string error;
  std::size_t vertices = 0;
  std::size_t edges = 0;
  std::size_t faces = 0;
  long long euler_chi = 0;
  std::vector<std::size_t> betti;
  std::size_t coupling_faces = 0;
  std::size_t stabilization_faces = 0;
  std::size_t exclusion_faces = 0;
  std::vector<std::size_t> unstabilized_coupling_faces;
  std::vector<std::pair<std::size_t, std::size_t>> shared_origin_face_pairs;
  std::string digest_hex;
};

namespace detail {

inline std::string canonical_double(double v) {
  if (v == 0.0) v = 0.0;  // normalize -0.0 -> +0.0
  std::ostringstream os;
  os.imbue(std::locale::classic());
  os << std::setprecision(17) << v;
  return os.str();
}

inline void append_field(std::string& buf, std::string_view value) {
  buf += std::to_string(value.size());
  buf += ':';
  buf.append(value.data(), value.size());
  buf += ';';
}

inline bool is_defeated_rival(const RelationalFace& f) {
  return f.kind == FaceKind::BoundaryExclusion &&
         f.boundary_subkind == BoundarySubkind::DefeatedRival;
}

inline bool is_deontic_violation(const RelationalFace& f) {
  if (f.scope == DeonticScope::IntimateIdentity) return true;
  if (f.kind == FaceKind::BoundaryExclusion &&
      f.boundary_subkind == BoundarySubkind::DeonticFence) {
    return true;
  }
  if (f.scope == DeonticScope::UnconditionalFloor &&
      !is_defeated_rival(f) &&
      f.polarity == Polarity::Conflict) {
    return true;
  }
  return false;
}

}  // namespace detail

// The GR Manifestational IR complex: a typed 2-dimensional CW complex with
// local evolutionary moves, exact homology diagnostics, and boundary readout.
class ManifestComplex {
 public:
  std::string name;
  std::string domain_tag;
  std::vector<Occasion> occasions;
  std::vector<WorldlineEdge> edges;
  std::vector<RelationalFace> faces;

  std::size_t add_occasion(Occasion o) {
    if (!std::isfinite(o.time)) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::add_occasion: non-finite occasion time");
    }
    occasions.push_back(std::move(o));
    return occasions.size() - 1;
  }

  std::size_t add_edge(WorldlineEdge e) {
    if (e.tail >= occasions.size() || e.head >= occasions.size()) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::add_edge: endpoint occasion out of range");
    }
    if (!std::isfinite(e.weight) || !std::isfinite(e.transport_phase)) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::add_edge: non-finite edge scalar");
    }
    edges.push_back(std::move(e));
    return edges.size() - 1;
  }

  std::size_t attach_face(RelationalFace f) {
    if (f.base >= occasions.size()) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::attach_face: base occasion out of range");
    }
    if (!std::isfinite(f.vintage_lag) || f.vintage_lag < 0.0 ||
        !std::isfinite(f.coupling_weight) || f.coupling_weight < 0.0) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::attach_face: invalid lag or coupling weight");
    }
    std::size_t v = f.base;
    for (const auto& step : f.boundary) {
      if (step.edge >= edges.size() || (step.sign != 1 && step.sign != -1)) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::attach_face: boundary step out of range or invalid sign");
      }
      const std::size_t start = step.sign > 0 ? edges[step.edge].tail : edges[step.edge].head;
      if (start != v) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::attach_face: boundary word is not a contiguous path");
      }
      v = step.sign > 0 ? edges[step.edge].head : edges[step.edge].tail;
    }
    if (v != f.base) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::attach_face: boundary word is not closed");
    }
    faces.push_back(std::move(f));
    return faces.size() - 1;
  }

  // Evolutionary local foam move: retriangulate an existing 2-cell along an interior
  // chord connecting split_vertex_a and split_vertex_b on its boundary into two closed
  // oriented faces whose boundaries sum to the original face's cellular boundary
  // (preserving Euler characteristic χ = V − E + F).
  std::pair<std::size_t, std::size_t> split_face(
      std::size_t face_idx,
      std::size_t split_vertex_a,
      std::size_t split_vertex_b,
      WorldlineEdge chord,
      RelationalFace left_meta,
      RelationalFace right_meta) {
    if (face_idx >= faces.size()) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: face_idx out of range");
    }
    if (split_vertex_a >= occasions.size() || split_vertex_b >= occasions.size() ||
        split_vertex_a == split_vertex_b) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: split vertices must be distinct valid occasions");
    }
    const RelationalFace orig = faces[face_idx];
    const std::size_t m = orig.boundary.size();
    if (m < 2) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: face boundary has fewer than 2 edges");
    }

    // Trace vertex sequence along the original closed boundary word.
    std::vector<std::size_t> verts;
    verts.reserve(m + 1);
    std::size_t cur = orig.base;
    verts.push_back(cur);
    for (const auto& step : orig.boundary) {
      if (step.edge >= edges.size() || (step.sign != 1 && step.sign != -1)) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: invalid step in face boundary");
      }
      const std::size_t start = step.sign > 0 ? edges[step.edge].tail : edges[step.edge].head;
      if (start != cur) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: face boundary is disconnected");
      }
      cur = step.sign > 0 ? edges[step.edge].head : edges[step.edge].tail;
      verts.push_back(cur);
    }
    if (cur != orig.base) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: face boundary is not closed");
    }

    std::size_t pos_a = m, pos_b = m;
    for (std::size_t i = 0; i < m; i++) {
      if (pos_a == m && verts[i] == split_vertex_a) pos_a = i;
      if (pos_b == m && verts[i] == split_vertex_b) pos_b = i;
    }
    if (pos_a == m || pos_b == m) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: split vertices must lie on the face boundary");
    }

    // Validate chord and replacement face metadata BEFORE mutating the complex (strong exception safety).
    if (!std::isfinite(chord.weight) || !std::isfinite(chord.transport_phase)) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: non-finite chord scalar");
    }
    if (!std::isfinite(left_meta.vintage_lag) || left_meta.vintage_lag < 0.0 ||
        !std::isfinite(left_meta.coupling_weight) || left_meta.coupling_weight < 0.0 ||
        !std::isfinite(right_meta.vintage_lag) || right_meta.vintage_lag < 0.0 ||
        !std::isfinite(right_meta.coupling_weight) || right_meta.coupling_weight < 0.0) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: invalid lag or coupling weight");
    }

    // Configure chord orientation.
    int a_to_b_sign = 1;
    if (chord.tail == split_vertex_a && chord.head == split_vertex_b) {
      a_to_b_sign = 1;
    } else if (chord.tail == split_vertex_b && chord.head == split_vertex_a) {
      a_to_b_sign = -1;
    } else if (chord.tail == 0 && chord.head == 0) {
      chord.tail = split_vertex_a;
      chord.head = split_vertex_b;
      a_to_b_sign = 1;
    } else {
      throw std::invalid_argument("phainein::ir::ManifestComplex::split_face: chord endpoints do not match split vertices");
    }
    if (chord.id.empty()) {
      chord.id = (orig.id.empty() ? "face_" + std::to_string(face_idx) : orig.id) + "_chord";
    }

    const std::size_t chord_idx = edges.size();

    // Extract cyclic arcs P_{a->b} and P_{b->a}.
    morphe::topology::Path arc_ab;
    for (std::size_t idx = pos_a; idx != pos_b; idx = (idx + 1) % m) {
      arc_ab.push_back(orig.boundary[idx]);
    }
    arc_ab.push_back({chord_idx, -a_to_b_sign});

    morphe::topology::Path arc_ba;
    for (std::size_t idx = pos_b; idx != pos_a; idx = (idx + 1) % m) {
      arc_ba.push_back(orig.boundary[idx]);
    }
    arc_ba.push_back({chord_idx, a_to_b_sign});

    left_meta.base = split_vertex_a;
    left_meta.boundary = std::move(arc_ab);
    if (left_meta.id.empty()) {
      left_meta.id = (orig.id.empty() ? "face_" + std::to_string(face_idx) : orig.id) + "_L";
    }

    right_meta.base = split_vertex_b;
    right_meta.boundary = std::move(arc_ba);
    if (right_meta.id.empty()) {
      right_meta.id = (orig.id.empty() ? "face_" + std::to_string(face_idx) : orig.id) + "_R";
    }

    faces.reserve(faces.size() + 1);
    (void)add_edge(std::move(chord));
    faces[face_idx] = std::move(left_meta);
    const std::size_t right_idx = faces.size();
    faces.push_back(std::move(right_meta));
    return {face_idx, right_idx};
  }

  // Evolutionary local annotation flip: updates epistemic grade, spin polarity, and standing.
  void flip_face_annotation(
      std::size_t face_idx,
      EpistemicGrade new_grade,
      Polarity new_polarity,
      Standing new_standing) {
    if (face_idx >= faces.size()) {
      throw std::invalid_argument("phainein::ir::ManifestComplex::flip_face_annotation: face_idx out of range");
    }
    faces[face_idx].grade = new_grade;
    faces[face_idx].polarity = new_polarity;
    faces[face_idx].standing = new_standing;
  }

  // Topologically glue two complexes along identified occasion pairs (id_in_a, id_in_b).
  static ManifestComplex glue(
      const ManifestComplex& a,
      const ManifestComplex& b,
      const std::vector<std::pair<std::string, std::string>>& shared_occasion_ids,
      const std::string& glued_name = "") {
    ManifestComplex out = a;
    out.name = glued_name.empty() ? (a.name + "+" + b.name) : glued_name;
    if (out.domain_tag.empty()) out.domain_tag = b.domain_tag;

    std::map<std::string, std::size_t> a_index;
    for (std::size_t i = 0; i < a.occasions.size(); i++) {
      if (!a.occasions[i].id.empty()) a_index[a.occasions[i].id] = i;
    }
    std::map<std::string, std::size_t> b_index;
    for (std::size_t i = 0; i < b.occasions.size(); i++) {
      if (!b.occasions[i].id.empty()) b_index[b.occasions[i].id] = i;
    }

    constexpr std::size_t unmapped = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> b_to_out(b.occasions.size(), unmapped);
    for (const auto& [id_a, id_b] : shared_occasion_ids) {
      const auto it_a = a_index.find(id_a);
      const auto it_b = b_index.find(id_b);
      if (it_a == a_index.end() || it_b == b_index.end()) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::glue: shared occasion id not found");
      }
      if (b_to_out[it_b->second] != unmapped && b_to_out[it_b->second] != it_a->second) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::glue: inconsistent occasion identification");
      }
      b_to_out[it_b->second] = it_a->second;
      out.occasions[it_a->second].is_boundary =
          out.occasions[it_a->second].is_boundary || b.occasions[it_b->second].is_boundary;
    }

    for (std::size_t j = 0; j < b.occasions.size(); j++) {
      if (b_to_out[j] == unmapped) {
        b_to_out[j] = out.occasions.size();
        out.occasions.push_back(b.occasions[j]);
      }
    }

    const std::size_t edge_offset = out.edges.size();
    for (WorldlineEdge e : b.edges) {
      if (e.tail >= b.occasions.size() || e.head >= b.occasions.size()) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::glue: edge endpoint out of range in b");
      }
      e.tail = b_to_out[e.tail];
      e.head = b_to_out[e.head];
      out.edges.push_back(std::move(e));
    }

    for (RelationalFace f : b.faces) {
      if (f.base >= b.occasions.size()) {
        throw std::invalid_argument("phainein::ir::ManifestComplex::glue: face base out of range in b");
      }
      f.base = b_to_out[f.base];
      for (auto& step : f.boundary) {
        if (step.edge >= b.edges.size()) {
          throw std::invalid_argument("phainein::ir::ManifestComplex::glue: face boundary edge out of range in b");
        }
        step.edge += edge_offset;
      }
      out.faces.push_back(std::move(f));
    }
    return out;
  }

  // Lossless projection to morphe's combinatorial CWComplex.
  morphe::topology::CWComplex to_cw() const {
    morphe::topology::CWComplex cw;
    cw.name = name;
    cw.vertices = occasions.size();
    cw.edges.reserve(edges.size());
    cw.edge_names.reserve(edges.size());
    for (const auto& e : edges) {
      cw.edges.push_back({e.tail, e.head});
      cw.edge_names.push_back(!e.id.empty() ? e.id : e.label);
    }
    cw.faces.reserve(faces.size());
    for (const auto& f : faces) {
      cw.faces.push_back({f.base, f.boundary});
    }
    return cw;
  }

  bool validate(std::string* reason = nullptr) const {
    for (std::size_t i = 0; i < occasions.size(); i++) {
      if (!std::isfinite(occasions[i].time)) {
        if (reason) *reason = "occasion " + std::to_string(i) + " has non-finite time";
        return false;
      }
    }
    for (std::size_t e = 0; e < edges.size(); e++) {
      if (edges[e].tail >= occasions.size() || edges[e].head >= occasions.size()) {
        if (reason) *reason = "edge " + std::to_string(e) + " references occasion out of range";
        return false;
      }
      if (!std::isfinite(edges[e].weight) || !std::isfinite(edges[e].transport_phase)) {
        if (reason) *reason = "edge " + std::to_string(e) + " has non-finite weight or transport_phase";
        return false;
      }
    }
    for (std::size_t f = 0; f < faces.size(); f++) {
      if (faces[f].base >= occasions.size()) {
        if (reason) *reason = "face " + std::to_string(f) + " base occasion out of range";
        return false;
      }
      if (!std::isfinite(faces[f].vintage_lag) || faces[f].vintage_lag < 0.0 ||
          !std::isfinite(faces[f].coupling_weight) || faces[f].coupling_weight < 0.0) {
        if (reason) *reason = "face " + std::to_string(f) + " has invalid vintage_lag or coupling_weight";
        return false;
      }
      for (const auto& step : faces[f].boundary) {
        if (step.edge >= edges.size() || (step.sign != 1 && step.sign != -1)) {
          if (reason) *reason = "face " + std::to_string(f) + " has invalid boundary step";
          return false;
        }
      }
    }
    try {
      to_cw().validate();
    } catch (const std::exception& ex) {
      if (reason) *reason = ex.what();
      return false;
    }
    return true;
  }

  // Deterministic 64-hex SHA-256 content digest over the entire complex.
  std::string digest_hex() const {
    std::string buf;
    buf.reserve(256 + occasions.size() * 64 + edges.size() * 80 + faces.size() * 128);
    detail::append_field(buf, "phainein.ir.ManifestComplex.v1");
    detail::append_field(buf, name);
    detail::append_field(buf, domain_tag);

    detail::append_field(buf, std::to_string(occasions.size()));
    for (const auto& o : occasions) {
      detail::append_field(buf, o.id);
      detail::append_field(buf, o.label);
      detail::append_field(buf, o.kind);
      detail::append_field(buf, detail::canonical_double(o.time));
      detail::append_field(buf, o.locus);
      detail::append_field(buf, o.is_boundary ? "1" : "0");
    }

    detail::append_field(buf, std::to_string(edges.size()));
    for (const auto& e : edges) {
      detail::append_field(buf, e.id);
      detail::append_field(buf, e.label);
      detail::append_field(buf, e.carrier_id);
      detail::append_field(buf, e.carrier_kind);
      detail::append_field(buf, std::to_string(e.tail));
      detail::append_field(buf, std::to_string(e.head));
      detail::append_field(buf, e.origin_id);
      detail::append_field(buf, e.is_boundary ? "1" : "0");
      detail::append_field(buf, detail::canonical_double(e.weight));
      detail::append_field(buf, detail::canonical_double(e.transport_phase));
    }

    detail::append_field(buf, std::to_string(faces.size()));
    for (const auto& f : faces) {
      detail::append_field(buf, f.id);
      detail::append_field(buf, f.label);
      detail::append_field(buf, face_kind_name(f.kind));
      detail::append_field(buf, std::to_string(f.base));
      detail::append_field(buf, std::to_string(f.boundary.size()));
      for (const auto& s : f.boundary) {
        detail::append_field(buf, std::to_string(s.edge));
        detail::append_field(buf, std::to_string(s.sign));
      }
      detail::append_field(buf, f.mechanism);
      detail::append_field(buf, grade_name(f.grade));
      detail::append_field(buf, standing_name(f.standing));
      detail::append_field(buf, polarity_name(f.polarity));
      detail::append_field(buf, boundary_subkind_name(f.boundary_subkind));
      detail::append_field(buf, deontic_scope_name(f.scope));
      detail::append_field(buf, detail::canonical_double(f.vintage_lag));
      detail::append_field(buf, f.origin_independent ? "1" : "0");
      detail::append_field(buf, detail::canonical_double(f.coupling_weight));
    }

    return archeion::fixity::sha256_hex(buf);
  }

  StructuralDiagnostics diagnose() const {
    StructuralDiagnostics d;
    d.vertices = occasions.size();
    d.edges = edges.size();
    d.faces = faces.size();
    d.digest_hex = digest_hex();

    for (const auto& f : faces) {
      switch (f.kind) {
        case FaceKind::Coupling: d.coupling_faces++; break;
        case FaceKind::Stabilization: d.stabilization_faces++; break;
        case FaceKind::BoundaryExclusion: d.exclusion_faces++; break;
      }
    }

    d.valid = validate(&d.error);
    if (!d.valid) return d;

    const auto cw = to_cw();
    d.euler_chi = cw.euler_characteristic();
    if (cw.vertices > 0) {
      d.betti = morphe::topology::betti(cw);
    } else {
      d.betti = {0};
    }

    // Collect carrier edges (1-cells) and provenance origins touched by each face.
    std::vector<std::set<std::size_t>> face_edges(faces.size());
    std::vector<std::set<std::string>> face_origins(faces.size());
    std::set<std::size_t> stabilized_edges;

    for (std::size_t fi = 0; fi < faces.size(); fi++) {
      const auto& f = faces[fi];
      for (const auto& s : f.boundary) {
        face_edges[fi].insert(s.edge);
        if (!edges[s.edge].origin_id.empty()) {
          face_origins[fi].insert(edges[s.edge].origin_id);
        }
      }
      if (f.kind == FaceKind::Stabilization) {
        stabilized_edges.insert(face_edges[fi].begin(), face_edges[fi].end());
      }
    }

    // Unstabilized coupling faces: require shared 1-cell (carrier edge) incidence with a
    // Stabilization face (preventing hub-vertex contagion through a shared claim vertex).
    for (std::size_t fi = 0; fi < faces.size(); fi++) {
      if (faces[fi].kind != FaceKind::Coupling) continue;
      bool touches = false;
      for (std::size_t e : face_edges[fi]) {
        if (stabilized_edges.count(e)) {
          touches = true;
          break;
        }
      }
      if (!touches) d.unstabilized_coupling_faces.push_back(fi);
    }

    // Shared-origin face pairs: distinct non-Stabilization faces sharing at least one non-empty
    // edge origin_id (Stabilization faces bridge independent channels for corroboration and must
    // never transitively merge distinct origins into one provenance cluster).
    for (std::size_t i = 0; i < faces.size(); i++) {
      if (faces[i].kind == FaceKind::Stabilization || face_origins[i].empty()) continue;
      for (std::size_t j = i + 1; j < faces.size(); j++) {
        if (faces[j].kind == FaceKind::Stabilization || face_origins[j].empty()) continue;
        bool shared = false;
        for (const auto& oid : face_origins[i]) {
          if (face_origins[j].count(oid)) {
            shared = true;
            break;
          }
        }
        if (shared) d.shared_origin_face_pairs.emplace_back(i, j);
      }
    }

    return d;
  }

  // Extract the stable operational readout of the open boundary ∂E.
  ManifestBoundary boundary_manifest() const {
    ManifestBoundary mb;
    for (std::size_t v = 0; v < occasions.size(); v++) {
      if (occasions[v].is_boundary) mb.boundary_occasions.push_back(v);
    }
    for (std::size_t e = 0; e < edges.size(); e++) {
      if (edges[e].is_boundary) mb.boundary_edges.push_back(e);
    }

    const auto diag = diagnose();

    if (!diag.valid) {
      mb.aggregate_grade = EpistemicGrade::C;
      mb.aggregate_standing = Standing::Unknown;
      mb.max_vintage_lag = 0.0;
      mb.stabilized_fraction = 0.0;
      mb.has_silent_gap = false;
      mb.deontic_clean = false;
    } else if (faces.empty()) {
      mb.aggregate_grade = EpistemicGrade::C;
      mb.aggregate_standing = Standing::Unknown;
      mb.max_vintage_lag = 0.0;
      mb.stabilized_fraction = 0.0;
      mb.has_silent_gap = false;
      mb.deontic_clean = true;
    } else {
      EpistemicGrade g = EpistemicGrade::A;
      bool has_active_face = false;
      double max_lag = 0.0;
      bool silent_gap = false;
      bool deontic_clean = true;
      bool has_support = false;
      bool has_conflict = false;
      bool any_untenable = false;
      bool any_arguable = false;

      for (const auto& f : faces) {
        if (detail::is_deontic_violation(f)) {
          deontic_clean = false;
        }
        if (detail::is_defeated_rival(f)) {
          continue;
        }
        has_active_face = true;
        g = grade_meet(g, f.grade);
        if (f.vintage_lag > max_lag) max_lag = f.vintage_lag;
        if (f.kind == FaceKind::BoundaryExclusion && f.boundary_subkind == BoundarySubkind::SilentGap) {
          silent_gap = true;
        }
        if (f.polarity == Polarity::Support) has_support = true;
        if (f.polarity == Polarity::Conflict) has_conflict = true;
        if (f.standing == Standing::Untenable) any_untenable = true;
        if (f.standing == Standing::Arguable) any_arguable = true;
      }

      mb.aggregate_grade = has_active_face ? g : EpistemicGrade::C;
      mb.max_vintage_lag = max_lag;
      mb.has_silent_gap = silent_gap;
      mb.deontic_clean = deontic_clean;

      if (diag.coupling_faces > 0) {
        const std::size_t stabilized = diag.coupling_faces - diag.unstabilized_coupling_faces.size();
        mb.stabilized_fraction = static_cast<double>(stabilized) / static_cast<double>(diag.coupling_faces);
      } else {
        mb.stabilized_fraction = diag.stabilization_faces > 0 ? 1.0 : 0.0;
      }

      if (!deontic_clean || any_untenable) {
        mb.aggregate_standing = Standing::Untenable;
      } else if ((has_support && has_conflict) || any_arguable || silent_gap) {
        mb.aggregate_standing = Standing::Arguable;
      } else if (has_conflict && !has_support) {
        mb.aggregate_standing = Standing::Untenable;
      } else if (has_support && diag.stabilization_faces > 0 && diag.unstabilized_coupling_faces.empty()) {
        mb.aggregate_standing = Standing::Clear;
      } else if (has_support) {
        mb.aggregate_standing = Standing::Arguable;
      } else {
        mb.aggregate_standing = Standing::Unknown;
      }
    }

    // Deterministic SHA-256 digest of the boundary interface ∂E.
    std::string bbuf;
    detail::append_field(bbuf, "phainein.ir.ManifestBoundary.v1");
    detail::append_field(bbuf, std::to_string(mb.boundary_occasions.size()));
    for (std::size_t v : mb.boundary_occasions) {
      detail::append_field(bbuf, std::to_string(v));
      detail::append_field(bbuf, occasions[v].id);
      detail::append_field(bbuf, occasions[v].kind);
      detail::append_field(bbuf, detail::canonical_double(occasions[v].time));
      detail::append_field(bbuf, occasions[v].locus);
    }
    detail::append_field(bbuf, std::to_string(mb.boundary_edges.size()));
    for (std::size_t e : mb.boundary_edges) {
      detail::append_field(bbuf, std::to_string(e));
      detail::append_field(bbuf, edges[e].id);
      detail::append_field(bbuf, edges[e].carrier_id);
      detail::append_field(bbuf, detail::canonical_double(edges[e].weight));
      detail::append_field(bbuf, detail::canonical_double(edges[e].transport_phase));
    }
    detail::append_field(bbuf, grade_name(mb.aggregate_grade));
    detail::append_field(bbuf, standing_name(mb.aggregate_standing));
    detail::append_field(bbuf, detail::canonical_double(mb.max_vintage_lag));
    detail::append_field(bbuf, detail::canonical_double(mb.stabilized_fraction));
    detail::append_field(bbuf, mb.has_silent_gap ? "1" : "0");
    detail::append_field(bbuf, mb.deontic_clean ? "1" : "0");
    mb.digest_hex = archeion::fixity::sha256_hex(bbuf);

    return mb;
  }
};

}  // namespace phainein::ir
