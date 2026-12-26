#pragma once
#include <klimax/gibbs_helmholtz_partition.hpp>
namespace economics::logit_gibbs_discrete_choice {
struct LogitChoiceConfig {
    double u_rail = 3.0;
    double u_car = 2.2;
    double u_bus = 1.4;
    double u_walk = 0.5;
    double rationality_beta = 1.5;
};
struct LogitChoiceReport {
    klimax::gibbs_helmholtz_partition::GibbsResult gibbs;
    double logsum_consumer_surplus = 0.0;
};
inline LogitChoiceReport evaluate(const LogitChoiceConfig& cfg) {
    LogitChoiceReport rep;
    rep.gibbs = klimax::gibbs_helmholtz_partition::analyze({{{cfg.u_rail, cfg.u_car, cfg.u_bus, cfg.u_walk}}, cfg.rationality_beta});
    rep.logsum_consumer_surplus = rep.gibbs.free_energy;
    return rep;
}
} // namespace economics::logit_gibbs_discrete_choice
