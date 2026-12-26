#pragma once

#include <klimax/curie_weiss_mean_field.hpp>

namespace economics::herding_curie_weiss_magnetization {

struct HerdingCurieWeissReport {
  klimax::curie_weiss_mean_field::CurieWeissAudit curie_weiss{};
  bool herding_curie_weiss_certified = false;
};

inline HerdingCurieWeissReport audit_herding_curie_weiss(double beta = 1.5, double coupling_J = 1.0) {
  HerdingCurieWeissReport rep{};
  rep.curie_weiss = klimax::curie_weiss_mean_field::audit_curie_weiss(beta, coupling_J);
  rep.herding_curie_weiss_certified = rep.curie_weiss.curie_weiss_certified;
  return rep;
}

}  // namespace economics::herding_curie_weiss_magnetization
