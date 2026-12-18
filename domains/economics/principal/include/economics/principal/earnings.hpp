// Decompose a total outcome that equals zero outside selection.
// Valid for earnings if nonemployment implies zero earnings. Invalid
// for an undefined wage or a missing survey response coded as zero.
#pragma once

#include "effects.hpp"

namespace economics::principal {
struct Earnings {
  double control, offer; // per target person, including people not employed
  Bounds always;         // contribution of the always-employed per target person
  Bounds switching;      // contribution of entrants less that of leavers
  double difference() const { return detail::finite(static_cast<long double>(offer) - control); }
};

inline Earnings earnings(const Study& study) {
  if (study.is_confidence_region())
    throw std::invalid_argument("principal: earnings accounting requires specified margins");
  detail::Real a = 0, b = 0;
  for (const auto& g : study.cells()) {
    for (const auto& x : g.control.bottom)
      a += g.weight * x.value * x.mass;
    for (const auto& y : g.offer.bottom)
      b += g.weight * y.value * y.mass;
  }
  const auto complement = [&](Endpoint x) {
    x.value = detail::finite(b - a - x.value);
    return x;
  };
  // Maximize the *numerator* over all admissible masses. A zero
  // common mass is valid for accounting even if its mean is undefined.
  const Bounds always{detail::endpoint(study, false, detail::means, false),
                      detail::endpoint(study, true, detail::means, false)};
  return {detail::finite(a), detail::finite(b), always, {complement(always.upper), complement(always.lower)}};
}
} // namespace economics::principal
