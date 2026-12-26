#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/tullock_rent_seeking_dissipation.hpp>

int main() {
    economics::tullock_rent_seeking_dissipation::LobbyingContestConfig cfg;
    const auto rep = economics::tullock_rent_seeking_dissipation::evaluate(cfg);
    assert(std::abs(rep.social_waste_pct - 80.0) < 1e-12);
    return 0;
}
