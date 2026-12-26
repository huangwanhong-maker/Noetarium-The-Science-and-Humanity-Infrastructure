#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "hermeneia/lorentzian_matroids.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace hermeneia::lorentzian_matroids;

  // 1. Unit-demand (always Gross Substitutes / M^natural-concave / Lorentzian for all beta > 0)
  {
    const std::vector<double> w = {3.0, 2.5, 2.0, 1.5};
    const auto v_ud = make_unit_demand_gs(w);
    const auto rep = certify_valuation_lorentzian(v_ud, 4, 1.2);
    require(rep.m_natural.is_m_natural_concave, "ud m_natural");
    require(rep.m_natural.violation_count == 0, "ud violation_count");
    require(rep.pair_basis_hessian.is_lorentzian, "ud lorentzian");
    require(rep.pair_basis_hessian.positive_eigenvalue_count == 1, "ud pos eig");
    require(rep.pair_basis_hessian.lambda_2 <= 1e-9, "ud lambda2");
    require(rep.all_slices_lorentzian, "ud all slices");
    require(rep.failing_slices == 0, "ud failing slices");
    require(rep.total_slices_checked == 11, "ud total slices");

    const auto dem = greedy_vs_exact_demand(v_ud, {1.2, 1.0, 0.8, 0.4}, 4);
    require(dem.greedy_is_exact, "ud greedy exact");
    require(std::abs(dem.optimality_gap) < 1e-12, "ud opt gap");
    require(std::abs(dem.exact_surplus - 1.8) < 1e-12, "ud surplus");
  }

  // 2. Budget-additive symmetric concave valuation: exact Gross-Substitutes + Lorentzian
  {
    const std::vector<double> a = {1.0, 1.0, 1.0, 1.0};
    const auto v_ba = make_budget_additive_gs(a, 2.0);
    const auto rep = certify_valuation_lorentzian(v_ba, 4, 1.0);
    require(rep.m_natural.is_m_natural_concave, "ba m_natural");
    require(rep.pair_basis_hessian.is_lorentzian, "ba lorentzian");
    require(rep.all_slices_lorentzian, "ba all slices");

    const auto dem = greedy_vs_exact_demand(v_ba, {0.3, 0.4, 0.6, 0.8}, 4);
    require(dem.greedy_is_exact, "ba greedy exact");
    require(std::abs(dem.exact_surplus - (2.0 - 0.7)) < 1e-12, "ba surplus");
  }

  // 3. Supermodular complementarity breaks M^natural-concavity, Lorentzian signature, AND greedy!
  {
    const std::vector<double> base = {0.5, 0.5, 0.5, 0.5};
    const auto v_comp = make_complementarity_valuation(base, 3.0);
    const auto rep = certify_valuation_lorentzian(v_comp, 4, 1.0);
    require(!rep.m_natural.is_m_natural_concave, "comp not m_natural");
    require(rep.m_natural.violation_count > 0, "comp violations");
    require(!rep.pair_basis_hessian.is_lorentzian, "comp not lorentzian");
    require(rep.pair_basis_hessian.positive_eigenvalue_count == 2, "comp 2 pos eigs");
    require(rep.pair_basis_hessian.lambda_2 > 0.5, "comp lambda2");
    require(!rep.all_slices_lorentzian, "comp failing slices");
    require(rep.failing_slices > 0, "comp failing slices count");

    const auto dem = greedy_vs_exact_demand(v_comp, {1.2, 1.2, 1.2, 1.2}, 4);
    require(!dem.greedy_is_exact, "comp greedy fails");
    require(std::abs(dem.greedy_surplus - 0.0) < 1e-12, "comp greedy surplus");
    require(std::abs(dem.exact_surplus - 3.2) < 1e-12, "comp exact surplus");
    require(std::abs(dem.optimality_gap - 3.2) < 1e-12, "comp opt gap");
  }

  std::cout << "check_lorentzian_matroids passed all assertions.\n";
  return 0;
}
