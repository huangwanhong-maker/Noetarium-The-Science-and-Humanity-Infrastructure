#include <calx/verification/check.hpp>
#include <demography/decomposition/decomposition.hpp>
#include <demography/lifetable/lifetable.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace demography::decomposition;
  using namespace demography::lifetable;
  calx::verification::Suite s;

  // 1. Kitagawa exact identity & Simpson's paradox witness (older country with lower age-specific mortality)
  {
    // Population 1 (younger) vs Population 2 (older, strictly lower mortality at every age!)
    const std::vector<double> w1 = {0.60, 0.30, 0.10};
    const std::vector<double> r1 = {0.002, 0.010, 0.080};  // R1 = 0.0122
    const std::vector<double> w2 = {0.25, 0.40, 0.35};
    const std::vector<double> r2 = {0.001, 0.007, 0.060};  // R2 = 0.02405 > R1 despite r2 < r1 everywhere!

    const auto k = kitagawa_decompose(w1, r1, w2, r2);
    s.require("Kitagawa exact algebraic identity residual < 1e-15", k.identity_residual < 1e-15);
    s.require("Kitagawa detects Simpson's paradox (older pop has higher crude rate despite lower rates)",
            k.simpsons_paradox && k.total_difference > 0.0 && k.rate_effect < 0.0 && k.composition_effect > 0.0);

    // Swap antisymmetry
    const auto k_sw = kitagawa_decompose(w2, r2, w1, r1);
    s.require("Kitagawa rate effect antisymmetric under population swap",
            std::fabs(k.rate_effect + k_sw.rate_effect) < 1e-15);
    s.require("Kitagawa composition effect antisymmetric under population swap",
            std::fabs(k.composition_effect + k_sw.composition_effect) < 1e-15);
  }

  // 2. Pure rate effect (identical composition) & pure composition effect (identical rates)
  {
    const std::vector<double> w = {0.3, 0.5, 0.2};
    const auto pure_r = kitagawa_decompose(w, {0.01, 0.02, 0.05}, w, {0.005, 0.015, 0.04});
    s.require("identical composition yields exact zero composition effect",
            std::fabs(pure_r.composition_effect) < 1e-15);

    const std::vector<double> r = {0.005, 0.015, 0.08};
    const auto pure_c = kitagawa_decompose({0.5, 0.4, 0.1}, r, {0.2, 0.4, 0.4}, r);
    s.require("identical rates yield exact zero rate effect",
            std::fabs(pure_c.rate_effect) < 1e-15);
  }

  // 3. Keyfitz entropy exact benchmarks: exponential survival (H == 1), uniform survival (H == 1/2)
  {
    // Continuous exponential S(x) = exp(-0.02 * x) => e_0 = 50, e_dagger = 50, H = 1
    const auto exp_res = keyfitz_entropy_continuous([](double x) { return std::exp(-0.02 * x); }, 600.0, 6000);
    s.require("continuous exponential survival Keyfitz entropy H == 1.0",
            std::fabs(exp_res.keyfitz_H - 1.0) < 1e-4);

    // Continuous uniform survival S(x) = max(0, 1 - x/100) => e_0 = 50, e_dagger = 25, H = 0.5 exactly!
    const auto uni_res = keyfitz_entropy_continuous(
        [](double x) { return x < 100.0 ? (1.0 - x / 100.0) : 0.0; }, 100.0, 4000);
    s.require("continuous uniform survival Keyfitz entropy H == 0.5",
            std::fabs(uni_res.keyfitz_H - 0.5) < 1e-4);

    // Discrete constant-hazard life table: exact H == 1.0 to machine precision
    std::vector<double> x = {0, 10, 20, 30, 40, 50, 60, 70, 80};
    std::vector<double> m(x.size(), 0.02);
    std::vector<double> a(x.size());
    for (std::size_t i = 0; i + 1 < x.size(); ++i) a[i] = constant_hazard_a(0.02, 10.0);
    a.back() = 1.0 / 0.02;
    const auto lt = life_table(x, m, a);
    const auto ent = keyfitz_entropy(lt);
    s.require("discrete constant-hazard life table Keyfitz H == 1.0 exact",
            std::fabs(ent.keyfitz_H - 1.0) < 1e-12);

    // Keyfitz elasticity check: 1% uniform hazard reduction raises e_0 by H * 1%
    std::vector<double> m_low(x.size(), 0.02 * 0.99);
    std::vector<double> a_low(x.size());
    for (std::size_t i = 0; i + 1 < x.size(); ++i) a_low[i] = constant_hazard_a(m_low[i], 10.0);
    a_low.back() = 1.0 / m_low.back();
    const auto lt_low = life_table(x, m_low, a_low);
    const double rel_gain = (lt_low.e[0] - lt.e[0]) / lt.e[0];
    s.require("Keyfitz perturbation theorem delta e_0 / e_0 ~ H * delta",
            std::fabs(rel_gain - ent.keyfitz_H * 0.01) < 2e-4);
  }

  return s.done();
}
