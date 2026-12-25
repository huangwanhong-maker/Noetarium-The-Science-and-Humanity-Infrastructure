#include <calx/verification/check.hpp>
#include <molecular_science/biopolymers/biopolymers.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace molecular_science::biopolymers;
  calx::verification::Suite s;

  // 1. Exact SE(3)-invariant dihedral angles (+90 deg, 180 deg trans, mirror reflection sign flip)
  const Vec3 r1 = {0.0, 1.0, 0.0};
  const Vec3 r2 = {0.0, 0.0, 0.0};
  const Vec3 r3 = {1.0, 0.0, 0.0};
  const Vec3 r4_90 = {1.0, 0.0, 1.0};
  const Vec3 r4_trans = {1.0, -1.0, 0.0};
  const double ang90 = dihedral_deg(r1, r2, r3, r4_90);
  s.check("Exact orthogonal dihedral |phi| == 90 deg", std::abs(std::abs(ang90) - 90.0), 1e-12);
  s.check("Exact trans dihedral |phi| == 180 deg", std::abs(std::abs(dihedral_deg(r1, r2, r3, r4_trans)) - 180.0), 1e-12);

  // Verify rigid translation + 3D rotation invariance & reflection sign flip
  const auto rot_trans = [](const Vec3& v) -> Vec3 {
    // 90-deg rotation around Z followed by translation (12.3, -4.5, 7.8)
    return {-v[1] + 12.3, v[0] - 4.5, v[2] + 7.8};
  };
  const double ang_rt = dihedral_deg(rot_trans(r1), rot_trans(r2), rot_trans(r3), rot_trans(r4_90));
  s.check("SE(3) rigid rotation + translation invariance of dihedral", std::abs(ang_rt - ang90), 1e-12);
  const auto mirror = [](const Vec3& v) -> Vec3 { return {v[0], v[1], -v[2]}; };
  const double ang_mir = dihedral_deg(mirror(r1), mirror(r2), mirror(r3), mirror(r4_90));
  s.check("Mirror reflection exactly negates dihedral (chirality flip)", std::abs(ang_mir + ang90), 1e-12);

  // 2. Ramachandran canonical basins
  s.require("Canonical right-handed alpha-helix (-60, -45)",
            classify_ramachandran(-60.0, -45.0) == RamachandranBasin::AlphaHelix);
  s.require("Canonical antiparallel beta-sheet (-135, 135)",
            classify_ramachandran(-135.0, 135.0) == RamachandranBasin::BetaSheet);
  s.require("Canonical left-handed alpha_L (+60, +45)",
            classify_ramachandran(60.0, 45.0) == RamachandranBasin::LeftAlpha);

  // 3. Plaxco Contact Order: helical local chain has low RCO < beta-hairpin long-range contacts
  std::vector<Vec3> helix_ca, hairpin_ca;
  for (int i = 0; i < 24; ++i) {
    const double ang = i * (100.0 * kPi / 180.0);
    helix_ca.push_back({2.3 * std::cos(ang), 2.3 * std::sin(ang), 1.5 * static_cast<double>(i)});
  }
  for (int i = 0; i < 12; ++i) hairpin_ca.push_back({3.8 * static_cast<double>(i), 0.0, 0.0});
  for (int i = 0; i < 12; ++i) hairpin_ca.push_back({3.8 * static_cast<double>(11 - i), 4.8, 0.0});
  const auto co_h = compute_contact_order(helix_ca, 8.0, 2);
  const auto co_b = compute_contact_order(hairpin_ca, 8.0, 2);
  s.require("Beta-hairpin has strictly higher Relative Contact Order than alpha-helix",
            co_b.relative_contact_order > co_h.relative_contact_order && co_h.n_contacts > 0);

  // 4. Zhang-Skolnick (2004) TM-score exact unity for identical chains & strict decrease under perturbation
  std::vector<Vec3> helix_pert = helix_ca;
  for (auto& pt : helix_pert) pt[0] += 2.0;  // uniform 2 Angstrom displacement
  const double tm_id = tm_score_superposed(helix_ca, helix_ca);
  const double tm_p = tm_score_superposed(helix_pert, helix_ca);
  s.check("Identical chains achieve exact TM-score == 1.0", std::abs(tm_id - 1.0), 1e-13);
  s.require("Perturbed chain TM-score lies strictly in (0, 1)", tm_p > 0.0 && tm_p < 1.0);

  return s.done();
}
