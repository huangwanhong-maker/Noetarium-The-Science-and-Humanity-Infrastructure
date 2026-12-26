#pragma once
#include <phainein/kraft_mcmillan_source_coding.hpp>
namespace urban::civic_telemetry_kraft_coding {
struct TelemetryCodeConfig {
    double p_normal = 0.50;
    double p_advisory = 0.25;
    double p_warning = 0.125;
    double p_emergency = 0.125;
};
struct TelemetryCodeReport {
    phainein::kraft_mcmillan_source_coding::KraftResult kraft;
    double compression_ratio_vs_fixed = 1.0;
};
inline TelemetryCodeReport evaluate(const TelemetryCodeConfig& cfg) {
    TelemetryCodeReport rep;
    rep.kraft = phainein::kraft_mcmillan_source_coding::analyze({{{cfg.p_normal, cfg.p_advisory, cfg.p_warning, cfg.p_emergency}}});
    rep.compression_ratio_vs_fixed = 2.0 / std::max(1e-9, rep.kraft.avg_huffman_len);
    return rep;
}
} // namespace urban::civic_telemetry_kraft_coding
