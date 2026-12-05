// Checks of computer_engineering::neuromorphic: neuron programs, images and their admission, and the machine at two levels.
//
// - Programs: the LIF program reads, and its operations per execution are counted as by hand (2 additions, 1 multiplication,
//   3 comparisons, 4 selections, 1 rounding); refusals name what is wrong and where.
// - Against morphe's rationals: 3,000 random programs (expressions of depth three over three params of random formats, with
//   sums, differences, products, shifts, negations, minima, maxima, choices and inner fits, assigned to a register of a random
//   format by a random rounding and overflow rule): every result and every overflow is what exact arithmetic followed by the
//   declared rules gives.
// - The LIF program on one neuron for 300 steps against the same recurrence written with the arithmetic module's functions.
// - rand() is uniform over its format; stochastic rounding is unbiased.
// - Drives: the Poisson thresholds' mean, and the counts drawn by the machine's generator against λ.
// - Admission: a built image is admitted; a removed table entry, a wrong count of deliveries, a delay of 0, a weight out of range
//   and a shared key are each refused, by name.
// - The two levels (P5): a random network of 480 neurons on a 4 × 4 mesh, driven, for 300 steps, gives the same spikes at L1 and
//   at L2 with the quiescent barrier, nothing late, lost or unroutable, and the same count of every action the cores perform.
// - Partitions: L2 in four logical processes on four threads gives the same spikes, the same end and the same ledger.
// - Periodic ticks: with a period longer than every step the spikes are L1's; with one too short, weights arrive late, are
//   counted, and the spikes differ.
// - The barrier's step: no step is shorter than the work of the busiest core plus the two control latencies.
// - Saturating accumulators that saturate are reported.

#include <computer_engineering/neuromorphic/build.hpp>
#include <computer_engineering/neuromorphic/core.hpp>
#include <computer_engineering/neuromorphic/machine.hpp>
#include <computer_engineering/neuromorphic/program.hpp>

#include <morphe/arithmetic/rational.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace nm = computer_engineering::neuromorphic;
namespace ar = computer_engineering::arithmetic;
using morphe::arithmetic::Integer;
using morphe::arithmetic::Rational;

namespace {

const char* lif_text = R"(
# A leaky integrate-and-fire neuron with delta synapses, in fixed point.
program lif_delta_q {
  state v : s8.12, r : u4;
  param alpha : u0.16, theta : s8.12, v_reset : s8.12, t_ref : u4;
  input a : s15.12;
  v <- r > 0 ? v_reset : v * alpha + a [nearest_even, saturate];
  spike <- v >= theta;
  v <- spike ? v_reset : v;
  r <- spike ? t_ref : max(r - 1, 0);
}
)";

Integer pow2(int k) { return morphe::arithmetic::pow(Integer(2), static_cast<unsigned long long>(k)); }
Rational value(std::int64_t raw, const ar::Format& f) { return Rational(Integer(static_cast<long long>(raw)), pow2(f.fraction)); }

enum class R { floor, toward_zero, nearest_even };

// Exact x rounded into a format by a rule, and whether it overflowed.
std::pair<Integer, bool> round_exact(const Rational& x, const ar::Format& to, R r, ar::Overflow o) {
  const Rational y = x * Rational(pow2(to.fraction));
  const Integer& num = y.numerator();
  const Integer& den = y.denominator();
  Integer q = morphe::arithmetic::floor_div(num, den);
  const Integer rem = num - q * den;
  if (r == R::toward_zero && num < Integer(0) && rem != Integer(0)) q = q + Integer(1);
  if (r == R::nearest_even) {
    const Integer twice = rem * Integer(2);
    if (twice > den || (twice == den && morphe::arithmetic::mod(q, Integer(2)) == Integer(1))) q = q + Integer(1);
  }
  const Integer lo(static_cast<long long>(to.min_raw())), hi(static_cast<long long>(to.max_raw()));
  if (q >= lo && q <= hi) return {q, false};
  if (o == ar::Overflow::saturate) return {q < lo ? lo : hi, true};
  const Integer m = pow2(to.width());
  Integer w = morphe::arithmetic::mod(q, m);
  if (to.is_signed && w >= pow2(to.width() - 1)) w = w - m;
  return {w, true};
}

const char* rname(R r) { return r == R::floor ? "floor" : r == R::toward_zero ? "toward_zero" : "nearest_even"; }

// A random expression: its text and its exact value; inner fits' overflows counted.
struct Gen {
  calx::random::Stream& g;
  std::vector<ar::Format> fmt;
  std::vector<std::int64_t> raw;
  int overflows = 0;

  ar::Format format() {
    const bool s = g.uniform() < 0.6;
    int m = static_cast<int>(g.below(5)), n = static_cast<int>(g.below(9));
    if (!s && m + n == 0) m = 1;
    return ar::Format(s, m, n);
  }
  std::pair<std::string, Rational> literal() {
    const long long k = static_cast<long long>(g.below(101));
    const int j = static_cast<int>(g.below(5));
    // k / 2^j in decimal: k · 5^j / 10^j
    long long five = 1;
    for (int i = 0; i < j; i++) five *= 5;
    const long long digits = k * five;
    std::string d = std::to_string(digits);
    if (j > 0) {
      while (static_cast<int>(d.size()) <= j) d = "0" + d;
      d = d.substr(0, d.size() - static_cast<std::size_t>(j)) + "." + d.substr(d.size() - static_cast<std::size_t>(j));
    }
    return {d, Rational(Integer(k), pow2(j))};
  }
  std::pair<std::string, Rational> leaf() {
    if (g.uniform() < 0.3) return literal();
    const int r = static_cast<int>(g.below(3));
    return {std::string(1, static_cast<char>('a' + r)), value(raw[static_cast<std::size_t>(r)], fmt[static_cast<std::size_t>(r)])};
  }
  std::pair<std::string, Rational> expr(int depth) {
    if (depth == 0) return leaf();
    const int op = static_cast<int>(g.below(10));
    auto A = expr(depth - 1);
    switch (op) {
      case 0: { auto B = expr(depth - 1); return {"(" + A.first + " + " + B.first + ")", A.second + B.second}; }
      case 1: { auto B = expr(depth - 1); return {"(" + A.first + " - " + B.first + ")", A.second - B.second}; }
      case 2: { auto B = expr(depth - 1); return {"(" + A.first + " * " + B.first + ")", A.second * B.second}; }
      case 3: { const int k = 1 + static_cast<int>(g.below(4)); return {"(" + A.first + " >> " + std::to_string(k) + ")", A.second / Rational(pow2(k))}; }
      case 4: return {"-(" + A.first + ")", -A.second};
      case 5: { auto B = expr(depth - 1); return {"min(" + A.first + ", " + B.first + ")", A.second < B.second ? A.second : B.second}; }
      case 6: { auto B = expr(depth - 1); return {"max(" + A.first + ", " + B.first + ")", A.second < B.second ? B.second : A.second}; }
      case 7: {
        auto B = expr(depth - 1), C = expr(depth - 1), D = expr(depth - 1);
        static const char* ops[] = {">=", "<=", "==", "!=", ">", "<"};
        const int c = static_cast<int>(g.below(6));
        bool t = false;
        switch (c) {
          case 0: t = !(A.second < B.second); break;
          case 1: t = !(B.second < A.second); break;
          case 2: t = A.second == B.second; break;
          case 3: t = !(A.second == B.second); break;
          case 4: t = B.second < A.second; break;
          case 5: t = A.second < B.second; break;
        }
        return {"(" + A.first + " " + ops[c] + " " + B.first + " ? " + C.first + " : " + D.first + ")", t ? C.second : D.second};
      }
      case 8: {
        const auto f = format();
        const R r = static_cast<R>(g.below(3));
        const auto o = g.uniform() < 0.5 ? ar::Overflow::wrap : ar::Overflow::saturate;
        const auto [q, over] = round_exact(A.second, f, r, o);
        overflows += over;
        return {"fit(" + A.first + ", " + f.str() + ", " + rname(r) + ", " + (o == ar::Overflow::wrap ? "wrap" : "saturate") + ")", Rational(q, pow2(f.fraction))};
      }
      default: return A;
    }
  }
};

struct NoDraws final : nm::Draws {
  std::uint64_t next() override { return 0; }
};

struct StreamDraws final : nm::Draws {
  calx::random::Stream* g;
  std::uint64_t next() override { return g->next64(); }
};

template <class F>
std::string refusal(F f) {
  try {
    f();
  } catch (const std::exception& e) {
    return e.what();
  }
  return "";
}

// A random network on a mesh, with a drive: the image built.
nm::Image network(calx::random::Stream& g, int w, int h, int per_core, double p, ar::Overflow accumulate, std::uint64_t seed) {
  nm::Image base;
  base.name = "random network";
  base.width = w, base.height = h;
  base.program = lif_text;
  base.accumulate = accumulate;
  base.delays = 8;
  base.seed = seed;
  // alpha = exp(−0.1/2) ≈ 0.951 in u0.16; θ = 1.0; reset 0; refractory 2 steps.
  base.profiles = {{62334, 4096, 0, 2}};
  nm::Drive d;
  d.rate = 0.6;
  d.thresholds = nm::poisson_thresholds(0.6);
  d.weight = 4096 / 5;  // 0.2 in s15.12
  base.drives = {d};
  std::vector<nm::Placed> neurons;
  const int n = w * h * per_core;
  for (int i = 0; i < n; i++) neurons.push_back(nm::Placed{i / per_core, 0, {static_cast<std::int64_t>(g.below(4096)), 0}, 0});
  std::vector<nm::Connection> cs;
  for (int s = 0; s < n; s++)
    for (int t = 0; t < n; t++)
      if (g.uniform() < p) {
        const bool inhibitory = s % 5 == 0;
        const std::int32_t weight = inhibitory ? -static_cast<std::int32_t>(1000 + g.below(1500)) : static_cast<std::int32_t>(200 + g.below(500));
        cs.push_back(nm::Connection{static_cast<std::uint32_t>(s), static_cast<std::uint32_t>(t), static_cast<std::uint8_t>(1 + g.below(7)), weight});
      }
  return nm::build_image(base, neurons, cs);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- Programs ---------------------------------------------------------------------------------------------------------------------
  {
    const auto p = nm::Program::read(lif_text);
    const auto& c = p.cost();
    s.require("the LIF program reads: 2 additions, 1 multiplication, 3 comparisons, 4 selections, 1 rounding, nothing else",
              c.add == 2 && c.mul == 1 && c.compare == 3 && c.select == 4 && c.round == 1 && c.shift == 0 && c.logic == 0 && c.draw == 0 && p.assigns_spike(),
              "add " + std::to_string(c.add) + ", mul " + std::to_string(c.mul) + ", compare " + std::to_string(c.compare) + ", select " + std::to_string(c.select) + ", round " + std::to_string(c.round));
    const std::string head = "program x {\n  state v : s4.4;\n  param k : u0.8;\n  input a : s4.4;\n";
    const auto r1 = refusal([&] { (void)nm::Program::read(head + "  v <- w + a;\n}"); });
    const auto r2 = refusal([&] { (void)nm::Program::read(head + "  k <- a;\n}"); });
    const auto r3 = refusal([&] { (void)nm::Program::read(head + "  v <- a * 0.1;\n}"); });
    const auto r4 = refusal([&] { (void)nm::Program::read(head + "  v <- a > 0;\n}"); });
    const auto r5 = refusal([&] { (void)nm::Program::read(head + "  local t : s4.4;\n  v <- t;\n}"); });
    const auto r6 = refusal([&] { (void)nm::Program::read(head + "  v <- a +;\n}"); });
    s.require("refused, by name and line: an undeclared name, an assigned param, a literal that is not dyadic, a condition assigned to a number, a local read before it is assigned, a malformed text",
              r1.find("\"w\" is not declared") != std::string::npos && r1.find("line 5") != std::string::npos && r2.find("param") != std::string::npos &&
                  r3.find("not dyadic") != std::string::npos && r4.find("condition") != std::string::npos && r5.find("before it is assigned") != std::string::npos &&
                  r6.find("column") != std::string::npos,
              r6);
  }

  // ---- Against exact rationals ------------------------------------------------------------------------------------------------------
  {
    calx::random::Stream g(20261206, 14, 0, 0);
    int wrong = 0, total_overflows = 0, rounded = 0;
    std::string first;
    for (int t = 0; t < 3000; t++) {
      Gen gen{g, {}, {}, 0};
      for (int i = 0; i < 3; i++) {
        gen.fmt.push_back(gen.format());
        const auto& f = gen.fmt.back();
        gen.raw.push_back(f.min_raw() + static_cast<std::int64_t>(g.below(static_cast<std::uint64_t>(f.max_raw() - f.min_raw()) + 1)));
      }
      const auto [text, exact] = gen.expr(3);
      const auto target = gen.format();
      const R r = static_cast<R>(g.below(3));
      const auto o = g.uniform() < 0.5 ? ar::Overflow::wrap : ar::Overflow::saturate;
      std::ostringstream src;
      src << "program rnd {\n  param a : " << gen.fmt[0].str() << ", b : " << gen.fmt[1].str() << ", c : " << gen.fmt[2].str() << ";\n  local t : " << target.str()
          << ";\n  t <- " << text << " [" << rname(r) << ", " << (o == ar::Overflow::wrap ? "wrap" : "saturate") << "];\n  spike <- t >= 0;\n}\n";
      try {
        const auto p = nm::Program::read(src.str());
        nm::Interpreter in(p);
        std::vector<std::int64_t> v{gen.raw[0], gen.raw[1], gen.raw[2], 0};
        ar::Flags flags;
        NoDraws nd;
        in.run(v, &nd, flags);
        const bool rounds = p.statements()[0].rounds;
        auto [q, over] = round_exact(exact, target, r, o);
        const int expected_overflows = gen.overflows + (over ? 1 : 0);
        rounded += rounds;
        total_overflows += expected_overflows;
        if (Integer(static_cast<long long>(v[3])) != q || static_cast<int>(flags.total()) != expected_overflows || (!rounds && over)) {
          if (first.empty()) first = src.str() + " got " + std::to_string(v[3]) + ", flags " + std::to_string(flags.total()) + "; expected " + q.str() + ", " + std::to_string(expected_overflows);
          wrong++;
        }
      } catch (const std::exception& e) {
        if (first.empty()) first = src.str() + e.what();
        wrong++;
      }
    }
    s.require("3,000 random programs of depth three against exact rationals: every result and every overflow as declared (" + std::to_string(total_overflows) + " overflows, " +
                  std::to_string(rounded) + " assignments that round)",
              wrong == 0, first);
  }

  // ---- The LIF program against its recurrence ----------------------------------------------------------------------------------------
  {
    const auto p = nm::Program::read(lif_text);
    nm::Interpreter in(p);
    const ar::Format V(true, 8, 12), A(true, 15, 12), U16(false, 0, 16);
    const std::int64_t alpha = 62334, theta = 4096, reset = 0, tref = 2;
    std::vector<std::int64_t> regs(p.registers().size());
    std::int64_t v = 0, r = 0;
    calx::random::Stream g(20261206, 14, 1, 0);
    bool same = true;
    int spikes = 0;
    ar::Flags fa, fb;
    for (int t = 0; t < 300; t++) {
      const std::int64_t a = static_cast<std::int64_t>(g.below(900)) - 200;
      // the program: registers in declared order v, r, alpha, theta, v_reset, t_ref, a
      regs = {v, r, alpha, theta, reset, tref, a};
      NoDraws nd;
      const bool sp = in.run(regs, &nd, fa);
      // the recurrence by the arithmetic module
      std::int64_t v2;
      if (r > 0) v2 = reset;
      else {
        const std::int64_t prod = ar::mul(v, V, alpha, U16, ar::Format(true, 8, 28), ar::Rounding::floor, ar::Overflow::saturate, fb);  // exact: 28 fraction bits
        v2 = ar::add(prod, ar::Format(true, 8, 28), a, A, V, ar::Rounding::nearest_even, ar::Overflow::saturate, fb);
      }
      const bool sp2 = v2 >= theta;
      if (sp2) v2 = reset;
      const std::int64_t r2 = sp2 ? tref : std::max<std::int64_t>(r - 1, 0);
      same = same && sp == sp2 && regs[0] == v2 && regs[1] == r2;
      spikes += sp2;
      v = v2, r = r2;
    }
    s.require("the LIF program on one neuron for 300 steps of random input: state and spikes as the recurrence written with the arithmetic module (" + std::to_string(spikes) + " spikes)",
              same && spikes > 5);
  }

  // ---- Draws ------------------------------------------------------------------------------------------------------------------------
  {
    const auto p = nm::Program::read("program d {\n  local x : u3.0, y : u0.8;\n  x <- rand(u3);\n  y <- 0.2998046875 [stochastic, saturate];\n  spike <- x == 7;\n}\n");
    nm::Interpreter in(p);
    calx::random::Stream g(20261206, 14, 2, 0);
    StreamDraws sd;
    sd.g = &g;
    std::vector<int> hist(8, 0);
    double ysum = 0;
    const int n = 80000;
    ar::Flags f;
    std::vector<std::int64_t> regs(2);
    for (int i = 0; i < n; i++) {
      in.run(regs, &sd, f);
      hist[static_cast<std::size_t>(regs[0])]++;
      ysum += static_cast<double>(regs[1]);
    }
    double chi2 = 0;
    for (int k = 0; k < 8; k++) chi2 += std::pow(hist[static_cast<std::size_t>(k)] - n / 8.0, 2) / (n / 8.0);
    s.check("rand(u3) over 80,000 executions: χ² against uniform on 8 values (7 degrees of freedom; 0.1% point 24.3)", chi2, 24.3);
    // 307/1024 = 76.75/256: stochastic rounding gives 76 or 77, mean 76.75; the standard error of the mean is sqrt(0.75·0.25/n)
    s.check("307/1024 rounded stochastically into u0.8, 80,000 times: the mean against 76.75/256, in standard errors", std::fabs(ysum / n - 76.75) / std::sqrt(0.1875 / n), 4);
  }
  {
    const double lambda = 0.6;
    const auto th = nm::poisson_thresholds(lambda);
    double mean = 0, prev = 0;
    for (std::size_t j = 0; j < th.size(); j++) {
      const double pj = (static_cast<double>(th[j]) - prev) / 4294967296.0;
      mean += static_cast<double>(j) * pj;
      prev = static_cast<double>(th[j]);
    }
    mean += static_cast<double>(th.size()) * (1 - prev / 4294967296.0);
    s.check("the Poisson thresholds for λ = 0.6: the mean of the law they encode, relative", std::fabs(mean / lambda - 1), 1e-8);
    double sum = 0, sq = 0;
    const int n = 200000;
    for (int i = 0; i < n; i++) {
      const std::uint64_t u = ar::counter_bits(77, static_cast<std::uint64_t>(i % 1000), static_cast<std::uint64_t>(i / 1000)) >> 32;
      std::uint64_t k = 0;
      while (k < th.size() && u >= th[k]) k++;
      sum += static_cast<double>(k), sq += static_cast<double>(k * k);
    }
    const double m = sum / n, var = sq / n - m * m;
    s.check("200,000 counts drawn by the machine's counter-based generator: their mean against λ, in standard errors", std::fabs(m - lambda) / std::sqrt(var / n), 4);
    s.check("and their variance against λ, relative", std::fabs(var / lambda - 1), 0.02);
  }

  // ---- Admission --------------------------------------------------------------------------------------------------------------------
  {
    calx::random::Stream g(20261206, 14, 3, 0);
    const auto im = network(g, 3, 3, 20, 0.05, ar::Overflow::wrap, 5);
    s.require("a random network of 180 neurons built on a 3 × 3 mesh is admitted", nm::faults(im).empty(), nm::faults(im).empty() ? "" : nm::faults(im)[0]);
    auto broken = im;
    std::uint32_t key = 0;
    for (const auto& [k, mask] : broken.tables[4].entries)
      if (mask != 1) key = k;
    broken.tables[4].entries.erase(key);
    const auto f1 = nm::faults(broken);
    auto b2 = im;
    b2.cores[0].deliveries[0]++;
    const auto f2 = nm::faults(b2);
    auto b3 = im;
    b3.cores[1].synapses[0].delay = 0;
    const auto f3 = nm::faults(b3);
    auto b4 = im;
    b4.cores[2].synapses[0].weight = 1 << 20;
    const auto f4 = nm::faults(b4);
    auto b5 = im;
    b5.cores[3].key[0] = b5.cores[0].key[0];
    const auto f5 = nm::faults(b5);
    auto has = [](const std::vector<std::string>& f, const std::string& what) {
      for (const auto& x : f)
        if (x.find(what) != std::string::npos) return true;
      return false;
    };
    s.require("refused, each by name: a router's entry removed, a wrong count of deliveries, a delay of 0, a weight out of range, a shared key",
              has(f1, "router 4 has no entry for the key " + std::to_string(key)) && has(f2, "declares") && has(f3, "delay of 0") && has(f4, "weight outside") && has(f5, "shares the key"));
  }

  // ---- The two levels -----------------------------------------------------------------------------------------------------------
  calx::random::Stream g(20261206, 14, 4, 0);
  const auto im = network(g, 4, 4, 30, 0.03, ar::Overflow::wrap, 11);
  const std::uint32_t steps = 300;
  const auto l1 = nm::run_functional(im, steps);
  nm::MachineParams mp;
  const auto l2 = nm::run_transactions(im, steps, mp);
  s.require("a random network of 480 neurons on a 4 × 4 mesh, 300 steps: L1 spikes and L2 spikes identical, step for step (P5; " + std::to_string(l1.spikes.size()) + " spikes)",
            l1.spikes == l2.spikes && l1.spikes.size() > 1000 && l2.complete);
  s.require("nothing late, misdelivered or unroutable at L2, and no accumulator wrapped", l2.late == 0 && l2.misdelivered == 0 && l2.unroutable == 0 && l2.accumulator_overflows == 0);
  {
    bool same = true;
    std::string where;
    for (std::size_t c = 0; c < im.cores.size(); c++)
      for (std::size_t a = 0; a < l1.vocabulary.actions().size(); a++) {
        const auto& name = l1.vocabulary.actions()[a];
        if (name == "barrier message" || name == "router flit" || name == "link bit-mm") continue;
        if (l1.ledger.count(c, a) != l2.ledger.count(c, a)) {
          same = false;
          where = "core " + std::to_string(c) + ", " + name;
        }
      }
    double synops = 0;
    for (const auto& [t, key] : l1.spikes)
      for (const auto& core : im.cores) {
        const auto it = core.axons.find(key);
        if (it != core.axons.end()) synops += it->second.length;
      }
    s.require("every core's count of every action it performs is the same at both levels, and the synops are the rows' lengths over the spikes", same && l1.ledger.total(l1.actions.synop) == synops, where);
  }
  {
    const auto part = nm::partition_by_rows(im, 4);
    const auto l2p = nm::run_transactions(im, steps, mp, part, 4);
    bool same_ledger = true;
    for (std::size_t c = 0; c < l2.ledger.components(); c++)
      for (std::size_t a = 0; a < l2.ledger.actions(); a++) same_ledger = same_ledger && l2.ledger.count(c, a) == l2p.ledger.count(c, a);
    s.require("L2 in four logical processes (bands of rows) on four threads: the same spikes, ticks, end and ledger (" + std::to_string(l2p.windows) + " windows)",
              l2p.spikes == l2.spikes && l2p.ticks == l2.ticks && l2p.end == l2.end && same_ledger);
  }
  {
    // The barrier's step is at least the busiest core's update plus a control latency each way.
    std::int64_t least = std::numeric_limits<std::int64_t>::max();
    for (std::size_t t = 0; t + 1 < l2.ticks.size(); t++) least = std::min(least, l2.ticks[t + 1] - l2.ticks[t]);
    std::uint32_t most = 0;
    for (const auto& c : im.cores) most = std::max(most, c.neurons);
    const std::int64_t bound = mp.core.phase + static_cast<std::int64_t>(most) * mp.core.update + 2 * mp.control;
    s.require("no step of the quiescent barrier is shorter than the busiest core's update and the two control latencies (" + std::to_string(least) + " ≥ " + std::to_string(bound) + " ticks)",
              least >= bound);
    std::int64_t longest = 0;
    for (std::size_t t = 0; t + 1 < l2.ticks.size(); t++) longest = std::max(longest, l2.ticks[t + 1] - l2.ticks[t]);
    auto periodic = mp;
    periodic.barrier = nm::Barrier::periodic;
    periodic.period = longest + 20000;
    const auto slow = nm::run_transactions(im, steps, periodic);
    s.require("periodic ticks with a period longer than every quiescent step: L1's spikes, nothing late", slow.spikes == l1.spikes && slow.late == 0 && slow.complete);
    periodic.period = bound / 2;
    const auto fast = nm::run_transactions(im, steps, periodic);
    std::size_t differ = 0;
    for (std::size_t k = 0; k < std::min(fast.spikes.size(), l1.spikes.size()); k++) differ += fast.spikes[k] != l1.spikes[k];
    s.require("periodic ticks at half the least step: weights arrive late and are counted, updates lag, and the spikes differ (" + std::to_string(fast.late) + " weights late)",
              fast.late > 0 && fast.lagging > 0 && fast.spikes != l1.spikes);
  }
  {
    calx::random::Stream g2(20261206, 14, 5, 0);
    auto sat = network(g2, 2, 2, 25, 0.5, ar::Overflow::saturate, 3);
    sat.accumulator = ar::Format(true, 3, 12);  // a narrow accumulator, and the program's input with it
    sat.program.replace(sat.program.find("input a : s15.12"), 16, "input a : s3.12 ");
    for (auto& core : sat.cores)
      for (auto& y : core.synapses) y.weight = std::clamp<std::int32_t>(y.weight * 8, -32768, 32767);
    const auto run = nm::run_functional(sat, 50);
    s.require("a narrow saturating accumulator under dense input: its saturations are reported", run.accumulator_overflows > 0, std::to_string(run.accumulator_overflows) + " saturations");
  }

  return s.done();
}
