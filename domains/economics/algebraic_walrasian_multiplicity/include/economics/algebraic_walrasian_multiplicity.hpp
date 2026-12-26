#pragma once

#include <hermeneia/bezout_nash_algebraic.hpp>

namespace economics::algebraic_walrasian_multiplicity {

struct WalrasianMultiplicityReport {
  hermeneia::bezout_nash_algebraic::WalrasianAlgebraicAudit walras{};
  bool walrasian_index_certified = false;
};

inline WalrasianMultiplicityReport audit_walrasian_multiplicity(double linear_a = 3.0, double shift_b = 0.0) {
  WalrasianMultiplicityReport rep{};
  rep.walras = hermeneia::bezout_nash_algebraic::audit_walrasian_cubic(linear_a, shift_b);
  rep.walrasian_index_certified = rep.walras.index_theorem_certified;
  return rep;
}

}  // namespace economics::algebraic_walrasian_multiplicity
