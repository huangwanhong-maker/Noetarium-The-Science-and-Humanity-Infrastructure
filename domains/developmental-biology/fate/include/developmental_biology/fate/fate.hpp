// Developmental Biology — Cell-Fate Decisions on Waddington's Epigenetic Landscape:
// Directly bridges to `cell_biology::regulation::ToggleParams`, introducing morphogen bias and deterministic
// Euler-Maruyama Langevin noise to compute stochastic fate commitment fractions and Waddington canalization.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0286)

#pragma once

#include <cell_biology/regulation/regulation.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace developmental_biology::fate {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("developmental_biology::fate: ") + what);
}
struct BoxMullerRng {
  std::uint64_t s = 0x9e3779b97f4a7c15ULL;
  explicit BoxMullerRng(std::uint64_t seed) : s(seed ? seed : 0x9e3779b97f4a7c15ULL) {}
  std::uint64_t next_u64() noexcept {
    std::uint64_t z = (s += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }
  double uniform01() noexcept {
    return (static_cast<double>(next_u64() >> 11) + 0.5) * (1.0 / 9007199254740992.0);
  }
  double normal01() noexcept {
    const double u1 = std::max(1e-12, uniform01());
    const double u2 = uniform01();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
  }
};
}  // namespace detail

struct FateDecisionParams {
  cell_biology::regulation::ToggleParams circuit{4.0, 4.0, 3.0, 3.0};
  double morphogen_bias = 0.0;  // Positive favors Fate A (u > v), negative favors Fate B (v > u)
  double noise_sigma = 0.25;    // Gene-expression noise amplitude in Euler-Maruyama SDE
};

struct FateEnsembleReport {
  std::size_t n_cells = 0;
  std::size_t fate_A_count = 0;
  std::size_t fate_B_count = 0;
  double fate_A_fraction = 0.0;
  double mean_final_u = 0.0;
  double mean_final_v = 0.0;
  double polarization_index = 0.0;  // Mean |u - v| / (u + v) measuring binary lineage commitment
};

// Simulates an ensemble of undifferentiated progenitor cells (u0 = v0 = 1.0) on Waddington's tilted toggle landscape:
//   du = (alpha1 * (1 + bias) / (1 + v^beta) - u) dt + sigma dW_u
//   dv = (alpha2 * (1 - bias) / (1 + u^gamma) - v) dt + sigma dW_v
inline FateEnsembleReport simulate_waddington_fates(const FateDecisionParams& p = {},
                                                    std::size_t n_cells = 200,
                                                    double t_end = 18.0, double dt = 0.04,
                                                    std::uint64_t seed = 20261225ULL) {
  detail::require(n_cells >= 10 && std::fabs(p.morphogen_bias) < 0.95 && p.noise_sigma >= 0.0 && t_end > 0.0 && dt > 0.0,
                  "invalid Waddington fate parameters");
  detail::BoxMullerRng rng(seed);
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));
  const double sq_dt = std::sqrt(dt);
  const double a1 = p.circuit.alpha1 * (1.0 + p.morphogen_bias);
  const double a2 = p.circuit.alpha2 * (1.0 - p.morphogen_bias);

  FateEnsembleReport out;
  out.n_cells = n_cells;
  double sum_u = 0.0, sum_v = 0.0, sum_pol = 0.0;

  for (std::size_t c = 0; c < n_cells; ++c) {
    double u = 1.0, v = 1.0;
    for (std::size_t s = 0; s < steps; ++s) {
      const double du = a1 / (1.0 + std::pow(u < 0 ? 0.0 : v, p.circuit.beta)) - u;
      const double dv = a2 / (1.0 + std::pow(u, p.circuit.gamma)) - v;
      u = std::max(0.0, u + dt * du + p.noise_sigma * sq_dt * rng.normal01());
      v = std::max(0.0, v + dt * dv + p.noise_sigma * sq_dt * rng.normal01());
    }
    if (u >= v) ++out.fate_A_count; else ++out.fate_B_count;
    sum_u += u;
    sum_v += v;
    sum_pol += std::fabs(u - v) / std::max(1e-9, u + v);
  }
  out.fate_A_fraction = static_cast<double>(out.fate_A_count) / static_cast<double>(n_cells);
  out.mean_final_u = sum_u / static_cast<double>(n_cells);
  out.mean_final_v = sum_v / static_cast<double>(n_cells);
  out.polarization_index = sum_pol / static_cast<double>(n_cells);
  return out;
}

}  // namespace developmental_biology::fate
