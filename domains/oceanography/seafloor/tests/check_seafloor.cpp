#include <calx/verification/check.hpp>
#include <oceanography/seafloor/seafloor.hpp>

#include <cmath>

int main() {
  using namespace oceanography::seafloor;
  calx::verification::Suite s;

  // 1. Half-space square-root-of-age depth law (Parsons-Sclater ~350 m/sqrt(Myr))
  {
    const double c_sub = halfspace_subsidence_coeff_m_sqrtMyr();
    s.require("half-space subsidence coefficient near 350 m / sqrt(Myr)",
              c_sub > 330.0 && c_sub < 375.0);
    s.require("ridge crest age 0 equals exact d_r == 2500 m",
              std::fabs(halfspace_depth_m(0.0) - 2500.0) < 1e-12);
    s.require("half-space depth strictly increases with seafloor age",
              halfspace_depth_m(50.0) > halfspace_depth_m(10.0) &&
              halfspace_depth_m(10.0) > halfspace_depth_m(1.0));
  }

  // 2. Conductive seafloor heat flow q(t) ~ 470-510 / sqrt(t_Myr) mW/m^2
  {
    const double q1   = halfspace_heat_flow_mW_m2(1.0);
    const double q100 = halfspace_heat_flow_mW_m2(100.0);
    s.require("1-Myr seafloor heat flow near 470-510 mW/m^2", q1 > 460.0 && q1 < 520.0);
    s.require("exact inverse-sqrt-age heat-flow scaling q(1)/q(100) == 10.0",
              std::fabs(q1 / q100 - 10.0) < 1e-13);
  }

  // 3. Cooling-plate Fourier series matches half-space when young and flattens asymptotically when old
  {
    const double d_hs_20 = halfspace_depth_m(20.0);
    const double d_pl_20 = plate_model_depth_m(20.0);
    const double d_hs_160 = halfspace_depth_m(160.0);
    const double d_pl_160 = plate_model_depth_m(160.0);
    const double d_inf = plate_asymptotic_depth_m();

    s.require("cooling plate matches half-space within 1% for young 20-Myr crust",
              std::fabs(d_pl_20 - d_hs_20) / d_hs_20 < 0.01);
    s.require("cooling plate flattens strictly shallower than half-space at 160 Myr and stays below d_inf",
              d_pl_160 < d_hs_160 - 500.0 && d_pl_160 < d_inf && d_pl_160 > 5800.0);
    s.require("Parsons-Sclater plate time constant tau_0 near 62.8 Myr",
              std::fabs(plate_time_constant_Myr() - 62.8) < 1.5);
  }

  return s.done();
}
