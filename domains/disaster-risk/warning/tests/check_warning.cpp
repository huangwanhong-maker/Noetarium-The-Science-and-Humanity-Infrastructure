#include <calx/verification/check.hpp>
#include <disaster_risk/warning/warning.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace disaster_risk::warning;
  calx::verification::Suite s;

  // 1. Canonical Fukuzono (1985) case alpha = 2: exact linear 1/v(t) = A * (t_f - t)
  {
    const VoightParams p{0.05, 2.0, 0.0, 0.20};  // exact t_f = 1 / (0.05 * 1 * 0.2) = 100.0
    const double tf = voight_failure_time(p);
    s.require("Fukuzono (alpha=2) exact failure time t_f == 100.0", std::fabs(tf - 100.0) < 1e-13);

    std::vector<double> ts, vs;
    for (int i = 0; i <= 16; ++i) {
      const double t = 5.0 * static_cast<double>(i);  // 0 .. 80 (lead = 20)
      ts.push_back(t);
      vs.push_back(voight_velocity(t, p));
    }
    const auto est = fit_inverse_velocity(ts, vs, 2.0);
    s.require("Fukuzono OLS recovers exact failure time t_f == 100.0 to < 1e-12",
              est.accelerating && std::fabs(est.predicted_tf - 100.0) < 1e-12);
    s.require("Fukuzono OLS recovers remaining lead time == 20.0",
              std::fabs(est.remaining_lead - 20.0) < 1e-12);
    s.require("Fukuzono OLS recovers creep constant A == 0.05",
              std::fabs(est.inferred_A - 0.05) < 1e-13);
    s.require("Fukuzono noise-free linearity R^2 == 1.0", std::fabs(est.r_squared - 1.0) < 1e-14);
  }

  // 2. General Voight exponent alpha = 1.8: exact displacement derivative dOmega/dt == v(t) and OLS recovery
  {
    const VoightParams p{0.04, 1.8, 10.0, 0.25};
    const double tf = voight_failure_time(p);
    const double t_mid = 0.5 * (p.t0 + tf);
    const double dt = 1e-5;
    const double v_num = (voight_displacement(t_mid + dt, p) - voight_displacement(t_mid - dt, p)) / (2.0 * dt);
    const double v_ana = voight_velocity(t_mid, p);
    s.require("Voight displacement derivative dOmega/dt matches exact velocity v(t)",
              std::fabs(v_num - v_ana) / v_ana < 1e-8);

    std::vector<double> ts, vs;
    for (int i = 0; i < 10; ++i) {
      const double t = p.t0 + 0.08 * static_cast<double>(i) * (tf - p.t0);
      ts.push_back(t);
      vs.push_back(voight_velocity(t, p));
    }
    const auto est = fit_inverse_velocity(ts, vs, 1.8);
    s.require("general Voight (alpha=1.8) OLS recovers exact t_f to < 1e-11",
              est.accelerating && std::fabs(est.predicted_tf - tf) < 1e-11);
  }

  // 3. Time-translation invariance & non-accelerating rejection
  {
    const VoightParams p1{0.05, 2.0, 0.0, 0.20};
    const VoightParams p2{0.05, 2.0, 42.0, 0.20};
    s.require("remaining failure lead time invariant under clock shift",
              std::fabs((voight_failure_time(p2) - p2.t0) - (voight_failure_time(p1) - p1.t0)) < 1e-13);

    // Decelerating creep (v decreasing => 1/v increasing => slope > 0 => accelerating == false)
    const auto decel = fit_inverse_velocity({0.0, 1.0, 2.0, 3.0}, {1.0, 0.8, 0.6, 0.5}, 2.0);
    s.require("decelerating velocity trend correctly flagged as non-accelerating", !decel.accelerating);
  }

  return s.done();
}
