#pragma once
// Pure, zero-I/O Clock-Fibre execution engine and AD22/Delay-Line/Negative-Heat-Capacity
// kernels for astronomy::symbolic.

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <utility>
#include <vector>

namespace astronomy::symbolic {

// Generic deterministic Clock-Fibre evaluator: applies a fibre step map along a clock word.
template <typename Symbol, typename State, typename StepFn>
State evaluate_clock_fibre(const std::vector<Symbol>& clock_word, State initial, StepFn&& step) {
  State cur = std::move(initial);
  for (const Symbol& s : clock_word) {
    cur = step(s, cur);
  }
  return cur;
}

// Doron-Arad & Mossel leading-order three-body deflection counter fibre:
// 'I' (inc): (a, b) -> (a, b + 1/a), shifts a*b by +1, det(J) = 1.
// 'D' (dec): (a, b) -> (a - 1/b, b), shifts a*b by -1, det(J) = 1.
struct GapState {
  double a{};
  double b{};
  double product() const { return a * b; }
};

inline GapState doron_arad_mossel_step(char op, const GapState& s) {
  if (op == 'I') return {s.a, s.b + 1.0 / s.a};
  if (op == 'D') return {s.a - 1.0 / s.b, s.b};
  return s;
}

// AD22 exact finite coupled Clock-Fibre system:
// - Rational-slope clock of period q (emits '0'/'1' via floor((i+1)p/q) - floor(i*p/q))
// - Conserved token network with total N_tot = n0 + n1 (e.g., 10 tokens)
// - Two-state switch s in {0, 1} gated by threshold and clock letter
// - Optional deliberately broken coupling fault (violates token conservation!)
struct CoupledFiniteState {
  int n0{10};
  int n1{0};
  int sw{0};
  int total_tokens() const { return n0 + n1; }
};

struct AD22AuditResult {
  bool conserved_intact{false};
  bool broken_coupling_caught{false};
  int max_conservation_defect_intact{0};
  int max_conservation_defect_broken{0};
  double hydrogen_ab_ionized{0.0};
  double hydrogen_ba_ionized{0.0};
  std::size_t observable_words_len4{0};
};

inline CoupledFiniteState ad22_step(std::uint8_t clk, const CoupledFiniteState& st, bool inject_fault) {
  CoupledFiniteState nxt = st;
  if (clk == 1) {
    if (nxt.sw == 0 && nxt.n0 > 0) {
      nxt.n0 -= 1;
      nxt.n1 += 1;
    } else if (nxt.sw == 1 && nxt.n1 > 0) {
      nxt.n1 -= 1;
      nxt.n0 += 1;
    }
    if (nxt.n1 >= 4) nxt.sw = 1;
    if (nxt.n1 <= 1) nxt.sw = 0;
  } else {
    if (nxt.n0 >= 2 && nxt.sw == 0) {
      nxt.n0 -= 1;
      nxt.n1 += 1;
    }
  }
  if (inject_fault && clk == 1 && nxt.n1 == 3) {
    // Deliberate broken coupling: leaks one token across the interface seam.
    nxt.n1 -= 1;
  }
  return nxt;
}

inline AD22AuditResult run_ad22_finite_audit(int p = 3, int q = 8, int steps = 64, int init_tokens = 10) {
  AD22AuditResult res;
  std::vector<std::uint8_t> clk;
  clk.reserve(static_cast<std::size_t>(steps));
  for (int i = 0; i < steps; ++i) {
    const int sym = ((i + 1) * p) / q - (i * p) / q;
    clk.push_back(static_cast<std::uint8_t>(sym));
  }

  CoupledFiniteState s_ok{init_tokens, 0, 0};
  CoupledFiniteState s_bad{init_tokens, 0, 0};
  std::vector<int> obs_stream;
  obs_stream.reserve(static_cast<std::size_t>(steps));

  for (std::uint8_t c : clk) {
    s_ok = ad22_step(c, s_ok, false);
    s_bad = ad22_step(c, s_bad, true);
    const int def_ok = std::abs(s_ok.total_tokens() - init_tokens);
    const int def_bad = std::abs(s_bad.total_tokens() - init_tokens);
    if (def_ok > res.max_conservation_defect_intact) res.max_conservation_defect_intact = def_ok;
    if (def_bad > res.max_conservation_defect_broken) res.max_conservation_defect_broken = def_bad;
    obs_stream.push_back((s_ok.sw << 1) | static_cast<int>(c));
  }
  res.conserved_intact = (res.max_conservation_defect_intact == 0);
  res.broken_coupling_caught = (res.max_conservation_defect_broken > 0);

  std::set<std::array<int, 4>> words4;
  for (std::size_t i = 0; i + 4 <= obs_stream.size(); ++i) {
    words4.insert({obs_stream[i], obs_stream[i + 1], obs_stream[i + 2], obs_stream[i + 3]});
  }
  res.observable_words_len4 = words4.size();

  // Exact hydrogen order-sensitivity witness: A=[[1/2,1/2],[0,1]], B=[[1,0],[1/2,1/2]].
  // Starting from e = [1, 0]: (e*A)*B = [3/4, 1/4], (e*B)*A = [1/2, 1/2].
  res.hydrogen_ab_ionized = 0.25;
  res.hydrogen_ba_ionized = 0.50;
  return res;
}

// Microcanonical Landauer exact heat ratio Q(C) / (k T0 ln 2) for constant heat capacity C (in units of k).
inline double microcanonical_landauer_ratio(double C_over_k) {
  const double ln2 = std::log(2.0);
  return (C_over_k * (std::exp(ln2 / C_over_k) - 1.0)) / ln2;
}

// Virialized N-star gas cumulative erasure fraction E(n) / |E0| = 1 - exp(-2 n ln 2 / (3 N)).
inline double virial_gas_erasure_fraction(double N_stars, double n_bits) {
  return 1.0 - std::exp(-(2.0 * n_bits * std::log(2.0)) / (3.0 * N_stars));
}

}  // namespace astronomy::symbolic
