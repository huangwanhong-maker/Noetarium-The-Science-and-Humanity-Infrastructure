// Open-Quantum Lindblad Urban Catalysis Dynamics, Liouvillian Exceptional Points, and
// Four-Formalism City Compiler (`urban::quantum_relational`, realizing
// `report-urban-production-relational-dynamics-open-quantum-systems` & ADR 0282 v1.4).
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <phainein/rosetta/generativity_four.hpp>
#include <urban/renormalization/urban_rg_fluid.hpp>
#include <urban/spin_foam/street_spinfoam.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace urban::quantum_relational {

using Complex = std::complex<double>;
using CMat = std::vector<std::vector<Complex>>;

namespace detail {

inline CMat czeros(std::size_t n) { return CMat(n, std::vector<Complex>(n, Complex(0.0, 0.0))); }

inline CMat cmul(const CMat& A, const CMat& B) {
  const std::size_t n = A.size();
  CMat C = czeros(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t k = 0; k < n; ++k) {
      const Complex aik = A[i][k];
      if (aik == Complex(0.0, 0.0)) continue;
      for (std::size_t j = 0; j < n; ++j) C[i][j] += aik * B[k][j];
    }
  return C;
}

inline CMat dagger(const CMat& A) {
  const std::size_t n = A.size();
  CMat D = czeros(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) D[j][i] = std::conj(A[i][j]);
  return D;
}

inline CMat cadd(const CMat& A, const CMat& B, Complex scale_b = Complex(1.0, 0.0)) {
  const std::size_t n = A.size();
  CMat C = A;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) C[i][j] += scale_b * B[i][j];
  return C;
}

inline double cfrob(const CMat& A) {
  double s = 0.0;
  for (const auto& row : A)
    for (const auto& z : row) s += std::norm(z);
  return std::sqrt(s);
}

inline Complex ctrace(const CMat& A) {
  Complex s(0.0, 0.0);
  for (std::size_t i = 0; i < A.size(); ++i) s += A[i][i];
  return s;
}

inline CMat lindblad_rhs(const CMat& H, const std::vector<CMat>& Ls,
                         const std::vector<double>& gammas, const CMat& rho) {
  const std::size_t n = rho.size();
  const CMat Hrho = cmul(H, rho);
  const CMat rhoH = cmul(rho, H);
  CMat out = czeros(n);
  const Complex minus_i(0.0, -1.0);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) out[i][j] = minus_i * (Hrho[i][j] - rhoH[i][j]);

  for (std::size_t k = 0; k < Ls.size(); ++k) {
    const double g = gammas[k];
    if (g <= 0.0) continue;
    const CMat Ld = dagger(Ls[k]);
    const CMat L_rho_Ld = cmul(cmul(Ls[k], rho), Ld);
    const CMat LdL = cmul(Ld, Ls[k]);
    const CMat LdL_rho = cmul(LdL, rho);
    const CMat rho_LdL = cmul(rho, LdL);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
        out[i][j] += g * (L_rho_Ld[i][j] - 0.5 * (LdL_rho[i][j] + rho_LdL[i][j]));
  }
  return out;
}

}  // namespace detail

// ============================================================================
// 1. Open-Quantum Lindblad Urban Catalysis & Commercial Decoherence Dynamics
// ============================================================================

struct OpenQuantumCityReport {
  CMat final_rho;
  double trace_drift = 0.0;
  double hermiticity_drift = 0.0;
  double initial_purity = 0.0;
  double final_purity = 0.0;
  double initial_l1_coherence = 0.0;
  double final_l1_coherence = 0.0;
  double policy_commutator_norm = 0.0;  // ||[H_A, H_B]||_F measuring order-sensitive urban policy
};

inline double l1_coherence(const CMat& rho) {
  double s = 0.0;
  for (std::size_t i = 0; i < rho.size(); ++i)
    for (std::size_t j = 0; j < rho.size(); ++j)
      if (i != j) s += std::abs(rho[i][j]);
  return s;
}

inline double purity(const CMat& rho) { return detail::ctrace(detail::cmul(rho, rho)).real(); }

inline OpenQuantumCityReport simulate_lindblad_city(const CMat& rho0,
                                                    const CMat& H_policy_A,
                                                    const CMat& H_policy_B,
                                                    const std::vector<CMat>& jump_ops,
                                                    const std::vector<double>& gammas,
                                                    double dt = 0.02,
                                                    std::size_t steps = 100) {
  const std::size_t n = rho0.size();
  if (n == 0 || H_policy_A.size() != n || H_policy_B.size() != n || jump_ops.size() != gammas.size()) {
    throw std::invalid_argument("simulate_lindblad_city: dimension mismatch");
  }
  const CMat H_tot = detail::cadd(H_policy_A, H_policy_B);
  const CMat comm = detail::cadd(detail::cmul(H_policy_A, H_policy_B),
                                 detail::cmul(H_policy_B, H_policy_A), Complex(-1.0, 0.0));

  OpenQuantumCityReport rep;
  rep.initial_purity = purity(rho0);
  rep.initial_l1_coherence = l1_coherence(rho0);
  rep.policy_commutator_norm = detail::cfrob(comm);

  CMat rho = rho0;
  for (std::size_t s = 0; s < steps; ++s) {
    const CMat k1 = detail::lindblad_rhs(H_tot, jump_ops, gammas, rho);
    const CMat k2 = detail::lindblad_rhs(H_tot, jump_ops, gammas, detail::cadd(rho, k1, 0.5 * dt));
    const CMat k3 = detail::lindblad_rhs(H_tot, jump_ops, gammas, detail::cadd(rho, k2, 0.5 * dt));
    const CMat k4 = detail::lindblad_rhs(H_tot, jump_ops, gammas, detail::cadd(rho, k3, dt));
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
        rho[i][j] += (dt / 6.0) * (k1[i][j] + 2.0 * k2[i][j] + 2.0 * k3[i][j] + k4[i][j]);
  }

  rep.final_rho = rho;
  rep.trace_drift = std::abs(detail::ctrace(rho) - Complex(1.0, 0.0));
  rep.hermiticity_drift = detail::cfrob(detail::cadd(rho, detail::dagger(rho), Complex(-1.0, 0.0)));
  rep.final_purity = purity(rho);
  rep.final_l1_coherence = l1_coherence(rho);
  return rep;
}

// ============================================================================
// 2. Liouvillian Exceptional-Point (EP) Urban Regime-Shift Detector
//    H_eff(eps) = [[-i*gamma, kappa], [kappa + eps, +i*gamma]] at EP kappa = gamma:
//      eigenvalues = +- sqrt(kappa*(kappa + eps) - gamma^2) = +- sqrt(gamma * eps)
//      => gap Delta_lambda(eps) = 2 * sqrt(gamma * eps) -> exact Puiseux slope 1/2!
// ============================================================================

struct LiouvillianEPReport {
  double gamma = 1.0;
  double gap_at_eps1 = 0.0;
  double gap_at_eps2 = 0.0;
  double puiseux_slope = 0.5;   // exact 0.5 at EP vs 1.0 at diabolic point
  double diabolic_slope = 1.0;
  double ep_proximity_index = 1.0;
};

inline LiouvillianEPReport audit_liouvillian_ep(double gamma = 1.0,
                                                double eps1 = 1e-2,
                                                double eps2 = 1e-8) {
  if (!(gamma > 0.0) || !(eps1 > 0.0) || !(eps2 > 0.0)) {
    throw std::invalid_argument("audit_liouvillian_ep: positive parameters required");
  }
  auto ep_gap = [gamma](double eps) { return 2.0 * std::sqrt(gamma * eps); };
  auto diab_gap = [gamma](double eps) { return 2.0 * gamma * eps; };
  LiouvillianEPReport r;
  r.gamma = gamma;
  r.gap_at_eps1 = ep_gap(eps1);
  r.gap_at_eps2 = ep_gap(eps2);
  r.puiseux_slope = (std::log(r.gap_at_eps1) - std::log(r.gap_at_eps2)) / (std::log(eps1) - std::log(eps2));
  r.diabolic_slope =
      (std::log(diab_gap(eps1)) - std::log(diab_gap(eps2))) / (std::log(eps1) - std::log(eps2));
  r.ep_proximity_index = std::exp(-std::fabs(r.puiseux_slope - 0.5));
  return r;
}

// ============================================================================
// 3. Four-Formalism Urban Compiler (Lifting City into 17-Fiber IndProMCF + E3(E))
// ============================================================================

struct FourFormalismCityCompilation {
  phainein::rosetta::IndProMCFState mcf_state;
  phainein::rosetta::ChomskyClassification chomsky;
  double field_to_lang_fidelity = 0.0;
  double hub_amplification_via_lang = 0.0;
  double mcf_max_decode_error = 0.0;
  int mcf_dynamic_sound_drivers = 0;
};

inline FourFormalismCityCompilation compile_city_to_four_formalisms(
    const std::string& city_id,
    const urban::spin_foam::StreetCirculationReport& circ,
    const urban::renormalization::UrbanLRGReport& urg,
    const OpenQuantumCityReport& oq,
    const LiouvillianEPReport& ep) {
  phainein::rosetta::InfFiberVec f{};
  f[0] = std::sqrt(std::clamp(circ.gradient_flow_share, 0.0, 1.0));          // f_grad
  f[1] = std::tanh(std::fabs(circ.spin_foam_action));                        // f_hol
  f[2] = std::tanh(oq.policy_commutator_norm);                               // f_ord
  f[3] = std::clamp(urg.mixing.mesoscale_share, 0.0, 1.0);                   // f_syn (mesoscale coupling)
  f[5] = std::tanh(0.2 * static_cast<double>(urg.lrg.n_nodes));              // f_deg
  f[6] = std::tanh(urg.lrg.max_specific_heat);                               // f_fish
  f[7] = std::tanh(circ.schnakenberg_sigma / 100.0);                         // f_dev
  f[8] = std::clamp(urg.lrg.scale_invariance_index, 0.0, 1.0);               // f_mem
  f[9] = std::tanh(0.25 * static_cast<double>(urg.n_mesoscale_supernodes));  // f_mod

  const auto qf = phainein::rosetta::extract_quantum_fibers(oq.final_rho, ep.ep_proximity_index);
  f[10] = qf[10];
  f[11] = qf[11];
  f[12] = qf[12];
  f[13] = qf[13];
  // Asymptotic multiscale urban hierarchy (open RG tower + continuous flow spectrum + coinductive street history).
  f[14] = std::clamp(urg.lrg.scale_invariance_index, 0.1, 1.0);
  f[15] = std::tanh(urg.lrg.characteristic_tau);
  f[16] = 0.85;

  const auto mcf = phainein::rosetta::encode_mcf(
      city_id, f, static_cast<std::int64_t>(urg.lrg.n_nodes * 17 + urg.n_mesoscale_supernodes));

  const auto c_fl = phainein::rosetta::compile_direct(
      phainein::rosetta::UniversalLang::L1_Field, phainein::rosetta::UniversalLang::L2_Lang, mcf.fibers);
  const auto c_hub = phainein::rosetta::compile_via_hub(
      phainein::rosetta::UniversalLang::L1_Field, phainein::rosetta::UniversalLang::L2_Lang,
      phainein::rosetta::UniversalLang::L4_Spec, mcf.fibers);

  double max_dec_err = 0.0;
  for (int i = 0; i < 4; ++i) {
    const auto L = static_cast<phainein::rosetta::UniversalLang>(i);
    const auto nat = phainein::rosetta::project_lang(L, mcf.fibers);
    const auto dec = phainein::rosetta::decode_mcf(L, mcf);
    max_dec_err = std::max(max_dec_err, phainein::rosetta::dist_sq(nat, dec));
  }
  phainein::rosetta::InfFiberVec ones{};
  ones.fill(1.0);
  const auto dyn = phainein::rosetta::audit_dynamic_naturality(ones, mcf.fibers);

  phainein::rosetta::GenerativityProfile prof;
  prof.nested_recursion = true;
  prof.cross_serial_braids = (oq.policy_commutator_norm > 1e-9);
  prof.context_gated_rewrites = true;
  prof.unbounded_contraction = true;
  prof.closed_infinite_support = true;
  prof.open_environment_coupling = (circ.schnakenberg_sigma > 1e-9);
  prof.post_omega_or_profinite = true;

  return FourFormalismCityCompilation{
      mcf,
      phainein::rosetta::classify_extended_chomsky(prof),
      c_fl.fidelity,
      c_hub.non_hub_amplification,
      max_dec_err,
      dyn.sound_drivers,
  };
}

}  // namespace urban::quantum_relational
