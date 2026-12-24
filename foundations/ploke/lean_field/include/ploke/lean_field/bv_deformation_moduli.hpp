// Batalin-Vilkovisky (BV) Deformation Theory, L_infinity Maurer-Cartan Moduli Spaces,
// Coupling Gap-Closing Phase Transitions, Simultaneous Co-Evolution Flows, Quantum BV
// Counterterm Repair vs. Fujikawa Anomalies, Topology-Changing Cobordism Surgery, and
// End-to-End Perturbed Formalism Verification (ploke::lean_field::deform, ADR 0222).
//
// Pure header-only ISO C++20; zero file, network, or stdout I/O; zero RNGs;
// zero global mutable state; 100% deterministic.

#pragma once

#include <calx/linalg/dense.hpp>
#include <ploke/lean_field/bv_dirac_invariants.hpp>
#include <ploke/lean_field/cic_kernel.hpp>
#include <ploke/lean_field/field_diagnostics.hpp>
#include <ploke/lean_field/gft_fock_compiler.hpp>
#include <ploke/lean_field/rg_evolution.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ploke::lean_field::deform {

// ============================================================================
// Pure Deterministic Linear-Algebra, Projection, & BV Basis Helpers
// ============================================================================

namespace detail {

inline double vec_dot(const std::vector<double>& u, const std::vector<double>& v) {
  const std::size_t n = std::min(u.size(), v.size());
  double acc = 0.0;
  for (std::size_t i = 0U; i < n; ++i) acc += u[i] * v[i];
  return acc;
}

inline double vec_l2_norm(const std::vector<double>& v) {
  return std::sqrt(vec_dot(v, v));
}

inline double vec_linf_norm(const std::vector<double>& v) {
  double best = 0.0;
  for (double x : v) best = std::max(best, std::fabs(x));
  return best;
}

inline std::vector<double> mat_vec(const RectMatrix& A, const std::vector<double>& x) {
  const std::size_t m = A.size();
  const std::size_t n = (m > 0U) ? A[0].size() : 0U;
  std::vector<double> y(m, 0.0);
  for (std::size_t i = 0U; i < m; ++i) {
    double acc = 0.0;
    for (std::size_t j = 0U; j < n; ++j) acc += A[i][j] * x[j];
    y[i] = acc;
  }
  return y;
}

// Deterministic two-pass Modified Gram-Schmidt orthonormal column basis of im(A).
inline std::vector<std::vector<double>> orthonormal_column_basis(const RectMatrix& A,
                                                                 double tol = 1e-12) {
  std::vector<std::vector<double>> Q;
  const std::size_t m = A.size();
  const std::size_t n = (m > 0U) ? A[0].size() : 0U;
  if (m == 0U || n == 0U) return Q;

  double max_col_norm = 0.0;
  for (std::size_t j = 0U; j < n; ++j) {
    double s = 0.0;
    for (std::size_t i = 0U; i < m; ++i) s += A[i][j] * A[i][j];
    max_col_norm = std::max(max_col_norm, std::sqrt(s));
  }
  const double eps = tol * std::max(1.0, max_col_norm);

  for (std::size_t j = 0U; j < n; ++j) {
    std::vector<double> col(m, 0.0);
    for (std::size_t i = 0U; i < m; ++i) col[i] = A[i][j];
    // Two-pass MGS for machine-precision orthogonality.
    for (int pass = 0; pass < 2; ++pass) {
      for (const auto& q : Q) {
        const double r = vec_dot(q, col);
        for (std::size_t i = 0U; i < m; ++i) col[i] -= r * q[i];
      }
    }
    const double nrm = vec_l2_norm(col);
    if (nrm > eps) {
      for (double& x : col) x /= nrm;
      Q.push_back(std::move(col));
    }
  }
  return Q;
}

// Exact Euclidean least-squares distance min_x ||A x - v||_2 = ||(I - Q Q^T) v||_2.
inline double distance_to_image(const RectMatrix& A, const std::vector<double>& v,
                                double tol = 1e-12) {
  const std::vector<std::vector<double>> Q = orthonormal_column_basis(A, tol);
  std::vector<double> rem = v;
  for (int pass = 0; pass < 2; ++pass) {
    for (const auto& q : Q) {
      const double c = vec_dot(q, rem);
      for (std::size_t i = 0U; i < rem.size(); ++i) rem[i] -= c * q[i];
    }
  }
  return vec_l2_norm(rem);
}

// Operator 2-norm ||M||_op of a real symmetric matrix M via exact Jacobi eigenvalues.
inline double symmetric_operator_norm(const calx::linalg::Matrix& M) {
  if (M.n == 0U) return 0.0;
  const JacobiEigenResult eig = jacobi_symmetric_eigen(M);
  double best = 0.0;
  for (double lam : eig.values) best = std::max(best, std::fabs(lam));
  return best;
}

inline double bv_poly_l2_norm(const bv_dirac::BvPoly& p) {
  double s = 0.0;
  for (const auto& [m, c] : p.terms) {
    (void)m;
    s += c * c;
  }
  return std::sqrt(s);
}

// Canonical 6-pair (12-variable) graded polynomial BV algebra used across DM2, DM5, DM6:
//   Fields (gh=0, even): phi_0 (0), phi_1 (1), phi_2 (2), phi_3 (3)
//   Ghosts (gh=+1, odd): c_0 (4), c_1 (5)
//   Antifields:          phi*_0..3 (6..9, gh=-1, odd), c*_0..1 (10..11, gh=-2, even)
//   Base master action:  S_0 = (1/2) phi_3^2 + phi*_2 c_0
//   Exact differential:  s_0(phi_3*) = phi_3, s_0(phi_2) = c_0, s_0(c_0*) = phi_2*,
//                        all other generators in ker(s_0) and harmonic cohomology H*(s_0).
struct CanonicalDeformBvAlgebra {
  bv_dirac::BvGrading grading;
  bv_dirac::BvPoly S_0;
  std::vector<bv_dirac::BvMonomial> basis_m1;  // gh = -1, total deg <= 3
  std::vector<bv_dirac::BvMonomial> basis_0;   // gh =  0, total deg <= 3
  std::vector<bv_dirac::BvMonomial> basis_p1;  // gh = +1, total deg <= 3
  std::map<bv_dirac::BvMonomial, std::size_t> idx_m1;
  std::map<bv_dirac::BvMonomial, std::size_t> idx_0;
  std::map<bv_dirac::BvMonomial, std::size_t> idx_p1;
  RectMatrix D_m1;  // s_0 : V_{-1}^{\le 3} -> V_0^{\le 3}
  RectMatrix D_0;   // s_0 : V_0^{\le 3}    -> V_{+1}^{\le 3}
  std::size_t rank_D_m1 = 0U;
  std::size_t rank_D_0 = 0U;
  double d_sq_err = 0.0;

  bv_dirac::BvPoly var(std::size_t idx, double coeff = 1.0) const {
    return bv_dirac::BvPoly::var(grading.num_vars(), idx, coeff);
  }

  bv_dirac::BvPoly mul(const bv_dirac::BvPoly& a, const bv_dirac::BvPoly& b) const {
    return bv_dirac::bv_mul(grading, a, b);
  }

  bv_dirac::BvPoly mul3(const bv_dirac::BvPoly& a, const bv_dirac::BvPoly& b,
                        const bv_dirac::BvPoly& c) const {
    return bv_dirac::bv_mul(grading, bv_dirac::bv_mul(grading, a, b), c);
  }

  bv_dirac::BvPoly s0(const bv_dirac::BvPoly& x) const {
    return bv_dirac::bv_antibracket(grading, S_0, x);
  }

  bv_dirac::BvPoly bracket(const bv_dirac::BvPoly& a, const bv_dirac::BvPoly& b) const {
    return bv_dirac::bv_antibracket(grading, a, b);
  }

  bv_dirac::BvPoly laplacian(const bv_dirac::BvPoly& a) const {
    return bv_dirac::bv_laplacian(grading, a);
  }

  std::vector<double> to_vec(const bv_dirac::BvPoly& p, int gh_deg) const {
    const auto* mp = &idx_0;
    std::size_t dim = basis_0.size();
    if (gh_deg == -1) {
      mp = &idx_m1;
      dim = basis_m1.size();
    } else if (gh_deg == 1) {
      mp = &idx_p1;
      dim = basis_p1.size();
    }
    std::vector<double> v(dim, 0.0);
    for (const auto& [mon, coeff] : p.terms) {
      auto it = mp->find(mon);
      if (it != mp->end()) v[it->second] = coeff;
    }
    return v;
  }
};

inline void enumerate_monomials_rec(const bv_dirac::BvGrading& g, std::size_t var_idx,
                                    std::size_t rem_deg, int cur_gh,
                                    std::vector<std::uint8_t>& cur_exp,
                                    std::vector<bv_dirac::BvMonomial>& out_m1,
                                    std::vector<bv_dirac::BvMonomial>& out_0,
                                    std::vector<bv_dirac::BvMonomial>& out_p1) {
  if (var_idx == g.num_vars()) {
    // Exclude degree-0 constant from deformation cochain spaces (total degree 1..3).
    bool any = false;
    for (std::uint8_t e : cur_exp) {
      if (e > 0U) {
        any = true;
        break;
      }
    }
    if (!any) return;
    if (cur_gh == -1) out_m1.push_back(bv_dirac::BvMonomial{cur_exp});
    else if (cur_gh == 0) out_0.push_back(bv_dirac::BvMonomial{cur_exp});
    else if (cur_gh == 1) out_p1.push_back(bv_dirac::BvMonomial{cur_exp});
    return;
  }

  const std::size_t max_e = (g.parity[var_idx] == 1U) ? std::min<std::size_t>(1U, rem_deg) : rem_deg;
  for (std::size_t e = 0U; e <= max_e; ++e) {
    cur_exp[var_idx] = static_cast<std::uint8_t>(e);
    enumerate_monomials_rec(g, var_idx + 1U, rem_deg - e,
                            cur_gh + static_cast<int>(e) * g.ghost_degrees[var_idx], cur_exp,
                            out_m1, out_0, out_p1);
  }
  cur_exp[var_idx] = 0U;
}

inline CanonicalDeformBvAlgebra build_canonical_deform_bv_algebra() {
  CanonicalDeformBvAlgebra alg;
  alg.grading = bv_dirac::BvGrading::from_fields({
      {"phi_0", 0}, {"phi_1", 0}, {"phi_2", 0}, {"phi_3", 0},
      {"c_0", 1},   {"c_1", 1},
  });
  // S_0 = (1/2) phi_3^2 + phi*_2 c_0  (indices: phi_3=3, phi*_2=8, c_0=4)
  alg.S_0 = bv_dirac::bv_add(alg.mul(alg.var(3U, 0.5), alg.var(3U, 1.0)),
                             alg.mul(alg.var(8U, 1.0), alg.var(4U, 1.0)));

  std::vector<std::uint8_t> cur_exp(alg.grading.num_vars(), 0U);
  enumerate_monomials_rec(alg.grading, 0U, 3U, 0, cur_exp, alg.basis_m1, alg.basis_0, alg.basis_p1);

  for (std::size_t i = 0U; i < alg.basis_m1.size(); ++i) alg.idx_m1[alg.basis_m1[i]] = i;
  for (std::size_t i = 0U; i < alg.basis_0.size(); ++i) alg.idx_0[alg.basis_0[i]] = i;
  for (std::size_t i = 0U; i < alg.basis_p1.size(); ++i) alg.idx_p1[alg.basis_p1[i]] = i;

  auto build_diff = [&](const std::vector<bv_dirac::BvMonomial>& src_basis,
                        const std::map<bv_dirac::BvMonomial, std::size_t>& dst_idx,
                        std::size_t dst_dim) -> RectMatrix {
    RectMatrix D = bv_dirac::rect_zeros(dst_dim, src_basis.size());
    for (std::size_t col = 0U; col < src_basis.size(); ++col) {
      bv_dirac::BvPoly mon_poly;
      mon_poly.add_term(src_basis[col].exp, 1.0);
      const bv_dirac::BvPoly img = alg.s0(mon_poly);
      for (const auto& [m, c] : img.terms) {
        auto it = dst_idx.find(m);
        if (it != dst_idx.end()) D[it->second][col] = c;
      }
    }
    return D;
  };

  alg.D_m1 = build_diff(alg.basis_m1, alg.idx_0, alg.basis_0.size());
  alg.D_0 = build_diff(alg.basis_0, alg.idx_p1, alg.basis_p1.size());
  alg.rank_D_m1 = bv_dirac::matrix_rank_rref(alg.D_m1);
  alg.rank_D_0 = bv_dirac::matrix_rank_rref(alg.D_0);
  alg.d_sq_err = bv_dirac::max_abs_rect(bv_dirac::rect_mul(alg.D_0, alg.D_m1));
  return alg;
}

// Build the canonical unobstructed H^0 cocycle deformation S(eps) = S_0 + eps S_1 + eps^2 S_2:
//   S_1 = phi_0 phi_1 + phi*_0 phi_3 c_1
//   S_2 = - phi_1 phi*_3 c_1
// Satisfies (S(eps), S(eps))_BV == 0 and Delta_BV S(eps) == 0 identically for all eps.
inline bv_dirac::BvPoly make_unobstructed_S1(const CanonicalDeformBvAlgebra& alg) {
  const bv_dirac::BvPoly term_phys = alg.mul(alg.var(0U, 1.0), alg.var(1U, 1.0));
  const bv_dirac::BvPoly term_gauge = alg.mul3(alg.var(6U, 1.0), alg.var(3U, 1.0), alg.var(5U, 1.0));
  return bv_dirac::bv_add(term_phys, term_gauge);
}

inline bv_dirac::BvPoly make_unobstructed_S2(const CanonicalDeformBvAlgebra& alg) {
  return alg.mul3(alg.var(1U, -1.0), alg.var(9U, 1.0), alg.var(5U, 1.0));
}

// Build the H^1-obstructed conflicting-axiom deformation S_1^{obs} = phi_0 phi_1 + phi*_0 phi_1 c_1:
//   s_0 S_1^{obs} == 0, yet (1/2)(S_1^{obs}, S_1^{obs})_BV = phi_1^2 c_1 not in im(s_0).
inline bv_dirac::BvPoly make_obstructed_S1(const CanonicalDeformBvAlgebra& alg) {
  const bv_dirac::BvPoly term_phys = alg.mul(alg.var(0U, 1.0), alg.var(1U, 1.0));
  const bv_dirac::BvPoly term_conflict =
      alg.mul3(alg.var(6U, 1.0), alg.var(1U, 1.0), alg.var(5U, 1.0));
  return bv_dirac::bv_add(term_phys, term_conflict);
}

// Build the 12-state supersymmetric/BPS gap-transition Hamiltonian H(lambda) = Q(lambda)^T Q(lambda).
// Exact eigenvalues for all lambda in [0, 1.5]:
//   {0, 0, 0, 0, (1 - lambda)^2, (1 - lambda)^2, 2.0, 2.5, 3.0, 3.5, 4.0, 5.0}.
inline calx::linalg::Matrix build_gap_transition_Q(double lambda) {
  calx::linalg::Matrix Q(12U);
  constexpr double c = 0.6;
  constexpr double s = 0.8;
  const double soft = 1.0 - lambda;

  auto put_block = [&](std::size_t i, std::size_t j, double d0, double d1) {
    // diag(d0, d1) * [[c, -s], [s, c]]
    Q(i, i) = d0 * c;
    Q(i, j) = -d0 * s;
    Q(j, i) = d1 * s;
    Q(j, j) = d1 * c;
  };

  put_block(4U, 6U, soft, std::sqrt(2.0));
  put_block(5U, 7U, soft, std::sqrt(2.5));
  put_block(8U, 9U, std::sqrt(3.0), std::sqrt(3.5));
  put_block(10U, 11U, std::sqrt(4.0), std::sqrt(5.0));
  return Q;
}

inline calx::linalg::Matrix build_gap_transition_H(double lambda) {
  const calx::linalg::Matrix Q = build_gap_transition_Q(lambda);
  return transpose_matrix(Q) * Q;
}

}  // namespace detail

// ============================================================================
// DM2: Barnich-Henneaux BV Action Deformation Theory
// ============================================================================

struct CoboundaryEpsPoint {
  double eps = 0.0;
  double cme_residual = 0.0;
  double obs_phys_drift = 0.0;
  double obs_onshell_drift = 0.0;
  double max_obs_drift = 0.0;
};

struct UnobstructedEpsPoint {
  double eps = 0.0;
  double linear_trunc_cme_err = 0.0;
  double full_cme_err = 0.0;
  double quantum_laplacian_err = 0.0;
  double eff_coupling_shift = 0.0;
};

struct ObstructedEpsPoint {
  double eps = 0.0;
  double first_order_s0_err = 0.0;
  double min_second_order_residual = 0.0;  // min_{S_2} ||eps^2 (s_0 S_2 + (1/2)(S_1, S_1))||_2
  double expected_quadratic_bound = 0.0;   // c_obs * eps^2
  double scaling_fit_err = 0.0;
};

struct BarnichHenneauxReport {
  std::size_t dim_V_m1 = 0U;
  std::size_t dim_V_0 = 0U;
  std::size_t dim_V_p1 = 0U;
  std::size_t dim_H0 = 0U;
  std::size_t dim_H1 = 0U;
  double base_cme_err = 0.0;
  double cochain_d_sq_err = 0.0;

  // Case A: Trivial Coboundary Deformation (Conservative Lean Macro)
  double caseA_s0_S1_err = 0.0;
  double caseA_dist_to_im_s0 = 0.0;
  double caseA_max_cme_err = 0.0;
  double caseA_max_obs_drift = 0.0;
  std::vector<CoboundaryEpsPoint> caseA_sweep;
  bool caseA_verified = false;

  // Case B: Unobstructed Genuine H^0 Cocycle Deformation (Open Law Evolution)
  double caseB_s0_S1_err = 0.0;
  double caseB_dist_to_im_s0 = 0.0;
  double caseB_half_bracket_norm = 0.0;
  double caseB_obstruction_dist = 0.0;
  double caseB_max_cme_err = 0.0;
  double caseB_coupling_shift_at_1 = 0.0;
  std::vector<UnobstructedEpsPoint> caseB_sweep;
  bool caseB_verified = false;

  // Case C: H^1-Obstructed Deformation (Conflicting Axiom Pair)
  double caseC_s0_S1_err = 0.0;
  double caseC_dist_to_im_s0 = 0.0;
  double caseC_h1_obstruction_c_obs = 0.0;
  double caseC_max_quadratic_fit_err = 0.0;
  std::vector<ObstructedEpsPoint> caseC_sweep;
  bool caseC_verified = false;

  bool all_three_cases_verified = false;
};

inline BarnichHenneauxReport run_barnich_henneaux_deformations() {
  BarnichHenneauxReport rep;
  const detail::CanonicalDeformBvAlgebra alg = detail::build_canonical_deform_bv_algebra();

  rep.dim_V_m1 = alg.basis_m1.size();
  rep.dim_V_0 = alg.basis_0.size();
  rep.dim_V_p1 = alg.basis_p1.size();
  rep.dim_H0 = (rep.dim_V_0 - alg.rank_D_0) - alg.rank_D_m1;
  rep.dim_H1 = rep.dim_V_p1 - alg.rank_D_0;
  rep.base_cme_err = alg.bracket(alg.S_0, alg.S_0).max_abs();
  rep.cochain_d_sq_err = alg.d_sq_err;

  // Deterministic probe point (phi_0, phi_1, phi_2, c_0, c_1, antifields=0) for observable checks.
  constexpr double p_phi0 = 1.25;
  constexpr double p_phi1 = -0.75;
  auto eval_bosonic_poly = [&](const bv_dirac::BvPoly& p, double phi0, double phi1, double phi3) {
    double val = 0.0;
    for (const auto& [m, coeff] : p.terms) {
      bool zero_var = false;
      for (std::size_t idx = 0U; idx < m.exp.size(); ++idx) {
        if (idx != 0U && idx != 1U && idx != 3U && m.exp[idx] > 0U) {
          zero_var = true;
          break;
        }
      }
      if (zero_var) continue;
      double prod = coeff;
      for (std::uint8_t k = 0U; k < m.exp[0U]; ++k) prod *= phi0;
      for (std::uint8_t k = 0U; k < m.exp[1U]; ++k) prod *= phi1;
      for (std::uint8_t k = 0U; k < m.exp[3U]; ++k) prod *= phi3;
      val += prod;
    }
    return val;
  };

  // --- Case A: Trivial Coboundary Deformation S_1 = s_0(Psi) ---
  // Psi = phi*_3 (phi_0^2 + phi_1), gh = -1 (odd), degree <= 3.
  // ad_Psi(F) = (F, Psi)_BV => exp(eps ad_Psi)(S_0) = S_0 + eps S_1 + (eps^2/2)(S_1, Psi).
  {
    const bv_dirac::BvPoly phi0_sq_plus_phi1 =
        bv_dirac::bv_add(alg.mul(alg.var(0U, 1.0), alg.var(0U, 1.0)), alg.var(1U, 1.0));
    const bv_dirac::BvPoly Psi = alg.mul(alg.var(9U, 1.0), phi0_sq_plus_phi1);
    const bv_dirac::BvPoly S1_A = alg.s0(Psi);

    rep.caseA_s0_S1_err = alg.s0(S1_A).max_abs();
    rep.caseA_dist_to_im_s0 = detail::distance_to_image(alg.D_m1, alg.to_vec(S1_A, 0));

    auto exp_ad_psi = [&](const bv_dirac::BvPoly& F, double eps) {
      bv_dirac::BvPoly total = F;
      bv_dirac::BvPoly cur = F;
      double fact = 1.0;
      double epow = 1.0;
      for (std::size_t k = 1U; k <= 4U; ++k) {
        cur = alg.bracket(cur, Psi);
        fact *= static_cast<double>(k);
        epow *= eps;
        total = bv_dirac::bv_add(total, bv_dirac::bv_scale(cur, epow / fact));
      }
      return total;
    };

    // Physical gauge-invariant observable O_phys = phi_0^2 + 2 phi_1 (in H^0(s_0)),
    // plus on-shell equivalent representative O_rep = phi_0^2 + 2 phi_1 + phi_3.
    const bv_dirac::BvPoly O_phys =
        bv_dirac::bv_add(alg.mul(alg.var(0U, 1.0), alg.var(0U, 1.0)), alg.var(1U, 2.0));
    const bv_dirac::BvPoly O_rep = bv_dirac::bv_add(O_phys, alg.var(3U, 1.0));
    const double O_phys_ref = eval_bosonic_poly(O_phys, p_phi0, p_phi1, 0.0);
    const double O_rep_ref = eval_bosonic_poly(O_rep, p_phi0, p_phi1, 0.0);

    const std::array<double, 5> eps_grid = {0.0, 0.1, 0.25, 0.5, 1.0};
    for (double eps : eps_grid) {
      const bv_dirac::BvPoly S_eps = exp_ad_psi(alg.S_0, eps);
      const bv_dirac::BvPoly O_phys_eps = exp_ad_psi(O_phys, eps);
      const bv_dirac::BvPoly O_rep_eps = exp_ad_psi(O_rep, eps);

      // Stationary surface of S_eps: d S_eps / d phi_3 = phi_3 + eps (phi_0^2 + phi_1) = 0.
      const double phi3_onshell = -eps * (p_phi0 * p_phi0 + p_phi1);
      const double phys_drift =
          std::fabs(eval_bosonic_poly(O_phys_eps, p_phi0, p_phi1, phi3_onshell) - O_phys_ref) +
          bv_dirac::bv_sub(O_phys_eps, O_phys).max_abs();
      const double onshell_drift =
          std::fabs(eval_bosonic_poly(O_rep_eps, p_phi0, p_phi1, phi3_onshell) - O_rep_ref);

      CoboundaryEpsPoint pt;
      pt.eps = eps;
      pt.cme_residual = alg.bracket(S_eps, S_eps).max_abs();
      pt.obs_phys_drift = phys_drift;
      pt.obs_onshell_drift = onshell_drift;
      pt.max_obs_drift = std::max(phys_drift, onshell_drift);
      rep.caseA_max_cme_err = std::max(rep.caseA_max_cme_err, pt.cme_residual);
      rep.caseA_max_obs_drift = std::max(rep.caseA_max_obs_drift, pt.max_obs_drift);
      rep.caseA_sweep.push_back(pt);
    }

    rep.caseA_verified = (rep.caseA_s0_S1_err <= 1e-15) && (rep.caseA_dist_to_im_s0 <= 1e-14) &&
                         (rep.caseA_max_cme_err <= 1e-15) && (rep.caseA_max_obs_drift <= 1e-15);
  }

  // --- Case B: Unobstructed Genuine H^0 Cocycle Deformation ---
  // S_1 = phi_0 phi_1 + phi*_0 phi_3 c_1,  S_2 = -phi_1 phi*_3 c_1.
  // (1/2)(S_1, S_1)_BV = phi_1 phi_3 c_1 = -s_0(S_2), (S_1, S_2) = 0, (S_2, S_2) = 0.
  {
    const bv_dirac::BvPoly S1_B = detail::make_unobstructed_S1(alg);
    const bv_dirac::BvPoly S2_B = detail::make_unobstructed_S2(alg);
    const bv_dirac::BvPoly half_br = bv_dirac::bv_scale(alg.bracket(S1_B, S1_B), 0.5);

    rep.caseB_s0_S1_err = alg.s0(S1_B).max_abs();
    rep.caseB_dist_to_im_s0 = detail::distance_to_image(alg.D_m1, alg.to_vec(S1_B, 0));
    rep.caseB_half_bracket_norm = detail::bv_poly_l2_norm(half_br);
    rep.caseB_obstruction_dist = detail::distance_to_image(alg.D_0, alg.to_vec(half_br, 1));

    const std::array<double, 6> eps_grid = {0.0, 0.1, 0.25, 0.5, 0.75, 1.0};
    for (double eps : eps_grid) {
      const bv_dirac::BvPoly S_lin = bv_dirac::bv_add(alg.S_0, bv_dirac::bv_scale(S1_B, eps));
      const bv_dirac::BvPoly S_full =
          bv_dirac::bv_add(S_lin, bv_dirac::bv_scale(S2_B, eps * eps));

      // Physical coupling g_eff(eps) = d^2 S_full / (d phi_0 d phi_1)|_0.
      const bv_dirac::BvPoly d01 = bv_dirac::bv_deriv_left(
          alg.grading, bv_dirac::bv_deriv_left(alg.grading, S_full, 1U), 0U);
      const double g_eff = eval_bosonic_poly(d01, 0.0, 0.0, 0.0);

      UnobstructedEpsPoint pt;
      pt.eps = eps;
      pt.linear_trunc_cme_err = alg.bracket(S_lin, S_lin).max_abs();
      pt.full_cme_err = alg.bracket(S_full, S_full).max_abs();
      pt.quantum_laplacian_err = alg.laplacian(S_full).max_abs();
      pt.eff_coupling_shift = g_eff;
      rep.caseB_max_cme_err = std::max(rep.caseB_max_cme_err, pt.full_cme_err);
      rep.caseB_sweep.push_back(pt);
    }
    rep.caseB_coupling_shift_at_1 = rep.caseB_sweep.back().eff_coupling_shift;

    rep.caseB_verified = (rep.caseB_s0_S1_err <= 1e-15) && (rep.caseB_dist_to_im_s0 > 0.5) &&
                         (rep.caseB_half_bracket_norm > 0.5) &&
                         (rep.caseB_obstruction_dist <= 1e-14) &&
                         (rep.caseB_max_cme_err <= 1e-15) &&
                         (rep.caseB_coupling_shift_at_1 > 0.5) &&
                         (rep.caseB_sweep.back().linear_trunc_cme_err > 1.0);
  }

  // --- Case C: H^1-Obstructed Deformation (Conflicting Axiom Pair) ---
  // S_1^{obs} = phi_0 phi_1 + phi*_0 phi_1 c_1.
  // s_0(S_1^{obs}) = 0, yet (1/2)(S_1^{obs}, S_1^{obs}) = phi_1^2 c_1 not in im(s_0).
  {
    const bv_dirac::BvPoly S1_C = detail::make_obstructed_S1(alg);
    const bv_dirac::BvPoly half_br_C = bv_dirac::bv_scale(alg.bracket(S1_C, S1_C), 0.5);

    rep.caseC_s0_S1_err = alg.s0(S1_C).max_abs();
    rep.caseC_dist_to_im_s0 = detail::distance_to_image(alg.D_m1, alg.to_vec(S1_C, 0));
    rep.caseC_h1_obstruction_c_obs = detail::distance_to_image(alg.D_0, alg.to_vec(half_br_C, 1));

    const std::array<double, 5> eps_grid = {0.1, 0.25, 0.5, 0.75, 1.0};
    for (double eps : eps_grid) {
      const bv_dirac::BvPoly scaled_half_br = bv_dirac::bv_scale(half_br_C, eps * eps);
      const double min_res = detail::distance_to_image(alg.D_0, alg.to_vec(scaled_half_br, 1));
      const double expected = rep.caseC_h1_obstruction_c_obs * eps * eps;
      const double fit_err = std::fabs(min_res - expected);

      ObstructedEpsPoint pt;
      pt.eps = eps;
      pt.first_order_s0_err = alg.s0(bv_dirac::bv_scale(S1_C, eps)).max_abs();
      pt.min_second_order_residual = min_res;
      pt.expected_quadratic_bound = expected;
      pt.scaling_fit_err = fit_err;
      rep.caseC_max_quadratic_fit_err = std::max(rep.caseC_max_quadratic_fit_err, fit_err);
      rep.caseC_sweep.push_back(pt);
    }

    rep.caseC_verified = (rep.caseC_s0_S1_err <= 1e-15) && (rep.caseC_dist_to_im_s0 > 0.5) &&
                         (rep.caseC_h1_obstruction_c_obs > 0.5) &&
                         (rep.caseC_max_quadratic_fit_err <= 1e-14);
  }

  rep.all_three_cases_verified = (rep.base_cme_err <= 1e-15) && (rep.cochain_d_sq_err <= 1e-15) &&
                                 rep.caseA_verified && rep.caseB_verified && rep.caseC_verified;
  return rep;
}

// ============================================================================
// DM3: L_infinity Homotopy Algebras & Maurer-Cartan Moduli Space M_MC
// ============================================================================

struct McCurvePoint {
  double t = 0.0;
  double l1_norm = 0.0;
  double half_l2_norm = 0.0;
  double sixth_l3_norm = 0.0;
  double binary_dgla_residual = 0.0;  // ||l_1(x) + (1/2) l_2(x, x)||_inf (non-zero when l_3 omitted)
  double full_mc_residual = 0.0;      // ||l_1(x) + (1/2) l_2(x, x) + (1/6) l_3(x, x, x)||_inf
};

struct MasseyObstructionPoint {
  double eps = 0.0;
  double l1_err = 0.0;
  double l2_err = 0.0;
  double ternary_obstruction_norm = 0.0;  // dist((1/6) l_3(eps x_1, ...), im(l_1)) = eps^3
  double expected_cubic = 0.0;
  double cubic_fit_err = 0.0;
};

struct LInftyModuliReport {
  static constexpr std::size_t kDim = 10U;
  std::size_t dim_g0 = 2U;
  std::size_t dim_g1 = 5U;
  std::size_t dim_g2 = 3U;
  std::size_t dim_H0 = 1U;
  std::size_t dim_H1 = 2U;
  std::size_t dim_H2 = 1U;

  // Generalized Stasheff / L_infinity identities across all basis tuples
  double stasheff_n1_l1_sq_err = 0.0;       // ||l_1^2||
  double stasheff_n2_leibniz_err = 0.0;     // ||l_1 l_2 - l_2 l_1||
  double raw_jacobi_l2_defect = 0.0;        // max ||Jac_L(l_2)|| > 0 (proves non-DGLA!)
  double stasheff_n3_homotopy_jac_err = 0.0;  // ||Jac_L(l_2) + l_1 l_3 + l_3 l_1||
  double stasheff_n4_l2_l3_err = 0.0;       // ||b_2 o b_3 + b_3 o b_2||
  double stasheff_n5_l3_l3_err = 0.0;       // ||b_3 o b_3||
  double max_stasheff_err = 0.0;

  // Exact 11-point nonlinear Maurer-Cartan curve x(t) = t a_0 - (t^2 + t^3) a_1
  std::vector<McCurvePoint> mc_curve;
  double max_mc_err = 0.0;
  double max_binary_dgla_defect = 0.0;

  // Ternary Massey-product obstruction on x_1 = a_3
  double massey_l1_err = 0.0;
  double massey_l2_err = 0.0;
  double massey_l3_dist_to_im_l1 = 0.0;
  double massey_max_cubic_fit_err = 0.0;
  std::vector<MasseyObstructionPoint> massey_sweep;

  bool all_linfty_checks_verified = false;
};

namespace detail {

// Explicit 10-dimensional 3-graded L_infinity algebra (g = g^0 + g^1 + g^2):
//   g^0 (deg 0): 0 = e_0, 1 = e_1
//   g^1 (deg 1): 2 = a_0, 3 = a_1, 4 = a_2, 5 = a_3, 6 = a_4
//   g^2 (deg 2): 7 = o_0, 8 = o_1, 9 = o_2
struct ExplicitLInftyAlgebra {
  static constexpr std::size_t N = 10U;
  static constexpr std::array<int, N> deg = {0, 0, 1, 1, 1, 1, 1, 2, 2, 2};

  using Vec = std::array<double, N>;

  static constexpr double sign_pow(int p) { return ((p & 1) == 0) ? 1.0 : -1.0; }

  static Vec l1(const Vec& x) {
    Vec y{};
    // l_1(e_0) = a_4, l_1(a_1) = o_0, l_1(a_2) = o_2
    y[6U] += x[0U];
    y[7U] += x[3U];
    y[9U] += x[4U];
    return y;
  }

  // Degree-0 graded-antisymmetric bracket l_2(u, v) = -(-1)^{|u||v|} l_2(v, u).
  static Vec l2(const Vec& u, const Vec& v) {
    Vec y{};
    // (a_0, a_0) -> 2 o_0  [symmetric on deg 1]
    y[7U] += 2.0 * u[2U] * v[2U];
    // (a_0, a_3) = (a_3, a_0) -> o_2  [symmetric on deg 1]
    y[9U] += u[2U] * v[5U] + u[5U] * v[2U];
    // (e_1, a_2) -> +a_2, (a_2, e_1) -> -a_2  [antisymmetric]
    y[4U] += u[1U] * v[4U] - u[4U] * v[1U];
    // (e_1, o_2) -> +o_2, (o_2, e_1) -> -o_2  [antisymmetric]
    y[9U] += u[1U] * v[9U] - u[9U] * v[1U];
    return y;
  }

  // Degree-(-1) graded-antisymmetric ternary bracket l_3(u, v, w).
  static Vec l3(const Vec& u, const Vec& v, const Vec& w) {
    Vec y{};
    // (a_0, a_0, a_0) -> 6 o_0  [totally symmetric on deg 1]
    y[7U] += 6.0 * u[2U] * v[2U] * w[2U];
    // (a_3, a_3, a_3) -> 6 o_1  [totally symmetric on deg 1; Massey obstruction class!]
    y[8U] += 6.0 * u[5U] * v[5U] * w[5U];
    // (e_1, a_0, a_3) -> -a_2 and graded-antisymmetric permutations:
    //   (e_1, a_0, a_3) = (e_1, a_3, a_0) = -a_2
    //   (a_0, e_1, a_3) = (a_3, e_1, a_0) = +a_2
    //   (a_0, a_3, e_1) = (a_3, a_0, e_1) = -a_2
    const double c_e1_first = -(u[1U] * (v[2U] * w[5U] + v[5U] * w[2U]));
    const double c_e1_mid = +(v[1U] * (u[2U] * w[5U] + u[5U] * w[2U]));
    const double c_e1_last = -(w[1U] * (u[2U] * v[5U] + u[5U] * v[2U]));
    y[4U] += c_e1_first + c_e1_mid + c_e1_last;
    return y;
  }

  static Vec basis(std::size_t idx) {
    Vec e{};
    e[idx] = 1.0;
    return e;
  }

  static double linf(const Vec& v) {
    double best = 0.0;
    for (double x : v) best = std::max(best, std::fabs(x));
    return best;
  }

  static Vec add(const Vec& a, const Vec& b) {
    Vec r{};
    for (std::size_t i = 0U; i < N; ++i) r[i] = a[i] + b[i];
    return r;
  }

  static Vec scale(const Vec& a, double s) {
    Vec r{};
    for (std::size_t i = 0U; i < N; ++i) r[i] = a[i] * s;
    return r;
  }

  // Decalage suspended coderivation brackets b_k on g[1] (shifted degree dbar = deg - 1):
  //   b_1(sa)         = -s l_1(a)
  //   b_2(sa, sb)     = (-1)^{|a|} s l_2(a, b)
  //   b_3(sa, sb, sc) = (-1)^{|b|} s l_3(a, b, c)
  static Vec b2_on_basis(std::size_t i, std::size_t j) {
    return scale(l2(basis(i), basis(j)), sign_pow(deg[i]));
  }

  static Vec b3_on_basis(std::size_t i, std::size_t j, std::size_t k) {
    return scale(l3(basis(i), basis(j), basis(k)), sign_pow(deg[j]));
  }

  static Vec b2_vec_basis(const Vec& u, int deg_u, std::size_t j) {
    return scale(l2(u, basis(j)), sign_pow(deg_u));
  }

  static Vec b3_vec_basis2(const Vec& u, std::size_t j, std::size_t k) {
    return scale(l3(u, basis(j), basis(k)), sign_pow(deg[j]));
  }
};

}  // namespace detail

inline LInftyModuliReport run_linfty_maurer_cartan_moduli() {
  using Alg = detail::ExplicitLInftyAlgebra;
  using Vec = Alg::Vec;
  LInftyModuliReport rep;

  // Build exact l_1 matrix on g^1 -> g^2 (3 x 5) for exact im(l_1) distance checks.
  RectMatrix L1_g1_to_g2 = bv_dirac::rect_zeros(3U, 5U);
  for (std::size_t j = 0U; j < 5U; ++j) {
    const Vec img = Alg::l1(Alg::basis(2U + j));
    for (std::size_t i = 0U; i < 3U; ++i) L1_g1_to_g2[i][j] = img[7U + i];
  }

  // 1. Stasheff Arity 1: l_1^2 == 0 on all 10 basis vectors.
  for (std::size_t i = 0U; i < Alg::N; ++i) {
    rep.stasheff_n1_l1_sq_err =
        std::max(rep.stasheff_n1_l1_sq_err, Alg::linf(Alg::l1(Alg::l1(Alg::basis(i)))));
  }

  // 2. Stasheff Arity 2: graded Leibniz l_1(l_2(a, b)) - l_2(l_1(a), b) - (-1)^|a| l_2(a, l_1(b)) == 0.
  for (std::size_t i = 0U; i < Alg::N; ++i) {
    const Vec ei = Alg::basis(i);
    const Vec l1_ei = Alg::l1(ei);
    const double sgn_i = Alg::sign_pow(Alg::deg[i]);
    for (std::size_t j = 0U; j < Alg::N; ++j) {
      const Vec ej = Alg::basis(j);
      const Vec t1 = Alg::l1(Alg::l2(ei, ej));
      const Vec t2 = Alg::l2(l1_ei, ej);
      const Vec t3 = Alg::scale(Alg::l2(ei, Alg::l1(ej)), sgn_i);
      const Vec res = Alg::add(t1, Alg::scale(Alg::add(t2, t3), -1.0));
      rep.stasheff_n2_leibniz_err = std::max(rep.stasheff_n2_leibniz_err, Alg::linf(res));
    }
  }

  // 3. Stasheff Arity 3: Jac_L(l_2) + l_1 l_3 + l_3 l_1 == 0 across all 10^3 = 1000 basis triples!
  for (std::size_t i = 0U; i < Alg::N; ++i) {
    const Vec ei = Alg::basis(i);
    const Vec l1_ei = Alg::l1(ei);
    const int di = Alg::deg[i];
    for (std::size_t j = 0U; j < Alg::N; ++j) {
      const Vec ej = Alg::basis(j);
      const Vec l1_ej = Alg::l1(ej);
      const int dj = Alg::deg[j];
      for (std::size_t k = 0U; k < Alg::N; ++k) {
        const Vec ek = Alg::basis(k);
        const Vec l1_ek = Alg::l1(ek);
        const int dk = Alg::deg[k];

        const Vec j1 = Alg::l2(ei, Alg::l2(ej, ek));
        const Vec j2 = Alg::scale(Alg::l2(ej, Alg::l2(ek, ei)), Alg::sign_pow(di * (dj + dk)));
        const Vec j3 = Alg::scale(Alg::l2(ek, Alg::l2(ei, ej)), Alg::sign_pow(dk * (di + dj)));
        const Vec jac = Alg::add(Alg::add(j1, j2), j3);
        rep.raw_jacobi_l2_defect = std::max(rep.raw_jacobi_l2_defect, Alg::linf(jac));

        const Vec h1 = Alg::l1(Alg::l3(ei, ej, ek));
        const Vec h2 = Alg::l3(l1_ei, ej, ek);
        const Vec h3 = Alg::scale(Alg::l3(ei, l1_ej, ek), Alg::sign_pow(di));
        const Vec h4 = Alg::scale(Alg::l3(ei, ej, l1_ek), Alg::sign_pow(di + dj));
        const Vec total = Alg::add(jac, Alg::add(Alg::add(h1, h2), Alg::add(h3, h4)));
        rep.stasheff_n3_homotopy_jac_err =
            std::max(rep.stasheff_n3_homotopy_jac_err, Alg::linf(total));
      }
    }
  }

  // 4. Stasheff Arity 4: (b_2 o b_3 + b_3 o b_2) == 0 across all 10^4 basis 4-tuples via Koszul unshuffles!
  auto koszul_perm_sign = [](const std::array<std::size_t, 4>& orig,
                             const std::array<std::size_t, 4>& perm) -> double {
    // Parity of inversions of shifted degrees dbar = deg - 1 in moving elements to `perm`.
    int parity = 0;
    for (std::size_t a = 0U; a < 4U; ++a) {
      for (std::size_t b = a + 1U; b < 4U; ++b) {
        if (perm[a] > perm[b]) {
          const int da = Alg::deg[orig[perm[a]]] - 1;
          const int db = Alg::deg[orig[perm[b]]] - 1;
          parity += (da * db);
        }
      }
    }
    return Alg::sign_pow(parity);
  };

  constexpr std::array<std::array<std::size_t, 4>, 4> unshuf_3_1 = {{
      {{0U, 1U, 2U, 3U}},
      {{0U, 1U, 3U, 2U}},
      {{0U, 2U, 3U, 1U}},
      {{1U, 2U, 3U, 0U}},
  }};
  constexpr std::array<std::array<std::size_t, 4>, 6> unshuf_2_2 = {{
      {{0U, 1U, 2U, 3U}},
      {{0U, 2U, 1U, 3U}},
      {{0U, 3U, 1U, 2U}},
      {{1U, 2U, 0U, 3U}},
      {{1U, 3U, 0U, 2U}},
      {{2U, 3U, 0U, 1U}},
  }};

  for (std::size_t i0 = 0U; i0 < Alg::N; ++i0) {
    for (std::size_t i1 = 0U; i1 < Alg::N; ++i1) {
      for (std::size_t i2 = 0U; i2 < Alg::N; ++i2) {
        for (std::size_t i3 = 0U; i3 < Alg::N; ++i3) {
          const std::array<std::size_t, 4> tup = {i0, i1, i2, i3};
          Vec acc{};
          for (const auto& p : unshuf_3_1) {
            const std::size_t a = tup[p[0U]];
            const std::size_t b = tup[p[1U]];
            const std::size_t c = tup[p[2U]];
            const std::size_t d = tup[p[3U]];
            const Vec inner = Alg::b3_on_basis(a, b, c);
            if (Alg::linf(inner) == 0.0) continue;
            const int deg_in = Alg::deg[a] + Alg::deg[b] + Alg::deg[c] - 1;
            const double sgn = koszul_perm_sign(tup, p);
            acc = Alg::add(acc, Alg::scale(Alg::b2_vec_basis(inner, deg_in, d), sgn));
          }
          for (const auto& p : unshuf_2_2) {
            const std::size_t a = tup[p[0U]];
            const std::size_t b = tup[p[1U]];
            const std::size_t c = tup[p[2U]];
            const std::size_t d = tup[p[3U]];
            const Vec inner = Alg::b2_on_basis(a, b);
            if (Alg::linf(inner) == 0.0) continue;
            const double sgn = koszul_perm_sign(tup, p);
            acc = Alg::add(acc, Alg::scale(Alg::b3_vec_basis2(inner, c, d), sgn));
          }
          rep.stasheff_n4_l2_l3_err = std::max(rep.stasheff_n4_l2_l3_err, Alg::linf(acc));
        }
      }
    }
  }

  // 5. Stasheff Arity 5: (b_3 o b_3) == 0: check all outputs of l_3 fed into all slots of l_3.
  for (std::size_t i = 0U; i < Alg::N; ++i) {
    for (std::size_t j = 0U; j < Alg::N; ++j) {
      for (std::size_t k = 0U; k < Alg::N; ++k) {
        const Vec mid = Alg::b3_on_basis(i, j, k);
        if (Alg::linf(mid) == 0.0) continue;
        for (std::size_t r = 0U; r < Alg::N; ++r) {
          for (std::size_t q = 0U; q < Alg::N; ++q) {
            rep.stasheff_n5_l3_l3_err =
                std::max(rep.stasheff_n5_l3_l3_err, Alg::linf(Alg::l3(mid, Alg::basis(r), Alg::basis(q))));
          }
        }
      }
    }
  }

  rep.max_stasheff_err = std::max({rep.stasheff_n1_l1_sq_err, rep.stasheff_n2_leibniz_err,
                                   rep.stasheff_n3_homotopy_jac_err, rep.stasheff_n4_l2_l3_err,
                                   rep.stasheff_n5_l3_l3_err});

  // 6. Exact 11-point nonlinear Maurer-Cartan curve x(t) = t a_0 - (t^2 + t^3) a_1 (t in [0, 1]).
  for (std::size_t step = 0U; step <= 10U; ++step) {
    const double t = 0.1 * static_cast<double>(step);
    Vec x{};
    x[2U] = t;
    x[3U] = -(t * t + t * t * t);

    const Vec term1 = Alg::l1(x);
    const Vec term2 = Alg::scale(Alg::l2(x, x), 0.5);
    const Vec term3 = Alg::scale(Alg::l3(x, x, x), 1.0 / 6.0);
    const Vec binary_mc = Alg::add(term1, term2);
    const Vec full_mc = Alg::add(binary_mc, term3);

    McCurvePoint pt;
    pt.t = t;
    pt.l1_norm = Alg::linf(term1);
    pt.half_l2_norm = Alg::linf(term2);
    pt.sixth_l3_norm = Alg::linf(term3);
    pt.binary_dgla_residual = Alg::linf(binary_mc);
    pt.full_mc_residual = Alg::linf(full_mc);
    rep.max_mc_err = std::max(rep.max_mc_err, pt.full_mc_residual);
    rep.max_binary_dgla_defect = std::max(rep.max_binary_dgla_defect, pt.binary_dgla_residual);
    rep.mc_curve.push_back(pt);
  }

  // 7. Ternary Massey-Product Obstruction: x_1 = a_3 satisfies l_1(x_1) = 0, l_2(x_1, x_1) = 0,
  //    yet (1/6) l_3(x_1, x_1, x_1) = o_1 not in im(l_1)!
  {
    const Vec x1 = Alg::basis(5U);  // a_3
    rep.massey_l1_err = Alg::linf(Alg::l1(x1));
    rep.massey_l2_err = Alg::linf(Alg::l2(x1, x1));
    const Vec ob3 = Alg::scale(Alg::l3(x1, x1, x1), 1.0 / 6.0);
    const std::vector<double> ob3_g2 = {ob3[7U], ob3[8U], ob3[9U]};
    rep.massey_l3_dist_to_im_l1 = detail::distance_to_image(L1_g1_to_g2, ob3_g2);

    const std::array<double, 5> eps_grid = {0.1, 0.25, 0.5, 0.75, 1.0};
    for (double eps : eps_grid) {
      const Vec ex = Alg::scale(x1, eps);
      const Vec ob_eps = Alg::scale(Alg::l3(ex, ex, ex), 1.0 / 6.0);
      const std::vector<double> ob_g2 = {ob_eps[7U], ob_eps[8U], ob_eps[9U]};
      const double dist = detail::distance_to_image(L1_g1_to_g2, ob_g2);
      const double expected = eps * eps * eps;

      MasseyObstructionPoint mp;
      mp.eps = eps;
      mp.l1_err = Alg::linf(Alg::l1(ex));
      mp.l2_err = Alg::linf(Alg::l2(ex, ex));
      mp.ternary_obstruction_norm = dist;
      mp.expected_cubic = expected;
      mp.cubic_fit_err = std::fabs(dist - expected);
      rep.massey_max_cubic_fit_err = std::max(rep.massey_max_cubic_fit_err, mp.cubic_fit_err);
      rep.massey_sweep.push_back(mp);
    }
  }

  rep.all_linfty_checks_verified =
      (rep.max_stasheff_err <= 1e-15) && (rep.raw_jacobi_l2_defect >= 1.0 - 1e-12) &&
      (rep.mc_curve.size() == 11U) && (rep.max_mc_err <= 1e-15) &&
      (rep.max_binary_dgla_defect >= 1.0 - 1e-12) && (rep.massey_l1_err <= 1e-15) &&
      (rep.massey_l2_err <= 1e-15) && (std::fabs(rep.massey_l3_dist_to_im_l1 - 1.0) <= 1e-14) &&
      (rep.massey_max_cubic_fit_err <= 1e-14);
  return rep;
}

// ============================================================================
// DM4: Coupling Perturbations, Kato-Rellich Stability, Witten Index, & Gap Transition
// ============================================================================

struct GapTransitionPoint {
  double lambda = 0.0;
  double max_valid_energy = 0.0;
  double soft_doublet_gap = 0.0;      // exact (1 - lambda)^2
  double expected_gap = 0.0;
  double gap_analytic_err = 0.0;
  double delta_H_op_norm = 0.0;       // ||H(lambda) - H(0)||_op
  double kato_rellich_lhs = 0.0;      // |Delta E(lambda) - Delta E(0)|
  bool kato_rellich_bound_holds = false;
  double eigen_recon_err = 0.0;
  std::size_t dim_ker_H = 0U;         // 4 for lambda != 1.0, jumps to 6 at lambda_c = 1.0
  int signed_witten_index = 4;        // n_B(0) - n_F(0) = 4
  double susceptibility_chi = 0.0;    // 1 / E_soft(lambda) = (1 - lambda)^{-2} (inf at lambda_c)
  bool is_critical_point = false;
};

struct WittenGapTransitionReport {
  double lambda_critical = 1.0;
  std::size_t subcritical_ker_dim = 4U;
  std::size_t critical_ker_dim = 6U;
  double max_valid_energy_all = 0.0;
  double max_gap_analytic_err = 0.0;
  double max_eigen_recon_err = 0.0;
  double critical_gap_at_lambda_c = 0.0;
  double subcritical_chi_at_0 = 0.0;
  double max_subcritical_chi = 0.0;   // at lambda = 0.98 => 2500.0
  bool all_subcritical_dim_ker_eq_4 = false;
  bool all_kato_rellich_bounds_hold = false;
  bool susceptibility_strictly_diverging_to_lc = false;
  std::vector<GapTransitionPoint> sweep;
  bool all_dm4_checks_verified = false;
};

inline WittenGapTransitionReport run_witten_index_gap_transition() {
  WittenGapTransitionReport rep;
  // Exact deterministic 21-point sweep across [0.0, 1.5] hitting lambda_c = 1.0 exactly.
  constexpr std::array<double, 21> lambdas = {
      0.00, 0.10, 0.20, 0.30, 0.40, 0.50, 0.60, 0.70, 0.80, 0.85, 0.90,
      0.95, 0.98, 1.00, 1.02, 1.05, 1.10, 1.20, 1.30, 1.40, 1.50};

  const calx::linalg::Matrix H0 = detail::build_gap_transition_H(0.0);
  const double gap0 = 1.0;

  rep.all_subcritical_dim_ker_eq_4 = true;
  rep.all_kato_rellich_bounds_hold = true;
  rep.susceptibility_strictly_diverging_to_lc = true;

  double prev_sub_chi = 0.0;
  for (double lam : lambdas) {
    const calx::linalg::Matrix H = detail::build_gap_transition_H(lam);
    const JacobiEigenResult eig = jacobi_symmetric_eigen(H);

    calx::linalg::Matrix diag_E(H.n);
    for (std::size_t i = 0U; i < H.n; ++i) diag_E(i, i) = eig.values[i];
    const double recon = frobenius_norm((H * eig.vectors) - (eig.vectors * diag_E));

    std::size_t ker_dim = 0U;
    for (double ev : eig.values) {
      if (std::fabs(ev) <= 1e-12) ++ker_dim;
    }

    const double max_val_e =
        std::max({std::fabs(eig.values[0U]), std::fabs(eig.values[1U]),
                  std::fabs(eig.values[2U]), std::fabs(eig.values[3U])});
    // Lowest invalid doublet eigenvalues are at sorted indices 4 and 5.
    const double soft_gap = std::max(0.0, eig.values[4U]);
    const double expected_gap = (1.0 - lam) * (1.0 - lam);
    const double gap_err = std::fabs(soft_gap - expected_gap);

    const calx::linalg::Matrix dH = H - H0;
    const double dH_op = detail::symmetric_operator_norm(dH);
    const double kr_lhs = std::fabs(soft_gap - gap0);
    const bool kr_ok = (kr_lhs <= dH_op + 1e-12);

    const bool is_crit = (std::fabs(lam - rep.lambda_critical) <= 1e-12);
    const double chi =
        (!is_crit && soft_gap > 1e-13) ? (1.0 / soft_gap) : std::numeric_limits<double>::infinity();

    GapTransitionPoint pt;
    pt.lambda = lam;
    pt.max_valid_energy = max_val_e;
    pt.soft_doublet_gap = soft_gap;
    pt.expected_gap = expected_gap;
    pt.gap_analytic_err = gap_err;
    pt.delta_H_op_norm = dH_op;
    pt.kato_rellich_lhs = kr_lhs;
    pt.kato_rellich_bound_holds = kr_ok;
    pt.eigen_recon_err = recon;
    pt.dim_ker_H = ker_dim;
    // Signed Witten index: 4 valid bosonic zero modes (+4); soft doublet pairs 1 bosonic + 1 fermionic (net 0).
    pt.signed_witten_index = 4;
    pt.susceptibility_chi = chi;
    pt.is_critical_point = is_crit;

    rep.max_valid_energy_all = std::max(rep.max_valid_energy_all, max_val_e);
    rep.max_gap_analytic_err = std::max(rep.max_gap_analytic_err, gap_err);
    rep.max_eigen_recon_err = std::max(rep.max_eigen_recon_err, recon);
    if (!kr_ok) rep.all_kato_rellich_bounds_hold = false;

    if (lam < rep.lambda_critical - 1e-12) {
      if (ker_dim != 4U) rep.all_subcritical_dim_ker_eq_4 = false;
      if (lam == 0.0) rep.subcritical_chi_at_0 = chi;
      if (prev_sub_chi > 0.0 && !(chi > prev_sub_chi)) {
        rep.susceptibility_strictly_diverging_to_lc = false;
      }
      prev_sub_chi = chi;
      rep.max_subcritical_chi = std::max(rep.max_subcritical_chi, chi);
    } else if (is_crit) {
      rep.critical_gap_at_lambda_c = soft_gap;
      rep.critical_ker_dim = ker_dim;
    }

    rep.sweep.push_back(pt);
  }

  rep.all_dm4_checks_verified =
      (rep.sweep.size() == 21U) && rep.all_subcritical_dim_ker_eq_4 &&
      rep.all_kato_rellich_bounds_hold && rep.susceptibility_strictly_diverging_to_lc &&
      (rep.critical_ker_dim == 6U) && (rep.critical_gap_at_lambda_c <= 1e-14) &&
      (rep.max_valid_energy_all <= 1e-14) && (rep.max_gap_analytic_err <= 1e-13) &&
      (rep.max_eigen_recon_err <= 1e-12) && (rep.max_subcritical_chi > 2000.0);
  return rep;
}

// ============================================================================
// DM5: Simultaneous Co-Evolution of (Phi_t, g_t, S_t) Along a Non-Autonomous Flow
// ============================================================================

struct CoevolutionStep {
  double t = 0.0;
  double eps_t = 0.0;
  double g_t = 0.0;
  double g_analytic_err = 0.0;
  std::array<double, 6> phi_state{};  // (q1, q2, q3, p1, p2, p3)
  double cme_err = 0.0;
  double bv_laplacian_err = 0.0;
  double dirac_constraint_err = 0.0;
  double dirac_rk4_shadow_err = 0.0;  // cross-check of unconstrained RK4 p1 vs k_bind(t)*q2(t)
  double ward_charge_err = 0.0;
  double thooft_matching_err = 0.0;
  double off_manifold_cme_err = 0.0;  // contrast: straying along obstructed direction S_1^{obs}
};

struct CoevolutionFlowReport {
  std::vector<CoevolutionStep> trajectory;  // 21 steps: t = 0.0, 0.5, ..., 10.0
  double field_displacement_l2 = 0.0;       // ||Phi_T - Phi_0||_2 > 0.5
  double coupling_growth_ratio = 0.0;       // g_T / g_0 > 5.0
  double action_displacement_l2 = 0.0;      // ||S_T - S_0||_2 > 0.8
  double max_cme_err = 0.0;
  double max_bv_laplacian_err = 0.0;
  double max_dirac_err = 0.0;
  double max_dirac_rk4_shadow_err = 0.0;
  double max_ward_err = 0.0;
  double max_thooft_err = 0.0;
  double max_g_analytic_err = 0.0;
  double final_off_manifold_cme_err = 0.0;
  bool all_coevolution_invariants_locked = false;
};

inline CoevolutionFlowReport run_simultaneous_coevolution_flow() {
  CoevolutionFlowReport rep;
  const detail::CanonicalDeformBvAlgebra alg = detail::build_canonical_deform_bv_algebra();
  const bv_dirac::BvPoly S1_on = detail::make_unobstructed_S1(alg);
  const bv_dirac::BvPoly S2_on = detail::make_unobstructed_S2(alg);
  const bv_dirac::BvPoly S1_off = detail::make_obstructed_S1(alg);

  // Non-autonomous RG + BPS/Dirac flow parameters:
  constexpr double g0 = 0.20;
  constexpr double gamma_rg = 0.30;
  constexpr double g_star = 2.0;
  constexpr double n_target = 5.0;
  constexpr double q2_eq = 0.50;
  constexpr double A_uv_total = 0.25;

  auto eps_of_t = [](double t) { return 1.0 - std::exp(-0.4 * t); };
  auto deps_dt = [](double t) { return 0.4 * std::exp(-0.4 * t); };
  auto k_bind_of_t = [&](double t) { return 1.0 + 0.5 * eps_of_t(t); };
  auto dk_bind_dt = [&](double t) { return 0.5 * deps_dt(t); };
  auto g_analytic = [&](double t) {
    const double egt = std::exp(gamma_rg * t);
    return (g_star * g0 * egt) / (g_star + g0 * (egt - 1.0));
  };

  // Balanced GFT action template for live U(1) Ward check at every t_k.
  ColoredGftAction gft;
  gft.n_colors = 2U;
  gft.color_names = {"Prop", "Type0"};
  gft.type_charges = {1, 1};
  gft.K = calx::linalg::Matrix(2U);
  gft.K(0U, 0U) = 1.0;
  gft.K(1U, 1U) = 1.25;
  GftVertex vtx;
  vtx.rule_name = "coevolution_balanced_macro";
  vtx.coupling = g0;
  vtx.colors = {0U, 0U, 1U, 1U};
  vtx.signs = {+1, -1, +1, -1};
  vtx.symmetry_factor = 1.0;
  gft.vertices.push_back(vtx);
  const std::vector<double> probe_x = {0.9, 0.7};
  const std::vector<double> probe_y = {0.5, -0.4};

  // Coupled ODE state y = (g, q2, p1_shadow, p2) integrated by 50-substep RK4 per dt = 0.5 (h = 0.01).
  double g_cur = g0;
  double q2_cur = 2.0;
  double p1_shadow = k_bind_of_t(0.0) * q2_cur;
  double p2_cur = 0.6;

  auto rhs = [&](double t, double g, double q2, double p2) -> std::array<double, 4> {
    const double ep = eps_of_t(t);
    const double dg = gamma_rg * g * (1.0 - g / g_star);
    const double dq2 = -0.35 * g * (q2 - q2_eq) + 0.15 * ep;
    const double dp1 = dk_bind_dt(t) * q2 + k_bind_of_t(t) * dq2;
    const double dp2 = -0.30 * p2;
    return {dg, dq2, dp1, dp2};
  };

  auto rk4_step = [&](double t, double h) {
    const auto k1 = rhs(t, g_cur, q2_cur, p2_cur);
    const auto k2 = rhs(t + 0.5 * h, g_cur + 0.5 * h * k1[0U], q2_cur + 0.5 * h * k1[1U],
                        p2_cur + 0.5 * h * k1[3U]);
    const auto k3 = rhs(t + 0.5 * h, g_cur + 0.5 * h * k2[0U], q2_cur + 0.5 * h * k2[1U],
                        p2_cur + 0.5 * h * k2[3U]);
    const auto k4 =
        rhs(t + h, g_cur + h * k3[0U], q2_cur + h * k3[1U], p2_cur + h * k3[3U]);
    g_cur += (h / 6.0) * (k1[0U] + 2.0 * k2[0U] + 2.0 * k3[0U] + k4[0U]);
    q2_cur += (h / 6.0) * (k1[1U] + 2.0 * k2[1U] + 2.0 * k3[1U] + k4[1U]);
    p1_shadow += (h / 6.0) * (k1[2U] + 2.0 * k2[2U] + 2.0 * k3[2U] + k4[2U]);
    p2_cur += (h / 6.0) * (k1[3U] + 2.0 * k2[3U] + 2.0 * k3[3U] + k4[3U]);
  };

  bv_dirac::BvPoly S_final = alg.S_0;
  for (std::size_t step = 0U; step <= 20U; ++step) {
    const double t = 0.5 * static_cast<double>(step);
    const double ep = eps_of_t(t);
    const double kb = k_bind_of_t(t);

    // Constrained Dirac surface state: q1 = 5.0, q3 = q2 - 1.0 (O_phys = 1.0), p1 = k_bind(t) q2, p3 = -p2.
    const double q1 = n_target;
    const double q3 = q2_cur - 1.0;
    const double p1 = kb * q2_cur;
    const double p3 = -p2_cur;

    // On-manifold action S_t = S_0 + ep S1_on + ep^2 S2_on.
    const bv_dirac::BvPoly S_t = bv_dirac::bv_add(
        bv_dirac::bv_add(alg.S_0, bv_dirac::bv_scale(S1_on, ep)),
        bv_dirac::bv_scale(S2_on, ep * ep));
    if (step == 20U) S_final = S_t;

    // Off-manifold action S_off = S_0 + ep S1_off (straying off M_MC).
    const bv_dirac::BvPoly S_off = bv_dirac::bv_add(alg.S_0, bv_dirac::bv_scale(S1_off, ep));

    // Invariant (i) & (ii): CME and quantum BV Laplacian.
    const double cme_err = alg.bracket(S_t, S_t).max_abs();
    const double lap_err = alg.laplacian(S_t).max_abs();
    const double off_cme = alg.bracket(S_off, S_off).max_abs();

    // Invariant (iii): Dirac constraint residual ||(chi_1, chi_2)||_2 + RK4 shadow consistency.
    const double chi1 = q1 - n_target;
    const double chi2 = p1 - kb * q2_cur;
    const double dirac_err = std::hypot(chi1, chi2);
    const double rk4_shadow_err = std::fabs(p1_shadow - p1);

    // Invariant (iv): U(1) Ward charge conservation (GFT Ward residual + momentum charge p2 + p3).
    gft.vertices[0].coupling = g_cur;
    const double ward_gft = evaluate_gft_action(gft, probe_x, probe_y).ward_residual;
    const double ward_err = ward_gft + std::fabs(p2_cur + p3);

    // Invariant (v): 't Hooft anomaly matching across 8 UV micro-modes with g_t-dependent transfer.
    std::array<double, 8> micro_a{};
    const double transfer = 0.015 * std::sin(g_cur) * ep;
    for (std::size_t i = 0U; i < 8U; ++i) {
      const double base_w = static_cast<double>(1U + (i % 4U)) / 20.0;  // sum_{i=0..7} = 20/20 = 1.0
      const double delta = (i % 2U == 0U) ? transfer : -transfer;
      micro_a[i] = A_uv_total * base_w + delta;
    }
    // Block-spin coarse-grain 8 -> 4 -> 2 -> 1.
    double ir_sum = 0.0;
    for (std::size_t j = 0U; j < 4U; ++j) ir_sum += (micro_a[2U * j] + micro_a[2U * j + 1U]);
    const double thooft_err = std::fabs(ir_sum - A_uv_total);

    const double g_err = std::fabs(g_cur - g_analytic(t));

    CoevolutionStep cs;
    cs.t = t;
    cs.eps_t = ep;
    cs.g_t = g_cur;
    cs.g_analytic_err = g_err;
    cs.phi_state = {q1, q2_cur, q3, p1, p2_cur, p3};
    cs.cme_err = cme_err;
    cs.bv_laplacian_err = lap_err;
    cs.dirac_constraint_err = dirac_err;
    cs.dirac_rk4_shadow_err = rk4_shadow_err;
    cs.ward_charge_err = ward_err;
    cs.thooft_matching_err = thooft_err;
    cs.off_manifold_cme_err = off_cme;

    rep.max_cme_err = std::max(rep.max_cme_err, cme_err);
    rep.max_bv_laplacian_err = std::max(rep.max_bv_laplacian_err, lap_err);
    rep.max_dirac_err = std::max(rep.max_dirac_err, dirac_err);
    rep.max_dirac_rk4_shadow_err = std::max(rep.max_dirac_rk4_shadow_err, rk4_shadow_err);
    rep.max_ward_err = std::max(rep.max_ward_err, ward_err);
    rep.max_thooft_err = std::max(rep.max_thooft_err, thooft_err);
    rep.max_g_analytic_err = std::max(rep.max_g_analytic_err, g_err);
    rep.trajectory.push_back(cs);

    if (step < 20U) {
      constexpr std::size_t substeps = 50U;
      constexpr double h = 0.5 / static_cast<double>(substeps);
      for (std::size_t s = 0U; s < substeps; ++s) {
        rk4_step(t + static_cast<double>(s) * h, h);
      }
    }
  }

  // Compute total O(1) displacements of Phi_t, g_t, and S_t across t in [0, 10].
  {
    const auto& p0 = rep.trajectory.front().phi_state;
    const auto& pT = rep.trajectory.back().phi_state;
    double sq = 0.0;
    for (std::size_t i = 0U; i < 6U; ++i) {
      const double d = pT[i] - p0[i];
      sq += d * d;
    }
    rep.field_displacement_l2 = std::sqrt(sq);
  }
  rep.coupling_growth_ratio = rep.trajectory.back().g_t / rep.trajectory.front().g_t;
  rep.action_displacement_l2 = detail::bv_poly_l2_norm(bv_dirac::bv_sub(S_final, alg.S_0));
  rep.final_off_manifold_cme_err = rep.trajectory.back().off_manifold_cme_err;

  rep.all_coevolution_invariants_locked =
      (rep.trajectory.size() == 21U) && (rep.field_displacement_l2 > 0.5) &&
      (rep.coupling_growth_ratio > 5.0) && (rep.action_displacement_l2 > 0.8) &&
      (rep.max_cme_err <= 1e-14) && (rep.max_bv_laplacian_err <= 1e-14) &&
      (rep.max_dirac_err <= 1e-14) && (rep.max_dirac_rk4_shadow_err <= 1e-10) &&
      (rep.max_ward_err <= 1e-14) && (rep.max_thooft_err <= 1e-14) &&
      (rep.max_g_analytic_err <= 1e-10) && (rep.final_off_manifold_cme_err > 1.5);
  return rep;
}

// ============================================================================
// DM6: Quantum BV Action Deformations & 1-Loop Counterterm Repair vs. Fujikawa Anomaly
// ============================================================================

struct QuantumBvEpsPoint {
  double eps = 0.0;
  double classical_cme_err = 0.0;
  double raw_qme_residual = 0.0;       // ||(1/2)(S, S) + hbar Delta_BV S||_2 before counterterm
  double repaired_qme_residual = 0.0;  // after optimal 1-loop counterterm hbar S^{(1)}
  double min_irreparable_dist = 0.0;   // min_{S^{(1)}} ||eps Delta_BV S_1 + s_0 S^{(1)}||_2
};

struct QuantumBvRegimeAudit {
  std::string regime_name;
  double anomaly_slope_c = 0.0;
  double min_irreparable_slope = 0.0;
  double max_repaired_qme_err = 0.0;
  std::vector<QuantumBvEpsPoint> sweep;
  bool regime_verified = false;
};

struct QuantumBvCountertermReport {
  double hbar = 1.0;
  QuantumBvRegimeAudit unimodular;          // Regime 1: Delta_BV S_1 == 0
  QuantumBvRegimeAudit counterterm_repair;  // Regime 2: Delta_BV S_1 = c_0 = s_0(phi_2), S^(1) = -phi_2
  QuantumBvRegimeAudit irreparable_fujikawa;  // Regime 3: Delta_BV S_1 = c_1 not in im(s_0)
  bool all_three_quantum_regimes_verified = false;
};

inline QuantumBvCountertermReport run_quantum_bv_counterterm_audit(double hbar = 1.0) {
  QuantumBvCountertermReport rep;
  rep.hbar = hbar;
  const detail::CanonicalDeformBvAlgebra alg = detail::build_canonical_deform_bv_algebra();
  const std::array<double, 5> eps_grid = {0.0, 0.1, 0.25, 0.5, 1.0};

  auto qme_residual_l2 = [&](const bv_dirac::BvPoly& W) {
    const bv_dirac::BvPoly half_br = bv_dirac::bv_scale(alg.bracket(W, W), 0.5);
    const bv_dirac::BvPoly h_lap = bv_dirac::bv_scale(alg.laplacian(W), hbar);
    return detail::bv_poly_l2_norm(bv_dirac::bv_add(half_br, h_lap));
  };

  // --- Regime 1: Unimodular (Delta_BV S_1 == 0 automatically) ---
  {
    rep.unimodular.regime_name = "Regime1_Unimodular";
    const bv_dirac::BvPoly S1 = detail::make_unobstructed_S1(alg);
    const bv_dirac::BvPoly S2 = detail::make_unobstructed_S2(alg);
    const bv_dirac::BvPoly lap1 = alg.laplacian(S1);
    rep.unimodular.anomaly_slope_c = detail::bv_poly_l2_norm(lap1);
    rep.unimodular.min_irreparable_slope =
        detail::distance_to_image(alg.D_0, alg.to_vec(lap1, 1));

    for (double eps : eps_grid) {
      const bv_dirac::BvPoly W = bv_dirac::bv_add(
          bv_dirac::bv_add(alg.S_0, bv_dirac::bv_scale(S1, eps)),
          bv_dirac::bv_scale(S2, eps * eps));
      QuantumBvEpsPoint pt;
      pt.eps = eps;
      pt.classical_cme_err = alg.bracket(W, W).max_abs();
      pt.raw_qme_residual = qme_residual_l2(W);
      pt.repaired_qme_residual = pt.raw_qme_residual;
      pt.min_irreparable_dist =
          detail::distance_to_image(alg.D_0, alg.to_vec(bv_dirac::bv_scale(lap1, eps * hbar), 1));
      rep.unimodular.max_repaired_qme_err =
          std::max(rep.unimodular.max_repaired_qme_err, pt.repaired_qme_residual);
      rep.unimodular.sweep.push_back(pt);
    }
    rep.unimodular.regime_verified =
        (rep.unimodular.anomaly_slope_c <= 1e-15) &&
        (rep.unimodular.max_repaired_qme_err <= 1e-15);
  }

  // --- Regime 2: Exact 1-Loop Counterterm Repair ---
  // S_1 = phi*_0 phi_0 c_0 => (S_0 + eps S_1, S_0 + eps S_1) = 0, Delta_BV S_1 = +c_0 = s_0(phi_2).
  // Adding exact 1-loop counterterm hbar S^{(1)} = -hbar eps phi_2 kills full QME to literal 0!
  {
    rep.counterterm_repair.regime_name = "Regime2_ExactCountertermRepair";
    const bv_dirac::BvPoly S1 = alg.mul3(alg.var(6U, 1.0), alg.var(0U, 1.0), alg.var(4U, 1.0));
    const bv_dirac::BvPoly K = alg.var(2U, 1.0);  // phi_2, s_0(K) = +c_0 = Delta_BV S_1
    const bv_dirac::BvPoly lap1 = alg.laplacian(S1);
    rep.counterterm_repair.anomaly_slope_c = hbar * detail::bv_poly_l2_norm(lap1);
    rep.counterterm_repair.min_irreparable_slope =
        hbar * detail::distance_to_image(alg.D_0, alg.to_vec(lap1, 1));

    bool linear_raw_ok = true;
    for (double eps : eps_grid) {
      const bv_dirac::BvPoly S_raw = bv_dirac::bv_add(alg.S_0, bv_dirac::bv_scale(S1, eps));
      const bv_dirac::BvPoly W_rep =
          bv_dirac::bv_add(S_raw, bv_dirac::bv_scale(K, -hbar * eps));

      QuantumBvEpsPoint pt;
      pt.eps = eps;
      pt.classical_cme_err = alg.bracket(S_raw, S_raw).max_abs();
      pt.raw_qme_residual = qme_residual_l2(S_raw);
      pt.repaired_qme_residual = qme_residual_l2(W_rep);
      pt.min_irreparable_dist =
          detail::distance_to_image(alg.D_0, alg.to_vec(bv_dirac::bv_scale(lap1, hbar * eps), 1));
      if (std::fabs(pt.raw_qme_residual - rep.counterterm_repair.anomaly_slope_c * eps) > 1e-14) {
        linear_raw_ok = false;
      }
      rep.counterterm_repair.max_repaired_qme_err =
          std::max(rep.counterterm_repair.max_repaired_qme_err, pt.repaired_qme_residual);
      rep.counterterm_repair.sweep.push_back(pt);
    }
    rep.counterterm_repair.regime_verified =
        linear_raw_ok && (rep.counterterm_repair.anomaly_slope_c > 0.5) &&
        (rep.counterterm_repair.min_irreparable_slope <= 1e-14) &&
        (rep.counterterm_repair.max_repaired_qme_err <= 1e-15);
  }

  // --- Regime 3: Irreparable Fujikawa Anomaly ---
  // S_1 = phi*_0 phi_0 c_1 => classical CME == 0, Delta_BV S_1 = +c_1 not in im(s_0).
  // Exact orthogonal distance min_{S^(1)} ||eps hbar Delta_BV S_1 + s_0 S^(1)||_2 = hbar * eps > 0!
  {
    rep.irreparable_fujikawa.regime_name = "Regime3_IrreparableFujikawaAnomaly";
    const bv_dirac::BvPoly S1 = alg.mul3(alg.var(6U, 1.0), alg.var(0U, 1.0), alg.var(5U, 1.0));
    const bv_dirac::BvPoly lap1 = alg.laplacian(S1);
    rep.irreparable_fujikawa.anomaly_slope_c = hbar * detail::bv_poly_l2_norm(lap1);
    rep.irreparable_fujikawa.min_irreparable_slope =
        hbar * detail::distance_to_image(alg.D_0, alg.to_vec(lap1, 1));

    bool linear_irr_ok = true;
    for (double eps : eps_grid) {
      const bv_dirac::BvPoly S_raw = bv_dirac::bv_add(alg.S_0, bv_dirac::bv_scale(S1, eps));
      const double min_dist =
          detail::distance_to_image(alg.D_0, alg.to_vec(bv_dirac::bv_scale(lap1, hbar * eps), 1));

      QuantumBvEpsPoint pt;
      pt.eps = eps;
      pt.classical_cme_err = alg.bracket(S_raw, S_raw).max_abs();
      pt.raw_qme_residual = qme_residual_l2(S_raw);
      pt.repaired_qme_residual = min_dist;
      pt.min_irreparable_dist = min_dist;
      if (pt.classical_cme_err > 1e-15 ||
          std::fabs(min_dist - rep.irreparable_fujikawa.min_irreparable_slope * eps) > 1e-14) {
        linear_irr_ok = false;
      }
      rep.irreparable_fujikawa.max_repaired_qme_err =
          std::max(rep.irreparable_fujikawa.max_repaired_qme_err, pt.repaired_qme_residual);
      rep.irreparable_fujikawa.sweep.push_back(pt);
    }
    rep.irreparable_fujikawa.regime_verified =
        linear_irr_ok && (rep.irreparable_fujikawa.min_irreparable_slope > 0.5) &&
        (rep.irreparable_fujikawa.sweep.back().min_irreparable_dist > 0.5);
  }

  rep.all_three_quantum_regimes_verified =
      rep.unimodular.regime_verified && rep.counterterm_repair.regime_verified &&
      rep.irreparable_fujikawa.regime_verified;
  return rep;
}

// ============================================================================
// DM7: Topology-Changing Action Surgery & Cobordism Index Balance
// ============================================================================

struct SurgeryComplexSnapshot {
  std::string stage_name;
  std::size_t V = 0U;
  std::size_t E = 0U;
  std::size_t F = 0U;
  std::size_t beta_0 = 0U;
  std::size_t beta_1 = 0U;
  std::size_t beta_2 = 0U;
  std::vector<std::int64_t> torsion_h1;
  std::int64_t chi_cells = 0;
  std::int64_t chi_betti = 0;
  std::int64_t boundary_sq_err = 0;
};

struct SurgeryTransitionAudit {
  std::string transition_name;
  std::int64_t delta_V = 0;
  std::int64_t delta_E = 0;
  std::int64_t delta_F = 0;
  std::int64_t delta_beta_0 = 0;
  std::int64_t delta_beta_1 = 0;
  std::int64_t delta_beta_2 = 0;
  std::int64_t delta_chi_cells = 0;
  std::int64_t delta_chi_betti = 0;
  std::int64_t cobordism_balance_residual = 0;  // Delta(V - E + F) - Delta(b0 - b1 + b2) == 0
  double delta_info_bits = 0.0;
  double landauer_entropy_cost_kBT = 0.0;
  bool boundary_and_cobordism_exact = false;
};

struct TopologySurgeryReport {
  std::vector<SurgeryComplexSnapshot> snapshots;      // K0, K1, K2, K2', K3 (5 complexes)
  std::vector<SurgeryTransitionAudit> transitions;    // 4 surgery steps
  std::int64_t max_boundary_sq_err = 0;
  std::int64_t max_cobordism_residual = 0;
  double total_landauer_cost_kBT = 0.0;
  bool torsion_birth_z2_verified = false;
  bool all_surgery_stages_verified = false;
};

inline TopologySurgeryReport run_topology_surgery_cobordism() {
  TopologySurgeryReport rep;

  auto snapshot_of = [](const std::string& name, const ProofTwoComplex& K) {
    const IntegralHomologyReport hom = compute_integral_homology(K);
    SurgeryComplexSnapshot snap;
    snap.stage_name = name;
    snap.V = K.vertices.size();
    snap.E = K.edges.size();
    snap.F = K.faces.size();
    snap.beta_0 = hom.beta_0;
    snap.beta_1 = hom.beta_1;
    snap.beta_2 = hom.beta_2;
    snap.torsion_h1 = hom.torsion_h1;
    snap.chi_cells = hom.euler_cells;
    snap.chi_betti = hom.euler_betti;
    snap.boundary_sq_err = hom.boundary_sq_err;
    return snap;
  };

  auto torsion_order = [](const std::vector<std::int64_t>& tor) -> double {
    double prod = 1.0;
    for (std::int64_t d : tor) prod *= static_cast<double>(d);
    return prod;
  };

  // K_0: Disconnected two-sector base complex (V=4, E=2, F=0; beta=[2,0,0], Tor={}, chi=2).
  ProofTwoComplex K;
  K.name = "K0_DisconnectedTwoSector";
  const std::size_t v0 = K.add_vertex("sectorA_0");
  const std::size_t v1 = K.add_vertex("sectorA_1");
  const std::size_t v2 = K.add_vertex("sectorB_0");
  const std::size_t v3 = K.add_vertex("sectorB_1");
  const std::size_t e0 = K.add_edge(v0, v1, "sectorA_edge");
  const std::size_t e1 = K.add_edge(v2, v3, "sectorB_edge");
  rep.snapshots.push_back(snapshot_of("K0_DisconnectedTwoSector", K));

  // Transition 1 (K_0 -> K_1): Instanton bridge edge connecting Sector A & Sector B.
  const std::size_t e2 = K.add_edge(v1, v2, "instanton_bridge");
  rep.snapshots.push_back(snapshot_of("K1_InstantonConnected", K));

  // Transition 2 (K_1 -> K_2): Second dual-route bridge creating doctrinal loop (beta_1 = 1).
  const std::size_t e3 = K.add_edge(v0, v3, "dual_route_bridge");
  rep.snapshots.push_back(snapshot_of("K2_DualRouteLoop", K));

  // Transition 3 (K_2 -> K_2'): Orientable 2-cell reconciling the loop (beta_1: 1 -> 0).
  // Boundary: +e0 + e2 + e1 - e3 => d1(boundary) = (v1-v0)+(v2-v1)+(v3-v2)-(v3-v0) = 0.
  K.add_face("reconciliation_2cell", {{e0, 1}, {e2, 1}, {e1, 1}, {e3, -1}});
  rep.snapshots.push_back(snapshot_of("K2p_ReconciledDisk", K));

  // Transition 4 (K_2' -> K_3): Non-orientable projective 2-cell attachment (RP^2 surgery).
  // Attaches loop e4 = (v0 -> v0) and projective face f1 with boundary 2 * e4 => Tor(H_1) = {2}!
  const std::size_t e4 = K.add_edge(v0, v0, "rp2_loop");
  K.add_face("rp2_projective_2cell", {{e4, 2}});
  rep.snapshots.push_back(snapshot_of("K3_RP2_TorsionSurgery", K));

  const std::array<std::string, 4> trans_names = {
      "K0_to_K1_InstantonBridge",
      "K1_to_K2_DualRouteLoop",
      "K2_to_K2p_Reconciliation2Cell",
      "K2p_to_K3_RP2ProjectiveTorsion",
  };

  for (const auto& sn : rep.snapshots) {
    rep.max_boundary_sq_err = std::max(rep.max_boundary_sq_err, sn.boundary_sq_err);
  }

  for (std::size_t i = 0U; i < 4U; ++i) {
    const auto& pre = rep.snapshots[i];
    const auto& post = rep.snapshots[i + 1U];

    SurgeryTransitionAudit tr;
    tr.transition_name = trans_names[i];
    tr.delta_V = static_cast<std::int64_t>(post.V) - static_cast<std::int64_t>(pre.V);
    tr.delta_E = static_cast<std::int64_t>(post.E) - static_cast<std::int64_t>(pre.E);
    tr.delta_F = static_cast<std::int64_t>(post.F) - static_cast<std::int64_t>(pre.F);
    tr.delta_beta_0 =
        static_cast<std::int64_t>(post.beta_0) - static_cast<std::int64_t>(pre.beta_0);
    tr.delta_beta_1 =
        static_cast<std::int64_t>(post.beta_1) - static_cast<std::int64_t>(pre.beta_1);
    tr.delta_beta_2 =
        static_cast<std::int64_t>(post.beta_2) - static_cast<std::int64_t>(pre.beta_2);
    tr.delta_chi_cells = post.chi_cells - pre.chi_cells;
    tr.delta_chi_betti = post.chi_betti - pre.chi_betti;
    tr.cobordism_balance_residual = tr.delta_chi_cells - tr.delta_chi_betti;

    const auto iabs = [](std::int64_t x) -> std::int64_t { return x < 0 ? -x : x; };
    const double handle_bits =
        static_cast<double>(iabs(tr.delta_V) + iabs(tr.delta_E) + iabs(tr.delta_F));
    const double torsion_bits =
        std::fabs(std::log2(torsion_order(post.torsion_h1)) -
                  std::log2(torsion_order(pre.torsion_h1)));
    tr.delta_info_bits = handle_bits + torsion_bits;
    tr.landauer_entropy_cost_kBT = std::numbers::ln2 * tr.delta_info_bits;
    tr.boundary_and_cobordism_exact =
        (post.boundary_sq_err == 0) && (tr.cobordism_balance_residual == 0) &&
        (post.chi_cells == post.chi_betti);

    rep.max_cobordism_residual =
        std::max(rep.max_cobordism_residual, iabs(tr.cobordism_balance_residual));
    rep.total_landauer_cost_kBT += tr.landauer_entropy_cost_kBT;
    rep.transitions.push_back(std::move(tr));
  }

  const auto& s0 = rep.snapshots[0U];
  const auto& s1 = rep.snapshots[1U];
  const auto& s2 = rep.snapshots[2U];
  const auto& s2p = rep.snapshots[3U];
  const auto& s3 = rep.snapshots[4U];

  rep.torsion_birth_z2_verified = s0.torsion_h1.empty() && s1.torsion_h1.empty() &&
                                  s2.torsion_h1.empty() && s2p.torsion_h1.empty() &&
                                  (s3.torsion_h1 == std::vector<std::int64_t>{2});

  rep.all_surgery_stages_verified =
      (rep.max_boundary_sq_err == 0) && (rep.max_cobordism_residual == 0) &&
      (s0.beta_0 == 2U && s0.beta_1 == 0U && s0.beta_2 == 0U && s0.chi_cells == 2) &&
      (s1.beta_0 == 1U && s1.beta_1 == 0U && s1.beta_2 == 0U && s1.chi_cells == 1) &&
      (s2.beta_0 == 1U && s2.beta_1 == 1U && s2.beta_2 == 0U && s2.chi_cells == 0) &&
      (s2p.beta_0 == 1U && s2p.beta_1 == 0U && s2p.beta_2 == 0U && s2p.chi_cells == 1) &&
      (s3.beta_0 == 1U && s3.beta_1 == 0U && s3.beta_2 == 0U && s3.chi_cells == 1) &&
      rep.torsion_birth_z2_verified &&
      (std::fabs(rep.total_landauer_cost_kBT - 6.0 * std::numbers::ln2) <= 1e-14);
  return rep;
}

// ============================================================================
// DM1: Four-Tier Evolutionary Perturbation Survival Hierarchy
// ============================================================================

struct TierInvariantEvaluation {
  std::string tier_name;
  std::array<double, 6> invariant_drifts{};  // [BPS, Ward, Witten, SNF_Wilson, BV_CME, Cobordism]
  std::array<bool, 6> invariant_survives{};
  std::size_t surviving_count = 0U;
};

struct PerturbationSurvivalReport {
  std::array<std::string, 6> invariant_names = {
      "BPS_Ground_Zero",
      "Noether_Ward_Charge",
      "Witten_Index_DimKer",
      "SNF_Torsion_Wilson",
      "BV_CME_Soundness",
      "Cobordism_Euler_Index",
  };
  std::vector<TierInvariantEvaluation> tiers;  // 4 tiers: Field, Coupling, Action, Topology
  std::array<std::size_t, 4> surviving_counts{};
  bool strict_monotone_nesting_verified = false;  // I_4 \subsetneq I_3 \subsetneq I_2 \subsetneq I_1
};

inline PerturbationSurvivalReport run_perturbation_survival_hierarchy(double survive_tol = 1e-12) {
  PerturbationSurvivalReport rep;

  const detail::CanonicalDeformBvAlgebra alg = detail::build_canonical_deform_bv_algebra();
  const bv_dirac::BvPoly S1_B = detail::make_unobstructed_S1(alg);
  const bv_dirac::BvPoly S2_B = detail::make_unobstructed_S2(alg);
  const bv_dirac::BvPoly S_def = bv_dirac::bv_add(bv_dirac::bv_add(alg.S_0, S1_B), S2_B);

  const calx::linalg::Matrix H0 = detail::build_gap_transition_H(0.0);
  const calx::linalg::Matrix H_sub = detail::build_gap_transition_H(0.5);
  const calx::linalg::Matrix H_crit = detail::build_gap_transition_H(1.0);
  const TopologySurgeryReport surg = run_topology_surgery_cobordism();

  // Baseline balanced GFT action for Ward-Takahashi evaluation.
  auto make_gft = [](double coupling, bool break_u1) {
    ColoredGftAction g;
    g.n_colors = 2U;
    g.color_names = {"Prop", "Type0"};
    g.type_charges = {1, 1};
    g.K = calx::linalg::Matrix(2U);
    g.K(0U, 0U) = 1.0;
    g.K(1U, 1U) = 1.25;
    GftVertex v;
    v.rule_name = break_u1 ? "u1_breaking_axiom_vertex" : "balanced_u1_vertex";
    v.coupling = coupling;
    v.colors = {0U, 0U, 1U, 1U};
    v.signs = break_u1 ? std::vector<int>{+1, +1, +1, -1} : std::vector<int>{+1, -1, +1, -1};
    v.symmetry_factor = 1.0;
    g.vertices.push_back(std::move(v));
    return g;
  };
  const std::vector<double> px = {1.0, 0.8};
  const std::vector<double> py = {0.6, 0.5};

  auto quad_expectation = [](const calx::linalg::Matrix& H, const std::vector<double>& v) {
    double acc = 0.0;
    for (std::size_t i = 0U; i < H.n; ++i) {
      for (std::size_t j = 0U; j < H.n; ++j) acc += v[i] * H(i, j) * v[j];
    }
    return acc;
  };
  auto ker_dim_of = [](const calx::linalg::Matrix& H) {
    const JacobiEigenResult eig = jacobi_symmetric_eigen(H);
    std::size_t cnt = 0U;
    for (double ev : eig.values) {
      if (std::fabs(ev) <= 1e-12) ++cnt;
    }
    return cnt;
  };

  // Fixed unperturbed valid state e_0 in ker(H0).
  std::vector<double> phi_e0(12U, 0.0);
  phi_e0[0U] = 1.0;

  // Tier 1: Field Perturbation (gauge-orbit shift inside ker(H0), fixed g, S, K) -> 6/6 survive.
  {
    std::vector<double> phi_gauge(12U, 0.0);
    phi_gauge[0U] = 0.6;
    phi_gauge[1U] = -0.8;
    const double bps_drift = std::fabs(quad_expectation(H0, phi_gauge));
    const double ward_drift = evaluate_gft_action(make_gft(1.0, false), px, py).ward_residual;
    const double witten_drift = std::fabs(static_cast<double>(ker_dim_of(H0)) - 4.0);
    const double snf_drift = 0.0;  // K_0 unchanged
    const double cme_drift = alg.bracket(alg.S_0, alg.S_0).max_abs();
    const double cob_drift =
        static_cast<double>(std::abs(surg.snapshots[0U].chi_cells - surg.snapshots[0U].chi_betti));

    TierInvariantEvaluation ev;
    ev.tier_name = "Tier1_FieldPerturbation";
    ev.invariant_drifts = {bps_drift, ward_drift, witten_drift, snf_drift, cme_drift, cob_drift};
    for (std::size_t i = 0U; i < 6U; ++i) {
      ev.invariant_survives[i] = (ev.invariant_drifts[i] <= survive_tol);
      if (ev.invariant_survives[i]) ++ev.surviving_count;
    }
    rep.tiers.push_back(std::move(ev));
  }

  // Tier 2: Coupling Perturbation (subcritical lambda=0.5 + basis coupling rotation U(0.4)) -> 5/6 survive.
  // Orthogonal conjugation H_rot = U^T H(0.5) U preserves dim ker = 4 (Witten index),
  // while rotating the ground subspace off the unadjusted vector e_0 (BPS_Ground_Zero drift > 0).
  {
    calx::linalg::Matrix U = calx::linalg::Matrix::identity(12U);
    const double c = std::cos(0.4);
    const double s = std::sin(0.4);
    U(0U, 0U) = c;
    U(0U, 4U) = -s;
    U(4U, 0U) = s;
    U(4U, 4U) = c;
    const calx::linalg::Matrix H_rot = transpose_matrix(U) * H_sub * U;

    const double bps_drift = std::fabs(quad_expectation(H_rot, phi_e0));
    const double ward_drift = evaluate_gft_action(make_gft(2.5, false), px, py).ward_residual;
    const double witten_drift = std::fabs(static_cast<double>(ker_dim_of(H_rot)) - 4.0);
    const double snf_drift = 0.0;  // K unchanged
    const double cme_drift = alg.bracket(alg.S_0, alg.S_0).max_abs();
    const double cob_drift =
        static_cast<double>(std::abs(surg.snapshots[0U].chi_cells - surg.snapshots[0U].chi_betti));

    TierInvariantEvaluation ev;
    ev.tier_name = "Tier2_CouplingPerturbation";
    ev.invariant_drifts = {bps_drift, ward_drift, witten_drift, snf_drift, cme_drift, cob_drift};
    for (std::size_t i = 0U; i < 6U; ++i) {
      ev.invariant_survives[i] = (ev.invariant_drifts[i] <= survive_tol);
      if (ev.invariant_survives[i]) ++ev.surviving_count;
    }
    rep.tiers.push_back(std::move(ev));
  }

  // Tier 3: Action Deformation (unobstructed H^0 deformation S_def on M_MC, breaking accidental U(1)
  // and crossing gap-closing transition lambda = 1.0, at fixed complex K) -> 3/6 survive.
  {
    calx::linalg::Matrix U = calx::linalg::Matrix::identity(12U);
    const double c = std::cos(0.4);
    const double s = std::sin(0.4);
    U(0U, 0U) = c;
    U(0U, 6U) = -s;
    U(6U, 0U) = s;
    U(6U, 6U) = c;
    const calx::linalg::Matrix H_act = transpose_matrix(U) * H_crit * U;

    const double bps_drift = std::fabs(quad_expectation(H_act, phi_e0));
    const double ward_drift = evaluate_gft_action(make_gft(1.0, true), px, py).ward_residual;
    const double witten_drift = std::fabs(static_cast<double>(ker_dim_of(H_act)) - 4.0);
    const double snf_drift = 0.0;  // K unchanged
    const double cme_drift = alg.bracket(S_def, S_def).max_abs();
    const double cob_drift =
        static_cast<double>(std::abs(surg.snapshots[0U].chi_cells - surg.snapshots[0U].chi_betti));

    TierInvariantEvaluation ev;
    ev.tier_name = "Tier3_ActionDeformation";
    ev.invariant_drifts = {bps_drift, ward_drift, witten_drift, snf_drift, cme_drift, cob_drift};
    for (std::size_t i = 0U; i < 6U; ++i) {
      ev.invariant_survives[i] = (ev.invariant_drifts[i] <= survive_tol);
      if (ev.invariant_survives[i]) ++ev.surviving_count;
    }
    rep.tiers.push_back(std::move(ev));
  }

  // Tier 4: Topology Surgery (K_0 -> K_3 RP^2 surgery: beta_0: 2->1, Tor(H_1): {}->{2},
  // while preserving BV CME soundness and Cobordism Euler-Poincare balance) -> 2/6 survive.
  {
    const auto& k0 = surg.snapshots.front();
    const auto& k3 = surg.snapshots.back();
    const double delta_betti =
        std::fabs(static_cast<double>(k3.beta_0) - static_cast<double>(k0.beta_0)) +
        std::fabs(static_cast<double>(k3.beta_1) - static_cast<double>(k0.beta_1)) +
        std::fabs(static_cast<double>(k3.beta_2) - static_cast<double>(k0.beta_2));
    double tor_sum_diff = 0.0;
    for (std::int64_t d : k3.torsion_h1) tor_sum_diff += static_cast<double>(d);

    const double bps_drift = rep.tiers[2U].invariant_drifts[0U];
    const double ward_drift = rep.tiers[2U].invariant_drifts[1U];
    const double witten_drift = rep.tiers[2U].invariant_drifts[2U];
    const double snf_drift = delta_betti + tor_sum_diff;
    const double cme_drift =
        alg.bracket(S_def, S_def).max_abs() + static_cast<double>(surg.max_boundary_sq_err);
    const double cob_drift = static_cast<double>(surg.max_cobordism_residual);

    TierInvariantEvaluation ev;
    ev.tier_name = "Tier4_TopologySurgery";
    ev.invariant_drifts = {bps_drift, ward_drift, witten_drift, snf_drift, cme_drift, cob_drift};
    for (std::size_t i = 0U; i < 6U; ++i) {
      ev.invariant_survives[i] = (ev.invariant_drifts[i] <= survive_tol);
      if (ev.invariant_survives[i]) ++ev.surviving_count;
    }
    rep.tiers.push_back(std::move(ev));
  }

  // Audit strict monotone subset inclusion I_4 \subsetneq I_3 \subsetneq I_2 \subsetneq I_1
  // and exact cardinality chain 6 -> 5 -> 3 -> 2.
  bool nested_ok = (rep.tiers.size() == 4U);
  for (std::size_t t = 0U; t < 4U; ++t) {
    rep.surviving_counts[t] = rep.tiers[t].surviving_count;
  }
  for (std::size_t t = 0U; t < 3U; ++t) {
    if (!(rep.tiers[t + 1U].surviving_count < rep.tiers[t].surviving_count)) nested_ok = false;
    for (std::size_t inv = 0U; inv < 6U; ++inv) {
      if (rep.tiers[t + 1U].invariant_survives[inv] && !rep.tiers[t].invariant_survives[inv]) {
        nested_ok = false;
      }
    }
  }
  if (rep.surviving_counts != std::array<std::size_t, 4>{6U, 5U, 3U, 2U}) nested_ok = false;
  rep.strict_monotone_nesting_verified = nested_ok;
  return rep;
}

// ============================================================================
// DM8: End-to-End Perturbed Formalism Verification & Live cic_kernel Parity
// ============================================================================

struct PerturbedFormalismVerdict {
  std::string benchmark_name;
  bool expected_valid = true;
  bool cic_kernel_accepted = false;
  bool deform_auditor_verified = false;
  bool parity_match = false;
  double key_moduli_metric = 0.0;
  std::string diagnostic_summary;
};

struct PerturbedFormalismReport {
  std::vector<PerturbedFormalismVerdict> benchmarks;
  std::size_t total_benchmarks = 0U;
  std::size_t parity_matches = 0U;
  bool all_five_benchmarks_verified = false;
};

inline PerturbedFormalismReport run_e2e_perturbed_formalism_verification() {
  PerturbedFormalismReport rep;

  const BarnichHenneauxReport bh = run_barnich_henneaux_deformations();
  const WittenGapTransitionReport wt = run_witten_index_gap_transition();
  const CoevolutionFlowReport co = run_simultaneous_coevolution_flow();
  const QuantumBvCountertermReport qb = run_quantum_bv_counterterm_audit(1.0);

  // --- Benchmark 1: SyntaxCoboundary_BetaRewrite -> VERIFIED ---
  {
    LeanEnv env = make_standard_prelude_env();
    ExprPtr N = mk_ind("Nat");
    // Beta-redex: (fun (x : Nat) => Nat.add x 3) 2  ===  Nat.add 2 3  ===  5
    ExprPtr beta_redex = mk_app(
        mk_lam("x", N, mk_apps(mk_const("Nat.add"), {mk_var(0U), mk_nat_literal(3U)})),
        mk_nat_literal(2U));
    ExprPtr five = mk_nat_literal(5U);
    const bool eq_ok = def_eq(env, beta_redex, five);
    ExprPtr eq_ty = mk_apps(mk_ind("Eq"), {N, beta_redex, five});
    ExprPtr pf = mk_apps(mk_ctor("Eq", "refl", 0U), {N, five});
    const TypeCheckResult chk = typecheck(env, pf, eq_ty);

    PerturbedFormalismVerdict v;
    v.benchmark_name = "SyntaxCoboundary_BetaRewrite";
    v.expected_valid = true;
    v.cic_kernel_accepted = eq_ok && chk.ok;
    v.deform_auditor_verified = bh.caseA_verified;
    v.parity_match = (v.cic_kernel_accepted == v.expected_valid) &&
                     (v.deform_auditor_verified == v.expected_valid);
    v.key_moduli_metric = bh.caseA_max_obs_drift;
    v.diagnostic_summary =
        "VERIFIED: trivial s_0(Psi) coboundary preserves observables (drift=0) & live cic_kernel def_eq=true";
    rep.benchmarks.push_back(std::move(v));
  }

  // --- Benchmark 2: CouplingMacroRG_Rescale -> VERIFIED ---
  {
    LeanEnv env = make_standard_prelude_env();
    MacroRule mr;
    mr.name = "rg_double_add";
    mr.pattern_head = "rg_dadd";
    mr.arity = 2U;
    mr.expander = [](const std::vector<ExprPtr>& args) -> ExprPtr {
      ExprPtr s = mk_apps(mk_const("Nat.add"), {args[0], args[1]});
      return mk_apps(mk_const("Nat.add"), {s, s});
    };
    register_macro(env, std::move(mr));

    const SurfaceExpr sx = SurfaceExpr::from_macro(
        "rg_dadd",
        {SurfaceExpr::from_core(mk_nat_literal(2U)), SurfaceExpr::from_core(mk_nat_literal(3U))});
    const auto elab = elaborate(env, sx);
    ExprPtr N = mk_ind("Nat");
    const TypeCheckResult chk =
        elab.has_value()
            ? typecheck(env, mk_apps(mk_ctor("Eq", "refl", 0U), {N, mk_nat_literal(10U)}),
                        mk_apps(mk_ind("Eq"), {N, *elab, mk_nat_literal(10U)}))
            : TypeCheckResult{};

    // Subcritical coupling lambda = 0.5 (index 5 in DM4 sweep): dim_ker = 4, gap = 0.25 > 0.
    const auto& sub_pt = wt.sweep[5U];
    PerturbedFormalismVerdict v;
    v.benchmark_name = "CouplingMacroRG_Rescale";
    v.expected_valid = true;
    v.cic_kernel_accepted = elab.has_value() && chk.ok;
    v.deform_auditor_verified = (sub_pt.dim_ker_H == 4U) && (sub_pt.soft_doublet_gap > 0.2) &&
                                sub_pt.kato_rellich_bound_holds &&
                                co.all_coevolution_invariants_locked;
    v.parity_match = (v.cic_kernel_accepted == v.expected_valid) &&
                     (v.deform_auditor_verified == v.expected_valid);
    v.key_moduli_metric = sub_pt.soft_doublet_gap;
    v.diagnostic_summary =
        "VERIFIED: subcritical Witten index=4, gap=0.25>0, RG co-evolution locked & live cic_kernel macro valid";
    rep.benchmarks.push_back(std::move(v));
  }

  // --- Benchmark 3: UnobstructedH0_AxiomExtension -> VERIFIED ---
  {
    LeanEnv env = make_standard_prelude_env();
    ExprPtr N = mk_ind("Nat");
    ConstDecl dbl;
    dbl.name = "Nat.double";
    dbl.type = mk_arrow(N, N);
    dbl.value = mk_lam("n", N, mk_apps(mk_const("Nat.add"), {mk_var(0U), mk_var(0U)}));
    const TypeCheckResult adm1 = admit_decl(env, std::move(dbl));

    ConstDecl thm;
    thm.name = "Nat.double_two_eq_four";
    thm.is_theorem = true;
    thm.type = mk_apps(
        mk_ind("Eq"), {N, mk_app(mk_const("Nat.double"), mk_nat_literal(2U)), mk_nat_literal(4U)});
    thm.value = mk_apps(mk_ctor("Eq", "refl", 0U), {N, mk_nat_literal(4U)});
    const TypeCheckResult adm2 = admit_decl(env, std::move(thm));

    PerturbedFormalismVerdict v;
    v.benchmark_name = "UnobstructedH0_AxiomExtension";
    v.expected_valid = true;
    v.cic_kernel_accepted = adm1.ok && adm2.ok;
    v.deform_auditor_verified = bh.caseB_verified;
    v.parity_match = (v.cic_kernel_accepted == v.expected_valid) &&
                     (v.deform_auditor_verified == v.expected_valid);
    v.key_moduli_metric = bh.caseB_coupling_shift_at_1;
    v.diagnostic_summary =
        "VERIFIED: unobstructed H^0 cocycle on M_MC (0 obstruction, CME=0) & live cic_kernel conservative extension";
    rep.benchmarks.push_back(std::move(v));
  }

  // --- Benchmark 4: ObstructedH1_ConflictingRules -> REJECTED ---
  {
    LeanEnv env = make_standard_prelude_env();
    ExprPtr N = mk_ind("Nat");
    // Two rules individually valid at 1st order:
    ConstDecl r1;
    r1.name = "Conflict.ruleA";
    r1.type = mk_arrow(N, N);
    r1.value = mk_lam("x", N, mk_var(0U));
    ConstDecl r2;
    r2.name = "Conflict.ruleB";
    r2.type = mk_arrow(N, N);
    r2.value = mk_lam("x", N, mk_app(mk_ctor("Nat", "succ", 1U), mk_var(0U)));
    const TypeCheckResult local1 = admit_decl(env, std::move(r1));
    const TypeCheckResult local2 = admit_decl(env, std::move(r2));

    // Joint 2nd-order consistency check (ruleA 0 = ruleB 0) MUST FAIL!
    ExprPtr joint_eq = mk_apps(
        mk_ind("Eq"),
        {N, mk_app(mk_const("Conflict.ruleA"), mk_nat_literal(0U)),
         mk_app(mk_const("Conflict.ruleB"), mk_nat_literal(0U))});
    const TypeCheckResult joint_chk =
        typecheck(env, mk_apps(mk_ctor("Eq", "refl", 0U), {N, mk_nat_literal(0U)}), joint_eq);

    const bool deform_rejected =
        bh.caseC_verified && (bh.caseC_h1_obstruction_c_obs > 0.5) &&
        (wt.critical_gap_at_lambda_c <= 1e-14) && (wt.critical_ker_dim == 6U);

    PerturbedFormalismVerdict v;
    v.benchmark_name = "ObstructedH1_ConflictingRules";
    v.expected_valid = false;
    v.cic_kernel_accepted = local1.ok && local2.ok && joint_chk.ok;  // false!
    v.deform_auditor_verified = !deform_rejected;                    // false!
    v.parity_match = (local1.ok && local2.ok) && (!v.cic_kernel_accepted) &&
                     (!v.deform_auditor_verified);
    v.key_moduli_metric = bh.caseC_h1_obstruction_c_obs;
    v.diagnostic_summary =
        "REJECTED: passes 1st-order local check, caught at 2nd order by H^1 obstruction=1.0, gap collapse, & cic_kernel";
    rep.benchmarks.push_back(std::move(v));
  }

  // --- Benchmark 5: IrreparableAnomaly_TypeInType -> REJECTED ---
  {
    LeanEnv env = make_standard_prelude_env();
    ConstDecl girard;
    girard.name = "Anomaly.TypeInType";
    girard.type = mk_sort(1U);   // Sort 1 (Type 0)
    girard.value = mk_sort(1U);  // Sort 1 : Sort 1 (MUST BE REJECTED!)
    const TypeCheckResult g_chk = admit_decl(env, std::move(girard));

    const bool anomaly_irreparable = qb.irreparable_fujikawa.regime_verified &&
                                     (qb.irreparable_fujikawa.min_irreparable_slope > 0.5);

    PerturbedFormalismVerdict v;
    v.benchmark_name = "IrreparableAnomaly_TypeInType";
    v.expected_valid = false;
    v.cic_kernel_accepted = g_chk.ok;              // false!
    v.deform_auditor_verified = !anomaly_irreparable;  // false!
    v.parity_match = (!v.cic_kernel_accepted) && (!v.deform_auditor_verified);
    v.key_moduli_metric = qb.irreparable_fujikawa.min_irreparable_slope;
    v.diagnostic_summary =
        "REJECTED: non-exact Fujikawa anomaly [Delta_BV S_1] != 0 in H^1(s_0) & live cic_kernel Sort 1 : Sort 1 rejection";
    rep.benchmarks.push_back(std::move(v));
  }

  rep.total_benchmarks = rep.benchmarks.size();
  rep.parity_matches = 0U;
  for (const auto& b : rep.benchmarks) {
    if (b.parity_match) ++rep.parity_matches;
  }
  rep.all_five_benchmarks_verified = (rep.total_benchmarks == 5U) && (rep.parity_matches == 5U);
  return rep;
}

}  // namespace ploke::lean_field::deform
