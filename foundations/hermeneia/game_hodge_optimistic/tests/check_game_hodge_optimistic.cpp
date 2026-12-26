#include <cmath>
#include <cstdlib>
#include <iostream>

#include "hermeneia/game_hodge_optimistic.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace hermeneia::game_hodge_optimistic;

  // 1. Pure Potential Coordination Game -> 0% harmonic
  const std::array<std::array<double, 2>, 2> Ap = {{{2.0, 0.0}, {0.0, 3.0}}};
  const auto hp = decompose_2x2_game_hodge(Ap, Ap);
  require(hp.orthogonality_err < 1e-13, "hp ortho");
  require(hp.pythagorean_err < 1e-13, "hp pyth");
  require(hp.potential_curl_err < 1e-13, "hp potential curl");
  require(hp.harmonic_norm_sq < 1e-13, "hp harmonic norm 0");

  // 2. Pure Harmonic Matching Pennies Game -> 100% harmonic
  const std::array<std::array<double, 2>, 2> Ah = {{{1.0, -1.0}, {-1.0, 1.0}}};
  const std::array<std::array<double, 2>, 2> Bh = {{{-1.0, 1.0}, {1.0, -1.0}}};
  const auto hh = decompose_2x2_game_hodge(Ah, Bh);
  require(hh.orthogonality_err < 1e-13, "hh ortho");
  require(hh.pythagorean_err < 1e-13, "hh pyth");
  require(hh.potential_norm_sq < 1e-13, "hh potential norm 0");
  require(std::abs(hh.harmonic_norm_sq - 16.0) < 1e-12, "hh harmonic norm 16");
  require(std::abs(hh.harmonic_fraction - 1.0) < 1e-12, "hh harmonic frac 1");

  // 3. Bilinear Zero-Sum Saddle: GDA diverges, Symplectic conserves H_mod, OGDA converges!
  const auto dyn = compare_bilinear_saddle_dynamics(0.25, 1.0, 120);
  require(dyn.gda_diverges, "gda diverges");
  require(std::abs(dyn.gda_final_radius - dyn.gda_exact_radius) < 1e-10, "gda exact radius");
  require(dyn.symplectic_conserves_H, "symplectic conserves H");
  require(dyn.symplectic_max_H_drift < 1e-12, "symplectic drift");
  require(dyn.ogda_last_iterate_converges, "ogda converges");
  require(dyn.ogda_final_radius < 0.03, "ogda final radius");
  require(dyn.ogda_spectral_radius < 0.97, "ogda spectral radius");

  std::cout << "[PASS] check_game_hodge_optimistic (gda_r=" << dyn.gda_final_radius
            << ", symp_H_drift=" << dyn.symplectic_max_H_drift
            << ", ogda_r=" << dyn.ogda_final_radius << ")\n";
  return 0;
}
