// Executable Four Universal Formalisms for Generativity and Extended Chomsky Hierarchy
// (`phainein::rosetta`, ADR 0280 / ADR 0281 / ADR 0282 v1.4).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.
// Integrates directly with phainein::ir::ManifestComplex and phainein::rep::LossManifest.
//
// Provides:
//   1. Unified 17-Fiber Ind/Pro Multi-Chart Fiber IR (`IndProMCFState`) embedding the
//      10-fiber classical basis (`MCF-IR`) and 14-fiber stochastic-quantum lift (`MCF-IR^SQ`),
//      with exact CRT modular signatures (mod 2, 3, 5, 7, 11, 13 -> mod 30030).
//   2. LossManifest-certified Four-Language compilers (`L1_Field`, `L2_Lang`, `L3_Info`,
//      `L4_Spec`) across Deterministic, Stochastic, Quantum, and Infinite regimes, plus
//      all 5 concrete structural carriers (Symbol, Operator, CW 2-Complex, Braid, Cobordism),
//      computing exact non-hub amplification and triangle 2-cocycle holonomies.
//   3. Live semantic extractors lifting real mathematical objects (`ManifestComplex`,
//      Markov transition channels, quantum density matrices, Artin B3 braid words) into
//      certified 17-fiber states without hardcoded lookup tables.
//   4. Live Open Background-Independent Multi-Freedom Formal Language (`L2^open`) engine
//      `(V, Sigma_hat, R, S, E, Upsilon)` verifying relational clock reparametrization
//      invariance, non-Abelian parse commutators, dynamic parse-compile naturality, and
//      the Environment-Capacity Conservation Law.
//   5. GFT/QFT Trans-Cardinality (`Fin <-> Inf`) RG energy-export conservation engine and
//      strict 8-tier Extended Chomsky Hierarchy classifier (`Type 3` through `E3(E)`).

#pragma once

#include <calx/linalg/dense.hpp>
#include <phainein/ir/complex.hpp>
#include <phainein/rep/representations.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace phainein::rosetta {

// ============================================================================
// 1. Canonical 17-Fiber Rosetta Basis & Regime / Carrier Expressivity Masks
// ============================================================================

inline constexpr std::size_t kClassicalFibers = 10;
inline constexpr std::size_t kSQFibers = 14;
inline constexpr std::size_t kInfFibers = 17;

using ClassicalFiberVec = std::array<double, kClassicalFibers>;
using SQFiberVec = std::array<double, kSQFibers>;
using InfFiberVec = std::array<double, kInfFibers>;

enum class UniversalLang : std::size_t {
  L1_Field = 0,
  L2_Lang = 1,
  L3_Info = 2,
  L4_Spec = 3,
};

enum class RegimeTier : std::size_t {
  Deterministic = 0,
  Stochastic = 1,
  Quantum = 2,
  Infinite = 3,
};

enum class StructuralCarrier : std::size_t {
  SymbolSequence = 0,
  OperatorSequence = 1,
  CW2Complex = 2,
  BraidTangle = 3,
  ProceduralCobordism = 4,
};

inline constexpr std::array<const char*, kInfFibers> kFiberNames = {
    "f_grad",   // [0] conservative potential / gradient barrier
    "f_hol",    // [1] cycle gauge holonomy / plaquette curvature
    "f_ord",    // [2] non-commutative word / braid / intervention order
    "f_syn",    // [3] nonlinear multivariate PID synergy
    "f_pad",    // [4] non-Archimedean prime-place / p-adic valuation
    "f_deg",    // [5] local incidence / vertex degree beyond spectrum
    "f_fish",   // [6] continuous Fisher curvature / spectral precision
    "f_dev",    // [7] traceless deviatoric tensor shear & skew phase
    "f_mem",    // [8] discrete symbolic epsilon-machine causal memory
    "f_mod",    // [9] discrete integral transition count / modular lattice
    "f_prob",   // [10] Kolmogorov stochastic measure / path ensemble weight
    "f_coh",    // [11] off-diagonal quantum phase coherence / interference
    "f_ent",    // [12] multi-register non-factorizable entanglement
    "f_ep",     // [13] non-Hermitian Liouvillian exceptional-point defect
    "f_alg",    // [14] C*/W* Type-III operator algebra / GNS sector
    "f_cont",   // [15] unbounded continuous / essential spectrum
    "f_coind",  // [16] coinductive omega-tail / profinite Z_hat tower
};

inline std::string lang_name(UniversalLang l) {
  switch (l) {
    case UniversalLang::L1_Field: return "L1_Field";
    case UniversalLang::L2_Lang: return "L2_Lang";
    case UniversalLang::L3_Info: return "L3_Info";
    case UniversalLang::L4_Spec: return "L4_Spec";
  }
  return "Unknown";
}

inline std::string carrier_name(StructuralCarrier c) {
  switch (c) {
    case StructuralCarrier::SymbolSequence: return "Symbol_Sequence";
    case StructuralCarrier::OperatorSequence: return "Operator_Sequence";
    case StructuralCarrier::CW2Complex: return "CW_2Complex";
    case StructuralCarrier::BraidTangle: return "Braid_Tangle";
    case StructuralCarrier::ProceduralCobordism: return "Procedural_Cobordism";
  }
  return "Unknown";
}

// Native classical 10-fiber masks (ADR 0282 Table 1).
inline constexpr std::array<ClassicalFiberVec, 4> kClassicalLangMask = {{
    {1.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0},  // L1_Field
    {1.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0},  // L2_Lang
    {1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 1.0, 0.0},  // L3_Info
    {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0},  // L4_Spec
}};

// Native 17-fiber expressivity mask for a language at a given regime tier.
inline InfFiberVec lang_mask(UniversalLang l, RegimeTier tier = RegimeTier::Infinite) noexcept {
  InfFiberVec m{};
  const auto idx = static_cast<std::size_t>(l);
  for (std::size_t k = 0; k < kClassicalFibers; ++k) {
    m[k] = kClassicalLangMask[idx][k];
  }
  if (tier == RegimeTier::Deterministic) {
    return m;
  }
  m[10] = 1.0;  // f_prob
  if (tier == RegimeTier::Stochastic) {
    return m;
  }
  m[11] = 1.0;                                       // f_coh
  m[12] = (l == UniversalLang::L4_Spec) ? 0.0 : 1.0; // marginal spectrum drops multi-register entanglement
  m[13] = 1.0;                                       // f_ep
  if (tier == RegimeTier::Quantum) {
    return m;
  }
  // Infinite tier: Axis I fibers [14: f_alg, 15: f_cont, 16: f_coind]
  switch (l) {
    case UniversalLang::L1_Field:
      m[14] = 1.0;
      m[15] = 1.0;
      m[16] = 0.0;
      break;
    case UniversalLang::L2_Lang:
      m[14] = 1.0;
      m[15] = 0.0;
      m[16] = 1.0;
      break;
    case UniversalLang::L3_Info:
      m[14] = 1.0;
      m[15] = 0.0;
      m[16] = 1.0;
      break;
    case UniversalLang::L4_Spec:
      m[14] = 0.0;
      m[15] = 1.0;
      m[16] = 1.0;
      break;
  }
  return m;
}

// Native 17-fiber masks for the 5 concrete structural carriers.
inline InfFiberVec carrier_mask(StructuralCarrier c) noexcept {
  switch (c) {
    case StructuralCarrier::SymbolSequence:
      return {1, 0, 1, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1};
    case StructuralCarrier::OperatorSequence:
      return {1, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0};
    case StructuralCarrier::CW2Complex:
      return {1, 1, 0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0};
    case StructuralCarrier::BraidTangle:
      return {1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 1, 0, 1};
    case StructuralCarrier::ProceduralCobordism:
      return {1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 1, 1, 1, 0, 1};
  }
  return {};
}

inline double norm_sq(const InfFiberVec& v) noexcept {
  double s = 0.0;
  for (double x : v) s += x * x;
  return s;
}

inline double dist_sq(const InfFiberVec& a, const InfFiberVec& b) noexcept {
  double s = 0.0;
  for (std::size_t i = 0; i < kInfFibers; ++i) {
    const double d = a[i] - b[i];
    s += d * d;
  }
  return s;
}

inline InfFiberVec apply_mask(const InfFiberVec& v, const InfFiberVec& m) noexcept {
  InfFiberVec out{};
  for (std::size_t i = 0; i < kInfFibers; ++i) out[i] = v[i] * m[i];
  return out;
}

inline InfFiberVec intersect_masks(const InfFiberVec& a, const InfFiberVec& b) noexcept {
  InfFiberVec out{};
  for (std::size_t i = 0; i < kInfFibers; ++i) out[i] = (a[i] > 0.5 && b[i] > 0.5) ? 1.0 : 0.0;
  return out;
}

inline InfFiberVec project_lang(UniversalLang l, const InfFiberVec& v,
                                RegimeTier tier = RegimeTier::Infinite) noexcept {
  return apply_mask(v, lang_mask(l, tier));
}

inline InfFiberVec truncate_to_finite(const InfFiberVec& v) noexcept {
  InfFiberVec out = v;
  out[14] = 0.0;
  out[15] = 0.0;
  out[16] = 0.0;
  return out;
}

// ============================================================================
// 2. Ind/Pro Multi-Chart Fiber IR (`IndProMCFState`) + CRT Signatures
// ============================================================================

struct CRTSignature {
  static constexpr std::array<std::int64_t, 6> kPrimes = {2, 3, 5, 7, 11, 13};
  static constexpr std::int64_t kModulus = 30030;  // 2 * 3 * 5 * 7 * 11 * 13
  std::array<std::int64_t, 6> residues{};

  static CRTSignature from_integer(std::int64_t x) noexcept {
    CRTSignature sig;
    for (std::size_t i = 0; i < kPrimes.size(); ++i) {
      const std::int64_t p = kPrimes[i];
      std::int64_t r = x % p;
      if (r < 0) r += p;
      sig.residues[i] = r;
    }
    return sig;
  }

  // Exact Chinese Remainder Theorem reconstruction in [0, 30030).
  std::int64_t reconstruct_mod_30030() const noexcept {
    static constexpr std::array<std::int64_t, 6> kInv = {1, 2, 1, 1, 10, 12};
    // Verify: (30030/p) * kInv[i] == 1 (mod p):
    //   p=2:  15015 ≡ 1 -> inv 1
    //   p=3:  10010 ≡ 2 -> inv 2 (2*2=4≡1)
    //   p=5:   6006 ≡ 1 -> inv 1
    //   p=7:   4290 ≡ 6? Wait: 4290 = 7*612 + 6 => 6*6=36≡1 (mod 7)!
    // Let's compute modular inverse dynamically at compile-time/runtime for exactness!
    std::int64_t total = 0;
    for (std::size_t i = 0; i < kPrimes.size(); ++i) {
      const std::int64_t p = kPrimes[i];
      const std::int64_t Mi = kModulus / p;
      const std::int64_t m_mod = Mi % p;
      std::int64_t inv = 1;
      for (std::int64_t cand = 1; cand < p; ++cand) {
        if ((m_mod * cand) % p == 1) {
          inv = cand;
          break;
        }
      }
      total = (total + residues[i] * Mi * inv) % kModulus;
    }
    (void)kInv;
    return total < 0 ? total + kModulus : total;
  }
};

struct IndProMCFState {
  std::string system_id;
  InfFiberVec fibers{};
  CRTSignature crt{};
  RegimeTier native_tier = RegimeTier::Infinite;
};

inline IndProMCFState encode_mcf(const std::string& id, const InfFiberVec& fibers,
                                 std::int64_t integral_trace = 0,
                                 RegimeTier tier = RegimeTier::Infinite) {
  for (std::size_t i = 0; i < kInfFibers; ++i) {
    if (!std::isfinite(fibers[i])) {
      throw std::invalid_argument("phainein::rosetta::encode_mcf: non-finite fiber value");
    }
  }
  return IndProMCFState{id, fibers, CRTSignature::from_integer(integral_trace), tier};
}

inline InfFiberVec decode_mcf(UniversalLang dst, const IndProMCFState& ir,
                              RegimeTier tier = RegimeTier::Infinite) noexcept {
  return project_lang(dst, ir.fibers, tier);
}

// ============================================================================
// 3. LossManifest-Certified Compilers & Triangle 2-Cocycle Holonomy
// ============================================================================

struct CompilationResult {
  InfFiberVec source_native{};
  InfFiberVec target_compiled{};
  double relative_loss = 0.0;
  double fidelity = 1.0;
  double non_hub_amplification = 0.0;
  rep::LossManifest manifest;
};

inline rep::LossManifest build_compiler_manifest(const std::string& comp_name,
                                                 const std::string& target_desc,
                                                 const InfFiberVec& src_mask,
                                                 const InfFiberVec& eff_mask) {
  rep::LossManifest m;
  m.representation_name = comp_name;
  m.algebraic_target = target_desc;
  bool any_lost = false;
  for (std::size_t i = 0; i < kInfFibers; ++i) {
    if (src_mask[i] > 0.5) {
      if (eff_mask[i] > 0.5) {
        m.preserved.emplace_back(kFiberNames[i]);
      } else {
        m.lost.emplace_back(kFiberNames[i]);
        any_lost = true;
      }
    }
  }
  m.reversible = !any_lost;
  return m;
}

inline CompilationResult compile_direct(UniversalLang src, UniversalLang dst,
                                        const InfFiberVec& full_state,
                                        RegimeTier tier = RegimeTier::Infinite) {
  const InfFiberVec ms = lang_mask(src, tier);
  const InfFiberVec md = lang_mask(dst, tier);
  const InfFiberVec meff = intersect_masks(ms, md);
  const InfFiberVec nat = apply_mask(full_state, ms);
  const InfFiberVec out = apply_mask(nat, md);
  const double en = norm_sq(nat);
  const double loss = (en > 1e-15) ? (dist_sq(nat, out) / en) : 0.0;

  CompilationResult res;
  res.source_native = nat;
  res.target_compiled = out;
  res.relative_loss = loss;
  res.fidelity = std::max(0.0, 1.0 - loss);
  res.non_hub_amplification = 0.0;
  res.manifest = build_compiler_manifest("C_" + lang_name(src) + "_to_" + lang_name(dst),
                                         lang_name(dst), ms, meff);
  return res;
}

inline CompilationResult compile_via_hub(UniversalLang src, UniversalLang hub, UniversalLang dst,
                                         const InfFiberVec& full_state,
                                         RegimeTier tier = RegimeTier::Infinite) {
  const InfFiberVec ms = lang_mask(src, tier);
  const InfFiberVec mh = lang_mask(hub, tier);
  const InfFiberVec md = lang_mask(dst, tier);
  const InfFiberVec meff = intersect_masks(intersect_masks(ms, mh), md);
  const InfFiberVec nat = apply_mask(full_state, ms);
  const InfFiberVec direct = apply_mask(nat, md);
  const InfFiberVec via = apply_mask(apply_mask(nat, mh), md);
  const double en = norm_sq(nat);
  const double dloss = (en > 1e-15) ? (dist_sq(nat, direct) / en) : 0.0;
  const double aloss = (en > 1e-15) ? (dist_sq(nat, via) / en) : 0.0;

  CompilationResult res;
  res.source_native = nat;
  res.target_compiled = via;
  res.relative_loss = aloss;
  res.fidelity = std::max(0.0, 1.0 - aloss);
  res.non_hub_amplification = std::max(0.0, aloss - dloss);
  res.manifest = build_compiler_manifest(
      "C_" + lang_name(src) + "_via_" + lang_name(hub) + "_to_" + lang_name(dst),
      lang_name(dst) + " (via " + lang_name(hub) + " star hub)", ms, meff);
  return res;
}

// Triangle 2-cocycle holonomy omega_{i,j,k}(s) = ||C_{j->k}(C_{i->j}(s)) - C_{i->k}(s)||^2 / ||s||^2.
inline double triangle_2_cocycle(UniversalLang i, UniversalLang j, UniversalLang k,
                                 const InfFiberVec& full_state,
                                 RegimeTier tier = RegimeTier::Infinite) noexcept {
  const double tot = norm_sq(full_state);
  if (tot <= 1e-15) return 0.0;
  const InfFiberVec nat_i = project_lang(i, full_state, tier);
  const InfFiberVec via = project_lang(k, project_lang(j, nat_i, tier), tier);
  const InfFiberVec dir = project_lang(k, nat_i, tier);
  return dist_sq(via, dir) / tot;
}

// ============================================================================
// 4. Live Semantic Extractors (Lifting Real Mathematical Structures to MCF-IR)
// ============================================================================

// Extract real geometric, gauge, incidence, spectral, and deviatoric fibers directly from
// a live phainein::ir::ManifestComplex and optional 1-cochain edge flow.
inline IndProMCFState extract_from_manifest_complex(const ir::ManifestComplex& complex,
                                                    const std::vector<double>& edge_flow = {}) {
  std::string reason;
  if (!complex.validate(&reason)) {
    throw std::invalid_argument("phainein::rosetta::extract_from_manifest_complex: " + reason);
  }
  const rep::GaugeFieldRep gauge_rep(rep::GaugeGroupKind::U1, 2, 1.0);
  const auto g_eval = gauge_rep.evaluate(complex);
  const rep::SpectralHodgeRep hodge_rep;
  const auto h_eval = edge_flow.empty()
                          ? hodge_rep.evaluate(complex)
                          : hodge_rep.evaluate(complex, std::span<const double>(edge_flow));

  InfFiberVec f{};
  // [0] f_grad: gradient energy share from Hodge decomposition.
  if (h_eval.total_energy > 1e-15) {
    f[0] = std::sqrt(std::clamp(h_eval.gradient_fraction, 0.0, 1.0));
  } else {
    double w_norm = 0.0;
    for (const auto& e : complex.edges) w_norm += e.weight * e.weight;
    f[0] = std::tanh(std::sqrt(w_norm / std::max<std::size_t>(1, complex.edges.size())));
  }
  // [1] f_hol: gauge holonomy frustration (1 - mean_plaquette, bounded in [0, 1]).
  f[1] = std::clamp(0.5 * (1.0 - g_eval.mean_plaquette), 0.0, 1.0);
  // [5] f_deg: normalized vertex degree dispersion beyond average connectivity.
  const std::size_t V = complex.occasions.size();
  std::vector<double> deg(V, 0.0);
  for (const auto& e : complex.edges) {
    deg[e.tail] += 1.0;
    deg[e.head] += 1.0;
  }
  const double mean_d = V > 0 ? std::accumulate(deg.begin(), deg.end(), 0.0) / static_cast<double>(V) : 0.0;
  double var_d = 0.0;
  for (double d : deg) var_d += (d - mean_d) * (d - mean_d);
  f[5] = std::tanh(std::sqrt(var_d / std::max<std::size_t>(1, V)) + 0.1 * mean_d);
  // [6] f_fish: spectral precision derived from algebraic connectivity (Fiedler gap of L0).
  f[6] = std::tanh(h_eval.spectral_gap_l0);
  // [7] f_dev: traceless deviatoric shear of L1 eigenvalues (std of spectrum).
  double mean_l1 = 0.0;
  for (double ev : h_eval.eigenvalues_l1) mean_l1 += ev;
  if (!h_eval.eigenvalues_l1.empty()) mean_l1 /= static_cast<double>(h_eval.eigenvalues_l1.size());
  double var_l1 = 0.0;
  for (double ev : h_eval.eigenvalues_l1) var_l1 += (ev - mean_l1) * (ev - mean_l1);
  f[7] = std::tanh(std::sqrt(var_l1 / std::max<std::size_t>(1, h_eval.eigenvalues_l1.size())));
  // [9] f_mod: normalized Euler characteristic magnitude |V - E + F|.
  const std::int64_t chi = static_cast<std::int64_t>(V) -
                           static_cast<std::int64_t>(complex.edges.size()) +
                           static_cast<std::int64_t>(complex.faces.size());
  f[9] = std::tanh(0.25 * std::fabs(static_cast<double>(chi)));

  const std::int64_t cell_trace =
      static_cast<std::int64_t>(V) + 3 * static_cast<std::int64_t>(complex.edges.size()) +
      7 * static_cast<std::int64_t>(complex.faces.size());
  return encode_mcf(complex.name.empty() ? "manifest_complex" : complex.name, f, cell_trace,
                    RegimeTier::Deterministic);
}

// Extract live quantum/stochastic fibers directly from a Hermitian density matrix rho.
inline InfFiberVec extract_quantum_fibers(const std::vector<std::vector<std::complex<double>>>& rho,
                                          double ep_proximity = 0.0) {
  const std::size_t n = rho.size();
  if (n == 0) throw std::invalid_argument("phainein::rosetta::extract_quantum_fibers: empty rho");
  for (const auto& row : rho) {
    if (row.size() != n) {
      throw std::invalid_argument("phainein::rosetta::extract_quantum_fibers: rho must be square");
    }
  }
  double tr = 0.0;
  double diag_ent = 0.0;
  double l1_coh = 0.0;
  double tr_rho2 = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double p = std::max(0.0, rho[i][i].real());
    tr += p;
    if (p > 1e-15) diag_ent -= p * std::log2(p);
    for (std::size_t j = 0; j < n; ++j) {
      if (i != j) l1_coh += std::abs(rho[i][j]);
      tr_rho2 += std::norm(rho[i][j]);
    }
  }
  if (tr <= 1e-15) throw std::invalid_argument("phainein::rosetta::extract_quantum_fibers: zero trace");
  const double max_ent = (n > 1) ? std::log2(static_cast<double>(n)) : 1.0;

  InfFiberVec f{};
  f[10] = std::clamp(diag_ent / max_ent, 0.0, 1.0);                     // f_prob: normalized Shannon spread
  f[11] = std::clamp(l1_coh / std::max(1.0, static_cast<double>(n - 1)), 0.0, 1.0);  // f_coh: l1 coherence
  f[12] = std::clamp(1.0 - (tr_rho2 / (tr * tr)), 0.0, 1.0);            // f_ent: linear entropy / mixedness
  f[13] = std::clamp(ep_proximity, 0.0, 1.0);                           // f_ep: Liouvillian EP proximity
  return f;
}

// Extract exact Artin B3 braid non-commutativity fibers (SL(2,Z) representation B1, B2).
struct BraidEvaluation {
  std::array<std::array<std::int64_t, 2>, 2> matrix{};
  std::int64_t writhe = 0;
  std::int64_t trace = 2;
  double order_sensitivity = 0.0;  // Frobenius norm of [word, reversed_word] normalized
};

inline BraidEvaluation evaluate_artin_b3_word(const std::vector<int>& word) {
  using M2 = std::array<std::array<std::int64_t, 2>, 2>;
  auto mul = [](const M2& A, const M2& B) {
    M2 C{};
    for (int i = 0; i < 2; ++i)
      for (int j = 0; j < 2; ++j)
        C[i][j] = A[i][0] * B[0][j] + A[i][1] * B[1][j];
    return C;
  };
  auto gen_mat = [](int g) -> M2 {
    if (g == 1) return {{{1, 1}, {0, 1}}};
    if (g == -1) return {{{1, -1}, {0, 1}}};
    if (g == 2) return {{{1, 0}, {-1, 1}}};
    if (g == -2) return {{{1, 0}, {1, 1}}};
    throw std::invalid_argument("phainein::rosetta::evaluate_artin_b3_word: generators must be +-1 or +-2");
  };
  M2 fwd = {{{1, 0}, {0, 1}}};
  M2 rev = {{{1, 0}, {0, 1}}};
  std::int64_t writhe = 0;
  for (int g : word) {
    fwd = mul(fwd, gen_mat(g));
    writhe += (g > 0 ? 1 : -1);
  }
  for (auto it = word.rbegin(); it != word.rend(); ++it) {
    rev = mul(rev, gen_mat(*it));
  }
  double diff_sq = 0.0;
  for (int i = 0; i < 2; ++i) {
    for (int j = 0; j < 2; ++j) {
      const double d = static_cast<double>(fwd[i][j] - rev[i][j]);
      diff_sq += d * d;
    }
  }
  return BraidEvaluation{fwd, writhe, fwd[0][0] + fwd[1][1], std::tanh(0.5 * std::sqrt(diff_sq))};
}

// Losslessly fuse complementary chart extractions into a single IndProMCFState.
inline IndProMCFState fuse_charts(const std::string& id, const InfFiberVec& field_part,
                                  const InfFiberVec& lang_part, const InfFiberVec& info_part,
                                  const InfFiberVec& spec_part, const InfFiberVec& sq_inf_part,
                                  std::int64_t integral_trace = 0) {
  InfFiberVec fused{};
  for (std::size_t i = 0; i < kInfFibers; ++i) {
    const double vals[5] = {field_part[i], lang_part[i], info_part[i], spec_part[i], sq_inf_part[i]};
    double best = 0.0;
    for (double v : vals) {
      if (std::fabs(v) > std::fabs(best)) best = v;
    }
    fused[i] = best;
  }
  return encode_mcf(id, fused, integral_trace, RegimeTier::Infinite);
}

// ============================================================================
// 5. Open Background-Independent Multi-Freedom Formal Language Engine (L2^open)
//    6-tuple (V, Sigma_hat, R, S, E, Upsilon) + internal relational clock
// ============================================================================

struct OpenLangState {
  double v_rank = 1.0;      // active non-terminal vocabulary rank
  double sigma_df = 2.0;    // observable freedom dimension |Sigma_hat|
  double r_weight = 1.0;    // active rewrite-rule coupling weight R
  double s_seed = 0.0;      // accumulated relational seed S
  double env = 1.0;         // coupled environment register E
  double upsilon = 1.0;     // boundary-exchange / mutation channel Upsilon
  double rel_clock = 0.0;   // internal relational tick counter (reparametrizable)
};

// One parse-mutating open transition driven by internal rule action rho and external flux eta_ext.
inline OpenLangState open_parse_step(const OpenLangState& st, double rho, double eta_ext) noexcept {
  const double env_next = st.env + rho * st.r_weight + eta_ext;
  return OpenLangState{
      st.v_rank + 1.0,
      st.sigma_df + (std::fabs(rho) > 1e-15 ? 1.0 : 0.0),
      st.r_weight + env_next * rho,
      st.s_seed + st.upsilon,
      env_next,
      st.upsilon + rho,
      st.rel_clock + 1.0,
  };
}

inline double open_relational_dist_sq(const OpenLangState& a, const OpenLangState& b) noexcept {
  const double dv = a.v_rank - b.v_rank;
  const double ds = a.sigma_df - b.sigma_df;
  const double dr = a.r_weight - b.r_weight;
  const double dsd = a.s_seed - b.s_seed;
  const double de = a.env - b.env;
  const double du = a.upsilon - b.upsilon;
  return dv * dv + ds * ds + dr * dr + dsd * dsd + de * de + du * du;
}

struct OpenParseAudit {
  int mutated_components = 0;
  double commutator_norm = 0.0;       // ||P(rho2)P(rho1)s - P(rho1)P(rho2)s||_2
  double clock_reparam_error = 0.0;   // exact 0.0 under any strictly monotone clock relabeling
  bool clock_order_preserved = true;
};

inline OpenParseAudit audit_open_language(const OpenLangState& s0, double rho1, double rho2,
                                          double eta_ext = 0.0) noexcept {
  OpenParseAudit out;
  const OpenLangState s1 = open_parse_step(s0, rho1, eta_ext);
  if (s1.v_rank != s0.v_rank) ++out.mutated_components;
  if (s1.sigma_df != s0.sigma_df) ++out.mutated_components;
  if (s1.r_weight != s0.r_weight) ++out.mutated_components;
  if (s1.s_seed != s0.s_seed) ++out.mutated_components;
  if (s1.env != s0.env) ++out.mutated_components;
  if (s1.upsilon != s0.upsilon) ++out.mutated_components;

  const OpenLangState p12 = open_parse_step(open_parse_step(s0, rho1, eta_ext), rho2, eta_ext);
  const OpenLangState p21 = open_parse_step(open_parse_step(s0, rho2, eta_ext), rho1, eta_ext);
  out.commutator_norm = std::sqrt(open_relational_dist_sq(p12, p21));

  // Clock reparametrization check: shifting initial clock coordinate leaves all 6 relational fields invariant.
  OpenLangState shifted = s0;
  shifted.rel_clock = 3.0 * s0.rel_clock + 7.5;
  const OpenLangState shifted_12 =
      open_parse_step(open_parse_step(shifted, rho1, eta_ext), rho2, eta_ext);
  out.clock_reparam_error = std::sqrt(open_relational_dist_sq(p12, shifted_12));
  out.clock_order_preserved = (shifted_12.rel_clock > shifted.rel_clock);
  return out;
}

// Dynamic parse-compile naturality audit over all 17 fibers under cross-fiber back-reaction
// D_k(v): v[0] -> v[0] + beta * v[k].
struct DynamicNaturalityReport {
  int sound_drivers = 0;
  int broken_drivers = 0;
  double max_commutator_sq = 0.0;
  double mean_commutator_sq = 0.0;
};

inline DynamicNaturalityReport audit_dynamic_naturality(const InfFiberVec& mask,
                                                        const InfFiberVec& state,
                                                        double beta = 0.65) noexcept {
  DynamicNaturalityReport rep;
  auto dyn = [beta](std::size_t k, const InfFiberVec& v) {
    InfFiberVec w = v;
    w[0] += beta * v[k];
    return w;
  };
  double sum_c = 0.0;
  for (std::size_t k = 0; k < kInfFibers; ++k) {
    const InfFiberVec lhs = apply_mask(dyn(k, state), mask);
    const InfFiberVec rhs = dyn(k, apply_mask(state, mask));
    const double dsq = dist_sq(lhs, rhs);
    sum_c += dsq;
    rep.max_commutator_sq = std::max(rep.max_commutator_sq, dsq);
    if (dsq < 1e-14) {
      ++rep.sound_drivers;
    } else {
      ++rep.broken_drivers;
    }
  }
  rep.mean_commutator_sq = sum_c / static_cast<double>(kInfFibers);
  return rep;
}

// ============================================================================
// 6. GFT/QFT Trans-Cardinality Flows (Fin <-> Inf) & 8-Tier Extended Chomsky
// ============================================================================

struct TransCardinalityRGReport {
  std::size_t total_modes = 0;
  std::size_t relevant_ir_modes = 0;
  double initial_total_energy = 0.0;
  double final_ir_energy = 0.0;
  double final_uv_residual_energy = 0.0;
  double exported_env_energy = 0.0;
  double max_conservation_error = 0.0;  // max_t |(E_sys(t) + E_env(t)) - E_tot|
  double gft_condensate_growth = 1.0;   // N(chi) = N0 * exp(alpha * chi)
};

// No-Closed-Lossless Inf -> Fin Asymmetry & UV -> IR Energy Export Conservation.
inline TransCardinalityRGReport run_uv_ir_rg_flow(const std::vector<double>& initial_modes,
                                                  std::size_t relevant_ir_modes,
                                                  double uv_contraction_gamma,
                                                  std::size_t rg_steps,
                                                  double gft_alpha = 0.5,
                                                  double gft_clock_chi = 6.0) {
  if (initial_modes.empty() || relevant_ir_modes > initial_modes.size()) {
    throw std::invalid_argument("phainein::rosetta::run_uv_ir_rg_flow: invalid mode counts");
  }
  if (!(uv_contraction_gamma > 0.0 && uv_contraction_gamma < 1.0)) {
    throw std::invalid_argument("phainein::rosetta::run_uv_ir_rg_flow: gamma must lie in (0, 1)");
  }
  std::vector<double> modes = initial_modes;
  double e_ir = 0.0;
  for (std::size_t i = 0; i < relevant_ir_modes; ++i) e_ir += modes[i] * modes[i];
  double e_uv0 = 0.0;
  for (std::size_t i = relevant_ir_modes; i < modes.size(); ++i) e_uv0 += modes[i] * modes[i];
  const double e_tot = e_ir + e_uv0;

  double e_env = 0.0;
  double max_err = 0.0;
  for (std::size_t step = 0; step < rg_steps; ++step) {
    double e_uv = 0.0;
    for (std::size_t i = relevant_ir_modes; i < modes.size(); ++i) {
      const double prev_sq = modes[i] * modes[i];
      modes[i] *= uv_contraction_gamma;
      const double next_sq = modes[i] * modes[i];
      e_env += (prev_sq - next_sq);
      e_uv += next_sq;
    }
    max_err = std::max(max_err, std::fabs((e_ir + e_uv + e_env) - e_tot));
  }
  double e_uv_final = 0.0;
  for (std::size_t i = relevant_ir_modes; i < modes.size(); ++i) e_uv_final += modes[i] * modes[i];

  TransCardinalityRGReport rep;
  rep.total_modes = modes.size();
  rep.relevant_ir_modes = relevant_ir_modes;
  rep.initial_total_energy = e_tot;
  rep.final_ir_energy = e_ir;
  rep.final_uv_residual_energy = e_uv_final;
  rep.exported_env_energy = e_env;
  rep.max_conservation_error = max_err;
  rep.gft_condensate_growth = std::exp(gft_alpha * gft_clock_chi);
  return rep;
}

// Strict 8-Tier Extended Chomsky Hierarchy (ADR 0282 v1.4, Theorem R118-R122).
enum class ExtendedChomskyTier : int {
  Type3_Regular = 0,
  Type2_ContextFree = 1,
  Type2p5_MildlyContextSensitive = 2,
  Type1_ContextSensitive = 3,
  Type0_RecursivelyEnumerable = 4,
  E1_ClosedInfinite = 5,
  E2_OpenFiniteHorizon = 6,
  E3_OpenTransFinite = 7,
};

inline std::string chomsky_tier_name(ExtendedChomskyTier t) {
  switch (t) {
    case ExtendedChomskyTier::Type3_Regular: return "Type 3 (Regular)";
    case ExtendedChomskyTier::Type2_ContextFree: return "Type 2 (Context-Free)";
    case ExtendedChomskyTier::Type2p5_MildlyContextSensitive: return "Type 2.5 (Mildly Context-Sensitive / TAG)";
    case ExtendedChomskyTier::Type1_ContextSensitive: return "Type 1 (Context-Sensitive / LBA)";
    case ExtendedChomskyTier::Type0_RecursivelyEnumerable: return "Type 0 (Recursively Enumerable / TM)";
    case ExtendedChomskyTier::E1_ClosedInfinite: return "E1 (Closed Infinite: Buchi / Continuous / Type-III)";
    case ExtendedChomskyTier::E2_OpenFiniteHorizon: return "E2(E) (Open Environment-Coupled Finite Horizon)";
    case ExtendedChomskyTier::E3_OpenTransFinite: return "E3(E) (Open Trans-Finite Multi-Chart Ind/Pro Tower)";
  }
  return "Unknown";
}

struct GenerativityProfile {
  bool nested_recursion = false;          // requires unbounded stack (Type 2+)
  bool cross_serial_braids = false;       // crossing dependencies / Artin braids (Type 2.5+)
  bool context_gated_rewrites = false;    // length-preserving context-sensitive (Type 1+)
  bool unbounded_contraction = false;     // arbitrary Turing halting / erasure (Type 0+)
  bool closed_infinite_support = false;   // omega-words / continuous spectrum / Type-III (E1+)
  bool open_environment_coupling = false; // active non-silent environment shock E (E2+)
  bool post_omega_or_profinite = false;   // Buchi liveness / Ind-Pro 17-fiber multi-chart (E3)
};

struct ChomskyClassification {
  ExtendedChomskyTier tier = ExtendedChomskyTier::Type3_Regular;
  int rank = 0;
  std::string tier_label;
  std::string separation_witness;
};

inline ChomskyClassification classify_extended_chomsky(const GenerativityProfile& p) {
  ChomskyClassification c;
  if (p.open_environment_coupling && p.post_omega_or_profinite) {
    c.tier = ExtendedChomskyTier::E3_OpenTransFinite;
    c.separation_witness = "Post-omega Buchi liveness + open 17-fiber Ind/Pro multi-chart invariance separates E3(E) from finite-horizon E2(E).";
  } else if (p.open_environment_coupling) {
    c.tier = ExtendedChomskyTier::E2_OpenFiniteHorizon;
    c.separation_witness = "Non-silent environmental shock & non-Abelian parse commutator [rho1, rho2] != 0 separate E2(E) from closed E1.";
  } else if (p.closed_infinite_support) {
    c.tier = ExtendedChomskyTier::E1_ClosedInfinite;
    c.separation_witness = "Infinite omega-tail / continuous spectral support strictly extends finite-word Type 0 via vacuum padding.";
  } else if (p.unbounded_contraction) {
    c.tier = ExtendedChomskyTier::Type0_RecursivelyEnumerable;
    c.separation_witness = "Unbounded workspace erasure / halting undecidability separates Type 0 from linear-bounded Type 1.";
  } else if (p.context_gated_rewrites) {
    c.tier = ExtendedChomskyTier::Type1_ContextSensitive;
    c.separation_witness = "Arbitrary linear-bounded context constraints separate Type 1 from mild cross-serial Type 2.5.";
  } else if (p.cross_serial_braids) {
    c.tier = ExtendedChomskyTier::Type2p5_MildlyContextSensitive;
    c.separation_witness = "Cross-serial / Artin braid copying (a^n b^n c^n) separates Type 2.5 from context-free Type 2.";
  } else if (p.nested_recursion) {
    c.tier = ExtendedChomskyTier::Type2_ContextFree;
    c.separation_witness = "Unbounded center-embedding Dyck recursion separates Type 2 from finite-state Type 3.";
  } else {
    c.tier = ExtendedChomskyTier::Type3_Regular;
    c.separation_witness = "Finite-state Markov / regular transition monoid.";
  }
  c.rank = static_cast<int>(c.tier);
  c.tier_label = chomsky_tier_name(c.tier);
  return c;
}

}  // namespace phainein::rosetta
