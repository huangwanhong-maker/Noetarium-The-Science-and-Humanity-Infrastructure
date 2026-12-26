#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/energy_info_counterflow.hpp>

int main() {
    using namespace phainein::energy_info_counterflow;
    CounterflowConfig cfg;
    const auto res = analyze(cfg);
    assert(std::abs((res.total_dissipated_energy + res.residual_micro_energy) - cfg.free_energy_inflow) < 1e-10);
    assert(res.second_law_satisfied);
    assert(res.counterflow_amplified);
    assert(res.causal_leverage_lambda > 10.0);
    return 0;
}
