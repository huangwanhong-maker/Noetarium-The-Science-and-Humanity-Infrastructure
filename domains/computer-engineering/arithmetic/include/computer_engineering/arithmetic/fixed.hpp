// Fixed-point arithmetic as hardware does it, bit for bit.
//
// A FORMAT is sQm.n or uQm.n (written s12.12, u0.16, u4): a signed or unsigned binary number with m bits before the point and
// n after, held as a raw integer r meaning r · 2⁻ⁿ. A signed format has a sign bit besides its m + n, so its width is 1 + m + n
// and its raw values are −2^(m+n) … 2^(m+n) − 1 in two's complement; an unsigned one has width m + n and raws 0 … 2^(m+n) − 1.
// Widths up to 62 bits are allowed, so that every exact intermediate (a sum aligned to the finer point, a product of two raws)
// fits in 128 bits.
//
// AN OPERATION is exact first and then fitted to its target format in two declared steps, as a datapath does:
//
//   1. rounding, when the target keeps fewer fraction bits than the exact result: floor (the bits dropped from a two's-complement
//      word: toward −∞), nearest with ties to even, or stochastic (up with probability equal to the dropped fraction, decided by
//      comparing the dropped bits with as many random bits supplied by the caller: the core's own generator);
//   2. overflow, when the rounded value lies outside the target's range: wrap (the low bits kept, as two's complement does) or
//      saturate (the nearest end of the range). Every wrap and saturation is counted in Flags, so that a run can say whether it
//      ever left the range (which breaks the order-freedom of accumulation; the design's §4.1).
//
// Results are those of exact rational arithmetic followed by the declared rounding and overflow, which the checks hold for every
// operation against morphe's rationals. Rounding to nearest-even is the default of IEEE 754 (2019, §4.3.1); floor and stochastic
// rounding are as in Gupta et al. (2015, ICML, "Deep learning with limited numerical precision").

#pragma once

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace computer_engineering::arithmetic {

using Wide = __int128;

enum class Rounding { floor, nearest_even, stochastic };
enum class Overflow { wrap, saturate };

struct Format {
  bool is_signed = true;
  int integer = 0;   // m, bits before the point (the sign bit not counted)
  int fraction = 0;  // n, bits after the point

  Format() = default;
  Format(bool s, int m, int n) : is_signed(s), integer(m), fraction(n) {
    if (m < 0 || n < 0 || width() < 1 || width() > 62)
      throw std::invalid_argument("computer_engineering::arithmetic::Format: widths of 1 to 62 bits, with m, n ≥ 0 (" + str() + ")");
  }
  int width() const { return (is_signed ? 1 : 0) + integer + fraction; }
  std::int64_t max_raw() const { return (std::int64_t{1} << (integer + fraction)) - 1; }
  std::int64_t min_raw() const { return is_signed ? -(std::int64_t{1} << (integer + fraction)) : 0; }
  double max_value() const { return std::ldexp(static_cast<double>(max_raw()), -fraction); }
  double min_value() const { return std::ldexp(static_cast<double>(min_raw()), -fraction); }
  double step() const { return std::ldexp(1.0, -fraction); }
  bool operator==(const Format&) const = default;

  std::string str() const { return std::string(is_signed ? "s" : "u") + std::to_string(integer) + (fraction ? "." + std::to_string(fraction) : ""); }
  // "s12.12", "u0.16", "u4" (no fraction).
  static Format parse(std::string_view t) {
    auto fail = [&] { return std::invalid_argument("computer_engineering::arithmetic::Format: \"" + std::string(t) + "\" is not sQm.n or uQm.n"); };
    if (t.size() < 2 || (t[0] != 's' && t[0] != 'u')) throw fail();
    const bool s = t[0] == 's';
    std::size_t i = 1;
    auto number = [&](int& out) {
      if (i >= t.size() || t[i] < '0' || t[i] > '9') throw fail();
      out = 0;
      while (i < t.size() && t[i] >= '0' && t[i] <= '9') {
        out = out * 10 + (t[i] - '0');
        if (out > 64) throw fail();
        i++;
      }
    };
    int m = 0, n = 0;
    number(m);
    if (i < t.size()) {
      if (t[i] != '.') throw fail();
      i++;
      number(n);
    }
    if (i != t.size()) throw fail();
    return Format(s, m, n);
  }
};

// Overflows met: each operation that left its target's range adds one.
struct Flags {
  std::uint64_t wraps = 0, saturations = 0;
  std::uint64_t total() const { return wraps + saturations; }
};

// v · 2^(−s), rounded as declared when s > 0 (bits dropped), exact when s ≤ 0. `random` supplies the bits compared in stochastic
// rounding (its low s bits are used; s ≤ 64).
inline Wide shift_round(Wide v, int s, Rounding rounding, std::uint64_t random = 0) {
  if (s <= 0) return v * (static_cast<Wide>(1) << (-s));
  if (s > 100) throw std::invalid_argument("computer_engineering::arithmetic::shift_round: a shift of at most 100 bits");
  const Wide q = v >> s;  // arithmetic shift: floor
  const Wide rem = v - (q << s);  // 0 ≤ rem < 2^s
  switch (rounding) {
    case Rounding::floor:
      return q;
    case Rounding::nearest_even: {
      const Wide half = static_cast<Wide>(1) << (s - 1);
      if (rem > half || (rem == half && (q & 1) != 0)) return q + 1;
      return q;
    }
    case Rounding::stochastic: {
      if (s > 64) throw std::invalid_argument("computer_engineering::arithmetic::shift_round: stochastic rounding drops at most 64 bits");
      const Wide mask = s == 64 ? (static_cast<Wide>(1) << 64) - 1 : (static_cast<Wide>(1) << s) - 1;
      const Wide u = static_cast<Wide>(random) & mask;
      return u < rem ? q + 1 : q;
    }
  }
  return q;
}

// The raw value v fitted to the target's range by its overflow rule.
inline std::int64_t fit(Wide v, const Format& to, Overflow overflow, Flags& flags) {
  const Wide lo = to.min_raw(), hi = to.max_raw();
  if (v >= lo && v <= hi) return static_cast<std::int64_t>(v);
  if (overflow == Overflow::saturate) {
    flags.saturations++;
    return static_cast<std::int64_t>(v < lo ? lo : hi);
  }
  flags.wraps++;
  const int w = to.width();
  const Wide modulus = static_cast<Wide>(1) << w;
  Wide r = v % modulus;
  if (r < 0) r += modulus;
  if (to.is_signed && r >= (modulus >> 1)) r -= modulus;
  return static_cast<std::int64_t>(r);
}

// A raw value of one format carried to another: rounded, then fitted.
inline std::int64_t rescale(Wide raw, int from_fraction, const Format& to, Rounding rounding, Overflow overflow, Flags& flags, std::uint64_t random = 0) {
  return fit(shift_round(raw, from_fraction - to.fraction, rounding, random), to, overflow, flags);
}

inline void require_in(std::int64_t raw, const Format& f, const char* who) {
  if (raw < f.min_raw() || raw > f.max_raw()) throw std::invalid_argument(std::string(who) + ": a raw value outside its format " + f.str());
}

inline std::int64_t add(std::int64_t a, const Format& fa, std::int64_t b, const Format& fb, const Format& to, Rounding rounding, Overflow overflow, Flags& flags,
                        std::uint64_t random = 0) {
  const int f = fa.fraction > fb.fraction ? fa.fraction : fb.fraction;
  const Wide s = static_cast<Wide>(a) * (static_cast<Wide>(1) << (f - fa.fraction)) + static_cast<Wide>(b) * (static_cast<Wide>(1) << (f - fb.fraction));
  return rescale(s, f, to, rounding, overflow, flags, random);
}
inline std::int64_t sub(std::int64_t a, const Format& fa, std::int64_t b, const Format& fb, const Format& to, Rounding rounding, Overflow overflow, Flags& flags,
                        std::uint64_t random = 0) {
  const int f = fa.fraction > fb.fraction ? fa.fraction : fb.fraction;
  const Wide s = static_cast<Wide>(a) * (static_cast<Wide>(1) << (f - fa.fraction)) - static_cast<Wide>(b) * (static_cast<Wide>(1) << (f - fb.fraction));
  return rescale(s, f, to, rounding, overflow, flags, random);
}
inline std::int64_t mul(std::int64_t a, const Format& fa, std::int64_t b, const Format& fb, const Format& to, Rounding rounding, Overflow overflow, Flags& flags,
                        std::uint64_t random = 0) {
  return rescale(static_cast<Wide>(a) * static_cast<Wide>(b), fa.fraction + fb.fraction, to, rounding, overflow, flags, random);
}

// The raw value nearest x in the target (by the rounding declared), fitted. x must be finite.
inline std::int64_t from_double(double x, const Format& to, Rounding rounding, Overflow overflow, Flags& flags, std::uint64_t random = 0) {
  if (!std::isfinite(x)) throw std::invalid_argument("computer_engineering::arithmetic::from_double: a finite value");
  const double y = std::ldexp(x, to.fraction);  // exact unless it leaves the range of doubles
  double r = 0;
  switch (rounding) {
    case Rounding::floor: r = std::floor(y); break;
    case Rounding::nearest_even: {
      r = std::floor(y);
      const double d = y - r;  // exact for |y| < 2^52
      if (d > 0.5 || (d == 0.5 && std::fmod(r, 2.0) != 0)) r += 1;
      break;
    }
    case Rounding::stochastic: {
      r = std::floor(y);
      const double u = static_cast<double>(random >> 11) * 0x1.0p-53;
      if (u < y - r) r += 1;
      break;
    }
  }
  if (r > 0x1.0p100) r = 0x1.0p100;
  if (r < -0x1.0p100) r = -0x1.0p100;
  return fit(static_cast<Wide>(r), to, overflow, flags);
}

inline double to_double(std::int64_t raw, const Format& f) { return std::ldexp(static_cast<double>(raw), -f.fraction); }

}  // namespace computer_engineering::arithmetic
