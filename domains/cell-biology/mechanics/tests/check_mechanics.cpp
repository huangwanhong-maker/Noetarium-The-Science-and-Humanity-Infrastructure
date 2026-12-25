#include <calx/verification/check.hpp>
#include <cell_biology/mechanics/mechanics.hpp>

#include <cmath>

int main() {
  using namespace cell_biology::mechanics;
  calx::verification::Suite s;

  // 1. Marko-Siggia WLC elasticity: zero force at zero extension, exact small-extension Hooke limit, stiffening near r -> 1
  {
    const double Lp_dna = 50.0e-9;   // 50 nm persistence length (dsDNA)
    const double L_dna  = 1.0e-6;    // 1 um contour length
    const double f0 = wlc_force_N(0.0, Lp_dna);
    s.require("WLC zero force at zero extension", std::fabs(f0) < 1e-30);

    const double eps = 1e-5;
    const double k_num = wlc_force_N(eps, Lp_dna) / (eps * L_dna);
    const double k_exact = wlc_entropic_stiffness_N_m(L_dna, Lp_dna);
    s.require("WLC small-extension stiffness matches exact 3 kT / (2 L Lp) to < 1e-4",
              std::fabs(k_num - k_exact) / k_exact < 1e-4);

    // High-extension stiffening: F(0.95) >> F(0.50)
    s.require("WLC exhibits strong entropic stiffening as x/L -> 1",
              wlc_force_N(0.95, Lp_dna) > 50.0 * wlc_force_N(0.50, Lp_dna));
  }

  // 2. Cytoskeletal Euler buckling: microtubule (Lp ~ 5 mm) vastly stiffer than F-actin (Lp ~ 17 um)
  {
    const double f_actin = filament_buckling_force_N(2.0e-6, 17.0e-6);
    const double f_mt    = filament_buckling_force_N(2.0e-6, 5.0e-3);
    s.require("2-um F-actin Euler buckling load ~0.17 pN", f_actin > 1.0e-13 && f_actin < 3.0e-13);
    s.require("2-um microtubule buckling load > 200x stiffer than F-actin", f_mt > 200.0 * f_actin);
    // Inverse-square length scaling: doubling length quarters buckling force identically
    const double f_mt_2 = filament_buckling_force_N(4.0e-6, 5.0e-3);
    s.require("Euler buckling scales strictly as L^-2",
              std::fabs(f_mt / f_mt_2 - 4.0) < 1e-13);
  }

  // 3. Molecular motor (kinesin-1) load-velocity thermodynamics, exact stall zero & peak mechanical power
  {
    const MotorParams kin;
    const double f_stall = motor_stall_force_N(kin);
    const double f_thermo = motor_thermodynamic_stall_N(kin);
    const auto p_zero  = evaluate_motor(0.0, kin);
    const auto p_stall = evaluate_motor(f_stall, kin);
    const auto p_over  = evaluate_motor(f_stall * 1.15, kin);
    const auto p_peak  = motor_peak_power(kin);

    s.require("kinesin-1 unloaded velocity near 800 nm/s",
              std::fabs(p_zero.velocity_m_s - 800.0e-9) < 2.0e-9);
    s.require("kinesin-1 kinetic stall force in 4..8 pN range and below ATP thermodynamic bound",
              f_stall > 4.0e-12 && f_stall < 8.0e-12 && f_stall < f_thermo);
    s.require("exact zero velocity at kinetic stall force F_stall",
              std::fabs(p_stall.velocity_m_s) < 1e-20);
    s.require("super-stall load reverses motor velocity (v < 0)", p_over.velocity_m_s < 0.0);
    s.require("peak mechanical power strictly positive and below stall",
              p_peak.mechanical_power_W > 0.0 && p_peak.force_N > 0.0 && p_peak.force_N < f_stall);
    s.require("thermodynamic efficiency at stall strictly <= 1", p_stall.thermo_efficiency < 1.0);
  }

  return s.done();
}
