#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/noether_corridor_conservation.hpp>
int main() {
    const auto rep = urban::noether_corridor_conservation::evaluate({});
    assert(rep.noether.noether_conserved);
    return 0;
}
