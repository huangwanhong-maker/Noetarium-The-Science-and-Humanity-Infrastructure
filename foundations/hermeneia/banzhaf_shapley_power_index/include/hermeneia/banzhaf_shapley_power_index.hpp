#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace hermeneia::banzhaf_shapley_power_index {

struct VotingGameConfig {
    std::array<int, 4> weights{{4, 3, 2, 1}};
    int quota = 6;
};

struct VotingPowerResult {
    int total_weight = 0;
    int quota = 0;
    std::array<double, 4> weight_shares{{0.0, 0.0, 0.0, 0.0}};
    std::array<double, 4> shapley_shubik{{0.0, 0.0, 0.0, 0.0}};
    std::array<double, 4> banzhaf{{0.0, 0.0, 0.0, 0.0}};
    std::array<int, 4> banzhaf_swings{{0, 0, 0, 0}};
    int total_swings = 0;
    int dummy_count = 0;
    double shapley_sum = 0.0;
    double banzhaf_sum = 0.0;
    double l1_index_divergence = 0.0;
};

inline VotingPowerResult analyze(const VotingGameConfig& cfg) {
    std::array<int, 4> w{};
    int tot = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        w[i] = std::max(1, cfg.weights[i]);
        tot += w[i];
    }
    const int q = std::clamp(cfg.quota, 1, tot);

    VotingPowerResult out;
    out.total_weight = tot;
    out.quota = q;
    for (std::size_t i = 0; i < 4; ++i) {
        out.weight_shares[i] = static_cast<double>(w[i]) / static_cast<double>(tot);
    }

    // Exact Banzhaf swings across all 16 subsets
    for (int mask = 0; mask < 16; ++mask) {
        int s = 0;
        for (int i = 0; i < 4; ++i) if (mask & (1 << i)) s += w[i];
        if (s < q) continue;
        for (int i = 0; i < 4; ++i) {
            if ((mask & (1 << i)) && (s - w[i] < q)) {
                out.banzhaf_swings[static_cast<std::size_t>(i)]++;
                out.total_swings++;
            }
        }
    }

    // Exact Shapley-Shubik pivots across all 4! = 24 permutations
    std::array<int, 4> perm{{0, 1, 2, 3}};
    std::array<int, 4> pivots{{0, 0, 0, 0}};
    do {
        int acc = 0;
        for (int idx : perm) {
            acc += w[static_cast<std::size_t>(idx)];
            if (acc >= q) {
                pivots[static_cast<std::size_t>(idx)]++;
                break;
            }
        }
    } while (std::next_permutation(perm.begin(), perm.end()));

    for (std::size_t i = 0; i < 4; ++i) {
        out.shapley_shubik[i] = static_cast<double>(pivots[i]) / 24.0;
        out.banzhaf[i] = (out.total_swings > 0)
            ? (static_cast<double>(out.banzhaf_swings[i]) / static_cast<double>(out.total_swings))
            : 0.0;
        out.shapley_sum += out.shapley_shubik[i];
        out.banzhaf_sum += out.banzhaf[i];
        out.l1_index_divergence += std::abs(out.shapley_shubik[i] - out.banzhaf[i]);
        if (out.banzhaf_swings[i] == 0) out.dummy_count++;
    }
    return out;
}

} // namespace hermeneia::banzhaf_shapley_power_index
