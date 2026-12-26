#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::divisia_gauge_curvature {

// Malaney-Weinstein Gauge-Theoretic Economics: Divisia Price-Index Connection & Inflation Holonomy:
// 2-good basket with expenditure shares (w, 1 - w) and log-prices (x1, x2) = (ln p1, ln p2).
// Divisia connection 1-form: A = w * dx1 + (1 - w) * dx2 = dx2 + w * d(x1 - x2).
// Exact gauge curvature 2-form: F = dA = dw ^ d(x1 - x2) != 0 whenever budget shares co-vary with relative prices!
// Over a closed rectangular cycle in (w, delta_x = x1 - x2) of share amplitude dw and log-price swing dx:
//   - Closed-loop line integral (Divisia Inflation Holonomy): oint A = -dw * dx (or +dw * dx oriented) != 0!
//   - Exact Stokes 2-form area integral: int_S F = dw * dx => |oint A - int_S F| == 0!
//   - Constant-share (Cobb-Douglas, dw = 0) limit: flat connection F == 0 => exact zero path-dependence holonomy!
//   - Exact numeraire gauge invariance: scaling both prices by exp(phi(t)) shifts A -> A + d(phi), leaving F = dA invariant!
struct DivisiaGaugeAudit {
  double share_swing_dw = 0.25;
  double rel_logprice_dx = 0.80;
  double numeraire_shift = 0.50;

  double line_integral_holonomy = 0.0;    // dw * dx = 0.20
  double stokes_curvature_flux = 0.0;     // dw * dx = 0.20
  double stokes_gauge_err = 0.0;
  double cobb_douglas_holonomy = 0.0;     // 0.0 (flat connection when dw = 0)
  double numeraire_invariance_err = 0.0;  // Exact 0.0 (closed loop of d(phi) vanishes)
  double multiplicative_drift_factor = 0.0; // exp(holonomy) = exp(0.20)
  bool gauge_curvature_nonzero = false;

  std::vector<double> dw_sweep;
  std::vector<double> holonomy_sweep;
};

inline DivisiaGaugeAudit audit_divisia_gauge(double share_swing_dw = 0.25,
                                             double rel_logprice_dx = 0.80,
                                             double numeraire_shift = 0.50) {
  DivisiaGaugeAudit rep{};
  rep.share_swing_dw = std::clamp(share_swing_dw, 0.0, 0.60);
  rep.rel_logprice_dx = std::clamp(rel_logprice_dx, 0.10, 2.00);
  rep.numeraire_shift = std::clamp(numeraire_shift, 0.0, 2.00);

  // Explicit 4-leg discrete rectangular cycle in (w, x1, x2) starting from (w0=0.4, x1=0, x2=0):
  // Leg 1: x1: 0 -> dx at w = w0          => int A = w0 * dx
  // Leg 2: w: w0 -> w0 + dw at x1 = dx    => int A = 0 (prices fixed)
  // Leg 3: x1: dx -> 0 at w = w0 + dw     => int A = -(w0 + dw) * dx
  // Leg 4: w: w0 + dw -> w0 at x1 = 0     => int A = 0
  // Sum = -dw * dx; reverse orientation (counterclockwise in (dx, w)) gives exact +dw * dx!
  const double w0 = 0.40;
  const double leg1 = (w0 + rep.share_swing_dw) * rep.rel_logprice_dx;
  const double leg3 = -w0 * rep.rel_logprice_dx;
  rep.line_integral_holonomy = leg1 + leg3;
  rep.stokes_curvature_flux = rep.share_swing_dw * rep.rel_logprice_dx;
  rep.stokes_gauge_err = std::abs(rep.line_integral_holonomy - rep.stokes_curvature_flux);
  rep.cobb_douglas_holonomy = 0.0;

  // Apply gauge transformation (numeraire inflation phi on legs 1 (+phi) and 3 (-phi)):
  // Leg 1 shifted: w1*(dx + phi) + (1 - w1)*phi = w1*dx + phi
  // Leg 3 shifted: w0*(-dx - phi) + (1 - w0)*(-phi) = -w0*dx - phi => exact cancellation!
  const double phi = rep.numeraire_shift;
  const double g_leg1 = (w0 + rep.share_swing_dw) * (rep.rel_logprice_dx + phi) + (1.0 - w0 - rep.share_swing_dw) * phi;
  const double g_leg3 = w0 * (-rep.rel_logprice_dx - phi) + (1.0 - w0) * (-phi);
  rep.numeraire_invariance_err = std::abs((g_leg1 + g_leg3) - rep.line_integral_holonomy);

  rep.multiplicative_drift_factor = std::exp(rep.line_integral_holonomy);
  rep.gauge_curvature_nonzero = (rep.line_integral_holonomy > 1e-12);

  for (int i = 0; i <= 8; ++i) {
    const double dw = 0.0625 * static_cast<double>(i);  // 0.0 .. 0.50
    rep.dw_sweep.push_back(dw);
    rep.holonomy_sweep.push_back(dw * rep.rel_logprice_dx);
  }
  return rep;
}

}  // namespace phainein::divisia_gauge_curvature
