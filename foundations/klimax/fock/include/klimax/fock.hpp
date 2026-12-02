// Symbolic Norm Manifestation in Graded Fock Spaces (klimax::fock, ADR 0193):
// Models natural language, statutory articulation, and order-sensitive vs. order-invariant
// symbolic norms as states in a truncated graded Fock space:
//   F(H_1) = \bigoplus_{n=0}^{N_max} H_1^{\otimes n}   (FreeNonCommutative)
//   F_+(H_1) = \bigoplus_{n=0}^{N_max} Sym^n(H_1)      (SymmetricBosonic)
//
// Features:
//   (A) Graded Fock space construction, canonical basis tables & lookup maps, vacuum silence
//       weight, sector-weight decomposition, expected symbolic complexity <N>, Shannon entropy.
//   (B) Exact creation a^+(u) and annihilation a(u) = (a^+(u))^+ articulation operators
//       satisfying the exact Cuntz-Toeplitz relation (Free) or Bosonic CCR (Symmetric).
//   (C) Symbolic quotienting and linguistic information-loss operators: degree truncation
//       Q_{<= K} and second-quantized vocabulary-coarsening projection Gamma(P_V).
//   (D) Relational-to-manifestational crystallization functor mapping relational order
//       parameters, binary clause couplings, articulation strength, and optional center bias
//       into normalized Fock states, plus norm-compatibility and commutator-clash diagnostics.
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace klimax::fock {

inline constexpr int kMaxFockDim = 4096;

enum class FockStatistics {
  FreeNonCommutative,
  SymmetricBosonic,
};

struct FockSpace {
  int vocab_dim = 0;
  int max_degree = 0;
  FockStatistics stats = FockStatistics::FreeNonCommutative;
  int total_dim = 0;

  // Sector n spans [sector_offsets[n], sector_offsets[n + 1]) with size sector_dims[n].
  std::vector<int> sector_offsets;
  std::vector<int> sector_dims;

  // Canonical basis representation for each index in [0, total_dim):
  // - FreeNonCommutative: exact ordered word (i_0, ..., i_{n-1}) in {0, ..., d-1}^n.
  // - SymmetricBosonic:   canonical non-decreasing multiset (i_0 <= ... <= i_{n-1}),
  //                       bijective with occupation vectors (k_0, ..., k_{d-1}).
  std::vector<std::vector<int>> basis_words;
  std::vector<int> basis_degrees;
  std::map<std::vector<int>, int> word_to_index;
};

struct FockState {
  std::vector<double> amps;
};

struct AlgebraIdentityReport {
  double max_adjoint_residual = 0.0;
  double max_relation_residual = 0.0;
  double creation_commutator_norm = 0.0;
  double vacuum_annihilation_norm = 0.0;
  bool identities_hold = false;
};

struct QuotientReport {
  FockState quotiented_state;
  double retained_norm_sq = 0.0;
  double quotient_distortion = 0.0;
  double complexity_before = 0.0;
  double complexity_after = 0.0;
  double entropy_before = 0.0;
  double entropy_after = 0.0;
  double fidelity_to_original = 0.0;
};

struct RelationalSignature {
  std::vector<double> order_param;
  std::vector<std::vector<double>> coupling;
  double articulation_strength = 1.0;
  std::vector<double> center_bias;
};

struct NormComparisonReport {
  double overlap_fidelity = 0.0;
  double trace_distance = 0.0;
  double commutator_clash_norm = 0.0;
  double vacuum_silence_a = 0.0;
  double vacuum_silence_b = 0.0;
  double complexity_a = 0.0;
  double complexity_b = 0.0;
  bool compatible_manifestations = false;
};

namespace detail {

inline void validate_finite(double x, std::string_view name, std::string_view ctx) {
  if (!std::isfinite(x)) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) + " must be finite");
  }
}

inline void validate_vector(const std::vector<double>& v, int expected_dim,
                            std::string_view name, std::string_view ctx) {
  if (static_cast<int>(v.size()) != expected_dim) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) +
                                " dimension mismatch");
  }
  for (double x : v) {
    if (!std::isfinite(x)) {
      throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) +
                                  " contains non-finite entry");
    }
  }
}

inline void validate_matrix(const std::vector<std::vector<double>>& m, int expected_dim,
                            std::string_view name, std::string_view ctx) {
  if (static_cast<int>(m.size()) != expected_dim) {
    throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) +
                                " row count mismatch");
  }
  for (const auto& row : m) {
    if (static_cast<int>(row.size()) != expected_dim) {
      throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) +
                                  " column count mismatch");
    }
    for (double x : row) {
      if (!std::isfinite(x)) {
        throw std::invalid_argument(std::string(ctx) + ": " + std::string(name) +
                                    " contains non-finite entry");
      }
    }
  }
}

inline void validate_space(const FockSpace& space, std::string_view ctx) {
  if (space.vocab_dim < 1 || space.vocab_dim > kMaxFockDim || space.max_degree < 0 ||
      space.total_dim < 1 || space.total_dim > kMaxFockDim) {
    throw std::invalid_argument(std::string(ctx) + ": invalid FockSpace metadata");
  }
  if (static_cast<int>(space.sector_dims.size()) != space.max_degree + 1 ||
      static_cast<int>(space.sector_offsets.size()) != space.max_degree + 2 ||
      static_cast<int>(space.basis_words.size()) != space.total_dim ||
      static_cast<int>(space.basis_degrees.size()) != space.total_dim ||
      space.sector_offsets.back() != space.total_dim) {
    throw std::invalid_argument(std::string(ctx) + ": corrupted FockSpace tables");
  }
}

inline void validate_state(const FockSpace& space, const FockState& state, std::string_view ctx) {
  validate_space(space, ctx);
  if (static_cast<int>(state.amps.size()) != space.total_dim) {
    throw std::invalid_argument(std::string(ctx) + ": FockState dimension does not match FockSpace");
  }
  for (double a : state.amps) {
    if (!std::isfinite(a)) {
      throw std::invalid_argument(std::string(ctx) + ": FockState contains non-finite amplitude");
    }
  }
}

inline void validate_same_state_size(const FockState& a, const FockState& b, std::string_view ctx) {
  if (a.amps.size() != b.amps.size()) {
    throw std::invalid_argument(std::string(ctx) + ": FockState dimensions do not match");
  }
  for (double x : a.amps) {
    if (!std::isfinite(x)) {
      throw std::invalid_argument(std::string(ctx) + ": first state contains non-finite amplitude");
    }
  }
  for (double x : b.amps) {
    if (!std::isfinite(x)) {
      throw std::invalid_argument(std::string(ctx) + ": second state contains non-finite amplitude");
    }
  }
}

inline void generate_nondecreasing(int vocab_dim, int remaining, int start_sym,
                                   std::vector<int>& cur,
                                   std::vector<std::vector<int>>& out) {
  if (remaining == 0) {
    out.push_back(cur);
    return;
  }
  for (int sym = start_sym; sym < vocab_dim; ++sym) {
    cur.push_back(sym);
    generate_nondecreasing(vocab_dim, remaining - 1, sym, cur, out);
    cur.pop_back();
  }
}

inline int count_in_sorted(const std::vector<int>& sorted_word, int sym) {
  const auto range = std::equal_range(sorted_word.begin(), sorted_word.end(), sym);
  return static_cast<int>(range.second - range.first);
}

inline std::vector<int> insert_sorted(const std::vector<int>& sorted_word, int sym) {
  std::vector<int> out;
  out.reserve(sorted_word.size() + 1);
  const auto it = std::lower_bound(sorted_word.begin(), sorted_word.end(), sym);
  out.insert(out.end(), sorted_word.begin(), it);
  out.push_back(sym);
  out.insert(out.end(), it, sorted_word.end());
  return out;
}

}  // namespace detail

// ============================================================================
// (A) Graded Symbolic Fock Space Basis & States
// ============================================================================

inline FockSpace make_fock_space(int vocab_dim, int max_degree,
                                 FockStatistics stats = FockStatistics::FreeNonCommutative) {
  if (vocab_dim < 1 || vocab_dim > kMaxFockDim) {
    throw std::invalid_argument("klimax::fock::make_fock_space: vocab_dim must lie in [1, " +
                                std::to_string(kMaxFockDim) + "]");
  }
  if (max_degree < 0) {
    throw std::invalid_argument("klimax::fock::make_fock_space: max_degree must be >= 0");
  }

  std::vector<int> s_dims(static_cast<std::size_t>(max_degree + 1), 0);
  std::vector<int> s_offsets(static_cast<std::size_t>(max_degree + 2), 0);
  s_dims[0] = 1;
  s_offsets[0] = 0;

  std::uint64_t total = 1ULL;
  std::uint64_t cur_dim = 1ULL;

  for (int n = 1; n <= max_degree; ++n) {
    if (stats == FockStatistics::FreeNonCommutative) {
      const std::uint64_t d_u64 = static_cast<std::uint64_t>(vocab_dim);
      if (cur_dim > static_cast<std::uint64_t>(kMaxFockDim) / d_u64) {
        throw std::invalid_argument(
            "klimax::fock::make_fock_space: FreeNonCommutative Fock dimension exceeds " +
            std::to_string(kMaxFockDim));
      }
      cur_dim *= d_u64;
    } else {
      std::uint64_t num =
          static_cast<std::uint64_t>(vocab_dim) + static_cast<std::uint64_t>(n) - 1ULL;
      std::uint64_t den = static_cast<std::uint64_t>(n);
      const std::uint64_t g = std::gcd(num, den);
      num /= g;
      den /= g;
      const std::uint64_t reduced_prev = cur_dim / den;
      if (reduced_prev > static_cast<std::uint64_t>(kMaxFockDim) / num) {
        throw std::invalid_argument(
            "klimax::fock::make_fock_space: SymmetricBosonic Fock dimension exceeds " +
            std::to_string(kMaxFockDim));
      }
      cur_dim = reduced_prev * num;
    }

    if (total > static_cast<std::uint64_t>(kMaxFockDim) - cur_dim) {
      throw std::invalid_argument("klimax::fock::make_fock_space: total Fock dimension exceeds " +
                                  std::to_string(kMaxFockDim));
    }
    s_offsets[static_cast<std::size_t>(n)] = static_cast<int>(total);
    s_dims[static_cast<std::size_t>(n)] = static_cast<int>(cur_dim);
    total += cur_dim;
  }
  s_offsets[static_cast<std::size_t>(max_degree + 1)] = static_cast<int>(total);

  FockSpace space;
  space.vocab_dim = vocab_dim;
  space.max_degree = max_degree;
  space.stats = stats;
  space.total_dim = static_cast<int>(total);
  space.sector_dims = std::move(s_dims);
  space.sector_offsets = std::move(s_offsets);
  space.basis_words.reserve(static_cast<std::size_t>(space.total_dim));
  space.basis_degrees.reserve(static_cast<std::size_t>(space.total_dim));

  // Vacuum sector (degree 0) at index 0.
  space.basis_words.emplace_back();
  space.basis_degrees.push_back(0);
  space.word_to_index.emplace(std::vector<int>{}, 0);

  if (stats == FockStatistics::FreeNonCommutative) {
    for (int n = 1; n <= max_degree; ++n) {
      const int prev_begin = space.sector_offsets[static_cast<std::size_t>(n - 1)];
      const int prev_end = space.sector_offsets[static_cast<std::size_t>(n)];
      for (int sym = 0; sym < vocab_dim; ++sym) {
        for (int p = prev_begin; p < prev_end; ++p) {
          std::vector<int> word;
          word.reserve(static_cast<std::size_t>(n));
          word.push_back(sym);
          const auto& suffix = space.basis_words[static_cast<std::size_t>(p)];
          word.insert(word.end(), suffix.begin(), suffix.end());
          const int idx = static_cast<int>(space.basis_words.size());
          space.word_to_index.emplace(word, idx);
          space.basis_words.push_back(std::move(word));
          space.basis_degrees.push_back(n);
        }
      }
    }
  } else {
    std::vector<int> cur;
    for (int n = 1; n <= max_degree; ++n) {
      cur.clear();
      cur.reserve(static_cast<std::size_t>(n));
      std::vector<std::vector<int>> sector_words;
      sector_words.reserve(static_cast<std::size_t>(space.sector_dims[static_cast<std::size_t>(n)]));
      detail::generate_nondecreasing(vocab_dim, n, 0, cur, sector_words);
      for (auto& w : sector_words) {
        const int idx = static_cast<int>(space.basis_words.size());
        space.word_to_index.emplace(w, idx);
        space.basis_words.push_back(std::move(w));
        space.basis_degrees.push_back(n);
      }
    }
  }

  return space;
}

inline std::vector<int> occupation_of(const FockSpace& space, int basis_idx) {
  detail::validate_space(space, "klimax::fock::occupation_of");
  if (basis_idx < 0 || basis_idx >= space.total_dim) {
    throw std::invalid_argument("klimax::fock::occupation_of: basis_idx out of range");
  }
  std::vector<int> occ(static_cast<std::size_t>(space.vocab_dim), 0);
  for (int sym : space.basis_words[static_cast<std::size_t>(basis_idx)]) {
    occ[static_cast<std::size_t>(sym)] += 1;
  }
  return occ;
}

inline int lookup_word(const FockSpace& space, const std::vector<int>& word) {
  detail::validate_space(space, "klimax::fock::lookup_word");
  if (static_cast<int>(word.size()) > space.max_degree) {
    return -1;
  }
  for (int sym : word) {
    if (sym < 0 || sym >= space.vocab_dim) {
      return -1;
    }
  }
  if (space.stats == FockStatistics::SymmetricBosonic) {
    std::vector<int> sorted = word;
    std::sort(sorted.begin(), sorted.end());
    const auto it = space.word_to_index.find(sorted);
    return it == space.word_to_index.end() ? -1 : it->second;
  }
  const auto it = space.word_to_index.find(word);
  return it == space.word_to_index.end() ? -1 : it->second;
}

inline int lookup_occupation(const FockSpace& space, const std::vector<int>& occ) {
  detail::validate_space(space, "klimax::fock::lookup_occupation");
  if (space.stats != FockStatistics::SymmetricBosonic) {
    throw std::invalid_argument(
        "klimax::fock::lookup_occupation: only defined for SymmetricBosonic spaces");
  }
  if (static_cast<int>(occ.size()) != space.vocab_dim) {
    throw std::invalid_argument("klimax::fock::lookup_occupation: occupation dimension mismatch");
  }
  int total_occ = 0;
  for (int k : occ) {
    if (k < 0) {
      return -1;
    }
    if (total_occ > space.max_degree - k) {
      return -1;
    }
    total_occ += k;
  }
  std::vector<int> word;
  word.reserve(static_cast<std::size_t>(total_occ));
  for (int sym = 0; sym < space.vocab_dim; ++sym) {
    for (int c = 0; c < occ[static_cast<std::size_t>(sym)]; ++c) {
      word.push_back(sym);
    }
  }
  const auto it = space.word_to_index.find(word);
  return it == space.word_to_index.end() ? -1 : it->second;
}

inline FockState zero_state(const FockSpace& space) {
  detail::validate_space(space, "klimax::fock::zero_state");
  return FockState{std::vector<double>(static_cast<std::size_t>(space.total_dim), 0.0)};
}

inline FockState vacuum(const FockSpace& space) {
  FockState s = zero_state(space);
  s.amps[0] = 1.0;
  return s;
}

inline FockState basis_state(const FockSpace& space, int basis_idx) {
  detail::validate_space(space, "klimax::fock::basis_state");
  if (basis_idx < 0 || basis_idx >= space.total_dim) {
    throw std::invalid_argument("klimax::fock::basis_state: basis_idx out of range");
  }
  FockState s = zero_state(space);
  s.amps[static_cast<std::size_t>(basis_idx)] = 1.0;
  return s;
}

inline FockState add(const FockState& a, const FockState& b) {
  detail::validate_same_state_size(a, b, "klimax::fock::add");
  FockState out;
  out.amps.resize(a.amps.size());
  for (std::size_t i = 0; i < a.amps.size(); ++i) {
    out.amps[i] = a.amps[i] + b.amps[i];
  }
  return out;
}

inline FockState sub(const FockState& a, const FockState& b) {
  detail::validate_same_state_size(a, b, "klimax::fock::sub");
  FockState out;
  out.amps.resize(a.amps.size());
  for (std::size_t i = 0; i < a.amps.size(); ++i) {
    out.amps[i] = a.amps[i] - b.amps[i];
  }
  return out;
}

inline FockState scale(const FockState& a, double c) {
  detail::validate_finite(c, "scalar", "klimax::fock::scale");
  FockState out;
  out.amps.resize(a.amps.size());
  for (std::size_t i = 0; i < a.amps.size(); ++i) {
    detail::validate_finite(a.amps[i], "amplitude", "klimax::fock::scale");
    out.amps[i] = c * a.amps[i];
  }
  return out;
}

inline double inner_product(const FockState& a, const FockState& b) {
  detail::validate_same_state_size(a, b, "klimax::fock::inner_product");
  double sum = 0.0;
  for (std::size_t i = 0; i < a.amps.size(); ++i) {
    sum += a.amps[i] * b.amps[i];
  }
  return sum;
}

inline double norm_sq(const FockState& state) {
  double sum = 0.0;
  for (double x : state.amps) {
    if (!std::isfinite(x)) {
      throw std::invalid_argument("klimax::fock::norm_sq: non-finite amplitude");
    }
    sum += x * x;
  }
  return sum;
}

inline double norm(const FockState& state) { return std::sqrt(norm_sq(state)); }

inline FockState normalize(const FockState& state) {
  const double n = norm(state);
  FockState out;
  out.amps.assign(state.amps.size(), 0.0);
  if (n <= 0.0) {
    return out;
  }
  const double inv_n = 1.0 / n;
  for (std::size_t i = 0; i < state.amps.size(); ++i) {
    out.amps[i] = state.amps[i] * inv_n;
  }
  return out;
}

inline std::vector<double> sector_weights(const FockSpace& space, const FockState& state) {
  detail::validate_state(space, state, "klimax::fock::sector_weights");
  std::vector<double> weights(static_cast<std::size_t>(space.max_degree + 1), 0.0);
  for (int n = 0; n <= space.max_degree; ++n) {
    const int begin = space.sector_offsets[static_cast<std::size_t>(n)];
    const int end = space.sector_offsets[static_cast<std::size_t>(n + 1)];
    double w = 0.0;
    for (int i = begin; i < end; ++i) {
      const double a = state.amps[static_cast<std::size_t>(i)];
      w += a * a;
    }
    weights[static_cast<std::size_t>(n)] = w;
  }
  return weights;
}

inline double vacuum_silence_weight(const FockSpace& space, const FockState& state) {
  detail::validate_state(space, state, "klimax::fock::vacuum_silence_weight");
  return state.amps[0] * state.amps[0];
}

inline FockState apply_number_operator(const FockSpace& space, const FockState& state) {
  detail::validate_state(space, state, "klimax::fock::apply_number_operator");
  FockState out = zero_state(space);
  for (int n = 1; n <= space.max_degree; ++n) {
    const int begin = space.sector_offsets[static_cast<std::size_t>(n)];
    const int end = space.sector_offsets[static_cast<std::size_t>(n + 1)];
    const double dn = static_cast<double>(n);
    for (int i = begin; i < end; ++i) {
      out.amps[static_cast<std::size_t>(i)] = dn * state.amps[static_cast<std::size_t>(i)];
    }
  }
  return out;
}

inline FockState apply_sector_projector(const FockSpace& space, const FockState& state,
                                        int degree) {
  detail::validate_state(space, state, "klimax::fock::apply_sector_projector");
  FockState out = zero_state(space);
  if (degree < 0 || degree > space.max_degree) {
    return out;
  }
  const int begin = space.sector_offsets[static_cast<std::size_t>(degree)];
  const int end = space.sector_offsets[static_cast<std::size_t>(degree + 1)];
  for (int i = begin; i < end; ++i) {
    out.amps[static_cast<std::size_t>(i)] = state.amps[static_cast<std::size_t>(i)];
  }
  return out;
}

inline double expected_complexity(const FockSpace& space, const FockState& state) {
  const std::vector<double> w = sector_weights(space, state);
  double total_w = 0.0;
  double weighted = 0.0;
  for (int n = 0; n <= space.max_degree; ++n) {
    const double wn = w[static_cast<std::size_t>(n)];
    total_w += wn;
    weighted += static_cast<double>(n) * wn;
  }
  if (total_w <= 0.0) {
    return 0.0;
  }
  return weighted / total_w;
}

inline double shannon_entropy(const FockState& state) {
  const double total_w = norm_sq(state);
  if (total_w <= 0.0) {
    return 0.0;
  }
  const double inv_total = 1.0 / total_w;
  double h = 0.0;
  for (double a : state.amps) {
    const double p = (a * a) * inv_total;
    if (p > 0.0) {
      h -= p * std::log(p);
    }
  }
  return h < 0.0 ? 0.0 : h;
}

inline std::vector<double> single_particle_component(const FockSpace& space,
                                                     const FockState& state) {
  detail::validate_state(space, state, "klimax::fock::single_particle_component");
  std::vector<double> u(static_cast<std::size_t>(space.vocab_dim), 0.0);
  if (space.max_degree < 1) {
    return u;
  }
  const int off = space.sector_offsets[1];
  for (int i = 0; i < space.vocab_dim; ++i) {
    u[static_cast<std::size_t>(i)] = state.amps[static_cast<std::size_t>(off + i)];
  }
  return u;
}

// ============================================================================
// (B) Exact Creation a^+(u) and Annihilation a(u) Articulation Operators
// ============================================================================

inline FockState apply_create(const FockSpace& space, const FockState& state,
                              const std::vector<double>& u) {
  detail::validate_state(space, state, "klimax::fock::apply_create");
  detail::validate_vector(u, space.vocab_dim, "u", "klimax::fock::apply_create");

  FockState out = zero_state(space);
  if (space.max_degree == 0) {
    return out;
  }

  if (space.stats == FockStatistics::FreeNonCommutative) {
    for (int n = 0; n < space.max_degree; ++n) {
      const int src_begin = space.sector_offsets[static_cast<std::size_t>(n)];
      const int src_dim = space.sector_dims[static_cast<std::size_t>(n)];
      const int dst_begin = space.sector_offsets[static_cast<std::size_t>(n + 1)];
      for (int s = 0; s < space.vocab_dim; ++s) {
        const double us = u[static_cast<std::size_t>(s)];
        if (us == 0.0) {
          continue;
        }
        const int dst_block = dst_begin + s * src_dim;
        for (int r = 0; r < src_dim; ++r) {
          out.amps[static_cast<std::size_t>(dst_block + r)] +=
              us * state.amps[static_cast<std::size_t>(src_begin + r)];
        }
      }
    }
  } else {
    for (int n = 0; n < space.max_degree; ++n) {
      const int begin = space.sector_offsets[static_cast<std::size_t>(n)];
      const int end = space.sector_offsets[static_cast<std::size_t>(n + 1)];
      for (int idx = begin; idx < end; ++idx) {
        const double amp = state.amps[static_cast<std::size_t>(idx)];
        if (amp == 0.0) {
          continue;
        }
        const auto& word = space.basis_words[static_cast<std::size_t>(idx)];
        for (int s = 0; s < space.vocab_dim; ++s) {
          const double us = u[static_cast<std::size_t>(s)];
          if (us == 0.0) {
            continue;
          }
          const int k_s = detail::count_in_sorted(word, s);
          const std::vector<int> next_word = detail::insert_sorted(word, s);
          const int target = space.word_to_index.at(next_word);
          out.amps[static_cast<std::size_t>(target)] +=
              amp * us * std::sqrt(static_cast<double>(k_s + 1));
        }
      }
    }
  }

  return out;
}

inline FockState apply_annihilate(const FockSpace& space, const FockState& state,
                                  const std::vector<double>& u) {
  detail::validate_state(space, state, "klimax::fock::apply_annihilate");
  detail::validate_vector(u, space.vocab_dim, "u", "klimax::fock::apply_annihilate");

  FockState out = zero_state(space);
  if (space.max_degree == 0) {
    return out;
  }

  if (space.stats == FockStatistics::FreeNonCommutative) {
    for (int n = 1; n <= space.max_degree; ++n) {
      const int src_begin = space.sector_offsets[static_cast<std::size_t>(n)];
      const int dst_begin = space.sector_offsets[static_cast<std::size_t>(n - 1)];
      const int dst_dim = space.sector_dims[static_cast<std::size_t>(n - 1)];
      for (int s = 0; s < space.vocab_dim; ++s) {
        const double us = u[static_cast<std::size_t>(s)];
        if (us == 0.0) {
          continue;
        }
        const int src_block = src_begin + s * dst_dim;
        for (int r = 0; r < dst_dim; ++r) {
          out.amps[static_cast<std::size_t>(dst_begin + r)] +=
              us * state.amps[static_cast<std::size_t>(src_block + r)];
        }
      }
    }
  } else {
    std::vector<int> prev_word;
    for (int n = 1; n <= space.max_degree; ++n) {
      const int begin = space.sector_offsets[static_cast<std::size_t>(n)];
      const int end = space.sector_offsets[static_cast<std::size_t>(n + 1)];
      for (int idx = begin; idx < end; ++idx) {
        const double amp = state.amps[static_cast<std::size_t>(idx)];
        if (amp == 0.0) {
          continue;
        }
        const auto& word = space.basis_words[static_cast<std::size_t>(idx)];
        const int wlen = static_cast<int>(word.size());
        int pos = 0;
        while (pos < wlen) {
          const int sym = word[static_cast<std::size_t>(pos)];
          int run_end = pos + 1;
          while (run_end < wlen && word[static_cast<std::size_t>(run_end)] == sym) {
            ++run_end;
          }
          const int k_s = run_end - pos;
          const double us = u[static_cast<std::size_t>(sym)];
          if (us != 0.0) {
            prev_word.clear();
            prev_word.reserve(static_cast<std::size_t>(wlen - 1));
            for (int t = 0; t < wlen; ++t) {
              if (t != pos) {
                prev_word.push_back(word[static_cast<std::size_t>(t)]);
              }
            }
            const int target = space.word_to_index.at(prev_word);
            out.amps[static_cast<std::size_t>(target)] +=
                amp * us * std::sqrt(static_cast<double>(k_s));
          }
          pos = run_end;
        }
      }
    }
  }

  return out;
}

inline FockState single_particle_state(const FockSpace& space, const std::vector<double>& u) {
  return apply_create(space, vacuum(space), u);
}

inline AlgebraIdentityReport verify_algebra_identities(const FockSpace& space,
                                                       const std::vector<double>& u,
                                                       const std::vector<double>& v,
                                                       double tol = 1e-12) {
  detail::validate_space(space, "klimax::fock::verify_algebra_identities");
  detail::validate_vector(u, space.vocab_dim, "u", "klimax::fock::verify_algebra_identities");
  detail::validate_vector(v, space.vocab_dim, "v", "klimax::fock::verify_algebra_identities");
  detail::validate_finite(tol, "tol", "klimax::fock::verify_algebra_identities");
  if (tol <= 0.0) {
    throw std::invalid_argument("klimax::fock::verify_algebra_identities: tol must be > 0");
  }

  AlgebraIdentityReport rep;
  const FockState vac = vacuum(space);

  // Vacuum annihilation check: a(u)|0> = 0, a(v)|0> = 0.
  rep.vacuum_annihilation_norm =
      std::max(norm(apply_annihilate(space, vac, u)), norm(apply_annihilate(space, vac, v)));

  // Creation commutator norm on vacuum: ||[a^+(u), a^+(v)]|0>||.
  const FockState uv = apply_create(space, apply_create(space, vac, v), u);
  const FockState vu = apply_create(space, apply_create(space, vac, u), v);
  rep.creation_commutator_norm = norm(sub(uv, vu));

  // Inner product <u, v>.
  double uv_dot = 0.0;
  for (int i = 0; i < space.vocab_dim; ++i) {
    uv_dot += u[static_cast<std::size_t>(i)] * v[static_cast<std::size_t>(i)];
  }

  // Adjointness & Toeplitz/CCR verification.
  const auto check_adjoint_pair = [&](const FockState& phi, const FockState& psi,
                                      const std::vector<double>& vec) {
    const double lhs = inner_product(phi, apply_create(space, psi, vec));
    const double rhs = inner_product(apply_annihilate(space, phi, vec), psi);
    rep.max_adjoint_residual = std::max(rep.max_adjoint_residual, std::fabs(lhs - rhs));
  };

  const auto check_relation_state = [&](const FockState& psi) {
    const FockState a_adag = apply_annihilate(space, apply_create(space, psi, v), u);
    const FockState expected = scale(psi, uv_dot);
    if (space.stats == FockStatistics::FreeNonCommutative) {
      // Exact Cuntz-Toeplitz: a(u) a^+(v) |psi> = <u, v> |psi> for deg(psi) < N_max.
      rep.max_relation_residual =
          std::max(rep.max_relation_residual, norm(sub(a_adag, expected)));
    } else {
      // Exact Bosonic CCR: [a(u), a^+(v)] |psi> = <u, v> |psi> for deg(psi) < N_max.
      const FockState adag_a = apply_create(space, apply_annihilate(space, psi, u), v);
      const FockState comm = sub(a_adag, adag_a);
      rep.max_relation_residual = std::max(rep.max_relation_residual, norm(sub(comm, expected)));
    }
  };

  const int low_deg_limit =
      space.max_degree > 0 ? space.sector_offsets[static_cast<std::size_t>(space.max_degree)] : 0;

  if (space.total_dim <= 256) {
    // Exhaustive check across every single basis element.
    std::vector<FockState> adag_u(static_cast<std::size_t>(space.total_dim));
    std::vector<FockState> ann_u(static_cast<std::size_t>(space.total_dim));
    std::vector<FockState> adag_v(static_cast<std::size_t>(space.total_dim));
    std::vector<FockState> ann_v(static_cast<std::size_t>(space.total_dim));
    for (int j = 0; j < space.total_dim; ++j) {
      const FockState ej = basis_state(space, j);
      adag_u[static_cast<std::size_t>(j)] = apply_create(space, ej, u);
      ann_u[static_cast<std::size_t>(j)] = apply_annihilate(space, ej, u);
      adag_v[static_cast<std::size_t>(j)] = apply_create(space, ej, v);
      ann_v[static_cast<std::size_t>(j)] = apply_annihilate(space, ej, v);
      if (j < low_deg_limit) {
        check_relation_state(ej);
      }
    }
    for (int i = 0; i < space.total_dim; ++i) {
      for (int j = 0; j < space.total_dim; ++j) {
        const double r_u = std::fabs(adag_u[static_cast<std::size_t>(j)]
                                         .amps[static_cast<std::size_t>(i)] -
                                     ann_u[static_cast<std::size_t>(i)]
                                         .amps[static_cast<std::size_t>(j)]);
        const double r_v = std::fabs(adag_v[static_cast<std::size_t>(j)]
                                         .amps[static_cast<std::size_t>(i)] -
                                     ann_v[static_cast<std::size_t>(i)]
                                         .amps[static_cast<std::size_t>(j)]);
        rep.max_adjoint_residual = std::max(rep.max_adjoint_residual, std::max(r_u, r_v));
      }
    }
  } else {
    // Deterministic full-support dense probes covering every coordinate & sector.
    constexpr int kNumProbes = 12;
    for (int p = 0; p < kNumProbes; ++p) {
      FockState phi = zero_state(space);
      FockState psi = zero_state(space);
      FockState low_psi = zero_state(space);
      for (int idx = 0; idx < space.total_dim; ++idx) {
        const double a1 = std::sin(0.37 * static_cast<double>((idx + 1) * (p + 1)));
        const double a2 = std::cos(0.53 * static_cast<double>((idx + 2) * (p + 3)));
        phi.amps[static_cast<std::size_t>(idx)] = a1;
        psi.amps[static_cast<std::size_t>(idx)] = a2;
        if (idx < low_deg_limit) {
          low_psi.amps[static_cast<std::size_t>(idx)] = a2;
        }
      }
      phi = normalize(phi);
      psi = normalize(psi);
      check_adjoint_pair(phi, psi, u);
      check_adjoint_pair(phi, psi, v);
      if (low_deg_limit > 0) {
        check_relation_state(normalize(low_psi));
      }
    }
  }

  // Always add one dense deterministic multi-degree probe for both checks.
  {
    FockState phi = zero_state(space);
    FockState psi = zero_state(space);
    FockState low_psi = zero_state(space);
    for (int idx = 0; idx < space.total_dim; ++idx) {
      phi.amps[static_cast<std::size_t>(idx)] =
          std::sin(0.71 * static_cast<double>(idx + 1)) + 0.15;
      psi.amps[static_cast<std::size_t>(idx)] =
          std::cos(0.43 * static_cast<double>(idx + 2)) - 0.10;
      if (idx < low_deg_limit) {
        low_psi.amps[static_cast<std::size_t>(idx)] = psi.amps[static_cast<std::size_t>(idx)];
      }
    }
    phi = normalize(phi);
    psi = normalize(psi);
    check_adjoint_pair(phi, psi, u);
    check_adjoint_pair(phi, psi, v);
    if (low_deg_limit > 0) {
      check_relation_state(normalize(low_psi));
    }
  }

  const bool comm_ok = (space.stats == FockStatistics::FreeNonCommutative)
                           ? true
                           : (rep.creation_commutator_norm <= tol);
  rep.identities_hold = (rep.max_adjoint_residual <= tol) &&
                        (rep.max_relation_residual <= tol) &&
                        (rep.vacuum_annihilation_norm <= tol) && comm_ok;
  return rep;
}

// ============================================================================
// (C) Symbolic Quotienting & Linguistic Information-Loss Operators
// ============================================================================

inline std::vector<std::vector<double>> make_subspace_projector(
    int vocab_dim, const std::vector<std::vector<double>>& subspace_basis,
    double rank_tol = 1e-12) {
  if (vocab_dim < 1 || vocab_dim > kMaxFockDim) {
    throw std::invalid_argument("klimax::fock::make_subspace_projector: invalid vocab_dim");
  }
  detail::validate_finite(rank_tol, "rank_tol", "klimax::fock::make_subspace_projector");
  if (rank_tol <= 0.0) {
    throw std::invalid_argument("klimax::fock::make_subspace_projector: rank_tol must be > 0");
  }

  // Modified Gram-Schmidt with full re-orthogonalization.
  std::vector<std::vector<double>> ortho;
  for (const auto& raw_v : subspace_basis) {
    detail::validate_vector(raw_v, vocab_dim, "basis_vector",
                            "klimax::fock::make_subspace_projector");
    std::vector<double> w = raw_v;
    for (int pass = 0; pass < 2; ++pass) {
      for (const auto& q : ortho) {
        double dot = 0.0;
        for (int i = 0; i < vocab_dim; ++i) {
          dot += q[static_cast<std::size_t>(i)] * w[static_cast<std::size_t>(i)];
        }
        for (int i = 0; i < vocab_dim; ++i) {
          w[static_cast<std::size_t>(i)] -= dot * q[static_cast<std::size_t>(i)];
        }
      }
    }
    double nsq = 0.0;
    for (double x : w) {
      nsq += x * x;
    }
    const double wn = std::sqrt(nsq);
    if (wn > rank_tol) {
      for (double& x : w) {
        x /= wn;
      }
      ortho.push_back(std::move(w));
      if (static_cast<int>(ortho.size()) == vocab_dim) {
        break;
      }
    }
  }

  std::vector<std::vector<double>> proj(
      static_cast<std::size_t>(vocab_dim),
      std::vector<double>(static_cast<std::size_t>(vocab_dim), 0.0));
  for (const auto& q : ortho) {
    for (int i = 0; i < vocab_dim; ++i) {
      for (int j = 0; j < vocab_dim; ++j) {
        proj[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] +=
            q[static_cast<std::size_t>(i)] * q[static_cast<std::size_t>(j)];
      }
    }
  }
  return proj;
}

// Second quantization Gamma(A) = \bigoplus_{n=0}^{N_max} A^{\otimes n} on F(H_1) or F_+(H_1).
inline FockState apply_second_quantization(const FockSpace& space, const FockState& state,
                                           const std::vector<std::vector<double>>& op) {
  detail::validate_state(space, state, "klimax::fock::apply_second_quantization");
  detail::validate_matrix(op, space.vocab_dim, "op", "klimax::fock::apply_second_quantization");

  FockState out = zero_state(space);
  out.amps[0] = state.amps[0];
  if (space.max_degree == 0) {
    return out;
  }

  const int d = space.vocab_dim;

  if (space.stats == FockStatistics::FreeNonCommutative) {
    for (int n = 1; n <= space.max_degree; ++n) {
      const int off = space.sector_offsets[static_cast<std::size_t>(n)];
      const int sdim = space.sector_dims[static_cast<std::size_t>(n)];
      std::vector<double> cur(state.amps.begin() + off, state.amps.begin() + off + sdim);
      std::vector<double> nxt(static_cast<std::size_t>(sdim), 0.0);

      // Mode-by-mode tensor contraction along each position t = 0 .. n-1.
      int stride = 1;
      for (int t = n - 1; t >= 0; --t) {
        std::fill(nxt.begin(), nxt.end(), 0.0);
        const int block = d * stride;
        const int num_prefix = sdim / block;
        for (int pref = 0; pref < num_prefix; ++pref) {
          const int base = pref * block;
          for (int suf = 0; suf < stride; ++suf) {
            for (int j = 0; j < d; ++j) {
              double acc = 0.0;
              for (int i = 0; i < d; ++i) {
                acc += op[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] *
                       cur[static_cast<std::size_t>(base + i * stride + suf)];
              }
              nxt[static_cast<std::size_t>(base + j * stride + suf)] = acc;
            }
          }
        }
        cur.swap(nxt);
        stride *= d;
      }

      for (int r = 0; r < sdim; ++r) {
        out.amps[static_cast<std::size_t>(off + r)] = cur[static_cast<std::size_t>(r)];
      }
    }
  } else {
    // Exact SymmetricBosonic functorial lift via Gamma(A)|k> = (1/sqrt(k_s)) a^+(A e_s) Gamma(A)|k - e_s>.
    struct BosonEdge {
      int target_local = 0;
      double factor = 0.0;
    };

    std::vector<std::vector<double>> prev_images(1, std::vector<double>{1.0});
    for (int n = 1; n <= space.max_degree; ++n) {
      const int prev_dim = space.sector_dims[static_cast<std::size_t>(n - 1)];
      const int cur_dim = space.sector_dims[static_cast<std::size_t>(n)];
      const int prev_off = space.sector_offsets[static_cast<std::size_t>(n - 1)];
      const int cur_off = space.sector_offsets[static_cast<std::size_t>(n)];

      std::vector<BosonEdge> trans(static_cast<std::size_t>(prev_dim) *
                                   static_cast<std::size_t>(d));
      for (int pl = 0; pl < prev_dim; ++pl) {
        const auto& w = space.basis_words[static_cast<std::size_t>(prev_off + pl)];
        for (int i = 0; i < d; ++i) {
          const int k_i = detail::count_in_sorted(w, i);
          const std::vector<int> next_w = detail::insert_sorted(w, i);
          const int target_local = space.word_to_index.at(next_w) - cur_off;
          trans[static_cast<std::size_t>(pl) * static_cast<std::size_t>(d) +
                static_cast<std::size_t>(i)] =
              BosonEdge{target_local, std::sqrt(static_cast<double>(k_i + 1))};
        }
      }

      std::vector<std::vector<double>> cur_images;
      if (n < space.max_degree) {
        cur_images.resize(static_cast<std::size_t>(cur_dim));
      }
      std::vector<double> work(static_cast<std::size_t>(cur_dim), 0.0);
      std::vector<int> prev_w;

      for (int cl = 0; cl < cur_dim; ++cl) {
        const auto& w = space.basis_words[static_cast<std::size_t>(cur_off + cl)];
        const int s = w.back();
        int k_s = 0;
        for (int t = static_cast<int>(w.size()) - 1; t >= 0 && w[static_cast<std::size_t>(t)] == s;
             --t) {
          ++k_s;
        }
        prev_w.assign(w.begin(), w.end() - 1);
        const int pl = space.word_to_index.at(prev_w) - prev_off;
        const double inv_sqrt_ks = 1.0 / std::sqrt(static_cast<double>(k_s));

        std::fill(work.begin(), work.end(), 0.0);
        const auto& prev_vec = prev_images[static_cast<std::size_t>(pl)];
        for (int q = 0; q < prev_dim; ++q) {
          const double pv = prev_vec[static_cast<std::size_t>(q)];
          if (pv == 0.0) {
            continue;
          }
          const double scaled_pv = pv * inv_sqrt_ks;
          const std::size_t row_base = static_cast<std::size_t>(q) * static_cast<std::size_t>(d);
          for (int i = 0; i < d; ++i) {
            const double pis = op[static_cast<std::size_t>(i)][static_cast<std::size_t>(s)];
            if (pis == 0.0) {
              continue;
            }
            const BosonEdge& edge = trans[row_base + static_cast<std::size_t>(i)];
            work[static_cast<std::size_t>(edge.target_local)] += scaled_pv * pis * edge.factor;
          }
        }

        const double coeff = state.amps[static_cast<std::size_t>(cur_off + cl)];
        if (coeff != 0.0) {
          for (int j = 0; j < cur_dim; ++j) {
            out.amps[static_cast<std::size_t>(cur_off + j)] +=
                coeff * work[static_cast<std::size_t>(j)];
          }
        }
        if (n < space.max_degree) {
          cur_images[static_cast<std::size_t>(cl)] = work;
        }
      }

      if (n < space.max_degree) {
        prev_images = std::move(cur_images);
      }
    }
  }

  return out;
}

namespace detail {

inline QuotientReport build_quotient_report(const FockSpace& space, const FockState& orig_unit,
                                            const FockState& raw_projected) {
  QuotientReport rep;
  rep.complexity_before = expected_complexity(space, orig_unit);
  rep.entropy_before = shannon_entropy(orig_unit);

  const double retained = std::clamp(norm_sq(raw_projected), 0.0, 1.0);
  rep.retained_norm_sq = retained;
  rep.quotient_distortion = std::clamp(1.0 - retained, 0.0, 1.0);

  if (retained > 0.0) {
    rep.quotiented_state = normalize(raw_projected);
    rep.complexity_after = expected_complexity(space, rep.quotiented_state);
    rep.entropy_after = shannon_entropy(rep.quotiented_state);
    const double ov = inner_product(orig_unit, rep.quotiented_state);
    rep.fidelity_to_original = std::clamp(ov * ov, 0.0, 1.0);
  } else {
    rep.quotiented_state = zero_state(space);
    rep.complexity_after = 0.0;
    rep.entropy_after = 0.0;
    rep.fidelity_to_original = 0.0;
  }
  return rep;
}

}  // namespace detail

inline QuotientReport quotient_to_degree(const FockSpace& space, const FockState& state,
                                         int max_retained_degree) {
  detail::validate_state(space, state, "klimax::fock::quotient_to_degree");
  const double orig_nsq = norm_sq(state);
  if (orig_nsq <= 0.0) {
    QuotientReport rep;
    rep.quotiented_state = zero_state(space);
    return rep;
  }

  const FockState psi = normalize(state);
  FockState proj = zero_state(space);
  if (max_retained_degree >= 0) {
    const int k_eff = std::min(max_retained_degree, space.max_degree);
    const int cutoff = space.sector_offsets[static_cast<std::size_t>(k_eff + 1)];
    for (int i = 0; i < cutoff; ++i) {
      proj.amps[static_cast<std::size_t>(i)] = psi.amps[static_cast<std::size_t>(i)];
    }
  }
  return detail::build_quotient_report(space, psi, proj);
}

inline QuotientReport quotient_by_projection(const FockSpace& space, const FockState& state,
                                             const std::vector<std::vector<double>>& projector,
                                             double proj_tol = 1e-8) {
  detail::validate_state(space, state, "klimax::fock::quotient_by_projection");
  detail::validate_matrix(projector, space.vocab_dim, "projector",
                          "klimax::fock::quotient_by_projection");
  detail::validate_finite(proj_tol, "proj_tol", "klimax::fock::quotient_by_projection");
  if (proj_tol <= 0.0) {
    throw std::invalid_argument("klimax::fock::quotient_by_projection: proj_tol must be > 0");
  }

  // Verify symmetric idempotent orthogonal projector: P = P^T and P^2 = P.
  const int d = space.vocab_dim;
  for (int i = 0; i < d; ++i) {
    for (int j = 0; j < d; ++j) {
      if (std::fabs(projector[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] -
                    projector[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)]) >
          proj_tol) {
        throw std::invalid_argument(
            "klimax::fock::quotient_by_projection: projector must be symmetric");
      }
      double p2_ij = 0.0;
      for (int k = 0; k < d; ++k) {
        p2_ij += projector[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] *
                 projector[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
      }
      if (std::fabs(p2_ij - projector[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) >
          proj_tol) {
        throw std::invalid_argument(
            "klimax::fock::quotient_by_projection: projector must be idempotent (P^2 = P)");
      }
    }
  }

  const double orig_nsq = norm_sq(state);
  if (orig_nsq <= 0.0) {
    QuotientReport rep;
    rep.quotiented_state = zero_state(space);
    return rep;
  }

  const FockState psi = normalize(state);
  const FockState proj = apply_second_quantization(space, psi, projector);
  return detail::build_quotient_report(space, psi, proj);
}

inline QuotientReport quotient_by_subspace(const FockSpace& space, const FockState& state,
                                           const std::vector<std::vector<double>>& subspace_basis) {
  detail::validate_space(space, "klimax::fock::quotient_by_subspace");
  const auto proj = make_subspace_projector(space.vocab_dim, subspace_basis);
  return quotient_by_projection(space, state, proj);
}

// ============================================================================
// (D) Relational-to-Manifestational Crystallization Functor
// ============================================================================

inline FockState apply_quadratic_create(const FockSpace& space, const FockState& state,
                                        const std::vector<std::vector<double>>& coupling) {
  detail::validate_state(space, state, "klimax::fock::apply_quadratic_create");
  detail::validate_matrix(coupling, space.vocab_dim, "coupling",
                          "klimax::fock::apply_quadratic_create");

  FockState out = zero_state(space);
  if (space.max_degree < 2) {
    return out;
  }

  const int d = space.vocab_dim;
  std::vector<double> ej(static_cast<std::size_t>(d), 0.0);
  std::vector<double> col_j(static_cast<std::size_t>(d), 0.0);

  for (int j = 0; j < d; ++j) {
    bool col_nonzero = false;
    for (int i = 0; i < d; ++i) {
      const double wij = coupling[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
      col_j[static_cast<std::size_t>(i)] = wij;
      if (wij != 0.0) {
        col_nonzero = true;
      }
    }
    if (!col_nonzero) {
      continue;
    }
    ej[static_cast<std::size_t>(j)] = 1.0;
    const FockState inner = apply_create(space, state, ej);
    ej[static_cast<std::size_t>(j)] = 0.0;
    const FockState outer = apply_create(space, inner, col_j);
    out = add(out, outer);
  }
  return out;
}

inline FockState crystallize_relational_to_fock(const FockSpace& space,
                                                const RelationalSignature& sig) {
  detail::validate_space(space, "klimax::fock::crystallize_relational_to_fock");
  detail::validate_vector(sig.order_param, space.vocab_dim, "order_param",
                          "klimax::fock::crystallize_relational_to_fock");
  detail::validate_finite(sig.articulation_strength, "articulation_strength",
                          "klimax::fock::crystallize_relational_to_fock");
  if (sig.articulation_strength < 0.0) {
    throw std::invalid_argument(
        "klimax::fock::crystallize_relational_to_fock: articulation_strength must be >= 0");
  }

  std::vector<double> u_eff = sig.order_param;
  if (!sig.center_bias.empty()) {
    detail::validate_vector(sig.center_bias, space.vocab_dim, "center_bias",
                            "klimax::fock::crystallize_relational_to_fock");
    for (int i = 0; i < space.vocab_dim; ++i) {
      u_eff[static_cast<std::size_t>(i)] += sig.center_bias[static_cast<std::size_t>(i)];
    }
  }

  const bool has_coupling = !sig.coupling.empty();
  if (has_coupling) {
    detail::validate_matrix(sig.coupling, space.vocab_dim, "coupling",
                            "klimax::fock::crystallize_relational_to_fock");
  }

  if (sig.articulation_strength == 0.0 || space.max_degree == 0) {
    return vacuum(space);
  }

  // Exact truncated coherent-squeezed exponential:
  //   |Psi_raw(alpha)> = exp(alpha * a^+(u_eff) + (alpha^2 / 2) * sum_{i,j} W_{ij} a^+(e_i) a^+(e_j)) |0>.
  // Because a^+(u_eff) raises degree by +1 (weight alpha^1) and W raises degree by +2 (weight alpha^2),
  // sector n scales homogeneously by alpha^n, permitting overflow-safe scaling for arbitrarily large alpha.
  FockState term = vacuum(space);
  FockState accum = term;

  for (int m = 1; m <= space.max_degree; ++m) {
    FockState g_term = apply_create(space, term, u_eff);
    if (has_coupling && space.max_degree >= 2) {
      const FockState quad = apply_quadratic_create(space, term, sig.coupling);
      g_term = add(g_term, scale(quad, 0.5));
    }
    term = scale(g_term, 1.0 / static_cast<double>(m));
    if (norm_sq(term) == 0.0) {
      break;
    }
    accum = add(accum, term);
  }

  const double alpha = sig.articulation_strength;
  const double log_alpha = std::log(alpha);
  const std::vector<double> base_w = sector_weights(space, accum);

  // Overflow-safe sector rescaling by alpha^n.
  double max_log_amp = -std::numeric_limits<double>::infinity();
  for (int n = 0; n <= space.max_degree; ++n) {
    const double wn = base_w[static_cast<std::size_t>(n)];
    if (wn > 0.0) {
      const double la = 0.5 * std::log(wn) + static_cast<double>(n) * log_alpha;
      if (la > max_log_amp) {
        max_log_amp = la;
      }
    }
  }
  if (!std::isfinite(max_log_amp)) {
    return vacuum(space);
  }

  const bool use_direct_pow =
      (static_cast<double>(space.max_degree) * std::fabs(log_alpha) < 200.0);

  for (int n = 0; n <= space.max_degree; ++n) {
    const double wn = base_w[static_cast<std::size_t>(n)];
    if (wn <= 0.0) {
      continue;
    }
    const int begin = space.sector_offsets[static_cast<std::size_t>(n)];
    const int end = space.sector_offsets[static_cast<std::size_t>(n + 1)];
    if (use_direct_pow) {
      const double mult = std::pow(alpha, n);
      for (int i = begin; i < end; ++i) {
        accum.amps[static_cast<std::size_t>(i)] *= mult;
      }
    } else {
      const double sector_norm = std::sqrt(wn);
      const double rel_log =
          (0.5 * std::log(wn) + static_cast<double>(n) * log_alpha) - max_log_amp;
      const double weight = std::exp(rel_log);
      for (int i = begin; i < end; ++i) {
        accum.amps[static_cast<std::size_t>(i)] =
            (accum.amps[static_cast<std::size_t>(i)] / sector_norm) * weight;
      }
    }
  }

  return normalize(accum);
}

inline NormComparisonReport compare_norm_states(
    const FockSpace& space, const FockState& state_a, const FockState& state_b,
    const std::vector<double>& u_a, const std::vector<double>& u_b,
    double fidelity_threshold = 0.85, double clash_tolerance = 0.25) {
  detail::validate_state(space, state_a, "klimax::fock::compare_norm_states");
  detail::validate_state(space, state_b, "klimax::fock::compare_norm_states");
  detail::validate_vector(u_a, space.vocab_dim, "u_a", "klimax::fock::compare_norm_states");
  detail::validate_vector(u_b, space.vocab_dim, "u_b", "klimax::fock::compare_norm_states");
  detail::validate_finite(fidelity_threshold, "fidelity_threshold",
                          "klimax::fock::compare_norm_states");
  detail::validate_finite(clash_tolerance, "clash_tolerance",
                          "klimax::fock::compare_norm_states");

  NormComparisonReport rep;
  const double nsq_a = norm_sq(state_a);
  const double nsq_b = norm_sq(state_b);

  const FockState vac = vacuum(space);
  const FockState ab = apply_create(space, apply_create(space, vac, u_b), u_a);
  const FockState ba = apply_create(space, apply_create(space, vac, u_a), u_b);
  rep.commutator_clash_norm = norm(sub(ab, ba));

  if (nsq_a <= 0.0 && nsq_b <= 0.0) {
    rep.overlap_fidelity = 0.0;
    rep.trace_distance = 0.0;
    rep.compatible_manifestations = false;
    return rep;
  }
  if (nsq_a <= 0.0 || nsq_b <= 0.0) {
    const FockState live = nsq_a > 0.0 ? normalize(state_a) : normalize(state_b);
    if (nsq_a > 0.0) {
      rep.vacuum_silence_a = vacuum_silence_weight(space, live);
      rep.complexity_a = expected_complexity(space, live);
    } else {
      rep.vacuum_silence_b = vacuum_silence_weight(space, live);
      rep.complexity_b = expected_complexity(space, live);
    }
    rep.overlap_fidelity = 0.0;
    rep.trace_distance = 1.0;
    rep.compatible_manifestations = false;
    return rep;
  }

  const FockState psi_a = normalize(state_a);
  const FockState psi_b = normalize(state_b);
  const double ov = inner_product(psi_a, psi_b);
  rep.overlap_fidelity = std::clamp(ov * ov, 0.0, 1.0);
  rep.trace_distance = std::sqrt(std::clamp(1.0 - rep.overlap_fidelity, 0.0, 1.0));
  rep.vacuum_silence_a = vacuum_silence_weight(space, psi_a);
  rep.vacuum_silence_b = vacuum_silence_weight(space, psi_b);
  rep.complexity_a = expected_complexity(space, psi_a);
  rep.complexity_b = expected_complexity(space, psi_b);
  rep.compatible_manifestations =
      (rep.overlap_fidelity >= fidelity_threshold) &&
      (rep.commutator_clash_norm <= clash_tolerance);
  return rep;
}

inline NormComparisonReport compare_norm_states(
    const FockSpace& space, const FockState& state_a, const FockState& state_b,
    double fidelity_threshold = 0.85, double clash_tolerance = 0.25) {
  detail::validate_state(space, state_a, "klimax::fock::compare_norm_states");
  detail::validate_state(space, state_b, "klimax::fock::compare_norm_states");
  const FockState psi_a = normalize(state_a);
  const FockState psi_b = normalize(state_b);
  const std::vector<double> u_a = single_particle_component(space, psi_a);
  const std::vector<double> u_b = single_particle_component(space, psi_b);
  return compare_norm_states(space, state_a, state_b, u_a, u_b, fidelity_threshold,
                             clash_tolerance);
}

}  // namespace klimax::fock
