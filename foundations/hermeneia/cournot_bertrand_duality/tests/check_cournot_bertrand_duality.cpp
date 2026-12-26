#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/cournot_bertrand_duality.hpp>

int main() {
  const auto s = hermeneia::cournot_bertrand_duality::audit_cournot_bertrand(12.0, 0.50);
  assert(s.duality_certified && !s.complements_reversal);
  assert(std::abs(s.cournot_profit - 23.04) < 1e-13);
  assert(std::abs(s.bertrand_profit - (64.0 / 3.0)) < 1e-13);
  assert(std::abs(s.profit_gap_C_minus_B - (128.0 / 75.0)) < 1e-13);
  assert(s.singh_vives_identity_err < 1e-13);

  const auto c = hermeneia::cournot_bertrand_duality::audit_cournot_bertrand(12.0, -0.50);
  assert(c.duality_certified && c.complements_reversal);
  assert(std::abs(c.cournot_profit - 64.0) < 1e-13);
  assert(std::abs(c.bertrand_profit - 69.12) < 1e-13);
  return 0;
}
