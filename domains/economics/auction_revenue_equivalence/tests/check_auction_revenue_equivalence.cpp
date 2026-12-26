#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/auction_revenue_equivalence.hpp>

int main() {
    economics::auction_revenue_equivalence::SpectrumAuctionConfig cfg;
    const auto rep = economics::auction_revenue_equivalence::evaluate(cfg);
    assert(std::abs(rep.seller_capture_pct - 80.0) < 1e-12);
    return 0;
}
