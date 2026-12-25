// Biopolymer 3D structural geometry, Ramachandran backbone dihedrals, Contact Order & TM-score:
//   - Exact SE(3)-invariant dihedral angle phi(r1, r2, r3, r4) in (-pi, pi]
//   - Ramachandran steric basin classifier (AlphaHelix, BetaSheet, LeftAlpha, Other)
//   - Plaxco et al. (1998) Relative Contact Order (RCO) from 3D C-alpha coordinates
//   - Zhang & Skolnick (2004) TM-score length-normalized structural alignment metric in (0, 1]
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact 3D Euclidean geometry & structural alignment formulas): SE(3) invariance of
//     dihedrals and pairwise C-alpha distances, exact sign flip under mirror reflection, exact
//     TM-score == 1.0 for identical superposed chains, and exact RCO bounds in [0, 1].
//   - Grade B (structural biology conventions): Ramachandran canonical (phi, psi) basins and
//     Zhang-Skolnick d0(L) = 1.24 * cbrt(L - 15) - 1.8 Angstrom scale.

#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace molecular_science::biopolymers {

inline constexpr double kPi = 3.14159265358979323846;

using Vec3 = std::array<double, 3>;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("molecular_science::biopolymers: ") + what);
}
inline Vec3 sub(const Vec3& a, const Vec3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline double dot(const Vec3& a, const Vec3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
inline double norm(const Vec3& a) { return std::sqrt(dot(a, a)); }
}  // namespace detail

// ============================================================================================
// 1. Exact SE(3)-Invariant Torsion / Dihedral Angle & Ramachandran Basin Classifier
// ============================================================================================

// IUPAC dihedral angle [radians] in (-pi, pi] defined by four consecutive 3D points (r1, r2, r3, r4):
//   b1 = r2 - r1, b2 = r3 - r2, b3 = r4 - r3
//   phi = atan2( (b1 x b2) . (b2 x b3) ... ) using exact Blondel-Karplus / Praxeolitic formulation:
//   n1 = b1 x b2, n2 = b2 x b3, m1 = n1 x (b2 / |b2|), angle = atan2(m1 . n2, n1 . n2).
inline double dihedral_rad(const Vec3& r1, const Vec3& r2, const Vec3& r3, const Vec3& r4) {
  const Vec3 b1 = detail::sub(r2, r1);
  const Vec3 b2 = detail::sub(r3, r2);
  const Vec3 b3 = detail::sub(r4, r3);
  const double nb2 = detail::norm(b2);
  detail::require(nb2 > 1e-12, "central bond length must be strictly positive");
  const Vec3 n1 = detail::cross(b1, b2);
  const Vec3 n2 = detail::cross(b2, b3);
  detail::require(detail::norm(n1) > 1e-12 && detail::norm(n2) > 1e-12, "collinear atoms have undefined dihedral");
  const Vec3 u2 = {b2[0] / nb2, b2[1] / nb2, b2[2] / nb2};
  const Vec3 m1 = detail::cross(n1, u2);
  return std::atan2(detail::dot(m1, n2), detail::dot(n1, n2));
}

inline double dihedral_deg(const Vec3& r1, const Vec3& r2, const Vec3& r3, const Vec3& r4) {
  return dihedral_rad(r1, r2, r3, r4) * (180.0 / kPi);
}

enum class RamachandranBasin { AlphaHelix, BetaSheet, LeftAlpha, Other };

inline RamachandranBasin classify_ramachandran(double phi_deg, double psi_deg) {
  if (phi_deg >= -100.0 && phi_deg <= -35.0 && psi_deg >= -75.0 && psi_deg <= -15.0)
    return RamachandranBasin::AlphaHelix;
  if (phi_deg >= -165.0 && phi_deg <= -85.0 && psi_deg >= 90.0 && psi_deg <= 175.0)
    return RamachandranBasin::BetaSheet;
  if (phi_deg >= 35.0 && phi_deg <= 90.0 && psi_deg >= 10.0 && psi_deg <= 75.0)
    return RamachandranBasin::LeftAlpha;
  return RamachandranBasin::Other;
}

// ============================================================================================
// 2. Plaxco et al. (1998) Relative Contact Order (RCO)
// ============================================================================================

struct ContactMapSummary {
  std::size_t n_residues = 0;
  std::size_t n_contacts = 0;
  double absolute_contact_order = 0.0;  // mean |i - j| over contacts
  double relative_contact_order = 0.0;  // ACO / L in [0, 1]
};

// Computes C-alpha contacts with sequence separation |i - j| >= min_seq_sep and distance <= cutoff_A.
inline ContactMapSummary compute_contact_order(const std::vector<Vec3>& ca_coords_A,
                                               double cutoff_A = 8.0,
                                               std::size_t min_seq_sep = 2) {
  const std::size_t L = ca_coords_A.size();
  detail::require(L >= 2 && cutoff_A > 0.0, "at least 2 residues and positive cutoff required");
  std::size_t count = 0;
  double sum_sep = 0.0;
  for (std::size_t i = 0; i < L; ++i) {
    for (std::size_t j = i + min_seq_sep; j < L; ++j) {
      const double d = detail::norm(detail::sub(ca_coords_A[i], ca_coords_A[j]));
      if (d <= cutoff_A) {
        ++count;
        sum_sep += static_cast<double>(j - i);
      }
    }
  }
  const double aco = (count > 0) ? (sum_sep / static_cast<double>(count)) : 0.0;
  return {L, count, aco, aco / static_cast<double>(L)};
}

// ============================================================================================
// 3. Zhang & Skolnick (2004) Length-Normalized TM-Score
// ============================================================================================

// Zhang-Skolnick distance scale d_0(L_target) [Angstrom] = max(0.5, 1.24 * cbrt(L - 15) - 1.8) for L > 15.
inline double tm_d0_angstrom(std::size_t target_length) {
  if (target_length <= 21) return 0.5;
  return std::max(0.5, 1.24 * std::cbrt(static_cast<double>(target_length - 15)) - 1.8);
}

// Evaluates TM-score between already-superposed residue coordinate pairs:
//   TM = (1 / L_target) * sum_{i=1}^{L_aligned} 1 / (1 + (d_i / d_0(L_target))^2) in (0, 1].
inline double tm_score_superposed(const std::vector<Vec3>& model_A,
                                  const std::vector<Vec3>& target_A,
                                  std::size_t target_length = 0) {
  detail::require(!model_A.empty() && model_A.size() == target_A.size(), "matching non-empty chains required");
  const std::size_t L_ref = (target_length == 0) ? target_A.size() : target_length;
  detail::require(L_ref >= model_A.size(), "target length must be >= aligned length");
  const double d0 = tm_d0_angstrom(L_ref);
  double acc = 0.0;
  for (std::size_t i = 0; i < model_A.size(); ++i) {
    const double d = detail::norm(detail::sub(model_A[i], target_A[i]));
    const double r = d / d0;
    acc += 1.0 / (1.0 + r * r);
  }
  return acc / static_cast<double>(L_ref);
}

}  // namespace molecular_science::biopolymers