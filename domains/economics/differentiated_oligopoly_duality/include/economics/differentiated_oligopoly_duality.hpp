#pragma once

#include <hermeneia/cournot_bertrand_duality.hpp>

namespace economics::differentiated_oligopoly_duality {

struct OligopolyDualityReport {
  hermeneia::cournot_bertrand_duality::CournotBertrandAudit duality{};
  bool oligopoly_duality_certified = false;
};

inline OligopolyDualityReport audit_oligopoly_duality(double market_M = 12.0, double gamma = 0.50) {
  OligopolyDualityReport rep{};
  rep.duality = hermeneia::cournot_bertrand_duality::audit_cournot_bertrand(market_M, gamma);
  rep.oligopoly_duality_certified = rep.duality.duality_certified;
  return rep;
}

}  // namespace economics::differentiated_oligopoly_duality
