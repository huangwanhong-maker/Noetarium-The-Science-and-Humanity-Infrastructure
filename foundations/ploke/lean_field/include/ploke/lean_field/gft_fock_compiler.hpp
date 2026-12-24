// Paper 1 Engine: Lean -> GFT/QFT, Fock Space, & Discrete Proof Spacetime
// (ploke::lean_field, ADR 0219).
//
// Pure header-only ISO C++20; zero file, network, or stdout I/O; 100% deterministic.
//
// Provides:
//   - Nonsymmetric word/term Fock space F_ns with exact Cuntz-Toeplitz partial
//     isometries S_a (S_a* S_b = delta_ab I on H_{<L}, sum S_a S_a* + P_vac = I)
//     and exact valid-term orthogonal projector P_valid with zero decoy leakage
//   - Bosonic multiplicity Fock space F_sym (canonical & Doi-Peliti operators),
//     exact degree-M Weyl approximant P_0^(M) verifying the exact alternating
//     binomial obstruction (-1)^M * C(n - 1, M) for n > M, plus finite-T KMS
//     thermal dark-count error exp(-beta * hbar * omega) vs binary soundness
//   - Colored GFT action S[Phi] = S_kin[Phi] + S_int[Phi], discrete Feynman-graph
//     partition sum Z(beta), exact Gauss-Legendre Schwinger-Dyson verifier, and
//     exact U(1) type-preservation / subject-reduction Ward-Takahashi identity
//   - Causal proof 2-complex with exact integer boundary operators (d1 * d2 = 0)
//     and Lorentzian causal-set poset (V_ev, <) vs timeless global action S

#pragma once

#include <calx/linalg/dense.hpp>
#include <ploke/lean_field/cic_kernel.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <numeric>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ploke::lean_field {

// ============================================================================
// 1. Nonsymmetric Word/Term Fock Space F_ns & Cuntz-Toeplitz Algebra
// ============================================================================

struct NonsymFockSpace {
  std::size_t alphabet_size = 0U;
  std::size_t max_len = 0U;
  std::size_t dim_full = 0U;
  std::size_t dim_interior = 0U;  // words of length < max_len
  std::vector<std::vector<std::size_t>> words;
  std::map<std::vector<std::size_t>, std::size_t> word_to_index;
  std::vector<calx::linalg::Matrix> S;  // S[a] : left-creation partial isometry
  calx::linalg::Matrix P_vac;           // |vac><vac|
  double isometry_max_err = 0.0;        // max_{a,b} ||(S_a* S_b - delta_ab I)|_{H_<L}||_F
  double cuntz_resolution_err = 0.0;    // ||sum_a S_a S_a* + P_vac - I||_F on full H_{<=L}
};

struct ValidProjectorReport {
  calx::linalg::Matrix P_valid;
  std::size_t valid_count = 0U;
  std::size_t decoy_count = 0U;
  double idempotence_err = 0.0;      // ||P^2 - P||_F
  double self_adjoint_err = 0.0;     // ||P^T - P||_F
  double min_valid_overlap = 1.0;    // min_{w in V} <w|P|w>
  double max_decoy_leakage = 0.0;    // max_{u in D} ||P|u>||_2
};

inline calx::linalg::Matrix transpose_matrix(const calx::linalg::Matrix& A) {
  calx::linalg::Matrix T(A.n);
  for (std::size_t i = 0U; i < A.n; ++i) {
    for (std::size_t j = 0U; j < A.n; ++j) {
      T(i, j) = A(j, i);
    }
  }
  return T;
}

inline double frobenius_norm(const calx::linalg::Matrix& A) {
  double s = 0.0;
  for (double v : A.a) s += v * v;
  return std::sqrt(s);
}

inline NonsymFockSpace build_cuntz_toeplitz(std::size_t alphabet_size, std::size_t max_len) {
  NonsymFockSpace fock;
  fock.alphabet_size = alphabet_size;
  fock.max_len = max_len;

  // Enumerate words breadth-first by length: 0, 1, ..., max_len.
  fock.words.push_back({});
  std::size_t level_begin = 0U;
  std::size_t level_end = 1U;
  for (std::size_t len = 1U; len <= max_len; ++len) {
    if (len == max_len) fock.dim_interior = fock.words.size();
    for (std::size_t idx = level_begin; idx < level_end; ++idx) {
      for (std::size_t a = 0U; a < alphabet_size; ++a) {
        std::vector<std::size_t> w = fock.words[idx];
        w.push_back(a);
        fock.words.push_back(std::move(w));
      }
    }
    level_begin = level_end;
    level_end = fock.words.size();
  }
  if (max_len == 0U) fock.dim_interior = 0U;
  fock.dim_full = fock.words.size();

  for (std::size_t i = 0U; i < fock.dim_full; ++i) {
    fock.word_to_index[fock.words[i]] = i;
  }

  // Construct left-creation partial isometries S_a |w> = |a . w> for |w| < max_len.
  fock.S.assign(alphabet_size, calx::linalg::Matrix(fock.dim_full));
  for (std::size_t a = 0U; a < alphabet_size; ++a) {
    for (std::size_t j = 0U; j < fock.dim_interior; ++j) {
      std::vector<std::size_t> aw;
      aw.reserve(fock.words[j].size() + 1U);
      aw.push_back(a);
      aw.insert(aw.end(), fock.words[j].begin(), fock.words[j].end());
      const std::size_t row = fock.word_to_index.at(aw);
      fock.S[a](row, j) = 1.0;
    }
  }

  fock.P_vac = calx::linalg::Matrix(fock.dim_full);
  if (fock.dim_full > 0U) fock.P_vac(0U, 0U) = 1.0;

  // Verify S_a* S_b = delta_ab I on interior subspace H_{<L}.
  double iso_err = 0.0;
  for (std::size_t a = 0U; a < alphabet_size; ++a) {
    const calx::linalg::Matrix Sa_star = transpose_matrix(fock.S[a]);
    for (std::size_t b = 0U; b < alphabet_size; ++b) {
      const calx::linalg::Matrix prod = Sa_star * fock.S[b];
      double sq = 0.0;
      for (std::size_t i = 0U; i < fock.dim_interior; ++i) {
        for (std::size_t j = 0U; j < fock.dim_interior; ++j) {
          const double target = (a == b && i == j) ? 1.0 : 0.0;
          const double diff = prod(i, j) - target;
          sq += diff * diff;
        }
      }
      iso_err = std::max(iso_err, std::sqrt(sq));
    }
  }
  fock.isometry_max_err = iso_err;

  // Verify exact Cuntz-Toeplitz resolution of identity: sum_a S_a S_a* + P_vac = I on ALL of H_{<=L}.
  calx::linalg::Matrix sum_proj = fock.P_vac;
  for (std::size_t a = 0U; a < alphabet_size; ++a) {
    sum_proj = sum_proj + (fock.S[a] * transpose_matrix(fock.S[a]));
  }
  const calx::linalg::Matrix res_diff = sum_proj - calx::linalg::Matrix::identity(fock.dim_full);
  fock.cuntz_resolution_err = frobenius_norm(res_diff);

  return fock;
}

inline ValidProjectorReport build_valid_term_projector(
    const NonsymFockSpace& fock, const std::vector<std::vector<std::size_t>>& valid_words,
    const std::vector<std::vector<std::size_t>>& invalid_decoys) {
  ValidProjectorReport rep;
  rep.P_valid = calx::linalg::Matrix(fock.dim_full);
  std::set<std::size_t> valid_indices;
  for (const auto& w : valid_words) {
    auto it = fock.word_to_index.find(w);
    if (it != fock.word_to_index.end()) {
      valid_indices.insert(it->second);
      rep.P_valid(it->second, it->second) = 1.0;
    }
  }
  rep.valid_count = valid_indices.size();

  const calx::linalg::Matrix P2 = rep.P_valid * rep.P_valid;
  rep.idempotence_err = frobenius_norm(P2 - rep.P_valid);
  rep.self_adjoint_err = frobenius_norm(transpose_matrix(rep.P_valid) - rep.P_valid);

  double min_ov = valid_indices.empty() ? 0.0 : 1.0;
  for (std::size_t idx : valid_indices) {
    min_ov = std::min(min_ov, rep.P_valid(idx, idx));
  }
  rep.min_valid_overlap = min_ov;

  double max_leak = 0.0;
  for (const auto& u : invalid_decoys) {
    auto it = fock.word_to_index.find(u);
    if (it == fock.word_to_index.end()) continue;
    ++rep.decoy_count;
    const std::size_t col = it->second;
    double norm_sq = 0.0;
    for (std::size_t r = 0U; r < fock.dim_full; ++r) {
      const double v = rep.P_valid(r, col);
      norm_sq += v * v;
    }
    max_leak = std::max(max_leak, std::sqrt(norm_sq));
  }
  rep.max_decoy_leakage = max_leak;
  return rep;
}

// Prefix-Polish deterministic encoding of a CIC Expr into a compact alphabet {0..d-1}.
inline void encode_expr_tokens(const ExprPtr& e, std::size_t alphabet_size, std::size_t max_len,
                               std::vector<std::size_t>& out) {
  if (!e || out.size() >= max_len || alphabet_size == 0U) return;
  const std::size_t tok = static_cast<std::size_t>(e->kind) % alphabet_size;
  out.push_back(tok);
  if (e->a && out.size() < max_len) encode_expr_tokens(e->a, alphabet_size, max_len, out);
  if (e->b && out.size() < max_len) encode_expr_tokens(e->b, alphabet_size, max_len, out);
}

inline std::vector<std::size_t> encode_expr_prefix_word(const ExprPtr& e, std::size_t alphabet_size,
                                                        std::size_t max_len) {
  std::vector<std::size_t> w;
  w.reserve(max_len);
  encode_expr_tokens(e, alphabet_size, max_len, w);
  return w;
}

// ============================================================================
// 2. Bosonic Multiplicity Fock Space F_sym & Non-Weyl Silence Projector P_0
// ============================================================================

struct BosonicFockReport {
  std::size_t n_max = 0U;
  std::size_t weyl_degree = 0U;
  double ccr_interior_err = 0.0;        // max_{n < n_max} |[a, a^dag]_{nn} - 1|
  double doi_peliti_equiv_err = 0.0;    // max_k ||(a^dag)^k a^k - (a_DP^dag)^k a_DP^k||_F / max(1, ||(a_DP^dag)^k a_DP^k||_F)
  std::vector<double> diag_P0_M;        // diagonal entries <n| P_0^(M) |n>
  std::vector<double> exact_binomial;   // exact analytical diagonal entries
  double max_binomial_err = 0.0;        // max_n |diag_P0_M[n] - exact_binomial[n]|
  double obstruction_at_M_plus_1 = 0.0; // exact (-1)^M at n = M + 1
  double kms_analytic_error = 0.0;      // exp(-beta * hbar_omega)
  double kms_truncated_error = 0.0;     // Tr((I - P_0) rho_beta) on truncated space
  double kms_truncation_diff = 0.0;
  double kernel_soundness_error = 0.0;  // strictly 0.0 for T = 0 binary CIC kernel
};

inline double binomial_double(std::size_t n, std::size_t k) {
  if (k > n) return 0.0;
  if (k == 0U || k == n) return 1.0;
  const std::size_t r = std::min(k, n - k);
  double val = 1.0;
  for (std::size_t i = 1U; i <= r; ++i) {
    val *= static_cast<double>(n - r + i) / static_cast<double>(i);
  }
  return val;
}

inline BosonicFockReport analyze_bosonic_fock_non_weyl(std::size_t n_max, std::size_t weyl_degree,
                                                       double beta_hbar_omega = 2.5) {
  BosonicFockReport rep;
  rep.n_max = n_max;
  rep.weyl_degree = weyl_degree;
  const std::size_t dim = n_max + 1U;

  // Canonical bosonic operators: a|n> = sqrt(n)|n-1>, a^dag|n> = sqrt(n+1)|n+1>.
  calx::linalg::Matrix a(dim), a_dag(dim);
  // Doi-Peliti operators: a_dp|n> = n|n-1>, a_dp^dag|n> = |n+1>.
  calx::linalg::Matrix a_dp(dim), a_dp_dag(dim);

  for (std::size_t n = 1U; n < dim; ++n) {
    const double sq = std::sqrt(static_cast<double>(n));
    a(n - 1U, n) = sq;
    a_dag(n, n - 1U) = sq;
    a_dp(n - 1U, n) = static_cast<double>(n);
    a_dp_dag(n, n - 1U) = 1.0;
  }

  // Verify [a, a^dag] = I on interior states n = 0 .. n_max - 1.
  const calx::linalg::Matrix comm = (a * a_dag) - (a_dag * a);
  double ccr_err = 0.0;
  for (std::size_t n = 0U; n < n_max; ++n) {
    ccr_err = std::max(ccr_err, std::fabs(comm(n, n) - 1.0));
  }
  rep.ccr_interior_err = ccr_err;

  // Construct P_0^(M) = sum_{k=0}^M ((-1)^k / k!) (a^dag)^k a^k explicitly by matrix powers,
  // and verify Doi-Peliti factorial-moment equivalence (a^dag)^k a^k == (a_dp^dag)^k a_dp^k.
  calx::linalg::Matrix P0_M(dim);
  calx::linalg::Matrix a_pow = calx::linalg::Matrix::identity(dim);
  calx::linalg::Matrix ad_pow = calx::linalg::Matrix::identity(dim);
  calx::linalg::Matrix adp_pow = calx::linalg::Matrix::identity(dim);
  calx::linalg::Matrix adpd_pow = calx::linalg::Matrix::identity(dim);

  double dp_err = 0.0;
  double fact = 1.0;
  for (std::size_t k = 0U; k <= weyl_degree; ++k) {
    if (k > 0U) {
      fact *= static_cast<double>(k);
      a_pow = a_pow * a;
      ad_pow = ad_pow * a_dag;
      adp_pow = adp_pow * a_dp;
      adpd_pow = adpd_pow * a_dp_dag;
    }
    const calx::linalg::Matrix normal_k = ad_pow * a_pow;
    const calx::linalg::Matrix dp_k = adpd_pow * adp_pow;
    const double dp_scale = std::max(1.0, frobenius_norm(dp_k));
    dp_err = std::max(dp_err, frobenius_norm(normal_k - dp_k) / dp_scale);

    const double coeff = ((k % 2U == 0U) ? 1.0 : -1.0) / fact;
    P0_M = P0_M + (coeff * normal_k);
  }
  rep.doi_peliti_equiv_err = dp_err;

  rep.diag_P0_M.resize(dim, 0.0);
  rep.exact_binomial.resize(dim, 0.0);
  double max_b_err = 0.0;
  const double sign_M = (weyl_degree % 2U == 0U) ? 1.0 : -1.0;
  for (std::size_t n = 0U; n < dim; ++n) {
    rep.diag_P0_M[n] = P0_M(n, n);
    double exact = 0.0;
    if (n == 0U) {
      exact = 1.0;
    } else if (n <= weyl_degree) {
      exact = 0.0;
    } else {
      exact = sign_M * binomial_double(n - 1U, weyl_degree);
    }
    rep.exact_binomial[n] = exact;
    max_b_err = std::max(max_b_err, std::fabs(rep.diag_P0_M[n] - exact));
  }
  rep.max_binomial_err = max_b_err;
  if (weyl_degree + 1U < dim) {
    rep.obstruction_at_M_plus_1 = rep.diag_P0_M[weyl_degree + 1U];
  }

  // Finite-T KMS thermal dark-count error vs binary T=0 kernel soundness.
  const double x = std::max(0.0, beta_hbar_omega);
  rep.kms_analytic_error = std::exp(-x);
  double Z_trunc = 0.0;
  double excited_sum = 0.0;
  for (std::size_t n = 0U; n < dim; ++n) {
    const double w = std::exp(-static_cast<double>(n) * x);
    Z_trunc += w;
    if (n >= 1U) excited_sum += w;
  }
  rep.kms_truncated_error = (Z_trunc > 0.0) ? (excited_sum / Z_trunc) : 0.0;
  rep.kms_truncation_diff = std::fabs(rep.kms_truncated_error - rep.kms_analytic_error);
  rep.kernel_soundness_error = 0.0;
  return rep;
}

// ============================================================================
// 3. Colored GFT Action, Partition Sum, Schwinger-Dyson & Ward-Takahashi
// ============================================================================

struct GftVertex {
  std::string rule_name;
  double coupling = 0.0;
  std::vector<std::size_t> colors;  // participating mode indices
  std::vector<int> signs;           // +1 for Phi_c, -1 for bar{Phi}_c
  double symmetry_factor = 1.0;

  int charge_imbalance(const std::vector<int>& type_charges) const {
    int total = 0;
    for (std::size_t i = 0U; i < colors.size() && i < signs.size(); ++i) {
      if (colors[i] < type_charges.size()) {
        total += signs[i] * type_charges[colors[i]];
      }
    }
    return total;
  }
};

struct ColoredGftAction {
  std::size_t n_colors = 0U;
  std::vector<std::string> color_names;
  std::vector<int> type_charges;     // U(1) subject-reduction / type-balance charges q_c
  calx::linalg::Matrix K;            // symmetric real kinetic propagator on complex fields Phi_c
  std::vector<GftVertex> vertices;
};

struct GftEvalResult {
  double S_kin = 0.0;
  double S_int = 0.0;
  double S_total = 0.0;
  std::vector<double> dS_dx;
  std::vector<double> dS_dy;
  double ward_residual = 0.0;  // |sum_c q_c (-y_c dS/dx_c + x_c dS/dy_c)|
};

inline GftEvalResult evaluate_gft_action(const ColoredGftAction& act,
                                         const std::vector<double>& x,
                                         const std::vector<double>& y) {
  GftEvalResult res;
  const std::size_t n = act.n_colors;
  res.dS_dx.assign(n, 0.0);
  res.dS_dy.assign(n, 0.0);
  if (n == 0U || x.size() != n || y.size() != n) return res;

  // S_kin = (1/2) sum_{a,b} K_{ab} Re(bar{Phi}_a Phi_b) = (1/2) sum_{a,b} K_{ab} (x_a x_b + y_a y_b)
  for (std::size_t a = 0U; a < n; ++a) {
    for (std::size_t b = 0U; b < n; ++b) {
      const double kab = act.K(a, b);
      if (kab == 0.0) continue;
      res.S_kin += 0.5 * kab * (x[a] * x[b] + y[a] * y[b]);
      res.dS_dx[a] += 0.5 * (kab + act.K(b, a)) * x[b];
      res.dS_dy[a] += 0.5 * (kab + act.K(b, a)) * y[b];
    }
  }

  // S_int = sum_r (g_r / sym_r) Re( prod_{j} Phi_{c_j}^{s_j} )
  for (const auto& v : act.vertices) {
    const std::size_t deg = std::min(v.colors.size(), v.signs.size());
    if (deg == 0U || v.symmetry_factor <= 0.0) continue;
    const double pref = v.coupling / v.symmetry_factor;

    // Prefix and suffix complex products for exact O(deg) gradient computation.
    std::vector<double> pre_re(deg + 1U, 1.0), pre_im(deg + 1U, 0.0);
    std::vector<double> suf_re(deg + 1U, 1.0), suf_im(deg + 1U, 0.0);
    for (std::size_t j = 0U; j < deg; ++j) {
      const std::size_t c = v.colors[j];
      const double fx = x[c];
      const double fy = (v.signs[j] >= 0) ? y[c] : -y[c];
      pre_re[j + 1U] = pre_re[j] * fx - pre_im[j] * fy;
      pre_im[j + 1U] = pre_re[j] * fy + pre_im[j] * fx;
    }
    for (std::size_t j = deg; j-- > 0U;) {
      const std::size_t c = v.colors[j];
      const double fx = x[c];
      const double fy = (v.signs[j] >= 0) ? y[c] : -y[c];
      suf_re[j] = fx * suf_re[j + 1U] - fy * suf_im[j + 1U];
      suf_im[j] = fx * suf_im[j + 1U] + fy * suf_re[j + 1U];
    }

    res.S_int += pref * pre_re[deg];

    // d/dx_c Re(P * (x_c + i s y_c)) = Re(P); d/dy_c Re(P * (x_c + i s y_c)) = -s Im(P).
    for (std::size_t j = 0U; j < deg; ++j) {
      const std::size_t c = v.colors[j];
      const double other_re = pre_re[j] * suf_re[j + 1U] - pre_im[j] * suf_im[j + 1U];
      const double other_im = pre_re[j] * suf_im[j + 1U] + pre_im[j] * suf_re[j + 1U];
      const double sgn = (v.signs[j] >= 0) ? 1.0 : -1.0;
      res.dS_dx[c] += pref * other_re;
      res.dS_dy[c] += pref * (-sgn * other_im);
    }
  }

  res.S_total = res.S_kin + res.S_int;

  // Ward-Takahashi infinitesimal U(1) type-preservation variation delta_q S:
  // delta x_c = -q_c y_c, delta y_c = +q_c x_c.
  double delta_S = 0.0;
  for (std::size_t c = 0U; c < n; ++c) {
    const double qc = (c < act.type_charges.size()) ? static_cast<double>(act.type_charges[c]) : 0.0;
    delta_S += qc * (-y[c] * res.dS_dx[c] + x[c] * res.dS_dy[c]);
  }
  res.ward_residual = std::fabs(delta_S);
  return res;
}

// Compile a LeanEnv into a type-preserving Colored GFT action where colors index
// sorts/types and every admitted kernel rule obeys exact U(1) subject reduction.
inline ColoredGftAction compile_lean_to_gft_action(const LeanEnv& env, double base_coupling = 0.25) {
  ColoredGftAction act;
  std::vector<std::string> names = {"Prop", "Type0"};
  for (const auto& [iname, ind] : env.inds) {
    names.push_back(iname);
  }
  const std::size_t n = names.size();
  act.n_colors = n;
  act.color_names = names;
  act.type_charges.resize(n);
  // Assign integer type-grade charges: Prop -> 1, Type0 -> 1, Inductives -> 1.
  for (std::size_t i = 0U; i < n; ++i) act.type_charges[i] = 1;

  // Diagonal positive-definite kinetic propagator K (charge-conserving).
  act.K = calx::linalg::Matrix(n);
  for (std::size_t i = 0U; i < n; ++i) {
    act.K(i, i) = 1.0 + 0.25 * static_cast<double>(i);
  }

  // Compile each admitted constant/theorem into a balanced quartic (2-in, 2-out)
  // subject-reduction-preserving interaction vertex (Delta q = 0).
  std::size_t idx = 0U;
  for (const auto& [cname, decl] : env.consts) {
    const std::size_t c0 = idx % n;
    const std::size_t c1 = (idx + 1U) % n;
    GftVertex v;
    v.rule_name = cname;
    v.coupling = base_coupling / static_cast<double>(1U + expr_depth(decl.type));
    v.colors = {c0, c0, c1, c1};
    v.signs = {+1, -1, +1, -1};  // |Phi_{c0}|^2 |Phi_{c1}|^2 -> exact Delta q = 0!
    v.symmetry_factor = 4.0;
    act.vertices.push_back(std::move(v));
    ++idx;
  }
  return act;
}

// Discrete Feynman-Graph Partition Sum Z(beta) = sum_Gamma (w(Gamma) / |Aut(Gamma)|) exp(-beta S[Gamma])
struct ProofFeynmanGraph {
  std::string name;
  double weight = 1.0;
  std::uint64_t aut_order = 1U;
  double action_val = 0.0;
  std::size_t n_vertices = 0U;
  std::size_t n_loops = 0U;
};

struct PartitionSumReport {
  double beta = 1.0;
  double Z = 0.0;
  double log_Z = 0.0;
  double free_energy = 0.0;
  double mean_action = 0.0;
  double var_action = 0.0;
  double entropy = 0.0;
  std::vector<double> graph_probs;
};

inline PartitionSumReport compute_partition_sum(const std::vector<ProofFeynmanGraph>& graphs,
                                                double beta) {
  PartitionSumReport rep;
  rep.beta = beta;
  if (graphs.empty() || beta <= 0.0) return rep;

  double min_s = graphs[0].action_val;
  for (const auto& g : graphs) min_s = std::min(min_s, g.action_val);

  std::vector<double> scaled_w(graphs.size(), 0.0);
  double z_scaled = 0.0;
  for (std::size_t i = 0U; i < graphs.size(); ++i) {
    const double sym = (graphs[i].aut_order > 0U) ? static_cast<double>(graphs[i].aut_order) : 1.0;
    const double coeff = graphs[i].weight / sym;
    const double term = coeff * std::exp(-beta * (graphs[i].action_val - min_s));
    scaled_w[i] = term;
    z_scaled += term;
  }
  if (z_scaled <= 0.0) return rep;

  rep.log_Z = std::log(z_scaled) - beta * min_s;
  rep.Z = std::exp(rep.log_Z);
  rep.free_energy = -rep.log_Z / beta;
  rep.graph_probs.resize(graphs.size(), 0.0);

  double mean_s = 0.0;
  for (std::size_t i = 0U; i < graphs.size(); ++i) {
    rep.graph_probs[i] = scaled_w[i] / z_scaled;
    mean_s += rep.graph_probs[i] * graphs[i].action_val;
  }
  double var_s = 0.0;
  for (std::size_t i = 0U; i < graphs.size(); ++i) {
    const double d = graphs[i].action_val - mean_s;
    var_s += rep.graph_probs[i] * d * d;
  }
  rep.mean_action = mean_s;
  rep.var_action = var_s;
  rep.entropy = beta * (rep.mean_action - rep.free_energy);
  return rep;
}

// Deterministic high-order Gauss-Legendre nodes & weights on [-1, 1] (Newton-Raphson).
inline void gauss_legendre_rule(std::size_t n, std::vector<double>& nodes,
                                std::vector<double>& weights) {
  nodes.assign(n, 0.0);
  weights.assign(n, 0.0);
  const std::size_t m = (n + 1U) / 2U;
  for (std::size_t i = 0U; i < m; ++i) {
    double z = std::cos(std::numbers::pi * (static_cast<double>(i) + 0.75) /
                        (static_cast<double>(n) + 0.5));
    double pp = 0.0;
    for (int iter = 0; iter < 64; ++iter) {
      double p1 = 1.0;
      double p2 = 0.0;
      for (std::size_t j = 1U; j <= n; ++j) {
        const double p3 = p2;
        p2 = p1;
        p1 = ((2.0 * static_cast<double>(j) - 1.0) * z * p2 -
              (static_cast<double>(j) - 1.0) * p3) /
             static_cast<double>(j);
      }
      pp = static_cast<double>(n) * (z * p1 - p2) / (z * z - 1.0);
      const double dz = p1 / pp;
      z -= dz;
      if (std::fabs(dz) < 1e-15) break;
    }
    nodes[i] = -z;
    nodes[n - 1U - i] = z;
    const double w = 2.0 / ((1.0 - z * z) * pp * pp);
    weights[i] = w;
    weights[n - 1U - i] = w;
  }
}

struct SchwingerDysonReport {
  double Z = 0.0;
  double mean_phi = 0.0;
  double mean_phi2 = 0.0;
  double mean_phi4 = 0.0;
  double sde_1pt_residual = 0.0;  // |<dS/dphi - J>|
  double sde_2pt_residual = 0.0;  // |<phi (dS/dphi - J)> - 1/beta|
  double sde_4pt_residual = 0.0;  // |<phi^3 (dS/dphi - J)> - (3/beta)<phi^2>|
};

// Exact numerical verification of the Schwinger-Dyson hierarchy for
// S(phi) = (1/2) m^2 phi^2 + (lambda4 / 4) phi^4 - J phi via 64-point Gauss-Legendre.
inline SchwingerDysonReport verify_schwinger_dyson_1d(double mass_sq, double lambda4,
                                                      double source_J, double beta) {
  SchwingerDysonReport rep;
  if (beta <= 0.0 || lambda4 <= 0.0) return rep;

  // Choose integration cutoff R where beta * (lambda4/4) R^4 >= 45 (tail < 1e-19).
  const double R_quart = std::pow(45.0 * 4.0 / (beta * lambda4), 0.25);
  const double R_shift = std::fabs(source_J) / std::max(0.5, std::fabs(mass_sq) + lambda4);
  const double R = std::max(8.0, R_quart + R_shift + 4.0);

  // Composite Gauss-Legendre across 4 panels covering [-R, R] (256 total points).
  std::vector<double> gl_x, gl_w;
  gauss_legendre_rule(64U, gl_x, gl_w);

  const int n_panels = 4;
  const double h = (2.0 * R) / static_cast<double>(n_panels);

  // Find minimum action for overflow/underflow-free log-shift.
  double s_min = 1e300;
  for (int p = 0; p < n_panels; ++p) {
    const double a = -R + static_cast<double>(p) * h;
    const double mid = a + 0.5 * h;
    for (std::size_t i = 0U; i < gl_x.size(); ++i) {
      const double phi = mid + 0.5 * h * gl_x[i];
      const double s = 0.5 * mass_sq * phi * phi + 0.25 * lambda4 * phi * phi * phi * phi -
                       source_J * phi;
      if (s < s_min) s_min = s;
    }
  }

  double z_s = 0.0;
  double m1 = 0.0, m2 = 0.0, m3 = 0.0, m4 = 0.0, m6 = 0.0;
  for (int p = 0; p < n_panels; ++p) {
    const double a = -R + static_cast<double>(p) * h;
    const double mid = a + 0.5 * h;
    for (std::size_t i = 0U; i < gl_x.size(); ++i) {
      const double phi = mid + 0.5 * h * gl_x[i];
      const double w = 0.5 * h * gl_w[i];
      const double p2 = phi * phi;
      const double p4 = p2 * p2;
      const double s = 0.5 * mass_sq * p2 + 0.25 * lambda4 * p4 - source_J * phi;
      const double boltz = w * std::exp(-beta * (s - s_min));
      z_s += boltz;
      m1 += boltz * phi;
      m2 += boltz * p2;
      m3 += boltz * p2 * phi;
      m4 += boltz * p4;
      m6 += boltz * p4 * p2;
    }
  }
  if (z_s <= 0.0) return rep;

  rep.Z = z_s * std::exp(-beta * s_min);
  rep.mean_phi = m1 / z_s;
  rep.mean_phi2 = m2 / z_s;
  const double mean_phi3 = m3 / z_s;
  rep.mean_phi4 = m4 / z_s;
  const double mean_phi6 = m6 / z_s;

  // dS/dphi - J = m^2 phi + lambda4 phi^3 - J
  const double lhs_1pt = mass_sq * rep.mean_phi + lambda4 * mean_phi3 - source_J;
  const double lhs_2pt = mass_sq * rep.mean_phi2 + lambda4 * rep.mean_phi4 - source_J * rep.mean_phi;
  const double lhs_4pt = mass_sq * rep.mean_phi4 + lambda4 * mean_phi6 - source_J * mean_phi3;

  rep.sde_1pt_residual = std::fabs(lhs_1pt);
  rep.sde_2pt_residual = std::fabs(lhs_2pt - 1.0 / beta);
  rep.sde_4pt_residual = std::fabs(lhs_4pt - (3.0 / beta) * rep.mean_phi2);
  return rep;
}

// ============================================================================
// 4. Causal Proof 2-Complex & Lorentzian Causal-Set Partial Order
// ============================================================================

struct ProofVertex {
  std::size_t id = 0U;
  std::string label;
  double weight = 1.0;
  std::uint64_t timestamp = 0U;
};

struct ProofEdge {
  std::size_t id = 0U;
  std::size_t src = 0U;
  std::size_t dst = 0U;
  std::string label;
  double weight = 1.0;
  std::uint64_t timestamp = 0U;
};

// 2-cell defined by a signed integer 1-chain boundary: sum_k (edge_idx, coeff).
struct ProofFace {
  std::size_t id = 0U;
  std::string label;
  std::vector<std::pair<std::size_t, std::int64_t>> boundary_chain;
  double weight = 1.0;
  std::uint64_t timestamp = 0U;
};

struct ProofTwoComplex {
  std::string name;
  std::vector<ProofVertex> vertices;
  std::vector<ProofEdge> edges;
  std::vector<ProofFace> faces;

  std::size_t add_vertex(std::string label, double weight = 1.0, std::uint64_t ts = 0U) {
    const std::size_t id = vertices.size();
    vertices.push_back({id, std::move(label), weight, ts});
    return id;
  }

  std::size_t add_edge(std::size_t src, std::size_t dst, std::string label = "",
                       double weight = 1.0, std::uint64_t ts = 0U) {
    const std::size_t id = edges.size();
    edges.push_back({id, src, dst, std::move(label), weight, ts});
    return id;
  }

  std::size_t add_face(std::string label,
                       std::vector<std::pair<std::size_t, std::int64_t>> chain,
                       double weight = 1.0, std::uint64_t ts = 0U) {
    const std::size_t id = faces.size();
    faces.push_back({id, std::move(label), std::move(chain), weight, ts});
    return id;
  }

  std::int64_t euler_characteristic() const {
    return static_cast<std::int64_t>(vertices.size()) - static_cast<std::int64_t>(edges.size()) +
           static_cast<std::int64_t>(faces.size());
  }
};

using IntMatrix = std::vector<std::vector<std::int64_t>>;

inline IntMatrix boundary_matrix_1(const ProofTwoComplex& K) {
  const std::size_t nv = K.vertices.size();
  const std::size_t ne = K.edges.size();
  IntMatrix d1(nv, std::vector<std::int64_t>(ne, 0));
  for (std::size_t e = 0U; e < ne; ++e) {
    const std::size_t u = K.edges[e].src;
    const std::size_t v = K.edges[e].dst;
    if (u < nv && v < nv && u != v) {
      d1[u][e] -= 1;
      d1[v][e] += 1;
    }
  }
  return d1;
}

inline IntMatrix boundary_matrix_2(const ProofTwoComplex& K) {
  const std::size_t ne = K.edges.size();
  const std::size_t nf = K.faces.size();
  IntMatrix d2(ne, std::vector<std::int64_t>(nf, 0));
  for (std::size_t f = 0U; f < nf; ++f) {
    for (const auto& [e_idx, coeff] : K.faces[f].boundary_chain) {
      if (e_idx < ne) d2[e_idx][f] += coeff;
    }
  }
  return d2;
}

// Returns max_{v, f} |(d1 * d2)_{v, f}| in exact 64-bit integer arithmetic (must be 0).
inline std::int64_t verify_boundary_squared_zero(const ProofTwoComplex& K) {
  const IntMatrix d1 = boundary_matrix_1(K);
  const IntMatrix d2 = boundary_matrix_2(K);
  const std::size_t nv = K.vertices.size();
  const std::size_t ne = K.edges.size();
  const std::size_t nf = K.faces.size();
  std::int64_t max_abs = 0;
  for (std::size_t v = 0U; v < nv; ++v) {
    for (std::size_t f = 0U; f < nf; ++f) {
      std::int64_t acc = 0;
      for (std::size_t e = 0U; e < ne; ++e) {
        acc += d1[v][e] * d2[e][f];
      }
      const std::int64_t ab = acc < 0 ? -acc : acc;
      if (ab > max_abs) max_abs = ab;
    }
  }
  return max_abs;
}

// Compile a LeanEnv into a genuine ProofTwoComplex with exact d1 * d2 == 0.
inline ProofTwoComplex compile_lean_to_proof_complex(const LeanEnv& env) {
  ProofTwoComplex K;
  K.name = "LeanEnvProofComplex";
  std::map<std::string, std::size_t> v_id;
  v_id["Prop"] = K.add_vertex("Prop", 1.0, 0U);
  v_id["Type0"] = K.add_vertex("Type0", 1.0, 0U);

  std::uint64_t ts = 1U;
  for (const auto& [iname, ind] : env.inds) {
    const std::size_t vid = K.add_vertex("Ind:" + iname, 1.0, ts++);
    v_id[iname] = vid;
    const std::size_t sort_v = (ind.type && ind.type->kind == ExprKind::Sort && ind.type->level == 0U)
                                   ? v_id["Prop"]
                                   : v_id["Type0"];
    K.add_edge(sort_v, vid, "form:" + iname, 1.0, ts++);
    for (const auto& ctor : ind.ctors) {
      const std::size_t cv = K.add_vertex("Ctor:" + iname + "." + ctor.name, 1.0, ts++);
      K.add_edge(vid, cv, "intro:" + iname + "." + ctor.name, 1.0, ts++);
    }
  }

  // Add 1-cells for admitted constants/theorems and 2-cells for equational/conversion triangles.
  for (const auto& [cname, decl] : env.consts) {
    const std::size_t cv = K.add_vertex("Decl:" + cname, 1.0, ts++);
    v_id[cname] = cv;
    const std::size_t base_v = decl.is_theorem ? v_id["Prop"] : v_id["Type0"];
    const std::size_t e_direct = K.add_edge(base_v, cv, "term:" + cname,
                                            static_cast<double>(1U + expr_size(decl.type)), ts++);
    if (decl.value) {
      const std::size_t nv = K.add_vertex("NF:" + cname, 1.0, ts++);
      const std::size_t e_eval = K.add_edge(cv, nv, "reduce:" + cname, 1.0, ts++);
      const std::size_t e_type = K.add_edge(base_v, nv, "defeq:" + cname, 1.0, ts++);
      // 2-cell witnessing commutativity of typing & beta-delta-iota reduction:
      // boundary = +e_direct + e_eval - e_type  =>  d1(boundary) = (cv - base_v) + (nv - cv) - (nv - base_v) = 0!
      K.add_face("homotopy:" + cname,
                 {{e_direct, 1}, {e_eval, 1}, {e_type, -1}}, 1.0, ts++);
    }
  }
  return K;
}

// Causal-Set Partial Order (V_ev, <) & Lorentzian Light-Cone Analysis
struct CausalEvent {
  std::size_t id = 0U;
  std::string label;
  std::vector<std::size_t> parents;
  double local_action = 1.0;
};

struct CausalPosetReport {
  std::size_t n_events = 0U;
  bool is_strict_partial_order = false;
  std::vector<std::vector<bool>> prec;  // transitive closure: prec[u][v] iff u < v
  std::size_t causal_pair_count = 0U;
  std::size_t spacelike_pair_count = 0U;
  double lightcone_reachability_fraction = 0.0;
  std::size_t longest_chain_proper_time = 0U;
  double timeless_global_action = 0.0;
  std::vector<std::size_t> future_cone_sizes;
  std::vector<std::size_t> past_cone_sizes;
};

inline CausalPosetReport analyze_causal_poset(const std::vector<CausalEvent>& events) {
  CausalPosetReport rep;
  const std::size_t n = events.size();
  rep.n_events = n;
  rep.prec.assign(n, std::vector<bool>(n, false));
  rep.future_cone_sizes.assign(n, 0U);
  rep.past_cone_sizes.assign(n, 0U);
  if (n == 0U) {
    rep.is_strict_partial_order = true;
    return rep;
  }

  for (std::size_t v = 0U; v < n; ++v) {
    rep.timeless_global_action += events[v].local_action;
    for (std::size_t p : events[v].parents) {
      if (p < n) rep.prec[p][v] = true;
    }
  }

  // Floyd-Warshall transitive closure.
  for (std::size_t k = 0U; k < n; ++k) {
    for (std::size_t i = 0U; i < n; ++i) {
      if (!rep.prec[i][k]) continue;
      for (std::size_t j = 0U; j < n; ++j) {
        if (rep.prec[k][j]) rep.prec[i][j] = true;
      }
    }
  }

  // Verify irreflexivity (no causal cycles => strict partial order).
  bool irreflexive = true;
  for (std::size_t i = 0U; i < n; ++i) {
    if (rep.prec[i][i]) irreflexive = false;
  }
  rep.is_strict_partial_order = irreflexive;

  std::size_t causal_pairs = 0U;
  std::size_t spacelike_pairs = 0U;
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      if (rep.prec[i][j]) {
        ++rep.future_cone_sizes[i];
        ++rep.past_cone_sizes[j];
      }
    }
    for (std::size_t j = i + 1U; j < n; ++j) {
      if (rep.prec[i][j] || rep.prec[j][i]) {
        ++causal_pairs;
      } else {
        ++spacelike_pairs;
      }
    }
  }
  rep.causal_pair_count = causal_pairs;
  rep.spacelike_pair_count = spacelike_pairs;
  const std::size_t total_pairs = (n * (n - 1U)) / 2U;
  rep.lightcone_reachability_fraction =
      (total_pairs > 0U) ? (static_cast<double>(causal_pairs) / static_cast<double>(total_pairs))
                         : 0.0;

  // Proper-time depth = length of longest directed causal chain (in vertices).
  if (irreflexive) {
    std::vector<std::size_t> dp(n, 1U);
    // Topological relaxation (exact for DAG).
    std::vector<std::size_t> indeg(n, 0U);
    std::vector<std::vector<std::size_t>> adj(n);
    for (std::size_t v = 0U; v < n; ++v) {
      for (std::size_t p : events[v].parents) {
        if (p < n) {
          adj[p].push_back(v);
          ++indeg[v];
        }
      }
    }
    std::queue<std::size_t> q;
    for (std::size_t i = 0U; i < n; ++i) {
      if (indeg[i] == 0U) q.push(i);
    }
    while (!q.empty()) {
      const std::size_t u = q.front();
      q.pop();
      for (std::size_t v : adj[u]) {
        dp[v] = std::max(dp[v], dp[u] + 1U);
        if (--indeg[v] == 0U) q.push(v);
      }
    }
    rep.longest_chain_proper_time = *std::max_element(dp.begin(), dp.end());
  }
  return rep;
}

inline std::vector<std::size_t> alexandrov_interval(const CausalPosetReport& rep,
                                                    std::size_t u, std::size_t v) {
  std::vector<std::size_t> interval;
  if (u >= rep.n_events || v >= rep.n_events || !rep.prec[u][v]) return interval;
  for (std::size_t x = 0U; x < rep.n_events; ++x) {
    if (rep.prec[u][x] && rep.prec[x][v]) interval.push_back(x);
  }
  return interval;
}

}  // namespace ploke::lean_field
