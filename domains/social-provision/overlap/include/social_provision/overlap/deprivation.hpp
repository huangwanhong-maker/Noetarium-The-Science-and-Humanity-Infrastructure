#pragma once

#include <social_provision/overlap/laws.hpp>
#include <bit>
#include <cstdint>

namespace social_provision::overlap {

// Positive integer points avoid rounding when a pattern sits exactly on a cutoff.
class CountingRule {
  std::vector<unsigned> points_;
  std::uint64_t cutoff_, total_ = 0;

public:
  CountingRule(std::vector<unsigned> points, std::uint64_t cutoff) : points_(std::move(points)), cutoff_(cutoff) {
    if (points_.empty() || points_.size() > 10) throw std::invalid_argument("counting dimensions");
    for (auto k : points_) {
      if (!k) throw std::invalid_argument("positive indicator weights");
      total_ += k;
    }
    if (!cutoff_ || cutoff_ > total_) throw std::invalid_argument("counting threshold");
  }
  unsigned dimensions() const { return static_cast<unsigned>(points_.size()); }
  Mask size() const { return 1u << dimensions(); }
  std::uint64_t points(Mask pattern) const {
    if (pattern >= size()) throw std::invalid_argument("unknown indicator");
    std::uint64_t sum = 0;
    for (unsigned i = 0; i < dimensions(); ++i)
      if (pattern & (1u << i)) sum += points_[i];
    return sum;
  }
  bool counted(Mask pattern) const { return points(pattern) >= cutoff_; }
  Values headcount() const {
    Values v(size());
    for (Mask p = 0; p < size(); ++p)
      v[p] = counted(p);
    return v;
  }
  // If selected is a proper subset, give only those indicators' contribution
  // to the adjusted headcount, retaining the full identification step.
  Values adjusted(Mask selected) const {
    if (selected >= size()) throw std::invalid_argument("indicator subset");
    Values v(size());
    for (Mask p = 0; p < size(); ++p)
      if (counted(p)) v[p] = static_cast<double>(points(p & selected)) / total_;
    return v;
  }
  Values adjusted() const { return adjusted(size() - 1); }
  Values release(Mask cleared) const {
    if (cleared >= size()) throw std::invalid_argument("unknown service");
    Values v(size());
    for (Mask p = 0; p < size(); ++p)
      v[p] = counted(p) && !counted(p & ~cleared);
    return v;
  }
  // Average gains from adding one service across all orders of a package.
  // Return one score per indicator so the decomposition holds for every law.
  std::vector<Values> allocation(Mask package) const {
    if (package >= size()) throw std::invalid_argument("unknown package");
    std::vector<Values> out(dimensions(), Values(size()));
    auto factorial = [](int n) {
      std::uint64_t v = 1;
      for (int j = 2; j <= n; ++j)
        v *= j;
      return v;
    };
    const int d = std::popcount(package);
    const auto orders = factorial(d);
    for (unsigned j = 0; j < dimensions(); ++j) {
      const Mask bit = 1u << j;
      if (!(package & bit)) continue;
      const Mask others = package ^ bit;
      // Count pivotal orders exactly. At most 10! fit in the numerator.
      // Summing rounded shares can put a certain exit just above one.
      std::vector<std::uint64_t> pivotal(size());
      for (Mask before = others;; before = (before - 1) & others) {
        const int k = std::popcount(before);
        const auto ways = factorial(k) * factorial(d - k - 1);
        for (Mask p = 0; p < size(); ++p)
          if ((p & bit) && counted(p & ~before) && !counted(p & ~(before | bit))) pivotal[p] += ways;
        if (!before) break;
      }
      for (Mask p = 0; p < size(); ++p)
        out[j][p] = static_cast<double>(pivotal[p]) / static_cast<double>(orders);
    }
    return out;
  }
};

// Product coupling is an explicit sensitivity scenario. It generally fails to
// respect additional joint reports. Use Laws::accepts before conditioning on them.
inline Values independent(const Values& rates) {
  if (rates.empty() || rates.size() > 10) throw std::invalid_argument("rate count");
  Values p{1};
  for (double r : rates) {
    if (!(r >= 0 && r <= 1)) throw std::invalid_argument("marginal probability");
    const auto n = p.size();
    p.resize(2 * n);
    for (std::size_t j = 0; j < n; ++j) {
      p[n + j] = p[j] * r;
      p[j] *= (1 - r);
    }
  }
  return p;
}
} // namespace social_provision::overlap
