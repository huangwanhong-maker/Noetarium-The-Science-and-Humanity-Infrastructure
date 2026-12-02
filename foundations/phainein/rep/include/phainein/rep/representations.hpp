// Representation Theory (表现论) Layer for phainein:
// Pluggable functors mapping a phainein::ir::ManifestComplex into explicit algebraic,
// geometric, epistemic, spectral, or coordinate targets, each paired with a mandatory
// LossManifest naming exactly what structure is preserved and what is lost.
//
// Built-in representations:
//   1. GaugeFieldRep       — live physis::gauge lattice gauge fields (Z2, ZN, U1) with built-in
//                            gauge-invariance verification under non-trivial vertex gauge transforms.
//   2. EpistemicLatticeRep — non-scalar meet-semilattice grade propagation, shared-origin clustering,
//                            Care-Ethics Deontic Scope Firewall, and cautious union standing.
//   3. SpectralHodgeRep    — exact cellular boundaries ∂1, ∂2 (verifying ‖∂1 ∂2‖_F = 0), Hodge
//                            Laplacians L0, L1, L2, harmonic dimensions (Betti numbers), and exact
//                            orthogonal Gradient + Curl + Harmonic decomposition of edge 1-cochains.
//   4. ChartProjectionRep  — Euclidean, Simplex ILR (Egozcue orthonormal basis), and 4-valued
//                            StandingVector projections into ordered coordinate charts.
//   5. RepresentationRegistry — extensible multi-representation evaluation hub.
//
// Pure header-only C++20; zero file, network, or stdout I/O.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <phainein/ir/complex.hpp>
#include <physis/gauge/field.hpp>
#include <physis/gauge/group.hpp>
#include <physis/gauge/observables.hpp>

namespace phainein::rep {

// Explicit accounting of what a representation preserves and what it coarsens or discards.
struct LossManifest {
  std::string representation_name;
  std::string algebraic_target;
  std::vector<std::string> preserved;
  std::vector<std::string> lost;
  bool reversible = false;
};

// Concept every representation functor in phainein::rep satisfies.
template <class R>
concept Representation = requires(const R& r, const ir::ManifestComplex& c) {
  { r.name() } -> std::convertible_to<std::string>;
  { r.algebraic_target() } -> std::convertible_to<std::string>;
  { r.loss_manifest() } -> std::same_as<LossManifest>;
  r.evaluate(c);
};

// ============================================================================
// Rep 1: GaugeFieldRep (live physis::gauge Z2 / ZN / U1 lattice gauge theory)
// ============================================================================

enum class GaugeGroupKind {
  Z2,
  ZN,
  U1,
};

struct FaceHolonomy {
  std::size_t face_index = 0;
  std::string face_id;
  double holonomy_trace = 1.0;
  double holonomy_angle = 0.0;
  double coupling = 1.0;
  bool frustrated = false;
};

struct GaugeFieldEvaluation {
  std::string group_name;
  double beta = 1.0;
  double wilson_action = 0.0;
  double mean_plaquette = 1.0;
  double frustration_ratio = 0.0;
  double gauge_invariance_error = 0.0;
  std::vector<FaceHolonomy> faces;
  std::vector<std::size_t> frustrated_face_indices;
  LossManifest loss_manifest;
};

class GaugeFieldRep {
 public:
  GaugeGroupKind group_kind = GaugeGroupKind::Z2;
  std::size_t order = 2;
  double beta = 1.0;
  std::uint64_t gauge_check_seed = 0x504841494E45494EULL;

  GaugeFieldRep() = default;
  explicit GaugeFieldRep(GaugeGroupKind kind, std::size_t n = 2, double beta_val = 1.0)
      : group_kind(kind), order(n), beta(beta_val) {
    validate_order(order);
  }

  static void validate_order(std::size_t n) {
    if (n < 2 || n > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) {
      throw std::invalid_argument(
          "phainein::rep::GaugeFieldRep: order must lie in [2, UINT32_MAX]");
    }
  }

  std::size_t effective_order() const {
    if (group_kind == GaugeGroupKind::Z2) return 2;
    validate_order(order);
    return order;
  }

  std::string name() const {
    switch (group_kind) {
      case GaugeGroupKind::Z2: return "gauge_z2";
      case GaugeGroupKind::ZN: return "gauge_z" + std::to_string(effective_order());
      case GaugeGroupKind::U1: return "gauge_u1";
    }
    return "gauge_z2";
  }

  std::string algebraic_target() const {
    switch (group_kind) {
      case GaugeGroupKind::Z2: return "Z2 lattice gauge field (physis::gauge::GaugeField<ZN(2)>)";
      case GaugeGroupKind::ZN:
        return "Z" + std::to_string(effective_order()) +
               " lattice gauge field (physis::gauge::GaugeField<ZN>)";
      case GaugeGroupKind::U1: return "U(1) lattice gauge field (physis::gauge::GaugeField<U1Group>)";
    }
    return "Z2 lattice gauge field";
  }

  LossManifest loss_manifest() const {
    LossManifest m;
    m.representation_name = name();
    m.algebraic_target = algebraic_target();
    m.preserved = {
        "CW 2-skeleton incidence and attaching words",
        "face holonomy traces Re tr(U_f)/N and frustration signatures",
        "weighted Wilson action S[U] = beta * sum_f w_f (1 - Re tr U_f / N)",
        "exact local vertex gauge invariance",
    };
    m.lost = {
        "EpistemicGrade meet-semilattice labels (A/B/C)",
        "vintage_lag (tau_G) temporal staleness",
        "4-valued Standing labels (Clear/Arguable/Untenable/Unknown)",
        "origin_id provenance and double-counting structure",
        "Care-Ethics DeonticScope firewall boundaries",
    };
    if (group_kind == GaugeGroupKind::Z2) {
      m.lost.push_back("continuous U(1) phase angles coarsened to Z2 {+1, -1}");
    } else if (group_kind == GaugeGroupKind::ZN) {
      m.lost.push_back("continuous U(1) phase angles quantized to Z_" + std::to_string(effective_order()));
    }
    m.reversible = false;
    return m;
  }

  GaugeFieldEvaluation evaluate(const ir::ManifestComplex& complex) const {
    std::string reason;
    if (!complex.validate(&reason)) {
      throw std::invalid_argument("phainein::rep::GaugeFieldRep::evaluate: invalid ManifestComplex: " + reason);
    }
    if (!std::isfinite(beta)) {
      throw std::invalid_argument("phainein::rep::GaugeFieldRep::evaluate: non-finite beta");
    }
    validate_order(order);

    const auto cw = complex.to_cw();
    std::vector<double> couplings(complex.faces.size(), 1.0);
    for (std::size_t f = 0; f < complex.faces.size(); f++) {
      couplings[f] = complex.faces[f].coupling_weight;
    }

    if (group_kind == GaugeGroupKind::U1) {
      physis::gauge::GaugeField<physis::gauge::U1Group> field(physis::gauge::U1Group{}, cw);
      for (std::size_t e = 0; e < complex.edges.size(); e++) {
        field.set(e, physis::symmetry::U1::from_angle(complex.edges[e].transport_phase));
      }
      field.set_couplings(couplings);
      return evaluate_field(field, complex, /*is_u1=*/true);
    }

    const std::uint32_t n = static_cast<std::uint32_t>(effective_order());
    physis::gauge::GaugeField<physis::gauge::ZN> field(physis::gauge::ZN{n}, cw);
    for (std::size_t e = 0; e < complex.edges.size(); e++) {
      const double phase = complex.edges[e].transport_phase;
      std::uint32_t elem = 0;
      if (group_kind == GaugeGroupKind::Z2 || n == 2u) {
        // Exact nearest-element projection onto Z2 {+1, -1}: parity-symmetric (theta <-> -theta),
        // 2*pi-periodic, and identical between GaugeGroupKind::Z2 and GaugeGroupKind::ZN(2).
        elem = (std::cos(phase) < 0.0) ? 1u : 0u;
      } else {
        const double a = physis::gauge::angle_0_2pi(phase);
        const long long k = static_cast<long long>(std::llround(a * static_cast<double>(n) / physis::gauge::two_pi));
        const long long n_ll = static_cast<long long>(n);
        elem = static_cast<std::uint32_t>(((k % n_ll) + n_ll) % n_ll);
      }
      field.set(e, elem);
    }
    field.set_couplings(couplings);
    return evaluate_field(field, complex, /*is_u1=*/false);
  }

 private:
  template <physis::gauge::GaugeGroup G>
  GaugeFieldEvaluation evaluate_field(
      const physis::gauge::GaugeField<G>& field,
      const ir::ManifestComplex& complex,
      bool is_u1) const {
    GaugeFieldEvaluation out;
    out.group_name = field.group().name();
    out.beta = beta;
    out.wilson_action = field.action(beta);
    out.mean_plaquette = physis::gauge::mean_plaquette(field);
    out.loss_manifest = loss_manifest();

    const auto plaq = physis::gauge::plaquettes(field);
    const auto angles = physis::gauge::plaquette_angles(field);
    out.faces.reserve(complex.faces.size());
    for (std::size_t f = 0; f < complex.faces.size(); f++) {
      FaceHolonomy fh;
      fh.face_index = f;
      fh.face_id = complex.faces[f].id;
      fh.holonomy_trace = plaq[f];
      fh.holonomy_angle = angles[f];
      fh.coupling = field.coupling(f);
      fh.frustrated = (fh.holonomy_trace < 1.0 - 1e-6);
      if (fh.frustrated) out.frustrated_face_indices.push_back(f);
      out.faces.push_back(std::move(fh));
    }
    out.frustration_ratio = out.faces.empty()
                                ? 0.0
                                : static_cast<double>(out.frustrated_face_indices.size()) /
                                      static_cast<double>(out.faces.size());

    // Built-in gauge-invariance self-verification under a deterministic non-trivial, non-constant
    // vertex transform (for V >= 2, guarantees g[0] != g[1] so abelian links genuinely transform).
    if (field.complex().vertices > 0) {
      auto transformed = field;
      calx::random::Stream rng(gauge_check_seed, is_u1 ? 2u : 1u, static_cast<std::uint32_t>(effective_order()), 0u);
      std::vector<typename G::Element> g(field.complex().vertices);
      bool any_nontrivial = false;
      for (std::size_t v = 0; v < g.size(); v++) {
        g[v] = field.group().random(rng);
        if (field.group().re_trace(g[v]) < 1.0 - 1e-6) any_nontrivial = true;
      }
      if (!any_nontrivial) {
        if constexpr (std::same_as<G, physis::gauge::U1Group>) {
          g[0] = physis::symmetry::U1::from_angle(1.23456789);
        } else {
          g[0] = 1u;
        }
      }
      if (g.size() >= 2) {
        if constexpr (std::same_as<G, physis::gauge::U1Group>) {
          const auto rel = field.group().mul(g[0], field.group().inv(g[1]));
          if (field.group().re_trace(rel) > 1.0 - 1e-6) {
            g[1] = field.group().mul(g[0], physis::symmetry::U1::from_angle(1.23456789));
          }
        } else {
          if (g[0] == g[1]) {
            g[1] = field.group().mul(g[0], static_cast<std::uint32_t>(1u));
          }
        }
      }
      transformed.transform(g);
      double err = std::fabs(transformed.action(beta) - out.wilson_action);
      for (std::size_t f = 0; f < out.faces.size(); f++) {
        err = std::max(err, std::fabs(transformed.plaquette(f) - out.faces[f].holonomy_trace));
      }
      out.gauge_invariance_error = err;
    }

    return out;
  }
};

// ============================================================================
// Rep 2: EpistemicLatticeRep (non-scalar meet-semilattice & deontic firewall)
// ============================================================================

struct DeonticViolation {
  std::size_t face_index = 0;
  std::string face_id;
  ir::DeonticScope scope = ir::DeonticScope::PublicInfrastructure;
  std::string reason;
};

struct EpistemicLatticeEvaluation {
  std::vector<ir::EpistemicGrade> declared_grades;
  std::vector<ir::EpistemicGrade> effective_grades;
  ir::EpistemicGrade aggregate_grade = ir::EpistemicGrade::C;
  ir::Standing standing = ir::Standing::Unknown;
  double max_vintage_lag = 0.0;
  std::vector<std::vector<std::size_t>> shared_origin_clusters;
  std::size_t independent_origin_count = 0;
  std::vector<std::size_t> unstabilized_faces;
  std::vector<std::size_t> silent_gap_faces;
  std::vector<DeonticViolation> deontic_violations;
  bool deontic_clean = true;
  LossManifest loss_manifest;
};

class EpistemicLatticeRep {
 public:
  std::string name() const { return "epistemic_lattice"; }
  std::string algebraic_target() const {
    return "Epistemic meet-semilattice (C < B < A) + Cautious Union Standing + Care-Ethics Deontic Firewall";
  }

  LossManifest loss_manifest() const {
    LossManifest m;
    m.representation_name = name();
    m.algebraic_target = algebraic_target();
    m.preserved = {
        "monotone EpistemicGrade meet-semilattice propagation across shared carriers",
        "worst-case vintage_lag (tau_G)",
        "shared_origin_id provenance equivalence clusters",
        "Care-Ethics DeonticScope constitutional firewall vetoes",
        "4-valued Cautious Union Standing without scalar collapse",
        "unstabilized coupling faces and SilentGap exclusion flags",
    };
    m.lost = {
        "continuous edge transport_phase angles and gauge holonomies",
        "scalar edge weights and Hodge spectral decomposition",
    };
    m.reversible = false;
    return m;
  }

  EpistemicLatticeEvaluation evaluate(const ir::ManifestComplex& complex) const {
    std::string reason;
    if (!complex.validate(&reason)) {
      throw std::invalid_argument("phainein::rep::EpistemicLatticeRep::evaluate: invalid ManifestComplex: " + reason);
    }

    EpistemicLatticeEvaluation out;
    out.loss_manifest = loss_manifest();
    const std::size_t F = complex.faces.size();
    out.declared_grades.resize(F);
    out.effective_grades.resize(F);

    if (F == 0) {
      out.aggregate_grade = ir::EpistemicGrade::C;
      out.standing = ir::Standing::Unknown;
      return out;
    }

    const auto diag = complex.diagnose();
    out.unstabilized_faces = diag.unstabilized_coupling_faces;

    // Precompute face time windows, incident edges, carriers, and origins.
    std::vector<double> t_min(F, 0.0), t_max(F, 0.0);
    std::vector<std::set<std::size_t>> face_edges(F);
    std::vector<std::set<std::string>> face_carriers(F);
    std::vector<std::set<std::string>> face_origins(F);

    for (std::size_t f = 0; f < F; f++) {
      const auto& rf = complex.faces[f];
      out.declared_grades[f] = rf.grade;
      out.effective_grades[f] = rf.grade;
      if (!ir::detail::is_defeated_rival(rf) && rf.vintage_lag > out.max_vintage_lag) {
        out.max_vintage_lag = rf.vintage_lag;
      }

      double lo = complex.occasions[rf.base].time;
      double hi = lo;
      for (const auto& step : rf.boundary) {
        face_edges[f].insert(step.edge);
        const auto& e = complex.edges[step.edge];
        lo = std::min({lo, complex.occasions[e.tail].time, complex.occasions[e.head].time});
        hi = std::max({hi, complex.occasions[e.tail].time, complex.occasions[e.head].time});
        if (!e.carrier_id.empty()) face_carriers[f].insert(e.carrier_id);
        if (!e.origin_id.empty()) face_origins[f].insert(e.origin_id);
      }
      t_min[f] = lo;
      t_max[f] = hi;

      if (rf.kind == ir::FaceKind::BoundaryExclusion &&
          rf.boundary_subkind == ir::BoundarySubkind::SilentGap) {
        out.silent_gap_faces.push_back(f);
      }

      // Constitutional Care-Ethics Deontic Scope Firewall audit.
      if (rf.scope == ir::DeonticScope::IntimateIdentity) {
        out.deontic_violations.push_back(
            {f, rf.id, rf.scope, "IntimateIdentity scope is constitutionally inadmissible in evidentiary complexes"});
      } else if (rf.kind == ir::FaceKind::BoundaryExclusion &&
                 rf.boundary_subkind == ir::BoundarySubkind::DeonticFence) {
        out.deontic_violations.push_back(
            {f, rf.id, rf.scope, "DeonticFence boundary exclusion flags a constitutional firewall violation"});
      } else if (rf.scope == ir::DeonticScope::UnconditionalFloor &&
                 !ir::detail::is_defeated_rival(rf) &&
                 rf.polarity == ir::Polarity::Conflict) {
        out.deontic_violations.push_back(
            {f, rf.id, rf.scope, "Coercive conflict sanctioning an UnconditionalFloor is prohibited"});
      }
    }
    out.deontic_clean = out.deontic_violations.empty();

    // Monotone meet-semilattice propagation across shared carrier edges (fixed point).
    auto shares_carrier = [&](std::size_t a, std::size_t b) {
      for (std::size_t e : face_edges[a]) {
        if (face_edges[b].count(e)) return true;
      }
      for (const auto& cid : face_carriers[a]) {
        if (face_carriers[b].count(cid)) return true;
      }
      return false;
    };

    std::vector<std::vector<std::size_t>> downstream(F);
    for (std::size_t i = 0; i < F; i++) {
      if (complex.faces[i].kind == ir::FaceKind::BoundaryExclusion) continue;
      for (std::size_t j = 0; j < F; j++) {
        if (i == j || complex.faces[j].kind == ir::FaceKind::BoundaryExclusion) continue;
        if (!shares_carrier(i, j)) continue;
        if (t_min[i] <= t_min[j]) {
          downstream[i].push_back(j);
        }
      }
    }

    bool changed = true;
    while (changed) {
      changed = false;
      for (std::size_t u = 0; u < F; u++) {
        for (std::size_t v : downstream[u]) {
          const ir::EpistemicGrade met = ir::grade_meet(out.effective_grades[v], out.effective_grades[u]);
          if (met != out.effective_grades[v]) {
            out.effective_grades[v] = met;
            changed = true;
          }
        }
      }
    }

    ir::EpistemicGrade agg = ir::EpistemicGrade::A;
    bool has_active_face = false;
    for (std::size_t f = 0; f < F; f++) {
      if (ir::detail::is_defeated_rival(complex.faces[f])) continue;
      agg = ir::grade_meet(agg, out.effective_grades[f]);
      has_active_face = true;
    }
    out.aggregate_grade = has_active_face ? agg : ir::EpistemicGrade::C;

    // Shared-origin clustering via union-find across Coupling faces sharing a non-empty origin_id.
    // Stabilization faces bridge distinct carrier channels for corroboration and are never merged
    // into provenance equivalence classes, so two corroborated independent labs yield count == 2.
    std::vector<std::size_t> parent(F);
    std::iota(parent.begin(), parent.end(), std::size_t{0});
    std::function<std::size_t(std::size_t)> find_root = [&](std::size_t x) -> std::size_t {
      return parent[x] == x ? x : (parent[x] = find_root(parent[x]));
    };
    auto unite = [&](std::size_t a, std::size_t b) {
      const std::size_t ra = find_root(a), rb = find_root(b);
      if (ra != rb) parent[std::max(ra, rb)] = std::min(ra, rb);
    };

    for (const auto& [i, j] : diag.shared_origin_face_pairs) {
      if (complex.faces[i].kind == ir::FaceKind::Coupling &&
          complex.faces[j].kind == ir::FaceKind::Coupling) {
        unite(i, j);
      }
    }

    std::map<std::size_t, std::vector<std::size_t>> clusters;
    for (std::size_t f = 0; f < F; f++) {
      if (complex.faces[f].kind != ir::FaceKind::Coupling) continue;
      clusters[find_root(f)].push_back(f);
    }
    std::size_t indep = 0;
    for (auto& [root, members] : clusters) {
      (void)root;
      std::sort(members.begin(), members.end());
      bool has_any_origin = false;
      bool any_marked_indep = false;
      for (std::size_t f : members) {
        if (!face_origins[f].empty()) has_any_origin = true;
        if (complex.faces[f].origin_independent) any_marked_indep = true;
      }
      if (members.size() >= 2) {
        out.shared_origin_clusters.push_back(members);
      }
      if (has_any_origin || any_marked_indep) {
        indep++;
      }
    }
    out.independent_origin_count = indep;

    // Cautious Union Standing separating constitutional floor vetoes from admissible conflicts.
    if (!out.deontic_clean) {
      out.standing = ir::Standing::Untenable;
      return out;
    }

    bool has_support = false;
    bool has_conflict = false;
    bool any_untenable = false;
    bool any_arguable = false;

    for (const auto& rf : complex.faces) {
      if (ir::detail::is_defeated_rival(rf)) continue;
      if (rf.polarity == ir::Polarity::Support) has_support = true;
      if (rf.polarity == ir::Polarity::Conflict) has_conflict = true;
      if (rf.standing == ir::Standing::Untenable) any_untenable = true;
      if (rf.standing == ir::Standing::Arguable) any_arguable = true;
    }

    if (any_untenable) {
      out.standing = ir::Standing::Untenable;
    } else if ((has_support && has_conflict) || any_arguable || !out.silent_gap_faces.empty()) {
      out.standing = ir::Standing::Arguable;
    } else if (has_conflict && !has_support) {
      out.standing = ir::Standing::Untenable;
    } else if (has_support && diag.stabilization_faces > 0 && out.unstabilized_faces.empty()) {
      out.standing = ir::Standing::Clear;
    } else if (has_support) {
      out.standing = ir::Standing::Arguable;
    } else {
      out.standing = ir::Standing::Unknown;
    }

    return out;
  }
};

// ============================================================================
// Rep 3: SpectralHodgeRep (cellular boundary matrices, Hodge Laplacians & DEC)
// ============================================================================

enum class CochainSource {
  EdgeWeight,
  TransportPhase,
  WeightedPhase,
};

struct SpectralHodgeEvaluation {
  calx::linalg::Rectangular d1;  // V x E
  calx::linalg::Rectangular d2;  // E x F
  double boundary_squared_norm = 0.0;  // ‖∂1 ∂2‖_F (must be 0)

  calx::linalg::Matrix L0;
  calx::linalg::Matrix L1;
  calx::linalg::Matrix L2;

  std::vector<double> eigenvalues_l0;
  std::vector<double> eigenvalues_l1;
  std::vector<double> eigenvalues_l2;

  std::size_t harmonic_dim_h0 = 0;
  std::size_t harmonic_dim_h1 = 0;
  std::size_t harmonic_dim_h2 = 0;
  double spectral_gap_l0 = 0.0;
  double spectral_gap_l1 = 0.0;

  // Orthogonal Hodge decomposition w = w_gradient + w_curl + w_harmonic.
  std::vector<double> cochain;
  std::vector<double> w_gradient;
  std::vector<double> w_curl;
  std::vector<double> w_harmonic;
  double total_energy = 0.0;
  double gradient_fraction = 0.0;
  double curl_fraction = 0.0;
  double harmonic_fraction = 0.0;
  double orthogonality_error = 0.0;
  double harmonic_residual_norm = 0.0;

  LossManifest loss_manifest;
};

class SpectralHodgeRep {
 public:
  CochainSource cochain_source = CochainSource::EdgeWeight;
  double zero_tolerance = 1e-9;

  SpectralHodgeRep() = default;
  explicit SpectralHodgeRep(CochainSource src, double tol = 1e-9) : cochain_source(src), zero_tolerance(tol) {}

  std::string name() const { return "spectral_hodge"; }
  std::string algebraic_target() const {
    return "Discrete Cellular Hodge Laplacians (L0, L1, L2) & Orthogonal 1-Cochain Decomposition";
  }

  LossManifest loss_manifest() const {
    LossManifest m;
    m.representation_name = name();
    m.algebraic_target = algebraic_target();
    m.preserved = {
        "exact cellular boundary operators ∂1, ∂2 with ∂1 ∂2 = 0",
        "real homology / Betti numbers via harmonic kernels dim ker(L_k) = beta_k",
        "exact orthogonal Gradient / Curl / Harmonic decomposition of edge 1-cochain w",
        "Laplacian spectra and algebraic connectivity (Fiedler gap)",
    };
    m.lost = {
        "torsion homology subgroups (over Z/mZ)",
        "non-abelian fundamental group word order beyond abelianisation",
        "epistemic grades, standing, provenance origins, and deontic scope fences",
    };
    m.reversible = false;
    return m;
  }

  SpectralHodgeEvaluation evaluate(const ir::ManifestComplex& complex) const {
    std::vector<double> w(complex.edges.size(), 0.0);
    for (std::size_t e = 0; e < complex.edges.size(); e++) {
      switch (cochain_source) {
        case CochainSource::EdgeWeight: w[e] = complex.edges[e].weight; break;
        case CochainSource::TransportPhase: w[e] = complex.edges[e].transport_phase; break;
        case CochainSource::WeightedPhase:
          w[e] = complex.edges[e].weight * complex.edges[e].transport_phase;
          break;
      }
    }
    return evaluate(complex, std::span<const double>(w));
  }

  SpectralHodgeEvaluation evaluate(
      const ir::ManifestComplex& complex,
      std::span<const double> custom_cochain) const {
    if (!std::isfinite(zero_tolerance) || zero_tolerance <= 0.0) {
      throw std::invalid_argument(
          "phainein::rep::SpectralHodgeRep::evaluate: zero_tolerance must be finite and positive");
    }
    std::string reason;
    if (!complex.validate(&reason)) {
      throw std::invalid_argument("phainein::rep::SpectralHodgeRep::evaluate: invalid ManifestComplex: " + reason);
    }
    const std::size_t V = complex.occasions.size();
    const std::size_t E = complex.edges.size();
    const std::size_t F = complex.faces.size();
    if (custom_cochain.size() != E) {
      throw std::invalid_argument("phainein::rep::SpectralHodgeRep::evaluate: cochain length must equal edge count");
    }
    for (std::size_t e = 0; e < E; e++) {
      if (!std::isfinite(custom_cochain[e])) {
        throw std::invalid_argument(
            "phainein::rep::SpectralHodgeRep::evaluate: non-finite cochain entry at edge " + std::to_string(e));
      }
    }

    SpectralHodgeEvaluation out;
    out.loss_manifest = loss_manifest();
    out.d1 = calx::linalg::Rectangular(V, E);
    out.d2 = calx::linalg::Rectangular(E, F);

    for (std::size_t e = 0; e < E; e++) {
      const std::size_t u = complex.edges[e].tail;
      const std::size_t v = complex.edges[e].head;
      if (u != v) {
        out.d1(u, e) = -1.0;
        out.d1(v, e) = 1.0;
      }
    }
    for (std::size_t f = 0; f < F; f++) {
      for (const auto& step : complex.faces[f].boundary) {
        out.d2(step.edge, f) += static_cast<double>(step.sign);
      }
    }

    // Verify exact topological identity ‖∂1 ∂2‖_F = 0.
    if (V > 0 && E > 0 && F > 0) {
      const auto prod = out.d1 * out.d2;
      double ssq = 0.0;
      for (double v : prod.a) ssq += v * v;
      out.boundary_squared_norm = std::sqrt(ssq);
    }

    // Build discrete Hodge Laplacians L0, L1, L2.
    out.L0 = calx::linalg::Matrix(V);
    if (V > 0 && E > 0) {
      out.L0 = calx::linalg::to_square(out.d1 * out.d1.transpose());
    }

    out.L1 = calx::linalg::Matrix(E);
    if (E > 0) {
      if (V > 0) out.L1 = out.L1 + calx::linalg::gram(out.d1);
      if (F > 0) out.L1 = out.L1 + calx::linalg::to_square(out.d2 * out.d2.transpose());
    }

    out.L2 = calx::linalg::Matrix(F);
    if (F > 0 && E > 0) {
      out.L2 = calx::linalg::gram(out.d2);
    }

    auto analyze_laplacian = [&](const calx::linalg::Matrix& L,
                                 std::vector<double>& evals,
                                 std::size_t& nullity,
                                 double* gap) {
      if (L.n == 0) {
        evals.clear();
        nullity = 0;
        if (gap) *gap = 0.0;
        return;
      }
      const auto eig = calx::linalg::symmetric_eigen(L);
      evals = eig.values;
      nullity = 0;
      double min_pos = 0.0;
      for (double lam : evals) {
        if (std::fabs(lam) <= zero_tolerance) {
          nullity++;
        } else if (lam > zero_tolerance && (min_pos == 0.0 || lam < min_pos)) {
          min_pos = lam;
        }
      }
      if (gap) *gap = min_pos;
    };

    analyze_laplacian(out.L0, out.eigenvalues_l0, out.harmonic_dim_h0, &out.spectral_gap_l0);
    analyze_laplacian(out.L1, out.eigenvalues_l1, out.harmonic_dim_h1, &out.spectral_gap_l1);
    analyze_laplacian(out.L2, out.eigenvalues_l2, out.harmonic_dim_h2, nullptr);

    // Exact least-squares Hodge decomposition of w ∈ R^E:
    //   w = w_gradient (im ∂1ᵀ) + w_curl (im ∂2) + w_harmonic (ker L1).
    out.cochain.assign(custom_cochain.begin(), custom_cochain.end());
    out.w_gradient.assign(E, 0.0);
    out.w_curl.assign(E, 0.0);
    out.w_harmonic.assign(E, 0.0);

    if (E > 0) {
      // Project directly onto im(A) via orthonormal basis Q_r Q_r^T w without inverting R,
      // avoiding division by tiny near-singular diagonal entries R_rr.
      auto project_onto_image = [&](const calx::linalg::Rectangular& A,
                                    const std::vector<double>& w) -> std::vector<double> {
        const double eps = std::numeric_limits<double>::epsilon();
        const double rank_tol =
            std::max(zero_tolerance, static_cast<double>(std::max(A.rows, A.cols)) * eps);
        const auto qr_a = calx::linalg::qr(A, /*pivoting=*/true, rank_tol);
        if (qr_a.rank == 0 || std::fabs(qr_a.factors(0, 0)) <= zero_tolerance) {
          return std::vector<double>(A.rows, 0.0);
        }
        auto qt_w = calx::linalg::apply_qt(qr_a, w);
        for (std::size_t i = qr_a.rank; i < qt_w.size(); i++) {
          qt_w[i] = 0.0;
        }
        return calx::linalg::apply_q(qr_a, qt_w);
      };

      if (V > 0) {
        const auto d1_t = out.d1.transpose();  // E x V
        out.w_gradient = project_onto_image(d1_t, out.cochain);
      }
      if (F > 0) {
        out.w_curl = project_onto_image(out.d2, out.cochain);
      }
      for (std::size_t e = 0; e < E; e++) {
        out.w_harmonic[e] = out.cochain[e] - out.w_gradient[e] - out.w_curl[e];
      }

      auto dot = [](const std::vector<double>& a, const std::vector<double>& b) {
        double s = 0.0;
        for (std::size_t i = 0; i < a.size(); i++) s += a[i] * b[i];
        return s;
      };

      const double e_tot = dot(out.cochain, out.cochain);
      const double e_grad = dot(out.w_gradient, out.w_gradient);
      const double e_curl = dot(out.w_curl, out.w_curl);
      const double e_harm = dot(out.w_harmonic, out.w_harmonic);
      out.total_energy = e_tot;

      if (e_tot > 0.0) {
        out.gradient_fraction = e_grad / e_tot;
        out.curl_fraction = e_curl / e_tot;
        out.harmonic_fraction = e_harm / e_tot;
      }

      out.orthogonality_error = std::max({
          std::fabs(dot(out.w_gradient, out.w_curl)),
          std::fabs(dot(out.w_gradient, out.w_harmonic)),
          std::fabs(dot(out.w_curl, out.w_harmonic)),
      });

      const auto l1_harm = calx::linalg::multiply(out.L1, out.w_harmonic);
      out.harmonic_residual_norm = std::sqrt(dot(l1_harm, l1_harm));
    }

    return out;
  }
};

// ============================================================================
// Rep 4: ChartProjectionRep (Euclidean, Simplex ILR, 4-valued StandingVector)
// ============================================================================

enum class ChartKind {
  Euclidean,
  SimplexILR,
  StandingVector,
};

inline const char* chart_kind_name(ChartKind k) {
  switch (k) {
    case ChartKind::Euclidean: return "Euclidean";
    case ChartKind::SimplexILR: return "SimplexILR";
    case ChartKind::StandingVector: return "StandingVector";
  }
  return "Euclidean";
}

// Egozcue et al. (2003) orthonormal Helmert Isometric Log-Ratio (ILR) transform
// mapping a strictly positive D-part composition p ∈ Δ^{D-1} to R^{D-1} isometrically
// with respect to the Aitchison geometry.
inline std::vector<double> ilr_transform(std::span<const double> simplex) {
  if (simplex.size() < 2) {
    throw std::invalid_argument("phainein::rep::ilr_transform: composition must have at least 2 parts");
  }
  const std::size_t D = simplex.size();
  std::vector<double> logs(D);
  for (std::size_t i = 0; i < D; i++) {
    if (!std::isfinite(simplex[i]) || simplex[i] <= 0.0) {
      throw std::invalid_argument("phainein::rep::ilr_transform: all simplex components must be finite and strictly positive");
    }
    logs[i] = std::log(simplex[i]);
  }
  std::vector<double> z(D - 1, 0.0);
  double prefix_log_sum = 0.0;
  for (std::size_t k = 1; k < D; k++) {
    prefix_log_sum += logs[k - 1];
    const double kd = static_cast<double>(k);
    const double mean_prev = prefix_log_sum / kd;
    z[k - 1] = std::sqrt(kd / (kd + 1.0)) * (mean_prev - logs[k]);
  }
  return z;
}

struct ProjectedChart {
  ChartKind kind = ChartKind::Euclidean;
  std::vector<double> times;
  std::vector<std::vector<double>> coordinates;
  std::vector<std::string> coordinate_names;
  std::vector<std::string> subject_ids;
  std::vector<std::string> context_ids;
  LossManifest loss_manifest;
};

class ChartProjectionRep {
 public:
  ChartKind kind = ChartKind::Euclidean;
  double ilr_pseudocount = 0.5;

  ChartProjectionRep() = default;
  explicit ChartProjectionRep(ChartKind k, double pseudocount = 0.5)
      : kind(k), ilr_pseudocount(pseudocount) {}

  std::string name() const { return std::string("chart_projection_") + chart_kind_name(kind); }
  std::string algebraic_target() const {
    switch (kind) {
      case ChartKind::Euclidean: return "Ordered Euclidean feature chart in R^4";
      case ChartKind::SimplexILR: return "Aitchison Simplex ILR isometric chart in R^2";
      case ChartKind::StandingVector: return "4-valued Standing probability simplex chart in Delta^3";
    }
    return "Ordered coordinate chart";
  }

  LossManifest loss_manifest() const {
    LossManifest m;
    m.representation_name = name();
    m.algebraic_target = algebraic_target();
    m.preserved = {
        "temporal ordering of occasions",
        "subject and context/locus identifiers",
        "local occasion-level summary coordinates",
    };
    if (kind == ChartKind::SimplexILR) {
      m.preserved.push_back("Aitchison simplex log-ratio geometry across (Coupling, Stabilization, Exclusion)");
    } else if (kind == ChartKind::StandingVector) {
      m.preserved.push_back("4-valued standing separation (Clear, Arguable, Untenable, Unknown)");
    }
    m.lost = {
        "global CW complex edge connectivity and 2-cell attaching words",
        "non-local holonomy cycles and Betti homology classes",
        "provenance origin_id clustering across distant faces",
    };
    m.reversible = false;
    return m;
  }

  ProjectedChart evaluate(const ir::ManifestComplex& complex) const {
    std::string reason;
    if (!complex.validate(&reason)) {
      throw std::invalid_argument("phainein::rep::ChartProjectionRep::evaluate: invalid ManifestComplex: " + reason);
    }
    if (kind == ChartKind::SimplexILR && (!std::isfinite(ilr_pseudocount) || ilr_pseudocount <= 0.0)) {
      throw std::invalid_argument("phainein::rep::ChartProjectionRep::evaluate: ilr_pseudocount must be positive");
    }

    const std::size_t V = complex.occasions.size();
    std::vector<std::size_t> order(V);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
      return complex.occasions[a].time < complex.occasions[b].time;
    });

    // Gather incident edges and incident faces per occasion.
    std::vector<std::vector<std::size_t>> inc_edges(V);
    for (std::size_t e = 0; e < complex.edges.size(); e++) {
      inc_edges[complex.edges[e].tail].push_back(e);
      if (complex.edges[e].head != complex.edges[e].tail) {
        inc_edges[complex.edges[e].head].push_back(e);
      }
    }
    std::vector<std::vector<std::size_t>> inc_faces(V);
    for (std::size_t f = 0; f < complex.faces.size(); f++) {
      std::set<std::size_t> touched;
      touched.insert(complex.faces[f].base);
      for (const auto& s : complex.faces[f].boundary) {
        touched.insert(complex.edges[s.edge].tail);
        touched.insert(complex.edges[s.edge].head);
      }
      for (std::size_t v : touched) inc_faces[v].push_back(f);
    }

    ProjectedChart chart;
    chart.kind = kind;
    chart.loss_manifest = loss_manifest();
    switch (kind) {
      case ChartKind::Euclidean:
        chart.coordinate_names = {"incident_weight", "mean_transport_phase", "mean_grade", "stabilization_balance"};
        break;
      case ChartKind::SimplexILR:
        chart.coordinate_names = {"ilr_coupling_vs_stabilization", "ilr_active_vs_exclusion"};
        break;
      case ChartKind::StandingVector:
        chart.coordinate_names = {"clear_share", "arguable_share", "untenable_share", "unknown_share"};
        break;
    }

    chart.times.reserve(V);
    chart.coordinates.reserve(V);
    chart.subject_ids.reserve(V);
    chart.context_ids.reserve(V);

    for (std::size_t v : order) {
      const auto& occ = complex.occasions[v];
      chart.times.push_back(occ.time);
      chart.subject_ids.push_back(!occ.id.empty() ? occ.id : "v" + std::to_string(v));
      chart.context_ids.push_back(!occ.locus.empty() ? occ.locus : (!occ.kind.empty() ? occ.kind : complex.domain_tag));

      if (kind == ChartKind::Euclidean) {
        double w_sum = 0.0;
        double phase_sum = 0.0;
        for (std::size_t e : inc_edges[v]) {
          w_sum += complex.edges[e].weight;
          phase_sum += complex.edges[e].transport_phase;
        }
        const double mean_phase = inc_edges[v].empty() ? 0.0 : phase_sum / static_cast<double>(inc_edges[v].size());
        double grade_sum = 0.0;
        double stab_balance = 0.0;
        for (std::size_t f : inc_faces[v]) {
          grade_sum += static_cast<double>(static_cast<int>(complex.faces[f].grade));
          if (complex.faces[f].kind == ir::FaceKind::Stabilization) stab_balance += 1.0;
          if (complex.faces[f].kind == ir::FaceKind::BoundaryExclusion) stab_balance -= 1.0;
        }
        const double mean_grade = inc_faces[v].empty() ? 1.0 : grade_sum / static_cast<double>(inc_faces[v].size());
        const double norm_balance =
            inc_faces[v].empty() ? 0.0 : stab_balance / static_cast<double>(inc_faces[v].size());
        chart.coordinates.push_back({w_sum, mean_phase, mean_grade, norm_balance});
      } else if (kind == ChartKind::SimplexILR) {
        double p_coup = ilr_pseudocount;
        double p_stab = ilr_pseudocount;
        double p_excl = ilr_pseudocount;
        for (std::size_t f : inc_faces[v]) {
          const double w = std::max(0.0, complex.faces[f].coupling_weight);
          switch (complex.faces[f].kind) {
            case ir::FaceKind::Coupling: p_coup += w; break;
            case ir::FaceKind::Stabilization: p_stab += w; break;
            case ir::FaceKind::BoundaryExclusion: p_excl += w; break;
          }
        }
        const double total = p_coup + p_stab + p_excl;
        const std::array<double, 3> simplex = {p_coup / total, p_stab / total, p_excl / total};
        chart.coordinates.push_back(ilr_transform(simplex));
      } else {
        double c_clear = 0.0, c_arg = 0.0, c_unt = 0.0, c_unk = 0.0;
        for (std::size_t f : inc_faces[v]) {
          const double w = std::max(1e-9, complex.faces[f].coupling_weight);
          switch (complex.faces[f].standing) {
            case ir::Standing::Clear: c_clear += w; break;
            case ir::Standing::Arguable: c_arg += w; break;
            case ir::Standing::Untenable: c_unt += w; break;
            case ir::Standing::Unknown: c_unk += w; break;
          }
        }
        const double total = c_clear + c_arg + c_unt + c_unk;
        if (total <= 0.0) {
          chart.coordinates.push_back({0.0, 0.0, 0.0, 1.0});
        } else {
          chart.coordinates.push_back({c_clear / total, c_arg / total, c_unt / total, c_unk / total});
        }
      }
    }

    return chart;
  }
};

// Compile-time verification that all 4 built-in representations satisfy Representation.
static_assert(Representation<GaugeFieldRep>);
static_assert(Representation<EpistemicLatticeRep>);
static_assert(Representation<SpectralHodgeRep>);
static_assert(Representation<ChartProjectionRep>);

// ============================================================================
// Extensible Multi-Representation Registry
// ============================================================================

struct RepresentationSummary {
  std::string representation_name;
  std::string algebraic_target;
  std::map<std::string, double> scalar_metrics;
  std::map<std::string, std::string> categorical_metrics;
  LossManifest loss_manifest;
};

class RepresentationRegistry {
 public:
  using Evaluator = std::function<RepresentationSummary(const ir::ManifestComplex&)>;

  RepresentationRegistry() {
    register_representation("gauge_z2", [](const ir::ManifestComplex& c) {
      const auto ev = GaugeFieldRep(GaugeGroupKind::Z2, 2, 1.0).evaluate(c);
      RepresentationSummary s;
      s.representation_name = "gauge_z2";
      s.algebraic_target = ev.loss_manifest.algebraic_target;
      s.scalar_metrics["wilson_action"] = ev.wilson_action;
      s.scalar_metrics["mean_plaquette"] = ev.mean_plaquette;
      s.scalar_metrics["frustration_ratio"] = ev.frustration_ratio;
      s.scalar_metrics["gauge_invariance_error"] = ev.gauge_invariance_error;
      s.categorical_metrics["group"] = ev.group_name;
      s.loss_manifest = ev.loss_manifest;
      return s;
    });

    register_representation("gauge_u1", [](const ir::ManifestComplex& c) {
      const auto ev = GaugeFieldRep(GaugeGroupKind::U1, 2, 1.0).evaluate(c);
      RepresentationSummary s;
      s.representation_name = "gauge_u1";
      s.algebraic_target = ev.loss_manifest.algebraic_target;
      s.scalar_metrics["wilson_action"] = ev.wilson_action;
      s.scalar_metrics["mean_plaquette"] = ev.mean_plaquette;
      s.scalar_metrics["frustration_ratio"] = ev.frustration_ratio;
      s.scalar_metrics["gauge_invariance_error"] = ev.gauge_invariance_error;
      s.categorical_metrics["group"] = ev.group_name;
      s.loss_manifest = ev.loss_manifest;
      return s;
    });

    register_representation("epistemic_lattice", [](const ir::ManifestComplex& c) {
      const auto ev = EpistemicLatticeRep{}.evaluate(c);
      RepresentationSummary s;
      s.representation_name = "epistemic_lattice";
      s.algebraic_target = ev.loss_manifest.algebraic_target;
      s.scalar_metrics["max_vintage_lag"] = ev.max_vintage_lag;
      s.scalar_metrics["independent_origin_count"] = static_cast<double>(ev.independent_origin_count);
      s.scalar_metrics["shared_origin_clusters"] = static_cast<double>(ev.shared_origin_clusters.size());
      s.scalar_metrics["deontic_violations"] = static_cast<double>(ev.deontic_violations.size());
      s.scalar_metrics["silent_gap_faces"] = static_cast<double>(ev.silent_gap_faces.size());
      s.categorical_metrics["aggregate_grade"] = ir::grade_name(ev.aggregate_grade);
      s.categorical_metrics["standing"] = ir::standing_name(ev.standing);
      s.categorical_metrics["deontic_clean"] = ev.deontic_clean ? "true" : "false";
      s.loss_manifest = ev.loss_manifest;
      return s;
    });

    register_representation("spectral_hodge", [](const ir::ManifestComplex& c) {
      const auto ev = SpectralHodgeRep{}.evaluate(c);
      RepresentationSummary s;
      s.representation_name = "spectral_hodge";
      s.algebraic_target = ev.loss_manifest.algebraic_target;
      s.scalar_metrics["boundary_squared_norm"] = ev.boundary_squared_norm;
      s.scalar_metrics["harmonic_dim_h0"] = static_cast<double>(ev.harmonic_dim_h0);
      s.scalar_metrics["harmonic_dim_h1"] = static_cast<double>(ev.harmonic_dim_h1);
      s.scalar_metrics["harmonic_dim_h2"] = static_cast<double>(ev.harmonic_dim_h2);
      s.scalar_metrics["gradient_fraction"] = ev.gradient_fraction;
      s.scalar_metrics["curl_fraction"] = ev.curl_fraction;
      s.scalar_metrics["harmonic_fraction"] = ev.harmonic_fraction;
      s.scalar_metrics["orthogonality_error"] = ev.orthogonality_error;
      s.loss_manifest = ev.loss_manifest;
      return s;
    });

    register_representation("chart_projection", [](const ir::ManifestComplex& c) {
      const auto chart = ChartProjectionRep(ChartKind::Euclidean).evaluate(c);
      RepresentationSummary s;
      s.representation_name = "chart_projection";
      s.algebraic_target = chart.loss_manifest.algebraic_target;
      s.scalar_metrics["points"] = static_cast<double>(chart.coordinates.size());
      s.scalar_metrics["dimension"] = static_cast<double>(chart.coordinate_names.size());
      s.categorical_metrics["chart_kind"] = chart_kind_name(chart.kind);
      s.loss_manifest = chart.loss_manifest;
      return s;
    });
  }

  void register_representation(std::string key, Evaluator fn) {
    if (key.empty() || !fn) {
      throw std::invalid_argument("phainein::rep::RepresentationRegistry::register_representation: non-empty key and valid evaluator required");
    }
    if (!evaluators_.count(key)) order_.push_back(key);
    evaluators_[std::move(key)] = std::move(fn);
  }

  bool has(const std::string& key) const { return evaluators_.count(key) > 0; }

  const std::vector<std::string>& names() const { return order_; }

  RepresentationSummary evaluate(const std::string& key, const ir::ManifestComplex& complex) const {
    const auto it = evaluators_.find(key);
    if (it == evaluators_.end()) {
      throw std::invalid_argument("phainein::rep::RepresentationRegistry::evaluate: unknown representation '" + key + "'");
    }
    return it->second(complex);
  }

  std::vector<RepresentationSummary> evaluate_all(const ir::ManifestComplex& complex) const {
    std::vector<RepresentationSummary> out;
    out.reserve(order_.size());
    for (const auto& k : order_) {
      out.push_back(evaluators_.at(k)(complex));
    }
    return out;
  }

 private:
  std::vector<std::string> order_;
  std::map<std::string, Evaluator> evaluators_;
};

}  // namespace phainein::rep
