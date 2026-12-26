#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "urban/urban_polycentric_pattern_scale.hpp"

int main() {
    urban::PolycentricPatternInput in{};
    in.agglomeration_drive_r = 0.36;
    in.preferred_wavenumber_k0 = 1.5;
    in.corridor_length_km = 30.0;
    in.probe_wavenumber_k = 1.6;

    const auto r = urban::evaluate_urban_polycentric_pattern(in);
    const double expected_lambda = 6.283185307179586476925286766559 / 1.5;
    assert(r.is_polycentric);
    assert(std::abs(r.subcenter_spacing_km - expected_lambda) < 1e-12);
    assert(std::abs(r.predicted_subcenters - 30.0 / expected_lambda) < 1e-12);
    assert(std::abs(r.density_contrast_amplitude - std::sqrt(0.48)) < 1e-12);
    assert(std::abs(r.morphogenetic_energy_drop - 0.0216) < 1e-12);
    assert(r.probe_in_neutral_band);
    assert(r.probe_eckhaus_stable);
    assert(std::abs(r.eckhaus_band_ratio - 1.0 / std::sqrt(3.0)) < 1e-12);
    return 0;
}
