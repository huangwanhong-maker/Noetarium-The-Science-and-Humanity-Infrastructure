#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/contact_thermodynamics.hpp>

int main() {
  const auto r = ploke::contact_thermodynamics::audit_contact_thermo(1.0, 4.0, 2.0);
  assert(r.legendrian_manifold_certified);
  assert(std::abs(r.internal_energy_U - 8.0) < 1e-14);
  assert(std::abs(r.temperature_T - 4.0) < 1e-14);
  assert(std::abs(r.pressure_P - 4.0) < 1e-14);
  assert(std::abs(r.helmholtz_F - (-8.0)) < 1e-14);
  assert(r.euler_residual < 1e-14);
  assert(r.gibbs_duhem_residual < 1e-14);
  assert(std::abs(r.hessian_det) < 1e-13);
  assert(std::abs(r.hessian_trace - 5.0) < 1e-14);
  return 0;
}
