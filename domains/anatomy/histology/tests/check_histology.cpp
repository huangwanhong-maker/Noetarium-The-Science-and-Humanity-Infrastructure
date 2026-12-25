#include <calx/verification/check.hpp>
#include <anatomy/histology/histology.hpp>

#include <cmath>

int main() {
  using namespace anatomy::histology;
  calx::verification::Suite s;

  // 1. Delesse-Weibel unbiased stereology identities
  {
    const auto st = delesse_weibel_stereology(350.0, 1000.0, 140.0, 0.02);
    s.require("Delesse volume fraction V_V == 0.35 and complement == 0.65",
              std::fabs(st.volume_fraction_VV - 0.35) < 1e-15 &&
              std::fabs(st.complement_VV - 0.65) < 1e-15);
    s.require("Buffon-Weibel surface density S_V == 2 I / L == 14000 m^-1",
              std::fabs(st.surface_density_SV - 14000.0) < 1e-10);
    s.require("Cauchy-Crofton mean chord length L_bar == 4 V_V / S_V == 100 um",
              std::fabs(st.mean_chord_length_m - 1.0e-4) < 1e-14);
  }

  // 2. Krogh (1919) tissue cylinder exact radial oxygen diffusion boundary conditions & PDE check
  {
    const KroghCylinderParams kp;
    const double p_wall = krogh_po2_mmHg(kp.capillary_radius_um, kp);
    const double p_edge = krogh_po2_mmHg(kp.tissue_radius_um, kp);
    const double grad_edge = krogh_radial_gradient_mmHg_um(kp.tissue_radius_um, kp);

    s.require("Krogh capillary wall boundary P(r_c) == P_c exact",
              std::fabs(p_wall - kp.capillary_po2_mmHg) < 1e-14);
    s.require("Krogh outer boundary satisfies exact zero flux dP/dr|_{R_t} == 0",
              std::fabs(grad_edge) < 1e-15);
    s.require("tissue PO2 decreases monotonically from capillary wall to outer boundary",
              p_edge < p_wall && p_edge > 0.0);

    // Numerical Laplacian check: (K / r) d/dr (r dP/dr) == M_0 at r = 15 um
    const double r0 = 15.0;
    const double dr = 1e-3;
    const double rp = (r0 + dr) * krogh_radial_gradient_mmHg_um(r0 + dr, kp);
    const double rm = (r0 - dr) * krogh_radial_gradient_mmHg_um(r0 - dr, kp);
    // Convert um^-2 -> cm^-2 via 1e8
    const double lap = (kp.krogh_diffusivity_K / r0) * ((rp - rm) / (2.0 * dr)) * 1.0e8;
    s.require("Krogh exact solution satisfies radial Poisson PDE (K/r) d/dr(r dP/dr) == M_0",
              std::fabs(lap - kp.metabolic_rate_M0) / kp.metabolic_rate_M0 < 1e-6);

    // Higher metabolic demand M_0 strictly lowers tissue PO2 at R_t
    KroghCylinderParams kp_ex = kp;
    kp_ex.metabolic_rate_M0 *= 2.0;
    s.require("doubling metabolic O2 demand strictly lowers tissue PO2",
              krogh_po2_mmHg(kp_ex.tissue_radius_um, kp_ex) < p_edge);
  }

  // 3. Weibel morphometric pulmonary barrier diffusing capacity (~715 mL / (min mmHg))
  {
    const double dt = weibel_barrier_diffusing_capacity(130.0, 0.6);
    s.require("Weibel human alveolar membrane capacity near 715 mL / (min mmHg)",
              std::fabs(dt - 715.0) < 1e-9);
  }

  return s.done();
}
