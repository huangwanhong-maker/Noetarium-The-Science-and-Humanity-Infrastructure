#pragma once

#include <hermeneia/condorcet_jury_epistemic.hpp>

namespace urban::civic_jury_aggregation_bounds {

struct CivicJuryConfig {
    std::size_t assembly_half_m = 6;
    double citizen_signal_p = 0.62;
    double media_correlation_rho = 0.18;
};

struct CivicJuryReport {
    hermeneia::condorcet_jury_epistemic::CondorcetResult jury;
    double correlation_accuracy_loss = 0.0;
};

inline CivicJuryReport evaluate(const CivicJuryConfig& cfg) {
    hermeneia::condorcet_jury_epistemic::CondorcetConfig c{
        cfg.assembly_half_m, cfg.citizen_signal_p, cfg.media_correlation_rho};
    CivicJuryReport rep;
    rep.jury = hermeneia::condorcet_jury_epistemic::analyze(c);
    rep.correlation_accuracy_loss = rep.jury.indep_majority_accuracy - rep.jury.correlated_accuracy;
    return rep;
}

} // namespace urban::civic_jury_aggregation_bounds
