// Checks of chemistry as an external control field (field_control.hpp).
//
// - The counting statistics by tilted monodromy, applied to a constant driven ring as if it were periodic, equal
//   physis's current statistics: mean and variance per period within 10⁻⁷ relative (the central differences in χ),
//   entropy production within 10⁻¹⁰.
// - The context switch round the circle R = 1.2: ∮A·dλ is the manuscript's Stokes integral 0.124775 (within 10⁻⁶,
//   its six digits) and changes sign exactly with the orientation.
// - The exact master equation at T = 2000 (8000 steps a period, third period): the charges 0.125572 and −0.123971
//   the manuscript reports, within 10⁻⁶.
// - The asymmetry between the two orientations is the even part C/T: T (Q₊ + Q₋)/2 is the same at T = 1000 and
//   T = 2000 within 10⁻³ relative.
// - The counting statistics' mean per period (2000 and 4000 steps a period, extrapolated by Richardson since the
//   midpoint exponential's error is second order in the step) equals the master equation's charge within 10⁻⁶;
//   the variance per period doubles from T = 1000 to T = 2000 (within 1%), while the charge does not.
// - The clocked pump at ω = 0.5, 1, 2, 3 (720 steps a period): the stationary ratio σD/J² is below 1, the engine's
//   claim of a violation (the stationary bound is 2); the periodic ratio σD/(J − ω∂_ωJ)² is at least 2 (Koyuk
//   and Seifert).

#include <physical_computing/chemical/field_control.hpp>

#include <calx/verification/check.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;

int main() {
  calx::verification::Suite s;

  {
    calx::linalg::Matrix k(3);
    k(0, 1) = 2, k(1, 2) = 1.5, k(2, 0) = 3, k(1, 0) = 0.5, k(2, 1) = 0.7, k(0, 2) = 0.4;
    const auto d = chemical::ClockedPump::cycles();
    const auto cs = physis::statistical_mechanics::current_statistics(k, d);
    const double T = 5;
    const auto ps = chemical::periodic_statistics([&](double) { return k; }, d, T, 10);
    const double e = std::max({std::fabs(ps.mean / (cs.mean_rate * T) - 1), std::fabs(ps.variance / (cs.variance_rate * T) - 1),
                               1e3 * std::fabs(ps.entropy / (cs.entropy_production * T) - 1)});
    s.check("counting statistics of a constant ring equal physis's current statistics", e, 1e-7);
  }

  chemical::ContextSwitch S;
  {
    const double g = S.geometric_charge(1.2), r = S.geometric_charge(1.2, -1);
    s.check("switch: geometric charge round R = 1.2 is the manuscript's 0.124775, odd in orientation", std::max(std::fabs(g - 0.124775), std::fabs(g + r)), 1e-6);
  }
  const double qp2 = S.charge(1.2, 2000, 1, 8000, 3), qm2 = S.charge(1.2, 2000, -1, 8000, 3);
  s.check("switch: periodic charges at T = 2000 are the manuscript's 0.125572 and -0.123971", std::max(std::fabs(qp2 - 0.125572), std::fabs(qm2 + 0.123971)), 1e-6);
  {
    const double qp1 = S.charge(1.2, 1000, 1, 4000, 3), qm1 = S.charge(1.2, 1000, -1, 4000, 3);
    const double c1 = 0.5 * (qp1 + qm1) * 1000, c2 = 0.5 * (qp2 + qm2) * 2000;
    s.check("switch: the asymmetry between orientations is the even part C/T", std::fabs(c1 / c2 - 1), 1e-3);
  }
  {
    const auto a = S.counting(1.2, 1000, 2000), b = S.counting(1.2, 2000, 4000), b_half = S.counting(1.2, 2000, 2000);
    const double mean = (4 * b.mean - b_half.mean) / 3;  // the step error is second order: Richardson
    s.check("switch: counted mean per period equals the master equation's charge", std::fabs(mean - qp2), 1e-6);
    s.check("switch: variance per period doubles with the period (" + std::to_string(b.variance) + " at T = 2000)", std::fabs(b.variance / a.variance - 2) / 2, 0.01);
  }
  {
    double worst_stationary = 0, least_periodic = 1e300;
    for (double w : {0.5, 1.0, 2.0, 3.0}) {
      chemical::ClockedPump P;
      P.omega = w;
      const auto u = P.uncertainty(720);
      worst_stationary = std::max(worst_stationary, u.stationary);
      least_periodic = std::min(least_periodic, u.periodic);
    }
    s.check("clocked pump: stationary ratio sigma D / J^2 below 1 at every frequency", worst_stationary, 1.0);
    s.check("clocked pump: Koyuk-Seifert ratio at least 2 (2 / least ratio below 1)", 2 / least_periodic, 1.0);
  }
  return s.done();
}
