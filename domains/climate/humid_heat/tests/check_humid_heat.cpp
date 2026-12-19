#include <climate/humid_heat/frequency.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <limits>
#include <map>

namespace {
using namespace climate::humid_heat;
using calx::verification::Suite;
using Panel = std::vector<Air>;
constexpr auto rh = Moisture::relative_humidity;
constexpr auto pv = Moisture::vapour_pressure;
constexpr auto nan_value = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}

void psychrometrics(Suite& s) {
  const Air a{30, 60, 101325};
  const State x = evaluate(a);
  // ASHRAE Fundamentals 2017 ch. 1 example 1, graphical precision.
  const auto chart = evaluate({40, 14, 101325});
  s.check("ASHRAE chart wet bulb", chart.wet - 20, .2);
  s.check("ASHRAE chart ratio", chart.ratio - .0065, .0002);
  s.check("ASHRAE chart enthalpy", chart.enthalpy - 56.7, .4);
  // PsychroLib SI, test_TWetBulb_RelHum, 0.1% reference tolerance.
  s.check("external PsychroLib point", evaluate({7, 61, 100000}).wet - 3.92667433781955, .00393);
  s.check("thermodynamic temperature", x.wet - 23.81268407302592, 1e-10);
  s.check("vapour pressure", x.vapour_pressure - 2547.6181461555625, 1e-8);
  s.check("humidity ratio", x.ratio - .016040902665907755, 1e-14);
  s.check("enthalpy", x.enthalpy - 71.19337993619295, 1e-10);
  s.check("highland", evaluate({40, 20, 85000}).wet - 21.123667469888403, 1e-10);
  s.check("near saturation", evaluate({22.4, 99, 50001}).wet - 22.26151531151279, 1e-10);
  s.check("zero vapour", evaluate({45, 0, 90000}).wet - 15.188952457330025, 1e-10);
  for (auto u : {Air{0, 100, 50000}, Air{60, 100, 115000}, Air{18, 100, 91000}}) {
    const auto saturated = evaluate(u);
    s.require("saturation exactly dry", saturated.wet == u.dry);
    s.require("saturation tangency", saturated.slope.dry == 1 && saturated.slope.pressure == 0);
    s.require("threshold tie", exceeds(u, {u.dry, u.dry}));
  }
  // Add liquid water at w to reach saturation. Check enthalpy closure
  // independently of the working form of the root equation.
  double balance = 0, g_t = 0, g_h = 0, g_p = 0;
  for (double t : {12., 20., 36., 51.})
    for (double h : {32., 49., 73., 99.})
      for (double p : {65000., 85100., 101580.}) {
        auto q = evaluate({t, h, p}), wet = evaluate({q.wet, 100, p});
        balance = std::max(balance, std::abs(q.enthalpy + (wet.ratio - q.ratio) * 4.186 * q.wet - wet.enthalpy));
        g_t = std::max(
            g_t, std::abs(q.slope.dry - (evaluate({t + .0001, h, p}).wet - evaluate({t - .0001, h, p}).wet) / .0002));
        g_h = std::max(g_h,
                       std::abs(q.slope.rh - (evaluate({t, h + .0001, p}).wet - evaluate({t, h - .0001, p}).wet) / .0002));
        g_p = std::max(g_p, std::abs(q.slope.pressure - (evaluate({t, h, p + 1}).wet - evaluate({t, h, p - 1}).wet) / 2));
        s.require("inclusive wet tie", exceeds({t, h, p}, {q.wet}));
        s.require("positive pressure response", q.slope.pressure > 0 && q.wet < t);
      }
  s.check("liquid enthalpy closure", balance, 2e-10);
  s.check("dry derivative", g_t, 2e-8);
  s.check("humidity derivative", g_h, 2e-8);
  s.check("pressure derivative", g_p, 2e-12);
  const auto box = envelope(a, {.3, 2, 500});
  double lo = 100, hi = 0;
  for (double t : {29.7, 30.3})
    for (double h : {58., 62.})
      for (double p : {100825., 101825.}) {
        auto w = evaluate({t, h, p}).wet;
        lo = std::min(lo, w);
        hi = std::max(hi, w);
      }
  s.check("lower corner", box.lower - lo, 1e-11);
  s.check("upper corner", box.upper - hi, 1e-11);
  s.require("bounded humidity support", envelope({30, 99, 100000}, {0, 4, 0}).upper == 30);
  std::array<ErrorMode, 2> modes{{{1, 2, 0}, {0, 0, 10}}};
  s.check("shared noise", linearized_sd({1, -.5, .2}, modes) - 2, 1e-14);
  const auto b = at_fixed_vapour(a, 28);
  s.check("vapour conserved", evaluate(b).vapour_pressure - x.vapour_pressure, 1e-10);
  const auto d = contrast(a, b), back = contrast(b, a);
  s.check("fixed vapour", d.vapour, 2e-12);
  s.check("symmetric path sums", d.difference - d.temperature - d.humidity, 1e-12);
  s.check("antisymmetry", d.temperature + back.temperature, 1e-12);
  s.require("fixed RH and fixed vapour differ", d.humidity > 0 && d.temperature < d.temperature_at_fixed_vapour);
  s.check("fixed RH humidity", contrast(a, {29, 60, 101325}).humidity, 1e-12);
}

struct Histogram {
  std::map<int, std::uint64_t> counts;
  long double mean = 0, var = 0;
  int observed = 0;
};

// Full enumeration with repeated values labelled and with solved wet
// bulbs instead of evaluating the residual directly at the threshold.
Histogram enumerate(const Panel& data, std::size_t blocks, Threshold c, Moisture m, const Panel& ref = {}) {
  const std::size_t slots = data.size() / blocks;
  std::vector<std::size_t> p(blocks);
  std::iota(p.begin(), p.end(), 0);
  Histogram out;
  int n = 0;
  auto score = [&](const Panel& panel) {
    int count = 0;
    for (std::size_t i = 0; i < data.size(); i++) {
      auto a = panel[i];
      auto donor = panel[p[i / slots] * slots + i % slots];
      a.rh = m == rh ? donor.rh : at_fixed_vapour(donor, a.dry).rh;
      count += a.dry >= c.dry && evaluate(a).wet >= c.wet;
    }
    return count;
  };
  do {
    const int k = score(data) - (ref.empty() ? 0 : score(ref));
    if (n++ == 0) out.observed = k;
    out.mean += k;
    ++out.counts[k];
  } while (std::next_permutation(p.begin(), p.end()));
  out.mean /= n;
  for (auto [k, num] : out.counts)
    out.var += (k - out.mean) * (k - out.mean) * num / n;
  return out;
}
void compare(Suite& s, const Panel& data, std::size_t n, Threshold c, Moisture m, const Panel& ref = {}) {
  auto h = enumerate(data, n, c, m, ref);
  auto d = block_pairings(data, n, c, m, ref);
  s.require("support", d.first == h.counts.begin()->first && d.last() == h.counts.rbegin()->first);
  s.require("diagonal", d.observed == h.observed);
  s.check("block mean", d.mean - h.mean, 1e-12);
  s.check("block variance", d.variance - h.var, 1e-12);
  bool equal = true;
  for (int j = d.first; j <= d.last(); j++)
    equal &= h.counts[j] == d.counts[j - d.first];
  s.require("block count law", equal);
  s.require("tails", d.at_least(d.first) == 1 && d.at_least(d.last() + 1) == 0);
  s.check("last mass", d.at_least(d.last()) * d.permutations - h.counts[d.last()], 1e-10);
  if (n == data.size() && ref.empty()) {
    auto p = pairings(data, c, m);
    s.require("greedy extrema", static_cast<int>(p.least) == d.first && static_cast<int>(p.most) == d.last());
    s.require("observed", static_cast<int>(p.observed) == d.observed);
    s.check("staircase mean", p.mean - h.mean, 1e-12);
    s.check("staircase variance", p.variance - h.var, 1e-12);
  }
}

void dependence(Suite& s) {
  Panel a{{26, 50, 90000}, {30, 50, 88000}, {30, 64, 102000}, {31, 32, 95000}, {24, 61, 91000}, {28, 40, 102500}};
  auto b = a;
  std::rotate(b.begin(), b.begin() + 1, b.end());
  for (auto m : {rh, pv}) {
    for (auto c : {Threshold{21}, Threshold{19, 29}}) {
      compare(s, a, 6, c, m);
      compare(s, a, 3, c, m);
      compare(s, a, 3, c, m, b);
    }
    compare(s, {a[0]}, 1, {19}, m);
    compare(s, Panel(5, a[0]), 5, {19}, m);
  }
  compare(s, a, 6, {42}, rh);
  compare(s, a, 6, {0}, rh);
  Panel ties{{26, 100, 85000}, {26, 50, 93000}, {26, 100, 97000}};
  compare(s, ties, 3, {26, 26}, rh);
  auto f = frequency(ties, {26, 26}, {.2, 1, 50});
  s.require("closed count envelope", f.observations == 3 && f.certain == 0 && f.observed == 2 && f.possible == 2);
  auto z = frequency(ties, {26, 26});
  s.require("no uncertainty", z.certain == z.observed && z.possible == z.observed);
  const auto high = block_pairings(Panel(13, a[0]), 13, {12}, pv);
  s.require("thirteen factorial", high.permutations == 6227020800ULL && high.counts.size() == 1);
  auto low = block_pairings(Panel(8, a[0]), 4, {40}, rh, Panel(8, {41, 100, 85000}));
  s.require("signed scores", low.first == -8 && low.observed == -8 && low.counts[0] == 24);
  Panel long_series;
  for (int i = 0; i < 10000; i++) {
    long_series.push_back({18, 40, 100000});
    long_series.push_back({32, 70, 100000});
  }
  auto many = pairings(long_series, {23}, rh);
  s.require("large panel extrema", many.least == 0 && many.most == 10000);
  s.check("hypergeometric mean", many.mean - 5000, 1e-12);
  s.check("hypergeometric variance", many.variance - 25000000. / 19999, 1e-11);
  Panel panel{{18, 40, 100000}, {18, 40, 100000}, {32, 70, 100000}, {32, 70, 100000}};
  auto blocks = block_pairings(panel, 2, {23}, rh);
  auto clock = clock_pairings(panel, 2, {23}, rh);
  s.require("persistent whole days", blocks.counts == std::vector<std::uint64_t>{1, 0, 1});
  s.require("independent half-days", clock.probability == std::vector<long double>{.25L, .5L, .25L});
  s.check("mean invariant", clock.mean - blocks.mean, 1e-14);
  s.check("variance changes", clock.variance - blocks.variance / 2, 1e-14);
  s.require("clock tail", clock.at_least(1) == .75L && clock.at_least(3) == 0 && clock.at_least(-1) == 1);
  auto other = panel;
  for (auto& x : other)
    x.rh = 110 - x.rh;
  auto gap = clock_pairings(panel, 2, {23}, rh, other);
  s.require("signed support", gap.observed == 2 && gap.first == -2 && gap.last() == 2);
  s.require("synchronous pairing", gap.probability == std::vector<long double>{.25L, 0, .5L, 0, .25L});
  s.require("subzero classifiable", !exceeds({3, 0, 101325}, {0}));
}

void invalid(Suite& s) {
  Air a{30, 60, 101325};
  Panel pairs{{34, 100, 101325}, {20, 60, 101325}};
  for (Air bad : {Air{20, -1, 90000}, Air{20, 101, 90000}, Air{25, nan_value, 90000}, Air{-1, 40, 90000},
                  Air{80, 40, 90000}, Air{20, 50, 1013}})
    s.require("invalid air", rejects([&] { evaluate(bad); }));
  s.require("below freezing", rejects<std::domain_error>([] { evaluate({3, 0, 101325}); }));
  s.require("negative width", rejects([&] { envelope(a, {0, 0, -1}); }));
  s.require("rain cross state", rejects<std::domain_error>([&] { contrast(pairs[0], pairs[1]); }));
  s.require("pressure mismatch", rejects([&] { contrast(a, {30, 60, 100000}); }));
  s.require("invalid dry replacement", rejects<std::domain_error>([&] { at_fixed_vapour(a, 1); }));
  s.require("invalid gradient", rejects([] { linearized_sd({nan_value, 0, 0}, {}); }));
  s.require("empty events", rejects([] { frequency({}, {18}); }));
  s.require("threshold", rejects([&] { frequency(pairs, {nan_value}); }));
  s.require("conditional support", rejects<std::domain_error>([&] { pairings(pairs, {18}, pv); }));
  s.require("slot support", block_pairings(pairs, 1, {18}, pv).permutations == 1);
  s.require("forbidden permutation", rejects<std::domain_error>([&] { block_pairings(pairs, 2, {18}, pv); }));
  s.require("unmatched sites", rejects([&] { block_pairings(pairs, 1, {18}, rh, Panel{a}); }));
  s.require("zero blocks", rejects([&] { block_pairings(pairs, 0, {18}, rh); }));
  s.require("ragged", rejects([&] { block_pairings(pairs, 3, {18}, rh); }));
  s.require("capacity", rejects<std::length_error>([&] { block_pairings(Panel(13 * 200, a), 13, {18}, rh); }));
  s.require("convolution guard", rejects<std::length_error>([&] { clock_pairings(Panel(8194, a), 2, {18}, rh); }));
  s.require("factorial guard", rejects([&] { block_pairings(Panel(14, a), 14, {18}, rh); }));
}
} // namespace

int main() {
  Suite s;
  psychrometrics(s);
  dependence(s);
  invalid(s);
  return s.done();
}
