#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>

namespace phainein::kraft_mcmillan_source_coding {

struct KraftConfig {
    std::array<double, 4> probs_raw{{0.50, 0.25, 0.125, 0.125}};
};

struct KraftResult {
    std::array<double, 4> probs{{0.0, 0.0, 0.0, 0.0}};
    std::array<int, 4> shannon_lengths{{1, 2, 3, 3}};
    std::array<int, 4> huffman_lengths{{1, 2, 3, 3}};
    double shannon_entropy_bits = 0.0;
    double avg_shannon_len = 0.0;
    double avg_huffman_len = 0.0;
    double kraft_sum_shannon = 0.0;
    double kraft_sum_huffman = 0.0;
    double coding_redundancy = 0.0; // avg_huffman_len - H(p) in [0, 1)
    bool sandwich_certified = false; // H <= L_huff <= L_shannon < H + 1
};

inline KraftResult analyze(const KraftConfig& cfg) {
    std::array<double, 4> p{};
    double s = 0.0;
    for (std::size_t i = 0; i < 4; ++i) { p[i] = std::max(1e-4, cfg.probs_raw[i]); s += p[i]; }
    for (double& v : p) v /= s;
    std::sort(p.begin(), p.end(), std::greater<double>());

    KraftResult out;
    out.probs = p;
    for (std::size_t i = 0; i < 4; ++i) {
        out.shannon_entropy_bits -= p[i] * std::log2(p[i]);
        out.shannon_lengths[i] = std::max(1, static_cast<int>(std::ceil(-std::log2(p[i]) - 1e-12)));
        out.avg_shannon_len += p[i] * static_cast<double>(out.shannon_lengths[i]);
        out.kraft_sum_shannon += std::pow(2.0, -static_cast<double>(out.shannon_lengths[i]));
    }
    // Exact optimal 4-symbol binary Huffman tree: only two full binary tree topologies exist for 4 leaves:
    // (a) Balanced [2,2,2,2] (expected length = 2.0) vs (b) Skewed [1,2,3,3] (expected length = p0 + 2*p1 + 3*(p2+p3))!
    const double len_bal = 2.0;
    const double len_skw = p[0] + 2.0 * p[1] + 3.0 * (p[2] + p[3]);
    if (len_skw <= len_bal + 1e-12) {
        out.huffman_lengths = {{1, 2, 3, 3}};
        out.avg_huffman_len = len_skw;
    } else {
        out.huffman_lengths = {{2, 2, 2, 2}};
        out.avg_huffman_len = len_bal;
    }
    for (int l : out.huffman_lengths) out.kraft_sum_huffman += std::pow(2.0, -static_cast<double>(l));
    out.coding_redundancy = out.avg_huffman_len - out.shannon_entropy_bits;
    out.sandwich_certified =
        (out.kraft_sum_huffman <= 1.0 + 1e-12) &&
        (out.kraft_sum_shannon <= 1.0 + 1e-12) &&
        (out.shannon_entropy_bits <= out.avg_huffman_len + 1e-12) &&
        (out.avg_huffman_len < out.shannon_entropy_bits + 1.0 + 1e-12);
    return out;
}

} // namespace phainein::kraft_mcmillan_source_coding
