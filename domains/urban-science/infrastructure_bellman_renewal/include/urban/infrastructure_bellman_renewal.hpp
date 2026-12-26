#pragma once
#include <hermeneia/banach_bellman_contraction.hpp>
namespace urban::infrastructure_bellman_renewal {
struct AssetRenewalConfig {
    double discount_beta = 0.85;
    double decay_cost_slope = 3.0;
    double rebuild_capex = 18.0;
};
struct AssetRenewalReport {
    hermeneia::banach_bellman_contraction::BellmanResult bellman;
    double steady_asset_cost = 0.0;
};
inline AssetRenewalReport evaluate(const AssetRenewalConfig& cfg) {
    AssetRenewalReport rep;
    rep.bellman = hermeneia::banach_bellman_contraction::analyze({cfg.discount_beta, cfg.decay_cost_slope, cfg.rebuild_capex});
    rep.steady_asset_cost = rep.bellman.value_fn[0];
    return rep;
}
} // namespace urban::infrastructure_bellman_renewal
