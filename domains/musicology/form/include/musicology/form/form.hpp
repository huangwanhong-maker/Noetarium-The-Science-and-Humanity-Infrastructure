// Musical form, formal section grammars, Foote self-similarity novelty, and structural entropy:
//   - Formal section sequence classification (Binary AB, Ternary ABA, Rondo ABACA/ABACABA,
//     Arch ABCBA, Strophic AAA, Through-composed) & exact palindrome/recapitulation detection
//   - Self-Similarity Matrix (SSM) & Foote (2000) checkerboard kernel novelty curve
//   - Shannon structural entropy & golden-section climax proportion diagnostics
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact discrete sequence & signal-processing algebra): SSM symmetry S_ij == S_ji,
//     unit diagonal S_ii == 1, exact checkerboard boundary peak at step discontinuities,
//     and non-negativity / upper bound log2(K) of section-label Shannon entropy.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace musicology::form {

inline constexpr double kGoldenRatio = 1.6180339887498948482;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("musicology::form: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Formal Section Taxonomy, Palindrome / Recapitulation Symmetry & Structural Entropy
// ============================================================================================

enum class FormClass { Strophic, Binary, Ternary, Rondo, Arch, ThroughComposed, Compound };

inline bool is_palindromic_form(const std::vector<std::string>& sections) {
  detail::require(!sections.empty(), "non-empty section sequence required");
  for (std::size_t i = 0; i < sections.size() / 2; ++i) {
    if (sections[i] != sections[sections.size() - 1 - i]) return false;
  }
  return true;
}

inline FormClass classify_form(const std::vector<std::string>& sections) {
  detail::require(!sections.empty(), "non-empty section sequence required");
  const std::size_t n = sections.size();
  std::map<std::string, std::size_t> freq;
  for (const auto& s : sections) ++freq[s];
  if (freq.size() == 1) return FormClass::Strophic;
  if (freq.size() == n) {
    if (n == 2) return FormClass::Binary;
    return FormClass::ThroughComposed;
  }
  if (n == 3 && sections[0] == sections[2] && sections[0] != sections[1]) return FormClass::Ternary;
  // Rondo: refrain A alternates on every even index (0, 2, 4, ...) for n >= 5 odd with >= 2 distinct episodes
  if (n >= 5 && (n % 2 == 1)) {
    const std::string& refrain = sections[0];
    bool rondo = true;
    for (std::size_t i = 0; i < n; i += 2) {
      if (sections[i] != refrain) { rondo = false; break; }
    }
    for (std::size_t i = 1; i < n && rondo; i += 2) {
      if (sections[i] == refrain) { rondo = false; break; }
    }
    if (rondo && freq.size() >= 3) return FormClass::Rondo;
  }
  if (n >= 5 && is_palindromic_form(sections)) return FormClass::Arch;
  return FormClass::Compound;
}

// Exact Shannon entropy H = -sum_k p_k log2(p_k) [bits] over section labels in [0, log2(n)].
inline double section_entropy_bits(const std::vector<std::string>& sections) {
  detail::require(!sections.empty(), "non-empty section sequence required");
  std::map<std::string, std::size_t> freq;
  for (const auto& s : sections) ++freq[s];
  const double inv_n = 1.0 / static_cast<double>(sections.size());
  double H = 0.0;
  for (const auto& [k, c] : freq) {
    const double p = static_cast<double>(c) * inv_n;
    if (p > 0.0) H -= p * std::log2(p);
  }
  return H;
}

// ============================================================================================
// 2. Cosine Self-Similarity Matrix (SSM) & Foote (2000) Checkerboard Novelty Curve
// ============================================================================================

// Symmetric cosine Self-Similarity Matrix S_ij in [-1, 1] with S_ii == 1 identically.
inline std::vector<std::vector<double>> cosine_self_similarity(const std::vector<std::vector<double>>& frames) {
  const std::size_t N = frames.size();
  detail::require(N > 0 && !frames[0].empty(), "non-empty feature frame sequence required");
  const std::size_t D = frames[0].size();
  std::vector<double> norms(N, 0.0);
  for (std::size_t i = 0; i < N; ++i) {
    detail::require(frames[i].size() == D, "uniform feature dimension required");
    double s = 0.0;
    for (double v : frames[i]) s += v * v;
    detail::require(s > 0.0, "non-zero feature frames required");
    norms[i] = std::sqrt(s);
  }
  std::vector<std::vector<double>> S(N, std::vector<double>(N, 1.0));
  for (std::size_t i = 0; i < N; ++i) {
    for (std::size_t j = i + 1; j < N; ++j) {
      double dot = 0.0;
      for (std::size_t d = 0; d < D; ++d) dot += frames[i][d] * frames[j][d];
      const double c = std::clamp(dot / (norms[i] * norms[j]), -1.0, 1.0);
      S[i][j] = c;
      S[j][i] = c;
    }
  }
  return S;
}

// Foote (2000) checkerboard kernel novelty score along diagonal of SSM with half-width L >= 1:
//   nov[k] = sum_{u,v in [-L, L-1]} K(u, v) * S[k+u][k+v], where K = +1 on same-side quadrants, -1 on cross quadrants.
// Returns vector of length N (zero-padded within L frames of ends); peaks sharply at exact section boundaries.
inline std::vector<double> foote_novelty_curve(const std::vector<std::vector<double>>& S, std::size_t half_width_L) {
  const std::size_t N = S.size();
  detail::require(N > 0 && half_width_L >= 1 && 2 * half_width_L <= N, "valid SSM and half-width required");
  std::vector<double> nov(N, 0.0);
  const double norm = 1.0 / static_cast<double>(4 * half_width_L * half_width_L);
  for (std::size_t k = half_width_L; k + half_width_L <= N; ++k) {
    double acc = 0.0;
    for (std::size_t u = 0; u < 2 * half_width_L; ++u) {
      for (std::size_t v = 0; v < 2 * half_width_L; ++v) {
        const bool same_quad = ((u < half_width_L) == (v < half_width_L));
        const double sign = same_quad ? 1.0 : -1.0;
        acc += sign * S[k - half_width_L + u][k - half_width_L + v];
      }
    }
    nov[k] = acc * norm;
  }
  return nov;
}

// Proportional position of climax relative to inverse golden section (1 / phi ~ 0.618034).
inline double golden_section_deviation(double climax_measure, double total_measures) {
  detail::require(total_measures > 0.0 && climax_measure >= 0.0 && climax_measure <= total_measures,
                  "valid measure positions required");
  return (climax_measure / total_measures) - (1.0 / kGoldenRatio);
}

}  // namespace musicology::form