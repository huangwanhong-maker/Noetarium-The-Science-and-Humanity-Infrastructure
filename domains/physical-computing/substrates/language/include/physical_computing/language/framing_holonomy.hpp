#pragma once
// Framing as an SO(3) connection: plaquette holonomies and their Wilson loops, link fields on a graph with their
// framing sheaf, the identification of a link from scored propositions, and the protocol that anchors glossaries.
//
// Model. Chapter 65 of the monograph (Huang 2026, "Emerging Computing for Climate Changes": Definition "Institutional
// Wilson Loop Operator", Theorem "Path-Dependent Framing Drift", Corollary "Secular Multi-Cycle Semantic Orthogonality
// Horizon", Proposition "Cohomological Obstruction to Global Policy Consensus", Proposition "Holonomy-Bounded
// Soundness", Protocol "Biophysical Anchor-Axis Commutant Alignment") and its engine (EC12 Part C). A claim is a unit
// vector in ℝ³ (physical, economic, normative axes); a link between two institutional arenas is a rotation U ∈ SO(3).
// The algebra so(3) is ℝ³ with [â, b̂] = (a × b)^, so a generator A = Σ aᵢJᵢ is its vector a and ‖A‖_F = √2|a|.
//
// - plaquette(a₁, a₂, ε) = exp(−εA₂) exp(−εA₁) exp(εA₂) exp(εA₁), the engine's W, by physis's quaternion rotations;
//   its drift ‖W − I‖_F = 2√2 sin(θ_W/2); bch_log() the chapter's third-order logarithm −ε²[A₁, A₂] +
//   (ε³/2)([A₁, [A₁, A₂]] + [A₂, [A₁, A₂]]).
// - alignment(W, v₀, m) = ⟨v₀, W^m v₀⟩ = (n·v₀)² + (1 − (n·v₀)²) cos(mθ) for unit v₀: periodic in m, not secular.
// - LinkField: rotations on the oriented links of a graph; holonomies along paths (V_L ⋯ V₁, a link traversed against
//   its orientation contributing U⁻¹), gauge transformations U_e ↦ g_head U_e g_tail⁻¹, the framing sheaf (physis's
//   connection sheaf, x_head = U_e x_tail), the frustration Σ w_e ‖v_head − U_e v_tail‖², and the dimension of the
//   common fixed space of the fundamental cycles' holonomies (spanning tree by breadth-first search).
// - procrustes(): the rotation R minimising Σ ‖b_k − R a_k‖², by Horn's quaternion method (Horn 1987, J. Opt. Soc.
//   Am. A 4, 629): the eigenvector of the largest eigenvalue of a symmetric 4 × 4 matrix (calx's eigensolver).
// - AnchoringDescent: Step 5 of the Protocol, U_e ← exp(−η Σ_{p ∋ e} skew(W_e(∂p)) − η_lock Π⊥(log U_e)) U_e,
//   all links at once, where W_e(∂p) is the plaquette's holonomy with e applied last (the ordering for which the
//   first term descends the Wilson action Σ_p (3 − tr W_p)) and Π⊥ removes the anchor component of log U_e.
//
// State and parameters: the links; ε, α for the engine's plaquette; η, η_lock. No noise in the model; the checks draw
// links and gauges from calx's keyed streams.
//
// Limits. The framing triad, the arenas and every rotation are declarations: nothing here measures how an institution
// frames a claim. Procrustes recovers a rotation from scores only if the scores are a rotation of each other plus
// noise. Exact up to rounding; the descent is a gradient flow with a fixed step.
//
// Checks: tests/check_framing_holonomy.cpp.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <deque>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/rectangular.hpp>
#include <physical_computing/runtime/backend.hpp>
#include <physis/discretisation/sheaves.hpp>
#include <physis/geometry/rotation.hpp>

namespace physical_computing::language {

using physis::geometry::Mat3;
using physis::geometry::Rotation;
using physis::geometry::Vec3;

inline double frobenius_from_identity(const Rotation& W) {
  const Mat3 m = W.matrix();
  double s = 0;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) s += (m[i][j] - (i == j)) * (m[i][j] - (i == j));
  return std::sqrt(s);
}
inline double drift(const Rotation& W) { return 2 * std::sqrt(2.0) * std::sin(W.angle() / 2); }
inline Vec3 axis(const Rotation& W) {
  const Vec3 l = W.log();
  const double t = physis::geometry::norm(l);
  return t > 0 ? Vec3{l[0] / t, l[1] / t, l[2] / t} : Vec3{0, 0, 0};
}
inline double trace(const Rotation& W) {
  const Mat3 m = W.matrix();
  return m[0][0] + m[1][1] + m[2][2];
}

// The engine's plaquette.
inline Rotation plaquette(const Vec3& a1, const Vec3& a2, double eps) {
  using physis::geometry::operators::operator*;
  return Rotation::exp(-eps * a2) * Rotation::exp(-eps * a1) * Rotation::exp(eps * a2) * Rotation::exp(eps * a1);
}
// The chapter's third-order logarithm, as a vector of so(3).
inline Vec3 bch_log(const Vec3& a1, const Vec3& a2, double eps) {
  using physis::geometry::cross;
  const Vec3 c = cross(a1, a2), d1 = cross(a1, c), d2 = cross(a2, c);
  Vec3 out;
  for (int i = 0; i < 3; i++) out[i] = -eps * eps * c[i] + eps * eps * eps / 2 * (d1[i] + d2[i]);
  return out;
}

// ⟨v₀, W^m v₀⟩, by applying W m times, and by the closed form.
inline double alignment(const Rotation& W, const Vec3& v0, int m) {
  Vec3 v = v0;
  for (int k = 0; k < m; k++) v = W.apply(v);
  return physis::geometry::dot(v0, v);
}
inline double alignment_closed(const Rotation& W, const Vec3& v0, int m) {
  const double c = physis::geometry::dot(axis(W), v0);
  return c * c + (1 - c * c) * std::cos(m * W.angle());
}
// The least ⟨v₀, W^m v₀⟩ over axes, for a holonomy of drift Δ (mθ ≤ π), and the largest drift that keeps it ≥ f.
inline double worst_alignment(double drift_value, int m) {
  const double theta = 2 * std::asin(drift_value / (2 * std::sqrt(2.0)));
  return std::cos(m * theta);
}
inline double drift_for_alignment(double f, int m) { return 2 * std::sqrt(2.0) * std::sin(std::acos(f) / (2 * m)); }

// ---------------------------------------------------------------------------------------------------------------
// Link fields on a graph.

struct Link {
  std::size_t tail = 0, head = 0;
  Rotation U;
  double weight = 1;
};
using Path = std::vector<std::pair<std::size_t, int>>;  // (link, +1 along its orientation or −1 against)

class LinkField {
 public:
  LinkField(std::size_t vertices, std::vector<Link> links) : n_(vertices), links_(std::move(links)) {
    for (const auto& l : links_)
      if (l.tail >= n_ || l.head >= n_ || !(l.weight > 0)) throw std::invalid_argument("LinkField: links between vertices, weights > 0");
  }
  std::size_t vertices() const { return n_; }
  const std::vector<Link>& links() const { return links_; }
  std::vector<Link>& links() { return links_; }

  // V_L ⋯ V₁ along a path; the path must be connected.
  Rotation holonomy(const Path& path) const {
    Rotation W;
    std::size_t at = 0;
    bool first = true;
    for (const auto& [e, s] : path) {
      const Link& l = links_.at(e);
      const std::size_t from = s > 0 ? l.tail : l.head, to = s > 0 ? l.head : l.tail;
      if (!first && from != at) throw std::invalid_argument("LinkField::holonomy: a disconnected path");
      W = (s > 0 ? l.U : l.U.inverse()) * W;
      at = to, first = false;
    }
    return W;
  }
  LinkField gauge(const std::vector<Rotation>& g) const {
    if (g.size() != n_) throw std::invalid_argument("LinkField::gauge: one rotation per vertex");
    LinkField out = *this;
    for (auto& l : out.links_) l.U = g[l.head] * l.U * g[l.tail].inverse();
    return out;
  }
  physis::discretisation::CellularSheaf sheaf() const {
    std::vector<physis::discretisation::Transport> t;
    for (const auto& l : links_) {
      calx::linalg::Rectangular O(3, 3);
      const Mat3 m = l.U.matrix();
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) O(i, j) = m[i][j];
      t.push_back({l.tail, l.head, O, l.weight});
    }
    return physis::discretisation::connection_sheaf(n_, 3, t);
  }
  double frustration(const std::vector<Vec3>& v) const {
    double E = 0;
    for (const auto& l : links_) {
      const Vec3 r = l.U.apply(v.at(l.tail));
      for (int i = 0; i < 3; i++) E += l.weight * (v.at(l.head)[i] - r[i]) * (v.at(l.head)[i] - r[i]);
    }
    return E;
  }

  // The fundamental cycles at vertex 0 (one per link outside a breadth-first spanning tree), as closed paths.
  std::vector<Path> fundamental_cycles() const {
    std::vector<Path> to(n_);
    std::vector<int> seen(n_, 0), tree(links_.size(), 0);
    std::deque<std::size_t> q{0};
    seen[0] = 1;
    while (!q.empty()) {
      const std::size_t u = q.front();
      q.pop_front();
      for (std::size_t e = 0; e < links_.size(); e++) {
        const auto& l = links_[e];
        for (int s : {+1, -1}) {
          const std::size_t a = s > 0 ? l.tail : l.head, b = s > 0 ? l.head : l.tail;
          if (a == u && !seen[b]) {
            seen[b] = 1, tree[e] = 1, to[b] = to[u], to[b].push_back({e, s}), q.push_back(b);
          }
        }
      }
    }
    for (std::size_t v = 0; v < n_; v++)
      if (!seen[v]) throw std::invalid_argument("LinkField: a connected graph");
    std::vector<Path> cycles;
    for (std::size_t e = 0; e < links_.size(); e++) {
      if (tree[e]) continue;
      Path c = to[links_[e].tail];
      c.push_back({e, +1});
      const Path& back = to[links_[e].head];
      for (auto it = back.rbegin(); it != back.rend(); ++it) c.push_back({it->first, -it->second});
      cycles.push_back(c);
    }
    return cycles;
  }
  // dim of {v : W(γ) v = v for every fundamental cycle γ}.
  std::size_t fixed_dimension(double tol = 1e-9) const {
    calx::linalg::Matrix M(3);
    for (const auto& c : fundamental_cycles()) {
      const Mat3 w = holonomy(c).matrix();
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
          for (int k = 0; k < 3; k++) M(i, j) += (w[k][i] - (k == i)) * (w[k][j] - (k == j));
    }
    const auto E = calx::linalg::symmetric_eigen(M);
    std::size_t d = 0;
    for (double v : E.values) d += std::fabs(v) <= tol;
    return d;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "framing rotations on the links between institutional arenas (a model; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"holonomy of a cycle", "rotation"}, {"drift ||W - I||_F", "1"}, {"dim H^0 of the framing sheaf", "1"}};
    d.model = "an SO(3) connection on a graph and its framing sheaf (Huang 2026, ch. 65; engine EC12 Part C)";
    d.limits = {"the framing triad and every rotation are declared", "no measurement of institutions"};
    return d;
  }

 private:
  std::size_t n_;
  std::vector<Link> links_;
};

// ---------------------------------------------------------------------------------------------------------------
// The rotation that carries scored propositions a_k onto b_k (Horn's method).

inline Rotation procrustes(const std::vector<Vec3>& a, const std::vector<Vec3>& b) {
  if (a.size() != b.size() || a.empty()) throw std::invalid_argument("procrustes: matched, non-empty pairs");
  double S[3][3] = {};
  for (std::size_t k = 0; k < a.size(); k++)
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) S[i][j] += a[k][i] * b[k][j];
  const double xx = S[0][0], xy = S[0][1], xz = S[0][2], yx = S[1][0], yy = S[1][1], yz = S[1][2], zx = S[2][0], zy = S[2][1], zz = S[2][2];
  calx::linalg::Matrix N(4);
  const double n[4][4] = {{xx + yy + zz, yz - zy, zx - xz, xy - yx},
                          {yz - zy, xx - yy - zz, xy + yx, zx + xz},
                          {zx - xz, xy + yx, -xx + yy - zz, yz + zy},
                          {xy - yx, zx + xz, yz + zy, -xx - yy + zz}};
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++) N(i, j) = n[i][j];
  const auto E = calx::linalg::symmetric_eigen(N);
  return Rotation::from_quaternion(E.vectors(0, 3), E.vectors(1, 3), E.vectors(2, 3), E.vectors(3, 3));
}

// ---------------------------------------------------------------------------------------------------------------
// The Protocol's Step 5.

class AnchoringDescent {
 public:
  AnchoringDescent(LinkField field, std::vector<Path> plaquettes, Vec3 anchor, double eta, double eta_lock)
      : field_(std::move(field)), plaquettes_(std::move(plaquettes)), anchor_(physis::geometry::unit(anchor)), eta_(eta), lock_(eta_lock) {
    for (const auto& p : plaquettes_) field_.holonomy(p);  // validates the paths
  }
  const LinkField& field() const { return field_; }
  double action() const {
    double S = 0;
    for (const auto& p : plaquettes_) S += 3 - trace(field_.holonomy(p));
    return S;
  }
  double max_drift() const {
    double m = 0;
    for (const auto& p : plaquettes_) m = std::max(m, drift(field_.holonomy(p)));
    return m;
  }
  // max_e ‖[log U_e, A_anchor]‖_F = √2 |log U_e × anchor|.
  double leakage() const {
    double m = 0;
    for (const auto& l : field_.links()) m = std::max(m, std::sqrt(2.0) * physis::geometry::norm(physis::geometry::cross(l.U.log(), anchor_)));
    return m;
  }

  void step() {
    std::vector<Vec3> X(field_.links().size(), Vec3{0, 0, 0});
    for (const auto& p : plaquettes_)
      for (std::size_t k = 0; k < p.size(); k++) {
        // The plaquette traversed so that link p[k] is applied last, along its orientation.
        Path q;
        const std::size_t L = p.size();
        if (p[k].second > 0) {
          for (std::size_t j = 1; j <= L; j++) q.push_back(p[(k + j) % L]);
        } else {
          for (std::size_t j = 1; j <= L; j++) {
            const auto& [e, s] = p[(k + L - j) % L];
            q.push_back({e, -s});
          }
        }
        const Vec3 v = physis::geometry::vee(field_.holonomy(q).matrix());  // vee of skew(W) = sin θ n
        for (int i = 0; i < 3; i++) X[p[k].first][i] -= eta_ * v[i];
      }
    for (std::size_t e = 0; e < X.size(); e++) {
      auto& U = field_.links()[e].U;
      const Vec3 l = U.log();
      const double along = physis::geometry::dot(l, anchor_);
      for (int i = 0; i < 3; i++) X[e][i] -= lock_ * (l[i] - along * anchor_[i]);
      U = Rotation::exp(X[e]) * U;
    }
  }

 private:
  LinkField field_;
  std::vector<Path> plaquettes_;
  Vec3 anchor_;
  double eta_, lock_;
};

}  // namespace physical_computing::language
