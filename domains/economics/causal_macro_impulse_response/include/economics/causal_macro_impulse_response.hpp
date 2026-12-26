#pragma once
#include <ploke/kramers_kronig_causal_response.hpp>
namespace economics::causal_macro_impulse_response {
struct MacroResponseConfig {
    double static_multiplier = 2.0;
    double cycle_freq_w0 = 2.0;
    double friction_gamma = 0.8;
    double shock_freq_w = 2.0;
};
struct MacroResponseReport {
    ploke::kramers_kronig_causal_response::CausalResponseResult kk;
    double phase_lag_rad = 0.0;
};
inline MacroResponseReport evaluate(const MacroResponseConfig& cfg) {
    MacroResponseReport rep;
    rep.kk = ploke::kramers_kronig_causal_response::analyze({cfg.static_multiplier, cfg.cycle_freq_w0, cfg.friction_gamma, cfg.shock_freq_w});
    rep.phase_lag_rad = std::atan2(rep.kk.im_chi, rep.kk.re_chi);
    return rep;
}
} // namespace economics::causal_macro_impulse_response
