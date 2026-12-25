// Checks of developmental_biology::patterning: synthesis-diffusion-decay morphogen gradient, Wolpert French Flag
// boundaries, exact Turing / Gierer-Meinhardt instability criterion, and 1D PDE spatial pattern emergence vs flat decay.

#include <developmental_biology/patterning/patterning.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace dp = developmental_biology::patterning;

int main() {
  calx::verification::Suite s;

  // ---- 1. SDD Morphogen Gradient & Wolpert French Flag
  dp::MorphogenParams mp{1.0, 10.0, 0.001};  // lambda = sqrt(10 / 0.001) = 100 um
  s.check("morphogen decay length equals exact sqrt(D/k) = 100 um", dp::morphogen_decay_length(mp) - 100.0, 1e-12);
  const double c0 = dp::morphogen_concentration(0.0, mp);
  const double c_lam = dp::morphogen_concentration(100.0, mp);
  s.check("at x = lambda, concentration decays by exact factor 1/e", c_lam / c0 - std::exp(-1.0), 1e-14);
  const double x_half = dp::french_flag_boundary(0.5 * c0, mp);
  s.check("French Flag 50% boundary equals exact lambda * ln(2)", x_half - 100.0 * std::log(2.0), 1e-12);

  // ---- 2. Turing (1952) / Gierer-Meinhardt (1972) Instability vs Equal-Diffusivity Homogeneous Stability
  dp::GiererMeinhardtParams gm_turing;  // D_u = 0.01, D_v = 0.50 -> 50x inhibitor diffusivity!
  const auto ana_t = dp::analyze_turing_instability(gm_turing);
  s.require("Gierer-Meinhardt with D_v = 50 D_u is homogeneously stable yet Turing-unstable",
            ana_t.trace_homog < 0.0 && ana_t.det_homog > 0.0 && ana_t.turing_unstable && ana_t.max_growth_rate > 0.0);

  const auto pat_t = dp::simulate_turing_1d(gm_turing, 64, 12.0, 25.0, 0.002);
  s.require("1D Turing PDE spontaneously breaks symmetry into periodic morphogen peaks from 2% noise",
            pat_t.spatial_amplitude_u > 1.5 && pat_t.peak_count >= 2);

  // Equal diffusivity (D_v == D_u = 0.05) MUST NOT form Turing patterns!
  dp::GiererMeinhardtParams gm_equal = gm_turing;
  gm_equal.D_u = 0.05; gm_equal.D_v = 0.05;
  const auto ana_eq = dp::analyze_turing_instability(gm_equal);
  const auto pat_eq = dp::simulate_turing_1d(gm_equal, 64, 12.0, 15.0, 0.002);
  s.require("equal diffusivity (D_u == D_v) is Turing-stable and damps spatial perturbations flat",
            !ana_eq.turing_unstable && pat_eq.spatial_amplitude_u < 1e-3);

  return s.done();
}
