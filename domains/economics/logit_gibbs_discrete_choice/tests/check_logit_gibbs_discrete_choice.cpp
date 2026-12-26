#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/logit_gibbs_discrete_choice.hpp>
int main() {
    const auto rep = economics::logit_gibbs_discrete_choice::evaluate({});
    assert(rep.gibbs.legendre_error < 1e-12);
    return 0;
}
