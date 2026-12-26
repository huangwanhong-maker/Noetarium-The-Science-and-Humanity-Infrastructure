#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <hermeneia/pareto_hasse_poset.hpp>

int main() {
    using namespace hermeneia::pareto_hasse_poset;
    // Canonical Life-Morphic 4-axis poset (retention, re-entry, spatial span, anti-arrest):
    std::vector<PosetItem> items = {
        {{{0.9, 0.1, 0.2, 0.1}}}, // B0 passive archive
        {{{0.7, 0.9, 0.8, 0.9}}}, // M1 alluvial re-entry (Pareto)
        {{{0.95, 0.6, 0.5, 0.7}}}, // M2 karst/biogenic (Pareto)
        {{{0.5, 0.8, 0.95, 0.85}}}, // M3 plate/tectonic (Pareto)
        {{{0.6, 0.6, 0.6, 0.6}}}, // M4 dominated by M1
        {{{0.85, 0.95, 0.75, 0.92}}}, // M8 bio-amplified (Pareto)
    };
    const auto res = analyze(items, {{0.25, 0.25, 0.25, 0.25}});
    assert(res.frontier_count == 4);
    assert(res.frontier_internal_edges == 0);
    assert(res.hasse_cover_edges <= res.strict_dominance_edges);
    assert(res.incomparable_pairs >= 6);
    assert(res.frontier_count + res.dominated_count == res.item_count);
    return 0;
}
