#include <calx/verification/check.hpp>
#include <demography/mortality/mortality.hpp>
#include <demography/lifetable/lifetable.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace demography::mortality;
  calx::verification::Suite s;

  // 1. Constant-hazard limit (gamma = 0) gives exact e_0 = 1 / (alpha + beta)
  {
    const GompertzMakehamParams p{0.015, 0.005, 0.0};
    const double e0 = life_expectancy_e0(p, 900.0, 9000);
    s.require("constant-hazard Gompertz-Makeham e_0 == 1/(alpha+beta)",
              std::fabs(e0 - 50.0) < 1e-5);
    s.require("survival S(0) == 1", std::fabs(survival(0.0, p) - 1.0) < 1e-15);
  }

  // 2. Pure Gompertz exact modal age at death: f'(x_mode) = 0 <=> mu(x_mode) = gamma
  {
    const GompertzMakehamParams p{0.0, 0.00004, 0.09};
    const double xm = gompertz_modal_age(p.beta, p.gamma);
    const double eps = 1e-4;
    const double fm = density(xm, p);
    s.require("pure Gompertz modal age strictly maximizes death density f(x)",
            fm > density(xm - eps, p) && fm > density(xm + eps, p));
    s.require("pure Gompertz hazard at modal age equals gamma",
            std::fabs(hazard(xm, p) - p.gamma) < 1e-12);
    s.require("mortality rate doubling time equals ln(2)/gamma",
            std::fabs(doubling_time(p.gamma) - std::log(2.0) / 0.09) < 1e-14);
    s.require("modern human Gompertz e_0 realistic (75..85 yr)",
            life_expectancy_e0(p) > 75.0 && life_expectancy_e0(p) < 85.0);
  }

  // 3. Exact parameter recovery by profiled Gompertz-Makeham fitting
  {
    const GompertzMakehamParams truth{0.0008, 0.00003, 0.092};
    std::vector<double> ages, rates;
    for (int a = 20; a <= 90; a += 5) {
      ages.push_back(static_cast<double>(a));
      rates.push_back(hazard(static_cast<double>(a), truth));
    }
    const auto fit = fit_gompertz_makeham(ages, rates);
    s.require("Gompertz-Makeham fit recovers alpha to < 1e-5",
            std::fabs(fit.params.alpha - truth.alpha) < 1e-5);
    s.require("Gompertz-Makeham fit recovers gamma to < 1e-4",
            std::fabs(fit.params.gamma - truth.gamma) < 1e-4);
    s.require("Gompertz-Makeham fit R^2 > 0.999999", fit.r_squared > 0.999999);
  }

  // 4. Lee-Carter exact SVD recovery of exact rank-1 synthetic log-mortality surface
  {
    const std::vector<double> a_true = {-6.5, -5.8, -4.9, -3.8, -2.5, -1.4};
    const std::vector<double> b_true = {0.25, 0.22, 0.18, 0.15, 0.12, 0.08};  // sum = 1
    const std::vector<double> k_true = {4.5, 3.0, 1.5, 0.0, -1.5, -3.0, -4.5}; // sum = 0, drift = -1.5
    std::vector<std::vector<double>> rates(a_true.size(), std::vector<double>(k_true.size()));
    for (std::size_t i = 0; i < a_true.size(); ++i)
      for (std::size_t j = 0; j < k_true.size(); ++j)
        rates[i][j] = std::exp(a_true[i] + b_true[i] * k_true[j]);

    const auto lc = fit_lee_carter(rates);
    double sb = 0.0, sk = 0.0;
    for (double v : lc.b) sb += v;
    for (double v : lc.k) sk += v;
    s.require("Lee-Carter identifiability sum(b_x) == 1", std::fabs(sb - 1.0) < 1e-12);
    s.require("Lee-Carter identifiability sum(k_t) == 0", std::fabs(sk) < 1e-12);
    s.require("Lee-Carter rank-1 explained variance == 1.0", std::fabs(lc.explained_variance - 1.0) < 1e-12);
    s.require("Lee-Carter max log-rate reconstruction error < 1e-12", lc.max_reconstruction_error < 1e-12);
    s.require("Lee-Carter recovers drift theta == -1.5 exactly", std::fabs(lc.drift_theta - (-1.5)) < 1e-11);

    // Forecast 2 periods ahead reduces mortality across all ages & raises life expectancy
    const auto fut = forecast_lee_carter_rates(lc, 2.0);
    bool all_lower = true;
    for (std::size_t i = 0; i < fut.size(); ++i) {
      if (!(fut[i] < rates[i].back())) all_lower = false;
    }
    s.require("Lee-Carter negative drift forecasts lower mortality across all ages", all_lower);
  }

  return s.done();
}
