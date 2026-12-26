#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/hawkes_orderbook_branching.hpp>

int main() {
  const auto r = economics::hawkes_orderbook_branching::audit_orderbook_hawkes(2.0, 3.0, 5.0);
  assert(r.orderbook_hawkes_certified);
  assert(std::abs(r.hawkes.asymptotic_fano_factor - 6.25) < 1e-14);
  return 0;
}
