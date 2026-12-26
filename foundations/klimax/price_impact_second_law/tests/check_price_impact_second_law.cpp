#include <cmath>
#include <cstdlib>
#include <iostream>

#include "klimax/price_impact_second_law.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace klimax::price_impact_second_law;
  const auto fsl = audit_financial_second_law(0.60, 0.10);
  require(fsl.financial_second_law_holds, "financial second law holds");
  require(fsl.non_pd_manipulation_witnessed, "non-pd manipulation witnessed");
  require(fsl.bochner_min_eigenvalue > 0.2, "bochner min eig positive");
  require(std::abs(fsl.round_trip_perm_work) < 1e-14, "linear permanent loop work == 0");
  require(fsl.round_trip_exp_work > 0.5, "exponential transient loop work > 0");
  require(fsl.manipulation_round_trip_work < -0.5, "non-pd round trip profit < 0");

  const auto ac = solve_almgren_chriss_execution(10.0, 1.0, 1.0, 4.0, 0.5);
  require(ac.almgren_chriss_certified, "almgren chriss certified");
  require(std::abs(ac.urgency_kappa - 1.0) < 1e-14, "urgency kappa == 1");
  require(ac.optimal_savings > 1.5, "strict savings over twap");

  std::cout << "check_price_impact_second_law passed: exp_W=" << fsl.round_trip_exp_work
            << " bad_W=" << fsl.manipulation_round_trip_work
            << " ac_save=" << ac.optimal_savings << "\n";
  return 0;
}
