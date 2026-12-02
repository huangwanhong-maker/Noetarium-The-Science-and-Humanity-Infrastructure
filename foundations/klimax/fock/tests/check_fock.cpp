// Comprehensive pure C++20 verification suite for klimax::fock (ADR 0193):
// Graded Fock space dimensions & basis tables (FreeNonCommutative & SymmetricBosonic),
// exact creation/annihilation adjointness, Cuntz-Toeplitz & Bosonic CCR identities,
// word-order non-commutativity vs. bosonic commutativity, symbolic quotienting
// (degree truncation Q_{<= K} & second-quantized vocabulary coarsening Gamma(P_V)),
// relational-to-manifestational crystallization functor, norm comparison / commutator
// clash diagnostics, and strict edge-case / overflow-guard / zero-NaN-Inf verification.

#include <klimax/fock.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace klimax::fock;

namespace {

template <class Fn>
bool throws_invalid(Fn&& fn) {
  try {
    fn();
  } catch (const std::invalid_argument&) {
    return true;
  } catch (...) {
    return false;
  }
  return false;
}

bool all_finite(const FockState& s) {
  for (double a : s.amps) {
    if (!std::isfinite(a)) {
      return false;
    }
  }
  return true;
}

bool report_finite(const QuotientReport& r) {
  return all_finite(r.quotiented_state) && std::isfinite(r.retained_norm_sq) &&
         std::isfinite(r.quotient_distortion) && std::isfinite(r.complexity_before) &&
         std::isfinite(r.complexity_after) && std::isfinite(r.entropy_before) &&
         std::isfinite(r.entropy_after) && std::isfinite(r.fidelity_to_original);
}

bool comparison_finite(const NormComparisonReport& r) {
  return std::isfinite(r.overlap_fidelity) && std::isfinite(r.trace_distance) &&
         std::isfinite(r.commutator_clash_norm) && std::isfinite(r.vacuum_silence_a) &&
         std::isfinite(r.vacuum_silence_b) && std::isfinite(r.complexity_a) &&
         std::isfinite(r.complexity_b);
}

double vec_dot(const std::vector<double>& a, const std::vector<double>& b) {
  double s = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    s += a[i] * b[i];
  }
  return s;
}

double vec_norm_sq(const std::vector<double>& a) { return vec_dot(a, a); }

FockState make_deterministic_state(const FockSpace& space, double phase = 0.0) {
  FockState st = zero_state(space);
  for (int i = 0; i < space.total_dim; ++i) {
    st.amps[static_cast<std::size_t>(i)] =
        std::sin(0.61 * static_cast<double>(i + 1) + phase) +
        0.25 * std::cos(0.37 * static_cast<double>(i + 3) - phase);
  }
  return normalize(st);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // (A) Graded Symbolic Fock Space Dimensions, Basis Tables & State Diagnostics
  // =========================================================================

  // 1. FreeNonCommutative exact dimension & sector sizes for (d=3, N_max=3).
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const bool dims_ok = (f.total_dim == 40) &&
                         (f.sector_dims == std::vector<int>{1, 3, 9, 27}) &&
                         (f.sector_offsets == std::vector<int>{0, 1, 4, 13, 40});
    s.require("free_fock_dim_3_3", dims_ok, "total_dim=" + std::to_string(f.total_dim));
  }

  // 2. FreeNonCommutative exact dimension for (d=4, N_max=5): sum_{n=0}^5 4^n = 1365.
  {
    const FockSpace f = make_fock_space(4, 5, FockStatistics::FreeNonCommutative);
    s.require("free_fock_dim_4_5", f.total_dim == 1365 && f.sector_dims[5] == 1024,
              "total_dim=" + std::to_string(f.total_dim));
  }

  // 3. SymmetricBosonic exact dimension & sector sizes for (d=3, N_max=3): C(6,3) = 20.
  {
    const FockSpace b = make_fock_space(3, 3, FockStatistics::SymmetricBosonic);
    const bool dims_ok = (b.total_dim == 20) &&
                         (b.sector_dims == std::vector<int>{1, 3, 6, 10}) &&
                         (b.sector_offsets == std::vector<int>{0, 1, 4, 10, 20});
    s.require("bosonic_fock_dim_3_3", dims_ok, "total_dim=" + std::to_string(b.total_dim));
  }

  // 4. SymmetricBosonic exact binomial dimensions C(8,4)=70 and C(9,4)=126.
  {
    const FockSpace b44 = make_fock_space(4, 4, FockStatistics::SymmetricBosonic);
    const FockSpace b54 = make_fock_space(5, 4, FockStatistics::SymmetricBosonic);
    s.require("bosonic_fock_dim_4_4_and_5_4", b44.total_dim == 70 && b54.total_dim == 126,
              "dim(4,4)=" + std::to_string(b44.total_dim) +
                  ", dim(5,4)=" + std::to_string(b54.total_dim));
  }

  // 5. FreeNonCommutative basis table & lookup_word bijection.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    bool bijection_ok = true;
    for (int idx = 0; idx < f.total_dim; ++idx) {
      const auto& w = f.basis_words[static_cast<std::size_t>(idx)];
      if (static_cast<int>(w.size()) != f.basis_degrees[static_cast<std::size_t>(idx)]) {
        bijection_ok = false;
      }
      if (lookup_word(f, w) != idx) {
        bijection_ok = false;
      }
    }
    const bool order_distinct = (lookup_word(f, {0, 2}) != lookup_word(f, {2, 0})) &&
                                (lookup_word(f, {0, 1, 2, 0}) == -1);
    s.require("free_basis_lookup_bijection", bijection_ok && order_distinct,
              "all 40 words bijective and order-distinct");
  }

  // 6. SymmetricBosonic basis table, occupation_of, lookup_occupation & order-invariant lookup_word.
  {
    const FockSpace b = make_fock_space(3, 3, FockStatistics::SymmetricBosonic);
    bool bijection_ok = true;
    for (int idx = 0; idx < b.total_dim; ++idx) {
      const std::vector<int> occ = occupation_of(b, idx);
      int sum_occ = 0;
      for (int k : occ) {
        sum_occ += k;
      }
      if (sum_occ != b.basis_degrees[static_cast<std::size_t>(idx)]) {
        bijection_ok = false;
      }
      if (lookup_occupation(b, occ) != idx) {
        bijection_ok = false;
      }
    }
    const bool order_inv = (lookup_word(b, {2, 0, 1}) == lookup_word(b, {0, 1, 2})) &&
                           (lookup_word(b, {1, 2, 0}) == lookup_occupation(b, {1, 1, 1})) &&
                           (lookup_occupation(b, {2, 2, 0}) == -1);
    s.require("bosonic_basis_lookup_bijection", bijection_ok && order_inv,
              "all 20 occupation states bijective and order-invariant");
  }

  // 7. Vacuum state diagnostics: norm=1, w_0=1, w_{n>0}=0, <N>=0, H_sym=0 (Free & Bosonic).
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockSpace b = make_fock_space(3, 3, FockStatistics::SymmetricBosonic);
    const FockState vf = vacuum(f);
    const FockState vb = vacuum(b);
    const auto wf = sector_weights(f, vf);
    const auto wb = sector_weights(b, vb);
    const double err =
        std::max({std::fabs(norm(vf) - 1.0), std::fabs(vacuum_silence_weight(f, vf) - 1.0),
                  std::fabs(wf[0] - 1.0), wf[1], wf[2], wf[3], expected_complexity(f, vf),
                  shannon_entropy(vf), std::fabs(norm(vb) - 1.0),
                  std::fabs(vacuum_silence_weight(b, vb) - 1.0), std::fabs(wb[0] - 1.0), wb[1],
                  wb[2], wb[3], expected_complexity(b, vb), shannon_entropy(vb)});
    s.check("vacuum_state_diagnostics", err, 1e-14);
  }

  // 8. Multi-sector superposition diagnostics: exact weights, <N>, and analytic Shannon entropy.
  {
    const FockSpace f = make_fock_space(2, 3, FockStatistics::FreeNonCommutative);
    // Amplitudes with probabilities p = {1/2 (deg 0), 1/4 (deg 1), 1/8 (deg 2), 1/8 (deg 3)}.
    FockState psi = zero_state(f);
    psi.amps[0] = std::sqrt(0.5);
    psi.amps[static_cast<std::size_t>(lookup_word(f, {1}))] = std::sqrt(0.25);
    psi.amps[static_cast<std::size_t>(lookup_word(f, {0, 1}))] = std::sqrt(0.125);
    psi.amps[static_cast<std::size_t>(lookup_word(f, {1, 0, 1}))] = std::sqrt(0.125);

    const auto w = sector_weights(f, psi);
    const double n_exp = expected_complexity(f, psi);
    const double n_op = inner_product(psi, apply_number_operator(f, psi));
    const double n_analytic = 0.0 * 0.5 + 1.0 * 0.25 + 2.0 * 0.125 + 3.0 * 0.125;  // 0.875
    const double h_sym = shannon_entropy(psi);
    const double h_analytic =
        -(0.5 * std::log(0.5) + 0.25 * std::log(0.25) + 2.0 * 0.125 * std::log(0.125));
    const double err = std::max(
        {std::fabs(w[0] - 0.5), std::fabs(w[1] - 0.25), std::fabs(w[2] - 0.125),
         std::fabs(w[3] - 0.125), std::fabs(n_exp - n_analytic), std::fabs(n_op - n_analytic),
         std::fabs(h_sym - h_analytic)});
    s.check("superposition_weights_complexity_entropy", err, 1e-14);
  }

  // =========================================================================
  // (B1) Exact Creation & Annihilation Algebra in FreeNonCommutative Mode
  // =========================================================================

  // 9. Free vacuum annihilation a(u)|0> = 0 and top-degree truncation a^+(u)|w_{N_max}> = 0.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const std::vector<double> u = {0.7, -1.2, 0.5};
    const FockState vac_ann = apply_annihilate(f, vacuum(f), u);
    const FockState top_state = basis_state(f, lookup_word(f, {2, 1, 0}));
    const FockState top_create = apply_create(f, top_state, u);
    s.check("free_vacuum_annihilation_and_truncation",
            std::max(norm(vac_ann), norm(top_create)), 1e-15);
  }

  // 10. Free exact adjointness |<phi, a^+(u)psi> - <a(u)phi, psi>| < 1e-13 across ALL 40x40 pairs.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const std::vector<double> u = {0.8, -0.5, 1.1};
    const std::vector<double> v = {-0.3, 0.9, 0.4};
    const AlgebraIdentityReport rep = verify_algebra_identities(f, u, v);
    s.check("free_exact_adjoint_residual", rep.max_adjoint_residual, 1e-13);
  }

  // 11. Free exact Cuntz-Toeplitz relation a(u)a^+(v)|psi> = <u,v>|psi> across all deg < N_max.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const std::vector<double> u = {0.8, -0.5, 1.1};
    const std::vector<double> v = {-0.3, 0.9, 0.4};
    const AlgebraIdentityReport rep = verify_algebra_identities(f, u, v);
    s.check("free_cuntz_toeplitz_residual", rep.max_relation_residual, 1e-13);
    s.require("free_algebra_identities_hold", rep.identities_hold,
              "adjoint, Toeplitz, vacuum annihilation all passed");
  }

  // 12. Free non-commutativity ||a^+(u)a^+(v)|0> - a^+(v)a^+(u)|0>|| matches exact analytic formula.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const std::vector<double> u = {1.2, -0.4, 0.3};
    const std::vector<double> v = {-0.2, 0.9, 0.8};
    const std::vector<double> u_par = {2.4, -0.8, 0.6};
    const AlgebraIdentityReport rep_indep = verify_algebra_identities(f, u, v);
    const AlgebraIdentityReport rep_par = verify_algebra_identities(f, u, u_par);
    const double uv = vec_dot(u, v);
    const double analytic_clash =
        std::sqrt(2.0 * (vec_norm_sq(u) * vec_norm_sq(v) - uv * uv));
    s.require("free_noncommutative_strictly_positive",
              rep_indep.creation_commutator_norm > 1.0,
              "||[a^+(u),a^+(v)]|0>||=" +
                  calx::verification::exponential(rep_indep.creation_commutator_norm));
    s.check("free_commutator_analytic_match",
            std::max(std::fabs(rep_indep.creation_commutator_norm - analytic_clash),
                     rep_par.creation_commutator_norm),
            1e-13);
  }

  // 13. Free word-order sensitivity: |2,0,1> vs |1,0,2> orthogonal.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const std::vector<double> e0 = {1.0, 0.0, 0.0};
    const std::vector<double> e1 = {0.0, 1.0, 0.0};
    const std::vector<double> e2 = {0.0, 0.0, 1.0};
    const FockState w201 =
        apply_create(f, apply_create(f, apply_create(f, vacuum(f), e1), e0), e2);
    const FockState w102 =
        apply_create(f, apply_create(f, apply_create(f, vacuum(f), e2), e0), e1);
    const FockState ref201 = basis_state(f, lookup_word(f, {2, 0, 1}));
    const FockState ref102 = basis_state(f, lookup_word(f, {1, 0, 2}));
    const double err = std::max({norm(sub(w201, ref201)), norm(sub(w102, ref102)),
                                 std::fabs(inner_product(w201, w102))});
    s.check("free_word_order_orthogonality", err, 1e-15);
  }

  // 14. Free left-annihilation prefix removal & orthogonal Toeplitz cancellation.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const std::vector<double> e1 = {0.0, 1.0, 0.0};
    const std::vector<double> e2 = {0.0, 0.0, 1.0};
    const FockState w201 = basis_state(f, lookup_word(f, {2, 0, 1}));
    const FockState w01 = basis_state(f, lookup_word(f, {0, 1}));
    const FockState ann_match = apply_annihilate(f, w201, e2);
    const FockState ann_miss = apply_annihilate(f, w201, e1);
    const std::vector<double> u_orth = {1.0, 1.0, 0.0};
    const std::vector<double> v_orth = {1.0, -1.0, 2.0};
    const FockState psi_low =
        normalize(add(vacuum(f), basis_state(f, lookup_word(f, {0, 2}))));
    const FockState toeplitz_zero =
        apply_annihilate(f, apply_create(f, psi_low, v_orth), u_orth);
    const double err =
        std::max({norm(sub(ann_match, w01)), norm(ann_miss), norm(toeplitz_zero)});
    s.check("free_left_annihilation_and_orthogonal_toeplitz", err, 1e-14);
  }

  // 15. Free Cuntz projection identity: sum_i a^+(e_i) a(e_i) |psi> = (I - |0><0|)|psi> on all degs.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockState psi = make_deterministic_state(f, 0.4);
    FockState sum_op = zero_state(f);
    for (int i = 0; i < f.vocab_dim; ++i) {
      std::vector<double> ei(3, 0.0);
      ei[static_cast<std::size_t>(i)] = 1.0;
      sum_op = add(sum_op, apply_create(f, apply_annihilate(f, psi, ei), ei));
    }
    FockState expected = psi;
    expected.amps[0] = 0.0;
    s.check("free_cuntz_projection_identity", norm(sub(sum_op, expected)), 1e-14);
  }

  // 16. Free algebra identities on larger space (d=4, N_max=4, total_dim=341 > 256).
  {
    const FockSpace f = make_fock_space(4, 4, FockStatistics::FreeNonCommutative);
    const std::vector<double> u = {0.5, -0.7, 0.3, 0.9};
    const std::vector<double> v = {-0.4, 0.6, 0.8, -0.2};
    const AlgebraIdentityReport rep = verify_algebra_identities(f, u, v);
    s.check("free_large_space_algebra_residuals",
            std::max(rep.max_adjoint_residual, rep.max_relation_residual), 1e-13);
  }

  // =========================================================================
  // (B2) Exact Creation & Annihilation Algebra in SymmetricBosonic Mode
  // =========================================================================

  // 17. Bosonic vacuum annihilation and sqrt(k_i+1) ladder amplification ||(a^+_0)^3|0>|| = sqrt(6).
  {
    const FockSpace b = make_fock_space(3, 4, FockStatistics::SymmetricBosonic);
    const std::vector<double> e0 = {1.0, 0.0, 0.0};
    const FockState vac_ann = apply_annihilate(b, vacuum(b), {0.5, -0.8, 1.3});
    FockState ladder = vacuum(b);
    ladder = apply_create(b, ladder, e0);
    ladder = apply_create(b, ladder, e0);
    ladder = apply_create(b, ladder, e0);
    const FockState ref = scale(basis_state(b, lookup_occupation(b, {3, 0, 0})), std::sqrt(6.0));
    s.check("bosonic_vacuum_and_ladder_factorial",
            std::max(norm(vac_ann), norm(sub(ladder, ref))), 1e-14);
  }

  // 18. Bosonic exact adjointness |<phi, a^+(u)psi> - <a(u)phi, psi>| < 1e-13 across ALL 35x35 pairs.
  {
    const FockSpace b = make_fock_space(4, 3, FockStatistics::SymmetricBosonic);
    const std::vector<double> u = {0.7, -0.9, 0.4, 0.6};
    const std::vector<double> v = {-0.5, 0.3, 1.1, -0.2};
    const AlgebraIdentityReport rep = verify_algebra_identities(b, u, v);
    s.check("bosonic_exact_adjoint_residual", rep.max_adjoint_residual, 1e-13);
  }

  // 19. Bosonic exact CCR [a(u), a^+(v)]|psi> = <u,v>|psi> across all deg < N_max.
  {
    const FockSpace b = make_fock_space(4, 3, FockStatistics::SymmetricBosonic);
    const std::vector<double> u = {0.7, -0.9, 0.4, 0.6};
    const std::vector<double> v = {-0.5, 0.3, 1.1, -0.2};
    const AlgebraIdentityReport rep = verify_algebra_identities(b, u, v);
    s.check("bosonic_exact_ccr_residual", rep.max_relation_residual, 1e-13);
    s.require("bosonic_algebra_identities_hold", rep.identities_hold,
              "adjoint, CCR, commutativity, vacuum annihilation all passed");
  }

  // 20. Bosonic exact commutativity [a^+(u), a^+(v)] = 0 and [a(u), a(v)] = 0 on ALL degrees.
  {
    const FockSpace b = make_fock_space(4, 4, FockStatistics::SymmetricBosonic);
    const std::vector<double> u = {1.1, -0.3, 0.7, -0.5};
    const std::vector<double> v = {-0.6, 0.8, 0.2, 0.9};
    const FockState psi = make_deterministic_state(b, 1.1);
    const FockState c_uv = apply_create(b, apply_create(b, psi, v), u);
    const FockState c_vu = apply_create(b, apply_create(b, psi, u), v);
    const FockState a_uv = apply_annihilate(b, apply_annihilate(b, psi, v), u);
    const FockState a_vu = apply_annihilate(b, apply_annihilate(b, psi, u), v);
    s.check("bosonic_creation_and_annihilation_commutativity",
            std::max(norm(sub(c_uv, c_vu)), norm(sub(a_uv, a_vu))), 1e-13);
  }

  // 21. Bosonic exact number operator identity: sum_i a^+(e_i) a(e_i) |psi> = N |psi> on ALL degs.
  {
    const FockSpace b = make_fock_space(4, 4, FockStatistics::SymmetricBosonic);
    const FockState psi = make_deterministic_state(b, 0.7);
    FockState sum_num = zero_state(b);
    for (int i = 0; i < b.vocab_dim; ++i) {
      std::vector<double> ei(4, 0.0);
      ei[static_cast<std::size_t>(i)] = 1.0;
      sum_num = add(sum_num, apply_create(b, apply_annihilate(b, psi, ei), ei));
    }
    const FockState expected = apply_number_operator(b, psi);
    s.check("bosonic_number_operator_identity", norm(sub(sum_num, expected)), 1e-13);
  }

  // 22. Bosonic algebra identities on larger space (d=7, N_max=4, total_dim=330 > 256).
  {
    const FockSpace b = make_fock_space(7, 4, FockStatistics::SymmetricBosonic);
    const std::vector<double> u = {0.4, -0.6, 0.5, 0.2, -0.3, 0.7, -0.1};
    const std::vector<double> v = {-0.2, 0.5, 0.3, -0.4, 0.6, -0.1, 0.8};
    const AlgebraIdentityReport rep = verify_algebra_identities(b, u, v);
    s.check("bosonic_large_space_algebra_residuals",
            std::max({rep.max_adjoint_residual, rep.max_relation_residual,
                      rep.creation_commutator_norm}),
            1e-13);
  }

  // =========================================================================
  // (C) Symbolic Quotienting & Linguistic Information Loss
  // =========================================================================

  // 23. Degree quotient Q_{<= K} for K >= N_max is exact identity (distortion=0, fidelity=1).
  {
    const FockSpace f = make_fock_space(3, 4, FockStatistics::FreeNonCommutative);
    const FockState psi = make_deterministic_state(f, 0.2);
    const QuotientReport q_eq = quotient_to_degree(f, psi, 4);
    const QuotientReport q_gt = quotient_to_degree(f, psi, 10);
    const double err = std::max(
        {q_eq.quotient_distortion, std::fabs(q_eq.retained_norm_sq - 1.0),
         std::fabs(q_eq.fidelity_to_original - 1.0),
         std::fabs(q_eq.complexity_after - q_eq.complexity_before),
         std::fabs(q_eq.entropy_after - q_eq.entropy_before), norm(sub(q_eq.quotiented_state, psi)),
         q_gt.quotient_distortion, std::fabs(q_gt.fidelity_to_original - 1.0)});
    s.check("quotient_degree_identity_when_K_ge_Nmax", err, 1e-14);
  }

  // 24. Degree quotient strict monotonic distortion as K decreases from 4 to 0.
  {
    const FockSpace f = make_fock_space(2, 4, FockStatistics::FreeNonCommutative);
    const FockState psi = make_deterministic_state(f, 0.5);
    const QuotientReport q4 = quotient_to_degree(f, psi, 4);
    const QuotientReport q3 = quotient_to_degree(f, psi, 3);
    const QuotientReport q2 = quotient_to_degree(f, psi, 2);
    const QuotientReport q1 = quotient_to_degree(f, psi, 1);
    const QuotientReport q0 = quotient_to_degree(f, psi, 0);
    const bool mono = (q4.quotient_distortion < q3.quotient_distortion) &&
                      (q3.quotient_distortion < q2.quotient_distortion) &&
                      (q2.quotient_distortion < q1.quotient_distortion) &&
                      (q1.quotient_distortion < q0.quotient_distortion) &&
                      (q0.quotient_distortion < 1.0);
    const double sum_err =
        std::max({std::fabs(q3.retained_norm_sq + q3.quotient_distortion - 1.0),
                  std::fabs(q2.retained_norm_sq + q2.quotient_distortion - 1.0),
                  std::fabs(q1.retained_norm_sq + q1.quotient_distortion - 1.0),
                  std::fabs(q3.fidelity_to_original - q3.retained_norm_sq),
                  std::fabs(q2.fidelity_to_original - q2.retained_norm_sq),
                  std::fabs(q1.fidelity_to_original - q1.retained_norm_sq)});
    s.require("quotient_degree_strictly_monotonic_distortion", mono,
              "D(4)=" + calx::verification::exponential(q4.quotient_distortion) +
                  " < D(3)=" + calx::verification::exponential(q3.quotient_distortion) +
                  " < D(2)=" + calx::verification::exponential(q2.quotient_distortion) +
                  " < D(1)=" + calx::verification::exponential(q1.quotient_distortion) +
                  " < D(0)=" + calx::verification::exponential(q0.quotient_distortion));
    s.check("quotient_degree_fidelity_retention_identity", sum_err, 1e-14);
  }

  // 25. Degree quotient complexity reduction: complexity_after <= complexity_before at every K.
  {
    const FockSpace b = make_fock_space(3, 4, FockStatistics::SymmetricBosonic);
    const FockState psi = make_deterministic_state(b, 0.9);
    bool all_reduced = true;
    for (int k = 4; k >= -1; --k) {
      const QuotientReport q = quotient_to_degree(b, psi, k);
      if (q.complexity_after > q.complexity_before + 1e-14) {
        all_reduced = false;
      }
      if (k < 4 && !(q.complexity_after < q.complexity_before)) {
        all_reduced = false;
      }
    }
    s.require("quotient_degree_reduces_complexity", all_reduced,
              "complexity_after <= complexity_before across K=4..-1");
  }

  // 26. Degree quotient Q_{<= 0} collapses cleanly to pure vacuum silence.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockState psi = make_deterministic_state(f, 0.3);
    const QuotientReport q0 = quotient_to_degree(f, psi, 0);
    const double w0 = vacuum_silence_weight(f, psi);
    const double err = std::max(
        {std::fabs(q0.retained_norm_sq - w0), q0.complexity_after, q0.entropy_after,
         std::fabs(vacuum_silence_weight(f, q0.quotiented_state) - 1.0)});
    s.check("quotient_degree_zero_collapses_to_vacuum", err, 1e-14);
  }

  // 27. Vocabulary-coarsening Gamma(P_V) in FreeNonCommutative: nested subspaces V1 < V2 < R^3.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockState psi = make_deterministic_state(f, 0.6);
    const auto p_full = make_subspace_projector(3, {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}});
    const auto p_v2 = make_subspace_projector(3, {{1, 1, 0}, {0, 1, 1}});
    const auto p_v1 = make_subspace_projector(3, {{1, 1, 0}});
    const QuotientReport q_full = quotient_by_projection(f, psi, p_full);
    const QuotientReport q_v2 = quotient_by_projection(f, psi, p_v2);
    const QuotientReport q_v1 = quotient_by_projection(f, psi, p_v1);
    const bool mono = (q_full.quotient_distortion < 1e-13) &&
                      (q_v2.quotient_distortion > 1e-3) &&
                      (q_v1.quotient_distortion > q_v2.quotient_distortion);
    s.require("free_vocab_quotient_nested_monotonicity", mono,
              "D(R^3)=" + calx::verification::exponential(q_full.quotient_distortion) +
                  " < D(V2)=" + calx::verification::exponential(q_v2.quotient_distortion) +
                  " < D(V1)=" + calx::verification::exponential(q_v1.quotient_distortion));
  }

  // 28. Vocabulary-coarsening Gamma(P_V) in Free mode: exact idempotency & self-adjointness.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockState phi = make_deterministic_state(f, 0.2);
    const FockState psi = make_deterministic_state(f, 1.4);
    const auto p = make_subspace_projector(3, {{1.0, 2.0, -1.0}, {0.5, -0.5, 1.0}});
    const FockState g_psi = apply_second_quantization(f, psi, p);
    const FockState g2_psi = apply_second_quantization(f, g_psi, p);
    const FockState g_phi = apply_second_quantization(f, phi, p);
    const double idem_err = norm(sub(g2_psi, g_psi));
    const double adj_err = std::fabs(inner_product(phi, g_psi) - inner_product(g_phi, psi));
    s.check("free_second_quantization_projector_properties", std::max(idem_err, adj_err), 1e-13);
  }

  // 29. Vocabulary-coarsening Gamma(P_V) in Bosonic mode: exact analytic |2,0> & projector axioms.
  {
    const FockSpace b = make_fock_space(2, 3, FockStatistics::SymmetricBosonic);
    const std::vector<std::vector<double>> p_diag = {{0.5, 0.5}, {0.5, 0.5}};
    const FockState ket20 = basis_state(b, lookup_occupation(b, {2, 0}));
    const FockState proj20 = apply_second_quantization(b, ket20, p_diag);
    FockState ref = zero_state(b);
    ref.amps[static_cast<std::size_t>(lookup_occupation(b, {2, 0}))] = 0.25;
    ref.amps[static_cast<std::size_t>(lookup_occupation(b, {1, 1}))] = 0.5 / std::sqrt(2.0);
    ref.amps[static_cast<std::size_t>(lookup_occupation(b, {0, 2}))] = 0.25;

    const FockState phi = make_deterministic_state(b, 0.3);
    const FockState psi = make_deterministic_state(b, 1.7);
    const FockState g_psi = apply_second_quantization(b, psi, p_diag);
    const FockState g2_psi = apply_second_quantization(b, g_psi, p_diag);
    const FockState g_phi = apply_second_quantization(b, phi, p_diag);
    const double err = std::max({norm(sub(proj20, ref)), norm(sub(g2_psi, g_psi)),
                                 std::fabs(inner_product(phi, g_psi) - inner_product(g_phi, psi))});
    s.check("bosonic_second_quantization_analytic_and_projector", err, 1e-13);
  }

  // 30. Vocabulary-coarsening Gamma(P_V) in Bosonic mode: nested subspaces V1 < V2 < R^4.
  {
    const FockSpace b = make_fock_space(4, 3, FockStatistics::SymmetricBosonic);
    const FockState psi = make_deterministic_state(b, 0.8);
    const QuotientReport q_v2 =
        quotient_by_subspace(b, psi, {{1.0, 0.5, 0.0, -0.5}, {0.0, 1.0, 1.0, 0.0}});
    const QuotientReport q_v1 = quotient_by_subspace(b, psi, {{1.0, 0.5, 0.0, -0.5}});
    const bool mono = (q_v2.quotient_distortion > 1e-3) &&
                      (q_v1.quotient_distortion > q_v2.quotient_distortion) &&
                      (std::fabs(q_v1.retained_norm_sq - q_v1.fidelity_to_original) < 1e-13) &&
                      (std::fabs(q_v2.retained_norm_sq - q_v2.fidelity_to_original) < 1e-13);
    s.require("bosonic_vocab_quotient_nested_monotonicity", mono,
              "D(V2)=" + calx::verification::exponential(q_v2.quotient_distortion) +
                  " < D(V1)=" + calx::verification::exponential(q_v1.quotient_distortion));
  }

  // 31. Empty lexicon quotient P_V = 0 collapses to vacuum silence only (Free & Bosonic).
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockSpace b = make_fock_space(3, 3, FockStatistics::SymmetricBosonic);
    const FockState pf = make_deterministic_state(f, 0.4);
    const FockState pb = make_deterministic_state(b, 0.4);
    const QuotientReport qf = quotient_by_subspace(f, pf, {});
    const QuotientReport qb = quotient_by_subspace(b, pb, {});
    const double err = std::max(
        {std::fabs(qf.retained_norm_sq - vacuum_silence_weight(f, pf)), qf.complexity_after,
         std::fabs(qb.retained_norm_sq - vacuum_silence_weight(b, pb)), qb.complexity_after});
    s.check("empty_lexicon_quotient_leaves_vacuum_only", err, 1e-14);
  }

  // 32. make_subspace_projector handles non-orthogonal & linearly dependent vectors accurately.
  {
    const auto p = make_subspace_projector(
        4, {{1.0, 1.0, 0.0, 0.0}, {2.0, 2.0, 0.0, 0.0}, {1.0, 0.0, 1.0, 0.0}, {0.0, -1.0, 1.0, 0.0}});
    double sym_err = 0.0;
    double idem_err = 0.0;
    double trace = 0.0;
    for (int i = 0; i < 4; ++i) {
      trace += p[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)];
      for (int j = 0; j < 4; ++j) {
        sym_err = std::max(
            sym_err, std::fabs(p[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] -
                               p[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)]));
        double p2 = 0.0;
        for (int k = 0; k < 4; ++k) {
          p2 += p[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] *
                p[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
        }
        idem_err = std::max(
            idem_err,
            std::fabs(p2 - p[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]));
      }
    }
    // Span of {(1,1,0,0), (1,0,1,0)} has rank 2 (the 2nd and 4th vectors are linear combinations).
    s.check("subspace_projector_gram_schmidt_rank_and_axioms",
            std::max({sym_err, idem_err, std::fabs(trace - 2.0)}), 1e-14);
  }

  // =========================================================================
  // (D) Relational-to-Manifestational Crystallization & Norm Comparison
  // =========================================================================

  // 33. Zero articulation (alpha_art = 0) yields exact pure vacuum silence (Free & Bosonic).
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockSpace b = make_fock_space(3, 3, FockStatistics::SymmetricBosonic);
    RelationalSignature sig;
    sig.order_param = {0.8, -0.5, 0.6};
    sig.coupling = {{0.2, 0.4, -0.1}, {-0.3, 0.5, 0.2}, {0.1, -0.2, 0.3}};
    sig.articulation_strength = 0.0;
    const FockState sf = crystallize_relational_to_fock(f, sig);
    const FockState sb = crystallize_relational_to_fock(b, sig);
    const double err = std::max(
        {std::fabs(vacuum_silence_weight(f, sf) - 1.0), expected_complexity(f, sf),
         shannon_entropy(sf), std::fabs(vacuum_silence_weight(b, sb) - 1.0),
         expected_complexity(b, sb), shannon_entropy(sb)});
    s.check("crystallize_zero_alpha_pure_vacuum", err, 1e-15);
  }

  // 34. Monotonic crystallization out of vacuum as alpha_art increases (FreeNonCommutative).
  {
    const FockSpace f = make_fock_space(3, 4, FockStatistics::FreeNonCommutative);
    RelationalSignature sig;
    sig.order_param = {0.7, 0.4, -0.3};
    sig.coupling = {{0.1, 0.3, 0.0}, {-0.2, 0.1, 0.25}, {0.0, -0.15, 0.2}};
    const std::vector<double> alphas = {0.0, 0.4, 0.8, 1.5, 3.0};
    std::vector<double> w0s;
    std::vector<double> nbars;
    for (double a : alphas) {
      sig.articulation_strength = a;
      const FockState st = crystallize_relational_to_fock(f, sig);
      w0s.push_back(vacuum_silence_weight(f, st));
      nbars.push_back(expected_complexity(f, st));
    }
    bool mono = true;
    for (std::size_t i = 1; i < alphas.size(); ++i) {
      if (!(w0s[i] < w0s[i - 1]) || !(nbars[i] > nbars[i - 1])) {
        mono = false;
      }
    }
    s.require("free_crystallization_monotonic_alpha", mono,
              "w0: 1.0 -> " + calx::verification::exponential(w0s.back()) +
                  ", <N>: 0.0 -> " + calx::verification::exponential(nbars.back()));
  }

  // 35. Monotonic crystallization out of vacuum as alpha_art increases (SymmetricBosonic).
  {
    const FockSpace b = make_fock_space(3, 4, FockStatistics::SymmetricBosonic);
    RelationalSignature sig;
    sig.order_param = {0.7, 0.4, -0.3};
    sig.coupling = {{0.1, 0.3, 0.0}, {0.3, 0.1, 0.25}, {0.0, 0.25, 0.2}};
    const std::vector<double> alphas = {0.0, 0.4, 0.8, 1.5, 3.0};
    std::vector<double> w0s;
    std::vector<double> nbars;
    for (double a : alphas) {
      sig.articulation_strength = a;
      const FockState st = crystallize_relational_to_fock(b, sig);
      w0s.push_back(vacuum_silence_weight(b, st));
      nbars.push_back(expected_complexity(b, st));
    }
    bool mono = true;
    for (std::size_t i = 1; i < alphas.size(); ++i) {
      if (!(w0s[i] < w0s[i - 1]) || !(nbars[i] > nbars[i - 1])) {
        mono = false;
      }
    }
    s.require("bosonic_crystallization_monotonic_alpha", mono,
              "w0: 1.0 -> " + calx::verification::exponential(w0s.back()) +
                  ", <N>: 0.0 -> " + calx::verification::exponential(nbars.back()));
  }

  // 36. Bosonic pure coherent state (W=0) matches exact truncated Poisson sector weights.
  {
    const FockSpace b = make_fock_space(3, 5, FockStatistics::SymmetricBosonic);
    RelationalSignature sig;
    sig.order_param = {0.6, -0.8, 0.5};  // ||u||^2 = 1.25
    sig.articulation_strength = 1.2;     // lambda = alpha^2 * ||u||^2 = 1.8
    const FockState st = crystallize_relational_to_fock(b, sig);
    const auto w = sector_weights(b, st);
    const double lambda = sig.articulation_strength * sig.articulation_strength *
                          vec_norm_sq(sig.order_param);
    std::vector<double> raw_poisson(6, 0.0);
    double z = 0.0;
    double fact = 1.0;
    for (int n = 0; n <= 5; ++n) {
      if (n > 0) {
        fact *= static_cast<double>(n);
      }
      raw_poisson[static_cast<std::size_t>(n)] = std::pow(lambda, n) / fact;
      z += raw_poisson[static_cast<std::size_t>(n)];
    }
    double max_err = 0.0;
    for (int n = 0; n <= 5; ++n) {
      max_err = std::max(max_err,
                         std::fabs(w[static_cast<std::size_t>(n)] -
                                   raw_poisson[static_cast<std::size_t>(n)] / z));
    }
    s.check("bosonic_coherent_state_exact_poisson_weights", max_err, 1e-13);
  }

  // 37. Asymmetric binary clause coupling W vs W^T: Free distinguishes order, Bosonic ignores order.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockSpace b = make_fock_space(3, 3, FockStatistics::SymmetricBosonic);
    RelationalSignature sig_w;
    sig_w.order_param = {0.5, 0.5, 0.0};
    sig_w.coupling = {{0.0, 1.0, 0.0}, {0.0, 0.0, 0.5}, {0.0, 0.0, 0.0}};
    sig_w.articulation_strength = 1.1;

    RelationalSignature sig_wt = sig_w;
    sig_wt.coupling = {{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {0.0, 0.5, 0.0}};

    const NormComparisonReport cmp_free = compare_norm_states(
        f, crystallize_relational_to_fock(f, sig_w), crystallize_relational_to_fock(f, sig_wt));
    const NormComparisonReport cmp_bose = compare_norm_states(
        b, crystallize_relational_to_fock(b, sig_w), crystallize_relational_to_fock(b, sig_wt));

    s.require("asymmetric_coupling_order_sensitivity_contrast",
              cmp_free.overlap_fidelity < 0.99 && cmp_free.trace_distance > 0.1 &&
                  std::fabs(cmp_bose.overlap_fidelity - 1.0) < 1e-13 &&
                  cmp_bose.trace_distance < 1e-7,
              "free_fid=" + calx::verification::exponential(cmp_free.overlap_fidelity) +
                  ", bose_fid=" + calx::verification::exponential(cmp_bose.overlap_fidelity));
  }

  // 38. Unbiased crystallization matches reference equilibrium with fidelity=1, clash=0.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    RelationalSignature ref_sig;
    ref_sig.order_param = {0.9, 0.3, -0.2};
    ref_sig.coupling = {{0.1, 0.25, 0.0}, {-0.15, 0.2, 0.1}, {0.0, 0.1, 0.15}};
    ref_sig.articulation_strength = 1.25;

    RelationalSignature unbiased_sig = ref_sig;
    unbiased_sig.center_bias = {0.0, 0.0, 0.0};

    const FockState psi_ref = crystallize_relational_to_fock(f, ref_sig);
    const FockState psi_unb = crystallize_relational_to_fock(f, unbiased_sig);
    const NormComparisonReport cmp = compare_norm_states(f, psi_ref, psi_unb);

    const double err = std::max({std::fabs(cmp.overlap_fidelity - 1.0), cmp.trace_distance,
                                 cmp.commutator_clash_norm,
                                 std::fabs(cmp.vacuum_silence_a - cmp.vacuum_silence_b),
                                 std::fabs(cmp.complexity_a - cmp.complexity_b)});
    s.check("unbiased_crystallization_exact_fidelity", err, 1e-14);
    s.require("unbiased_crystallization_compatible", cmp.compatible_manifestations,
              "compatible_manifestations=true");
  }

  // 39. Center-biased crystallization in Free mode lowers fidelity, raises clash, breaks compatibility.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    RelationalSignature ref_sig;
    ref_sig.order_param = {1.0, 0.0, 0.0};
    ref_sig.coupling = {{0.2, 0.1, 0.0}, {0.0, 0.1, 0.0}, {0.0, 0.0, 0.1}};
    ref_sig.articulation_strength = 1.4;

    RelationalSignature biased_sig = ref_sig;
    biased_sig.center_bias = {-0.7, 1.3, 0.4};

    const FockState psi_ref = crystallize_relational_to_fock(f, ref_sig);
    const FockState psi_bias = crystallize_relational_to_fock(f, biased_sig);
    const NormComparisonReport cmp = compare_norm_states(f, psi_ref, psi_bias);

    const std::vector<double> u_a = single_particle_component(f, psi_ref);
    const std::vector<double> u_b = single_particle_component(f, psi_bias);
    const double uv = vec_dot(u_a, u_b);
    const double analytic_clash =
        std::sqrt(2.0 * (vec_norm_sq(u_a) * vec_norm_sq(u_b) - uv * uv));
    const double pyth_err =
        std::fabs(cmp.overlap_fidelity + cmp.trace_distance * cmp.trace_distance - 1.0);

    s.require("free_center_bias_lowers_fidelity_raises_clash",
              cmp.overlap_fidelity < 0.7 && cmp.trace_distance > 0.5 &&
                  cmp.commutator_clash_norm > 0.1 && !cmp.compatible_manifestations,
              "fid=" + calx::verification::exponential(cmp.overlap_fidelity) +
                  ", clash=" + calx::verification::exponential(cmp.commutator_clash_norm));
    s.check("free_comparison_clash_and_pythagorean_identity",
            std::max(std::fabs(cmp.commutator_clash_norm - analytic_clash), pyth_err), 1e-13);
  }

  // 40. Center-biased crystallization in Bosonic mode lowers fidelity with zero commutator clash.
  {
    const FockSpace b = make_fock_space(3, 3, FockStatistics::SymmetricBosonic);
    RelationalSignature ref_sig;
    ref_sig.order_param = {1.0, 0.0, 0.0};
    ref_sig.articulation_strength = 1.4;

    RelationalSignature biased_sig = ref_sig;
    biased_sig.center_bias = {-0.7, 1.3, 0.4};

    const NormComparisonReport cmp = compare_norm_states(
        b, crystallize_relational_to_fock(b, ref_sig),
        crystallize_relational_to_fock(b, biased_sig));
    s.require("bosonic_center_bias_zero_clash",
              cmp.overlap_fidelity < 0.7 && cmp.trace_distance > 0.5 &&
                  cmp.commutator_clash_norm < 1e-14,
              "fid=" + calx::verification::exponential(cmp.overlap_fidelity) +
                  ", clash=" + calx::verification::exponential(cmp.commutator_clash_norm));
  }

  // =========================================================================
  // (E) Edge Cases, Guards & Zero-NaN / Zero-Inf Verification
  // =========================================================================

  // 41. Zero vectors everywhere: create, annihilate, normalize, crystallize, compare -> zero NaN/Inf.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const std::vector<double> zvec = {0.0, 0.0, 0.0};
    const FockState zstate = zero_state(f);
    const FockState c_zero = apply_create(f, vacuum(f), zvec);
    const FockState a_zero = apply_annihilate(f, make_deterministic_state(f), zvec);
    const FockState n_zero = normalize(zstate);

    RelationalSignature zsig;
    zsig.order_param = zvec;
    zsig.coupling = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
    zsig.articulation_strength = 2.0;
    const FockState cryst_zero = crystallize_relational_to_fock(f, zsig);

    const NormComparisonReport cmp_zz = compare_norm_states(f, zstate, zstate);
    const NormComparisonReport cmp_zv = compare_norm_states(f, zstate, vacuum(f));
    const QuotientReport q_zero = quotient_to_degree(f, zstate, 2);

    const bool ok = all_finite(c_zero) && norm(c_zero) == 0.0 && all_finite(a_zero) &&
                    norm(a_zero) == 0.0 && all_finite(n_zero) && norm(n_zero) == 0.0 &&
                    all_finite(cryst_zero) &&
                    std::fabs(vacuum_silence_weight(f, cryst_zero) - 1.0) < 1e-14 &&
                    comparison_finite(cmp_zz) && comparison_finite(cmp_zv) &&
                    report_finite(q_zero) && expected_complexity(f, zstate) == 0.0 &&
                    shannon_entropy(zstate) == 0.0;
    s.require("edge_zero_vectors_no_nan_inf", ok, "all zero-vector ops finite and exact");
  }

  // 42. Negative degree quotient K < 0 yields distortion=1, retained=0, fidelity=0, zero NaN/Inf.
  {
    const FockSpace f = make_fock_space(3, 3, FockStatistics::FreeNonCommutative);
    const FockState psi = make_deterministic_state(f, 0.5);
    const QuotientReport q_neg1 = quotient_to_degree(f, psi, -1);
    const QuotientReport q_neg7 = quotient_to_degree(f, psi, -7);
    const bool ok = report_finite(q_neg1) && report_finite(q_neg7) &&
                    q_neg1.retained_norm_sq == 0.0 && q_neg1.quotient_distortion == 1.0 &&
                    q_neg1.fidelity_to_original == 0.0 && q_neg1.complexity_after == 0.0 &&
                    q_neg1.entropy_after == 0.0 && norm(q_neg1.quotiented_state) == 0.0 &&
                    q_neg7.quotient_distortion == 1.0 && norm(q_neg7.quotiented_state) == 0.0;
    s.require("edge_negative_K_quotient_no_nan_inf", ok, "K=-1 and K=-7 cleanly zeroed");
  }

  // 43. High-d / high-degree guards & exact kMaxFockDim=4096 boundary check.
  {
    const FockSpace boundary_ok = make_fock_space(1, 4095, FockStatistics::FreeNonCommutative);
    const bool guards_ok =
        (boundary_ok.total_dim == kMaxFockDim) &&
        throws_invalid([] { (void)make_fock_space(1, 4096, FockStatistics::FreeNonCommutative); }) &&
        throws_invalid([] { (void)make_fock_space(20, 4, FockStatistics::FreeNonCommutative); }) &&
        throws_invalid(
            [] { (void)make_fock_space(100000, 2, FockStatistics::FreeNonCommutative); }) &&
        throws_invalid([] { (void)make_fock_space(20, 5, FockStatistics::SymmetricBosonic); }) &&
        throws_invalid([] { (void)make_fock_space(0, 2, FockStatistics::FreeNonCommutative); }) &&
        throws_invalid([] { (void)make_fock_space(3, -1, FockStatistics::SymmetricBosonic); });
    s.require("edge_high_d_and_boundary_guards", guards_ok,
              "dim=4096 accepted; all >4096 and invalid args rejected");
  }

  // 44. Extreme articulation strength alpha = 1e6 and alpha = 1e-9: overflow-safe, zero NaN/Inf.
  {
    const FockSpace f = make_fock_space(2, 5, FockStatistics::FreeNonCommutative);
    RelationalSignature sig_hi;
    sig_hi.order_param = {1.0, 0.5};
    sig_hi.articulation_strength = 1.0e6;
    const FockState st_hi = crystallize_relational_to_fock(f, sig_hi);

    RelationalSignature sig_lo = sig_hi;
    sig_lo.articulation_strength = 1.0e-9;
    const FockState st_lo = crystallize_relational_to_fock(f, sig_lo);

    const bool ok = all_finite(st_hi) && std::fabs(norm(st_hi) - 1.0) < 1e-13 &&
                    std::fabs(expected_complexity(f, st_hi) - 5.0) < 1e-8 && all_finite(st_lo) &&
                    std::fabs(norm(st_lo) - 1.0) < 1e-13 &&
                    std::fabs(vacuum_silence_weight(f, st_lo) - 1.0) < 1e-12;
    s.require("edge_extreme_alpha_overflow_safe", ok,
              "alpha=1e6 -> <N>=" +
                  calx::verification::exponential(expected_complexity(f, st_hi)) +
                  ", alpha=1e-9 -> w0=" +
                  calx::verification::exponential(vacuum_silence_weight(f, st_lo)));
  }

  // 45. Strict validation rejects NaN/Inf, negative alpha, non-projectors, dimension mismatches.
  {
    const FockSpace f = make_fock_space(3, 2, FockStatistics::FreeNonCommutative);
    const FockState v = vacuum(f);
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    const bool ok =
        throws_invalid([&] { (void)apply_create(f, v, {1.0, qnan, 0.0}); }) &&
        throws_invalid([&] { (void)apply_annihilate(f, v, {1.0, inf, 0.0}); }) &&
        throws_invalid([&] { (void)apply_create(f, v, {1.0, 2.0}); }) &&
        throws_invalid([&] {
          RelationalSignature bad;
          bad.order_param = {1.0, 0.0, 0.0};
          bad.articulation_strength = -0.5;
          (void)crystallize_relational_to_fock(f, bad);
        }) &&
        throws_invalid([&] {
          // Non-idempotent symmetric matrix (2 * I).
          const std::vector<std::vector<double>> bad_p = {{2, 0, 0}, {0, 0, 0}, {0, 0, 0}};
          (void)quotient_by_projection(f, v, bad_p);
        }) &&
        throws_invalid([&] {
          // Non-symmetric idempotent matrix.
          const std::vector<std::vector<double>> bad_p = {{1, 1, 0}, {0, 0, 0}, {0, 0, 0}};
          (void)quotient_by_projection(f, v, bad_p);
        });
    s.require("edge_invalid_input_validation", ok,
              "NaN/Inf, negative alpha, non-projector, dim mismatch rejected");
  }

  return s.done();
}
