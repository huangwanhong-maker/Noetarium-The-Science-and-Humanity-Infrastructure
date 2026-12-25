#include <calx/verification/check.hpp>
#include <demography/migration/migration.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace demography::migration;
  calx::verification::Suite s;

  // 1. Exact labor-component peak age x_peak = mu2 - (1/lambda2)*ln(alpha2/lambda2)
  {
    RogersCastroParams p_labor;
    p_labor.a1 = 0.0;
    p_labor.a3 = 0.0;
    p_labor.c = 0.0;
    const double xp = labor_component_peak_age(p_labor);
    const double eps = 1e-4;
    const double mp = rogers_castro_rate(xp, p_labor);
    s.require("Rogers-Castro labor peak age strictly maximizes migration rate",
            mp > rogers_castro_rate(xp - eps, p_labor) && mp > rogers_castro_rate(xp + eps, p_labor));
    s.require("standard young-adult labor peak sits in early twenties (20..26 yr)",
            xp > 20.0 && xp < 26.0);
  }

  // 2. Full 9-parameter schedule (childhood + labor + retirement peak + constant)
  {
    RogersCastroParams p9;
    p9.a3 = 0.015;  // add retirement peak around age 65
    std::vector<double> ages;
    for (int x = 0; x <= 85; ++x) ages.push_back(static_cast<double>(x));
    const auto sch = evaluate_schedule(ages, p9);
    bool all_pos = true;
    for (double r : sch.rates) if (!(r > 0.0)) all_pos = false;
    s.require("Rogers-Castro 9-parameter rates strictly positive across all ages", all_pos);
    s.require("young-adult labor peak exceeds childhood and mid-life trough",
            rogers_castro_rate(23.0, p9) > rogers_castro_rate(12.0, p9) &&
            rogers_castro_rate(23.0, p9) > rogers_castro_rate(45.0, p9));
    s.require("retirement peak visibly elevates migration near age 65 over age 50 trough",
            rogers_castro_rate(65.0, p9) > rogers_castro_rate(50.0, p9));
    s.require("gross migraproduction rate positive and finite", sch.gross_migraproduction_rate > 0.5);
  }

  // 3. Exact demographic balancing equation & open-population cohort-component step
  {
    const auto b = demographic_balance(1000000.0, 14000.0, 11000.0, 8500.0, 3500.0);
    s.require("demographic balancing P1 == P0 + (B-D) + (I-E) exact",
            std::fabs(b.P1 - 1008000.0) < 1e-12);
    s.require("total_change == natural_increase + net_migration exact",
            std::fabs(b.total_change - (b.natural_increase + b.net_migration)) < 1e-12);

    // Stationary cohort-component step with zero migration vs positive net immigration
    const std::vector<double> pop = {1000.0, 980.0, 950.0, 900.0};
    const std::vector<double> surv = {0.98, 0.97, 0.95, 0.50};
    const std::vector<double> fert = {0.0, 0.55, 0.45, 0.0};
    const auto zero_mig = cohort_component_step(pop, surv, fert, {0.0, 0.0, 0.0, 0.0});
    const auto pos_mig  = cohort_component_step(pop, surv, fert, {20.0, 40.0, 30.0, 10.0});
    double s0 = 0.0, s1 = 0.0;
    for (double v : zero_mig) s0 += v;
    for (double v : pos_mig) s1 += v;
    s.require("positive net immigration strictly increases projected total population", s1 > s0);
  }

  return s.done();
}
