// The machine's own randomness: linear-feedback shift registers and a counter-based generator, bit-exact.
//
// A machine that draws stochastic thresholds, noise or stochastic rounding does so with its own circuits, and a model of the
// machine must draw what the circuits draw. These are kept apart by type from calx's keyed streams, which are the simulator's
// randomness (inputs, sampling), never the machine's (the design's §6.6).
//
// LFSR. A Galois linear-feedback shift register of n bits with the feedback polynomial x^n + Σ x^(t−1) over the taps t
// (Golomb 1967, Shift Register Sequences; the taps as listed in Alfke 1996, Xilinx XAPP052, for maximal length): each step shifts
// the state right and, when the bit shifted out is 1, adds the mask of the taps. When the polynomial is primitive the state
// visits every non-zero value of n bits before returning: the period is 2^n − 1, which the checks count for every width up to 24.
// `maximal(n)` gives XAPP052's taps for n = 3 … 32.
//
// COUNTER-BASED. counter_bits(seed, a, b) is SplitMix64's finaliser (Steele, Lea and Flood 2014, OOPSLA) applied to a key mixed
// from the seed and two counters: a stateless draw, the same wherever and in whatever order it is asked for, which is what a core
// that draws for neuron i at step t without keeping a stream for each needs.

#pragma once

#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

namespace computer_engineering::arithmetic {

class Lfsr {
 public:
  Lfsr(int bits, std::vector<int> taps, std::uint64_t seed) : bits_(bits), taps_(std::move(taps)) {
    if (bits < 2 || bits > 64) throw std::invalid_argument("computer_engineering::arithmetic::Lfsr: 2 to 64 bits");
    bool top = false;
    for (int t : taps_) {
      if (t < 1 || t > bits) throw std::invalid_argument("computer_engineering::arithmetic::Lfsr: taps between 1 and the width");
      mask_ |= std::uint64_t{1} << (t - 1);
      top = top || t == bits;
    }
    if (!top) throw std::invalid_argument("computer_engineering::arithmetic::Lfsr: the taps include the width (the polynomial's degree)");
    full_ = bits == 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << bits) - 1;
    state_ = seed & full_;
    if (state_ == 0) throw std::invalid_argument("computer_engineering::arithmetic::Lfsr: a non-zero seed (zero is the register's fixed point)");
  }
  // XAPP052's taps for a maximal-length register of n bits, 3 ≤ n ≤ 32.
  static std::vector<int> maximal(int n) {
    static const std::vector<std::vector<int>> table = {
        {}, {}, {}, {3, 2}, {4, 3}, {5, 3}, {6, 5}, {7, 6}, {8, 6, 5, 4}, {9, 5}, {10, 7}, {11, 9}, {12, 6, 4, 1}, {13, 4, 3, 1},
        {14, 5, 3, 1}, {15, 14}, {16, 15, 13, 4}, {17, 14}, {18, 11}, {19, 6, 2, 1}, {20, 17}, {21, 19}, {22, 21}, {23, 18},
        {24, 23, 22, 17}, {25, 22}, {26, 6, 2, 1}, {27, 5, 2, 1}, {28, 25}, {29, 27}, {30, 6, 4, 1}, {31, 28}, {32, 22, 2, 1}};
    if (n < 3 || n > 32) throw std::invalid_argument("computer_engineering::arithmetic::Lfsr::maximal: 3 to 32 bits");
    return table[static_cast<std::size_t>(n)];
  }

  int bits() const { return bits_; }
  std::uint64_t state() const { return state_; }
  const std::vector<int>& taps() const { return taps_; }
  // One step; returns the bit shifted out.
  unsigned step() {
    const unsigned out = static_cast<unsigned>(state_ & 1);
    state_ >>= 1;
    if (out) state_ ^= mask_;
    return out;
  }
  // k bits, the first shifted out the most significant.
  std::uint64_t next(int k) {
    if (k < 0 || k > 64) throw std::invalid_argument("computer_engineering::arithmetic::Lfsr::next: 0 to 64 bits");
    std::uint64_t v = 0;
    for (int i = 0; i < k; i++) v = (v << 1) | step();
    return v;
  }

 private:
  int bits_;
  std::vector<int> taps_;
  std::uint64_t mask_ = 0, full_ = 0, state_ = 0;
};

inline std::uint64_t splitmix_finaliser(std::uint64_t z) {
  z += 0x9e3779b97f4a7c15ULL;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

// 64 random bits for the counters (a, b) under a seed: stateless.
inline std::uint64_t counter_bits(std::uint64_t seed, std::uint64_t a, std::uint64_t b) {
  return splitmix_finaliser(splitmix_finaliser(seed ^ splitmix_finaliser(a)) ^ b);
}

}  // namespace computer_engineering::arithmetic
