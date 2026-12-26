#pragma once

#include <klimax/rough_volatility_volterra.hpp>

namespace economics::rough_heston_microstructure {

struct RoughHestonReport {
  klimax::rough_volatility_volterra::RoughVolAudit rough{};
  bool rough_heston_certified = false;
};

inline RoughHestonReport audit_rough_heston(double hurst_H = 0.25, double skew_c = 1.0, double horizon_T = 1.0) {
  RoughHestonReport rep{};
  rep.rough = klimax::rough_volatility_volterra::audit_rough_volterra(hurst_H, skew_c, horizon_T);
  rep.rough_heston_certified = rep.rough.rough_vol_certified;
  return rep;
}

}  // namespace economics::rough_heston_microstructure
