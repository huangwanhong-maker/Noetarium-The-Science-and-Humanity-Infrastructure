#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/causal_macro_impulse_response.hpp>
int main() {
    const auto rep = economics::causal_macro_impulse_response::evaluate({});
    assert(rep.kk.numerical_kk_error < 1e-6);
    return 0;
}
