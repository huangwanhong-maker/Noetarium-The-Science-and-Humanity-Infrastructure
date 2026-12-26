#pragma once

#include <klimax/krugman_core_periphery.hpp>

namespace urban::krugman_new_econ_geography {

struct CorePeripheryCityConfig {
    double variety_elasticity_sigma = 5.0;
    double urban_mfg_share_mu = 0.40;
    double trade_freeness_phi = 0.65;
};

struct CorePeripheryCityReport {
    klimax::krugman_core_periphery::KrugmanCPResult cp;
    int regime_code = 0; // 0=dispersion only, 1=tomahawk overlap, 2=core agglomeration only
};

inline CorePeripheryCityReport evaluate(const CorePeripheryCityConfig& cfg) {
    klimax::krugman_core_periphery::KrugmanCPConfig c{
        cfg.variety_elasticity_sigma, cfg.urban_mfg_share_mu, cfg.trade_freeness_phi};
    CorePeripheryCityReport rep;
    rep.cp = klimax::krugman_core_periphery::analyze(c);
    if (rep.cp.in_tomahawk_hysteresis) rep.regime_code = 1;
    else if (rep.cp.core_sustainable && !rep.cp.dispersion_stable) rep.regime_code = 2;
    else rep.regime_code = 0;
    return rep;
}

} // namespace urban::krugman_new_econ_geography
