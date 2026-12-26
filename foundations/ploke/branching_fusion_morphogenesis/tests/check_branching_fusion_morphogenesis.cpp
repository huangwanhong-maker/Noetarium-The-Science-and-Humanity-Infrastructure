#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/branching_fusion_morphogenesis.hpp>

int main() {
    using namespace ploke::branching_fusion_morphogenesis;
    MorphogenesisConfig cfg;
    cfg.peripheral_nodes = 12;
    cfg.fusion_fraction = 1.0;
    const auto full = analyze(cfg);
    assert(full.betti_1_loops == 12);
    assert(full.wheel_mean_distance < full.tree_mean_distance);
    assert(full.fused_wiring_length > full.tree_wiring_length);
    assert(std::abs(full.fault_resilience - 1.0) < 1e-12);

    cfg.fusion_fraction = 0.0;
    const auto tree = analyze(cfg);
    assert(tree.betti_1_loops == 0);
    assert(std::abs(tree.effective_mean_distance - tree.tree_mean_distance) < 1e-12);
    return 0;
}
