#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/civic_telemetry_kraft_coding.hpp>
int main() {
    const auto rep = urban::civic_telemetry_kraft_coding::evaluate({});
    assert(rep.kraft.sandwich_certified && rep.compression_ratio_vs_fixed > 1.1);
    return 0;
}
