#include <urban/reliability/policy.hpp>
#include <urban/transit/transit.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <random>

namespace {
using namespace urban::reliability;
using calx::verification::Suite;
using Batch = std::vector<Demand>;
using Service = std::vector<Vehicle>;
using Matrix = std::vector<std::vector<Burden>>;
constexpr double inf = std::numeric_limits<double>::infinity();

template <class F> bool refused(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

void streams(Suite& s) {
  const Service regular{{7, 70, inf}, {2, 10, inf}, {5, 50, inf}, {3, 30, inf}};
  const auto uniform = board(Batch{{0, 10, 70, 120}}, regular, 70);
  auto basic = summarize(uniform, 15);
  s.check("uniform headway mean", basic.mean - 10, 1e-12);
  s.check("uniform headway quantile", basic.quantile - 18, 1e-12);
  s.check("uniform upper decile average", basic.expected_shortfall - 19, 1e-12);
  s.check("strict elapsed threshold", basic.above_lower - .25, 1e-12);
  s.check("all waits observed", basic.above_upper - basic.above_lower, 0);
  s.check("small percentile", summarize(uniform, 0, 1e-24).quantile - 2e-23, 1e-35);
  auto clipped = summarize(board(Batch{{0, 16, 58, 33}}, regular, 100), 0);
  s.check("independent timetable formula including next train",
          clipped.mean - urban::transit::service({10, 30, 50, 70}, 16, 58).mean_wait, 1e-12);

  const auto mix = board(Batch{{1, 5, 15, 10}, {0, 0, 10, 20}}, Service{{0, 8, 14}, {1, 20, inf}}, 20);
  double first_a = 0, first_b = 0, edge = 0;
  for (auto w : mix.waits)
    if (w.run == 0) {
      (w.group == 0 ? first_a : first_b) += w.people;
      if (w.group == 1) edge = 8 - w.low;
    }
  s.check("FIFO cut proportional to rates A", first_a - 38. / 3, 1e-12);
  s.check("FIFO cut proportional to rates B", first_b - 4. / 3, 1e-12);
  s.check("partial service splits a continuous interval", edge - 19. / 3, 1e-12);
  s.check("remaining queue", mix.loads[0].left - 5, 1e-12);
  s.check("person-time from boarding minus arrival clocks", summarize(mix, 0).person_seconds - 232, 1e-12);
  s.check("reported cohort only", summarize(mix, 0, .5, 0).people - 20, 1e-12);
  s.require("no selected cohort", std::isnan(summarize(mix, 0, .5, 3).mean));
  const auto tied = board(Batch{{0, 5, 5, 6}, {1, 5, 5, 2}}, Service{{9, 5, 2}, {2, 5, 2}, {3, 5, 0}}, 10);
  s.require("ties by run and zero capacity",
            tied.loads[0].departure.run == 2 && tied.loads[1].boarded == 0 && tied.loads[2].left == 4);
  s.check("coincident arrivals share capacity", summarize(tied, 5, .5, 0).boarded - 3, 0);
  s.check("arrival at departure is eligible", summarize(tied, 5).mean - 2.5, 0);
  s.check("censored atom at cutoff threshold must exceed eventually", summarize(tied, 5).above_lower - .5, 0);
  s.check("threshold after cutoff unresolved", summarize(tied, 6).above_upper - .5, 0);
  const auto incomplete = summarize(board(Batch{{0, 0, 10, 2}}, Service{{1, 20, 1}}, 10), 4);
  s.check("censored continuous lower tail", incomplete.above_lower - .6, 1e-13);
  s.check("unconstrained post-cutoff upper tail", incomplete.above_upper - 1, 0);
  s.check("cutoff before service", incomplete.boarded, 0);
  s.require("empty has no percentile", std::isnan(summarize(board({}, regular, 60), 10).quantile));
  auto atoms = board(Batch{{0, 8, 8, 9}, {0, 0, 0, 1}}, Service{{1, 8, inf}}, 8);
  auto atom = summarize(atoms, 8);
  s.check("left quantile at empirical boundary", atom.quantile, 0);
  s.check("strict tail at observed equality", atom.above_upper, 0);
  s.check("upper decile excludes lower atom", atom.expected_shortfall - 8, 0);
  s.check("fraction of boundary atom in upper quintile", summarize(atoms, 0, .8).expected_shortfall - 4, 1e-12);
}

// Integer passenger list as an independent oracle for random batch queues.
void calendars(Suite& s) {
  std::mt19937 generator(42);
  auto draw = [&](unsigned n) { return int(generator() % n); };
  bool served = true;
  double worst_total = 0, worst_q = 0, worst_tail = 0;
  for (int day = 0; day < 500; ++day) {
    Batch arrivals;
    Service trains;
    std::vector<int> list;
    for (int i = 0; i < 20; ++i) {
      double t = draw(11);
      const int count = 1 + draw(5);
      arrivals.push_back({i % 3, t, t, double(count)});
      list.insert(list.end(), count, int(t));
      trains.push_back({i, double(draw(14)), double(draw(7))});
    }
    const auto out = summarize(board(arrivals, trains, 10), 3, .75);
    std::sort(list.begin(), list.end());
    std::sort(trains.begin(), trains.end(), [](auto a, auto b) { return a.time < b.time; });
    std::size_t n = 0;
    std::vector<double> waits;
    for (auto v : trains)
      if (v.time <= 10) {
        for (int j = 0; j < v.seats && n < list.size() && list[n] <= v.time; ++j)
          waits.push_back(v.time - list[n++]);
      }
    served = served && out.boarded == n && out.people == list.size();
    for (; n < list.size(); ++n)
      waits.push_back(10 - list[n]);
    std::sort(waits.begin(), waits.end());
    const auto q = waits[(3 * n - 1) / 4];
    auto top = std::accumulate(waits.rbegin(), waits.rbegin() + n / 4, 0.) + q * (n % 4) / 4.;
    worst_total = std::max(worst_total, std::abs(out.person_seconds - std::accumulate(waits.begin(), waits.end(), 0.)));
    worst_q = std::max(worst_q, std::abs(out.quantile - q));
    worst_tail = std::max(worst_tail, std::abs(out.expected_shortfall - 4 * top / n));
  }
  s.require("500 calendars conserve load", served);
  s.check("500 calendars total wait", worst_total, 1e-10);
  s.check("500 calendars left quantiles", worst_q, 1e-10);
  s.check("500 calendars upper tails", worst_tail, 1e-10);
}

void uncertainty(Suite& s) {
  // Exhaust the integer endpoint grid, service times, cancellations,
  // and right-hand limits between every pair of ready times.
  std::vector<Window> windows;
  for (double lo = 0; lo <= 4; ++lo)
    for (double hi = lo; hi <= 4; ++hi)
      for (bool required : {true, false})
        windows.push_back({{lo, hi}, required});
  int count = 0;
  bool incidence = true;
  double low_error = 0, high_error = 0;
  for (double a = 0; a <= 3; ++a)
    for (double b = a; b <= 3; ++b)
      for (auto one : windows)
        for (auto two : windows) {
          ++count;
          auto answer = opportunity({a, b}, std::array{one, two}, 3);
          bool any = false, all = true;
          double least = 3, greatest = 0;
          for (double t = a; t <= b; t += .5)
            for (double v = one.time.low; v <= one.time.high + !one.required; ++v)
              for (double w = two.time.low; w <= two.time.high + !two.required; ++w) {
                auto first = std::min(v <= one.time.high && v >= t ? v : 4., w <= two.time.high && w >= t ? w : 4.);
                any |= first <= 3;
                all &= first <= 3;
                least = std::min(least, std::min(first, 3.) - t);
                greatest = std::max(greatest, std::min(first, 3.) - std::floor(t));
              }
          low_error = std::max(low_error, std::abs(least - answer.least));
          high_error = std::max(high_error, std::abs(greatest - answer.greatest));
          incidence = incidence && answer.certain == all && answer.possible == any;
        }
  s.require("9000 interval calendars, cancellation and reachability", count == 9000 && incidence);
  s.check("exhaustive least wait", low_error, 0);
  s.check("exhaustive supremum including interior jumps", high_error, 0);
  auto interior = opportunity({0, 4}, std::array<Window, 2>{{{{1, 1}}, {{8, 8}}}}, 9);
  s.check("worst approaching a missed departure from the right", interior.greatest - 7, 0);
  s.require("unbounded capacity still misses", !opportunity({2, 3}, {}, 5).possible);
}

void holding(Suite& s) {
  std::vector<Outbound> service{{9, 12, 12, 30}, {4, 10, 10, 12}, {1, 5, {}, 10}, {6, 18, 18, 20}};
  std::vector<Feeder> feeds{{0, 3, 5, 4, 1},    // cancellation at 5
                            {6, 8, 4, 6, 1},    // in station, ready 12
                            {6, 9, 4, 6, 1},    // same target, beyond the two second cap
                            {7, 11, 2, 6, 1},   // arrives during a hold, unknown at release
                            {20, 20, 1, 1, 1}}; // no intent
  Interchange hub(feeds, service, 22);
  auto record = hub.diagnose(1);
  s.require("cancelled target with alternative",
            record[0]->target == 1 && !record[0]->operating && record[0]->any_range.certain);
  s.require("connection miss can change under clock uncertainty", !record[1]->met && record[1]->target_range.possible);
  s.require("definite clock miss", !record[2]->target_range.possible);
  s.require("no eligible timetable slot", !record.back());
  auto scheduled = hub.replay({}, Policy{0, 10});
  s.require("baseline with zero capacity to hold", scheduled.delayed == 0 && scheduled.vehicle_seconds == 0);
  auto protection = hub.replay({}, Policy{2, 3});
  s.require("one hold also moves close follower", protection.delayed == 2 && protection.vehicle_seconds == 4);
  s.require("delay bounded against original clock", protection.queue.loads[0].departure.time == 12);
  s.require("preserve observed short headway", protection.queue.loads[1].departure.time == 14);
  s.require("later service absorbs delay", protection.queue.loads[2].departure.time == 18);
  auto wide = hub.replay({}, Policy{5, 0});
  s.require("cohorts beyond the narrow cap can trigger one longer hold",
            wide.queue.loads[0].departure.run == 4 && wide.queue.loads[0].departure.time == 13);
  feeds.erase(feeds.begin() + 2);
  Interchange causal(feeds, service, 22);
  s.check("no current hold for future feeder", causal.replay({}, Policy{5, 1}).queue.loads[0].departure.time - 12, 0);
  auto constrained = causal.replay(Batch{{2, 0, 0, 12}}, Policy{2, 3});
  s.check("earlier local riders first", summarize(constrained.queue, 3, .9, 2).mean - 12, 0);
  s.check("target arrival is no seating guarantee", constrained.queue.loads[0].left - 10, 0);
  auto out = Interchange(std::vector<Feeder>{{1, 7, 3, 1, 2}}, std::vector<Outbound>{{6, 5, 5, 1}}, 10).replay({}, {5, 0});
  s.require("future call never used", out.vehicle_seconds == 0);
}

void choices(Suite& s) {
  const Matrix table{{{20, 0}, {10, 1}, {8, 3}, {16, 2}}, {{15, 0}, {11, 1}, {8, 4}, {12, 2}}};
  auto choice = minimax(table, {0, 12});
  auto& mid = choice.regrets[1];
  s.require("interior decision interval", mid.optimal[0] && mid.optimal[0]->low == 1 && mid.optimal[0]->high == 10);
  s.require("dominated policy", !choice.regrets[3].optimal[0] && !choice.regrets[3].optimal[1]);
  s.require("minimax compromise across scenarios", choice.policy == 1 && mid.worst == 8);
  bool witness = true, interval = true;
  double worst = 0;
  for (std::size_t p = 0; p < 4; ++p) {
    auto& r = choice.regrets[p];
    double largest = 0;
    for (std::size_t j = 0; j < 2; ++j) {
      auto& row = table[j];
      for (double w = 0; w <= 12; w += .125) {
        double optimum = inf;
        for (auto entry : row)
          optimum = std::min(optimum, entry.cost(w));
        largest = std::max(largest, row[p].cost(w) - optimum);
        interval &= (row[p].cost(w) == optimum) == bool(r.optimal[j] && r.optimal[j]->low <= w && w <= r.optimal[j]->high);
      }
    }
    worst = std::max(worst, std::abs(largest - r.worst));
    auto& winning = table[r.scenario];
    witness &= winning[p].cost(r.through) - winning[r.competitor].cost(r.through) == largest;
  }
  s.require("every optimal interval agrees with full scan", interval);
  s.require("minimax witness", witness);
  s.check("worst regret on grid", worst, 0);
  s.require("first policy on equal regret", minimax(Matrix{{{1, 1}, {1, 1}}}, {0, 0}).policy == 0);

  std::array<double, 5> deltas{3, -4, 5, 10, -2}, baseline{3, 3, 3, 3, 3};
  auto effect = paired(deltas, baseline, 2, 2000, 23);
  auto repeat = paired(deltas, baseline, 2, 2000, 23);
  auto short_run = paired(deltas, baseline, 2, 3, 1);
  s.require("paired bootstrap deterministic stream", effect.low == repeat.low && effect.high == repeat.high);
  s.check("repetitions do not affect exact standard error", effect.standard_error - short_run.standard_error, 0);
  long double sum = 0, sum_squares = 0;
  for (int i = 0; i < 5; ++i)
    for (int j = 0; j < 5; ++j)
      for (int k = 0; k < 5; ++k) {
        const auto x = (deltas[i] + deltas[(i + 1) % 5] + deltas[j] + deltas[(j + 1) % 5] + deltas[k]) / 5 - 3;
        sum += x;
        sum_squares += x * x;
      }
  s.check("circular mean with partial final block", effect.mean - double(sum / 125), 1e-12);
  s.check("all 125 block draws variance",
          effect.standard_error - double(std::sqrt(sum_squares / 125 - (sum / 125) * (sum / 125))), 1e-12);
  auto zero = paired(deltas, deltas, 3);
  s.require("no artificial noise for identical arms",
            zero.mean == 0 && zero.low == 0 && zero.high == 0 && zero.standard_error == 0);
}

void invalid(Suite& s) {
  s.require("reversed interval", refused([] { board(Batch{{0, 3, 2, 1}}, {}, 4); }));
  s.require("partial arrival window excluded", refused([] { board(Batch{{0, 1, 4, 1}}, {}, 3); }));
  s.require("invalid mass", refused([] { board(Batch{{0, 1, 4, inf}}, {}, 4); }));
  s.require("invalid group", refused([] { board(Batch{{-1, 1, 4, 1}}, {}, 4); }));
  s.require("duplicate service ids", refused([] { board({}, Service{{2, 4, 2}, {2, 6, 3}}, 4); }));
  s.require("unknown capacity", refused([] { board({}, Service{{2, 4, undefined}}, 4); }));
  s.require("invalid cutoff", refused([] { board({}, {}, inf); }));
  s.require("invalid percentile", refused([] { summarize({}, 0, 1); }));
  s.require("unknown threshold", refused([] { summarize({}, undefined); }));
  s.require("uncertain readiness after cutoff", refused([] { opportunity({1, 5}, {}, 4); }));
  s.require("uncertain backwards departure", refused([] { opportunity({1, 2}, std::array<Window, 1>{{{{3, 2}}}}, 4); }));
  s.require("repeated run even if cancelled",
            refused([] { Interchange({}, std::vector<Outbound>{{1, 1, {}, 3}, {1, 2, 2, 3}}, 5); }));
  s.require("unknown observed clock", refused([] { Interchange({}, std::vector<Outbound>{{1, 1, undefined, 3}}, 5); }));
  s.require("negative walk", refused([] { Interchange(std::vector<Feeder>{{1, 1, -1, 3, 0}}, {}, 5); }));
  s.require("unresolved feeder", refused([] { Interchange(std::vector<Feeder>{{1, 4, 2, 3, 0}}, {}, 5); }));
  s.require("negative holding", refused([] { Interchange({}, {}, 1).replay({}, Policy{-1, 0}); }));
  s.require("unknown clock precision", refused([] { Interchange({}, {}, 1).diagnose(inf); }));
  s.require("no policy", refused([] { minimax({}, {0, 1}); }));
  s.require("unaligned policies", refused([] { minimax(Matrix{{{0, 0}}, {}}, {0, 1}); }));
  s.require("unphysical cost", refused([] { minimax(Matrix{{{0, -1}}}, {0, 2}); }));
  s.require("broken pair", refused([] { paired(std::array{1., 2.}, {}, 1); }));
  s.require("infinite period", refused([] { paired(std::array{1., 2.}, std::array{1., inf}, 1); }));
  s.require("whole series as one block", refused([] { paired(std::array{1., 2.}, std::array{1., 2.}, 2); }));
}
} // namespace

int main() {
  Suite s;
  streams(s);
  calendars(s);
  uncertainty(s);
  holding(s);
  choices(s);
  invalid(s);
  return s.done();
}
