// A protein's vibrational network as an allosteric router of heat (engine CC5, part 1, of the chemistry manuscripts:
// "Leitner-style" energy transfer among six residues, whose ligand-bound state sends the heat from an input site
// to a catalytic site rather than a decoy).
//
// The model (the engine's). Six unit masses, M q̈ + Γ q̇ + K q = ξ, each residue pinned by an on-site stiffness 0.6
// and coupled by springs on the edges 0–1, 1–3, 3–4 (towards the active site 4), 0–2, 2–5 (towards the decoy 5) and
// the bridges 1–2, 2–3. Apo: 0.35, 0.40, 0.45, 2.40, 2.30, 0.25, 0.25; holo (ligand bound): 2.60, 2.50, 2.40, 0.30,
// 0.35, 0.25, 0.25. Every residue is damped into its own Langevin bath, Γ = diag(0.45, 0.05, 0.05, 0.05, 0.45,
// 0.45), ⟨ξ_i(t)ξ_j(t′)⟩ = 2γ_i k_B T_i δ_ij δ(t − t′).
//
// Two independent routes to the steady heat currents. (i) Landauer and Caroli: with G(ω) = (K − ω²M − iωΓ)⁻¹, the
// transmission between baths a and b is 𝒯_ab(ω) = 4ω²γ_aγ_b|G_ab(ω)|², symmetric in a, b since K, M, Γ are; with
// only bath a hot by k_B ΔT, the heat into bath b is k_B ΔT ∫₀^∞ 𝒯_ab dω/2π (the classical limit of the Landauer
// formula for harmonic lattices; Rego and Kirczenow 1998, Dhar 2008 for the classical case). (ii) The Lyapunov
// equation: the stationary covariance C of x = (q, p) solves A C + C Aᵀ + D = 0, A = [[0, M⁻¹], [−K, −ΓM⁻¹]],
// D = diag(0, 2γk_BT), and the heat into bath b is γ_b(⟨p_b²⟩/m_b² − k_B T_b/m_b) (the work of the friction and the
// noise on residue b). The two agree, and the heat into all baths sums to zero.
//
// The engine integrates 𝒯 by the trapezoid rule on 450 points from ω = 0.02 to 4.5; conductance() integrates by
// Simpson's rule on [0, Ω] to convergence, engine_conductance() as the engine does. The light internal damping
// (0.05) makes residues 1, 2, 3 baths as well, which take part of the heat.
//
// State: positions and momenta of six residues. Noise: thermal, entering only through the covariance (no sampled
// path). Limits: harmonic; classical baths (k_BT ≫ ħω); the engine's stiffnesses and damping, not a protein's.
// Checks: tests/check_vibrational.cpp.
#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/linalg/dense.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::molecular {

struct VibrationalNetwork {
  static constexpr std::size_t n = 6;
  bool bound = false;
  double pinning = 0.6;
  std::array<double, n> mass{1, 1, 1, 1, 1, 1};
  std::array<double, n> damping{0.45, 0.05, 0.05, 0.05, 0.45, 0.45};

  struct Spring {
    std::size_t a, b;
    double k;
  };
  std::vector<Spring> springs() const {
    if (!bound) return {{0, 1, 0.35}, {1, 3, 0.40}, {3, 4, 0.45}, {0, 2, 2.40}, {2, 5, 2.30}, {1, 2, 0.25}, {2, 3, 0.25}};
    return {{0, 1, 2.60}, {1, 3, 2.50}, {3, 4, 2.40}, {0, 2, 0.30}, {2, 5, 0.35}, {1, 2, 0.25}, {2, 3, 0.25}};
  }
  calx::linalg::Matrix stiffness() const {
    calx::linalg::Matrix K(n);
    for (std::size_t i = 0; i < n; i++) K(i, i) = pinning;
    for (const auto& s : springs()) K(s.a, s.a) += s.k, K(s.b, s.b) += s.k, K(s.a, s.b) -= s.k, K(s.b, s.a) -= s.k;
    return K;
  }

  // G(ω) = (K − ω²M − iωΓ)⁻¹ by Gauss–Jordan elimination with partial pivoting.
  std::array<std::array<std::complex<double>, n>, n> green(double omega) const {
    using C = std::complex<double>;
    const auto K = stiffness();
    std::array<std::array<C, 2 * n>, n> a{};
    for (std::size_t i = 0; i < n; i++) {
      for (std::size_t j = 0; j < n; j++) a[i][j] = K(i, j);
      a[i][i] -= C(omega * omega * mass[i], omega * damping[i]);
      a[i][n + i] = 1;
    }
    for (std::size_t c = 0; c < n; c++) {
      std::size_t p = c;
      for (std::size_t r = c + 1; r < n; r++)
        if (std::abs(a[r][c]) > std::abs(a[p][c])) p = r;
      std::swap(a[c], a[p]);
      const C pivot = a[c][c];
      for (auto& x : a[c]) x /= pivot;
      for (std::size_t r = 0; r < n; r++)
        if (r != c) {
          const C f = a[r][c];
          for (std::size_t j = 0; j < 2 * n; j++) a[r][j] -= f * a[c][j];
        }
    }
    std::array<std::array<C, n>, n> G{};
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = 0; j < n; j++) G[i][j] = a[i][n + j];
    return G;
  }
  double transmission(std::size_t a, std::size_t b, double omega) const {
    return 4 * omega * omega * damping[a] * damping[b] * std::norm(green(omega)[a][b]);
  }
  // ∫₀^Ω 𝒯_ab dω/2π by Simpson's rule on `intervals` (even) equal intervals.
  double conductance(std::size_t a, std::size_t b, double upper = 12, std::size_t intervals = 24000) const {
    const double h = upper / static_cast<double>(intervals);
    double s = 0;
    for (std::size_t m = 0; m <= intervals; m++) {
      const double w = (m == 0 || m == intervals) ? 1 : (m % 2 ? 4 : 2);
      s += w * transmission(a, b, h * static_cast<double>(m));
    }
    return s * h / 3 / (2 * std::numbers::pi);
  }
  // The engine's quadrature: the trapezoid rule on 450 points from 0.02 to 4.5.
  double engine_conductance(std::size_t a, std::size_t b) const {
    const std::size_t m = 450;
    const double lo = 0.02, hi = 4.5, h = (hi - lo) / static_cast<double>(m - 1);
    double s = 0;
    for (std::size_t i = 0; i < m; i++) s += (i == 0 || i + 1 == m ? 0.5 : 1.0) * transmission(a, b, lo + h * static_cast<double>(i));
    return s * h / (2 * std::numbers::pi);
  }

  // The heat per unit time into each bath in the stationary state, baths at k_B T_i (Lyapunov equation).
  std::array<double, n> heat_into_baths(const std::array<double, n>& kT) const {
    const std::size_t N = 2 * n, NN = N * N;
    const auto K = stiffness();
    calx::linalg::Matrix A(N);
    for (std::size_t i = 0; i < n; i++) {
      A(i, n + i) = 1 / mass[i];
      for (std::size_t j = 0; j < n; j++) A(n + i, j) = -K(i, j);
      A(n + i, n + i) = -damping[i] / mass[i];
    }
    calx::linalg::Matrix L(NN), rhs(NN);
    for (std::size_t i = 0; i < N; i++)
      for (std::size_t j = 0; j < N; j++)
        for (std::size_t k = 0; k < N; k++) {
          L(i * N + j, k * N + j) += A(i, k);
          L(i * N + j, i * N + k) += A(j, k);
        }
    for (std::size_t i = 0; i < n; i++) rhs((n + i) * N + (n + i), 0) = -2 * damping[i] * kT[i];
    const auto c = calx::linalg::solve(L, rhs);
    std::array<double, n> J{};
    for (std::size_t b = 0; b < n; b++) {
      const double pp = c((n + b) * N + (n + b), 0);
      J[b] = damping[b] * (pp / (mass[b] * mass[b]) - kT[b] / mass[b]);
    }
    return J;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "molecular", d.substrate = "vibrational network of a protein as an allosteric heat router";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"ligand bound", "1"}, {"input site temperature", "K"}};
    d.outputs = {{"heat to the active site", "W"}, {"heat to the decoy site", "W"}};
    d.time_scale = 1;
    d.materials.materials = {{"a protein with a ligand-binding pocket", "the network"}, {"its ligand", "the switch"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "harmonic Langevin network of six residues (the engine's); Caroli transmission and the Lyapunov equation";
    d.limits = {"harmonic, classical baths", "the engine's stiffnesses, not a protein's"};
    return d;
  }
};

}  // namespace physical_computing::molecular
