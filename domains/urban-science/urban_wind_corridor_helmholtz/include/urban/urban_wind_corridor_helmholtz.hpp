#pragma once

#include <ploke/hodge_magnetic_helmholtz.hpp>

namespace urban::urban_wind_corridor_helmholtz {

struct WindHelmholtzReport {
  ploke::hodge_magnetic_helmholtz::TorusHelmholtzAudit helmholtz{};
  bool wind_helmholtz_certified = false;
};

inline WindHelmholtzReport audit_wind_helmholtz(double grad_amp = 1.0,
                                                double curl_amp = 1.0,
                                                double harm_x = 1.5,
                                                double harm_y = 0.5) {
  WindHelmholtzReport rep{};
  rep.helmholtz = ploke::hodge_magnetic_helmholtz::audit_torus_helmholtz(grad_amp, curl_amp, harm_x, harm_y);
  rep.wind_helmholtz_certified = rep.helmholtz.helmholtz_certified;
  return rep;
}

}  // namespace urban::urban_wind_corridor_helmholtz
