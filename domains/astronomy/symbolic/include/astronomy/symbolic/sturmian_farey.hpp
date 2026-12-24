#pragma once
// Pure, zero-I/O symbolic dynamics and Farey-Sturmian analysis for astronomy::symbolic.
// Provides full-length balance verification, exact open rational Farey slope intervals
// (128-bit overflow-free integer cross-multiplication), factor-complexity counting,
// and circular Christoffel word verification (e.g., Babylonian Saros 8-7-8-7-8 and Metonic 19-yr).

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <optional>
#include <set>
#include <vector>

namespace astronomy::symbolic {

struct BalanceViolation {
  std::size_t length{};
  std::size_t start_low{};
  std::size_t start_high{};
  std::int64_t count_low{};
  std::int64_t count_high{};
};

struct Rational {
  std::int64_t num{};
  std::int64_t den{1};

  static Rational reduced(std::int64_t n, std::int64_t d) {
    if (d < 0) {
      n = -n;
      d = -d;
    }
    const std::int64_t g = std::gcd(n < 0 ? -n : n, d);
    return {g > 0 ? n / g : n, g > 0 ? d / g : d};
  }

  double to_double() const { return static_cast<double>(num) / static_cast<double>(den); }
};

inline bool rat_lt(const Rational& a, const Rational& b) {
  return static_cast<__int128>(a.num) * static_cast<__int128>(b.den) <
         static_cast<__int128>(b.num) * static_cast<__int128>(a.den);
}

inline bool rat_le(const Rational& a, const Rational& b) {
  return static_cast<__int128>(a.num) * static_cast<__int128>(b.den) <=
         static_cast<__int128>(b.num) * static_cast<__int128>(a.den);
}

inline Rational rat_sub(const Rational& a, const Rational& b) {
  const __int128 n = static_cast<__int128>(a.num) * b.den - static_cast<__int128>(b.num) * a.den;
  const __int128 d = static_cast<__int128>(a.den) * b.den;
  auto abs128 = [](__int128 x) { return x < 0 ? -x : x; };
  __int128 x = abs128(n), y = abs128(d);
  while (y != 0) {
    __int128 t = x % y;
    x = y;
    y = t;
  }
  const __int128 g = x > 0 ? x : 1;
  return {static_cast<std::int64_t>(n / g), static_cast<std::int64_t>(d / g)};
}

struct SlopeInterval {
  Rational lo{0, 1};
  Rational hi{1, 1};
};

// Check exact balance across EVERY window length 1 .. N/2 (sufficient for all 1 .. N
// because any overlap > N/2 cancels to shorter disjoint windows).
inline std::optional<BalanceViolation> first_balance_violation(const std::vector<std::uint8_t>& w) {
  const std::size_t n = w.size();
  std::vector<std::int64_t> pref(n + 1, 0);
  for (std::size_t i = 0; i < n; ++i) pref[i + 1] = pref[i] + static_cast<std::int64_t>(w[i]);

  for (std::size_t L = 1; L <= n / 2; ++L) {
    std::int64_t mn = pref[L] - pref[0], mx = mn;
    std::size_t i_mn = 0, i_mx = 0;
    for (std::size_t i = 1; i + L <= n; ++i) {
      const std::int64_t c = pref[i + L] - pref[i];
      if (c < mn) {
        mn = c;
        i_mn = i;
      } else if (c > mx) {
        mx = c;
        i_mx = i;
      }
    }
    if (mx - mn > 1) {
      return BalanceViolation{L, i_mn + 1, i_mx + 1, mn, mx};
    }
  }
  return std::nullopt;
}

// Compute exact open mechanical-word slope interval intersecting all window lengths 1 .. N.
inline std::optional<SlopeInterval> exact_slope_interval(const std::vector<std::uint8_t>& w) {
  const std::size_t n = w.size();
  std::vector<std::int64_t> pref(n + 1, 0);
  for (std::size_t i = 0; i < n; ++i) pref[i + 1] = pref[i] + static_cast<std::int64_t>(w[i]);

  Rational lo{0, 1}, hi{1, 1};
  for (std::size_t k = 1; k <= n; ++k) {
    std::int64_t mn = pref[k] - pref[0], mx = mn;
    for (std::size_t i = 1; i + k <= n; ++i) {
      const std::int64_t c = pref[i + k] - pref[i];
      if (c < mn) mn = c;
      if (c > mx) mx = c;
    }
    const Rational cand_lo = Rational::reduced(mx - 1, static_cast<std::int64_t>(k));
    const Rational cand_hi = Rational::reduced(mn + 1, static_cast<std::int64_t>(k));
    if (rat_lt(lo, cand_lo)) lo = cand_lo;
    if (rat_lt(cand_hi, hi)) hi = cand_hi;
    if (!rat_lt(lo, hi)) return std::nullopt;
  }
  return SlopeInterval{lo, hi};
}

// Count distinct factors of length L in a binary word (L <= 63).
inline std::size_t binary_factor_complexity(const std::vector<std::uint8_t>& w, std::size_t L) {
  if (L == 0) return 1;
  if (L > w.size() || L > 63) return 0;
  std::set<std::uint64_t> seen;
  std::uint64_t mask = (L == 64) ? ~std::uint64_t{0} : ((std::uint64_t{1} << L) - 1);
  std::uint64_t cur = 0;
  for (std::size_t i = 0; i < w.size(); ++i) {
    cur = ((cur << 1) | static_cast<std::uint64_t>(w[i] & 1U)) & mask;
    if (i + 1 >= L) seen.insert(cur);
  }
  return seen.size();
}

// Circular balance check for finite periodic astronomical words (Saros, Metonic).
inline bool is_circularly_balanced(const std::vector<std::uint8_t>& w) {
  const std::size_t n = w.size();
  if (n <= 1) return true;
  std::vector<std::int64_t> pref(2 * n + 1, 0);
  for (std::size_t i = 0; i < 2 * n; ++i) pref[i + 1] = pref[i] + w[i % n];
  for (std::size_t L = 1; L < n; ++L) {
    std::int64_t mn = pref[L] - pref[0], mx = mn;
    for (std::size_t i = 1; i < n; ++i) {
      const std::int64_t c = pref[i + L] - pref[i];
      if (c < mn) mn = c;
      if (c > mx) mx = c;
    }
    if (mx - mn > 1) return false;
  }
  return true;
}

// Exact reduced 3-body syzygy stack word over {0, 1, 2} (Z/2 * Z/2 * Z/2).
inline std::vector<std::uint8_t> reduce_syzygy(const std::vector<std::uint8_t>& w) {
  std::vector<std::uint8_t> st;
  st.reserve(w.size());
  for (std::uint8_t c : w) {
    if (!st.empty() && st.back() == c)
      st.pop_back();
    else
      st.push_back(c);
  }
  return st;
}

}  // namespace astronomy::symbolic
