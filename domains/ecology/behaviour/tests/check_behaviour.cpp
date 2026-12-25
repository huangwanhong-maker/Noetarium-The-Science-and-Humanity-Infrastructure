// Checks of ecology::behaviour: Charnov (1976) Marginal Value Theorem optimal patch foraging tangent optimality &
// travel-time monotonicity, plus Maynard Smith & Price (1973) Hawk-Dove ESS & replicator dynamics convergence.

#include <ecology/behaviour/behaviour.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace eb = ecology::behaviour;

int main() {
  calx::verification::Suite s;

  // ---- 1. Charnov (1976) Marginal Value Theorem (MVT)
  const auto opt_near = eb::marginal_value_optimum(2.0, 100.0, 0.5);
  const auto opt_far  = eb::marginal_value_optimum(8.0, 100.0, 0.5);
  s.check("MVT exact tangent condition g'(t*) == g(t*)/(tau + t*) holds to 1e-12", opt_near.tangent_residual, 1e-12);
  // Perturbing residence time away from t* strictly lowers long-term energy intake rate!
  auto rate = [&](double t) { return 100.0 * (1.0 - std::exp(-0.5 * t)) / (2.0 + t); };
  s.require("MVT residence time t* strictly maximizes intake rate over t* +/- 0.2",
            opt_near.optimal_intake_rate > rate(opt_near.optimal_residence_t - 0.2) &&
                opt_near.optimal_intake_rate > rate(opt_near.optimal_residence_t + 0.2));
  s.require("longer travel time between patches strictly increases optimal patch residence time (Charnov law)",
            opt_far.optimal_residence_t > opt_near.optimal_residence_t &&
                opt_far.optimal_intake_rate < opt_near.optimal_intake_rate);

  // ---- 2. Maynard Smith & Price (1973) Hawk-Dove ESS & Replicator Dynamics
  eb::HawkDoveParams hd_mixed{4.0, 10.0};  // V < C -> mixed ESS p* = 0.4
  const auto ess_m = eb::hawk_dove_ess(hd_mixed);
  s.check("Hawk-Dove mixed ESS equals exact V / C = 0.4", ess_m.ess_hawk_fraction - 0.4, 1e-14);
  const auto rep_lo = eb::simulate_hawk_dove_replicator(hd_mixed, 0.05, 25.0, 0.02);
  const auto rep_hi = eb::simulate_hawk_dove_replicator(hd_mixed, 0.95, 25.0, 0.02);
  s.check("replicator dynamics converges globally to mixed ESS p* = V/C from both below and above",
          std::fabs(rep_lo.final_p_hawk - 0.4) + std::fabs(rep_hi.final_p_hawk - 0.4), 1e-4);

  eb::HawkDoveParams hd_pure{12.0, 10.0};  // V > C -> pure Hawk ESS p* = 1.0
  const auto ess_p = eb::hawk_dove_ess(hd_pure);
  const auto rep_p = eb::simulate_hawk_dove_replicator(hd_pure, 0.1, 15.0, 0.02);
  s.require("when V > C, pure Hawk is the unique ESS (p* = 1) and replicator converges toward 1",
            !ess_p.mixed_ess && ess_p.ess_hawk_fraction == 1.0 && rep_p.final_p_hawk > 0.99);

  return s.done();
}
