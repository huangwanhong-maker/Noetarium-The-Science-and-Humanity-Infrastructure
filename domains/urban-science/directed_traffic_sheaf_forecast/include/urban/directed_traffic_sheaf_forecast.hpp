#pragma once

#include <ploke/directed_sheaf_laplacian.hpp>

namespace urban::directed_traffic_sheaf_forecast {

struct DirectedTrafficSheafReport {
  ploke::directed_sheaf_laplacian::DirectedSheafAudit sheaf{};
  bool directed_sheaf_certified = false;
};

inline DirectedTrafficSheafReport audit_directed_traffic_sheaf(double twist_theta = 0.7853981633974483) {
  DirectedTrafficSheafReport rep{};
  rep.sheaf = ploke::directed_sheaf_laplacian::audit_directed_sheaf(twist_theta);
  rep.directed_sheaf_certified =
      (rep.sheaf.rayleigh_verification_err < 1e-12 &&
       std::abs(rep.sheaf.spectral_trace - 8.0) < 1e-12 &&
       std::abs(rep.sheaf.trivial_lambda_min) < 1e-12);
  return rep;
}

}  // namespace urban::directed_traffic_sheaf_forecast
