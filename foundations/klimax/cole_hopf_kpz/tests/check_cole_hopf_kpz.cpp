#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

#include "klimax/cole_hopf_kpz.hpp"

int main() {
  using namespace klimax::cole_hopf_kpz;

  // 1. Exact 1D KPZ Galilean & fluctuation-dissipation scaling exponents
  {
    const auto e = exact_1d_kpz_exponents();
    assert(std::abs(e.kpz_alpha - 0.5) < 1e-15);
    assert(std::abs(e.kpz_z - 1.5) < 1e-15);
    assert(std::abs(e.kpz_beta - 1.0 / 3.0) < 1e-15);
    assert(e.galilean_residual < 1e-15);
    assert(e.scaling_ratio_residual < 1e-15);
    assert(e.kpz_beta > e.ew_beta);
  }

  // 2. Exact 2-exponential Cole-Hopf traveling-wave shock
  {
    const double uL = 2.4;
    const double uR = 0.4;
    const double nu = 0.25;
    for (double t : {0.0, 0.5, 1.5}) {
      for (double x : {-1.2, 0.0, 0.7, 2.1}) {
        const auto s = evaluate_exact_shock(x, t, uL, uR, nu);
        assert(std::abs(s.shock_speed - 1.4) < 1e-14);
        assert(s.cole_hopf_match_err < 1e-13);
        assert(s.heat_pde_residual < 1e-13);
        assert(s.burgers_pde_residual < 1e-12);
        assert(s.kpz_pde_residual < 1e-12);
      }
    }
    // At shock center x = c * t, u == c exactly!
    const auto center = evaluate_exact_shock(1.4 * 2.0, 2.0, uL, uR, nu);
    assert(std::abs(center.burgers_velocity - 1.4) < 1e-14);
  }

  // 3. Exact spectral periodic Cole-Hopf Burgers/KPZ evolution & inviscid Hopf-Lax convergence
  {
    const std::size_t N = 64;
    const double L = 2.0 * kPi;
    std::vector<double> h0(N);
    for (std::size_t j = 0; j < N; ++j) {
      const double x = L * static_cast<double>(j) / static_cast<double>(N);
      h0[j] = 0.6 * std::cos(x);
    }

    const auto r_visc = evolve_periodic_cole_hopf(h0, L, 0.20, 2.0);
    assert(r_visc.min_phi > 0.0);
    assert(r_visc.momentum_conservation_err < 1e-13);
    assert(r_visc.energy_evolved < r_visc.energy_initial);
    assert(r_visc.burgers_pde_max_residual < 1e-11);

    // Post-breaking (t = 2.0 > t_break = 1/0.6 = 1.67): lower viscosity steepens the Burgers shock!
    const auto r_sharp = evolve_periodic_cole_hopf(h0, L, 0.04, 2.0);
    assert(r_sharp.momentum_conservation_err < 1e-12);
    assert(r_sharp.burgers_pde_max_residual < 1e-8);
    assert(r_sharp.max_shock_gradient > r_visc.max_shock_gradient * 2.0);
    assert(r_sharp.inviscid_hopf_lax_l2_gap < r_visc.inviscid_hopf_lax_l2_gap);
  }

  std::cout << "check_cole_hopf_kpz passed all assertions.\n";
  return 0;
}
