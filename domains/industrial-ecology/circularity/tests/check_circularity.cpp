#include <calx/verification/check.hpp>
#include <industrial_ecology/circularity/circularity.hpp>

#include <cmath>

int main() {
  using namespace industrial_ecology::circularity;
  calx::verification::Suite s;

  // 1. Ellen MacArthur Material Circularity Indicator (MCI) boundary checks
  {
    // Pure linear product (100% virgin, 0% collected, X=1) => LFI = 1.0, MCI = 0.1
    const ProductFlowSpec linear{10.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0};
    const auto lin = compute_mci(linear);
    s.require("pure linear product yields LFI == 1.0 and MCI == 0.1",
              std::fabs(lin.linear_flow_index - 1.0) < 1e-14 && std::fabs(lin.mci - 0.1) < 1e-14);

    // Pure circular product (100% reused in & out, zero waste) => LFI = 0.0, MCI = 1.0
    const ProductFlowSpec circ{10.0, 0.0, 1.0, 0.0, 1.0, 1.0, 1.0, 1.0};
    const auto cr = compute_mci(circ);
    s.require("pure reuse zero-waste product yields LFI == 0.0 and MCI == 1.0",
              std::fabs(cr.linear_flow_index) < 1e-14 && std::fabs(cr.mci - 1.0) < 1e-14);

    // Doubling product lifetime (X = 2.0) strictly raises MCI
    ProductFlowSpec durable = linear;
    durable.utility_factor_X = 2.0;
    s.require("longer product lifetime strictly increases MCI",
              compute_mci(durable).mci > lin.mci);
  }

  // 2. Exact closed-loop geometric retention series sum_{k=0}^{N-1} r^k = (1 - r^N)/(1 - r) -> 1/(1 - r)
  {
    s.require("infinite cycle multiplier: r=0 -> 1, r=0.5 -> 2, r=0.9 -> 10",
              std::fabs(infinite_cycle_multiplier(0.0) - 1.0) < 1e-15 &&
              std::fabs(infinite_cycle_multiplier(0.5) - 2.0) < 1e-15 &&
              std::fabs(infinite_cycle_multiplier(0.9) - 10.0) < 1e-13);

    const double r = 0.75;
    double direct_sum = 0.0;
    for (int k = 0; k < 12; ++k) direct_sum += std::pow(r, k);
    s.require("finite 12-cycle service matches exact direct geometric sum",
              std::fabs(finite_cycle_service(r, 12) - direct_sum) < 1e-13);
    s.require("finite cycle service strictly below infinite limit for r < 1",
              finite_cycle_service(r, 12) < infinite_cycle_multiplier(r));
  }

  // 3. Quality-weighted open-loop downcycling cascade
  {
    const auto cas = simulate_downcycling_cascade(0.85, 0.75, 1.0, 0.30, 50);
    // q_0=1.0, q_1=0.75, q_2=0.5625, q_3=0.421875, q_4=0.31640625, q_5=0.2373 < 0.30 => 5 usable cycles!
    s.require("downcycling cascade terminates precisely when q_k < q_min (5 usable cycles)",
              cas.usable_cycles == 5);
    s.require("quality-weighted service strictly less than total mass service when gamma < 1",
              cas.quality_weighted_service > 1.0 && cas.quality_weighted_service < cas.total_mass_service);
  }

  return s.done();
}
