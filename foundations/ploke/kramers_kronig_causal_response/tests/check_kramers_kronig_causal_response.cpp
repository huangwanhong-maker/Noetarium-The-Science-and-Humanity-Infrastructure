#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/kramers_kronig_causal_response.hpp>
int main() {
    const auto r = ploke::kramers_kronig_causal_response::analyze({2.0, 2.0, 0.8, 2.0});
    assert(std::abs(r.re_chi) < 1e-12);
    assert(std::abs(r.im_chi - 5.0) < 1e-12);
    assert(r.numerical_kk_error < 1e-6);
    return 0;
}
