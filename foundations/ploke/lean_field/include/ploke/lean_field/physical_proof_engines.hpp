// Dynamical Systems as Physical Proof Assistants: Eight-Class Substrate Adequacy,
// Analog BPS Relaxers, Molecular CRN / DNA Polymer-Tethered Engines, Photonic
// Interferometric Holonomy, Fluid-Morphological & Neuromorphic Spiking Networks,
// Closed Adiabatic Quantum & Open-Quantum GKSL/Lindblad DFS Proof Checkers,
// Energy-Time-Error Pareto Scaling, and Hybrid Physical-Discovery + de Bruijn
// Kernel Architectures (ploke::lean_field::phys_proof, ADR 0221).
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
#include <complex>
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

namespace ploke::lean_field::phys_proof {

// ============================================================================
// Pure Deterministic Linear-Algebra, Complex Matrix, & ODE Helpers
// ============================================================================

namespace detail {

using Complex = std::complex<double>;

struct ComplexMatrix {
  std::size_t n = 0U;
  std::vector<Complex> a;

  ComplexMatrix() = default;
  explicit ComplexMatrix(std::size_t dim) : n(dim), a(dim * dim, Complex(0.0, 0.0)) {}

  Complex& operator()(std::size_t r, std::size_t c) { return a[r * n + c]; }
  const Complex& operator()(std::size_t r, std::size_t c) const { return a[r * n + c]; }

  static ComplexMatrix identity(std::size_t dim) {
    ComplexMatrix I(dim);
    for (std::size_t i = 0U; i < dim; ++i) I(i, i) = Complex(1.0, 0.0);
    return I;
  }
};

inline ComplexMatrix cmat_add(const ComplexMatrix& A, const ComplexMatrix& B) {
  ComplexMatrix C(A.n);
  for (std::size_t i = 0U; i < A.a.size(); ++i) C.a[i] = A.a[i] + B.a[i];
  return C;
}

inline ComplexMatrix cmat_sub(const ComplexMatrix& A, const ComplexMatrix& B) {
  ComplexMatrix C(A.n);
  for (std::size_t i = 0U; i < A.a.size(); ++i) C.a[i] = A.a[i] - B.a[i];
  return C;
}

inline ComplexMatrix cmat_scale(const ComplexMatrix& A, Complex s) {
  ComplexMatrix C(A.n);
  for (std::size_t i = 0U; i < A.a.size(); ++i) C.a[i] = A.a[i] * s;
  return C;
}

inline ComplexMatrix cmat_mul(const ComplexMatrix& A, const ComplexMatrix& B) {
  const std::size_t n = A.n;
  ComplexMatrix C(n);
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t k = 0U; k < n; ++k) {
      const Complex aik = A(i, k);
      if (aik == Complex(0.0, 0.0)) continue;
      for (std::size_t j = 0U; j < n; ++j) {
        C(i, j) += aik * B(k, j);
      }
    }
  }
  return C;
}

inline ComplexMatrix cmat_dagger(const ComplexMatrix& A) {
  const std::size_t n = A.n;
  ComplexMatrix D(n);
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      D(i, j) = std::conj(A(j, i));
    }
  }
  return D;
}

inline Complex cmat_trace(const ComplexMatrix& A) {
  Complex tr(0.0, 0.0);
  for (std::size_t i = 0U; i < A.n; ++i) tr += A(i, i);
  return tr;
}

inline double cmat_frobenius_norm(const ComplexMatrix& A) {
  double s = 0.0;
  for (const Complex& z : A.a) s += std::norm(z);
  return std::sqrt(s);
}

// Exact eigenvalues of a Hermitian n x n matrix H = A + i B via its 2n x 2n real
// symmetric representation [[A, -B], [B, A]] (each eigenvalue appears twice).
inline std::vector<double> hermitian_eigenvalues(const ComplexMatrix& H) {
  const std::size_t n = H.n;
  if (n == 0U) return {};
  calx::linalg::Matrix M(2U * n);
  for (std::size_t i = 0U; i < n; ++i) {
    for (std::size_t j = 0U; j < n; ++j) {
      const Complex hij = 0.5 * (H(i, j) + std::conj(H(j, i)));
      const double re = hij.real();
      const double im = hij.imag();
      M(i, j) = re;
      M(n + i, n + j) = re;
      M(i, n + j) = -im;
      M(n + i, j) = im;
    }
  }
  const JacobiEigenResult eig = jacobi_symmetric_eigen(M);
  std::vector<double> vals;
  vals.reserve(n);
  for (std::size_t k = 0U; k < n; ++k) {
    vals.push_back(0.5 * (eig.values[2U * k] + eig.values[2U * k + 1U]));
  }
  return vals;
}

// Deterministic complex linear solve A x = b via Gaussian elimination with partial pivoting.
inline std::vector<Complex> cmat_solve(ComplexMatrix A, std::vector<Complex> b) {
  const std::size_t n = A.n;
  if (n == 0U || b.size() != n) return {};
  for (std::size_t col = 0U; col < n; ++col) {
    std::size_t piv = col;
    double best = std::abs(A(col, col));
    for (std::size_t r = col + 1U; r < n; ++r) {
      const double mag = std::abs(A(r, col));
      if (mag > best) {
        best = mag;
        piv = r;
      }
    }
    if (piv != col) {
      for (std::size_t c = col; c < n; ++c) std::swap(A(col, c), A(piv, c));
      std::swap(b[col], b[piv]);
    }
    const Complex diag = A(col, col);
    if (std::abs(diag) <= 1e-30) continue;
    for (std::size_t r = col + 1U; r < n; ++r) {
      const Complex factor = A(r, col) / diag;
      if (factor == Complex(0.0, 0.0)) continue;
      A(r, col) = Complex(0.0, 0.0);
      for (std::size_t c = col + 1U; c < n; ++c) {
        A(r, c) -= factor * A(col, c);
      }
      b[r] -= factor * b[col];
    }
  }
  std::vector<Complex> x(n, Complex(0.0, 0.0));
  for (std::size_t r = n; r-- > 0U;) {
    Complex acc = b[r];
    for (std::size_t c = r + 1U; c < n; ++c) acc -= A(r, c) * x[c];
    x[r] = (std::abs(A(r, r)) > 1e-30) ? (acc / A(r, r)) : Complex(0.0, 0.0);
  }
  return x;
}

inline std::vector<double> rmat_vec(const calx::linalg::Matrix& M, const std::vector<double>& v) {
  std::vector<double> out(M.n, 0.0);
  for (std::size_t r = 0U; r < M.n; ++r) {
    double acc = 0.0;
    for (std::size_t c = 0U; c < M.n; ++c) acc += M(r, c) * v[c];
    out[r] = acc;
  }
  return out;
}

inline double rvec_dot(const std::vector<double>& u, const std::vector<double>& v) {
  double s = 0.0;
  for (std::size_t i = 0U; i < u.size(); ++i) s += u[i] * v[i];
  return s;
}

inline double rvec_norm(const std::vector<double>& u) { return std::sqrt(rvec_dot(u, u)); }

inline double rvec_diff_norm(const std::vector<double>& u, const std::vector<double>& v) {
  double s = 0.0;
  for (std::size_t i = 0U; i < u.size(); ++i) {
    const double d = u[i] - v[i];
    s += d * d;
  }
  return std::sqrt(s);
}

inline double cubic_manhattan_hops(std::size_t n_nodes) {
  if (n_nodes <= 1U) return 0.0;
  const double L = std::cbrt(static_cast<double>(n_nodes));
  return (L > 1.0) ? (L - 1.0 / L) : 0.0;
}

}  // namespace detail

// ============================================================================
// DP1: Eight-Class Substrate Adequacy & Obstruction Atlas
// ============================================================================

enum class SubstrateClass : std::uint8_t {
  I_DiscreteAutomaton = 0,
  II_AnalogThermodynamic = 1,
  III_MolecularCRN_Polymer = 2,
  IV_PhotonicInterferometer = 3,
  V_FluidMorphological = 4,
  VI_NeuromorphicSpiking = 5,
  VII_AdiabaticQuantum = 6,
  VIII_OpenQuantumLindbladDFS = 7
};

enum class CriterionId : std::uint8_t {
  DiracDependentCoupling = 0,
  NoncommutativeBinding = 1,
  GlobalWardConservation = 2,
  NonlocalWilsonHolonomy = 3,
  AutonomousSearchRelaxation = 4,
  ZeroErrorT0Soundness = 5
};

enum class CapabilityLevel : std::uint8_t {
  Absent = 0,
  Partial = 1,
  Native = 2
};

struct SubstrateProfile {
  SubstrateClass id = SubstrateClass::I_DiscreteAutomaton;
  std::string name;
  bool is_continuous_physical = false;
  // Indexed by CriterionId (0..5):
  //   0: dirac_dependent_coupling
  //   1: noncommutative_binding
  //   2: global_ward_conservation
  //   3: nonlocal_wilson_holonomy
  //   4: autonomous_search_relaxation
  //   5: zero_error_t0_soundness
  std::array<CapabilityLevel, 6> capabilities{};
  int score_numerator = 0;           // sum of capabilities in [0..12]
  int score_denominator = 12;        // exact rational denominator
  double rational_score = 0.0;       // score_numerator / 12.0
  std::size_t native_count = 0U;     // number of Native (2) criteria
  std::size_t partial_count = 0U;    // number of Partial (1) criteria
  std::size_t absent_count = 0U;     // number of Absent (0) criteria
  std::vector<std::string> obstruction_codes;
};

struct SubstrateAdequacyAtlas {
  std::array<std::string, 6> criterion_names;
  std::vector<SubstrateProfile> profiles;  // all 8 dynamical-system classes
  std::array<std::array<int, 8>, 8> pairwise_separation_l1{};
  std::size_t max_single_substrate_native_count = 0U;
  std::size_t max_continuous_native_count = 0U;
  int min_offdiag_separation_l1 = 0;
  std::array<CapabilityLevel, 6> hybrid_kernel_plus_dfs_union{};
  std::array<CapabilityLevel, 6> hybrid_kernel_plus_photonic_spiking_union{};
  bool no_single_substrate_hits_all_six = false;
  bool no_continuous_substrate_zero_error = false;
  bool all_eight_profiles_distinct = false;
  bool every_criterion_realized_natively_by_some_class = false;
  bool hybrid_covers_all_six_native = false;
  bool atlas_verified = false;
};

inline SubstrateProfile make_substrate_profile(SubstrateClass id, std::string name,
                                               bool is_continuous,
                                               std::array<CapabilityLevel, 6> caps,
                                               std::vector<std::string> obstructions) {
  SubstrateProfile p;
  p.id = id;
  p.name = std::move(name);
  p.is_continuous_physical = is_continuous;
  p.capabilities = caps;
  p.score_denominator = 12;
  int sum = 0;
  for (CapabilityLevel lvl : caps) {
    const int v = static_cast<int>(lvl);
    sum += v;
    if (lvl == CapabilityLevel::Native) {
      ++p.native_count;
    } else if (lvl == CapabilityLevel::Partial) {
      ++p.partial_count;
    } else {
      ++p.absent_count;
    }
  }
  p.score_numerator = sum;
  p.rational_score = static_cast<double>(sum) / static_cast<double>(p.score_denominator);
  p.obstruction_codes = std::move(obstructions);
  return p;
}

inline SubstrateAdequacyAtlas run_substrate_adequacy_atlas() {
  using CL = CapabilityLevel;
  SubstrateAdequacyAtlas atlas;
  atlas.criterion_names = {
      "dirac_dependent_coupling",
      "noncommutative_binding",
      "global_ward_conservation",
      "nonlocal_wilson_holonomy",
      "autonomous_search_relaxation",
      "zero_error_t0_soundness",
  };

  atlas.profiles.reserve(8U);
  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::I_DiscreteAutomaton, "I_DiscreteAutomaton", false,
      {CL::Native, CL::Native, CL::Native, CL::Partial, CL::Absent, CL::Native},
      {"NO_AUTONOMOUS_RELAXATION", "LOCALITY_3D_ROUTING"}));

  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::II_AnalogThermodynamic, "II_AnalogThermodynamic", true,
      {CL::Partial, CL::Absent, CL::Partial, CL::Absent, CL::Native, CL::Absent},
      {"THERMAL_GIBBS_FLOOR", "GLASS_TRAP_BASINS", "COMMUTATIVE_AMPLITUDE_LOSS"}));

  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::III_MolecularCRN_Polymer, "III_MolecularCRN_Polymer", true,
      {CL::Partial, CL::Native, CL::Native, CL::Absent, CL::Native, CL::Absent},
      {"WELL_MIXED_BOSONIC_ORDER_LOSS", "STERIC_THERMAL_LEAKAGE", "DIFFUSION_LATENCY"}));

  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::IV_PhotonicInterferometer, "IV_PhotonicInterferometer", true,
      {CL::Absent, CL::Partial, CL::Native, CL::Native, CL::Partial, CL::Absent},
      {"LINEAR_OPTICS_KERR_DEFICIT", "PHASE_SHOT_NOISE"}));

  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::V_FluidMorphological, "V_FluidMorphological", true,
      {CL::Absent, CL::Absent, CL::Native, CL::Partial, CL::Native, CL::Absent},
      {"VISCOUS_DISPERSION_ERROR", "CONTINUUM_BINDING_DEFICIT"}));

  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::VI_NeuromorphicSpiking, "VI_NeuromorphicSpiking", true,
      {CL::Partial, CL::Native, CL::Partial, CL::Partial, CL::Native, CL::Absent},
      {"SPIKE_JITTER_NOISE", "APPROXIMATE_DEPENDENT_GATING"}));

  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::VII_AdiabaticQuantum, "VII_AdiabaticQuantum", true,
      {CL::Native, CL::Partial, CL::Native, CL::Native, CL::Partial, CL::Absent},
      {"ADIABATIC_GAP_COLLAPSE", "DIABATIC_LANDAU_ZENER_ERROR", "CRYO_READOUT_TAX"}));

  atlas.profiles.push_back(make_substrate_profile(
      SubstrateClass::VIII_OpenQuantumLindbladDFS, "VIII_OpenQuantumLindbladDFS", true,
      {CL::Native, CL::Partial, CL::Native, CL::Native, CL::Native, CL::Absent},
      {"FINITE_BATH_THERMAL_LEAKAGE", "CRYO_READOUT_TAX", "HILBERT_ENCODING_OVERHEAD"}));

  // Compute exact 8x8 L1 pairwise structural separation matrix.
  int min_offdiag = 100;
  for (std::size_t i = 0U; i < 8U; ++i) {
    for (std::size_t j = 0U; j < 8U; ++j) {
      int dist = 0;
      for (std::size_t c = 0U; c < 6U; ++c) {
        const int ci = static_cast<int>(atlas.profiles[i].capabilities[c]);
        const int cj = static_cast<int>(atlas.profiles[j].capabilities[c]);
        dist += (ci >= cj) ? (ci - cj) : (cj - ci);
      }
      atlas.pairwise_separation_l1[i][j] = dist;
      if (i != j) min_offdiag = std::min(min_offdiag, dist);
    }
  }
  atlas.min_offdiag_separation_l1 = min_offdiag;
  atlas.all_eight_profiles_distinct = (min_offdiag >= 1);

  bool no_cont_zero_err = true;
  std::size_t max_native = 0U;
  std::size_t max_cont_native = 0U;
  for (const auto& p : atlas.profiles) {
    max_native = std::max(max_native, p.native_count);
    if (p.is_continuous_physical) {
      max_cont_native = std::max(max_cont_native, p.native_count);
      if (p.capabilities[static_cast<std::size_t>(CriterionId::ZeroErrorT0Soundness)] !=
          CL::Absent) {
        no_cont_zero_err = false;
      }
    }
  }
  atlas.max_single_substrate_native_count = max_native;
  atlas.max_continuous_native_count = max_cont_native;
  atlas.no_single_substrate_hits_all_six = (max_native < 6U);
  atlas.no_continuous_substrate_zero_error = no_cont_zero_err;

  // Verify every criterion is natively achieved by at least one class and non-native in at least one.
  bool all_crit_covered = true;
  for (std::size_t c = 0U; c < 6U; ++c) {
    bool has_native = false;
    bool has_non_native = false;
    for (const auto& p : atlas.profiles) {
      if (p.capabilities[c] == CL::Native) has_native = true;
      else has_non_native = true;
    }
    if (!has_native || !has_non_native) all_crit_covered = false;
  }
  atlas.every_criterion_realized_natively_by_some_class = all_crit_covered;

  // Hybrid pointwise-maximum unions:
  //   (A) Discrete Kernel (I) + Open-Quantum Lindblad DFS (VIII)
  //   (B) Discrete Kernel (I) + Photonic (IV) + Neuromorphic Spiking (VI)
  bool hybrid_a_all = true;
  bool hybrid_b_all = true;
  for (std::size_t c = 0U; c < 6U; ++c) {
    const int u_a = std::max(static_cast<int>(atlas.profiles[0U].capabilities[c]),
                             static_cast<int>(atlas.profiles[7U].capabilities[c]));
    const int u_b = std::max({static_cast<int>(atlas.profiles[0U].capabilities[c]),
                              static_cast<int>(atlas.profiles[3U].capabilities[c]),
                              static_cast<int>(atlas.profiles[5U].capabilities[c])});
    atlas.hybrid_kernel_plus_dfs_union[c] = static_cast<CL>(u_a);
    atlas.hybrid_kernel_plus_photonic_spiking_union[c] = static_cast<CL>(u_b);
    if (u_a != 2) hybrid_a_all = false;
    if (u_b != 2) hybrid_b_all = false;
  }
  atlas.hybrid_covers_all_six_native = hybrid_a_all && hybrid_b_all;

  atlas.atlas_verified =
      (atlas.profiles.size() == 8U) && atlas.no_single_substrate_hits_all_six &&
      atlas.no_continuous_substrate_zero_error && atlas.all_eight_profiles_distinct &&
      atlas.every_criterion_realized_natively_by_some_class && atlas.hybrid_covers_all_six_native;
  return atlas;
}

// ============================================================================
// DP2: Analog Gradient / Langevin / Ising BPS Proof Relaxer
// ============================================================================

struct BpsFlowSample {
  double time_t = 0.0;
  double energy_exact = 0.0;
  double energy_rk4 = 0.0;
  double valid_fidelity_exact = 0.0;
  double valid_fidelity_rk4 = 0.0;
  double invalid_norm_sq_exact = 0.0;
  double exp_decay_upper_bound = 0.0;  // ||(I - P_valid) psi(0)||^2 * exp(-2 t Delta E_err)
  double rk4_vs_exact_l2_err = 0.0;
};

struct DoubleWellThermalPoint {
  double beta = 1.0;
  double bps_P_false_exact = 0.0;
  double bps_P_false_upper_bound = 0.0;
  double kramers_escape_rate = 0.0;  // sqrt(U''(x_trap)*|U''(x_bar)|)/(2*pi) * exp(-beta*dU_esc)
  bool thermal_bound_holds = false;
};

struct AnalogBpsRelaxerReport {
  double mass_gap_delta_E = 0.0;
  double initial_valid_fidelity = 0.0;
  double final_valid_fidelity = 0.0;
  double initial_energy = 0.0;
  double final_energy = 0.0;
  double max_rk4_vs_exact_err = 0.0;
  double measured_asymptotic_decay_rate = 0.0;  // approaches 2 * Delta E_err = 2.0
  double expected_asymptotic_decay_rate = 2.0;
  double decay_rate_err = 0.0;
  bool exp_bound_holds_all_times = false;
  std::vector<BpsFlowSample> bps_trajectory;  // t = 0, 1, ..., 10

  // Non-convex asymmetric double-well Ising trap:
  //   U(x) = x^4 + (1/3) x^3 - 2 x^2 - x + 5/3
  //   Exact critical points: x_valid = +1 (U=0), x_bar = -1/4 (U=1375/768), x_trap = -1 (U=4/3)
  //   Exact escape barrier: dU_esc = 117/256 = 0.45703125
  double trap_start_x = -0.6;
  double trap_final_x = 0.0;
  double trap_final_energy = 0.0;
  double expected_trap_energy = 4.0 / 3.0;
  double valid_basin_start_x = 0.1;
  double valid_basin_final_x = 0.0;
  double valid_basin_final_energy = 0.0;
  double barrier_height_dU_esc = 117.0 / 256.0;
  bool gradient_trapping_demonstrated = false;

  // Thermal wall & Kramers escape trade-off across beta in {0.5, 1, 2, 4, 8, 12, 16}
  std::vector<DoubleWellThermalPoint> thermal_tradeoff;
  bool escape_vs_soundness_dilemma_verified = false;
  bool all_dp2_checks_verified = false;
};

inline AnalogBpsRelaxerReport run_analog_bps_relaxer() {
  AnalogBpsRelaxerReport rep;

  const BpsVerificationHamiltonian bps = build_bps_verification_hamiltonian(1.0, 1.0, 1.0);
  const calx::linalg::Matrix& H = bps.H_check;
  const JacobiEigenResult eig = jacobi_symmetric_eigen(H);
  rep.mass_gap_delta_E = eig.values[bps.n_valid];  // exact 1.0

  // Exact normalized initial state psi(0) in R^{12}:
  //   valid components (0..3) = 1/6, invalid components (4..11) = +-1/3 (alternating signs)
  //   => ||psi(0)||^2 = 4/36 + 8/9 = 1, F_valid(0) = 1/9, invalid norm^2 = 8/9,
  //   with strong overlap (7/15) on the lowest excited gap mode E = 1.0.
  std::vector<double> psi0(12U, 0.0);
  for (std::size_t i = 0U; i < 4U; ++i) psi0[i] = 1.0 / 6.0;
  for (std::size_t i = 4U; i < 12U; ++i) psi0[i] = ((i % 2U == 0U) ? 1.0 : -1.0) / 3.0;

  // Spectral coefficients c_k = (V^T psi0)_k for closed-form psi(t) = V diag(exp(-t E_k)) c.
  std::vector<double> spec_c(12U, 0.0);
  for (std::size_t k = 0U; k < 12U; ++k) {
    double acc = 0.0;
    for (std::size_t i = 0U; i < 12U; ++i) acc += eig.vectors(i, k) * psi0[i];
    spec_c[k] = acc;
  }

  auto eval_exact_psi = [&](double t) -> std::vector<double> {
    std::vector<double> psi(12U, 0.0);
    for (std::size_t k = 0U; k < 12U; ++k) {
      const double coeff = spec_c[k] * std::exp(-t * std::max(0.0, eig.values[k]));
      for (std::size_t i = 0U; i < 12U; ++i) psi[i] += eig.vectors(i, k) * coeff;
    }
    return psi;
  };

  auto state_energy = [&](const std::vector<double>& psi) -> double {
    const double n2 = detail::rvec_dot(psi, psi);
    if (n2 <= 0.0) return 0.0;
    return detail::rvec_dot(psi, detail::rmat_vec(H, psi)) / n2;
  };

  auto valid_norm_sq = [&](const std::vector<double>& psi) -> double {
    double s = 0.0;
    for (std::size_t i = 0U; i < bps.n_valid; ++i) s += psi[i] * psi[i];
    return s;
  };

  auto invalid_norm_sq = [&](const std::vector<double>& psi) -> double {
    double s = 0.0;
    for (std::size_t i = bps.n_valid; i < psi.size(); ++i) s += psi[i] * psi[i];
    return s;
  };

  const double init_inv_norm_sq = invalid_norm_sq(psi0);  // exact 8/9

  // Integrate d psi / dt = -H_check psi via classical RK4 with dt = 0.01 over t in [0, 10].
  std::vector<double> psi_rk4 = psi0;
  constexpr double dt = 0.01;
  constexpr std::size_t steps_per_unit = 100U;
  constexpr std::size_t n_units = 10U;

  auto rhs_bps = [&](const std::vector<double>& y) -> std::vector<double> {
    std::vector<double> dy = detail::rmat_vec(H, y);
    for (double& v : dy) v = -v;
    return dy;
  };

  auto record_sample = [&](double t, const std::vector<double>& cur_rk4) {
    const std::vector<double> ex = eval_exact_psi(t);
    const double n2_ex = detail::rvec_dot(ex, ex);
    const double n2_rk = detail::rvec_dot(cur_rk4, cur_rk4);
    BpsFlowSample smp;
    smp.time_t = t;
    smp.energy_exact = state_energy(ex);
    smp.energy_rk4 = state_energy(cur_rk4);
    smp.valid_fidelity_exact = valid_norm_sq(ex) / n2_ex;
    smp.valid_fidelity_rk4 = valid_norm_sq(cur_rk4) / n2_rk;
    smp.invalid_norm_sq_exact = invalid_norm_sq(ex);
    smp.exp_decay_upper_bound = init_inv_norm_sq * std::exp(-2.0 * t * rep.mass_gap_delta_E);
    smp.rk4_vs_exact_l2_err = detail::rvec_diff_norm(cur_rk4, ex);
    rep.max_rk4_vs_exact_err = std::max(rep.max_rk4_vs_exact_err, smp.rk4_vs_exact_l2_err);
    rep.bps_trajectory.push_back(smp);
  };

  record_sample(0.0, psi_rk4);
  for (std::size_t u = 1U; u <= n_units; ++u) {
    for (std::size_t st = 0U; st < steps_per_unit; ++st) {
      const std::vector<double> k1 = rhs_bps(psi_rk4);
      std::vector<double> y2(12U), y3(12U), y4(12U);
      for (std::size_t i = 0U; i < 12U; ++i) y2[i] = psi_rk4[i] + 0.5 * dt * k1[i];
      const std::vector<double> k2 = rhs_bps(y2);
      for (std::size_t i = 0U; i < 12U; ++i) y3[i] = psi_rk4[i] + 0.5 * dt * k2[i];
      const std::vector<double> k3 = rhs_bps(y3);
      for (std::size_t i = 0U; i < 12U; ++i) y4[i] = psi_rk4[i] + dt * k3[i];
      const std::vector<double> k4 = rhs_bps(y4);
      for (std::size_t i = 0U; i < 12U; ++i) {
        psi_rk4[i] += (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
      }
    }
    record_sample(static_cast<double>(u), psi_rk4);
  }

  rep.initial_valid_fidelity = rep.bps_trajectory.front().valid_fidelity_exact;
  rep.final_valid_fidelity = rep.bps_trajectory.back().valid_fidelity_exact;
  rep.initial_energy = rep.bps_trajectory.front().energy_exact;
  rep.final_energy = rep.bps_trajectory.back().energy_exact;

  bool bound_all = true;
  for (const auto& smp : rep.bps_trajectory) {
    if (smp.invalid_norm_sq_exact > smp.exp_decay_upper_bound + 1e-14) bound_all = false;
  }
  rep.exp_bound_holds_all_times = bound_all;

  // Asymptotic exponential error decay rate on [8.0, 10.0]: -ln(err(10)/err(8)) / 2 -> 2 * Delta E_err.
  const double inv8 = rep.bps_trajectory[8U].invalid_norm_sq_exact;
  const double inv10 = rep.bps_trajectory[10U].invalid_norm_sq_exact;
  rep.measured_asymptotic_decay_rate = -std::log(inv10 / inv8) / 2.0;
  rep.expected_asymptotic_decay_rate = 2.0 * rep.mass_gap_delta_E;
  rep.decay_rate_err =
      std::fabs(rep.measured_asymptotic_decay_rate - rep.expected_asymptotic_decay_rate);

  // Non-convex rugged Ising double-well landscape:
  //   U(x) = x^4 + (1/3) x^3 - 2 x^2 - x + 5/3
  //   U'(x) = 4 x^3 + x^2 - 4 x - 1 = 4 (x - 1)(x + 1)(x + 1/4)
  auto U_well = [](double x) {
    return x * x * x * x + (1.0 / 3.0) * x * x * x - 2.0 * x * x - x + (5.0 / 3.0);
  };
  auto neg_dU = [](double x) { return -(4.0 * x * x * x + x * x - 4.0 * x - 1.0); };
  auto integrate_well = [&](double x0, double t_end, std::size_t n_st) -> double {
    double x = x0;
    const double h = t_end / static_cast<double>(n_st);
    for (std::size_t s = 0U; s < n_st; ++s) {
      const double k1 = neg_dU(x);
      const double k2 = neg_dU(x + 0.5 * h * k1);
      const double k3 = neg_dU(x + 0.5 * h * k2);
      const double k4 = neg_dU(x + h * k3);
      x += (h / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    }
    return x;
  };

  rep.trap_start_x = -0.6;
  rep.trap_final_x = integrate_well(rep.trap_start_x, 6.0, 600U);
  rep.trap_final_energy = U_well(rep.trap_final_x);

  rep.valid_basin_start_x = 0.1;
  rep.valid_basin_final_x = integrate_well(rep.valid_basin_start_x, 6.0, 600U);
  rep.valid_basin_final_energy = U_well(rep.valid_basin_final_x);

  rep.gradient_trapping_demonstrated =
      (std::fabs(rep.trap_final_x - (-1.0)) < 1e-10) &&
      (std::fabs(rep.trap_final_energy - rep.expected_trap_energy) < 1e-10) &&
      (std::fabs(rep.valid_basin_final_x - 1.0) < 1e-10) &&
      (std::fabs(rep.valid_basin_final_energy) < 1e-12);

  // Finite-temperature Gibbs thermal wall + Kramers escape rate across
  // beta in {0.5, 1.0, 2.0, 4.0, 8.0, 12.0, 16.0}.
  // U''(-1) = 6.0, |U''(-0.25)| = 3.75 => prefactor = sqrt(22.5) / (2 pi).
  const double kramers_prefactor = std::sqrt(6.0 * 3.75) / (2.0 * std::numbers::pi);
  const std::array<double, 7> betas = {0.5, 1.0, 2.0, 4.0, 8.0, 12.0, 16.0};
  const double dim_ratio =
      static_cast<double>(bps.n_invalid) / static_cast<double>(bps.n_valid);  // 2.0

  bool dilemma_ok = true;
  for (std::size_t idx = 0U; idx < betas.size(); ++idx) {
    const double beta = betas[idx];
    double z_val = 0.0;
    double z_inv = 0.0;
    for (std::size_t i = 0U; i < eig.values.size(); ++i) {
      const double w = std::exp(-beta * std::max(0.0, eig.values[i]));
      if (i < bps.n_valid) z_val += w;
      else z_inv += w;
    }
    DoubleWellThermalPoint pt;
    pt.beta = beta;
    pt.bps_P_false_exact = z_inv / (z_val + z_inv);
    pt.bps_P_false_upper_bound = dim_ratio * std::exp(-beta * rep.mass_gap_delta_E);
    pt.kramers_escape_rate = kramers_prefactor * std::exp(-beta * rep.barrier_height_dU_esc);
    pt.thermal_bound_holds =
        (pt.bps_P_false_exact > 0.0) &&
        (pt.bps_P_false_exact <= pt.bps_P_false_upper_bound + 1e-15);
    if (!pt.thermal_bound_holds) dilemma_ok = false;
    if (idx > 0U) {
      // As beta increases, BOTH P_false and kramers_escape_rate strictly decrease.
      if (pt.bps_P_false_exact >= rep.thermal_tradeoff.back().bps_P_false_exact) {
        dilemma_ok = false;
      }
      if (pt.kramers_escape_rate >= rep.thermal_tradeoff.back().kramers_escape_rate) {
        dilemma_ok = false;
      }
    }
    rep.thermal_tradeoff.push_back(pt);
  }
  rep.escape_vs_soundness_dilemma_verified = dilemma_ok;

  rep.all_dp2_checks_verified =
      (std::fabs(rep.mass_gap_delta_E - 1.0) <= 1e-13) &&
      (std::fabs(rep.initial_valid_fidelity - (1.0 / 9.0)) <= 1e-14) &&
      (rep.final_valid_fidelity > 0.999999) && (rep.final_energy < 1e-6) &&
      (rep.max_rk4_vs_exact_err < 1e-7) && (rep.decay_rate_err < 5e-3) &&
      rep.exp_bound_holds_all_times && rep.gradient_trapping_demonstrated &&
      rep.escape_vs_soundness_dilemma_verified;
  return rep;
}

// ============================================================================
// DP3: Molecular CRN & DNA Polymer-Tethered Proof Engine
// ============================================================================

struct StericMatchingPoint {
  double ddG_over_kT = 0.0;
  double match_affinity = 1.0;
  double mismatch_suppression = 0.0;  // exp(-ddG / kT)
  double binding_specificity = 0.0;   // 1 / (1 + exp(-ddG / kT))
  double mismatch_leakage = 0.0;      // exp(-ddG / kT) / (1 + exp(-ddG / kT))
};

struct MolecularCrnReport {
  // Part A: Well-Mixed Bosonic Mass-Action Order-Loss Proof
  //   F + A + B <-> C_app (k_fwd = 1.5, k_rev = 0.25)
  double bosonic_distinguishability = 0.0;  // exact 0.0 for App(f,a,b) vs App(f,b,a)
  double bosonic_false_collision_rate = 1.0;
  double well_mixed_final_complex = 0.0;
  double max_u1_stoich_conservation_err = 0.0;  // |([F]+[A]+[B]+3[C]) - 3.0| <= 1e-15

  // Part B: 1D Polymer-Tethered Cuntz-Toeplitz DNA Assembly (alphabet {F=0, A=1, B=2}, L=3)
  double cuntz_isometry_err = 0.0;
  double cuntz_resolution_err = 0.0;
  double polymer_inner_product_ab_ba = 0.0;    // exact <App(f,a,b) | App(f,b,a)> = 0.0
  double polymer_order_distinguishability = 0.0;  // exact 1.0
  double polymer_false_collision_rate = 0.0;      // exact 0.0
  double polymer_decoy_leakage = 0.0;             // exact 0.0

  // Part C: Steric Dirac Index Matching across ddG/kT in {2, 4, 6, 8, 10, 12, 15}
  std::vector<StericMatchingPoint> steric_sweep;

  // Part D: Autocatalytic Kinetic Proof-Rate Speedup (Physical RG Macro Discovery)
  //   Uncatalyzed: dP/dt = k0 (1 - P)
  //   Autocatalytic: dP/dt = (k0 + k_cat P)(1 - P)
  double k0_uncat = 0.25;
  double k_cat_lemma = 3.0;
  double t_half_uncat = 0.0;
  double t_half_autocat = 0.0;
  double autocatalytic_gain = 0.0;       // t_half_uncat / t_half_autocat (> 3.4x)
  double peak_rate_gain = 0.0;           // max(dP_cat/dt) / max(dP_uncat/dt) (> 3.5x)
  double autocat_rk4_vs_analytic_err = 0.0;
  double autocat_mass_conservation_err = 0.0;
  bool all_dp3_checks_verified = false;
};

inline MolecularCrnReport run_molecular_crn_proof_engine() {
  MolecularCrnReport rep;

  // --- Part A: Well-Mixed Mass-Action CRN on App(f,a,b) vs App(f,b,a) ---
  // Both ordered terms decompose into identical species multiset {F:1, A:1, B:1}.
  constexpr double k_fwd = 1.5;
  constexpr double k_rev = 0.25;
  auto evolve_well_mixed = [&](const std::array<double, 4>& init_state,
                               double& max_u1_err) -> std::array<double, 4> {
    // Stoichiometric reaction-extent RK4 integration along exact reaction vector (-1,-1,-1,+1):
    //   y(xi) = (y0 - xi, y1 - xi, y2 - xi, y3 + xi), algebraically identical to 4D RK4
    //   while eliminating O(sqrt(N) eps) floating-point rounding drift in U(1) charge Q = 3.
    const double Q0 = init_state[0] + init_state[1] + init_state[2] + 3.0 * init_state[3];
    max_u1_err = 0.0;
    auto rate_of_xi = [&](double xi) -> double {
      const double f = init_state[0] - xi;
      const double a = init_state[1] - xi;
      const double b = init_state[2] - xi;
      const double c = init_state[3] + xi;
      return k_fwd * f * a * b - k_rev * c;
    };
    double xi = 0.0;
    constexpr double dt = 0.01;
    std::array<double, 4> y = init_state;
    for (std::size_t step = 0U; step < 500U; ++step) {
      const double k1 = rate_of_xi(xi);
      const double k2 = rate_of_xi(xi + 0.5 * dt * k1);
      const double k3 = rate_of_xi(xi + 0.5 * dt * k2);
      const double k4 = rate_of_xi(xi + dt * k3);
      xi += (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
      y = {init_state[0] - xi, init_state[1] - xi, init_state[2] - xi, init_state[3] + xi};
      const double Qt = y[0] + y[1] + y[2] + 3.0 * y[3];
      max_u1_err = std::max(max_u1_err, std::fabs(Qt - Q0));
    }
    return y;
  };

  // Encode multisets from ordered sequences {0,1,2} (App(f,a,b)) and {0,2,1} (App(f,b,a)).
  auto to_multiset_state = [](const std::vector<std::size_t>& seq) -> std::array<double, 4> {
    std::array<double, 4> s{0.0, 0.0, 0.0, 0.0};
    for (std::size_t tok : seq) {
      if (tok < 3U) s[tok] += 1.0;
    }
    return s;
  };

  double err_ab = 0.0;
  double err_ba = 0.0;
  const std::array<double, 4> y_ab = evolve_well_mixed(to_multiset_state({0U, 1U, 2U}), err_ab);
  const std::array<double, 4> y_ba = evolve_well_mixed(to_multiset_state({0U, 2U, 1U}), err_ba);

  double diff_sq = 0.0;
  for (std::size_t i = 0U; i < 4U; ++i) {
    const double d = y_ab[i] - y_ba[i];
    diff_sq += d * d;
  }
  rep.bosonic_distinguishability = std::sqrt(diff_sq);
  rep.bosonic_false_collision_rate = (rep.bosonic_distinguishability <= 1e-14) ? 1.0 : 0.0;
  rep.well_mixed_final_complex = y_ab[3];
  rep.max_u1_stoich_conservation_err = std::max(err_ab, err_ba);

  // --- Part B: 1D Polymer-Tethered Cuntz-Toeplitz DNA Assembly ---
  const NonsymFockSpace fock = build_cuntz_toeplitz(3U, 3U);
  rep.cuntz_isometry_err = fock.isometry_max_err;
  rep.cuntz_resolution_err = fock.cuntz_resolution_err;

  // Build |w_ab> = L_0 L_1 L_2 |vac> and |w_ba> = L_0 L_2 L_1 |vac>.
  std::vector<double> vac(fock.dim_full, 0.0);
  vac[0U] = 1.0;
  const std::vector<double> w_ab =
      detail::rmat_vec(fock.S[0U], detail::rmat_vec(fock.S[1U], detail::rmat_vec(fock.S[2U], vac)));
  const std::vector<double> w_ba =
      detail::rmat_vec(fock.S[0U], detail::rmat_vec(fock.S[2U], detail::rmat_vec(fock.S[1U], vac)));

  rep.polymer_inner_product_ab_ba = detail::rvec_dot(w_ab, w_ba);
  rep.polymer_order_distinguishability = 1.0 - std::fabs(rep.polymer_inner_product_ab_ba);
  rep.polymer_false_collision_rate = std::fabs(rep.polymer_inner_product_ab_ba);

  const ValidProjectorReport proj =
      build_valid_term_projector(fock, {{0U, 1U, 2U}}, {{0U, 2U, 1U}});
  rep.polymer_decoy_leakage = proj.max_decoy_leakage;

  // --- Part C: Steric Dirac Index Matching Sweep ---
  const std::array<double, 7> ddg_vals = {2.0, 4.0, 6.0, 8.0, 10.0, 12.0, 15.0};
  bool steric_monotone = true;
  for (std::size_t i = 0U; i < ddg_vals.size(); ++i) {
    const double x = ddg_vals[i];
    const double sup = std::exp(-x);
    StericMatchingPoint sp;
    sp.ddG_over_kT = x;
    sp.match_affinity = 1.0;
    sp.mismatch_suppression = sup;
    sp.binding_specificity = 1.0 / (1.0 + sup);
    sp.mismatch_leakage = sup / (1.0 + sup);
    if (i > 0U && sp.mismatch_suppression >= rep.steric_sweep.back().mismatch_suppression) {
      steric_monotone = false;
    }
    rep.steric_sweep.push_back(sp);
  }

  // --- Part D: Autocatalytic Kinetic Proof-Rate Speedup (RG Macro Discovery) ---
  rep.k0_uncat = 0.25;
  rep.k_cat_lemma = 3.0;
  rep.t_half_uncat = std::numbers::ln2 / rep.k0_uncat;
  rep.t_half_autocat =
      std::log(2.0 + rep.k_cat_lemma / rep.k0_uncat) / (rep.k0_uncat + rep.k_cat_lemma);
  rep.autocatalytic_gain = rep.t_half_uncat / rep.t_half_autocat;

  // Peak rate of dP/dt = (k0 + k_cat P)(1 - P) occurs at P* = (k_cat - k0)/(2 k_cat):
  //   max_rate_cat = (k0 + k_cat)^2 / (4 k_cat), vs max_rate_uncat = k0.
  const double max_rate_cat =
      (rep.k0_uncat + rep.k_cat_lemma) * (rep.k0_uncat + rep.k_cat_lemma) / (4.0 * rep.k_cat_lemma);
  rep.peak_rate_gain = max_rate_cat / rep.k0_uncat;

  // Cross-verify autocatalytic RK4 integration against exact analytical logistic solution.
  double S = 1.0;
  double P = 0.0;
  constexpr double dt_cat = 0.005;
  double max_an_err = 0.0;
  double max_mass_err = 0.0;
  auto cat_rhs = [&](double s_val, double p_val) -> std::pair<double, double> {
    const double rate = (rep.k0_uncat + rep.k_cat_lemma * p_val) * s_val;
    return {-rate, +rate};
  };
  for (std::size_t st = 1U; st <= 1000U; ++st) {
    const auto [ks1, kp1] = cat_rhs(S, P);
    const auto [ks2, kp2] = cat_rhs(S + 0.5 * dt_cat * ks1, P + 0.5 * dt_cat * kp1);
    const auto [ks3, kp3] = cat_rhs(S + 0.5 * dt_cat * ks2, P + 0.5 * dt_cat * kp2);
    const auto [ks4, kp4] = cat_rhs(S + dt_cat * ks3, P + dt_cat * kp3);
    S += (dt_cat / 6.0) * (ks1 + 2.0 * ks2 + 2.0 * ks3 + ks4);
    P += (dt_cat / 6.0) * (kp1 + 2.0 * kp2 + 2.0 * kp3 + kp4);

    const double t = static_cast<double>(st) * dt_cat;
    const double e_fac = std::exp((rep.k0_uncat + rep.k_cat_lemma) * t);
    const double P_exact =
        (rep.k0_uncat * (e_fac - 1.0)) / (rep.k_cat_lemma + rep.k0_uncat * e_fac);
    max_an_err = std::max(max_an_err, std::fabs(P - P_exact));
    max_mass_err = std::max(max_mass_err, std::fabs((S + P) - 1.0));
  }
  rep.autocat_rk4_vs_analytic_err = max_an_err;
  rep.autocat_mass_conservation_err = max_mass_err;

  rep.all_dp3_checks_verified =
      (rep.bosonic_distinguishability <= 1e-15) &&
      (std::fabs(rep.bosonic_false_collision_rate - 1.0) <= 1e-15) &&
      (rep.max_u1_stoich_conservation_err <= 1e-15) && (rep.cuntz_isometry_err <= 1e-14) &&
      (rep.cuntz_resolution_err <= 1e-14) &&
      (std::fabs(rep.polymer_order_distinguishability - 1.0) <= 1e-15) &&
      (rep.polymer_false_collision_rate <= 1e-15) && (rep.polymer_decoy_leakage <= 1e-15) &&
      steric_monotone && (rep.steric_sweep.size() == 7U) &&
      (rep.steric_sweep.back().mismatch_suppression < 1e-6) && (rep.autocatalytic_gain > 3.0) &&
      (rep.autocat_rk4_vs_analytic_err < 1e-9) && (rep.autocat_mass_conservation_err <= 1e-15);
  return rep;
}

// ============================================================================
// DP4: Photonic / Optical Interferometric Holonomy & Non-Local Proof Engine
// ============================================================================

struct InterferometerAnglePoint {
  double theta = 0.0;
  double I_out_matrix = 0.0;       // (1/8) ||I + U(theta)||_F^2 = cos^2(theta/2)
  double I_dark_matrix = 0.0;      // (1/8) ||I - U(theta)||_F^2 = sin^2(theta/2)
  double I_out_analytic = 0.0;     // cos^2(theta/2)
  double I_dark_analytic = 0.0;    // sin^2(theta/2)
  double wilson_loop_trace = 0.0;  // Tr(U(theta)) = 2 cos(theta)
  double wilson_from_dark = 0.0;   // 2 (1 - 2 I_dark)
  double ward_intensity_err = 0.0; // |(I_out + I_dark) - 1.0|
  double wilson_parity_err = 0.0;  // |W(theta) - 2(1 - 2 I_dark)|
};

struct OpticalWdmScalingPoint {
  std::size_t n_nodes = 0U;
  double lattice_side_L = 0.0;
  double manhattan_3d_hops = 0.0;  // exact L - 1/L
  double optical_wdm_hops = 1.0;   // O(1) optical routing
  double wdm_routing_speedup = 1.0;
};

struct KerrNonlinearityPoint {
  double chi3 = 0.0;
  double kerr_phase_shift = 0.0;        // chi3 * |Phi_idx|^2
  double dependent_switching_vis = 0.0; // sin^2(chi3 * |Phi_idx|^2 / 2)
  double cross_coupling_norm = 0.0;     // |Phi_out(1, 1) - Phi_out(0, 1)|
  double superposition_residual = 0.0;  // ||N(a E1 + b E2) - a N(E1) - b N(E2)||_2
};

struct PhotonicHolonomyReport {
  std::vector<InterferometerAnglePoint> holonomy_sweep;  // 8 angles
  double coherent_I_dark = 0.0;     // theta = 0 => exact 0.0
  double frustrated_I_dark = 0.0;   // theta = pi/3 => exact 0.25
  double mobius_I_dark = 0.0;       // theta = pi => exact 1.0
  double max_ward_intensity_err = 0.0;
  double max_wilson_parity_err = 0.0;

  std::vector<OpticalWdmScalingPoint> wdm_scaling;  // N in {8, 27, 64, 125, 216, 512, 1000}
  double max_wdm_speedup = 0.0;

  std::vector<KerrNonlinearityPoint> kerr_sweep;  // chi3 in {0, 0.1, 0.5, 1.0, 2.0}
  double linear_optics_cross_term = 0.0;          // exact 0.0 at chi3 = 0
  bool linear_optics_obstruction_verified = false;
  bool all_dp4_checks_verified = false;
};

inline PhotonicHolonomyReport run_photonic_holonomy_engine() {
  PhotonicHolonomyReport rep;

  // --- Part A: 8-Angle SO(2) Interferometric Holonomy Sweep ---
  const double pi = std::numbers::pi;
  const std::array<double, 8> angles = {
      0.0, pi / 6.0, pi / 4.0, pi / 3.0, pi / 2.0, 2.0 * pi / 3.0, 3.0 * pi / 4.0, pi};
  const calx::linalg::Matrix I2 = calx::linalg::Matrix::identity(2U);

  for (double th : angles) {
    // Compose 4-edge coercion diamond parallel transport U = U_01 U_12 U_23 U_30.
    const std::array<double, 4> edge_th = {0.15 * th, 0.35 * th, 0.20 * th, 0.30 * th};
    calx::linalg::Matrix U = I2;
    for (double et : edge_th) U = U * bv_dirac::so2_rotation(et);

    const double f_plus = frobenius_norm(I2 + U);
    const double f_minus = frobenius_norm(I2 - U);
    InterferometerAnglePoint pt;
    pt.theta = th;
    pt.I_out_matrix = (f_plus * f_plus) / 8.0;
    pt.I_dark_matrix = (f_minus * f_minus) / 8.0;
    const double c_half = std::cos(0.5 * th);
    const double s_half = std::sin(0.5 * th);
    pt.I_out_analytic = c_half * c_half;
    pt.I_dark_analytic = s_half * s_half;
    pt.wilson_loop_trace = bv_dirac::matrix_trace(U);
    pt.wilson_from_dark = 2.0 * (1.0 - 2.0 * pt.I_dark_matrix);
    pt.ward_intensity_err = std::fabs((pt.I_out_matrix + pt.I_dark_matrix) - 1.0);
    pt.wilson_parity_err = std::fabs(pt.wilson_loop_trace - pt.wilson_from_dark);

    rep.max_ward_intensity_err = std::max(rep.max_ward_intensity_err, pt.ward_intensity_err);
    rep.max_wilson_parity_err = std::max(rep.max_wilson_parity_err, pt.wilson_parity_err);
    rep.holonomy_sweep.push_back(pt);
  }
  rep.coherent_I_dark = rep.holonomy_sweep[0U].I_dark_matrix;
  rep.frustrated_I_dark = rep.holonomy_sweep[3U].I_dark_matrix;
  rep.mobius_I_dark = rep.holonomy_sweep[7U].I_dark_matrix;

  // --- Part B: Optical WDM Non-Local Routing vs 3D Cubic-Lattice Manhattan Hops ---
  const std::array<std::size_t, 7> n_list = {8U, 27U, 64U, 125U, 216U, 512U, 1000U};
  for (std::size_t n_nodes : n_list) {
    OpticalWdmScalingPoint sp;
    sp.n_nodes = n_nodes;
    sp.lattice_side_L = std::cbrt(static_cast<double>(n_nodes));
    sp.manhattan_3d_hops = detail::cubic_manhattan_hops(n_nodes);
    sp.optical_wdm_hops = 1.0;
    sp.wdm_routing_speedup = sp.manhattan_3d_hops / sp.optical_wdm_hops;
    rep.max_wdm_speedup = std::max(rep.max_wdm_speedup, sp.wdm_routing_speedup);
    rep.wdm_scaling.push_back(sp);
  }

  // --- Part C: Linear-Optics Dependent-Coupling Obstruction & Kerr chi^(3) Sweep ---
  // Dual-mode optical map N(E_idx, E_term) = (E_idx, E_term * exp(i * chi3 * |E_idx|^2)).
  using C = detail::Complex;
  auto kerr_map = [](double chi3, C e_idx, C e_term) -> std::pair<C, C> {
    const double phi = chi3 * std::norm(e_idx);
    return {e_idx, e_term * std::exp(C(0.0, phi))};
  };

  const std::array<double, 5> chi3_vals = {0.0, 0.1, 0.5, 1.0, 2.0};
  const double alpha = 0.6;
  const double beta_w = 0.8;
  const std::pair<C, C> E1 = {C(1.0, 0.0), C(0.0, 0.0)};  // pure index field
  const std::pair<C, C> E2 = {C(0.0, 0.0), C(1.0, 0.0)};  // pure payload field

  bool kerr_monotone = true;
  for (std::size_t i = 0U; i < chi3_vals.size(); ++i) {
    const double c3 = chi3_vals[i];
    const auto out_on = kerr_map(c3, C(1.0, 0.0), C(1.0, 0.0));
    const auto out_off = kerr_map(c3, C(0.0, 0.0), C(1.0, 0.0));

    // Superposition check: N(alpha E1 + beta E2) vs alpha N(E1) + beta N(E2).
    const auto n_sum = kerr_map(c3, alpha * E1.first + beta_w * E2.first,
                                alpha * E1.second + beta_w * E2.second);
    const auto n_e1 = kerr_map(c3, E1.first, E1.second);
    const auto n_e2 = kerr_map(c3, E2.first, E2.second);
    const C d0 = n_sum.first - (alpha * n_e1.first + beta_w * n_e2.first);
    const C d1 = n_sum.second - (alpha * n_e1.second + beta_w * n_e2.second);

    KerrNonlinearityPoint kp;
    kp.chi3 = c3;
    kp.kerr_phase_shift = c3;
    const double s_half = std::sin(0.5 * c3);
    kp.dependent_switching_vis = s_half * s_half;
    kp.cross_coupling_norm = std::abs(out_on.second - out_off.second);
    kp.superposition_residual = std::sqrt(std::norm(d0) + std::norm(d1));

    if (i > 0U && kp.cross_coupling_norm <= rep.kerr_sweep.back().cross_coupling_norm) {
      kerr_monotone = false;
    }
    rep.kerr_sweep.push_back(kp);
  }
  rep.linear_optics_cross_term = rep.kerr_sweep[0U].cross_coupling_norm;
  rep.linear_optics_obstruction_verified =
      (rep.linear_optics_cross_term <= 1e-15) &&
      (rep.kerr_sweep[0U].superposition_residual <= 1e-15) &&
      (rep.kerr_sweep[0U].dependent_switching_vis <= 1e-15) && kerr_monotone &&
      (rep.kerr_sweep.back().dependent_switching_vis > 0.70);

  double max_analytic_err = 0.0;
  for (const auto& pt : rep.holonomy_sweep) {
    max_analytic_err = std::max(max_analytic_err, std::fabs(pt.I_out_matrix - pt.I_out_analytic));
    max_analytic_err = std::max(max_analytic_err, std::fabs(pt.I_dark_matrix - pt.I_dark_analytic));
  }

  rep.all_dp4_checks_verified =
      (rep.holonomy_sweep.size() == 8U) && (max_analytic_err <= 1e-14) &&
      (rep.max_ward_intensity_err <= 1e-14) && (rep.max_wilson_parity_err <= 1e-14) &&
      (rep.coherent_I_dark <= 1e-15) && (std::fabs(rep.frustrated_I_dark - 0.25) <= 1e-14) &&
      (std::fabs(rep.mobius_I_dark - 1.0) <= 1e-14) && (rep.wdm_scaling.size() == 7U) &&
      (std::fabs(rep.wdm_scaling.back().manhattan_3d_hops - 9.9) <= 1e-13) &&
      rep.linear_optics_obstruction_verified;
  return rep;
}

// ============================================================================
// DP5: Fluid-Morphological & Neuromorphic Spiking Proof Engines
// ============================================================================

struct FluidStepSnapshot {
  std::size_t step_t = 0U;
  double geodesic_flux_share = 0.0;
  double verbose_flux_share = 0.0;
  double malformed_flux_share = 0.0;
  double kirchhoff_residual = 0.0;
  double viscous_dissipation = 0.0;  // sum_e (L_e / D_e) Q_e^2
  double reynolds_proxy = 0.0;       // laminar Stokes regime indicator
};

struct FluidMorphologicalReport {
  std::size_t num_nodes = 5U;
  std::size_t num_edges = 6U;
  std::vector<FluidStepSnapshot> trajectory;  // t = 0..20 (21 snapshots)
  double initial_geodesic_share = 0.0;
  double final_geodesic_share = 0.0;
  double initial_malformed_share = 0.0;
  double final_malformed_share = 0.0;
  double max_kirchhoff_err = 0.0;
  double initial_viscous_dissipation = 0.0;
  double final_viscous_dissipation = 0.0;
  double max_reynolds_proxy = 0.0;
  bool laminar_regime_verified = false;
  bool fluid_morphological_verified = false;
};

struct NeuromorphicSpikingReport {
  std::size_t num_neurons = 12U;
  std::size_t total_dense_synapses = 144U;
  std::size_t active_synapses_valid_proof = 0U;
  double event_sparsity_ratio = 0.0;  // active / total_dense
  double spike_speedup_sparsity_factor = 0.0;

  // Spike-timing order preservation: App(f, a, b) vs App(f, b, a)
  double peak_voltage_matched_ab = 0.0;
  double peak_voltage_swapped_ba = 0.0;
  double firing_threshold = 2.5;
  double spike_order_distinguishability = 0.0;  // exact 1.0
  std::size_t spike_false_collisions = 0U;      // exact 0

  // Proof 2-complex DAG & decoy verdicts
  bool valid_add23_verified = false;
  bool off_by_one_decoy_rejected = false;
  bool girard_cycle_alarm_triggered = false;
  bool girard_cycle_rejected = false;
  std::size_t girard_detected_cycle_len = 0U;
  bool spiking_network_verified = false;
};

struct FluidAndSpikingReport {
  FluidMorphologicalReport fluid;
  NeuromorphicSpikingReport spiking;
  bool all_dp5_checks_verified = false;
};

inline FluidAndSpikingReport run_fluid_and_spiking_engines() {
  FluidAndSpikingReport rep;

  // =========================================================================
  // Part A: Fluid-Morphological Bootstrapped Grammar (5 nodes, 6 edges, t=0..20)
  // =========================================================================
  {
    auto& fl = rep.fluid;
    fl.num_nodes = 5U;
    fl.num_edges = 6U;

    // 3 two-hop corridors from Source (0) to Sink (4):
    //   Corridor 1 (valid proof geodesic):   0->1 (L=0.5), 1->4 (L=0.5), decay lambda = 1.0
    //   Corridor 2 (valid verbose branch):   0->2 (L=1.0), 2->4 (L=1.0), decay lambda = 1.0
    //   Corridor 3 (malformed dead branch):  0->3 (L=1.5), 3->4 (L=1.5), decay lambda = 1.5
    const std::array<std::size_t, 6> src = {0U, 1U, 0U, 2U, 0U, 3U};
    const std::array<std::size_t, 6> dst = {1U, 4U, 2U, 4U, 3U, 4U};
    const std::array<double, 6> len = {0.5, 0.5, 1.0, 1.0, 1.5, 1.5};
    const std::array<double, 6> decay = {1.0, 1.0, 1.0, 1.0, 1.5, 1.5};
    // Initial conductances D_e(0) = 0.25 * L_e so all 3 corridors have equal initial D/L = 0.25
    // (flux splits exact 1/3, 1/3, 1/3) and viscous dissipation drops from 8/3 -> 1.0 as the
    // geodesic channel widens while redundant/malformed channels are pruned.
    std::array<double, 6> D{};
    for (std::size_t e = 0U; e < 6U; ++e) D[e] = 0.25 * len[e];
    const std::array<double, 5> nodal_inflow = {1.0, 0.0, 0.0, 0.0, -1.0};

    auto solve_poiseuille = [&](const std::array<double, 6>& cond,
                                std::array<double, 6>& fluxes,
                                double& kirch_err,
                                double& visc_diss) {
      // Reduced 4x4 nodal conductance matrix for nodes 0..3 with grounded sink p_4 = 0.
      calx::linalg::Matrix Lmat(4U);
      calx::linalg::Matrix rhs_mat(4U);
      for (std::size_t i = 0U; i < 4U; ++i) rhs_mat(i, 0U) = nodal_inflow[i];
      for (std::size_t e = 0U; e < 6U; ++e) {
        const double g = cond[e] / len[e];
        const std::size_t u = src[e];
        const std::size_t v = dst[e];
        if (u < 4U) Lmat(u, u) += g;
        if (v < 4U) Lmat(v, v) += g;
        if (u < 4U && v < 4U) {
          Lmat(u, v) -= g;
          Lmat(v, u) -= g;
        }
      }
      const calx::linalg::Matrix p_mat = calx::linalg::solve(Lmat, rhs_mat);
      std::array<double, 5> p{p_mat(0U, 0U), p_mat(1U, 0U), p_mat(2U, 0U), p_mat(3U, 0U), 0.0};

      visc_diss = 0.0;
      for (std::size_t e = 0U; e < 6U; ++e) {
        const double dp = p[src[e]] - p[dst[e]];
        fluxes[e] = (cond[e] / len[e]) * dp;
        visc_diss += (len[e] / cond[e]) * fluxes[e] * fluxes[e];
      }

      // Verify exact Kirchhoff / Ward flow conservation at ALL 5 nodes.
      std::array<double, 5> net{0.0, 0.0, 0.0, 0.0, 0.0};
      for (std::size_t e = 0U; e < 6U; ++e) {
        net[src[e]] += fluxes[e];
        net[dst[e]] -= fluxes[e];
      }
      kirch_err = 0.0;
      for (std::size_t i = 0U; i < 5U; ++i) {
        kirch_err = std::max(kirch_err, std::fabs(net[i] - nodal_inflow[i]));
      }
    };

    auto physarum_rhs = [&](const std::array<double, 6>& cond) -> std::array<double, 6> {
      std::array<double, 6> q{};
      double ke = 0.0;
      double vd = 0.0;
      solve_poiseuille(cond, q, ke, vd);
      std::array<double, 6> dD{};
      for (std::size_t e = 0U; e < 6U; ++e) {
        dD[e] = std::fabs(q[e]) - decay[e] * cond[e];
      }
      return dD;
    };

    auto record_fluid_step = [&](std::size_t step_idx, const std::array<double, 6>& cond) {
      std::array<double, 6> q{};
      double ke = 0.0;
      double vd = 0.0;
      solve_poiseuille(cond, q, ke, vd);
      FluidStepSnapshot sn;
      sn.step_t = step_idx;
      sn.geodesic_flux_share = q[0];   // total inflow = 1.0
      sn.verbose_flux_share = q[2];
      sn.malformed_flux_share = q[4];
      sn.kirchhoff_residual = ke;
      sn.viscous_dissipation = vd;
      // Laminar microfluidic Reynolds proxy Re = rho * Q_max * sqrt(D_max) / eta (rho/eta = 0.05).
      double q_max = 0.0;
      double d_max = 0.0;
      for (std::size_t e = 0U; e < 6U; ++e) {
        q_max = std::max(q_max, std::fabs(q[e]));
        d_max = std::max(d_max, cond[e]);
      }
      sn.reynolds_proxy = 0.05 * q_max * std::sqrt(d_max);
      fl.max_kirchhoff_err = std::max(fl.max_kirchhoff_err, ke);
      fl.max_reynolds_proxy = std::max(fl.max_reynolds_proxy, sn.reynolds_proxy);
      fl.trajectory.push_back(sn);
    };

    record_fluid_step(0U, D);
    constexpr double h_sub = 0.1;  // 10 RK4 substeps per unit step t -> t+1
    for (std::size_t t = 1U; t <= 20U; ++t) {
      for (std::size_t sub = 0U; sub < 10U; ++sub) {
        const auto k1 = physarum_rhs(D);
        std::array<double, 6> d2{}, d3{}, d4{};
        for (std::size_t e = 0U; e < 6U; ++e) d2[e] = std::max(1e-12, D[e] + 0.5 * h_sub * k1[e]);
        const auto k2 = physarum_rhs(d2);
        for (std::size_t e = 0U; e < 6U; ++e) d3[e] = std::max(1e-12, D[e] + 0.5 * h_sub * k2[e]);
        const auto k3 = physarum_rhs(d3);
        for (std::size_t e = 0U; e < 6U; ++e) d4[e] = std::max(1e-12, D[e] + h_sub * k3[e]);
        const auto k4 = physarum_rhs(d4);
        for (std::size_t e = 0U; e < 6U; ++e) {
          D[e] = std::max(1e-12, D[e] + (h_sub / 6.0) * (k1[e] + 2.0 * k2[e] + 2.0 * k3[e] + k4[e]));
        }
      }
      record_fluid_step(t, D);
    }

    fl.initial_geodesic_share = fl.trajectory.front().geodesic_flux_share;
    fl.final_geodesic_share = fl.trajectory.back().geodesic_flux_share;
    fl.initial_malformed_share = fl.trajectory.front().malformed_flux_share;
    fl.final_malformed_share = fl.trajectory.back().malformed_flux_share;
    fl.initial_viscous_dissipation = fl.trajectory.front().viscous_dissipation;
    fl.final_viscous_dissipation = fl.trajectory.back().viscous_dissipation;
    fl.laminar_regime_verified = (fl.max_reynolds_proxy < 1.0);
    fl.fluid_morphological_verified =
        (fl.trajectory.size() == 21U) &&
        (std::fabs(fl.initial_geodesic_share - (1.0 / 3.0)) <= 1e-14) &&
        (fl.final_geodesic_share > 0.90) && (fl.final_malformed_share < 0.02) &&
        (fl.max_kirchhoff_err <= 1e-15) &&
        (fl.final_viscous_dissipation < fl.initial_viscous_dissipation) &&
        fl.laminar_regime_verified;
  }

  // =========================================================================
  // Part B: Neuromorphic Event-Driven Spiking Causal Proof Network
  // =========================================================================
  {
    auto& sp = rep.spiking;
    sp.num_neurons = 12U;
    sp.total_dense_synapses = sp.num_neurons * sp.num_neurons;  // 144

    // 1. Causal spike-timing coincidence detector for App(f, a, b) vs App(f, b, a):
    //    Axonal delays tuned to ordered template (f, a, b): d_f = 2, d_a = 1, d_b = 0.
    //    Leaky integration per tick: V(t) = 0.5 * V(t-1) + I_arriving(t), threshold = 2.5.
    auto eval_coincidence_peak = [](const std::array<std::size_t, 3>& spike_times) -> double {
      const std::array<std::size_t, 3> delays = {2U, 1U, 0U};  // (f, a, b)
      std::array<double, 8> arrival{0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
      for (std::size_t ch = 0U; ch < 3U; ++ch) {
        const std::size_t t_arr = spike_times[ch] + delays[ch];
        if (t_arr < arrival.size()) arrival[t_arr] += 1.0;
      }
      double V = 0.0;
      double peak = 0.0;
      for (std::size_t tick = 0U; tick < arrival.size(); ++tick) {
        V = 0.5 * V + arrival[tick];
        peak = std::max(peak, V);
      }
      return peak;
    };

    // App(f, a, b): f@1, a@2, b@3 => arrivals all at tick 3 => peak V = 3.0 >= 2.5 (FIRES!)
    sp.peak_voltage_matched_ab = eval_coincidence_peak({1U, 2U, 3U});
    // App(f, b, a): f@1, a@3, b@2 => arrivals at ticks 2, 3, 4 => peak V = 1.75 < 2.5 (SILENT!)
    sp.peak_voltage_swapped_ba = eval_coincidence_peak({1U, 3U, 2U});
    sp.firing_threshold = 2.5;
    const bool ab_fires = (sp.peak_voltage_matched_ab >= sp.firing_threshold);
    const bool ba_fires = (sp.peak_voltage_swapped_ba >= sp.firing_threshold);
    sp.spike_order_distinguishability = (ab_fires && !ba_fires) ? 1.0 : 0.0;
    sp.spike_false_collisions = ba_fires ? 1U : 0U;

    // 2. Event-driven causal spiking network over FV proof 2-complex DAG (add_2_3_eq_5)
    //    plus off-by-one inhibitory decoy & Girard refractory cycle decoy.
    struct Synapse {
      std::size_t dst = 0U;
      double weight = 1.0;
      std::size_t delay = 1U;
    };
    struct SpikeEvent {
      std::size_t time = 0U;
      std::size_t neuron = 0U;
      double weight = 0.0;
    };

    // Neurons:
    //   0: Nat, 1: zero, 2: lit_2, 3: lit_3, 4: Nat.add, 5: nf_add_2_3 (val 5),
    //   6: lit_5, 7: Eq_refl_5_verified (requires 2 coincident inputs: nf_add_2_3 + lit_5)
    //   8: lit_6 (off-by-one target), 9: off_by_one_mismatch_veto (inhibits 7!)
    //  10: Girard_TypeA, 11: Girard_TypeB (cycle 10 -> 11 -> 10)
    std::vector<std::vector<Synapse>> adj(12U);
    std::vector<double> thresh(12U, 0.9);
    // Valid DAG synapses (9 sparse edges total):
    adj[0U].push_back({1U, 1.0, 1U});
    adj[1U].push_back({2U, 1.0, 1U});
    adj[1U].push_back({3U, 1.0, 1U});
    adj[2U].push_back({4U, 0.6, 1U});
    adj[3U].push_back({4U, 0.6, 1U});
    thresh[4U] = 1.0;  // Nat.add requires both operands 2 and 3
    adj[4U].push_back({5U, 1.0, 1U});
    adj[1U].push_back({6U, 1.0, 3U});  // lit_5 arrives in sync with nf_add_2_3
    adj[5U].push_back({7U, 1.0, 1U});
    adj[6U].push_back({7U, 1.0, 1U});
    thresh[7U] = 1.8;  // Eq.refl requires matched LHS & RHS without veto!

    // Off-by-one mismatch detector & inhibitory veto:
    adj[8U].push_back({9U, 1.0, 3U});
    adj[9U].push_back({7U, -1.5, 1U});  // strong inhibitory veto on readout neuron 7

    // Girard self-loop cycle (10 -> 11 -> 10):
    adj[10U].push_back({11U, 1.0, 1U});
    adj[11U].push_back({10U, 1.0, 1U});

    struct SpikeRunOut {
      bool target_fired = false;
      bool cycle_alarm = false;
      std::size_t cycle_len = 0U;
      std::size_t active_synapses = 0U;
    };

    auto run_spiking_sim = [&](const std::vector<std::size_t>& seed_neurons,
                               std::size_t t_max) -> SpikeRunOut {
      SpikeRunOut out;
      std::vector<double> mem(12U, 0.0);
      std::vector<int> fired_at(12U, -1);
      std::vector<SpikeEvent> queue;
      for (std::size_t n_id : seed_neurons) {
        queue.push_back({0U, n_id, 1.2});
      }
      for (std::size_t t = 0U; t <= t_max; ++t) {
        // Accumulate all spikes arriving at tick t.
        std::array<bool, 12> touched{};
        for (const auto& ev : queue) {
          if (ev.time != t) continue;
          // Refractory/chronology cycle check: excitatory spike returning to an already-fired
          // neuron within the causal proof horizon flags a closed timelike proof cycle!
          if (ev.weight > 0.0 && fired_at[ev.neuron] >= 0) {
            out.cycle_alarm = true;
            out.cycle_len = t - static_cast<std::size_t>(fired_at[ev.neuron]);
            return out;
          }
          mem[ev.neuron] += ev.weight;
          touched[ev.neuron] = true;
        }
        // Fire neurons that cross threshold.
        for (std::size_t nid = 0U; nid < 12U; ++nid) {
          if (!touched[nid] || fired_at[nid] >= 0) continue;
          if (mem[nid] >= thresh[nid]) {
            fired_at[nid] = static_cast<int>(t);
            if (nid == 7U) out.target_fired = true;
            for (const auto& syn : adj[nid]) {
              ++out.active_synapses;
              queue.push_back({t + syn.delay, syn.dst, syn.weight});
            }
          }
        }
      }
      return out;
    };

    const SpikeRunOut valid_run = run_spiking_sim({0U}, 12U);
    const SpikeRunOut decoy_run = run_spiking_sim({0U, 8U}, 12U);
    const SpikeRunOut girard_run = run_spiking_sim({10U}, 12U);

    sp.active_synapses_valid_proof = valid_run.active_synapses;
    sp.event_sparsity_ratio = static_cast<double>(sp.active_synapses_valid_proof) /
                              static_cast<double>(sp.total_dense_synapses);
    sp.spike_speedup_sparsity_factor =
        (sp.active_synapses_valid_proof > 0U)
            ? (static_cast<double>(sp.total_dense_synapses) /
               static_cast<double>(sp.active_synapses_valid_proof))
            : 0.0;

    sp.valid_add23_verified = valid_run.target_fired && !valid_run.cycle_alarm;
    sp.off_by_one_decoy_rejected = (!decoy_run.target_fired) && !decoy_run.cycle_alarm;
    sp.girard_cycle_alarm_triggered = girard_run.cycle_alarm;
    sp.girard_cycle_rejected = girard_run.cycle_alarm && (!girard_run.target_fired);
    sp.girard_detected_cycle_len = girard_run.cycle_len;

    sp.spiking_network_verified =
        (std::fabs(sp.spike_order_distinguishability - 1.0) <= 1e-15) &&
        (sp.spike_false_collisions == 0U) && sp.valid_add23_verified &&
        sp.off_by_one_decoy_rejected && sp.girard_cycle_alarm_triggered &&
        sp.girard_cycle_rejected && (sp.girard_detected_cycle_len == 2U) &&
        (sp.active_synapses_valid_proof == 9U) && (sp.event_sparsity_ratio < 0.1);
  }

  rep.all_dp5_checks_verified =
      rep.fluid.fluid_morphological_verified && rep.spiking.spiking_network_verified;
  return rep;
}

// ============================================================================
// DP6: Closed Adiabatic Quantum & Open-Quantum GKSL/Lindblad DFS Proof Engines
// ============================================================================

struct AdiabaticSpectrumPoint {
  double s = 0.0;
  double E0 = 0.0;
  double E1 = 0.0;
  double gap = 0.0;
  double transition_coupling = 0.0;  // |<E1(s) | (H_check - H_init) | E0(s)>|
};

struct AdiabaticSweepPoint {
  double sweep_time_T = 1.0;
  double valid_fidelity = 0.0;        // |<0 | psi(T)>|^2
  double diabatic_error = 0.0;        // 1 - valid_fidelity
  double landau_zener_bound = 0.0;    // exp(-pi * Delta_min^2 * T / (2 * v))
  double unitarity_norm_err = 0.0;    // | ||psi(T)||_2 - 1 |
  double cn_vs_midpoint_diff = 0.0;   // ||psi_CN(T) - psi_midpoint(T)||_2
};

struct AdiabaticQuantumReport {
  std::size_t hilbert_dim = 6U;
  std::vector<AdiabaticSpectrumPoint> spectrum_sweep;  // 21 points s in [0, 1]
  double min_gap_delta_min = 0.0;
  double s_at_min_gap = 0.0;
  double lz_coupling_v = 0.0;
  std::vector<AdiabaticSweepPoint> time_sweep;  // T in {1, 2, 5, 10, 20, 40}
  double max_unitarity_err = 0.0;
  bool fidelity_approaches_unity = false;
  bool adiabatic_verified = false;
};

struct LindbladTrajectoryPoint {
  double time_t = 0.0;
  double valid_pop_rk4 = 0.0;
  double valid_pop_analytic = 0.0;
  double pop_err = 0.0;
  double trace_err = 0.0;
  double hermiticity_err = 0.0;
  double min_eigenvalue = 0.0;
};

struct LindbladThermalPoint {
  double gamma_th_over_gamma = 0.0;
  double steady_valid_pop_rk4 = 0.0;
  double steady_valid_pop_exact = 0.0;  // 1 / (1 + gamma_th / gamma)
  double steady_state_err = 0.0;
  double trace_err = 0.0;
  double min_eigenvalue = 0.0;
};

struct LindbladDfsReport {
  std::size_t hilbert_dim = 4U;
  std::size_t dfs_valid_dim = 2U;
  double gamma_cool = 1.0;
  double dfs_annihilation_err = 0.0;  // max_k ||L_k P_valid||_F (exact 0)
  double initial_valid_pop = 0.20;
  double final_valid_pop_zero_T = 0.0;
  double max_zero_T_analytic_err = 0.0;
  double max_trace_err = 0.0;
  double max_hermiticity_err = 0.0;
  double min_density_eigenvalue = 0.0;
  std::vector<LindbladTrajectoryPoint> zero_T_trajectory;  // t = 0..10
  std::vector<LindbladThermalPoint> thermal_sweep;         // gamma_th/gamma in {0, 0.001, 0.01, 0.05, 0.1, 0.25}
  double max_thermal_steady_err = 0.0;
  bool lindblad_dfs_verified = false;
};

struct QuantumAndLindbladReport {
  AdiabaticQuantumReport adiabatic;
  LindbladDfsReport lindblad;
  bool all_dp6_checks_verified = false;
};

inline QuantumAndLindbladReport run_quantum_and_lindblad_dfs_engines() {
  QuantumAndLindbladReport rep;
  using C = detail::Complex;

  // =========================================================================
  // Part A: 6-State Closed Adiabatic Quantum Ground-State Verifier
  // =========================================================================
  {
    auto& ad = rep.adiabatic;
    constexpr std::size_t D = 6U;
    ad.hilbert_dim = D;

    // Driver H_init = I - |u><u| with uniform superposition |u> = (1,...,1)/sqrt(6).
    calx::linalg::Matrix H_init = calx::linalg::Matrix::identity(D);
    for (std::size_t i = 0U; i < D; ++i) {
      for (std::size_t j = 0U; j < D; ++j) {
        H_init(i, j) -= 1.0 / static_cast<double>(D);
      }
    }

    // Reduced 6-state BPS verification Hamiltonian H_check:
    //   |0> is unique valid proof ground state (E=0);
    //   invalid states |1..5> have coupled 3-4-5 rotated blocks with exact eigenvalues {1.0, 1.5, 2.0, 2.5, 3.0}.
    calx::linalg::Matrix H_check(D);
    constexpr double c345 = 0.6;
    constexpr double s345 = 0.8;
    // Block (1, 2): R diag(1.0, 1.5) R^T
    H_check(1U, 1U) = 1.0 * c345 * c345 + 1.5 * s345 * s345;
    H_check(1U, 2U) = (1.0 - 1.5) * c345 * s345;
    H_check(2U, 1U) = H_check(1U, 2U);
    H_check(2U, 2U) = 1.0 * s345 * s345 + 1.5 * c345 * c345;
    // Block (3, 4): R diag(2.0, 2.5) R^T
    H_check(3U, 3U) = 2.0 * c345 * c345 + 2.5 * s345 * s345;
    H_check(3U, 4U) = (2.0 - 2.5) * c345 * s345;
    H_check(4U, 3U) = H_check(3U, 4U);
    H_check(4U, 4U) = 2.0 * s345 * s345 + 2.5 * c345 * c345;
    H_check(5U, 5U) = 3.0;

    const calx::linalg::Matrix dH = H_check - H_init;

    auto H_of_s = [&](double s) -> calx::linalg::Matrix {
      return ((1.0 - s) * H_init) + (s * H_check);
    };

    // 21-point spectral sweep s in {0.00, 0.05, ..., 1.00}.
    double min_gap = std::numeric_limits<double>::infinity();
    double s_min = 0.0;
    double max_v = 0.0;
    for (std::size_t idx = 0U; idx <= 20U; ++idx) {
      const double s = static_cast<double>(idx) / 20.0;
      const JacobiEigenResult eig = jacobi_symmetric_eigen(H_of_s(s));
      std::vector<double> v0(D), v1(D);
      for (std::size_t i = 0U; i < D; ++i) {
        v0[i] = eig.vectors(i, 0U);
        v1[i] = eig.vectors(i, 1U);
      }
      const double coup = std::fabs(detail::rvec_dot(v1, detail::rmat_vec(dH, v0)));
      const double gap = eig.values[1U] - eig.values[0U];
      AdiabaticSpectrumPoint sp;
      sp.s = s;
      sp.E0 = eig.values[0U];
      sp.E1 = eig.values[1U];
      sp.gap = gap;
      sp.transition_coupling = coup;
      if (gap < min_gap) {
        min_gap = gap;
        s_min = s;
      }
      max_v = std::max(max_v, coup);
      ad.spectrum_sweep.push_back(sp);
    }
    ad.min_gap_delta_min = min_gap;
    ad.s_at_min_gap = s_min;
    ad.lz_coupling_v = max_v;

    // Deterministic unitary propagation across T in {1, 2, 5, 10, 20, 40}.
    // Primary: exact midpoint spectral unitary propagator U_k = V_k exp(-i dt E_k) V_k^T.
    // Cross-check: unitary Crank-Nicolson (I + i dt/2 H_k)^{-1} (I - i dt/2 H_k).
    const std::array<double, 6> times = {1.0, 2.0, 5.0, 10.0, 20.0, 40.0};

    for (double T : times) {
      const std::size_t n_steps = static_cast<std::size_t>(std::max(200.0, 40.0 * T));
      const double dt = T / static_cast<double>(n_steps);
      std::vector<C> psi_mid(D, C(1.0 / std::sqrt(static_cast<double>(D)), 0.0));
      std::vector<C> psi_cn = psi_mid;

      for (std::size_t st = 0U; st < n_steps; ++st) {
        const double s_mid = (static_cast<double>(st) + 0.5) / static_cast<double>(n_steps);
        const calx::linalg::Matrix Hm = H_of_s(s_mid);

        // 1. Exact midpoint spectral exponential step.
        const JacobiEigenResult eig = jacobi_symmetric_eigen(Hm);
        std::vector<C> coeffs(D, C(0.0, 0.0));
        for (std::size_t k = 0U; k < D; ++k) {
          C acc(0.0, 0.0);
          for (std::size_t i = 0U; i < D; ++i) acc += eig.vectors(i, k) * psi_mid[i];
          coeffs[k] = acc * std::exp(C(0.0, -dt * eig.values[k]));
        }
        std::vector<C> next_mid(D, C(0.0, 0.0));
        for (std::size_t i = 0U; i < D; ++i) {
          C acc(0.0, 0.0);
          for (std::size_t k = 0U; k < D; ++k) acc += eig.vectors(i, k) * coeffs[k];
          next_mid[i] = acc;
        }
        psi_mid = std::move(next_mid);

        // 2. Unitary Crank-Nicolson cross-check step.
        detail::ComplexMatrix A_cn(D);
        std::vector<C> rhs_cn(D, C(0.0, 0.0));
        for (std::size_t i = 0U; i < D; ++i) {
          for (std::size_t j = 0U; j < D; ++j) {
            const double eye = (i == j) ? 1.0 : 0.0;
            const C half_iH(0.0, 0.5 * dt * Hm(i, j));
            A_cn(i, j) = C(eye, 0.0) + half_iH;
            rhs_cn[i] += (C(eye, 0.0) - half_iH) * psi_cn[j];
          }
        }
        psi_cn = detail::cmat_solve(A_cn, rhs_cn);
      }

      double norm_sq = 0.0;
      double cn_diff_sq = 0.0;
      for (std::size_t i = 0U; i < D; ++i) {
        norm_sq += std::norm(psi_mid[i]);
        cn_diff_sq += std::norm(psi_mid[i] - psi_cn[i]);
      }

      AdiabaticSweepPoint pt;
      pt.sweep_time_T = T;
      pt.valid_fidelity = std::norm(psi_mid[0U]);
      pt.diabatic_error = 1.0 - pt.valid_fidelity;
      pt.landau_zener_bound =
          std::exp(-std::numbers::pi * min_gap * min_gap * T / (2.0 * max_v));
      pt.unitarity_norm_err = std::fabs(std::sqrt(norm_sq) - 1.0);
      pt.cn_vs_midpoint_diff = std::sqrt(cn_diff_sq);
      ad.max_unitarity_err = std::max(ad.max_unitarity_err, pt.unitarity_norm_err);
      ad.time_sweep.push_back(pt);
    }

    ad.fidelity_approaches_unity =
        (ad.time_sweep.back().valid_fidelity > 0.99) &&
        (ad.time_sweep.back().valid_fidelity > ad.time_sweep.front().valid_fidelity);
    ad.adiabatic_verified =
        (ad.spectrum_sweep.size() == 21U) && (ad.time_sweep.size() == 6U) &&
        (ad.min_gap_delta_min > 0.35) && (ad.max_unitarity_err <= 1e-13) &&
        ad.fidelity_approaches_unity && (ad.time_sweep.back().cn_vs_midpoint_diff < 5e-3);
  }

  // =========================================================================
  // Part B: 4x4 Open-Quantum GKSL / Lindblad Dissipative Proof Checker
  // =========================================================================
  {
    auto& lb = rep.lindblad;
    constexpr std::size_t D = 4U;
    lb.hilbert_dim = D;
    lb.dfs_valid_dim = 2U;
    lb.gamma_cool = 1.0;

    // Valid BPS Decoherence-Free Subspace projector P_valid = |0><0| + |1><1|.
    detail::ComplexMatrix P_valid(D);
    P_valid(0U, 0U) = C(1.0, 0.0);
    P_valid(1U, 1U) = C(1.0, 0.0);

    // Block-diagonal coherent Hamiltonian H_eff preserving P_valid ([H_eff, P_valid] = 0).
    detail::ComplexMatrix H_eff(D);
    H_eff(0U, 1U) = C(0.25, 0.0);
    H_eff(1U, 0U) = C(0.25, 0.0);
    H_eff(2U, 2U) = C(1.0, 0.0);
    H_eff(2U, 3U) = C(0.3, 0.0);
    H_eff(3U, 2U) = C(0.3, 0.0);
    H_eff(3U, 3U) = C(1.5, 0.0);

    // Exact DFS cooling jump operators: L_0 = |0><2|, L_1 = |1><3| (L_k P_valid = 0!).
    std::array<detail::ComplexMatrix, 2> L{detail::ComplexMatrix(D), detail::ComplexMatrix(D)};
    L[0U](0U, 2U) = C(1.0, 0.0);
    L[1U](1U, 3U) = C(1.0, 0.0);

    std::array<detail::ComplexMatrix, 2> L_dag{detail::cmat_dagger(L[0U]),
                                               detail::cmat_dagger(L[1U])};
    std::array<detail::ComplexMatrix, 2> LdL{detail::cmat_mul(L_dag[0U], L[0U]),
                                             detail::cmat_mul(L_dag[1U], L[1U])};
    std::array<detail::ComplexMatrix, 2> LLd{detail::cmat_mul(L[0U], L_dag[0U]),
                                             detail::cmat_mul(L[1U], L_dag[1U])};

    lb.dfs_annihilation_err = std::max(
        detail::cmat_frobenius_norm(detail::cmat_mul(L[0U], P_valid)),
        detail::cmat_frobenius_norm(detail::cmat_mul(L[1U], P_valid)));

    // Strictly positive definite, trace-1, complex-coherent 80%-corrupted initial density matrix:
    //   Tr(P_valid rho(0)) = 0.12 + 0.08 = 0.20 exactly!
    detail::ComplexMatrix rho0(D);
    rho0(0U, 0U) = C(0.12, 0.0);
    rho0(1U, 1U) = C(0.08, 0.0);
    rho0(2U, 2U) = C(0.45, 0.0);
    rho0(3U, 3U) = C(0.35, 0.0);
    rho0(0U, 1U) = C(0.02, 0.01);
    rho0(1U, 0U) = std::conj(rho0(0U, 1U));
    rho0(0U, 2U) = C(0.03, 0.0);
    rho0(2U, 0U) = std::conj(rho0(0U, 2U));
    rho0(1U, 3U) = C(0.0, 0.03);
    rho0(3U, 1U) = std::conj(rho0(1U, 3U));
    rho0(2U, 3U) = C(0.08, -0.04);
    rho0(3U, 2U) = std::conj(rho0(2U, 3U));
    lb.initial_valid_pop = detail::cmat_trace(detail::cmat_mul(P_valid, rho0)).real();

    auto lindblad_rhs = [&](const detail::ComplexMatrix& rho, double gamma,
                            double gamma_th) -> detail::ComplexMatrix {
      // -i [H_eff, rho]
      const detail::ComplexMatrix comm =
          detail::cmat_sub(detail::cmat_mul(H_eff, rho), detail::cmat_mul(rho, H_eff));
      detail::ComplexMatrix drho = detail::cmat_scale(comm, C(0.0, -1.0));

      // Cooling dissipator: gamma * sum_k (L_k rho L_k^dag - 0.5 {L_k^dag L_k, rho})
      for (std::size_t k = 0U; k < 2U; ++k) {
        const detail::ComplexMatrix jump = detail::cmat_mul(detail::cmat_mul(L[k], rho), L_dag[k]);
        const detail::ComplexMatrix anti = detail::cmat_scale(
            detail::cmat_add(detail::cmat_mul(LdL[k], rho), detail::cmat_mul(rho, LdL[k])),
            C(0.5, 0.0));
        drho = detail::cmat_add(drho, detail::cmat_scale(detail::cmat_sub(jump, anti), C(gamma, 0.0)));
      }

      // Thermal back-excitation dissipator: gamma_th * sum_k (L_k^dag rho L_k - 0.5 {L_k L_k^dag, rho})
      if (gamma_th > 0.0) {
        for (std::size_t k = 0U; k < 2U; ++k) {
          const detail::ComplexMatrix jump =
              detail::cmat_mul(detail::cmat_mul(L_dag[k], rho), L[k]);
          const detail::ComplexMatrix anti = detail::cmat_scale(
              detail::cmat_add(detail::cmat_mul(LLd[k], rho), detail::cmat_mul(rho, LLd[k])),
              C(0.5, 0.0));
          drho = detail::cmat_add(
              drho, detail::cmat_scale(detail::cmat_sub(jump, anti), C(gamma_th, 0.0)));
        }
      }
      return drho;
    };

    auto rk4_step = [&](const detail::ComplexMatrix& rho, double dt, double gamma,
                        double gamma_th) -> detail::ComplexMatrix {
      const detail::ComplexMatrix k1 = lindblad_rhs(rho, gamma, gamma_th);
      const detail::ComplexMatrix k2 = lindblad_rhs(
          detail::cmat_add(rho, detail::cmat_scale(k1, C(0.5 * dt, 0.0))), gamma, gamma_th);
      const detail::ComplexMatrix k3 = lindblad_rhs(
          detail::cmat_add(rho, detail::cmat_scale(k2, C(0.5 * dt, 0.0))), gamma, gamma_th);
      const detail::ComplexMatrix k4 = lindblad_rhs(
          detail::cmat_add(rho, detail::cmat_scale(k3, C(dt, 0.0))), gamma, gamma_th);
      detail::ComplexMatrix nxt(D);
      const double w = dt / 6.0;
      for (std::size_t i = 0U; i < rho.a.size(); ++i) {
        nxt.a[i] = rho.a[i] + w * (k1.a[i] + 2.0 * k2.a[i] + 2.0 * k3.a[i] + k4.a[i]);
      }
      return nxt;
    };

    // 1. Zero-temperature bath trajectory (gamma = 1.0, gamma_th = 0.0, t in [0, 10], dt = 0.01).
    detail::ComplexMatrix rho = rho0;
    double min_ev_all = std::numeric_limits<double>::infinity();
    auto record_lb = [&](double t, const detail::ComplexMatrix& r) {
      const double p_rk4 = detail::cmat_trace(detail::cmat_mul(P_valid, r)).real();
      const double p_exact = 1.0 - (1.0 - lb.initial_valid_pop) * std::exp(-lb.gamma_cool * t);
      const double tr_err = std::abs(detail::cmat_trace(r) - C(1.0, 0.0));
      const double herm_err = detail::cmat_frobenius_norm(detail::cmat_sub(r, detail::cmat_dagger(r)));
      const std::vector<double> evs = detail::hermitian_eigenvalues(r);
      const double ev_min = evs.empty() ? 0.0 : evs.front();

      LindbladTrajectoryPoint pt;
      pt.time_t = t;
      pt.valid_pop_rk4 = p_rk4;
      pt.valid_pop_analytic = p_exact;
      pt.pop_err = std::fabs(p_rk4 - p_exact);
      pt.trace_err = tr_err;
      pt.hermiticity_err = herm_err;
      pt.min_eigenvalue = ev_min;

      lb.max_zero_T_analytic_err = std::max(lb.max_zero_T_analytic_err, pt.pop_err);
      lb.max_trace_err = std::max(lb.max_trace_err, tr_err);
      lb.max_hermiticity_err = std::max(lb.max_hermiticity_err, herm_err);
      min_ev_all = std::min(min_ev_all, ev_min);
      lb.zero_T_trajectory.push_back(pt);
    };

    record_lb(0.0, rho);
    constexpr double dt_lb = 0.01;
    for (std::size_t u = 1U; u <= 10U; ++u) {
      for (std::size_t st = 0U; st < 100U; ++st) {
        rho = rk4_step(rho, dt_lb, lb.gamma_cool, 0.0);
      }
      record_lb(static_cast<double>(u), rho);
    }
    lb.final_valid_pop_zero_T = lb.zero_T_trajectory.back().valid_pop_rk4;
    lb.min_density_eigenvalue = min_ev_all;

    // 2. Finite-temperature detailed-balance sweep across
    //    gamma_th / gamma in {0.0, 0.001, 0.01, 0.05, 0.1, 0.25}.
    const std::array<double, 6> ratios = {0.0, 0.001, 0.01, 0.05, 0.1, 0.25};
    for (double r_th : ratios) {
      detail::ComplexMatrix r_ss = rho0;
      // Integrate to t = 40.0 (exp(-40) ~ 4.2e-18) with dt = 0.02 (2000 RK4 steps).
      for (std::size_t st = 0U; st < 2000U; ++st) {
        r_ss = rk4_step(r_ss, 0.02, lb.gamma_cool, r_th * lb.gamma_cool);
      }
      const double p_ss = detail::cmat_trace(detail::cmat_mul(P_valid, r_ss)).real();
      const double p_exact = 1.0 / (1.0 + r_th);
      const double tr_err = std::abs(detail::cmat_trace(r_ss) - C(1.0, 0.0));
      const std::vector<double> evs = detail::hermitian_eigenvalues(r_ss);

      LindbladThermalPoint tp;
      tp.gamma_th_over_gamma = r_th;
      tp.steady_valid_pop_rk4 = p_ss;
      tp.steady_valid_pop_exact = p_exact;
      tp.steady_state_err = std::fabs(p_ss - p_exact);
      tp.trace_err = tr_err;
      tp.min_eigenvalue = evs.empty() ? 0.0 : evs.front();

      lb.max_thermal_steady_err = std::max(lb.max_thermal_steady_err, tp.steady_state_err);
      lb.max_trace_err = std::max(lb.max_trace_err, tr_err);
      lb.min_density_eigenvalue = std::min(lb.min_density_eigenvalue, tp.min_eigenvalue);
      lb.thermal_sweep.push_back(tp);
    }

    lb.lindblad_dfs_verified =
        (lb.dfs_annihilation_err <= 1e-15) && (std::fabs(lb.initial_valid_pop - 0.20) <= 1e-15) &&
        (lb.final_valid_pop_zero_T > 0.99995) && (lb.max_zero_T_analytic_err < 1e-9) &&
        (lb.max_trace_err <= 1e-14) && (lb.max_hermiticity_err <= 1e-15) &&
        (lb.min_density_eigenvalue >= -1e-15) && (lb.thermal_sweep.size() == 6U) &&
        (lb.max_thermal_steady_err <= 1e-12);
  }

  rep.all_dp6_checks_verified =
      rep.adiabatic.adiabatic_verified && rep.lindblad.lindblad_dfs_verified;
  return rep;
}

// ============================================================================
// DP7: Energy-Time-Error Pareto Frontier & Readout Crossover Across All 8 Substrates
// ============================================================================

struct SubstratePhysicalSpec {
  SubstrateClass id = SubstrateClass::I_DiscreteAutomaton;
  std::string name;
  double energy_per_step_J = 0.0;
  double latency_per_step_s = 0.0;
  double io_energy_tax_J = 0.0;
  double io_latency_tax_s = 0.0;
  double base_step_error = 0.0;
  int locality_mode = 0;  // 0 = 3D cubic, 1 = 3D diffusive, 2 = non-local optical/quantum, 3 = adiabatic gap
  double analytical_energy_crossover_N = 0.0;  // linear E_io / (e_cmos - e_sub), or 0 if CMOS
  double locality_energy_crossover_N = 0.0;    // exact root of E_sub(N) == E_cmos(N)
  double analytical_time_crossover_N = 0.0;    // linear T_io / (t_cmos - t_sub) if faster per step, else inf
};

struct SubstrateScalingPoint {
  SubstrateClass id = SubstrateClass::I_DiscreteAutomaton;
  std::string name;
  std::size_t proof_steps_N = 0U;
  double locality_factor = 1.0;
  double energy_per_step_eff_J = 0.0;
  double total_energy_J = 0.0;
  double total_latency_s = 0.0;
  double worst_case_soundness_err = 0.0;
  double energy_over_landauer = 0.0;  // total_energy_J / (N * E_Landauer_300K)
  bool is_pareto_nondominated = false;
  std::size_t dominated_by_count = 0U;
};

struct ParetoSliceAtN {
  std::size_t proof_steps_N = 0U;
  std::vector<SubstrateScalingPoint> points;         // 8 substrates
  std::vector<SubstrateClass> nondominated_frontier;
  std::array<std::array<bool, 8>, 8> dominance_matrix{};  // [a][b] == true iff a dominates b
};

struct SubstrateParetoReport {
  double temperature_room_K = 300.0;
  double temperature_cryo_K = 0.015;
  double cryo_cop_overhead = 1.0e5;
  double landauer_300K_J = 0.0;  // exact CODATA k_B * 300 * ln 2 = 2.870979e-21 J
  double landauer_15mK_J = 0.0;
  std::vector<SubstratePhysicalSpec> specs;  // 8 substrates
  std::vector<ParetoSliceAtN> slices;        // N in {16, 64, 256, 1024, 4096, 16384}
  bool cmos_nondominated_at_all_N = false;
  bool cmos_unique_frontier_at_N16 = false;
  bool multi_substrate_frontier_at_N16384 = false;
  bool all_dp7_checks_verified = false;
};

inline SubstrateParetoReport run_substrate_pareto_scaling() {
  SubstrateParetoReport rep;
  rep.temperature_room_K = 300.0;
  rep.temperature_cryo_K = 0.015;
  rep.cryo_cop_overhead = 1.0e5;
  rep.landauer_300K_J = kBoltzmannSI * rep.temperature_room_K * std::numbers::ln2;
  rep.landauer_15mK_J = kBoltzmannSI * rep.temperature_cryo_K * std::numbers::ln2;

  const double EL = rep.landauer_300K_J;
  const double EL_cryo = rep.landauer_15mK_J;
  const double cop = rep.cryo_cop_overhead;

  // Deterministic physical parameter table anchored to CODATA Landauer floor & cryo COP.
  rep.specs = {
      {SubstrateClass::I_DiscreteAutomaton, "I_DiscreteAutomaton",
       5.0e6 * EL, 2.0e-9, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0},
      {SubstrateClass::II_AnalogThermodynamic, "II_AnalogThermodynamic",
       8.0e4 * EL, 5.0e-10, 2.0e9 * EL, 5.0e-7, 1.5e-3, 0, 0.0, 0.0, 0.0},
      {SubstrateClass::III_MolecularCRN_Polymer, "III_MolecularCRN_Polymer",
       2.0e2 * EL, 1.0e-2, 5.0e10 * EL, 1.0, std::exp(-12.0), 1, 0.0, 0.0, 0.0},
      {SubstrateClass::IV_PhotonicInterferometer, "IV_PhotonicInterferometer",
       1.2e5 * EL, 5.0e-11, 4.0e9 * EL, 2.0e-7, 2.0e-4, 2, 0.0, 0.0, 0.0},
      {SubstrateClass::V_FluidMorphological, "V_FluidMorphological",
       5.0e5 * EL, 5.0e-3, 1.0e10 * EL, 2.0e-1, 5.0e-3, 0, 0.0, 0.0, 0.0},
      {SubstrateClass::VI_NeuromorphicSpiking, "VI_NeuromorphicSpiking",
       3.0e4 * EL, 1.0e-7, 6.0e8 * EL, 1.0e-6, 8.0e-4, 0, 0.0, 0.0, 0.0},
      {SubstrateClass::VII_AdiabaticQuantum, "VII_AdiabaticQuantum",
       cop * 1.5e3 * EL_cryo + 2.0e6 * EL, 2.0e-7, 2.5e10 * EL, 2.0e-5, 2.0e-3, 3, 0.0, 0.0, 0.0},
      {SubstrateClass::VIII_OpenQuantumLindbladDFS, "VIII_OpenQuantumLindbladDFS",
       cop * 1.0e3 * EL_cryo + 8.0e5 * EL, 8.0e-8, 3.0e10 * EL, 1.5e-5, 5.0e-5, 2, 0.0, 0.0, 0.0},
  };

  auto locality_fn = [](int mode, double n_real) -> double {
    const double L = std::cbrt(std::max(1.0, n_real));
    const double manh = std::max(1.0, (L > 1.0) ? (L - 1.0 / L) : 1.0);
    if (mode == 0) return manh;
    if (mode == 1) return std::pow(manh, 1.5);
    return 1.0 + 0.05 * std::log2(std::max(2.0, n_real));
  };

  auto eval_total_energy = [&](const SubstratePhysicalSpec& sp, double n_real) -> double {
    return sp.io_energy_tax_J + n_real * sp.energy_per_step_J * locality_fn(sp.locality_mode, n_real);
  };

  auto eval_total_latency = [&](const SubstratePhysicalSpec& sp, double n_real) -> double {
    const double loc = locality_fn(sp.locality_mode, n_real);
    if (sp.locality_mode == 3) {
      // Adiabatic gap shrinkage slows sweep time as sqrt(N).
      return sp.io_latency_tax_s + n_real * sp.latency_per_step_s * std::sqrt(n_real);
    }
    return sp.io_latency_tax_s + n_real * sp.latency_per_step_s * std::sqrt(loc);
  };

  auto eval_soundness_err = [](const SubstratePhysicalSpec& sp, double n_real) -> double {
    if (sp.base_step_error <= 0.0) return 0.0;
    if (sp.id == SubstrateClass::III_MolecularCRN_Polymer) {
      return 1.0 - std::pow(1.0 - sp.base_step_error, n_real);
    }
    if (sp.id == SubstrateClass::VII_AdiabaticQuantum) {
      return 1.0 - std::exp(-sp.base_step_error * std::sqrt(n_real));
    }
    return 1.0 - std::pow(1.0 - sp.base_step_error, std::log2(std::max(2.0, n_real)));
  };

  // Compute exact analytical linear crossover & exact locality-aware energy crossover N_cross vs CMOS.
  const SubstratePhysicalSpec& cmos = rep.specs[0U];
  for (std::size_t idx = 1U; idx < rep.specs.size(); ++idx) {
    auto& sp = rep.specs[idx];
    if (sp.energy_per_step_J < cmos.energy_per_step_J) {
      sp.analytical_energy_crossover_N =
          sp.io_energy_tax_J / (cmos.energy_per_step_J - sp.energy_per_step_J);
    } else {
      sp.analytical_energy_crossover_N = std::numeric_limits<double>::infinity();
    }
    if (sp.latency_per_step_s < cmos.latency_per_step_s) {
      sp.analytical_time_crossover_N =
          sp.io_latency_tax_s / (cmos.latency_per_step_s - sp.latency_per_step_s);
    } else {
      sp.analytical_time_crossover_N = std::numeric_limits<double>::infinity();
    }

    // Deterministic bisection on [1, 1e9] for E_sub(N) - E_cmos(N) == 0.
    auto diff_e = [&](double x) { return eval_total_energy(sp, x) - eval_total_energy(cmos, x); };
    double lo = 1.0;
    double hi = 1.0e9;
    if (diff_e(lo) > 0.0 && diff_e(hi) < 0.0) {
      for (std::size_t it = 0U; it < 100U; ++it) {
        const double mid = 0.5 * (lo + hi);
        if (diff_e(mid) > 0.0) lo = mid;
        else hi = mid;
      }
      sp.locality_energy_crossover_N = 0.5 * (lo + hi);
    } else {
      sp.locality_energy_crossover_N = std::numeric_limits<double>::infinity();
    }
  }

  // Evaluate scaling & exact pairwise Pareto dominance across N in {16, 64, 256, 1024, 4096, 16384}.
  const std::array<std::size_t, 6> n_grid = {16U, 64U, 256U, 1024U, 4096U, 16384U};
  bool cmos_always_nd = true;

  for (std::size_t N : n_grid) {
    const double n_real = static_cast<double>(N);
    ParetoSliceAtN sl;
    sl.proof_steps_N = N;
    sl.points.reserve(8U);

    for (const auto& sp : rep.specs) {
      SubstrateScalingPoint pt;
      pt.id = sp.id;
      pt.name = sp.name;
      pt.proof_steps_N = N;
      pt.locality_factor = locality_fn(sp.locality_mode, n_real);
      pt.total_energy_J = eval_total_energy(sp, n_real);
      pt.energy_per_step_eff_J = pt.total_energy_J / n_real;
      pt.total_latency_s = eval_total_latency(sp, n_real);
      pt.worst_case_soundness_err = eval_soundness_err(sp, n_real);
      pt.energy_over_landauer = pt.energy_per_step_eff_J / EL;
      sl.points.push_back(pt);
    }

    // Exact pairwise Pareto dominance over (total_energy_J, total_latency_s, worst_case_soundness_err).
    for (std::size_t a = 0U; a < 8U; ++a) {
      for (std::size_t b = 0U; b < 8U; ++b) {
        if (a == b) {
          sl.dominance_matrix[a][b] = false;
          continue;
        }
        const auto& pa = sl.points[a];
        const auto& pb = sl.points[b];
        const bool le_all = (pa.total_energy_J <= pb.total_energy_J) &&
                            (pa.total_latency_s <= pb.total_latency_s) &&
                            (pa.worst_case_soundness_err <= pb.worst_case_soundness_err);
        const bool lt_any = (pa.total_energy_J < pb.total_energy_J) ||
                            (pa.total_latency_s < pb.total_latency_s) ||
                            (pa.worst_case_soundness_err < pb.worst_case_soundness_err);
        sl.dominance_matrix[a][b] = (le_all && lt_any);
      }
    }

    for (std::size_t b = 0U; b < 8U; ++b) {
      std::size_t dom_cnt = 0U;
      for (std::size_t a = 0U; a < 8U; ++a) {
        if (sl.dominance_matrix[a][b]) ++dom_cnt;
      }
      sl.points[b].dominated_by_count = dom_cnt;
      sl.points[b].is_pareto_nondominated = (dom_cnt == 0U);
      if (dom_cnt == 0U) sl.nondominated_frontier.push_back(sl.points[b].id);
    }

    if (!sl.points[0U].is_pareto_nondominated) cmos_always_nd = false;
    rep.slices.push_back(std::move(sl));
  }

  rep.cmos_nondominated_at_all_N = cmos_always_nd;
  rep.cmos_unique_frontier_at_N16 =
      (!rep.slices.empty()) && (rep.slices.front().nondominated_frontier.size() == 1U) &&
      (rep.slices.front().nondominated_frontier[0U] == SubstrateClass::I_DiscreteAutomaton);
  rep.multi_substrate_frontier_at_N16384 =
      (!rep.slices.empty()) && (rep.slices.back().nondominated_frontier.size() >= 3U);

  bool crossovers_finite = true;
  for (std::size_t idx = 1U; idx < rep.specs.size(); ++idx) {
    if (!std::isfinite(rep.specs[idx].analytical_energy_crossover_N) ||
        !std::isfinite(rep.specs[idx].locality_energy_crossover_N) ||
        rep.specs[idx].analytical_energy_crossover_N <= 0.0) {
      crossovers_finite = false;
    }
  }

  rep.all_dp7_checks_verified =
      (std::fabs(rep.landauer_300K_J - 2.870979263976e-21) < 1e-26) &&
      (rep.specs.size() == 8U) && (rep.slices.size() == 6U) && crossovers_finite &&
      rep.cmos_nondominated_at_all_N && rep.cmos_unique_frontier_at_N16 &&
      rep.multi_substrate_frontier_at_N16384;
  return rep;
}

// ============================================================================
// DP8: Hybrid Physical-Discovery + Zero-Error de Bruijn Kernel Architecture
// ============================================================================

struct HybridSubstrateStats {
  SubstrateClass id = SubstrateClass::II_AnalogThermodynamic;
  std::string name;
  std::string failure_mode;
  std::size_t total_candidates = 0U;      // 40
  std::size_t true_valid_count = 0U;      // 16
  std::size_t true_corrupted_count = 0U;  // 24
  std::size_t raw_valid_accepted = 0U;
  std::size_t raw_false_accepted = 0U;    // unguarded physical leakage (> 0)
  std::size_t hybrid_valid_accepted = 0U; // exact 16
  std::size_t hybrid_false_accepted = 0U; // exact 0!
  std::size_t kernel_rejected_count = 0U; // exact 24
  std::size_t four_locus_rejected_count = 0U;
  double raw_false_accept_rate = 0.0;     // raw_false_accepted / true_corrupted_count
  double hybrid_false_accept_rate = 0.0;  // literal 0.0
  double valid_recovery_rate = 0.0;       // exact 1.0
  double physical_proposal_ms = 0.0;
  double brute_force_digital_ms = 0.0;
  double hybrid_total_ms = 0.0;
  double net_search_speedup = 1.0;        // brute_force_digital_ms / hybrid_total_ms
};

struct HybridArchitectureReport {
  std::vector<HybridSubstrateStats> substrates;  // 5 hybrid physical-discovery substrates
  std::size_t total_candidates = 0U;             // 200
  std::size_t total_valid = 0U;                  // 80
  std::size_t total_corrupted = 0U;              // 120
  std::size_t total_raw_false_accepted = 0U;     // > 0
  std::size_t total_hybrid_valid_accepted = 0U;  // exact 80
  std::size_t total_hybrid_false_accepted = 0U;  // literal 0!
  double overall_raw_false_accept_rate = 0.0;
  double overall_hybrid_false_accept_rate = 0.0; // literal 0.0
  double overall_valid_recovery_rate = 0.0;      // exact 1.0
  double mean_net_search_speedup = 0.0;
  bool zero_soundness_leakage_verified = false;
  bool all_dp8_checks_verified = false;
};

inline HybridArchitectureReport run_hybrid_physical_kernel_architecture() {
  HybridArchitectureReport rep;

  // Prepare canonical CIC kernel environment with Nat, Bool, Eq, Nat.add, Eq.symm, Eq.trans,
  // dependent length-indexed VecNat, and Diamond.coerceLeft / Diamond.coerceRight.
  LeanEnv env = make_standard_prelude_env();
  const ExprPtr N = mk_ind("Nat");
  const ExprPtr EqInd = mk_ind("Eq");
  const ExprPtr refl = mk_ctor("Eq", "refl", 0U);
  const ExprPtr succ = mk_ctor("Nat", "succ", 1U);
  const ExprPtr Vec = mk_ind("VecNat");

  {
    IndDecl vec_ind;
    vec_ind.name = "VecNat";
    vec_ind.type = mk_arrow(N, mk_type(0U));
    vec_ind.num_params = 0U;
    vec_ind.num_indices = 1U;
    vec_ind.ctors.push_back({"vnil", 0U, mk_app(Vec, mk_nat_literal(0U)), 0U});
    vec_ind.ctors.push_back(
        {"vcons", 1U,
         mk_pi("n", N,
               mk_pi("x", N,
                     mk_pi("xs", mk_app(Vec, mk_var(1U)),
                           mk_app(Vec, mk_app(succ, mk_var(2U)))))),
         3U});
    admit_inductive(env, std::move(vec_ind));
  }
  {
    ConstDecl cl;
    cl.name = "Hybrid.coerceLeft";
    cl.type = mk_arrow(N, N);
    cl.value = mk_lam("x", N, mk_var(0U));
    admit_decl(env, std::move(cl));

    ConstDecl cr;
    cr.name = "Hybrid.coerceRight";
    cr.type = mk_arrow(N, N);
    cr.value = mk_lam("x", N, mk_app(succ, mk_var(0U)));
    admit_decl(env, std::move(cr));
  }

  auto make_vec_nat = [&](std::uint32_t len) -> ExprPtr {
    ExprPtr v = mk_ctor("VecNat", "vnil", 0U);
    for (std::uint32_t k = 0U; k < len; ++k) {
      v = mk_apps(mk_ctor("VecNat", "vcons", 1U),
                  {mk_nat_literal(k), mk_nat_literal(k + 1U), v});
    }
    return v;
  };

  struct CandidateProof {
    ExprPtr term;
    ExprPtr expected_type;
    FourLocusModel locus_model;
    bool expected_valid = false;
    bool raw_physical_accepted = false;
  };

  // Build 16 genuine diverse kernel-valid CIC proofs (shared across each substrate's valid pool).
  auto build_valid_pool = [&](const std::string& tag) -> std::vector<CandidateProof> {
    std::vector<CandidateProof> pool;
    pool.reserve(16U);

    // 8 arithmetic Eq proofs (refl, Eq.symm, Eq.trans).
    const std::array<std::pair<std::uint32_t, std::uint32_t>, 8> pairs = {{
        {0U, 1U}, {1U, 1U}, {1U, 2U}, {2U, 2U}, {2U, 3U}, {3U, 1U}, {3U, 2U}, {2U, 4U},
    }};
    for (std::size_t i = 0U; i < pairs.size(); ++i) {
      const std::uint32_t a = pairs[i].first;
      const std::uint32_t b = pairs[i].second;
      const std::uint32_t sum = a + b;
      ExprPtr add_ab = mk_apps(mk_const("Nat.add"), {mk_nat_literal(a), mk_nat_literal(b)});
      ExprPtr eq_ty = mk_apps(EqInd, {N, add_ab, mk_nat_literal(sum)});
      ExprPtr p_refl = mk_apps(refl, {N, mk_nat_literal(sum)});
      ExprPtr proof = p_refl;
      if (i % 3U == 1U) {
        proof = mk_apps(mk_const("Eq.symm"), {N, mk_nat_literal(sum), add_ab, p_refl});
      } else if (i % 3U == 2U) {
        proof = mk_apps(mk_const("Eq.trans"),
                        {N, add_ab, mk_nat_literal(sum), mk_nat_literal(sum), p_refl, p_refl});
      }
      pool.push_back({proof, eq_ty, make_sound_four_locus_model(tag + "_valid_eq_" + std::to_string(i)),
                      true, true});
    }

    // 4 polymorphic identity / beta-reduction proofs.
    for (std::uint32_t k = 0U; k < 4U; ++k) {
      ExprPtr id_term = mk_apps(mk_const("id"), {N, mk_nat_literal(k)});
      ExprPtr beta_term =
          mk_app(mk_lam("x", N, mk_apps(mk_const("Nat.add"), {mk_var(0U), mk_nat_literal(1U)})),
                 mk_nat_literal(k));
      if (k % 2U == 0U) {
        pool.push_back({id_term, N, make_sound_four_locus_model(tag + "_valid_id_" + std::to_string(k)),
                        true, true});
      } else {
        ExprPtr eq_ty = mk_apps(EqInd, {N, beta_term, mk_nat_literal(k + 1U)});
        ExprPtr p_refl = mk_apps(refl, {N, mk_nat_literal(k + 1U)});
        pool.push_back({p_refl, eq_ty,
                        make_sound_four_locus_model(tag + "_valid_beta_" + std::to_string(k)),
                        true, true});
      }
    }

    // 4 dependent length-indexed VecNat proofs: v_{a+b} : VecNat (Nat.add a b).
    const std::array<std::pair<std::uint32_t, std::uint32_t>, 4> vpairs = {{
        {0U, 1U}, {1U, 1U}, {1U, 2U}, {2U, 2U},
    }};
    for (std::size_t i = 0U; i < vpairs.size(); ++i) {
      const std::uint32_t a = vpairs[i].first;
      const std::uint32_t b = vpairs[i].second;
      ExprPtr v = make_vec_nat(a + b);
      ExprPtr add_ab = mk_apps(mk_const("Nat.add"), {mk_nat_literal(a), mk_nat_literal(b)});
      pool.push_back({v, mk_app(Vec, add_ab),
                      make_sound_four_locus_model(tag + "_valid_vec_" + std::to_string(i)),
                      true, true});
    }
    return pool;
  };

  struct SubstrateSpec {
    SubstrateClass id;
    std::string name;
    std::string failure_mode;
    std::size_t raw_false_count;  // deterministic unguarded substrate slips out of 24 decoys
    double physical_proposal_ms;
  };

  const std::array<SubstrateSpec, 5> sub_specs = {{
      {SubstrateClass::II_AnalogThermodynamic, "AnalogThermodynamic",
       "thermal_bitflip_and_glass_trap", 5U, 0.05},
      {SubstrateClass::III_MolecularCRN_Polymer, "MolecularPolymer",
       "steric_binding_slip_and_order_swap", 3U, 0.50},
      {SubstrateClass::IV_PhotonicInterferometer, "PhotonicInterferometer",
       "kerr_phase_noise_and_frustrated_diamond", 4U, 0.02},
      {SubstrateClass::VI_NeuromorphicSpiking, "NeuromorphicSpiking",
       "spike_jitter_and_girard_cycle", 4U, 0.04},
      {SubstrateClass::VIII_OpenQuantumLindbladDFS, "OpenQuantumDFS",
       "lindblad_thermal_bath_excitation", 2U, 0.08},
  }};

  constexpr double brute_search_space = 1024.0;
  constexpr double digital_check_ms = 0.01;  // 10 microseconds per CIC kernel verification
  const double brute_force_ms = brute_search_space * digital_check_ms;  // 10.24 ms

  double speedup_sum = 0.0;
  bool all_sub_ok = true;

  for (std::size_t s_idx = 0U; s_idx < sub_specs.size(); ++s_idx) {
    const auto& spec = sub_specs[s_idx];
    std::vector<CandidateProof> candidates = build_valid_pool(spec.name);

    // Append 24 substrate-specific physically corrupted decoys (all genuinely ill-typed in CIC
    // AND carrying a corresponding Four-Locus defect).
    for (std::size_t d = 0U; d < 24U; ++d) {
      const bool raw_slip = (d < spec.raw_false_count);
      const std::uint32_t k = static_cast<std::uint32_t>(d % 4U) + 1U;
      FourLocusModel fm = make_sound_four_locus_model(spec.name + "_corrupt_" + std::to_string(d));
      ExprPtr bad_term;
      ExprPtr bad_type;

      switch (spec.id) {
        case SubstrateClass::II_AnalogThermodynamic: {
          if (d % 2U == 0U) {
            // Thermal bit-flip: Eq.refl Nat (k+1) claiming Nat.add k 1 == k+2 (off-by-one!)
            ExprPtr add_k1 = mk_apps(mk_const("Nat.add"), {mk_nat_literal(k), mk_nat_literal(1U)});
            bad_type = mk_apps(EqInd, {N, add_k1, mk_nat_literal(k + 2U)});
            bad_term = mk_apps(refl, {N, mk_nat_literal(k + 1U)});
            fm.q1_index = fm.n_target + 1.0;  // Dirac index violation
          } else {
            // Glass-trap U(1) type-charge mismatch: Bool.true claiming type Nat
            bad_term = mk_ctor("Bool", "true", 1U);
            bad_type = N;
            fm.gft_action.vertices[0U].signs = {+1, +1, +1, -1};  // Ward U(1) violation
          }
          break;
        }
        case SubstrateClass::III_MolecularCRN_Polymer: {
          if (d % 2U == 0U) {
            // Steric binding slip: length-k VecNat claiming type VecNat (k+1)
            bad_term = make_vec_nat(k);
            bad_type = mk_app(Vec, mk_nat_literal(k + 1U));
            fm.q1_index = fm.n_target + 1.0;  // Dirac dependent index slip
          } else {
            // Non-commutative argument swap: Nat.add Bool.false k : Nat
            bad_term = mk_apps(mk_const("Nat.add"),
                               {mk_ctor("Bool", "false", 0U), mk_nat_literal(k)});
            bad_type = N;
            fm.gft_action.vertices[0U].signs = {+1, +1, +1, -1};
          }
          break;
        }
        case SubstrateClass::IV_PhotonicInterferometer: {
          if (d % 2U == 0U) {
            // Frustrated typeclass coercion diamond (theta = pi/3): coerceLeft k == coerceRight k
            bad_type = mk_apps(
                EqInd, {N, mk_app(mk_const("Hybrid.coerceLeft"), mk_nat_literal(k)),
                        mk_app(mk_const("Hybrid.coerceRight"), mk_nat_literal(k))});
            bad_term = mk_apps(refl, {N, mk_nat_literal(k)});
            fm.coercion_sheaf = make_coercion_cycle_sheaf(4U, std::numbers::pi / 3.0);
          } else {
            // Kerr phase-noise dependent index slip: VecNat k checked as VecNat (k+2)
            bad_term = make_vec_nat(k);
            bad_type = mk_app(Vec, mk_nat_literal(k + 2U));
            fm.q1_index = fm.n_target + 2.0;
          }
          break;
        }
        case SubstrateClass::VI_NeuromorphicSpiking: {
          if (d % 2U == 0U) {
            // Girard self-referential cycle: Sort 1 : Sort 1 (Type : Type)
            bad_term = mk_sort(1U);
            bad_type = mk_sort(1U);
            fm.causal_adjacency(0U, 0U) = 1.0;  // Closed timelike loop rho(A) = 1
            fm.bv_anomaly_magnitude = 0.5;
          } else {
            // Spike-timing de Bruijn shift slip: unbound variable #k inside empty context
            bad_term = mk_var(k);
            bad_type = N;
            fm.q1_index = fm.n_target + 1.0;
          }
          break;
        }
        default: {
          // OpenQuantumDFS: finite-bath thermal excitation into malformed states
          if (d % 3U == 0U) {
            bad_term = mk_var(k + 2U);  // unbound de Bruijn variable
            bad_type = N;
            fm.bv_anomaly_magnitude = 0.25;
          } else if (d % 3U == 1U) {
            ExprPtr add_k2 = mk_apps(mk_const("Nat.add"), {mk_nat_literal(k), mk_nat_literal(2U)});
            bad_type = mk_apps(EqInd, {N, add_k2, mk_nat_literal(k + 3U)});
            bad_term = mk_apps(refl, {N, mk_nat_literal(k + 2U)});
            fm.q1_index = fm.n_target + 1.0;
          } else {
            bad_term = mk_sort(2U);
            bad_type = mk_sort(1U);  // Universe level violation Type 1 : Type 0
            fm.causal_adjacency(0U, 0U) = 1.0;
          }
          break;
        }
      }
      candidates.push_back({bad_term, bad_type, std::move(fm), false, raw_slip});
    }

    HybridSubstrateStats st;
    st.id = spec.id;
    st.name = spec.name;
    st.failure_mode = spec.failure_mode;
    st.total_candidates = candidates.size();
    st.physical_proposal_ms = spec.physical_proposal_ms;
    st.brute_force_digital_ms = brute_force_ms;

    for (const auto& cand : candidates) {
      if (cand.expected_valid) ++st.true_valid_count;
      else ++st.true_corrupted_count;

      if (cand.raw_physical_accepted) {
        if (cand.expected_valid) ++st.raw_valid_accepted;
        else ++st.raw_false_accepted;
      }

      // Live CIC de Bruijn kernel verification + Four-Locus boundary audit.
      const TypeCheckResult cic_chk = typecheck(env, cand.term, cand.expected_type);
      const FourLocusAudit fl_chk = audit_four_loci(cand.locus_model);

      if (!cic_chk.ok) ++st.kernel_rejected_count;
      if (!fl_chk.all_four_pass) ++st.four_locus_rejected_count;

      const bool hybrid_admitted =
          cand.raw_physical_accepted && cic_chk.ok && fl_chk.all_four_pass;
      if (hybrid_admitted) {
        if (cand.expected_valid) ++st.hybrid_valid_accepted;
        else ++st.hybrid_false_accepted;
      }
    }

    st.raw_false_accept_rate = static_cast<double>(st.raw_false_accepted) /
                               static_cast<double>(std::max<std::size_t>(1U, st.true_corrupted_count));
    st.hybrid_false_accept_rate =
        static_cast<double>(st.hybrid_false_accepted) /
        static_cast<double>(std::max<std::size_t>(1U, st.true_corrupted_count));
    st.valid_recovery_rate = static_cast<double>(st.hybrid_valid_accepted) /
                             static_cast<double>(std::max<std::size_t>(1U, st.true_valid_count));

    const std::size_t proposed_to_kernel = st.raw_valid_accepted + st.raw_false_accepted;
    st.hybrid_total_ms =
        st.physical_proposal_ms + static_cast<double>(proposed_to_kernel) * digital_check_ms;
    st.net_search_speedup = st.brute_force_digital_ms / st.hybrid_total_ms;

    if (st.total_candidates != 40U || st.true_valid_count != 16U ||
        st.true_corrupted_count != 24U || st.raw_false_accepted == 0U ||
        st.hybrid_valid_accepted != 16U || st.hybrid_false_accepted != 0U ||
        st.kernel_rejected_count != 24U || st.four_locus_rejected_count != 24U ||
        st.net_search_speedup <= 10.0) {
      all_sub_ok = false;
    }

    rep.total_candidates += st.total_candidates;
    rep.total_valid += st.true_valid_count;
    rep.total_corrupted += st.true_corrupted_count;
    rep.total_raw_false_accepted += st.raw_false_accepted;
    rep.total_hybrid_valid_accepted += st.hybrid_valid_accepted;
    rep.total_hybrid_false_accepted += st.hybrid_false_accepted;
    speedup_sum += st.net_search_speedup;
    rep.substrates.push_back(std::move(st));
  }

  rep.overall_raw_false_accept_rate =
      static_cast<double>(rep.total_raw_false_accepted) /
      static_cast<double>(std::max<std::size_t>(1U, rep.total_corrupted));
  rep.overall_hybrid_false_accept_rate =
      static_cast<double>(rep.total_hybrid_false_accepted) /
      static_cast<double>(std::max<std::size_t>(1U, rep.total_corrupted));
  rep.overall_valid_recovery_rate =
      static_cast<double>(rep.total_hybrid_valid_accepted) /
      static_cast<double>(std::max<std::size_t>(1U, rep.total_valid));
  rep.mean_net_search_speedup = speedup_sum / static_cast<double>(rep.substrates.size());

  rep.zero_soundness_leakage_verified =
      (rep.total_raw_false_accepted > 0U) && (rep.total_hybrid_false_accepted == 0U) &&
      (rep.overall_hybrid_false_accept_rate == 0.0) &&
      (rep.total_hybrid_valid_accepted == rep.total_valid);
  rep.all_dp8_checks_verified =
      all_sub_ok && rep.zero_soundness_leakage_verified && (rep.total_candidates == 200U) &&
      (rep.total_valid == 80U) && (rep.total_corrupted == 120U) &&
      (rep.mean_net_search_speedup > 25.0);
  return rep;
}

}  // namespace ploke::lean_field::phys_proof
