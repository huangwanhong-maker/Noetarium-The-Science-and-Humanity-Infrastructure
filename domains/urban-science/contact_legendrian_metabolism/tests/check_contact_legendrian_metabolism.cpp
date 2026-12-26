#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/contact_legendrian_metabolism.hpp>

int main() {
  const auto r = urban::contact_legendrian_metabolism::audit_contact_metabolism(1.0, 4.0, 2.0);
  assert(r.contact_metabolism_certified);
  assert(std::abs(r.contact.internal_energy_U - 8.0) < 1e-14);
  return 0;
}
