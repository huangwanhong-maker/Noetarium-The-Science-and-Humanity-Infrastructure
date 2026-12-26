#pragma once
#include <hermeneia/shapley_folkman_convexification.hpp>
namespace economics::nonconvex_market_convexification {
struct NonconvexMarketConfig {
    std::size_t lumpy_firms_n = 20;
    std::size_t commodity_dim_d = 4;
    double plant_lumpiness = 2.0;
};
struct NonconvexMarketReport {
    hermeneia::shapley_folkman_convexification::ShapleyFolkmanResult sf;
    double clearing_error_pct = 0.0;
};
inline NonconvexMarketReport evaluate(const NonconvexMarketConfig& cfg) {
    NonconvexMarketReport rep;
    rep.sf = hermeneia::shapley_folkman_convexification::analyze({cfg.lumpy_firms_n, cfg.commodity_dim_d, cfg.plant_lumpiness});
    rep.clearing_error_pct = 100.0 * rep.sf.convexification_factor;
    return rep;
}
} // namespace economics::nonconvex_market_convexification
