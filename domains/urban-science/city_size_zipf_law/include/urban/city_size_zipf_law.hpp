#pragma once
#include <klimax/gibrat_kesten_zipf_tail.hpp>
namespace urban::city_size_zipf_law {
struct UrbanZipfConfig {
    double floor_share_smin = 0.05;
    double primate_pop_m = 10.0;
    std::size_t city_count = 16;
};
struct UrbanZipfReport {
    klimax::gibrat_kesten_zipf_tail::ZipfResult zipf;
    double zipf_deviation = 0.0;
};
inline UrbanZipfReport evaluate(const UrbanZipfConfig& cfg) {
    UrbanZipfReport rep;
    rep.zipf = klimax::gibrat_kesten_zipf_tail::analyze({cfg.floor_share_smin, cfg.primate_pop_m, cfg.city_count});
    rep.zipf_deviation = rep.zipf.gabaix_exponent_zeta - 1.0;
    return rep;
}
} // namespace urban::city_size_zipf_law
