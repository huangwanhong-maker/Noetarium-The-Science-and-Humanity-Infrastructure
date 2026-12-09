// Phononic waveguides and filters: a locally resonant chain that stops waves in its band of negative effective
// mass, the interface mode of a two-spring (Su–Schrieffer–Heeger) chain and its protection by chiral symmetry, and
// the kink channel along a domain wall of a valley-Hall honeycomb of masses (monograph ch. 26, phononic
// waveguides, topological acoustic lattices and their bandgap filters).
//
// The models are physis's mass–spring lattices (physis::mechanics, lattices.hpp): each site carries one scalar
// displacement (kg, N/m, rad/s), springs join pairs of sites and ground springs hold sites to a frame.
//
//   - The locally resonant filter: N cells of a mass m₀ carrying a resonator (m_r on k_r) and joined by springs k.
//     A wave at ω sees the effective mass m_eff = m₀ + m_r ω₀²/(ω₀² − ω²), ω₀² = k_r/m_r (Liu et al. 2000; Huang,
//     Sun and Huang 2009), negative on (ω₀, ω₀√(1 + m_r/m₀)); there the monatomic dispersion cos θ = 1 − m_eff ω²/(2k)
//     has cosh κ = 1 − m_eff ω²/(2k) > 1 and the wave falls by e^{−κ} per cell. Transmission is the forced
//     response at the far end over that at the driven end (physis::mechanics::response, Rayleigh damping).
//   - The two-spring chain with a domain wall: sites 0 … 4p, the wall at 2p joined to both neighbours by the weak
//     spring k₁, the springs alternating k₂, k₁ away from it, every site's diagonal made the same value d by a ground
//     spring. The dynamical matrix is then d/m − H/m with H the springs' bipartite coupling; the chain has one more
//     site on the wall's sublattice than on the other, so H has a null vector and ω² = d/m holds exactly whatever
//     the springs (a protected mode; any disorder of the springs that keeps the diagonal, "chiral disorder", keeps
//     it). Its amplitude falls by −k₁/k₂ every two sites from the wall. Disorder of the masses breaks the symmetry
//     and moves the mode.
//   - The valley-Hall ribbon: the honeycomb of springs k with masses m_A, m_B on R zigzag rows, periodic along
//     the rows (a one-dimensional lattice of 2R sites per cell). Its bulk gap at the valleys is
//     (√(3k/m_heavy), √(3k/m_light)). Swapping the two masses in the upper half of the rows makes a domain wall
//     across which the valley Chern number changes by one (Xiao, Yao and Niu 2007; Ma and Shvets 2016; Lu et al.
//     2017), and modes localised at the wall cross the gap.
//
// The monograph's resonant plate (its §on sizing a valley-Hall plate: k_r = 490 N/m, m₀ = 0.125 kg) is reproduced
// as far as its resonator frequency f₀ = √(k_r/m₀)/(2π); its plate rigidity enters a model of flexural plates with
// pillars that is not built here.
//
// Limits: scalar displacement per site (no flexural plate, no vector elasticity); nearest-neighbour springs;
// linear; bands and modes exact to rounding (dense symmetric eigenproblems); no time-domain transmission around
// bends, so the monograph's corner transmission and backscatter bound are not tested. Checks:
// tests/check_phononic.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>
#include <physis/mechanics/lattices.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::mechanical {

namespace phononic_detail {
inline void spring(physis::mechanics::Assembly& A, std::size_t i, std::size_t j, double k) {
  if (i > j) std::swap(i, j);
  A.stiffness.push_back({i, i, k});
  A.stiffness.push_back({j, j, k});
  A.stiffness.push_back({i, j, -k});
}
}  // namespace phononic_detail

// ---- the locally resonant filter --------------------------------------------------------------------------------------------------

struct ResonantFilter {
  double k, m0, mr, kr;  // N/m, kg
  std::size_t cells;

  double resonance() const { return std::sqrt(kr / mr); }
  std::pair<double, double> stop_band() const { return physis::mechanics::negative_mass_band(m0, mr, kr); }
  // The decay per cell where the effective mass is negative (0 elsewhere in the pass band).
  double attenuation(double omega) const {
    const double c = 1 - physis::mechanics::effective_mass(m0, mr, kr, omega) * omega * omega / (2 * k);
    return c > 1 ? std::acosh(c) : 0.0;
  }
  physis::mechanics::Assembly assembly() const {
    return physis::mechanics::finite_chain(physis::mechanics::resonant_chain(k, m0, mr, kr), cells, false);
  }
  // |u at the last main mass| / |u at the first| under a force at the first main mass.
  double transmission(double omega, double damping_mass = 0, double damping_stiffness = 0) const {
    const auto A = assembly();
    std::vector<double> f(A.size(), 0.0);
    f[0] = 1;
    const auto u = physis::mechanics::response(A, f, omega, damping_mass, damping_stiffness);
    return std::abs(u[2 * (cells - 1)]) / std::abs(u[0]);
  }
  // The amplitude at main mass c under the same drive.
  std::vector<double> profile(double omega) const {
    const auto A = assembly();
    std::vector<double> f(A.size(), 0.0);
    f[0] = 1;
    const auto u = physis::mechanics::response(A, f, omega);
    std::vector<double> a(cells);
    for (std::size_t c = 0; c < cells; c++) a[c] = std::abs(u[2 * c]);
    return a;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "mechanical", d.substrate = "locally resonant phononic filter";
    d.accepts = {tasks::Kind::filter, tasks::Kind::phenomenon};
    d.inputs = {{"force at the driven end", "N"}};
    d.outputs = {{"displacement at the far end", "m"}};
    d.time_scale = 1 / resonance();
    d.materials.materials = {{"steel", "masses and springs"}, {"silicone elastomer", "resonator mounts"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "monatomic chain of masses each carrying a resonator (physis resonant chain), forced and damped";
    d.limits = {"scalar displacement", "linear", "nearest neighbours"};
    return d;
  }
};

// The monograph's resonator frequency f₀ = √(k_r/m₀)/(2π), Hz.
inline double resonator_frequency_hz(double kr, double m0) { return std::sqrt(kr / m0) / (2 * std::numbers::pi); }

// ---- the two-spring chain with a domain wall --------------------------------------------------------------------------------------

struct SshWall {
  double k1, k2, m;  // weak and strong springs, N/m; mass, kg
  std::size_t p;     // sites 0 … 4p, the wall at 2p
  double chiral_disorder = 0;  // relative spread of every spring (uniform), the ground springs keeping the diagonal
  double mass_disorder = 0;    // relative spread of every mass (uniform)
  std::uint64_t seed = 1;

  std::size_t sites() const { return 4 * p + 1; }
  std::size_t wall() const { return 2 * p; }

  struct Built {
    physis::mechanics::Assembly assembly;
    double diagonal;  // d, N/m
  };
  Built build() const {
    const std::size_t n = sites(), c = wall();
    calx::random::Stream rng(seed, 26, 1, 0);
    std::vector<double> bond(n - 1);
    for (std::size_t i = 0; i + 1 < n; i++) {
      const bool weak = i < c ? ((c - 1 - i) % 2 == 0) : ((i - c) % 2 == 0);
      bond[i] = (weak ? k1 : k2) * (1 + chiral_disorder * rng.uniform(-1, 1));
    }
    std::vector<double> sum(n, 0.0);
    for (std::size_t i = 0; i + 1 < n; i++) sum[i] += bond[i], sum[i + 1] += bond[i];
    double d = 0;
    for (double s : sum) d = std::max(d, s);
    physis::mechanics::Assembly A;
    A.mass.resize(n);
    for (std::size_t i = 0; i < n; i++) A.mass[i] = m * (1 + mass_disorder * rng.uniform(-1, 1));
    for (std::size_t i = 0; i + 1 < n; i++) phononic_detail::spring(A, i, i + 1, bond[i]);
    for (std::size_t i = 0; i < n; i++)
      if (d - sum[i] > 0) A.stiffness.push_back({i, i, d - sum[i]});
    return {std::move(A), d};
  }
  // The mode nearest √(d/m) and its shape.
  std::pair<double, std::vector<double>> wall_mode() const {
    const auto b = build();
    const auto M = physis::mechanics::modes(b.assembly);
    const double target = std::sqrt(b.diagonal / m);
    std::size_t best = 0;
    for (std::size_t k = 0; k < M.frequencies.size(); k++)
      if (std::abs(M.frequencies[k] - target) < std::abs(M.frequencies[best] - target)) best = k;
    std::vector<double> u(sites());
    for (std::size_t i = 0; i < sites(); i++) u[i] = M.shapes(i, best);
    return {M.frequencies[best], u};
  }
};

// The Berry flux (in units of 2π) of a honeycomb's lower band through the half of the zone about K, θ₁ − θ₂ ∈ (0, π)
// in skewed coordinates x = θ₁, y = θ₁ − θ₂ (the construction of physis's check of the honeycomb): ±1/2 in the
// massive Dirac limit of a small difference of masses (Xiao, Yao and Niu 2007).
inline double valley_flux(const physis::mechanics::Lattice& honeycomb, std::size_t n = 120) {
  physis::mechanics::Lattice skew = honeycomb;
  for (auto& sp : skew.springs) {  // θ·n = θ₁n₁ + θ₂n₂ = x(n₁ + n₂) − y n₂
    const int n1 = sp.n1 + sp.n2, n2 = -sp.n2;
    sp.n1 = n1, sp.n2 = n2;
  }
  return physis::mechanics::berry_flux(skew, 0, 0, 2 * std::numbers::pi, 0, std::numbers::pi, n, n / 2);
}

// ---- the valley-Hall ribbon -------------------------------------------------------------------------------------------------------

struct ValleyRibbon {
  double k, mA, mB;  // N/m, kg
  std::size_t rows;  // zigzag rows; sites 2r (A) and 2r + 1 (B) of row r
  bool wall = true;  // the masses swapped in rows ≥ rows/2

  physis::mechanics::Lattice lattice() const {
    physis::mechanics::Lattice L;
    L.mass.resize(2 * rows);
    for (std::size_t r = 0; r < rows; r++) {
      const bool swapped = wall && r >= rows / 2;
      L.mass[2 * r] = swapped ? mB : mA;
      L.mass[2 * r + 1] = swapped ? mA : mB;
      L.springs.push_back({2 * r, 2 * r + 1, 0, 0, k});
      L.springs.push_back({2 * r, 2 * r + 1, -1, 0, k});
      if (r > 0) L.springs.push_back({2 * r, 2 * r - 1, 0, 0, k});
    }
    return L;
  }
  // The bulk gap at the valleys, rad/s.
  std::pair<double, double> bulk_gap() const {
    return {std::sqrt(3 * k / std::max(mA, mB)), std::sqrt(3 * k / std::min(mA, mB))};
  }
  struct Mode {
    double frequency;
    double near_wall;   // mass-weighted share within `width` rows of the wall
    double near_edges;  // the same share within `width` rows of either outer edge
  };
  std::vector<Mode> modes(double theta, std::size_t width = 3) const {
    const auto L = lattice();
    const auto e = physis::mechanics::hermitian_eigen(physis::mechanics::dynamical_matrix(L, theta));
    std::vector<Mode> out;
    for (std::size_t q = 0; q < e.values.size(); q++) {
      double total = 0, wall_w = 0, edge_w = 0;
      for (std::size_t s = 0; s < L.sites(); s++) {
        const double w = std::norm(e.vectors[q][s]);  // |M^{1/2}u|²: the mass-weighted share
        const std::size_t r = s / 2;
        total += w;
        const long dr = static_cast<long>(r) - static_cast<long>(rows / 2);
        if (dr >= -static_cast<long>(width) && dr < static_cast<long>(width)) wall_w += w;
        if (r < width || r + width >= rows) edge_w += w;
      }
      const double v = e.values[q];
      out.push_back({v >= 0 ? std::sqrt(v) : -std::sqrt(-v), wall_w / total, edge_w / total});
    }
    return out;
  }
};

}  // namespace physical_computing::mechanical
