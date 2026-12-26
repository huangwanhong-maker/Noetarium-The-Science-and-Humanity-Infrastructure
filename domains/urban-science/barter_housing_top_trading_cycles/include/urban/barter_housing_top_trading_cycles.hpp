#pragma once

#include <hermeneia/kidney_exchange_cycles.hpp>

namespace urban::barter_housing_top_trading_cycles {

struct BarterHousingTtcReport {
  hermeneia::kidney_exchange_cycles::KidneyTtcAudit ttc{};
  bool housing_ttc_certified = false;
};

inline BarterHousingTtcReport audit_barter_housing_ttc(int cycle_mode = 0) {
  BarterHousingTtcReport rep{};
  rep.ttc = hermeneia::kidney_exchange_cycles::audit_kidney_ttc(cycle_mode);
  rep.housing_ttc_certified = rep.ttc.ttc_unique_core_certified;
  return rep;
}

}  // namespace urban::barter_housing_top_trading_cycles
