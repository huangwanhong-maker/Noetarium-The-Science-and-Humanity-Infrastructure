#include <calx/verification/check.hpp>
#include <ecology/soils/soils.hpp>

#include <cmath>

namespace es = ecology::soils;

int main() {
  calx::verification::Suite suite;

  // 1. RothC 4-pool exact steady state and phase-type transit time & age identities.
  const auto sys = es::rothc_active_4pool(3.0, 0.59, 23.4, 1.0);
  const auto st = es::analyze_steady_state(sys);
  suite.require("RothC steady state valid", st.valid);
  suite.require("RothC total stock positive and realistic (15-90 tC/ha)",
                st.total_stock > 15.0 && st.total_stock < 90.0);
  suite.require("phase-type mean age exceeds mean transit time (heterogeneous pools)",
                st.mean_age > st.mean_transit_time);
  // Residual check: A*x* + b == 0
  double max_res = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    double acc = sys.b[i];
    for (std::size_t j = 0; j < 4; ++j) acc += sys.A[i * 4 + j] * st.x_star[j];
    max_res = std::max(max_res, std::fabs(acc));
  }
  suite.check("RothC steady-state residual ||Ax* + b||_inf", max_res, 1e-12);

  // Exact scaling: doubling input doubles linear steady state while keeping transit time and age invariant.
  const auto st2 = es::analyze_steady_state(es::rothc_active_4pool(6.0, 0.59, 23.4, 1.0));
  suite.check("linear stock scales 2x with 2x input", st2.total_stock - 2.0 * st.total_stock, 1e-10);
  suite.check("transit time invariant to input scale", st2.mean_transit_time - st.mean_transit_time, 1e-12);
  suite.check("mean age invariant to input scale", st2.mean_age - st.mean_age, 1e-12);

  // 2. Nonlinear microbial steady state: S* = mK/(eps*V - m) is strictly independent of input I.
  es::MicrobialParams mp1;
  mp1.I = 2.0;
  es::MicrobialParams mp2 = mp1;
  mp2.I = 5.0;
  const auto ms1 = es::microbial_steady_state(mp1);
  const auto ms2 = es::microbial_steady_state(mp2);
  const double expected_S = (mp1.m * mp1.K) / (mp1.eps * mp1.V - mp1.m);
  suite.check("microbial S* exact formula", ms1.S_star - expected_S, 1e-12);
  suite.check("microbial S* invariant to 2.5x input", ms2.S_star - ms1.S_star, 1e-12);
  suite.check("microbial B* scales 2.5x with input", ms2.B_star - 2.5 * ms1.B_star, 1e-12);

  // 3. Credal structural spread under +30% litter shift strictly exceeds zero.
  const auto cred = es::project_credal_input_shift(3.0, 3.9, 23.4);
  suite.require("credal structural spread > 0 between linear RothC and microbial model",
                cred.structural_spread > 5.0 && cred.linear_rothc_stock > cred.nonlinear_microbial_stock);

  return suite.done();
}
