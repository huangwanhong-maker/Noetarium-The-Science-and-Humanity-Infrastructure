#include <chemistry/aerosol/kohler.hpp>
#include "test.hpp"

using namespace chemistry::aerosol;

int main() {
  Suite s;
  // IAPWS R1-76(2014), table 1, calculated column (mN/m rounded to 0.01).
  s.check("20 C water tension", 1e3 * water_surface_tension(293.15) - 72.74, .0051);
  s.check("25 C water tension", 1e3 * water_surface_tension(298.15) - 71.97, .0051);
  s.check("100 C water tension", 1e3 * water_surface_tension(373.15) - 58.91, .0051);
  s.check("zero tension at critical temperature", water_surface_tension(647.096), 0);
  s.check("Kelvin length, diameter convention", kelvin_length_nm() - 2.099275064428526, 2e-15, "nm");
  std::array<Constituent, 2> solids{{{1., 1000., .6}, {4., 2000., 0.}}};
  auto mix = dry_mixture(solids, 800.);
  s.check("volume-weighted kappa", mix.kappa - .2, 1e-15);
  s.check("solid volume fraction", mix.volume_fraction - 3e-12, 1e-27);
  s.check("equal sphere volume closure", 800e6 * std::numbers::pi / 6 * std::pow(mix.diameter_nm * 1e-9, 3) - 3e-12,
          1e-26);

  // 55-digit derivatives and bisection of the untransformed curve in references.py.
  struct Reference {
    double d, k, rh, critical, ss, wet;
  };
  std::array<Reference, 3> cases{{{100, .3, .9, 656.7375547177952, .0021364903436431344, 149.8698624442387},
                                  {20, .01, .8, 24.239838923334332, .0766674462964065, 20.170756592552998},
                                  {250, 1.28, .99, 5346.344486804925, .0002618098536955533, 1193.2929640697903}}};
  double peak_error = 0, ss_error = 0, wet_error = 0;
  for (const auto& [d, k, rh, peak, ss, wet] : cases) {
    auto point = critical_point(d, k);
    peak_error = std::max(peak_error, relative(point.wet_nm, peak));
    ss_error = std::max(ss_error, relative(point.supersaturation, ss));
    wet_error = std::max(wet_error, relative(wet_diameter_nm(d, rh, k), wet));
  }
  s.check("high precision critical diameter", peak_error, 1e-13);
  s.check("high precision critical supersaturation", ss_error, 2e-14);
  s.check("high precision subsaturated growth", wet_error, 2e-14);
  s.require("dilute approximation converges at large growth",
            relative(dilute_supersaturation(250, 1.28), cases[2].ss) < 1e-4);
  s.require("dilute approximation fails for weakly soluble small particles",
            relative(dilute_supersaturation(20, .01), cases[1].ss) > .1);
  auto kelvin = critical_point(100, 0);
  s.check("insoluble Kelvin limit", std::log1p(kelvin.supersaturation) - kelvin_length_nm() / 100, 1e-17);
  s.check("dry limit", wet_diameter_nm(100, 0, .6) - 100, 0);
  s.check("insoluble limit below saturation", wet_diameter_nm(100, 1, 0) - 100, 0);
  s.check("Kelvin limit of log saturation", log_saturation(100, 100, 0) - kelvin_length_nm() / 100, 1e-16);
  s.require("nonphysical critical count has no inferred kappa", !activation_kappa(100, .9));
  s.require("below critical range", !activation_kappa(100, 1e-8));

  double error_d = 0, error_k = 0, error_g = 0, error_rh = 0;
  bool maximum = true, monotone = true;
  for (double d : {4., 40., 100., 400., 5000.}) {
    double last = 1.e10;
    for (double k : {.001, .01, .1, .35, .6, 1.28, 3., 6.}) {
      auto p = critical_point(d, k);
      monotone &= p.supersaturation < last;
      last = p.supersaturation;
      double peak = std::log1p(p.supersaturation);
      maximum &= log_saturation(d, p.wet_nm * .9999, k) < peak && log_saturation(d, p.wet_nm * 1.0001, k) < peak;
      error_d = std::max(error_d, relative(critical_dry_nm(p.supersaturation, k), d));
      error_k = std::max(error_k, std::abs(activation_kappa(d, p.supersaturation).value_or(-1) - k));
      double prev = d;
      for (double rh : {.2, .8, .95, .999, 1.}) {
        double wet = wet_diameter_nm(d, rh, k);
        monotone &= wet > prev && wet < p.wet_nm;
        prev = wet;
        error_g = std::max(error_g, std::abs(growth_kappa(d, wet, rh) - k));
        error_rh = std::max(error_rh, std::abs(std::exp(log_saturation(d, wet, k)) - rh));
      }
    }
  }
  s.require("stationary points are local maxima", maximum);
  s.require("monotone activation and stable humidity branch", monotone);
  s.check("dry threshold inversion", error_d, 5e-14);
  s.check("activation kappa inversion", error_k, 5e-13);
  s.check("growth kappa inversion", error_g, 2e-13);
  s.check("direct substitution into water activity curve", error_rh, 5e-12);
  s.require("reject critical temperature as droplet tension", rejects([] { kelvin_length_nm({647.096, 997, 0}); }));
  s.require("reject supercooled extrapolation of tension", rejects([] { water_surface_tension(260); }));
  s.require("reject negative solid mass", rejects([&] {
              solids[0].mass_ug_m3 = -1;
              dry_mixture(solids, 1);
            }));
  s.require("reject empty mixture", rejects([] { dry_mixture({}, 5); }));
  s.require("reject wet smaller than dry", rejects([] { log_saturation(100, 80, .3); }));
  s.require("reject dry soluble singularity", rejects([] { log_saturation(100, 100, .1); }));
  s.require("reject zero growth RH in inverse", rejects([] { growth_kappa(100, 100, 0); }));
  s.require("reject kappa outside unique branch", rejects([] { critical_point(50, 8); }));
  s.require("reject nonfinite kappa", rejects([] { critical_point(50, nan_input); }));
  s.require("reject RH in percent", rejects([] { wet_diameter_nm(160, 85, .3); }));
  s.require("reject nonpositive activation supersaturation", rejects([] { critical_dry_nm(0, .3); }));
  s.require("reject invalid dry size", rejects([] { critical_point(-2, .6); }));
  return s.done();
}
