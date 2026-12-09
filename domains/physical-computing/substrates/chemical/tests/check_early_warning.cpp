// Checks of the chemical detector of critical slowing down (early_warning.hpp).
//
// - The noisy fold at fixed μ = 1 and μ = 0.25 (Euler–Maruyama, step 0.005, 20 000 time units): the variance of x
//   about its branch is the linear noise approximation's σ²/(4√μ) (within 5%: sampling about 1%, the nonlinearity
//   and the step about 1% each).
// - Its lag-0.5 autocorrelation is e^{−2√μ·0.5} (within 0.02).
// - The detector's mean output at each μ is the closed form σ²τ_m/(2(1 + λτ_m)), λ = 2√μ (within 5%).
// - Its mean lag covariance (lag 0.6) is the closed form R_d(0.6) (within 5% of the mean variance, the scale of the
//   detector's output).
// - The engine's ramp (μ from 1 to −0.12 over 80, step 0.02, σ = 0.045): an alarm (v above its baseline mean plus
//   three standard deviations, after t = 25) precedes the collapse (x below −0.3); v in the warning window exceeds
//   twice its baseline (the engine's claim); and the rise stays below the cap 1 + λ_base τ_m that the detrending sets.

#include <physical_computing/chemical/early_warning.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <string>

using namespace physical_computing;

int main() {
  calx::verification::Suite s;
  calx::random::Stream rng(20261209, 9, 0, 0);
  double worst_var = 0, worst_ac = 0, worst_det = 0, worst_cov = 0;
  std::string detail;
  for (double mu : {1.0, 0.25}) {
    chemical::FoldRecord F;
    F.step = 0.005;
    const std::size_t n = static_cast<std::size_t>(20000 / F.step);
    const auto x = F.run(std::sqrt(mu), n, [&](double) { return mu; }, rng);
    const std::size_t burn = static_cast<std::size_t>(50 / F.step);
    double m = 0;
    for (std::size_t i = burn; i < n; i++) m += x[i];
    m /= static_cast<double>(n - burn);
    double v = 0, c = 0;
    const std::size_t L = static_cast<std::size_t>(0.5 / F.step);
    for (std::size_t i = burn; i < n; i++) {
      v += (x[i] - m) * (x[i] - m);
      if (i + L < n) c += (x[i] - m) * (x[i + L] - m);
    }
    v /= static_cast<double>(n - burn), c /= static_cast<double>(n - burn - L);
    worst_var = std::max(worst_var, std::fabs(v / F.variance(mu) - 1));
    worst_ac = std::max(worst_ac, std::fabs(c / v - std::exp(-F.relaxation(mu) * 0.5)));
    chemical::SlowingDetector D;
    D.step = F.step;
    D.lag = static_cast<std::size_t>(std::llround(0.6 / F.step));
    const auto out = D.run(x);
    double mv = 0, mc = 0;
    for (std::size_t i = burn; i < n; i++) mv += out.variance[i], mc += out.covariance[i];
    mv /= static_cast<double>(n - burn), mc /= static_cast<double>(n - burn);
    worst_cov = std::max(worst_cov, std::fabs(mc - D.expected_covariance(F.relaxation(mu), F.variance(mu))) / mv);
    worst_det = std::max(worst_det, std::fabs(mv / D.expected_variance(F.relaxation(mu), F.variance(mu)) - 1));
    detail += "μ " + std::to_string(mu) + ": var " + std::to_string(v) + " (LNA " + std::to_string(F.variance(mu)) + ") ";
  }
  s.check("fold: the variance is the linear noise approximation's (relative)", worst_var, 0.05);
  s.check("fold: the lag-0.5 autocorrelation is e^(−λ/2)", worst_ac, 0.02);
  s.check("detector: its mean output is σ²τ_m/(2(1 + λτ_m)) (relative)", worst_det, 0.05);
  s.check("detector: its mean lag covariance is R_d(0.6) (relative to E[v])", worst_cov, 0.05);
  {
    const chemical::FoldRecord F;
    const std::size_t n = 4000;
    const auto mu = [&](double t) { return 1.0 - 1.12 * t / (static_cast<double>(n - 1) * F.step); };
    const auto x = F.run(1.0, n, mu, rng);
    const chemical::SlowingDetector D;
    const auto out = D.run(x);
    double base = 0, base2 = 0, warn = 0;
    int nb = 0, nw = 0;
    std::size_t collapse = n;
    for (std::size_t i = 0; i < n; i++) {
      const double t = static_cast<double>(i) * F.step;
      if (t >= 10 && t <= 24) base += out.variance[i], base2 += out.variance[i] * out.variance[i], nb++;
      if (t >= 60 && t <= 70) warn += out.variance[i], nw++;
      if (collapse == n && x[i] < -0.3) collapse = i;
    }
    base /= nb, warn /= nw;
    const double sd = std::sqrt(std::max(0.0, base2 / nb - base * base)), threshold = base + 3 * sd;
    std::size_t alarm = n;
    for (std::size_t i = 0; i < n; i++)
      if (static_cast<double>(i) * F.step > 25 && out.variance[i] > threshold) {
        alarm = i;
        break;
      }
    const double lambda_base = F.relaxation(mu(17.0)), cap = D.cap(lambda_base);
    s.require("ramp: alarm before collapse, v doubled, below the detrending's cap",
              alarm < collapse && collapse < n && warn > 2 * base && warn / base < cap,
              "alarm at t " + std::to_string(alarm * F.step) + ", collapse at t " + std::to_string(collapse * F.step) + ", v rose by " + std::to_string(warn / base) +
                  " (cap " + std::to_string(cap) + ")");
  }
  return s.done();
}
