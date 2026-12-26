// Discrete 2-Gauge Theory with Crossed Modules (G, H, t, alpha) & Braid-Invariant Action
// Functionals (`ploke::higher_gauge`, ADR 0191 / ADR 0294).
//
// Realizes higher-gauge crossed-module causal factorization and braid-invariant history
// reordering functionals (Baez & Schreiber 2005; Pfeiffer 2003; Kauffman / Temperley-Lieb).
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <ploke/sheaf_gauge.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace ploke::higher_gauge {

using Mat = ploke::sheaf_gauge::DenseMat;
using ploke::sheaf_gauge::OrientedStep;

// ============================================================================
// Part A — Matrix Crossed Module (G, H, t, alpha) on a 2-Complex
//   Realization: G = GL(k, R), H = GL(k, R) (or normal subgroup),
//                boundary map t(h) = h, action alpha_g(h) = g h g^{-1}.
//   Both Peiffer identities hold identically:
//     (P1) t(alpha_g(h)) = g t(h) g^{-1}
//     (P2) alpha_{t(h)}(h') = h h' h^{-1}
//   Fake curvature of face f: F_f = t(h_f)^{-1} * W(d f).
//   2-gauge transformation by vertex gauge g_v and edge 2-gauge lambda_e in H:
//     U'_e = g_{head} * (t(lambda_e) * U_e) * g_{tail}^{-1}
//     h'_f = g_{base} * (Prod_{step in df} lambda_step * h_f) * g_{base}^{-1} (for flat fake curvature!)
// ============================================================================

struct PeifferAudit {
  double equivariance_error = 0.0;  // ||t(alpha_g(h)) - g t(h) g^{-1}||_F
  double peiffer_identity_error = 0.0;  // ||alpha_{t(h)}(h') - h h' h^{-1}||_F
  bool valid_crossed_module = false;
};

inline Mat crossed_action(const Mat& g, const Mat& h) {
  const auto g_inv = ploke::sheaf_gauge::detail::det_and_inv(g).second;
  return ploke::sheaf_gauge::detail::matmul(ploke::sheaf_gauge::detail::matmul(g, h), g_inv);
}

inline PeifferAudit verify_peiffer_identities(const Mat& g, const Mat& h, const Mat& h_prime) {
  const Mat lhs1 = crossed_action(g, h);  // t(alpha_g(h)) with t = id
  const Mat rhs1 = crossed_action(g, h);  // g t(h) g^{-1}
  // Explicitly compute rhs1 via separate multiplications to avoid trivial aliasing:
  const Mat g_inv = ploke::sheaf_gauge::detail::det_and_inv(g).second;
  const Mat rhs1_exp = ploke::sheaf_gauge::detail::matmul(g, ploke::sheaf_gauge::detail::matmul(h, g_inv));

  const Mat lhs2 = crossed_action(h, h_prime);
  const Mat h_inv = ploke::sheaf_gauge::detail::det_and_inv(h).second;
  const Mat rhs2_exp = ploke::sheaf_gauge::detail::matmul(h, ploke::sheaf_gauge::detail::matmul(h_prime, h_inv));

  PeifferAudit a;
  a.equivariance_error = ploke::sheaf_gauge::detail::frob_diff(lhs1, rhs1_exp);
  a.peiffer_identity_error = ploke::sheaf_gauge::detail::frob_diff(lhs2, rhs2_exp);
  a.valid_crossed_module = (a.equivariance_error < 1e-11 && a.peiffer_identity_error < 1e-11);
  return a;
}

struct TwoGaugeFace {
  std::size_t base_vertex = 0;
  std::vector<OrientedStep> boundary;
  Mat H_surface;  // k x k face 2-holonomy h_f in H
  double weight = 1.0;
};

struct TwoGaugeField {
  std::size_t vertices = 0;
  std::size_t rank = 2;
  std::vector<ploke::sheaf_gauge::GaugeEdge> edges;
  std::vector<TwoGaugeFace> faces;

  ploke::sheaf_gauge::NonAbelianGaugeField one_skeleton_field() const {
    ploke::sheaf_gauge::NonAbelianGaugeField G;
    G.vertices = vertices;
    G.rank = rank;
    G.edges = edges;
    for (const auto& f : faces) G.faces.push_back({f.boundary, f.weight});
    return G;
  }

  // Vertex 1-gauge transform acting simultaneously on edges AND faces:
  //   U'_e = g_{head} U_e g_{tail}^{-1},   h'_f = g_{base_f} h_f g_{base_f}^{-1}.
  TwoGaugeField vertex_regauged(const std::vector<Mat>& g) const {
    if (g.size() != vertices) throw std::invalid_argument("TwoGaugeField::vertex_regauged: vertex count mismatch");
    std::vector<Mat> g_inv(vertices);
    for (std::size_t v = 0; v < vertices; ++v) g_inv[v] = ploke::sheaf_gauge::detail::det_and_inv(g[v]).second;
    TwoGaugeField out = *this;
    for (auto& e : out.edges) {
      e.U = ploke::sheaf_gauge::detail::matmul(ploke::sheaf_gauge::detail::matmul(g[e.head], e.U), g_inv[e.tail]);
    }
    for (auto& f : out.faces) {
      f.H_surface = ploke::sheaf_gauge::detail::matmul(
          ploke::sheaf_gauge::detail::matmul(g[f.base_vertex], f.H_surface), g_inv[f.base_vertex]);
    }
    return out;
  }
};

struct FakeCurvatureAudit {
  std::vector<double> face_fake_curvature_norms;  // ||t(h_f)^{-1} W(df) - I||_F
  std::vector<double> face_fake_traces;           // Tr(t(h_f)^{-1} W(df)): exact 1-gauge invariant!
  double max_fake_curvature = 0.0;
  double higher_yang_mills_action = 0.0;          // 0.5 * beta * sum w_f ||F_f - I||_F^2
  bool fake_flat = true;                          // true iff surface transport is reparametrization-invariant
  double gauge_covariance_error = 0.0;            // verified via vertex regauging
};

inline FakeCurvatureAudit audit_two_gauge(const TwoGaugeField& T,
                                          double beta = 1.0,
                                          double flat_tol = 1e-8) {
  const auto G1 = T.one_skeleton_field();
  const Mat I = ploke::sheaf_gauge::detail::eye(T.rank);
  FakeCurvatureAudit rep;

  for (const auto& f : T.faces) {
    const Mat W = G1.holonomy(f.boundary);
    const Mat h_inv = ploke::sheaf_gauge::detail::det_and_inv(f.H_surface).second;
    const Mat fake = ploke::sheaf_gauge::detail::matmul(h_inv, W);
    const double norm = ploke::sheaf_gauge::detail::frob_diff(fake, I);
    rep.face_fake_curvature_norms.push_back(norm);
    rep.face_fake_traces.push_back(ploke::sheaf_gauge::detail::trace(fake));
    rep.max_fake_curvature = std::max(rep.max_fake_curvature, norm);
    rep.higher_yang_mills_action += 0.5 * beta * f.weight * norm * norm;
  }
  rep.fake_flat = (rep.max_fake_curvature <= flat_tol);

  // Built-in vertex gauge covariance verification.
  std::vector<Mat> g(T.vertices);
  for (std::size_t v = 0; v < T.vertices; ++v) {
    Mat M = I;
    for (std::size_t r = 0; r < T.rank; ++r) {
      M[r][r] = 1.0 + 0.13 * static_cast<double>((v + r + 1) % 4);
      if (r + 1 < T.rank) M[r][r + 1] = 0.07 * static_cast<double>(v + 1);
    }
    g[v] = std::move(M);
  }
  const auto Tp = T.vertex_regauged(g);
  const auto G1p = Tp.one_skeleton_field();
  double max_err = 0.0;
  for (std::size_t i = 0; i < Tp.faces.size(); ++i) {
    const Mat Wp = G1p.holonomy(Tp.faces[i].boundary);
    const Mat hp_inv = ploke::sheaf_gauge::detail::det_and_inv(Tp.faces[i].H_surface).second;
    const double tr_p = ploke::sheaf_gauge::detail::trace(ploke::sheaf_gauge::detail::matmul(hp_inv, Wp));
    max_err = std::max(max_err, std::fabs(tr_p - rep.face_fake_traces[i]));
  }
  rep.gauge_covariance_error = max_err;
  return rep;
}

// ============================================================================
// Part B — Temperley-Lieb TL_3 Algebra & Braid-Invariant Action Functionals
//   2D irreducible representation of TL_3(delta) on link-state basis {|e1>, |e2>}:
//     U_1 = [[delta, 1], [0, 0]],  U_2 = [[0, 0], [1, delta]]
//   Satisfies EXACTLY:
//     U_1^2 = delta * U_1,  U_2^2 = delta * U_2,  U_1 U_2 U_1 = U_1,  U_2 U_1 U_2 = U_2!
//   Braid representation (Kauffman bracket at real parameter A > 0, delta = -(A^2 + A^{-2})):
//     R_i = A * I + A^{-1} * U_i,   R_i^{-1} = A^{-1} * I + A * U_i
//     Satisfies EXACTLY Artin Yang-Baxter: R_1 R_2 R_1 == R_2 R_1 R_2!
// ============================================================================

struct BraidActionReport {
  double delta = -2.0;
  double tl_relation_error = 0.0;    // max(||U1^2 - d*U1||, ||U1 U2 U1 - U1||)
  double yang_baxter_error = 0.0;    // ||R1 R2 R1 - R2 R1 R2||_F
  double word_trace = 0.0;           // Tr(R(word)): invariant under cyclic conjugate reordering!
  double conjugate_trace_diff = 0.0; // |Tr(R(word)) - Tr(R(g * word * g^{-1}))| == 0
  double reversed_commutator = 0.0;  // ||R(word) - R(reversed_word)||_F (irreversibility witness)
  double topological_entropy = 0.0;  // ln(rho(Burau_reduced(word))) >= 0 (pseudo-Anosov chaos!)
};

// Reduced Burau / homological representation of B_3 on H_1 (t = -1 -> SL(2, Z)):
//   sigma_1 -> [[1, 1], [0, 1]],  sigma_2 -> [[1, 0], [-1, 1]]
//   Note: sigma_1 * sigma_2^{-1} -> [[1, 1], [0, 1]] * [[1, 0], [1, 1]] = [[2, 1], [1, 1]],
//         eigenvalues = (3 +- sqrt(5)) / 2 = phi^2, phi^{-2} => h_top = ln(phi^2) = 2 ln(phi)!
inline BraidActionReport audit_braid_action(const std::vector<int>& word, double kauffman_A = 1.25) {
  if (!(kauffman_A > 0.0)) throw std::invalid_argument("audit_braid_action: kauffman_A must be > 0");
  const double delta = -(kauffman_A * kauffman_A + 1.0 / (kauffman_A * kauffman_A));
  const Mat I = {{1.0, 0.0}, {0.0, 1.0}};
  const Mat U1 = {{delta, 1.0}, {0.0, 0.0}};
  const Mat U2 = {{0.0, 0.0}, {1.0, delta}};

  auto scale_add = [](double a, const Mat& A, double b, const Mat& B) {
    Mat C = {{0.0, 0.0}, {0.0, 0.0}};
    for (int i = 0; i < 2; ++i)
      for (int j = 0; j < 2; ++j) C[i][j] = a * A[i][j] + b * B[i][j];
    return C;
  };
  using ploke::sheaf_gauge::detail::frob_diff;
  using ploke::sheaf_gauge::detail::matmul;
  using ploke::sheaf_gauge::detail::trace;

  const Mat R1 = scale_add(kauffman_A, I, 1.0 / kauffman_A, U1);
  const Mat R1_inv = scale_add(1.0 / kauffman_A, I, kauffman_A, U1);
  const Mat R2 = scale_add(kauffman_A, I, 1.0 / kauffman_A, U2);
  const Mat R2_inv = scale_add(1.0 / kauffman_A, I, kauffman_A, U2);

  const Mat U1_sq = matmul(U1, U1);
  const Mat d_U1 = scale_add(delta, U1, 0.0, I);
  const Mat U121 = matmul(matmul(U1, U2), U1);
  const Mat R121 = matmul(matmul(R1, R2), R1);
  const Mat R212 = matmul(matmul(R2, R1), R2);

  auto eval_R = [&](const std::vector<int>& w) {
    Mat M = I;
    for (int g : w) {
      if (g == 1) M = matmul(M, R1);
      else if (g == -1) M = matmul(M, R1_inv);
      else if (g == 2) M = matmul(M, R2);
      else if (g == -2) M = matmul(M, R2_inv);
      else throw std::invalid_argument("audit_braid_action: generators must be +-1 or +-2");
    }
    return M;
  };

  const Mat M_fwd = eval_R(word);
  std::vector<int> rev(word.rbegin(), word.rend());
  const Mat M_rev = eval_R(rev);
  // Conjugate word by R1: R1 * M_fwd * R1_inv has identical trace!
  const Mat M_conj = matmul(matmul(R1, M_fwd), R1_inv);

  // Reduced homological SL(2, Z) matrix for exact pseudo-Anosov spectral radius & topological entropy.
  const Mat B1 = {{1.0, 1.0}, {0.0, 1.0}};
  const Mat B1_inv = {{1.0, -1.0}, {0.0, 1.0}};
  const Mat B2 = {{1.0, 0.0}, {-1.0, 1.0}};
  const Mat B2_inv = {{1.0, 0.0}, {1.0, 1.0}};
  Mat H = I;
  for (int g : word) {
    if (g == 1) H = matmul(H, B1);
    else if (g == -1) H = matmul(H, B1_inv);
    else if (g == 2) H = matmul(H, B2);
    else if (g == -2) H = matmul(H, B2_inv);
  }
  const double trH = trace(H);
  const double disc = trH * trH - 4.0;
  const double rho = (disc > 0.0) ? (0.5 * (std::fabs(trH) + std::sqrt(disc))) : 1.0;

  BraidActionReport rep;
  rep.delta = delta;
  rep.tl_relation_error = std::max(frob_diff(U1_sq, d_U1), frob_diff(U121, U1));
  rep.yang_baxter_error = frob_diff(R121, R212);
  rep.word_trace = trace(M_fwd);
  rep.conjugate_trace_diff = std::fabs(trace(M_fwd) - trace(M_conj));
  rep.reversed_commutator = frob_diff(M_fwd, M_rev);
  rep.topological_entropy = std::log(std::max(1.0, rho));
  return rep;
}

}  // namespace ploke::higher_gauge
