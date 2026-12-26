#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/kraft_mcmillan_source_coding.hpp>
int main() {
    const auto r = phainein::kraft_mcmillan_source_coding::analyze({{{0.5, 0.25, 0.125, 0.125}}});
    assert(std::abs(r.shannon_entropy_bits - 1.75) < 1e-12);
    assert(std::abs(r.avg_huffman_len - 1.75) < 1e-12);
    assert(std::abs(r.coding_redundancy) < 1e-12);
    assert(r.sandwich_certified);
    return 0;
}
