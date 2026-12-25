#include <calx/verification/check.hpp>
#include <markets/competition/competition.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace markets::competition;
  calx::verification::Suite s;

  // 1. Exact HHI & merger identity: HHI_post - HHI_pre == 20000 * s1 * s2
  const std::vector<double> pre = {0.35, 0.25, 0.20, 0.20};
  const std::vector<double> post = {0.60, 0.20, 0.20};
  const double dhhi_exact = hhi_10000(post) - hhi_10000(pre);
  s.check("Merger Delta-HHI == 20000 * s1 * s2 == 1750",
          std::abs(dhhi_exact - merger_delta_hhi_10000(0.35, 0.25)), 1e-10);
  s.check("Equal 4-firm market HHI == 2500",
          std::abs(hhi_10000({0.25, 0.25, 0.25, 0.25}) - 2500.0), 1e-10);

  // 2. Elzinga-Hogarty geographic market definition & SSNIP Critical Loss / Farrell-Shapiro UPP
  const auto eh = elzinga_hogarty(920.0, 50.0, 60.0);
  s.require("Low import/export market passes strong Elzinga-Hogarty (>= 0.90)", eh.passes_strong);
  s.check("SSNIP 5% with 45% gross margin gives Critical Loss == 0.10",
          std::abs(ssnip_critical_loss(0.05, 0.45) - 0.10), 1e-13);
  const double upp = upward_pricing_pressure(0.25, 100.0, 60.0, 0.10, 60.0);  // 0.25*40 - 6 = +4.0
  s.check("Farrell-Shapiro UPP == +4.0", std::abs(upp - 4.0), 1e-13);

  // 3. Symmetric Cournot oligopoly: Monopoly (n=1) vs Duopoly (n=2) vs Competitive limit (n=100)
  const auto mono = solve_symmetric_cournot(100.0, 1.0, 10.0, 1);
  const auto duo  = solve_symmetric_cournot(100.0, 1.0, 10.0, 2);
  const auto comp = solve_symmetric_cournot(100.0, 1.0, 10.0, 100);
  s.check("Monopoly Q == (a-c)/(2b) == 45", std::abs(mono.total_output_Q - 45.0), 1e-12);
  s.check("Duopoly Q == 2(a-c)/(3b) == 60", std::abs(duo.total_output_Q - 60.0), 1e-12);
  s.require("Price decreases monotonically toward c as n grows",
            mono.price_P > duo.price_P && duo.price_P > comp.price_P && comp.price_P > 10.0);
  s.require("Deadweight loss decreases strictly with entry", mono.deadweight_loss > duo.deadweight_loss && duo.deadweight_loss > comp.deadweight_loss);

  return s.done();
}
