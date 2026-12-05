// Checks of computer_engineering::arithmetic: fixed point bit for bit against exact rationals, and the machine's generators.
//
// - Formats: sQm.n and uQm.n written and read back; ranges; refusals.
// - Against morphe's rationals: 30,000 random additions, subtractions and multiplications between random formats (signed and
//   unsigned, up to 20 bits a side), each rounded by floor, nearest-even and stochastic rounding and fitted by wrap and by
//   saturation: every raw result and every overflow counted equals what exact arithmetic followed by the declared rule gives.
// - from_double against the exact value of the double, by each rounding.
// - Stochastic rounding is unbiased: 5.3 rounded to whole numbers 200,000 times averages 5.3 within four standard errors.
// - Order of accumulation: wrapping addition is associative on 10,000 random triples (ℤ/2ⁿ is a group); saturating addition is
//   not (an example by hand), which is why a machine that saturates is invariant only on runs where it never does.
// - LFSRs: XAPP052's taps give the full period 2ⁿ − 1 for every width from 3 to 24; a non-primitive polynomial does not.
// - The counter-based generator: the same draw for the same counters; its bits balanced and its top bytes uniform by a χ² test.

#include <computer_engineering/arithmetic/fixed.hpp>
#include <computer_engineering/arithmetic/random.hpp>

#include <morphe/arithmetic/rational.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <string>
#include <vector>

namespace ar = computer_engineering::arithmetic;
using morphe::arithmetic::Integer;
using morphe::arithmetic::Rational;

namespace {

Integer pow2(int k) { return morphe::arithmetic::pow(Integer(2), static_cast<unsigned long long>(k)); }

// The exact value of a raw value in its format.
Rational value(std::int64_t raw, const ar::Format& f) { return Rational(Integer(static_cast<long long>(raw)), pow2(f.fraction)); }

// What exact arithmetic followed by the declared rounding and overflow gives: the raw result and whether it overflowed.
std::pair<Integer, bool> expected(const Rational& x, int dropped, const ar::Format& to, ar::Rounding r, ar::Overflow o, std::uint64_t random) {
  const Rational y = x * Rational(pow2(to.fraction));  // the result in units of the target's last place
  const Integer& num = y.numerator();
  const Integer& den = y.denominator();
  Integer q = morphe::arithmetic::floor_div(num, den);
  const Integer remn = num - q * den;  // y − q = remn / den, 0 ≤ remn < den
  if (r == ar::Rounding::nearest_even) {
    const Integer twice = remn * Integer(2);
    if (twice > den || (twice == den && morphe::arithmetic::mod(q, Integer(2)) == Integer(1))) q = q + Integer(1);
  } else if (r == ar::Rounding::stochastic && dropped > 0) {
    // up when the dropped bits' random comparand is less than the dropped fraction: u < (y − q) 2^dropped, u = random mod 2^dropped
    const std::uint64_t mask = dropped >= 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << dropped) - 1;
    const Integer u(static_cast<long long>(random & mask & 0x7fffffffffffffffULL));
    if (u * den < remn * pow2(dropped)) q = q + Integer(1);
  }
  const Integer lo(static_cast<long long>(to.min_raw())), hi(static_cast<long long>(to.max_raw()));
  if (q >= lo && q <= hi) return {q, false};
  if (o == ar::Overflow::saturate) return {q < lo ? lo : hi, true};
  const Integer m = pow2(to.width());
  Integer w = morphe::arithmetic::mod(q, m);
  if (to.is_signed && w >= pow2(to.width() - 1)) w = w - m;
  return {w, true};
}

ar::Format random_format(calx::random::Stream& g) {
  const bool s = g.uniform() < 0.6;
  int m = static_cast<int>(g.below(21)), n = static_cast<int>(g.below(21));
  if (!s && m + n == 0) m = 1;
  return ar::Format(s, m, n);
}

std::int64_t random_raw(calx::random::Stream& g, const ar::Format& f) {
  const auto span = static_cast<std::uint64_t>(f.max_raw() - f.min_raw()) + 1;
  return f.min_raw() + static_cast<std::int64_t>(g.below(span));
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- Formats ----------------------------------------------------------------------------------------------------------------------
  {
    const auto a = ar::Format::parse("s12.12"), b = ar::Format::parse("u0.16"), c = ar::Format::parse("u4");
    s.require("s12.12, u0.16 and u4 read and written back", a.str() == "s12.12" && b.str() == "u0.16" && c.str() == "u4");
    s.require("their widths 25, 16 and 4; s12.12's raws −2²⁴ … 2²⁴ − 1, u4's 0 … 15",
              a.width() == 25 && b.width() == 16 && c.width() == 4 && a.min_raw() == -(1 << 24) && a.max_raw() == (1 << 24) - 1 && c.max_raw() == 15);
    int refused = 0;
    for (const char* t : {"q1.2", "s1.", "s", "u0", "s40.30", "s1.2x"}) {
      try {
        (void)ar::Format::parse(t);
      } catch (const std::invalid_argument&) {
        refused++;
      }
    }
    s.require("q1.2, s1., s, u0 (no bits), s40.30 (71 bits) and s1.2x are refused", refused == 6);
  }

  // ---- Against exact rationals ------------------------------------------------------------------------------------------------------
  {
    calx::random::Stream g(20261206, 11, 0, 0);
    int trials = 0, agree = 0, flags_agree = 0;
    std::string first;
    for (int t = 0; t < 30000; t++) {
      const ar::Format fa = random_format(g), fb = random_format(g), to = random_format(g);
      const std::int64_t a = random_raw(g, fa), b = random_raw(g, fb);
      const int op = static_cast<int>(g.below(3));
      const auto r = static_cast<ar::Rounding>(g.below(3));
      const auto o = static_cast<ar::Overflow>(g.below(2));
      const std::uint64_t random = g.next64();
      ar::Flags flags;
      std::int64_t got = 0;
      Rational x;
      int exact_fraction = 0;
      if (op == 0) {
        got = ar::add(a, fa, b, fb, to, r, o, flags, random);
        x = value(a, fa) + value(b, fb);
        exact_fraction = std::max(fa.fraction, fb.fraction);
      } else if (op == 1) {
        got = ar::sub(a, fa, b, fb, to, r, o, flags, random);
        x = value(a, fa) - value(b, fb);
        exact_fraction = std::max(fa.fraction, fb.fraction);
      } else {
        got = ar::mul(a, fa, b, fb, to, r, o, flags, random);
        x = value(a, fa) * value(b, fb);
        exact_fraction = fa.fraction + fb.fraction;
      }
      const auto [want, over] = expected(x, exact_fraction - to.fraction, to, r, o, random);
      trials++;
      if (Integer(static_cast<long long>(got)) == want)
        agree++;
      else if (first.empty())
        first = "op " + std::to_string(op) + " " + fa.str() + " " + fb.str() + " → " + to.str() + ": got " + std::to_string(got) + ", want " + want.str();
      if ((flags.total() == 1) == over && flags.total() <= 1) flags_agree++;
    }
    s.require("30,000 random operations, three roundings and two overflow rules: every raw result is exact arithmetic's", agree == trials,
              std::to_string(agree) + " of " + std::to_string(trials) + (first.empty() ? "" : "; " + first));
    s.require("and every overflow is counted, once", flags_agree == trials);
  }

  // ---- from_double ------------------------------------------------------------------------------------------------------------------
  {
    calx::random::Stream g(20261206, 11, 1, 0);
    int trials = 0, agree = 0;
    for (int t = 0; t < 10000; t++) {
      const ar::Format to = random_format(g);
      // a double with at most 40 significant bits, within about the format's range
      const double x = std::ldexp(static_cast<double>(static_cast<std::int64_t>(g.below(std::uint64_t{1} << 40)) - (std::int64_t{1} << 39)), -static_cast<int>(g.below(50))) *
                       (to.max_value() + 1) / 64.0;
      const auto r = static_cast<ar::Rounding>(g.below(2));  // floor and nearest: stochastic from a double uses 53 bits, not the dropped ones
      const auto o = static_cast<ar::Overflow>(g.below(2));
      ar::Flags f;
      const std::int64_t got = ar::from_double(x, to, r, o, f);
      int e = 0;
      const double m = std::frexp(x, &e);
      const auto mant = static_cast<long long>(std::ldexp(m, 53));
      const Rational exact = e - 53 >= 0 ? Rational(Integer(mant) * pow2(e - 53)) : Rational(Integer(mant), pow2(53 - e));
      const auto [want, over] = expected(exact, 0, to, r, o, 0);
      (void)over;
      trials++;
      if (Integer(static_cast<long long>(got)) == want) agree++;
    }
    s.require("10,000 doubles carried into random formats by floor and nearest-even: each raw value is the exact value's", agree == trials,
              std::to_string(agree) + " of " + std::to_string(trials));
  }

  // ---- Stochastic rounding is unbiased ----------------------------------------------------------------------------------------------
  {
    const ar::Format from(true, 8, 8), to(true, 8, 0);
    const std::int64_t raw = static_cast<std::int64_t>(std::llround(5.3 * 256));  // 5.30078125
    ar::Lfsr lfsr(32, ar::Lfsr::maximal(32), 0xACE1u);
    double sum = 0;
    const int n = 200000;
    ar::Flags f;
    for (int i = 0; i < n; i++) sum += static_cast<double>(ar::rescale(raw, from.fraction, to, ar::Rounding::stochastic, ar::Overflow::saturate, f, lfsr.next(8)));
    const double exact = 5.30078125, se = std::sqrt(0.30078125 * (1 - 0.30078125) / n);
    s.check("5.30078125 rounded stochastically to whole numbers 200,000 times by a 32-bit LFSR: the mean against it, in standard errors", (sum / n - exact) / se, 4);
  }

  // ---- The order of accumulation ----------------------------------------------------------------------------------------------------
  {
    const ar::Format w(true, 7, 0);  // s7: −128 … 127
    calx::random::Stream g(20261206, 11, 2, 0);
    int associative = 0;
    for (int t = 0; t < 10000; t++) {
      const std::int64_t a = random_raw(g, w), b = random_raw(g, w), c = random_raw(g, w);
      ar::Flags f;
      const auto l = ar::add(ar::add(a, w, b, w, w, ar::Rounding::floor, ar::Overflow::wrap, f), w, c, w, w, ar::Rounding::floor, ar::Overflow::wrap, f);
      const auto r = ar::add(a, w, ar::add(b, w, c, w, w, ar::Rounding::floor, ar::Overflow::wrap, f), w, w, ar::Rounding::floor, ar::Overflow::wrap, f);
      if (l == r) associative++;
    }
    s.require("wrapping addition in s7 is associative on 10,000 random triples (ℤ/256 is a group)", associative == 10000);
    ar::Flags f;
    const auto sat = [&](std::int64_t x, std::int64_t y) { return ar::add(x, w, y, w, w, ar::Rounding::floor, ar::Overflow::saturate, f); };
    s.require("saturating addition is not: (100 + 100) − 100 = 27, 100 + (100 − 100) = 100", sat(sat(100, 100), -100) == 27 && sat(100, sat(100, -100)) == 100);
  }

  // ---- LFSRs ------------------------------------------------------------------------------------------------------------------------
  {
    int full = 0;
    std::string short_widths;
    for (int n = 3; n <= 24; n++) {
      ar::Lfsr l(n, ar::Lfsr::maximal(n), 1);
      const std::uint64_t start = l.state();
      std::uint64_t period = 0;
      do {
        l.step();
        period++;
      } while (l.state() != start && period <= (std::uint64_t{1} << n));
      if (period == (std::uint64_t{1} << n) - 1)
        full++;
      else
        short_widths += " " + std::to_string(n) + ":" + std::to_string(period);
    }
    s.require("XAPP052's taps give the full period 2ⁿ − 1 for every width from 3 to 24", full == 22, short_widths);
    ar::Lfsr bad(4, {4, 2}, 1);  // x⁴ + x² + 1 = (x² + x + 1)², not primitive
    const std::uint64_t start = bad.state();
    int period = 0;
    do {
      bad.step();
      period++;
    } while (bad.state() != start && period < 100);
    s.require("x⁴ + x² + 1, not primitive, returns early", period < 15, std::to_string(period));
    bool refused = false;
    try {
      ar::Lfsr z(8, ar::Lfsr::maximal(8), 0);
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("a zero seed is refused", refused);
  }

  // ---- The counter-based generator --------------------------------------------------------------------------------------------------
  {
    s.require("the same counters give the same draw, others another", ar::counter_bits(7, 3, 9) == ar::counter_bits(7, 3, 9) && ar::counter_bits(7, 3, 9) != ar::counter_bits(7, 9, 3));
    const int n = 1 << 16;
    std::vector<double> bins(256, 0.0);
    double ones = 0;
    for (int i = 0; i < n; i++) {
      const auto v = ar::counter_bits(42, static_cast<std::uint64_t>(i / 256), static_cast<std::uint64_t>(i % 256));
      bins[v >> 56] += 1;
      ones += static_cast<double>(__builtin_popcountll(v));
    }
    double chi = 0;
    for (double b : bins) chi += (b - n / 256.0) * (b - n / 256.0) / (n / 256.0);
    // χ² with 255 degrees of freedom: mean 255, sd ≈ 22.6
    s.check("its top bytes over 65,536 draws: χ² against 255 degrees of freedom, in standard deviations", (chi - 255) / std::sqrt(510.0), 4);
    s.check("its bits: the share of ones against one half, in standard errors", (ones / (64.0 * n) - 0.5) / std::sqrt(0.25 / (64.0 * n)), 4);
  }

  return s.done();
}
