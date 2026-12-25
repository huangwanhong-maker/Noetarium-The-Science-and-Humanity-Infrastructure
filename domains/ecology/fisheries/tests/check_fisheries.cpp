// Checks of ecology::fisheries: Schaefer (1954) exact MSY & overfishing collapse threshold, Beverton-Holt monotone
// saturation, and Ricker (1954) period-doubling bifurcation route from stable fixed point to 2-cycle and chaos.

#include <ecology/fisheries/fisheries.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace ef = ecology::fisheries;

int main() {
  calx::verification::Suite s;

  // ---- 1. Schaefer Surplus Production Exact MSY & Overfishing Collapse
  ef::SchaeferParams sp{0.6, 1000.0, 0.01};
  const auto ref = ef::schaefer_reference_points(sp);
  s.check("Schaefer B_MSY == K/2 = 500 and MSY == rK/4 = 150",
          std::fabs(ref.B_msy - 500.0) + std::fabs(ref.msy - 150.0), 1e-12);

  const auto eq_msy = ef::schaefer_equilibrium(sp, ref.E_msy);
  const auto eq_lo  = ef::schaefer_equilibrium(sp, ref.E_msy - 5.0);
  const auto eq_hi  = ef::schaefer_equilibrium(sp, ref.E_msy + 5.0);
  const auto eq_col = ef::schaefer_equilibrium(sp, ref.E_collapse + 1.0);
  s.check("equilibrium yield at E_MSY equals exact MSY", eq_msy.yield - ref.msy, 1e-12);
  s.require("yield at E_MSY strictly beats lower and higher fishing efforts; E > r/q collapses stock",
            eq_msy.yield > eq_lo.yield && eq_msy.yield > eq_hi.yield && eq_col.collapsed && eq_col.biomass == 0.0);

  // ---- 2. Beverton-Holt Monotone Saturation
  const double bh1 = ef::beverton_holt_recruits(10.0, 4.0, 0.02);
  const double bh2 = ef::beverton_holt_recruits(1000.0, 4.0, 0.02);
  s.require("Beverton-Holt recruitment increases monotonically toward asymptote alpha / beta = 200",
            bh2 > bh1 && bh2 < 200.0 && bh2 > 190.0);

  // ---- 3. Ricker Period-Doubling Route to Chaos
  const auto r_fixed = ef::simulate_ricker_attractor(1.5, 1.0);  // r < 2 -> stable equilibrium S* = K = 1
  const auto r_2cyc  = ef::simulate_ricker_attractor(2.2, 1.0);  // 2 < r < 2.526 -> 2-cycle (negative Lyapunov)
  const auto r_chaos = ef::simulate_ricker_attractor(3.1, 1.0);  // r > 2.692 -> deterministic chaos (Lyapunov > 0!)
  s.check("Ricker r = 1.5 converges to exact carrying capacity S* = 1.0",
          std::fabs(r_fixed.max_val - 1.0) + std::fabs(r_fixed.min_val - 1.0), 1e-6);
  s.require("Ricker r = 2.2 bifurcates into periodic oscillation (spread > 0.5, Lyapunov < 0)",
            (r_2cyc.max_val - r_2cyc.min_val) > 0.5 && r_2cyc.lyapunov_exponent < 0.0);
  s.require("Ricker r = 3.1 enters deterministic chaos (positive Lyapunov exponent > 0.15)",
            r_chaos.lyapunov_exponent > 0.15 && (r_chaos.max_val - r_chaos.min_val) > 2.0);

  return s.done();
}
