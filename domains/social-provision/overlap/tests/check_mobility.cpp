#include "common.hpp"
#include <social_provision/overlap/mobility.hpp>
#include <array>
#include <numeric>

namespace {
double sum(const Values& x) { return std::accumulate(x.begin(), x.end(), 0.); }

void audit(Suite& s, const Laws& first, const Laws& last, double left, double right, const TransitionPlan& p,
           const Values& score) {
  const auto n = first.size();
  auto a = p.departures, b = p.arrivals;
  for (Mask i = 0; i < n; ++i)
    for (Mask j = 0; j < n; ++j) {
      a[i] += left * p.joint[i * n + j];
      b[j] += right * p.joint[i * n + j];
    }
  s.require("both full populations match reports", first.accepts(a) && last.accepts(b));
  s.require("reconstructed distributions", p.first == a && p.last == b);
  s.require("nonnegative transition probabilities", *std::min_element(p.joint.begin(), p.joint.end()) >= -1e-9);
  near(s, "unit conditional mass", sum(p.joint), 1);
  near(s, "unmatched earlier fraction", sum(p.departures), 1 - left);
  near(s, "unmatched later fraction", sum(p.arrivals), 1 - right);
  near(s, "objective on witness", mean(score, p.joint), p.value);
}

// If the marginal rate is p and a share f of this wave is retained,
// it is possible to put at most 1-f of the event in the unmatched group.
void binary(Suite& s) {
  for (auto [f, g] : std::array<std::pair<double, double>, 4>{{{1, 1}, {.8, .6}, {.5, 1}, {1, .75}}}) {
    for (double p : {0., .3, .74, 1.})
      for (double q : {0., .27, .83, 1.}) {
        auto a = sample({p}), b = sample({q});
        Mobility flow(a, b, f, g);
        auto loss = flow.score([](Mask i, Mask j) { return i && !j; });
        auto out = flow.bounds(loss);
        const double min_p = std::max(0., (p - 1 + f) / f), max_p = std::min(1., p / f);
        const double min_q = std::max(0., (q - 1 + g) / g), max_q = std::min(1., q / g);
        near(s, "exit lower", out.lower.value, std::max(0., min_p - max_q));
        near(s, "exit upper", out.upper.value, std::min(max_p, 1 - min_q));
        audit(s, a, b, f, g, out.lower, loss);
        audit(s, a, b, f, g, out.upper, loss);
      }
  }
}

void paired(Suite& s) {
  Mobility both(sample({.6}), sample({.4}));
  const auto exit = both.score([](Mask i, Mask j) { return i && !j; });
  const auto entry = both.score([](Mask i, Mask j) { return !i && j; });
  const auto churn = both.score([](Mask i, Mask j) { return i != j; });
  auto net = both.bounds(contrast(exit, entry));
  near(s, "exit minus entry is fixed", net.lower.value, .2);
  near(s, "every plan shares the same net", net.width(), 0);
  auto unrestricted = both.bounds(churn);
  near(s, "complete reversal possible", unrestricted.upper.value, 1.);
  both.observe(churn, .31, .46);
  auto out = both.bounds(exit);
  near(s, "churn lower binds", out.lower.value, .255);
  near(s, "churn upper binds", out.upper.value, .33);
  near(s, "other direction on lower witness", mean(entry, out.lower.joint), .055);
  near(s, "other direction on upper witness", mean(entry, out.upper.joint), .13);
  both.observe(entry, .2, 1);
  rejects<std::domain_error>(s, "impossible paired report", [&] { both.bounds(exit); });

  auto a = sample({.6});
  Laws b(1);
  b.observe(b.event(1), .2, .5);
  Mobility uncertain(a, b);
  auto gap = uncertain.bounds(contrast(entry, exit));
  near(s, "signed net lower", gap.lower.value, -.4);
  near(s, "signed net upper", gap.upper.value, -.1);
  uncertain.observe(entry, 0, 0);
  near(s, "one way changes", uncertain.bounds(churn).upper.value, .4);
}

// Full marginals with six equal atoms give an assignment problem. Enumerate
// every permutation independently for a variety of non-symmetric costs.
void assignments(Suite& s) {
  const std::array<Mask, 6> before = {1, 1, 3, 0, 2, 2}, after = {3, 1, 2, 3, 0, 3};
  auto distribution = [](const auto& labels) {
    Laws pop(2);
    for (Mask x = 0; x < 4; ++x)
      pop.observe(pop.event(x, 3 ^ x), std::count(labels.begin(), labels.end(), x) / 6.);
    return pop;
  };
  auto a = distribution(before), b = distribution(after);
  Mobility closed(a, b);
  for (int t = 0; t < 12; ++t) {
    auto score = closed.score([=](Mask i, Mask j) { return std::sin((2 * i + 3) * (j + 1) + t); });
    double lo = 1, hi = -1;
    std::array<int, 6> order = {0, 1, 2, 3, 4, 5};
    do {
      double v = 0;
      for (unsigned i = 0; i < 6; ++i)
        v += score[4 * before[i] + after[order[i]]] / 6;
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    } while (std::next_permutation(order.begin(), order.end()));
    auto out = closed.bounds(score);
    near(s, "minimum over 720 links", out.lower.value, lo);
    near(s, "maximum over 720 links", out.upper.value, hi);
    audit(s, a, b, 1, 1, out.lower, score);
    audit(s, a, b, 1, 1, out.upper, score);
  }
}

void overlap(Suite& s) {
  Mobility flow(sample({.7, .2}), sample({.5, .6}));
  auto changes = flow.score([](Mask i, Mask j) { return .5 * std::popcount(i ^ j); });
  // Marginal mismatches can be minimized simultaneously by matching
  // each bit monotonically, then taking independent pairs across bits.
  auto result = flow.bounds(changes);
  near(s, "minimum edits", result.lower.value, .3);
  near(s, "maximum edits", result.upper.value, .8);
  // With the headcount fixed at both dates no bit outside the counted group
  // is free if the threshold is one and a single bit exhausts the rate.
  Laws a = sample({.5, .5}), b = sample({.5, .5});
  auto any = CountingRule({1, 1}, 1).headcount();
  a.observe(any, .5);
  b.observe(any, 1);
  Mobility linked(a, b);
  auto stress = linked.bounds(changes);
  near(s, "changing overlap forces an edit", stress.lower.value, .5);
  near(s, "exactly one edit for every person", stress.upper.value, .5);
  auto all = linked.bounds(linked.score([](Mask i, Mask j) { return i != j; }));
  near(s, "same marginal rates can hide complete turnover in patterns", all.lower.value, 1);
}

void common_profiles_test(Suite& s) {
  auto pair = common_profiles({sample({.6}), sample({.4})});
  near(s, "total variation identity", pair.fraction, .8);
  near(s, "shared non-event", pair.common[0], .4);
  near(s, "shared event", pair.common[1], .4);
  auto fixed = [](Mask i, Mask j) {
    Laws p(2);
    p.observe(p.event(i, 3 ^ i), .5);
    p.observe(p.event(j, 3 ^ j), .5);
    return p;
  };
  std::vector<Laws> triangle = {fixed(0, 1), fixed(1, 2), fixed(0, 2)};
  for (int i = 0; i < 3; ++i)
    near(s, "each pair has half in common", common_profiles({triangle[i], triangle[(i + 1) % 3]}).fraction, .5);
  near(s, "three-way intersection empty", common_profiles(triangle).fraction, 0);
  Laws a(1), b(1);
  a.observe(a.event(1), .1, .4);
  b.observe(b.event(1), .65, .8);
  auto result = common_profiles({a, b, Laws(1)});
  near(s, "closest interval endpoints", result.fraction, .75);
  near(s, "earlier bound binds", result.populations.at(0)[1], .4);
  near(s, "later bound binds", result.populations.at(1)[1], .65);
  auto c = sample({.3, .6});
  auto d = sample({.7, .4});
  auto e = sample({.1, .5});
  auto f = sample({.15, .9});
  for (const auto& u : {a, b}) {
    for (const auto& v : {a, b}) {
      Mobility m(u, v);
      auto loss = m.bounds(m.score([](Mask i, Mask j) { return i != j; }));
      near(s, "interval transport complement", common_profiles({u, v}).fraction, 1 - loss.lower.value);
    }
  }
  for (const auto& u : {c, d, e, f}) {
    for (const auto& v : {c, d, e, f}) {
      Mobility m(u, v);
      auto loss = m.bounds(m.score([](Mask i, Mask j) { return i != j; }));
      near(s, "common profile versus full coupling", common_profiles({u, v}).fraction, 1 - loss.lower.value);
    }
  }
  rejects(s, "too few waves", [&] { common_profiles({a}); });
  rejects(s, "unaligned patterns", [&] { common_profiles({a, c}); });
  rejects<std::length_error>(s, "dense workspace cap", [] { common_profiles(std::vector<Laws>(8, Laws(10))); });
  a.observe(a.event(1), .9);
  rejects<std::domain_error>(s, "inconsistent first release", [&] { common_profiles({a, b}); });
}

void malformed(Suite& s) {
  auto a = sample({.3});
  rejects(s, "nonmatching dimensions", [&] { Mobility z(a, Laws(2)); });
  rejects(s, "large dense problem", [] { Mobility z(Laws(7), Laws(7)); });
  for (auto p : {-1., 0., 1.1, nan_value}) {
    rejects(s, "invalid first share", [&] { Mobility z(a, a, p, 1); });
    rejects(s, "invalid last share", [&] { Mobility z(a, a, 1, p); });
  }
  Mobility x(a, a);
  rejects(s, "nonfinite score", [&] { x.score([](Mask, Mask) { return nan_value; }); });
  rejects(s, "oversized score", [&] { x.bounds({0, 0, 0, 2}); });
  rejects(s, "short score", [&] { x.bounds({0, 0, 0}); });
  rejects(s, "reversed bounds", [&] { x.observe({0, 0, 0, 1}, .5, .2); });
  rejects(s, "missing report score", [&] { x.observe({}, 0, 1); });
  rejects(s, "nonfinite linked report", [&] { x.observe({0, 0, 0, 1}, nan_value, 1); });
  for (int i = 0; i < 128; ++i)
    x.observe({0, 0, 0, 1}, 0, 1);
  rejects<std::length_error>(s, "report count", [&] { x.observe({0, 0, 0, 1}, 0, 1); });
}
} // namespace
int main() {
  Suite s;
  binary(s);
  paired(s);
  assignments(s);
  overlap(s);
  common_profiles_test(s);
  malformed(s);
  return s.done();
}
