#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/city_size_zipf_law.hpp>
int main() {
    const auto rep = urban::city_size_zipf_law::evaluate({});
    assert(rep.zipf_deviation > 0.0);
    return 0;
}
