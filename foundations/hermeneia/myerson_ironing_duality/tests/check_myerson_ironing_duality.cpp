#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "hermeneia/myerson_ironing_duality.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace hermeneia::myerson_ironing_duality;

  // 1. Exact Revenue Equivalence & Bulow-Klemperer on U[0, 1] for n = 2
  const auto bk = audit_revenue_equivalence_bulow_klemperer(2);
  require(bk.bulow_klemperer_holds, "Bulow-Klemperer holds");
  require(bk.rev_equivalence_err < 1e-14, "FP = SP = All-Pay = 1/3");
  require(std::abs(bk.rev_second_price - (1.0 / 3.0)) < 1e-14, "RET = 1/3");
  require(std::abs(bk.rev_myerson_optimal - (5.0 / 12.0)) < 1e-14, "Myerson(2) = 5/12");
  require(std::abs(bk.rev_vcg_n_plus_1 - 0.5) < 1e-14, "VCG(3) = 1/2");
  require(std::abs(bk.bulow_klemperer_margin - (1.0 / 12.0)) < 1e-14, "BK margin = 1/12");

  // 2. Non-regular bimodal market: exact GCM / Upper Concave Hull Myerson ironing
  const auto ir = audit_myerson_ironing({1.0, 3.0, 4.0, 10.0}, {0.15, 0.45, 0.15, 0.25});
  require(ir.raw_is_non_regular, "bimodal distribution is non-regular");
  require(ir.ironed_is_monotone, "ironed virtual values strictly monotone non-decreasing");
  require(ir.optimal_rev_match_err < 1e-13, "ironed peak revenue == optimal posted price revenue");
  require(ir.hull_dominance_min_gap >= -1e-13, "upper concave hull dominates raw R(s)");
  require(std::abs(ir.optimal_monopoly_rev - 2.55) < 1e-13, "optimal monopoly rev = 0.85*3 = 2.55");

  std::cout << "check_myerson_ironing_duality passed: bk_margin=" << bk.bulow_klemperer_margin
            << " opt_rev=" << ir.optimal_monopoly_rev << "\n";
  return 0;
}
