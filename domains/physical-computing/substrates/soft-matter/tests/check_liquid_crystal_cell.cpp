// Checks of the liquid-crystal cell (liquid_crystal_cell.hpp), with the declared 5CB-like material, a 5 μm cell
// resolved at 99 interior points and light of 633 nm.
//
// - Below threshold (0.9 V_c) a tilted cell returns to the planar state: its retardation equals 2πΔn d/λ
//   (1e−9 relative after 60 τ_off).
// - Above threshold the steady retardation equals the first integral's quadrature at 1.2 V_c and 3 V_c (5e−4
//   relative at 99 points: the grid's error, of second order, the ratio of the errors at 49 and 99 points within 5%
//   of 4; Simpson's error on the quadrature is far smaller).
// - Switched off from a small tilt, the optical signal δ₀ − δ decays at twice the director's rate, 2/τ_off with
//   τ_off = γ₁d²/(Kπ²) (1e−3 relative: the grid's correction to the mode's rate, (πh/d)²/12, is 8e−5).
// - Switched on at 2 V_c from a tilt of 1e−6, it grows at 2/τ_on, τ_on = γ₁/(ε_a E² − Kπ²/d²) (1e−3 relative).
// - The threshold is a voltage, not a field: cells of 5 and 10 μm (49 points) both stay planar at 0.97 V_c and
//   both tilt at 1.05 V_c.

#include <cmath>
#include <numbers>

#include <calx/verification/check.hpp>
#include <physical_computing/soft_matter/liquid_crystal_cell.hpp>

using calx::verification::Suite;
namespace sm = physical_computing::soft_matter;

namespace {
void seed_tilt(sm::LiquidCrystalCell& c, double amplitude) {
  auto& th = c.tilt();
  for (std::size_t i = 0; i < th.size(); i++) th[i] = amplitude * std::sin(std::numbers::pi * (i + 1.0) / (th.size() + 1.0));
}
}  // namespace

int main() {
  Suite s;
  const sm::NematicMaterial mat;
  const std::size_t points = 99;

  {
    sm::LiquidCrystalCell c(mat, 5e-6, 633e-9, points);
    seed_tilt(c, 0.3);
    c.apply(0.9 * c.threshold_voltage(), 60 * c.off_time());
    s.check("below threshold the cell returns to the planar retardation (relative)", std::abs(c.retardation() / c.planar_retardation() - 1), 1e-9);
  }
  {
    auto steady_error = [&](std::size_t n) {
      double err = 0;
      for (double r : {1.2, 3.0}) {
        sm::LiquidCrystalCell c(mat, 5e-6, 633e-9, n);
        seed_tilt(c, 0.1);
        const double V = r * c.threshold_voltage();
        c.apply(V, 20 * c.on_time(V));
        err = std::max(err, std::abs(c.retardation() / c.steady_retardation(V) - 1));
      }
      return err;
    };
    const double e99 = steady_error(points), e49 = steady_error(49);
    s.check("steady retardation = the first integral's quadrature at 1.2 and 3 V_c (relative, 99 points)", e99, 5e-4);
    s.check("and the difference is the grid's, of second order (ratio at 49 and 99 points near 4)", std::abs(e49 / e99 / 4 - 1), 0.05);
  }
  {
    sm::LiquidCrystalCell c(mat, 5e-6, 633e-9, points);
    seed_tilt(c, 1e-3);
    const double d0 = c.planar_retardation(), t = c.off_time();
    c.apply(0, 0.5 * t);
    const double a = d0 - c.retardation();
    c.apply(0, t);
    const double b = d0 - c.retardation();
    s.check("switched off, the optical signal decays at 2/tau_off (relative)", std::abs(std::log(a / b) / t * c.off_time() / 2 - 1), 1e-3);
  }
  {
    sm::LiquidCrystalCell c(mat, 5e-6, 633e-9, points);
    seed_tilt(c, 1e-6);
    const double V = 2 * c.threshold_voltage(), t = c.on_time(V), d0 = c.planar_retardation();
    c.apply(V, 0.5 * t);
    const double a = d0 - c.retardation();
    c.apply(V, t);
    const double b = d0 - c.retardation();
    s.check("switched on at 2 V_c, it grows at 2/tau_on (relative)", std::abs(std::log(b / a) / t * c.on_time(V) / 2 - 1), 1e-3);
  }
  {
    bool ok = true;
    for (double d : {5e-6, 10e-6}) {
      for (double r : {0.97, 1.05}) {
        sm::LiquidCrystalCell c(mat, d, 633e-9, 49);
        seed_tilt(c, 1e-2);
        c.apply(r * c.threshold_voltage(), 80 * c.off_time());
        const bool tilted = c.planar_retardation() - c.retardation() > 1e-3 * c.planar_retardation();
        ok = ok && (tilted == (r > 1));
      }
    }
    s.require("cells of 5 and 10 um are planar at 0.97 V_c and tilted at 1.05 V_c", ok);
  }

  return s.done();
}
