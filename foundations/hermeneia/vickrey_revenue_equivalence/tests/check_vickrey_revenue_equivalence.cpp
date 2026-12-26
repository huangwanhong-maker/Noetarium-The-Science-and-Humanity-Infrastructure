#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/vickrey_revenue_equivalence.hpp>

int main() {
    using namespace hermeneia::vickrey_revenue_equivalence;
    RevenueEquivConfig cfg{5, 100.0, 0.8};
    const auto res = analyze(cfg);
    assert(res.max_revenue_discrepancy < 1e-12);
    assert(std::abs(res.expected_rev_first_price - 200.0 / 3.0) < 1e-11);
    assert(res.probe_bid_allpay < res.probe_bid_1st && res.probe_bid_1st < res.probe_bid_2nd);
    return 0;
}
