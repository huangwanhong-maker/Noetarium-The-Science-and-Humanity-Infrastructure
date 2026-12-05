#include <calx/verification/check.hpp>
#include <climate/two_layer/two_layer.hpp>

#include <cmath>
#include <vector>

namespace tl = climate::two_layer;

int main() {
  calx::verification::Suite suite;
  const tl::TwoLayerParams p; // Geoffroy et al. (2013) Part II CMIP5 mean

  // 1. Exact closed-form Geoffroy et al. (2013) Part I (epsilon = 1.0):
  //    tau_f = 3.883 yr, tau_s = 241.59 yr, ECS = 3.274 K, TCR = 2.0137 K (survey §1.2)
  tl::TwoLayerParams p1 = p;
  p1.epsilon = 1.0;
  const auto m1 = tl::solve_modes(p1);
  suite.check("Part I a_f + a_s == 1", (m1.a_f + m1.a_s) - 1.0, 1e-12);
  suite.check("Part I tau_f ~ 3.88 yr", m1.tau_f - 3.883, 0.01, "yr");
  suite.check("Part I tau_s ~ 241.6 yr", m1.tau_s - 241.59, 0.05, "yr");
  suite.check("Part I ECS ~ 3.274 K", m1.ecs - (3.7 / 1.13), 1e-12, "K");
  suite.check("Part I TCR ~ 2.014 K", m1.tcr_70 - 2.0137, 0.005, "K");

  // 1b. Part II (epsilon = 1.28) preserves exact modal sum & ECS while shortening tau_f
  const auto m2 = tl::solve_modes(p);
  suite.check("Part II a_f + a_s == 1", (m2.a_f + m2.a_s) - 1.0, 1e-12);
  suite.require("Part II efficacy > 1 shifts tau_f faster and tau_s slower",
                m2.tau_f < m1.tau_f && m2.tau_s > m1.tau_s);

  // 2. Gregory regression bias under efficacy = 1.28 (abrupt 4xCO2 -> 2*F2x = 7.4 W/m^2)
  const auto greg = tl::gregory_regression_abrupt(p, 2.0 * p.F2x, 150);
  suite.check("true 4xCO2 Teq ~ 6.55 K", greg.true_T_eq - 6.54867, 1e-3, "K");
  suite.require("Gregory regression underestimates Teq by ~6-8%",
                greg.fractional_bias < -0.05 && greg.fractional_bias > -0.09);

  // When efficacy == 1, Gregory regression must recover exact Teq with zero bias.
  tl::TwoLayerParams p_unit = p;
  p_unit.epsilon = 1.0;
  const auto greg_unit = tl::gregory_regression_abrupt(p_unit, 2.0 * p.F2x, 150);
  suite.check("epsilon=1 zero Gregory bias", greg_unit.fractional_bias, 1e-10);

  // 3. RK4 simulator matches analytical step solution to < 1e-6 K and beats naive instantaneous baseline.
  std::vector<double> F(101, p.F2x);
  const auto sim = tl::simulate(p, F, 1.0);
  double max_err = 0.0;
  double sse_model = 0.0;
  double sse_naive = 0.0;
  for (std::size_t t = 0; t <= 100; ++t) {
    const auto exact = tl::step_response_exact(p, p.F2x, static_cast<double>(t));
    const double e = std::fabs(sim.T[t] - exact.T);
    if (e > max_err) max_err = e;
    sse_model += e * e;
    const double en = sim.naive_instantaneous_eq[t] - exact.T;
    sse_naive += en * en;
  }
  suite.check("RK4 vs analytical step max error", max_err, 1e-6, "K");
  suite.require("two-layer model strictly outperforms naive instantaneous-eq baseline",
                sse_model < 1e-8 * sse_naive);

  return suite.done();
}
