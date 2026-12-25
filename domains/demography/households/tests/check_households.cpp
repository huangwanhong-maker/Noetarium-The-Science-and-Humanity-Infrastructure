#include <calx/verification/check.hpp>
#include <demography/households/households.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace demography::households;
  calx::verification::Suite s;

  // 1. UN (1973) headship-rate household projection exact accounting identities
  const std::vector<double> pop = {20000.0, 30000.0, 40000.0, 25000.0, 15000.0};
  const std::vector<double> hrate = {0.02, 0.35, 0.52, 0.58, 0.65};
  const auto proj = project_headship_rates(pop, hrate);
  s.check("Exact population total == 130000", std::abs(proj.total_population - 130000.0), 1e-10);
  s.check("Exact mean household size identity s_bar * H == P",
          std::abs(proj.mean_household_size * proj.total_households - proj.total_population), 1e-9);
  s.check("Crude headship rate == 1 / mean_household_size",
          std::abs(proj.crude_headship_rate * proj.mean_household_size - 1.0), 1e-13);
  s.require("Realistic mean household size in [2.0, 3.5]",
            proj.mean_household_size > 2.0 && proj.mean_household_size < 3.5);

  // 2. Equivalence scales & strict subadditive pooling economies of scale
  s.check("Square-root scale E(4) == 2.0", std::abs(equivalence_sqrt(4.0) - 2.0), 1e-13);
  s.check("OECD-modified (2 adults, 2 children) == 2.1",
          std::abs(equivalence_oecd_modified(2, 2) - 2.1), 1e-13);
  s.check("OECD-modified exact pooling surplus == 0.5",
          std::abs((equivalence_oecd_modified(1, 1) + equivalence_oecd_modified(1, 1)) -
                   equivalence_oecd_modified(2, 2) - 0.5),
          1e-13);
  s.require("Square-root pooling surplus strictly positive",
            pooling_economies_surplus_sqrt(2.0, 2.0) > 0.8);
  s.check("Equivalized income Y_eq = 84000 / 2.1 == 40000",
          std::abs(equivalized_income(84000.0, equivalence_oecd_modified(2, 2)) - 40000.0), 1e-10);

  return s.done();
}
