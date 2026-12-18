// Time reversal of observed words. The detector's parity is part of the alphabet.
#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace klimax::criticality::reversal {
using Symbols = std::vector<std::size_t>;
using Counts = std::vector<std::uint64_t>;
using Law = std::vector<long double>;

namespace detail {
inline Symbols check(std::size_t size, Symbols flip) {
  if (flip.empty()) {
    flip.resize(size);
    std::iota(flip.begin(), flip.end(), 0);
  }
  if (flip.size() != size) throw std::invalid_argument("parity has wrong dimension");
  for (std::size_t i = 0; i < size; ++i)
    if (flip[i] >= size || flip[flip[i]] != i) throw std::invalid_argument("parity must be an involution");
  return flip;
}
} // namespace detail

class Alphabet {
  std::size_t radix_, length_, count_;
  Symbols flip_, reversed_;

public:
  Alphabet(std::size_t symbols, std::size_t length, Symbols flip = {}) : radix_(symbols), length_(length), count_(1) {
    if (symbols < 2 || length == 0) throw std::invalid_argument("need at least two symbols and nonempty words");
    for (std::size_t i = 0; i < length; ++i) {
      if (count_ > (1u << 20) / symbols) throw std::length_error("alphabet exceeds 2^20 words");
      count_ *= symbols;
    }
    flip_ = detail::check(symbols, std::move(flip));
    reversed_.resize(count_);
    for (std::size_t i = 0; i < count_; ++i) {
      auto v = i;
      for (std::size_t j = 0; j < length_; ++j) {
        reversed_[i] = reversed_[i] * radix_ + flip_[v % radix_];
        v /= radix_;
      }
    }
  }
  std::size_t radix() const { return radix_; }
  std::size_t length() const { return length_; }
  std::size_t size() const { return count_; }
  std::size_t flip(std::size_t symbol) const { return flip_.at(symbol); }
  std::size_t reverse(std::size_t code) const { return reversed_.at(code); }
  Symbols decode(std::size_t code) const {
    if (code >= count_) throw std::out_of_range("word code outside alphabet");
    Symbols letters(length_);
    for (auto i = length_; i > 0; --i) {
      letters[i - 1] = code % radix_;
      code /= radix_;
    }
    return letters;
  }
  std::size_t encode(std::span<const std::size_t> word) const {
    if (word.size() != length_) throw std::invalid_argument("word length mismatch");
    std::size_t code = 0;
    for (auto c : word) {
      if (c >= radix_) throw std::out_of_range("invalid symbol");
      code = radix_ * code + c;
    }
    return code;
  }

  // Slide by one sample at every lag. Missing samples break words,
  // including when they occur between two selected indices.
  Counts count(std::span<const std::optional<std::size_t>> observations, std::size_t lag = 1) const {
    if (!lag) throw std::invalid_argument("zero lag");
    Counts counts(count_);
    std::size_t run = 0;
    for (std::size_t t = 0; t < observations.size(); ++t) {
      auto value = observations[t];
      if (!value) {
        run = 0;
        continue;
      }
      if (*value >= radix_) throw std::out_of_range("invalid symbol");
      if ((run++) / lag < length_ - 1) continue;
      std::size_t code = 0;
      for (auto j = length_; j > 0; --j)
        code = radix_ * code + *observations[t - (j - 1) * lag];
      ++counts[code];
    }
    return counts;
  }
};

struct Measures {
  long double total = 0;
  double relative_entropy = 0; // nats per word, may be infinite
  double jensen_shannon = 0;   // nats
  double variation = 0;
  double triangular = 0;    // normalized to [0,1]
  double unmatched = 0;     // fraction with zero reverse weight
  std::size_t dominant = 0; // orientation of largest positive difference
};

namespace detail {
template <class Weights, class Reverse> inline Measures measure(const Weights& weights, Reverse reverse) {
  Measures result;
  for (long double w : weights) {
    if (!(w >= 0 && std::isfinite(w))) throw std::invalid_argument("invalid word weight");
    result.total += w;
  }
  if (!(result.total > 0 && std::isfinite(result.total))) throw std::invalid_argument("empty or overflowing word weights");
  long double kl = 0, js = 0, tv = 0, t = 0, u = 0, largest = -1;
  for (std::size_t i = 0; i < weights.size(); ++i) {
    auto j = reverse(i);
    if (j <= i) continue;
    long double a = weights[i], b = weights[j];
    if (a == b) continue;
    const auto hi = std::max(a, b), lo = std::min(a, b);
    const auto d = hi - lo;
    if (d > largest) {
      largest = d;
      result.dominant = a > b ? i : j;
    }
    tv += d;
    t += d * (d / (hi + lo));
    if (lo == 0) {
      u += hi;
      js += hi * std::log(2.L);
    } else {
      const auto r = d / (hi + lo);
      kl += d * (r < .5L ? std::log1p(d / lo) : std::log(hi) - std::log(lo));
      if (r < 1e-4L) {
        // (1+r)log(1+r)+(1-r)log(1-r) = r² + r⁴/6 + ...
        js += d * r / 2 * (1 + r * r / 6);
      } else {
        js += hi * std::log1p(r) + lo * (std::log(lo) - std::log((hi + lo) / 2));
      }
    }
  }
  result.relative_entropy = u > 0 ? std::numeric_limits<double>::infinity() : double(kl / result.total);
  result.jensen_shannon = double(js / result.total);
  result.variation = double(tv / result.total);
  result.triangular = double(t / result.total);
  result.unmatched = double(u / result.total);
  return result;
}
} // namespace detail

template <class Weights> inline Measures measure(const Alphabet& alphabet, const Weights& weights) {
  if (weights.size() != alphabet.size()) throw std::invalid_argument("word table size mismatch");
  return detail::measure(weights, [&](auto code) { return alphabet.reverse(code); });
}

// One table per independent block. The paired differences change sign
// together under reversal of the entire block. Precompute the quadratic
// form so the orbit size depends on the number of blocks alone.
class Contrast {
  std::size_t n_;
  Law gram_;
  long double expected_ = 0;

public:
  Contrast(const Alphabet& alphabet, std::span<const Counts> blocks) : n_(blocks.size()) {
    if (n_ < 2 || n_ > 21) throw std::invalid_argument("expected 2 to 21 independent blocks");
    gram_.resize(n_ * n_);
    long double total = 0;
    for (const auto& x : blocks) {
      if (x.size() != alphabet.size()) throw std::invalid_argument("block word count mismatch");
      long double sum = std::accumulate(x.begin(), x.end(), 0.L);
      if (!sum) throw std::invalid_argument("empty block");
      total += sum;
    }
    if (total > 0x1p53L) throw std::length_error("word sample too large");
    Law diff(n_);
    for (std::size_t i = 0; i < alphabet.size(); ++i) {
      auto j = alphabet.reverse(i);
      if (i >= j) continue;
      long double pair = 0;
      for (std::size_t b = 0; b < n_; ++b) {
        pair += blocks[b][i] + blocks[b][j];
        diff[b] = static_cast<long double>(blocks[b][i]) - blocks[b][j];
      }
      if (pair == 0) continue;
      for (std::size_t b = 0; b < n_; ++b)
        for (std::size_t c = 0; c <= b; ++c)
          gram_[b * n_ + c] += diff[b] * diff[c] / (pair * total);
    }
    for (std::size_t b = 0; b < n_; ++b)
      expected_ += gram_[b * n_ + b];
  }
  std::size_t blocks() const { return n_; }
  long double expected() const { return expected_; }
  long double statistic(std::uint32_t mask = 0) const {
    long double out = expected_;
    for (std::size_t b = 1; b < n_; ++b)
      for (std::size_t c = 0; c < b; ++c)
        out += ((mask >> b) ^ (mask >> c)) & 1u ? -2 * gram_[b * n_ + c] : 2 * gram_[b * n_ + c];
    return std::max(0.L, out);
  }
};

struct Test {
  std::size_t orientations;
  Law observed, mean, p, adjusted_p;
  long double omnibus_p;
};

// Familywise event under the common randomization null. The maximum
// uses statistics divided by their randomization means to align scales.
inline Test test(std::span<const Contrast> family) {
  if (family.empty()) throw std::invalid_argument("empty comparison family");
  const auto n = family.front().blocks(), k = family.size();
  Test result{};
  result.orientations = 1u << (n - 1); // complementary orientations give identical statistics
  result.p.resize(k);
  result.adjusted_p.resize(k);
  Law target(k);
  for (std::size_t i = 0; i < k; ++i) {
    const auto& f = family[i];
    if (f.blocks() != n) throw std::invalid_argument("unaligned block counts");
    result.observed.push_back(f.statistic());
    result.mean.push_back(f.expected());
    target[i] = f.expected() ? f.statistic() / f.expected() : 0.L;
  }
  const auto maximum = *std::max_element(target.begin(), target.end());
  const long double tolerance = 64.L * n * std::numeric_limits<long double>::epsilon();
  for (std::uint32_t mask = 0; mask < result.orientations; ++mask) {
    long double peak = 0;
    for (std::size_t i = 0; i < k; ++i) {
      const auto& f = family[i];
      const auto value = f.expected() ? f.statistic(mask) / f.expected() : 0.L;
      peak = std::max(peak, value);
      result.p[i] += value + tolerance >= target[i];
    }
    for (std::size_t i = 0; i < k; ++i)
      result.adjusted_p[i] += peak + tolerance >= target[i];
    result.omnibus_p += peak + tolerance >= maximum;
  }
  for (auto* scores : {&result.p, &result.adjusted_p})
    for (auto& p : *scores)
      p /= result.orientations;
  result.omnibus_p /= result.orientations;
  return result;
}

} // namespace klimax::criticality::reversal
