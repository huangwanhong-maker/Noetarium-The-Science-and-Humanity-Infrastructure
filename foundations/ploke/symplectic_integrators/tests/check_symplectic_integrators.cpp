#include <ploke/symplectic_integrators.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace ploke::symplectic_integrators;

int main() {
  // 1. Exact Yoshida algebraic identities
  assert(std::abs(2.0 * kYoshidaW1 + kYoshidaW0 - 1.0) < 1e-15);
  assert(std::abs(2.0 * kYoshidaW1 * kYoshidaW1 * kYoshidaW1 +
                  kYoshidaW0 * kYoshidaW0 * kYoshidaW0) < 1e-14);

  // 2. 2D Kepler Noether & symplecticity benchmark
  const auto kep = audit_kepler_noether(0.5, 0.03, 500);
  assert(std::abs(kep.initial_energy - (-0.5)) < 1e-14);
  assert(kep.verlet_max_noether_L_err < 1e-13);
  assert(kep.yoshida4_max_noether_L_err < 1e-13);
  assert(kep.yoshida4_max_energy_err < 1e-5);
  assert(kep.yoshida4_max_energy_err < kep.verlet_max_energy_err * 0.05);
  assert(kep.euler_max_energy_err > kep.verlet_max_energy_err * 20.0);
  assert(kep.yoshida_symplectic_form_err < 1e-8);
  assert(kep.yoshida_det_err < 1e-8);
  assert(kep.euler_det_err > 1e-4);

  // 3. Implicit midpoint exact quadratic energy conservation on harmonic oscillator
  PhasePoint z{{1.2}, {0.7}};
  const double H0 = 0.5 * (z.q[0] * z.q[0] + z.p[0] * z.p[0]);
  auto gT = [](const std::vector<double>& p) { return p; };
  auto gV = [](const std::vector<double>& q) { return q; };
  for (int i = 0; i < 200; ++i) {
    z = step_implicit_midpoint(z, 0.25, gT, gV);
  }
  const double H1 = 0.5 * (z.q[0] * z.q[0] + z.p[0] * z.p[0]);
  assert(std::abs(H1 - H0) < 1e-12);

  const auto sym_mid = audit_symplecticity(z, [&](const PhasePoint& pt) {
    return step_implicit_midpoint(pt, 0.25, gT, gV);
  });
  assert(sym_mid.is_symplectic);
  assert(sym_mid.symplectic_form_error < 1e-8);

  return 0;
}
