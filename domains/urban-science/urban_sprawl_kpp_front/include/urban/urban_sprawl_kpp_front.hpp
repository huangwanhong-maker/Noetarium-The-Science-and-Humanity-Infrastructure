#pragma once

#include <klimax/fisher_kpp_traveling_wave.hpp>

namespace urban::urban_sprawl_kpp_front {

struct UrbanSprawlKppReport {
  klimax::fisher_kpp_traveling_wave::FisherKppAudit kpp{};
  bool sprawl_kpp_certified = false;
};

inline UrbanSprawlKppReport audit_urban_sprawl_kpp(double growth_r = 2.0, double diffusion_D = 2.0) {
  UrbanSprawlKppReport rep{};
  rep.kpp = klimax::fisher_kpp_traveling_wave::audit_fisher_kpp(growth_r, diffusion_D);
  rep.sprawl_kpp_certified = rep.kpp.kpp_front_certified;
  return rep;
}

}  // namespace urban::urban_sprawl_kpp_front
