#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/differentiated_oligopoly_duality.hpp>

int main() {
  const auto r = economics::differentiated_oligopoly_duality::audit_oligopoly_duality(12.0, 0.50);
  assert(r.oligopoly_duality_certified && !r.duality.complements_reversal);
  return 0;
}
