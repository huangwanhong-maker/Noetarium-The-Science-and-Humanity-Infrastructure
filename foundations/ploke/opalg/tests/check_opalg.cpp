// Comprehensive pure C++20 verification suite for ploke::opalg (ADR 0191):
// Hermitian Jacobi eigensolver, C*-norm & C*-identity, spectral calculus & K0 ranks,
// exact GNS representation (pure, intermediate, faithful), von Neumann commutant /
// bicommutant / center decompositions, Tomita-Takesaki modular flow & KMS equilibrium,
// Lindblad W*-diagnostics (detailed-balance vs. driven non-equilibrium), classical
// Markov-to-CPTP Koopman-Perron-Frobenius lifts, and strict invalid-input validation.

#include <ploke/opalg/operator_algebra.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

using namespace ploke::opalg;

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

// Build a deterministic complex unitary U = exp(-i K) of order n from a nontrivial complex Hermitian K.
Op make_test_unitary(std::size_t n, double scale = 0.7) {
  Op K(n);
  for (std::size_t i = 0; i < n; ++i) {
    K(i, i) = Complex(0.3 * static_cast<double>(i + 1), 0.0);
    for (std::size_t j = i + 1; j < n; ++j) {
      const double re = 0.25 * static_cast<double>((i + 1) * (j + 2)) / static_cast<double>(n + 1);
      const double im = 0.2 * static_cast<double>((j - i) * ((i + j) % 2 == 0 ? 1 : -1));
      K(i, j) = Complex(re, im);
      K(j, i) = Complex(re, -im);
    }
  }
  return unitary_evolution(K, scale);
}

Op make_diagonal(const std::vector<double>& vals) {
  Op D(vals.size());
  for (std::size_t i = 0; i < vals.size(); ++i) D(i, i) = Complex(vals[i], 0.0);
  return D;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // 1. Hermitian & General Spectral Utilities
  // =========================================================================

  // 1. Hermitian / antihermitian decomposition & Pauli commutator/anticommutator algebra.
  {
    Op A(2);
    A(0, 0) = Complex(1.0, 2.0);
    A(0, 1) = Complex(3.0, -4.0);
    A(1, 0) = Complex(-1.0, 0.5);
    A(1, 1) = Complex(2.0, -1.0);
    const Op H = hermitian_part(A);
    const Op K = antihermitian_part(A);
    const double recon_err = frobenius_norm((H + K) - A);
    const Op sx = physis::quantum::pauli_x();
    const Op sy = physis::quantum::pauli_y();
    const Op sz = physis::quantum::pauli_z();
    const double comm_err = frobenius_norm(commutator(sx, sy) - Complex(0.0, 2.0) * sz);
    const double anticomm_err = frobenius_norm(anticommutator(sx, sy));
    s.require("Hermitian/antihermitian decomposition and Pauli commutator/anticommutator identities",
              recon_err < 1e-14 && is_hermitian(H) && is_hermitian(Complex(0.0, 1.0) * K) &&
                  comm_err < 1e-14 && anticomm_err < 1e-14);
  }

  // 2. Predicates: is_hermitian, is_unitary, is_positive_semidefinite.
  {
    const Op U = make_test_unitary(3, 1.1);
    const Op H_indef = U * make_diagonal({-1.5, 0.0, 2.0}) * physis::quantum::dagger(U);
    const Op H_psd = U * make_diagonal({0.0, 0.4, 3.2}) * physis::quantum::dagger(U);
    Op non_herm(2);
    non_herm(0, 1) = Complex(1.0, 0.0);
    s.require("Predicates distinguish Hermitian, unitary, PSD, and indefinite operators",
              is_unitary(U) && !is_unitary(H_psd) && is_hermitian(H_indef) && !is_hermitian(non_herm) &&
                  is_positive_semidefinite(H_psd) && !is_positive_semidefinite(H_indef) &&
                  !is_positive_semidefinite(non_herm));
  }

  // 3. Direct complex Hermitian Jacobi eigensolver on a 4x4 non-real Hermitian matrix.
  {
    const std::vector<double> target_eigs = {-3.25, -0.5, 1.25, 4.75};
    const Op U_true = make_test_unitary(4, 0.9);
    const Op H = U_true * make_diagonal(target_eigs) * physis::quantum::dagger(U_true);
    const auto eig = hermitian_eigen(H);
    double max_eig_err = 0.0;
    for (std::size_t i = 0; i < target_eigs.size(); ++i) {
      max_eig_err = std::max(max_eig_err, std::fabs(eig.eigenvalues[i] - target_eigs[i]));
    }
    s.check("Complex Hermitian Jacobi 4x4 eigenvalue error", max_eig_err, 1e-13);
    s.require("Complex Hermitian Jacobi 4x4 unitarity and spectral reconstruction",
              eig.unitarity_error < 1e-13 && eig.reconstruction_error < 1e-13);
  }

  // 4. Complex Hermitian Jacobi on degenerate 5x5 Hermitian matrix (repeated eigenvalues).
  {
    const std::vector<double> deg_eigs = {-2.0, -2.0, 0.0, 3.0, 3.0};
    const Op U = make_test_unitary(5, 1.3);
    const Op H = U * make_diagonal(deg_eigs) * physis::quantum::dagger(U);
    const auto eig = hermitian_eigen(H);
    double max_err = 0.0;
    for (std::size_t i = 0; i < deg_eigs.size(); ++i) {
      max_err = std::max(max_err, std::fabs(eig.eigenvalues[i] - deg_eigs[i]));
    }
    s.require("Complex Hermitian Jacobi handles degenerate 5x5 spectrum without splitting ambiguity",
              max_err < 1e-13 && eig.unitarity_error < 1e-13 && eig.reconstruction_error < 1e-13);
  }

  // 5. C*-norm exactness, C*-identity ||A^* A|| = ||A||^2, submultiplicativity, unitary invariance.
  {
    Op A(3);
    A(0, 0) = Complex(1.0, 1.0);
    A(0, 1) = Complex(2.0, -1.0);
    A(0, 2) = Complex(0.0, 3.0);
    A(1, 2) = Complex(-1.5, 2.5);
    A(2, 0) = Complex(0.5, -0.5);
    Op B(3);
    B(0, 1) = Complex(0.0, 2.0);
    B(1, 0) = Complex(1.0, 0.5);
    B(2, 2) = Complex(-2.0, 1.0);

    const double res_a = cstar_identity_residual(A);
    const double res_b = cstar_identity_residual(B);
    const double n_a = cstar_norm(A);
    const double n_b = cstar_norm(B);
    const double n_ab = cstar_norm(A * B);
    const Op U = make_test_unitary(3, 0.6);
    const Op V = make_test_unitary(3, 1.4);
    const double unit_inv_err = std::fabs(cstar_norm(U * A * V) - n_a);

    s.check("C*-identity residual | ||A* A|| - ||A||^2 | on non-normal complex 3x3",
            std::max(res_a, res_b), 1e-13);
    s.require("C*-norm satisfies submultiplicativity and two-sided unitary invariance",
              n_ab <= n_a * n_b + 1e-12 && unit_inv_err < 1e-13);
  }

  // 6. Functional calculus: exp(-iHt) vs physis::quantum::exponential, sqrt^2 = A, exp(log rho) = rho.
  {
    const Op U = make_test_unitary(3, 0.8);
    const Op H = U * make_diagonal({-1.0, 0.7, 2.3}) * physis::quantum::dagger(U);
    const double t = 1.35;
    const Op U_fc = unitary_evolution(H, t);
    const Op U_expm = physis::quantum::exponential(Complex(0.0, -t) * H);
    const double exp_err = frobenius_norm(U_fc - U_expm);

    const Op rho = U * make_diagonal({0.15, 0.35, 0.50}) * physis::quantum::dagger(U);
    const Op sq = matrix_function_hermitian(rho, [](double x) { return std::sqrt(std::max(0.0, x)); });
    const Op lg = matrix_function_hermitian(rho, [](double x) { return std::log(x); });
    const Op exp_lg = matrix_function_hermitian(lg, [](double x) { return std::exp(x); });
    const double sq_err = frobenius_norm(sq * sq - rho);
    const double log_err = frobenius_norm(exp_lg - rho);

    s.require("Functional calculus matches expm, satisfies sqrt(rho)^2 = rho and exp(log rho) = rho",
              exp_err < 1e-12 && is_unitary(U_fc) && sq_err < 1e-13 && log_err < 1e-13);
  }

  // 7. Spectral projections & integer K0 rank on degenerate spectrum.
  {
    const Op U = make_test_unitary(4, 1.2);
    const Op H = U * make_diagonal({-1.0, -1.0, 2.0, 5.0}) * physis::quantum::dagger(U);
    const Op P_low = spectral_projection(H, -1.5, 0.0);
    const Op P_high = spectral_projection(H, 0.5, 6.0);
    const Op P_empty = spectral_projection(H, 0.1, 1.5);
    const std::size_t r_low = k0_rank(P_low);
    const std::size_t r_high = k0_rank(P_high);
    const std::size_t r_empty = k0_rank(P_empty);
    const double idemp_err = std::max(frobenius_norm(P_low * P_low - P_low),
                                      frobenius_norm(P_high * P_high - P_high));
    const double ortho_err = frobenius_norm(P_low * P_high);
    const double sum_err = frobenius_norm((P_low + P_high) - Op::identity(4));

    s.require("Spectral projections are orthogonal idempotents summing to I with exact K0 ranks",
              r_low == 2 && r_high == 2 && r_empty == 0 && idemp_err < 1e-13 && ortho_err < 1e-13 &&
                  sum_err < 1e-13);
  }

  // 8. Edge dimensions n = 1 and n = 12 (verifying scalability within [1, 24]).
  {
    Op H1(1);
    H1(0, 0) = Complex(2.5, 0.0);
    const auto eig1 = hermitian_eigen(H1);
    const Op U12 = make_test_unitary(12, 0.5);
    std::vector<double> d12(12);
    for (std::size_t i = 0; i < 12; ++i) d12[i] = -5.0 + static_cast<double>(i);
    const Op H12 = U12 * make_diagonal(d12) * physis::quantum::dagger(U12);
    const auto eig12 = hermitian_eigen(H12);
    double max_err12 = 0.0;
    for (std::size_t i = 0; i < 12; ++i) max_err12 = std::max(max_err12, std::fabs(eig12.eigenvalues[i] - d12[i]));
    s.require("Spectral eigensolver and C*-norm work accurately at n=1 and n=12",
              std::fabs(eig1.eigenvalues[0] - 2.5) < 1e-14 && max_err12 < 1e-12 &&
                  eig12.unitarity_error < 1e-12 && cstar_identity_residual(H12) < 1e-12);
  }

  // 9. Von Neumann entropy: pure (0), maximally mixed (ln n), and binary mixture.
  {
    const Op pure = physis::quantum::pure_state({Complex(1.0, 0.0), Complex(0.0, 1.0), Complex(1.0, -1.0)});
    const Op max_mix = Complex(1.0 / 4.0, 0.0) * Op::identity(4);
    const double p = 0.25;
    const Op bin = make_diagonal({p, 1.0 - p});
    const double s_bin_exact = -p * std::log(p) - (1.0 - p) * std::log(1.0 - p);
    const double err = std::max({
        std::fabs(von_neumann_entropy(pure)),
        std::fabs(von_neumann_entropy(max_mix) - std::log(4.0)),
        std::fabs(von_neumann_entropy(bin) - s_bin_exact),
    });
    s.check("Von Neumann entropy matches analytical values (pure, maximally mixed, binary)", err, 1e-14);
  }

  // =========================================================================
  // 2. States & Exact GNS Representation
  // =========================================================================

  // 10. GNS for a pure state (rank 1 in n=3 => dim H_omega = 3, dim N_omega = 6).
  {
    const Op rho = physis::quantum::pure_state({Complex(1.0, 0.5), Complex(-0.5, 1.0), Complex(0.25, -0.75)});
    const Op U = make_test_unitary(3, 0.9);
    const Op A1 = U * make_diagonal({1.0, -2.0, 3.0}) * physis::quantum::dagger(U);
    Op A2(3);
    A2(0, 1) = Complex(1.0, 2.0);
    A2(1, 2) = Complex(-0.5, 1.5);
    A2(2, 0) = Complex(2.0, -1.0);

    const auto gns = gns_representation(rho, {A1, A2});
    s.require("GNS pure state (n=3): dim(H_omega)=3, dim(N_omega)=6, exact fidelity & *-homomorphism",
              gns.state_rank == 1 && gns.hilbert_dim == 3 && gns.kernel_dim == 6 && gns.is_pure &&
                  !gns.is_faithful && gns.cyclic_norm_error < 1e-13 &&
                  gns.gram_orthonormality_error < 1e-13 && gns.max_fidelity_error < 1e-13 &&
                  gns.star_homomorphism_error < 1e-13 && !gns.loss_manifest.reversible);
  }

  // 11. GNS for a faithful state (rank 3 in n=3 => dim H_omega = 9 = n^2, dim N_omega = 0).
  {
    const Op U = make_test_unitary(3, 0.75);
    const Op rho = U * make_diagonal({0.2, 0.3, 0.5}) * physis::quantum::dagger(U);
    Op A1(3), A2(3);
    A1(0, 2) = Complex(1.0, -1.0);
    A1(2, 1) = Complex(0.5, 2.0);
    A1(1, 1) = Complex(-1.0, 0.0);
    A2(0, 0) = Complex(2.0, 0.0);
    A2(1, 0) = Complex(-1.5, 0.5);
    A2(2, 2) = Complex(0.0, 1.0);

    const auto gns = gns_representation(rho, {A1, A2});
    s.require("GNS faithful state (n=3): dim(H_omega)=9, dim(N_omega)=0, reversible LossManifest",
              gns.state_rank == 3 && gns.hilbert_dim == 9 && gns.kernel_dim == 0 && !gns.is_pure &&
                  gns.is_faithful && gns.cyclic_norm_error < 1e-13 &&
                  gns.gram_orthonormality_error < 1e-13 && gns.max_fidelity_error < 1e-13 &&
                  gns.star_homomorphism_error < 1e-13 && gns.loss_manifest.reversible);
  }

  // 12. GNS for intermediate rank-2 mixed state in n=4 (dim H_omega = 8, dim N_omega = 8) + kernel quotient check.
  {
    const Op U = make_test_unitary(4, 1.05);
    const Op rho = U * make_diagonal({0.0, 0.0, 0.35, 0.65}) * physis::quantum::dagger(U);
    const auto gns = gns_representation(rho);

    // Operator supported purely on ker(rho) lies in the Gelfand left ideal N_omega => [K] = 0.
    const Op K_null = U * make_diagonal({2.0, -3.0, 0.0, 0.0}) * physis::quantum::dagger(U);
    const auto v_null = gns.embed(K_null);
    double null_norm = 0.0;
    for (const Complex& z : v_null) null_norm += std::norm(z);

    // Exact Parseval isometry <[X], [Y]>_{H_omega} == Tr(rho X^* Y) for arbitrary X, Y.
    Op X(4), Y(4);
    X(0, 2) = Complex(1.0, -2.0);
    X(3, 1) = Complex(0.5, 1.5);
    X(2, 3) = Complex(-1.0, 0.0);
    Y(0, 3) = Complex(2.0, 1.0);
    Y(3, 2) = Complex(-0.5, -0.5);
    Y(1, 1) = Complex(1.0, 0.0);
    const auto vx = gns.embed(X);
    const auto vy = gns.embed(Y);
    Complex ip_h(0.0, 0.0);
    for (std::size_t i = 0; i < vx.size(); ++i) ip_h += std::conj(vx[i]) * vy[i];
    const Complex ip_tr = gns_inner_product(rho, X, Y);
    const double parseval_err = std::abs(ip_h - ip_tr);

    s.require("GNS rank-2 state (n=4): dim(H_omega)=8, N_omega annihilates ker(rho), exact Parseval isometry",
              gns.state_rank == 2 && gns.hilbert_dim == 8 && gns.kernel_dim == 8 &&
                  std::sqrt(null_norm) < 1e-13 && parseval_err < 1e-13);
  }

  // 13. GNS dynamic represent() and Gram spectrum matches I_n (x) rho^T.
  {
    const Op rho = make_diagonal({0.1, 0.4, 0.5});
    const auto gns = gns_representation(rho);
    const Op A = make_test_unitary(3, 0.4);
    const Op pi_a = gns.represent(A);
    Complex exp_gns(0.0, 0.0);
    for (std::size_t i = 0; i < gns.hilbert_dim; ++i) {
      Complex acc(0.0, 0.0);
      for (std::size_t j = 0; j < gns.hilbert_dim; ++j) acc += pi_a(i, j) * gns.cyclic_vector[j];
      exp_gns += std::conj(gns.cyclic_vector[i]) * acc;
    }
    const double fid_err = std::abs(exp_gns - physis::quantum::expectation(rho, A));
    // Expected sorted Gram eigenvalues: {0.1, 0.1, 0.1, 0.4, 0.4, 0.4, 0.5, 0.5, 0.5}.
    const std::vector<double> expected_gram = {0.1, 0.1, 0.1, 0.4, 0.4, 0.4, 0.5, 0.5, 0.5};
    double gram_err = 0.0;
    for (std::size_t i = 0; i < expected_gram.size(); ++i) {
      gram_err = std::max(gram_err, std::fabs(gns.gram_eigenvalues[i] - expected_gram[i]));
    }
    s.require("GNS default-observable overload, dynamic represent(), and exact I_n (x) rho^T Gram spectrum",
              gns.pi_observables.empty() && fid_err < 1e-13 && gram_err < 1e-13);
  }

  // =========================================================================
  // 3. Von Neumann (W*) Commutant, Bicommutant & Center Decomposition
  // =========================================================================

  // 14. Abelian diagonal algebra D_4 in M_4(C).
  {
    const Op G = make_diagonal({1.0, 2.0, 3.0, 4.0});
    const auto vn = von_neumann_structure({G});
    s.require("Von Neumann Abelian diagonal algebra D_4: dim(M')=4, dim(M'')=4, dim(Z)=4, index=0",
              vn.dim_commutant_complex == 4 && vn.dim_bicommutant_complex == 4 &&
                  vn.dim_center_complex == 4 && vn.is_abelian && !vn.is_factor &&
                  std::fabs(vn.noncommutativity_index) < 1e-14 && vn.commutant_residual < 1e-12 &&
                  vn.bicommutant_residual < 1e-12 && vn.center_residual < 1e-12 &&
                  vn.bicommutant_closure_error < 1e-12);
  }

  // 15. Full matrix factor M_3(C) generated by non-Hermitian cyclic shift + diagonal clock.
  {
    Op shift(3);
    shift(0, 1) = Complex(1.0, 0.0);
    shift(1, 2) = Complex(1.0, 0.0);
    shift(2, 0) = Complex(1.0, 0.0);
    const Op clock = make_diagonal({1.0, 2.0, 3.0});
    const auto vn = von_neumann_structure({shift, clock});
    s.require("Von Neumann full factor M_3(C): dim(M')=1, dim(M'')=9, dim(Z)=1, is_factor, index=8/9",
              vn.dim_commutant_complex == 1 && vn.dim_bicommutant_complex == 9 &&
                  vn.dim_center_complex == 1 && !vn.is_abelian && vn.is_factor &&
                  std::fabs(vn.noncommutativity_index - (8.0 / 9.0)) < 1e-14 &&
                  vn.commutant_residual < 1e-12 && vn.bicommutant_residual < 1e-12 &&
                  vn.bicommutant_closure_error < 1e-12 && !vn.loss_manifest.reversible);
  }

  // 16. Block-diagonal algebra M_2(C) (+) C in M_3(C): 2 superselection sectors!
  {
    Op gx(3), gz(3);
    gx(0, 1) = Complex(1.0, 0.0);
    gx(1, 0) = Complex(1.0, 0.0);
    gz(0, 0) = Complex(1.0, 0.0);
    gz(1, 1) = Complex(-1.0, 0.0);
    const auto vn = von_neumann_structure({gx, gz});
    s.require("Von Neumann block-diagonal M_2 (+) C: dim(M')=2, dim(M'')=5, dim(Z)=2 sectors, index=0.6",
              vn.dim_commutant_complex == 2 && vn.dim_bicommutant_complex == 5 &&
                  vn.dim_center_complex == 2 && !vn.is_abelian && !vn.is_factor &&
                  std::fabs(vn.noncommutativity_index - 0.6) < 1e-14 && vn.commutant_residual < 1e-12 &&
                  vn.bicommutant_residual < 1e-12 && vn.center_residual < 1e-12 &&
                  vn.bicommutant_closure_error < 1e-12);
  }

  // 17. Type-I_2 tensor factor M_2(C) (x) I_2 in M_4(C) with non-trivial commutant I_2 (x) M_2(C).
  {
    const Op eye2 = Op::identity(2);
    const Op g1 = physis::quantum::kron(physis::quantum::pauli_x(), eye2);
    const Op g2 = physis::quantum::kron(physis::quantum::pauli_z(), eye2);
    const auto vn = von_neumann_structure({g1, g2});
    s.require("Von Neumann tensor factor M_2 (x) I_2: dim(M')=4, dim(M'')=4, dim(Z)=1, is_factor, index=0.75",
              vn.dim_commutant_complex == 4 && vn.dim_bicommutant_complex == 4 &&
                  vn.dim_center_complex == 1 && !vn.is_abelian && vn.is_factor &&
                  std::fabs(vn.noncommutativity_index - 0.75) < 1e-14 &&
                  vn.bicommutant_closure_error < 1e-12);
  }

  // 18. Scalar algebra C*I_3 (empty generator list with explicit dim=3).
  {
    const auto vn = von_neumann_structure(3, {});
    s.require("Von Neumann scalar algebra C*I_3: dim(M')=9, dim(M'')=1, dim(Z)=1, abelian & factor",
              vn.dim_commutant_complex == 9 && vn.dim_bicommutant_complex == 1 &&
                  vn.dim_center_complex == 1 && vn.is_abelian && vn.is_factor &&
                  std::fabs(vn.noncommutativity_index) < 1e-14);
  }

  // 19. Unitary conjugation invariance of von Neumann structure (rotated M_2 (+) C).
  {
    Op gx(3), gz(3);
    gx(0, 1) = Complex(1.0, 0.0);
    gx(1, 0) = Complex(1.0, 0.0);
    gz(0, 0) = Complex(1.0, 0.0);
    gz(1, 1) = Complex(-1.0, 0.0);
    const Op U = make_test_unitary(3, 1.15);
    const Op Ud = physis::quantum::dagger(U);
    const auto vn = von_neumann_structure({U * gx * Ud, U * gz * Ud});
    s.require("Von Neumann invariants (M', M'', Z) are invariant under complex unitary basis rotation",
              vn.dim_commutant_complex == 2 && vn.dim_bicommutant_complex == 5 &&
                  vn.dim_center_complex == 2 && std::fabs(vn.noncommutativity_index - 0.6) < 1e-14 &&
                  vn.commutant_residual < 1e-12 && vn.bicommutant_closure_error < 1e-12);
  }

  // =========================================================================
  // 4. Tomita-Takesaki Modular Flow, KMS Equilibrium & Lindblad W*-Diagnostics
  // =========================================================================

  // 20. Exact Gibbs state satisfies KMS condition with zero residual and zero relative entropy.
  {
    const Op U = make_test_unitary(3, 0.85);
    const Op H = U * make_diagonal({-0.8, 0.3, 1.7}) * physis::quantum::dagger(U);
    const double beta = 1.3;
    const Op rho_beta = gibbs_state(H, beta);
    Op A(3), B(3);
    A(0, 1) = Complex(1.0, 0.5);
    A(1, 0) = Complex(1.0, -0.5);
    A(2, 2) = Complex(0.7, 0.0);
    B(1, 2) = Complex(0.0, 1.0);
    B(2, 1) = Complex(0.0, -1.0);
    B(0, 0) = Complex(-0.5, 0.0);

    const auto kms = tomita_takesaki_kms(rho_beta, H, beta, A, B, 0.9);
    const double mod_comm_err = frobenius_norm(commutator(kms.modular_hamiltonian, H));
    s.check("Gibbs state (beta, H)-KMS residual on explicit (A, B)", kms.kms_residual_ab, 1e-12);
    s.check("Gibbs state (beta, H)-KMS max basis residual", kms.kms_basis_max_residual, 1e-12);
    s.require("Gibbs state has zero relative entropy, zero KMS residual, [K_omega, H]=0, and modular invariance",
              kms.relative_entropy < 1e-13 && kms.gibbs_distance < 1e-13 &&
                  kms.modular_invariance_error < 1e-13 && kms.modular_kms_residual < 1e-13 &&
                  mod_comm_err < 1e-12 && kms.is_kms_equilibrium);
  }

  // 21. Non-equilibrium faithful state breaks (beta, H)-KMS while obeying its own Tomita-Takesaki modular KMS.
  {
    const Op H = make_diagonal({0.0, 1.0, 2.5});
    const Op U = make_test_unitary(3, 0.65);
    const Op rho_neq = U * make_diagonal({0.15, 0.35, 0.50}) * physis::quantum::dagger(U);
    const auto kms = tomita_takesaki_kms(rho_neq, H, 1.2, 0.7);
    s.require("Non-equilibrium faithful state breaks (beta,H)-KMS yet satisfies exact own modular KMS",
              !kms.is_kms_equilibrium && kms.relative_entropy > 0.05 && kms.kms_basis_max_residual > 0.05 &&
                  kms.kms_basis_mean_residual > 1e-3 && kms.modular_invariance_error < 1e-13 &&
                  kms.modular_kms_residual < 1e-13);
  }

  // 22. Modular automorphism group property: sigma_{t1}(sigma_{t2}(A)) == sigma_{t1+t2}(A).
  {
    const Op U = make_test_unitary(3, 0.5);
    const Op rho = U * make_diagonal({0.12, 0.33, 0.55}) * physis::quantum::dagger(U);
    const Op H = make_diagonal({-1.0, 0.0, 1.0});
    Op A(3);
    A(0, 1) = Complex(1.0, -0.5);
    A(1, 2) = Complex(0.3, 0.8);
    A(2, 0) = Complex(-0.7, 0.2);
    const double t1 = 0.6, t2 = 1.1;
    const auto k2 = tomita_takesaki_kms(rho, H, 1.0, A, A, t2);
    const auto k12 = tomita_takesaki_kms(rho, H, 1.0, k2.sigma_t_a, A, t1);
    const auto k_sum = tomita_takesaki_kms(rho, H, 1.0, A, A, t1 + t2);
    const double group_err = frobenius_norm(k12.sigma_t_a - k_sum.sigma_t_a);
    s.check("Tomita-Takesaki modular flow group homomorphism ||sigma_t1(sigma_t2(A)) - sigma_{t1+t2}(A)||_F",
            group_err, 1e-13);
  }

  // 23. Detailed-balance thermal Lindblad qubit relaxes to exact Gibbs KMS state.
  {
    const double omega = 1.6;
    const double beta = 1.25;
    const double gamma_down = 0.8;
    const double gamma_up = gamma_down * std::exp(-beta * omega);
    // Convention in physis::quantum: sigma_z = diag(+1, -1), lowering() = |1><0| maps |0> (E=+omega/2) to |1> (E=-omega/2).
    const Op H = Complex(0.5 * omega, 0.0) * physis::quantum::pauli_z();
    const Op L_down = Complex(std::sqrt(gamma_down), 0.0) * physis::quantum::lowering();
    const Op L_up = Complex(std::sqrt(gamma_up), 0.0) * physis::quantum::dagger(physis::quantum::lowering());
    const Op rho0 = physis::quantum::pure_state({Complex(1.0, 0.0), Complex(1.0, 0.0)});  // |+><+|

    const auto diag = lindblad_wstar_diagnostics(H, {L_down, L_up}, rho0, 0.5, beta);
    s.require("Thermal detailed-balance Lindblad qubit converges to exact Gibbs KMS stationary state",
              diag.stationary_dimension == 1 && diag.spectral_gap > 0.4 && diag.stationary_residual < 1e-11 &&
                  diag.stationary_is_faithful && diag.is_kms_equilibrium && diag.gibbs_distance < 1e-10 &&
                  diag.relative_entropy_to_gibbs < 1e-10 && diag.kms_max_residual_stationary < 1e-10 &&
                  diag.coherence_ratio_stationary < 1e-10 && diag.coherence_ratio_t > 0.05 &&
                  diag.purity_t < 1.0 && diag.entropy_t > 0.0);
  }

  // 24. Driven non-equilibrium Lindblad qubit breaks KMS and sustains steady-state quantum coherence.
  {
    const double omega = 1.4;
    const double drive = 0.9;
    const double beta = 1.2;
    const double gamma_down = 0.7;
    const double gamma_up = gamma_down * std::exp(-beta * omega);
    const Op H_driven = Complex(0.5 * omega, 0.0) * physis::quantum::pauli_z() +
                        Complex(drive, 0.0) * physis::quantum::pauli_x();
    const Op L_down = Complex(std::sqrt(gamma_down), 0.0) * physis::quantum::lowering();
    const Op L_up = Complex(std::sqrt(gamma_up), 0.0) * physis::quantum::dagger(physis::quantum::lowering());
    const Op rho0 = physis::quantum::basis_state(2, 0);

    const auto diag = lindblad_wstar_diagnostics(H_driven, {L_down, L_up}, rho0, 1.0, beta);
    s.require("Driven non-equilibrium Lindblad qubit exhibits nonzero KMS breaking and steady-state coherence",
              diag.stationary_dimension == 1 && diag.stationary_residual < 1e-10 &&
                  !diag.is_kms_equilibrium && diag.coherence_ratio_stationary > 0.05 &&
                  diag.relative_entropy_to_gibbs > 0.02 && diag.kms_max_residual_stationary > 0.05);
  }

  // 25. 3-level detailed-balance thermal Lindblad vs. asymmetrically pumped 3-level Lindblad.
  {
    const Op H = make_diagonal({0.0, 1.0, 2.2});
    const double beta = 0.9;
    Op L10(3), L01(3), L21(3), L12(3);
    L10(0, 1) = Complex(std::sqrt(0.6), 0.0);
    L01(1, 0) = Complex(std::sqrt(0.6 * std::exp(-beta * 1.0)), 0.0);
    L21(1, 2) = Complex(std::sqrt(0.5), 0.0);
    L12(2, 1) = Complex(std::sqrt(0.5 * std::exp(-beta * 1.2)), 0.0);

    const Op rho0 = physis::quantum::basis_state(3, 2);
    const auto eq_diag = lindblad_wstar_diagnostics(H, {L10, L01, L21, L12}, rho0, 1.0, beta);

    // Add non-thermal inverted pump |2><0| breaking detailed balance.
    Op L_pump(3);
    L_pump(2, 0) = Complex(std::sqrt(0.9), 0.0);
    const auto neq_diag = lindblad_wstar_diagnostics(H, {L10, L01, L21, L12, L_pump}, rho0, 1.0, beta);

    s.require("3-level Lindblad: detailed balance satisfies KMS; inverted pump breaks KMS with D(rho||rho_beta)>0",
              eq_diag.is_kms_equilibrium && eq_diag.kms_max_residual_stationary < 1e-9 &&
                  !neq_diag.is_kms_equilibrium && neq_diag.kms_max_residual_stationary > 0.05 &&
                  neq_diag.relative_entropy_to_gibbs > 0.05);
  }

  // =========================================================================
  // 5. Classical-to-W* Koopman-Perron-Frobenius CPTP Channel Lift
  // =========================================================================

  calx::linalg::Matrix P(3);
  P(0, 0) = 0.70; P(0, 1) = 0.20; P(0, 2) = 0.10;
  P(1, 0) = 0.15; P(1, 1) = 0.55; P(1, 2) = 0.30;
  P(2, 0) = 0.25; P(2, 1) = 0.10; P(2, 2) = 0.65;

  // 26. gamma = 0 exact classical Markov CPTP lift (Perron-Frobenius & Koopman reproduction).
  {
    const auto lift0 = lift_markov_to_wstar(P, 0.0);
    const std::vector<double> p = {0.5, 0.3, 0.2};
    const Op rho_p = make_diagonal(p);
    const Op out_p = lift0.evolve_state(rho_p);
    double pf_err = 0.0;
    for (std::size_t j = 0; j < 3; ++j) {
      double expected = 0.0;
      for (std::size_t i = 0; i < 3; ++i) expected += p[i] * P(i, j);
      pf_err = std::max(pf_err, std::fabs(out_p(j, j).real() - expected));
    }
    const std::vector<double> f = {1.5, -0.5, 2.25};
    const Op dual_f = lift0.evolve_observable(make_diagonal(f));
    double koopman_err = 0.0;
    for (std::size_t i = 0; i < 3; ++i) {
      double expected = 0.0;
      for (std::size_t j = 0; j < 3; ++j) expected += P(i, j) * f[j];
      koopman_err = std::max(koopman_err, std::fabs(dual_f(i, i).real() - expected));
    }
    s.check("Markov CPTP lift (gamma=0) completeness residual ||sum K*K - I||_F", lift0.cptp_residual, 1e-14);
    s.require("Markov CPTP lift (gamma=0) reproduces exact Perron-Frobenius, Koopman, and Abelian center",
              lift0.classical_diagonal_error < 1e-14 &&
                  std::fabs(lift0.classical_diagonal_fidelity - 1.0) < 1e-14 &&
                  lift0.koopman_dual_error < 1e-14 && pf_err < 1e-14 && koopman_err < 1e-14 &&
                  lift0.coherence_generated < 1e-14 && lift0.preserves_abelian_center &&
                  std::fabs(lift0.decoherence_rate - 1.0) < 1e-14 && coherence_ratio(out_p) < 1e-14);
  }

  // 27. gamma > 0 coherent deformation remains exact CPTP while generating non-commutative coherence.
  {
    const auto lift_q = lift_markov_to_wstar(P, 0.7);
    const Op rho_in = make_diagonal({0.8, 0.15, 0.05});
    const Op rho_out = lift_q.evolve_state(rho_in);
    const double tr_err = std::abs(physis::quantum::trace(rho_out) - Complex(1.0, 0.0));
    s.check("Markov CPTP lift (gamma=0.7) completeness residual ||sum K*K - I||_F", lift_q.cptp_residual, 1e-14);
    s.require("Markov CPTP lift (gamma=0.7) generates quantum coherence, breaks center, preserves valid states",
              !lift_q.preserves_abelian_center && lift_q.coherence_generated > 0.05 &&
                  lift_q.classical_center_breaking > 0.05 && lift_q.classical_diagonal_error > 0.05 &&
                  lift_q.classical_diagonal_fidelity < 1.0 - 1e-3 && lift_q.decoherence_rate < 0.99 &&
                  is_positive_semidefinite(rho_out) && tr_err < 1e-13 && coherence_ratio(rho_out) > 0.05);
  }

  // 28. Bridge between Sections 3 & 5: von_neumann_structure confirms Abelian at gamma=0 vs non-Abelian at gamma>0.
  {
    const auto lift0 = lift_markov_to_wstar(P, 0.0);
    const auto lift1 = lift_markov_to_wstar(P, 0.6);
    const Op D = make_diagonal({1.0, 2.0, 3.0});
    std::vector<Op> gens0 = {D};
    std::vector<Op> gens1 = {D};
    for (std::size_t k = 0; k < 3; ++k) {
      gens0.push_back(lift0.evolve_state(physis::quantum::basis_state(3, k)));
      gens1.push_back(lift1.evolve_state(physis::quantum::basis_state(3, k)));
    }
    const auto vn0 = von_neumann_structure(gens0);
    const auto vn1 = von_neumann_structure(gens1);
    s.require("W*-algebra of channel outputs is Abelian (D_3) at gamma=0 and non-commutative (M_3) at gamma>0",
              vn0.is_abelian && vn0.dim_bicommutant_complex == 3 && vn0.dim_center_complex == 3 &&
                  !vn1.is_abelian && vn1.dim_bicommutant_complex == 9 && vn1.is_factor &&
                  vn1.noncommutativity_index > 0.8);
  }

  // 29. Monotonic coherence & center-breaking growth as gamma increases from 0 -> 0.25 -> 0.6 -> 1.0, plus custom H_mix.
  {
    const auto l0 = lift_markov_to_wstar(P, 0.0);
    const auto l1 = lift_markov_to_wstar(P, 0.25);
    const auto l2 = lift_markov_to_wstar(P, 0.60);
    const auto l3 = lift_markov_to_wstar(P, 1.00);
    Op H_custom(3);
    H_custom(0, 1) = Complex(0.0, 0.5);
    H_custom(1, 0) = Complex(0.0, -0.5);
    H_custom(1, 2) = Complex(0.5, 0.0);
    H_custom(2, 1) = Complex(0.5, 0.0);
    const auto lc = lift_markov_to_wstar(P, 0.8, H_custom);
    s.require("Coherence grows monotonically with gamma and custom H_mix lift maintains CPTP & LossManifest",
              l0.coherence_generated < l1.coherence_generated &&
                  l1.coherence_generated < l2.coherence_generated &&
                  l2.coherence_generated < l3.coherence_generated && lc.cptp_residual < 1e-14 &&
                  lc.coherence_generated > 0.05 && !lc.loss_manifest.preserved.empty() &&
                  !lc.loss_manifest.lost.empty());
  }

  // =========================================================================
  // 6. Strict Input Validation & Exception Safety
  // =========================================================================

  // 30. Dimension validation (n = 0, n = 25 > kMaxOperatorDim, mismatched dims, corrupted storage).
  {
    Op empty_op(0);
    Op big_op(25);
    Op bad_storage(2);
    bad_storage.a.pop_back();
    const Op id2 = Op::identity(2);
    const Op id3 = Op::identity(3);
    s.require("Rejects invalid dimensions (n=0, n=25, mismatched dims, corrupted storage)",
              throws_invalid([&] { (void)hermitian_eigen(empty_op); }) &&
                  throws_invalid([&] { (void)hermitian_eigen(big_op); }) &&
                  throws_invalid([&] { (void)cstar_norm(big_op); }) &&
                  throws_invalid([&] { (void)frobenius_norm(bad_storage); }) &&
                  throws_invalid([&] { (void)commutator(id2, id3); }) &&
                  throws_invalid([&] { (void)von_neumann_structure(std::vector<Op>{}); }));
  }

  // 31. Non-finite entry rejection (NaN, +Inf, -Inf) across operators, scalars, and Markov matrices.
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    Op H_nan = Op::identity(2);
    H_nan(0, 1) = Complex(nan, 0.0);
    H_nan(1, 0) = Complex(nan, 0.0);
    Op H_inf = Op::identity(2);
    H_inf(1, 1) = Complex(0.0, inf);
    calx::linalg::Matrix P_nan = P;
    P_nan(0, 0) = nan;
    const Op rho_ok = Complex(0.5, 0.0) * Op::identity(2);
    const Op H_ok = physis::quantum::pauli_z();

    s.require("Rejects NaN/Inf in operators, scalars (beta, t, gamma), and transition matrices",
              throws_invalid([&] { (void)hermitian_eigen(H_nan); }) &&
                  throws_invalid([&] { (void)cstar_norm(H_inf); }) &&
                  throws_invalid([&] { (void)unitary_evolution(H_ok, nan); }) &&
                  throws_invalid([&] { (void)gibbs_state(H_ok, inf); }) &&
                  throws_invalid([&] { (void)tomita_takesaki_kms(rho_ok, H_ok, nan); }) &&
                  throws_invalid([&] { (void)lift_markov_to_wstar(P_nan, 0.0); }) &&
                  throws_invalid([&] { (void)lift_markov_to_wstar(P, nan); }));
  }

  // 32. Non-Hermitian, non-idempotent, and invalid spectral interval rejection.
  {
    Op non_herm(2);
    non_herm(0, 1) = Complex(1.0, 0.0);
    const Op not_proj = Complex(0.5, 0.0) * Op::identity(2);
    const Op H = physis::quantum::pauli_z();
    s.require("Rejects non-Hermitian inputs, non-idempotent projections, and inverted spectral ranges",
              throws_invalid([&] { (void)hermitian_eigen(non_herm); }) &&
                  throws_invalid([&] { (void)gibbs_state(non_herm, 1.0); }) &&
                  throws_invalid([&] { (void)spectral_projection(H, 2.0, -1.0); }) &&
                  throws_invalid([&] { (void)k0_rank(not_proj); }) &&
                  throws_invalid([&] { (void)k0_rank(non_herm); }));
  }

  // 33. Non-PSD, wrong-trace, non-faithful states and invalid beta/t rejection.
  {
    const Op non_psd = make_diagonal({1.2, -0.2});
    const Op bad_trace = make_diagonal({0.4, 0.4});
    const Op pure2 = physis::quantum::basis_state(2, 0);
    const Op H2 = physis::quantum::pauli_z();
    const Op rho2 = Complex(0.5, 0.0) * Op::identity(2);
    s.require("Rejects non-PSD / wrong-trace states, non-faithful KMS states, beta<=0, and t<0",
              throws_invalid([&] { (void)gns_representation(non_psd); }) &&
                  throws_invalid([&] { (void)gns_representation(bad_trace); }) &&
                  throws_invalid([&] { (void)von_neumann_entropy(non_psd); }) &&
                  throws_invalid([&] { (void)tomita_takesaki_kms(pure2, H2, 1.0); }) &&
                  throws_invalid([&] { (void)tomita_takesaki_kms(rho2, H2, 0.0); }) &&
                  throws_invalid([&] { (void)tomita_takesaki_kms(rho2, H2, -1.0); }) &&
                  throws_invalid([&] { (void)lindblad_wstar_diagnostics(H2, {}, rho2, -0.1, 1.0); }));
  }

  // 34. Non-stochastic Markov transition matrix and out-of-range gamma rejection.
  {
    calx::linalg::Matrix P_neg = P;
    P_neg(0, 0) = -0.1;
    P_neg(0, 1) = 1.0;
    P_neg(0, 2) = 0.1;
    calx::linalg::Matrix P_bad_sum = P;
    P_bad_sum(1, 1) = 0.9;
    s.require("Rejects non-stochastic transition matrices and gamma outside [0, 1]",
              throws_invalid([&] { (void)lift_markov_to_wstar(P_neg, 0.0); }) &&
                  throws_invalid([&] { (void)lift_markov_to_wstar(P_bad_sum, 0.0); }) &&
                  throws_invalid([&] { (void)lift_markov_to_wstar(P, -0.05); }) &&
                  throws_invalid([&] { (void)lift_markov_to_wstar(P, 1.05); }));
  }

  // =========================================================================
  // 7. Hardening Regression Tests (C1, C2, C3, M1)
  // =========================================================================

  // 35. C1: Closed unitary Lindbladian (dim ker L > 1) produces exact PSD stationary state & finite spectral_gap.
  {
    const Op H_u = physis::quantum::pauli_x() + Complex(2.0, 0.0) * physis::quantum::pauli_z();
    const Op rho0 = physis::quantum::basis_state(2, 0);
    const auto diag_u = lindblad_wstar_diagnostics(H_u, {}, rho0, 1.0, 1.0);

    // Trivial / scalar Lindbladian (n=1 and H = c*I, jumps={}) must report finite spectral_gap == 0.0.
    Op H1(1);
    H1(0, 0) = Complex(1.5, 0.0);
    const auto diag_n1 = lindblad_wstar_diagnostics(H1, {}, Op::identity(1), 0.5, 1.0);
    const Op H_id = Complex(3.0, 0.0) * Op::identity(2);
    const auto diag_id = lindblad_wstar_diagnostics(H_id, {}, Complex(0.5, 0.0) * Op::identity(2), 0.5, 1.0);

    s.require("C1: Closed unitary H=sx+2sz yields strictly PSD faithful stationary state and finite spectral_gap",
              diag_u.stationary_dimension > 1 && is_positive_semidefinite(diag_u.rho_stationary) &&
                  std::abs(physis::quantum::trace(diag_u.rho_stationary) - Complex(1.0, 0.0)) < 1e-12 &&
                  diag_u.stationary_residual < 1e-10 && diag_u.purity_stationary <= 1.0 &&
                  diag_u.entropy_stationary >= 0.0 && diag_u.relative_entropy_to_gibbs >= 0.0 &&
                  diag_u.stationary_is_faithful && std::isfinite(diag_u.spectral_gap) &&
                  std::isfinite(diag_n1.spectral_gap) && diag_n1.spectral_gap == 0.0 &&
                  std::isfinite(diag_id.spectral_gap) && diag_id.spectral_gap == 0.0);
  }

  // 36. C2: Sub-tolerance antihermitian perturbation must not be amplified into full non-Abelian algebra.
  {
    Op G = make_diagonal({1.0, 2.0, 3.0});
    G(0, 1) = Complex(0.0, 1e-13);
    G(1, 0) = Complex(0.0, 1e-13);
    G(1, 2) = Complex(0.0, 1e-13);
    G(2, 1) = Complex(0.0, 1e-13);
    const auto vn = von_neumann_structure(3, {G}, 1e-9);
    s.require("C2: Sub-tolerance 1e-13i perturbation on diag(1,2,3) preserves Abelian D_3 (dim=3)",
              vn.dim_commutant_complex == 3 && vn.dim_bicommutant_complex == 3 &&
                  vn.dim_center_complex == 3 && vn.is_abelian && !vn.is_factor &&
                  std::fabs(vn.noncommutativity_index) < 1e-14);
  }

  // 37. C3: n=9 KMS basis detects band-distance-4 off-diagonal coherence with zero blind spots.
  {
    const std::size_t n9 = 9;
    std::vector<double> energies(n9);
    for (std::size_t i = 0; i < n9; ++i) energies[i] = 0.25 * static_cast<double>(i);
    const Op H9 = make_diagonal(energies);
    const double beta = 0.8;
    const Op rho_gibbs = gibbs_state(H9, beta);
    Op rho_band4 = rho_gibbs;
    const double eps = 0.02;
    rho_band4(0, 4) += Complex(eps, 0.0);
    rho_band4(4, 0) += Complex(eps, 0.0);

    const auto kms_eq = tomita_takesaki_kms(rho_gibbs, H9, beta);
    const auto kms_neq = tomita_takesaki_kms(rho_band4, H9, beta);
    s.require("C3: n=9 KMS test detects band-distance-4 coherence while Gibbs state remains < 1e-12",
              kms_eq.is_kms_equilibrium && kms_eq.kms_basis_max_residual < 1e-12 &&
                  !kms_neq.is_kms_equilibrium && kms_neq.kms_basis_max_residual > 1e-2 &&
                  kms_neq.kms_basis_mean_residual > 1e-4 && kms_neq.relative_entropy > 0.0);
  }

  // 38. M1: Guard beta * spectral_spread > 700 before exp_neg * exp_pos overflow.
  {
    const Op H_wide = make_diagonal({0.0, 100.0});
    const Op rho_mix = Complex(0.5, 0.0) * Op::identity(2);
    s.require("M1: Rejects beta * spectral_spread > 700 before exp overflow/NaN in sigma_ibeta",
              throws_invalid([&] { (void)tomita_takesaki_kms(rho_mix, H_wide, 8.0); }));
  }

  return s.done();
}
