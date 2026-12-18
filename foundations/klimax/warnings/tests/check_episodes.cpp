#include <klimax/warnings/episodes.hpp>
#include <calx/verification/check.hpp>
#include <functional>

namespace {
using namespace klimax::warnings;
using calx::verification::Suite;
void invalid(Suite& s, const char* what, std::function<void()> fn) {
  try {
    fn();
    s.require(what, false);
  } catch (const std::invalid_argument&) {
    s.require(what, true);
  }
}

void alarms(Suite& s) {
  using V = std::optional<Real>;
  auto times = [](Rule r, std::vector<V> x) {
    Gate gate(r);
    Times a;
    for (size_t i = 0; i < x.size(); ++i)
      if (gate.push(x[i])) a.push_back(i);
    return a;
  };
  s.require("strict trigger and hysteresis", times({2, 1}, {2, 3, 2, 3, 1, 4}) == Times{1, 5});
  s.require("missing breaks persistence", times({2, 1, 2}, {3, {}, 4, 5, 6}) == Times{3});
  s.require("missing does not reset", times({2, 1}, {3, {}, 4, 0, 6}) == Times{0, 4});
  s.require("reset during refractory", times({2, 1, 2, 3}, {3, 4, 0, 4, 5, 6, 7}) == Times{1, 6});
  s.require("full lead required", audit(Times{1}, Times{3}, 0, 10, {3, 5}).false_alerts == Times{1});
  auto a = audit(Times{1, 4, 5, 8, 9, 10, 19}, Times{1, 5, 7, 12, 18}, 0, 20, {2, 4});
  s.require("three distinct warnings",
            a.hits.size() == 3 && a.hits[0].lead() == 4 && a.hits[1].lead() == 3 && a.hits[2].lead() == 4);
  s.require("no second credit", a.redundant == Times{5, 9, 10});
  s.require("censor at end", a.censored == Times{19});
  s.require("two misses", a.missed == Times{1, 18});
  s.require("left truncated opportunity reported", a.partial_events == Times{1});
  s.check("sensitivity includes partial", a.sensitivity().value() - .6L, 1e-15);
  s.check("precision omits censored", a.precision().value() - .5L, 1e-15);
  auto b = audit(Times{4, 8, 11}, {}, 1, 12, {1, 4});
  s.require("run with no event", !b.sensitivity() && b.false_alerts == Times{4, 8} && b.censored == Times{11});
  s.require("empty alarms", !audit({}, Times{6}, 0, 7, {1, 2}).precision());
  const auto last = std::numeric_limits<size_t>::max();
  s.require("safe timestamp difference", audit(Times{last - 1}, Times{last}, last - 5, last, {1, 8}).hits.size() == 1);
  invalid(s, "unsorted alerts", [] { audit(Times{4, 3}, {}, 0, 5, {1, 4}); });
  invalid(s, "events duplicated", [] { audit({}, Times{4, 4}, 0, 5, {1, 4}); });
  invalid(s, "post-run event", [] { audit({}, Times{4}, 0, 3, {1, 4}); });
  invalid(s, "instant credit", [] { audit({}, {}, 0, 3, {0, 4}); });
  invalid(s, "overlapping thresholds", [] { Gate({1, 2}); });
  invalid(s, "zero persistence", [] { Gate({2, 2, 0}); });
  invalid(s, "invalid statistic", [] { Gate({1, 1}).push(NAN); });
}

void conformal(Suite& s) {
  const Row control{4, 3, 1, 5, 6, 5, 8, 2, 9};
  s.require("insufficient independent runs", !calibrate(control, .05L).threshold);
  s.require("rank one", calibrate(control, .1L).threshold == 9);
  s.require("rank two", calibrate(control, .2L).threshold == 8);
  s.require("ties", calibrate(control, .4L).threshold == 5);
  for (size_t n : {2, 5, 10, 13})
    for (int q = 1; q < 10; ++q) {
      const Real alpha = Real(q) / 10;
      size_t errors = 0;
      for (size_t held = 0; held < n; ++held) {
        Row others;
        for (size_t i = 0; i < n; ++i)
          if (i != held) others.push_back(i / 2);
        auto r = calibrate(others, alpha);
        if (r.threshold && held / 2 > *r.threshold) ++errors;
      }
      s.require("exchangeable full-run rank bound", Real(errors) / n <= alpha);
    }
  invalid(s, "empty controls", [] { calibrate({}, .1L); });
  invalid(s, "nonfinite controls", [] { calibrate(Row{NAN}, .1L); });
}

// Independent enumeration of every injection, allowing crossed matches.
size_t solve(std::span<const size_t> a, const Times& e, Lead h, unsigned used = 0) {
  if (a.empty()) return 0;
  size_t best = solve(a.subspan(1), e, h, used);
  for (size_t i = 0; i < e.size(); ++i)
    if (!(used & (1u << i)) && e[i] >= a[0] + h.minimum && e[i] <= a[0] + h.maximum)
      best = std::max(best, 1 + solve(a.subspan(1), e, h, used | (1u << i)));
  return best;
}
void enumerate(Suite& s) {
  auto bits = [](unsigned m) {
    Times v;
    for (size_t i = 0; i < 6; ++i)
      if ((m >> i) & 1) v.push_back(i);
    return v;
  };
  for (size_t lo = 1; lo <= 4; ++lo)
    for (size_t hi = lo; hi <= 5; ++hi) {
      bool best = true, complete = true;
      for (unsigned i = 0; i < 64; ++i)
        for (unsigned j = 0; j < 64; ++j) {
          const auto x = bits(i), y = bits(j);
          const auto a = audit(x, y, 0, 5, {lo, hi});
          best &= a.hits.size() == solve(x, y, {lo, hi});
          complete &= a.hits.size() + a.missed.size() == y.size() &&
                      a.hits.size() + a.false_alerts.size() + a.censored.size() + a.redundant.size() == x.size();
          for (auto h : a.hits)
            complete &= h.lead() >= lo && h.lead() <= hi;
          for (auto t : a.redundant)
            complete &=
                std::any_of(a.hits.begin(), a.hits.end(), [&](Match h) { return t + lo <= h.event && h.event <= t + hi; });
        }
      s.require("all 4096 histories maximize timely matches", best);
      s.require("no missing charges or double counts", complete);
    }
}
} // namespace
int main() {
  Suite s;
  alarms(s);
  conformal(s);
  enumerate(s);
  return s.done();
}
