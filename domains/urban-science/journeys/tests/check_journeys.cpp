#include <urban/journeys/disruptions.hpp>
#include <urban/journeys/profile.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
using namespace urban::journeys;
using calx::verification::Suite;

template <class F> bool refused(F test) {
  try {
    test();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

Trip run(Index from, Index to, Seconds dep, Seconds arr, bool accessible = false) {
  return {{{from, dep, dep, true, true, accessible}, {to, arr, arr, true, true, accessible}}, accessible};
}

void schedules(Suite& s) {
  const std::vector<Trip> trains{run(1, 4, 110, 190), run(3, 4, 137, 151), run(1, 2, 110, 130), run(1, 4, 115, 162, true)};
  const std::vector<Footpath> links{{0, 1, 9, true}, {2, 3, 4}, {4, 5, 5, true}, {0, 5, 100, true}, {3, 2, 0}};
  const Timetable t(7, trains, links, {0, 15, 10, 3, 0, 0, 0});
  s.require("walk alone", t.arrivals(0, 100, {0})[5] == 200);
  s.require("overtaking and initial access without transfer charge", t.arrivals(0, 100, {1})[5] == 167);
  s.require("exactly catches the connection after walking and changing", t.arrivals(0, 101, {2})[5] == 156);
  s.require("missed by one second", t.arrivals(0, 102)[5] == 167);
  s.require("a one second longer interchange loses the express",
            Timetable(7, trains, links, {0, 15, 10, 4, 0, 0, 0}).arrivals(0, 101)[5] == 167);
  s.require("step-free search", t.arrivals(0, 100, {3, true})[5] == 167);
  s.require("directed path", t.arrivals(5, 100)[0] == never);
  s.require("walking left after last train", t.arrivals(0, 107)[5] == 207 && t.arrivals(0, 107, {}, true)[5] == never);
  s.require("a disconnected point", t.frontier(0, 6, 100).empty() && t.latest_departures(6, 300)[0] == never);
  const auto stay = t.frontier(0, 0, 100);
  s.require("already there", stay.size() == 1 && stay[0].legs.empty() && stay[0].arrival == 100);
  const auto routes = t.frontier(0, 5, 100);
  s.require("arrival and boardings frontier", routes.size() == 3 && routes[0].arrival == 200 && routes[1].arrival == 167 &&
                                                  routes[2].arrival == 156 && routes[2].boardings == 2);
  const auto& legs = routes.back().legs;
  s.require("walking, riding, transfer, second train and egress traced",
            legs.size() == 5 && legs[0].trip == none && legs[0].arrival == 109 && legs[1].trip == 2 &&
                legs[1].departure == 110 && legs[1].arrival == 130 && legs[2].from == 2 && legs[2].to == 3 &&
                legs[2].arrival == 134 && legs[3].trip == 1 && legs[4].arrival == 156);
  s.require("arrive-by charge at the boarding end of a directed transfer", t.latest_departures(5, 156)[0] == 101);
  s.require("arrive-by deadline one second too early", t.latest_departures(5, 155)[0] == 55);
  s.require("latest direct trip", t.latest_departures(5, 167, {1})[0] == 106);
  s.require("no transfer allowed in reverse", t.latest_departures(5, 156, {1})[0] == 56);
  s.require("reverse filters accessible route", t.latest_departures(5, 156, {2, true})[0] == 56);
  const Trip local{{{1, 86420, 86425, true, true, true},
                    {2, 86430, 86431, false, false, false},
                    {1, 86432, 86440, true, true, true},
                    {3, 86450, 86450, true, true, true}},
                   true};
  const Timetable repeat(4, {local});
  const auto trace = repeat.frontier(1, 3, 86426, {1, true});
  s.require("a repeated stop after midnight", trace.size() == 1 && trace[0].legs[0].board_call == 2 &&
                                                  trace[0].legs[0].alight_call == 3 && trace[0].arrival == 86450);
  s.require("no alighting", repeat.arrivals(1, 86420)[2] == never);
  s.require("no pickup", repeat.arrivals(2, 86420)[3] == never);
  s.require("pass through inaccessible platform", repeat.arrivals(1, 86420, {1, true})[3] == 86450);
  s.require("stay on board across dwell", repeat.frontier(1, 3, 86425)[0].legs.size() == 1);
  s.require("latest pickup on the second visit", repeat.latest_departures(3, 86450)[1] == 86440);
  const Timetable simultaneous(4, {run(2, 3, 9, 9), run(0, 1, 9, 9)}, {{1, 2, 0}, {2, 1, 0}});
  s.require("zero-duration links and simultaneous transfers in reverse trip order",
            simultaneous.arrivals(0, 9, {2})[3] == 9 && simultaneous.latest_departures(3, 9, {2})[0] == 9);
  s.require("two boardings really required", simultaneous.arrivals(0, 9, {1})[3] == never);
  const auto street = urban::access::network_of({{{0, 0, 3, 4, 7, 7}, 2}}, 0.1);
  const Timetable walking(street.arcs.size(), {}, footpaths(street, true));
  s.require("street network transfer, each 2.5 second arc rounded up", walking.arrivals(0, 2, {0, true})[2] == 8);
  s.require("no assumed step-free access", Timetable(2, {}, {{0, 1, 1}}).arrivals(0, 2, {0, true})[1] == never);
  const Timetable edges(3, {run(0, 1, last_second, last_second)}, {{1, 2, 1}});
  s.require("service at the upper limit", edges.arrivals(0, last_second)[1] == last_second);
  s.require("no overflow past horizon", edges.arrivals(0, last_second)[2] == never);
  s.require("no departure before zero", edges.latest_departures(2, 0)[1] == never);
  s.require("reversed query at the upper limit", edges.latest_departures(1, last_second)[0] == last_second);

  s.require("empty graph refused", refused([] { Timetable x(0); }));
  s.require("short trip refused", refused([] { Timetable x(2, {Trip{{{0, 0, 1}}}}); }));
  s.require("arrival before previous departure refused", refused([] { Timetable x(2, {run(0, 1, 5, 4)}); }));
  s.require("departure before arrival refused", refused([] { Timetable x(2, {Trip{{{0, 1, 0}, {1, 3, 4}}}}); }));
  s.require("trip beyond horizon refused", refused([] { Timetable x(2, {run(0, 1, 4, never)}); }));
  s.require("missing vertex refused", refused([] { Timetable x(2, {run(0, 2, 1, 2)}); }));
  s.require("negative walking time refused", refused([] { Timetable x(2, {}, {{1, 0, -1}}); }));
  s.require("wrong buffer size refused", refused([] { Timetable x(2, {}, {}, {1}); }));
  s.require("negative buffer refused", refused([] { Timetable x(1, {}, {}, {-1}); }));
  s.require("out-of-range destination refused", refused([&] { t.frontier(0, t.size(), 0); }));
  s.require("invalid time refused", refused([&] { t.latest_departures(0, -1); }));
  s.require("nonfinite street refused", refused([&] {
              auto x = street;
              x.arcs[0][0].weight = NAN;
              footpaths(x);
            }));
}

void durations(Suite& s) {
  const Timetable t(4, {run(0, 1, 10, 44), run(0, 2, 10, 44)}, {{0, 1, 40}});
  const auto p = profiles(t, 0, {0, 1, 2, 3}, 0, 20);
  s.require("identity profile", p[0].segments().size() == 1 && p[0].quantile(1) == 0);
  s.require("walking cuts off long waits", p[1].duration(0) == 40 && p[1].duration(4) == 40 && p[1].duration(5) == 39);
  s.require("catch on the exact second, miss at the next", p[1].duration(10) == 34 && p[1].duration(11) == 40);
  s.require("complete and compact", p[1].starts() == 20 && p[1].reachable() == 20 && p[1].segments().size() == 3);
  s.check("sum the sloping part and two constant parts", std::abs(*p[1].mean_duration() - 779.0 / 20), 1e-12);
  s.require("ride-only right censoring", p[2].reachable() == 11 && p[2].duration(11) == never);
  s.require("reachable mean", p[2].mean_duration() == 39);
  s.require("full-window quantile over unreachable mass", p[2].quantile(0.55) == 44 && p[2].quantile(0.56) == never);
  s.require("conditional quantile", p[2].quantile(0.5, true) == 39 && p[2].quantile(1, true) == 44);
  s.require("inclusive travel time budget", p[2].within(39) == 6 && p[2].probability_within(39) == 0.3);
  s.require("unreachable, no conditional estimate", !p[3].mean_duration() && p[3].quantile(1, true) == never);
  const auto end = profiles(t, 0, {1}, last_second - 40, last_second + 1)[0];
  s.require("walking beyond horizon censored once", end.reachable() == 1 && end.duration(last_second) == never);
  const auto full = profiles(t, 0, {1}, 0, last_second + 1, {0})[0];
  s.require("two billion starts without per-second expansion",
            full.segments().size() == 2 && full.reachable() == never - 40);
  s.require("empty destinations refused", refused([&] { profiles(t, 0, {}, 0, 2); }));
  s.require("empty window refused", refused([&] { profiles(t, 0, {1}, 2, 2); }));
  s.require("invalid quantile refused", refused([&] { p[2].quantile(NAN); }));
  s.require("missing duration outside window refused", refused([&] { p[0].duration(20); }));
  s.require("negative budget refused", refused([&] { p[0].within(-1); }));
}

// A small time-expanded oracle. Keep every reachable (vertex, absolute time, boardings) state. Expand all
// legal boarding-alighting pairs, without using round minima, trip order across services, or Dijkstra.
constexpr Index npoints = 5;
using Times = std::array<Seconds, npoints>;
Times explicit_paths(Index origin, Seconds start, Rules rules, const std::vector<Trip>& trips,
                     const std::vector<Footpath>& links, const std::vector<Seconds>& slack) {
  Times best;
  best.fill(never);
  std::vector<std::tuple<Index, Seconds, Index>> stack{{origin, start, 0}};
  bool seen[npoints][46][4] = {};
  while (!stack.empty()) {
    auto [u, time, k] = stack.back();
    stack.pop_back();
    if (time > 45 || seen[u][time][k]) continue;
    seen[u][time][k] = true;
    best[u] = std::min(best[u], time);
    for (const auto& e : links)
      if (e.from == u && (!rules.step_free || e.step_free)) stack.emplace_back(e.to, time + e.duration, k);
    if (k == rules.max_boardings) continue;
    for (const auto& t : trips) {
      if (rules.step_free && !t.step_free) continue;
      for (Index i = 0; i < t.calls.size(); ++i) {
        const auto& a = t.calls[i];
        if (a.stop != u || !a.pickup || (rules.step_free && !a.step_free) || a.departure < time + (k ? slack[u] : 0))
          continue;
        for (Index j = i + 1; j < t.calls.size(); ++j) {
          const auto& b = t.calls[j];
          if (b.dropoff && (!rules.step_free || b.step_free)) stack.emplace_back(b.stop, b.arrival, k + 1);
        }
      }
    }
  }
  return best;
}

void generated(Suite& s) {
  std::mt19937 rng(157521);
  const auto coin = [&] { return rng() % 4 != 0; };
  const auto draw = [&](int n) { return static_cast<Seconds>(rng() % n); };
  bool forward = true, reverse = true, profile = true, means = true, quantiles = true, paths = true;
  for (Index trial = 0; trial < 32; ++trial) {
    std::vector<Trip> trips;
    std::vector<Footpath> links;
    std::vector<Seconds> slack;
    for (int i = 0; i < 8; ++i) {
      Trip t{{}, coin()};
      Seconds time = draw(11);
      for (int j = 0; j < 4; ++j) {
        const Seconds dwell = draw(2);
        t.calls.push_back({rng() % npoints, time, time + dwell, coin(), coin(), coin()});
        time += dwell + draw(4);
      }
      trips.push_back(t);
      links.push_back({rng() % npoints, rng() % npoints, draw(5), coin()});
    }
    for (Index i = 0; i < npoints; ++i)
      slack.push_back(draw(4));
    const Timetable table(npoints, trips, links, slack);
    const Rules rules{trial % 4, (trial / 4) % 2 == 1};
    Times oracle[npoints][20];
    for (Index u = 0; u < npoints; ++u) {
      const auto all = profiles(table, u, {0, 1, 2, 3, 4}, 0, 20, rules);
      for (Seconds t = 0; t < 20; ++t) {
        const auto expected = explicit_paths(u, t, rules, trips, links, slack);
        oracle[u][t] = expected;
        const auto arrivals = table.arrivals(u, t, rules);
        for (Index v = 0; v < npoints; ++v) {
          forward &= arrivals[v] == expected[v];
          profile &= all[v].duration(t) == (expected[v] == never ? never : expected[v] - t);
        }
      }
      for (Index v = 0; v < npoints; ++v) {
        std::vector<Seconds> served;
        double sum = 0;
        for (Seconds t = 0; t < 20; ++t)
          if (oracle[u][t][v] != never) {
            served.push_back(oracle[u][t][v] - t);
            sum += static_cast<double>(served.back());
          }
        std::sort(served.begin(), served.end());
        const auto& p = all[v];
        means &= p.reachable() == static_cast<Seconds>(served.size()) &&
                 (served.empty() ? !p.mean_duration() : p.mean_duration() == sum / served.size());
        quantiles &= p.quantile(0.5) == (served.size() >= 10 ? served[9] : never);
        quantiles &= p.quantile(0.5, true) == (served.empty() ? never : served[(served.size() - 1) / 2]);
        const auto frontier = table.frontier(u, v, 4, rules);
        paths &= (frontier.empty() ? never : frontier.back().arrival) == oracle[u][4][v];
        for (const auto& path : frontier) {
          Index here = u, ridden = 0;
          Seconds at = 4;
          for (const auto& leg : path.legs) {
            paths &= leg.from == here && leg.departure >= at && leg.arrival >= leg.departure;
            if (leg.trip != none) {
              const auto& trip = trips.at(leg.trip);
              const auto& a = trip.calls.at(leg.board_call);
              const auto& b = trip.calls.at(leg.alight_call);
              paths &= leg.board_call < leg.alight_call && a.stop == here && a.pickup && a.departure == leg.departure &&
                       b.stop == leg.to && b.dropoff && b.arrival == leg.arrival &&
                       (!rules.step_free || (trip.step_free && a.step_free && b.step_free)) &&
                       a.departure >= at + (ridden ? slack[here] : 0);
              ++ridden;
            } else {
              paths &= std::any_of(links.begin(), links.end(), [&](auto e) {
                return e.from == here && e.to == leg.to && e.duration == leg.arrival - leg.departure &&
                       (!rules.step_free || e.step_free);
              });
            }
            here = leg.to;
            at = leg.arrival;
          }
          paths &= here == v && at == path.arrival && ridden == path.boardings && ridden <= rules.max_boardings;
        }
      }
    }
    for (Index v = 0; v < npoints; ++v)
      for (Seconds by = 0; by < 20; ++by) {
        const auto latest = table.latest_departures(v, by, rules);
        for (Index u = 0; u < npoints; ++u) {
          Seconds last = never;
          for (Seconds t = 0; t <= by; ++t)
            if (oracle[u][t][v] <= by) last = t;
          reverse &= latest[u] == last;
        }
      }
  }
  s.require("16000 exhaustive earliest arrivals on random networks", forward);
  s.require("16000 latest departures against all possible forward starts", reverse);
  s.require("profile evaluations agree at all 16000 starts and destinations", profile);
  s.require("conditional means against complete duration arrays", means);
  s.require("conditional and unconditional medians against sorted durations", quantiles);
  s.require("path reconstruction replays actual services, transfer buffers and walking arcs", paths);
}

void service(Suite& s) {
  const Timetable t(4, {run(0, 2, 80, 95, true), run(0, 2, 85, 100), run(1, 2, 90, 95), run(2, 0, 110, 130, true)},
                    {{3, 2, 5, true}, {2, 3, 12, true}});
  const std::vector<Cohort> cohorts{{0, 80, 130, 2, 10},       {0, 80, 130, 1, 20, true}, {1, 80, 130, 2, 20},
                                    {3, 95, 122, 1, 10, true}, {0, 86, 130, 1, 10},       {0, 80, 129, 1, 10}};
  const std::vector<Slot> slots{{2, 100, 110, 3, true}, {2, 100, 110, 0, true}};
  const auto options = appointment_options(t, cohorts, slots);
  s.require("return, deadline, release and zero-capacity exclusions", options.size() == 3);
  s.require("latest outward and earliest return",
            options.at(0).cohort == 0 && options[0].leave == 85 && options[0].back == 130);
  s.require("step-free constraint changes latest departure", options.at(1).cohort == 1 && options[1].leave == 80);
  s.require("walk both ways on the time limits",
            options.at(2).cohort == 3 && options[2].leave == 95 && options[2].back == 122);
  s.require("inaccessible site excludes step-free users",
            appointment_options(t, cohorts, {{2, 100, 110, 3, false}}).size() == 1);
  s.require("walking only", appointment_options(t, cohorts, slots, 0).size() == 1);
  const auto plan = allocate(cohorts, slots, options, Priority::least_time);
  s.require("out of home time excludes service", plan.total_seconds == 87 && plan.served == 3);
  s.require("time exclusions distinguished from competition",
            plan.without_option == 4 && plan.denied_by_competition() == 1);
  s.require("group accounting", plan.groups[1].people == 3 && plan.groups[1].without_option == 2 &&
                                    plan.groups[1].denied_by_competition() == 1 && plan.groups[1].served == 0);
  s.require("individual bookings aggregate",
            plan.bookings.size() == 2 && plan.occupied[0] == 3 && plan.served_by_cohort[0] == 2);

  std::vector<Cohort> c{{0, 0, 20, 5, 31}, {1, 0, 20, 3, 73}};
  std::vector<Slot> sessions{{2, 10, 12, 4}};
  const std::vector<Option> choices{{0, 0, 9, 13}, {1, 0, 6, 16}};
  auto cheap = allocate(c, sessions, choices, Priority::least_time);
  auto fair = allocate(c, sessions, choices, Priority::group_floor);
  s.require("cheapest leaves one group out", cheap.served == 4 && cheap.total_seconds == 8 && cheap.minimum_coverage == 0);
  s.require("exact indivisible coverage floor",
            fair.minimum_coverage == 0.4 && fair.served == 4 && fair.total_seconds == 20);
  s.require("floor for both groups", fair.groups[0].served == 2 && fair.groups[1].served == 2);
  s.require("no sessions", allocate(c, {}, {}, Priority::group_floor).without_option == 8);
  s.require("unreachable service", allocate(c, sessions, {}, Priority::group_floor).served == 0);
  c.push_back({0, 0, 20, 1, 90});
  s.require("an entirely isolated group pins the floor to zero",
            allocate(c, sessions, choices, Priority::group_floor).total_seconds == cheap.total_seconds);
  c.resize(2);
  sessions.push_back({2, 10, 12, 5});
  const auto shared = allocate(c, sessions, {{0, 0, 10, 12}, {1, 0, 9, 12}, {0, 1, 8, 12}}, Priority::least_time);
  s.require("rerouting flexible users increases throughput",
            shared.served == 8 && shared.occupied[0] == 4 && shared.total_seconds == 11);
  s.require("empty demand refused", refused([&] { allocate({}, sessions, {}, Priority::least_time); }));
  s.require("duplicate eligibility refused",
            refused([&] { allocate(c, sessions, {choices[0], choices[0]}, Priority::least_time); }));
  s.require("late return refused", refused([&] { allocate(c, sessions, {{0, 0, 9, 21}}, Priority::least_time); }));
  s.require("unknown cohort refused", refused([&] { allocate(c, sessions, {{2, 0, 9, 13}}, Priority::least_time); }));
  s.require("unknown home refused", refused([&] { appointment_options(t, {{4, 0, 20, 2, 0}}, sessions); }));
  s.require("unknown service refused", refused([&] { appointment_options(t, c, {{4, 10, 12, 1}}); }));
  s.require("invalid service window refused", refused([&] { appointment_options(t, c, {{0, 12, 12, 1}}); }));
  s.require("negative supply refused", refused([&] { appointment_options(t, c, {{0, 10, 12, -1}}); }));
  s.require("negative demand refused", refused([&] { appointment_options(t, {{0, 0, 20, -1, 0}}, sessions); }));
  s.require("excess population refused", refused([&] {
              auto x = c;
              x[0].people = population_limit;
              allocate(x, sessions, {}, Priority::least_time);
            }));

  c[0].people = 1'000'000'001;
  c[1].people = 1'000'000'003;
  sessions[0].places = 1'000'000'002;
  const auto large = allocate(c, sessions, {{0, 0, 6, 16}, {1, 0, 9, 13}}, Priority::group_floor);
  s.require("rates closer than double precision distinguished by integer ceilings",
            large.served_by_cohort[0] == 500'000'001 && large.served_by_cohort[1] == 500'000'001);
}

// Enumerate every assignment of individual people, including the choice to leave someone unserved.
void assignments(Suite& s) {
  std::mt19937 rng(28331);
  bool throughput = true, time = true, floor = true, fair_cost = true, accounts = true;
  for (int trial = 0; trial < 150; ++trial) {
    std::array<Count, 3> population{}, served{};
    std::vector<Cohort> c;
    std::vector<Index> people;
    std::vector<Slot> slots;
    std::vector<Option> edges;
    for (Index i = 0; i < 4; ++i) {
      c.push_back({0, 0, 100, 1 + static_cast<Count>(rng() % 2), rng() % 3});
      population[c[i].group] += c.back().people;
      for (Count k = 0; k < c.back().people; ++k)
        people.push_back(i);
    }
    for (Index j = 0; j < 3; ++j) {
      slots.push_back({0, 40, 60, 1 + static_cast<Count>(rng() % 3)});
      for (Index i = 0; i < c.size(); ++i)
        if (rng() % 3) edges.push_back({i, j, static_cast<Seconds>(rng() % 41), 60});
    }
    Count best = -1;
    Seconds cheapest = never, fair = never;
    double rate = -1;
    const auto visit = [&](auto&& self, Index k, Count total, Seconds cost) -> void {
      if (k == people.size()) {
        double r = 1;
        for (Index g = 0; g < 3; ++g)
          if (population[g]) r = std::min(r, static_cast<double>(served[g]) / population[g]);
        if (total > best) {
          best = total;
          cheapest = never;
          rate = -1;
        }
        if (total != best) return;
        cheapest = std::min(cheapest, cost);
        if (r > rate) {
          rate = r;
          fair = never;
        }
        if (r == rate) fair = std::min(fair, cost);
        return;
      }
      self(self, k + 1, total, cost);
      const Index i = people[k], g = c[i].group;
      for (const auto& edge : edges)
        if (edge.cohort == i && slots[edge.slot].places > 0) {
          --slots[edge.slot].places;
          ++served[g];
          self(self, k + 1, total + 1, cost + 40 - edge.leave);
          --served[g];
          ++slots[edge.slot].places;
        }
    };
    visit(visit, 0, 0, 0);
    const auto a = allocate(c, slots, edges, Priority::least_time);
    const auto b = allocate(c, slots, edges, Priority::group_floor);
    throughput &= a.served == best && b.served == best;
    time &= a.total_seconds == cheapest;
    floor &= b.minimum_coverage == rate;
    fair_cost &= b.total_seconds == fair;
    std::vector<Count> accommodated(c.size()), used(slots.size());
    for (const auto& booking : b.bookings) {
      const auto& e = edges.at(booking.option);
      accommodated[e.cohort] += booking.people;
      used[e.slot] += booking.people;
    }
    accounts &= accommodated == b.served_by_cohort && used == b.occupied;
    for (Index i = 0; i < c.size(); ++i)
      accounts &= accommodated[i] <= c[i].people;
    for (Index j = 0; j < slots.size(); ++j)
      accounts &= used[j] <= slots[j].places;
  }
  s.require("150 exhaustive comparisons of throughput for both priorities", throughput);
  s.require("150 comparisons of minimum total absence", time);
  s.require("150 comparisons of minimum group coverage against individual enumeration", floor);
  s.require("150 comparisons of least time after maximizing the coverage floor", fair_cost);
  s.require("booking totals reproduce resource use within both margins", accounts);
}

void disruptions(Suite& s) {
  const std::vector<Cohort> c{{0, 0, 20, 1, 0}, {1, 0, 20, 1, 1}};
  const std::vector<Slot> places{{2, 10, 12, 1}, {3, 10, 12, 1}};
  const std::vector<Scenario> scenarios{{0.5, {{0, 0, 10, 12}, {1, 1, 10, 12}, {0, 1, 8, 14}, {1, 0, 8, 14}}},
                                        {0.3, {{0, 1, 5, 13}, {1, 0, 6, 14}}},
                                        {0.2, {{0, 0, 9, 12}, {1, 1, 10, 12}, {0, 1, 9, 17}}}};
  const auto risk = stress_test(c, places, scenarios, Priority::least_time);
  s.require("same throughput with full recourse in every scenario",
            risk.worst_rebooked == 2 && risk.expected_rebooked == 2);
  s.require("an entire reference allocation stranded", risk.worst_retained == 0);
  s.check("probability weighted retention", std::abs(risk.expected_retained - 1.4), 1e-12);
  s.require("retention by cohort", risk.outcomes[2].retained_by_cohort == std::vector<Count>{1, 1});
  s.require("a common feasible booking survives all disruptions",
            risk.guaranteed.served == 1 && risk.common_options.size() == 1);
  s.require("outward and return extremes in different scenarios",
            risk.guaranteed.total_seconds == 10 && risk.common_options[0].leave == 5 && risk.common_options[0].back == 17);
  const auto alternate = stress_test(c, places, scenarios, Priority::group_floor, 1);
  s.require("reference choice changes retention", alternate.worst_retained == 1 && alternate.expected_retained == 1.8);
  const auto closed = stress_test(c, places, {{0.9, scenarios[0].options}, {0.1, {}}}, Priority::least_time);
  s.require("complete closure", closed.worst_rebooked == 0 && closed.guaranteed.served == 0);
  s.require("unknown reference refused", refused([&] { stress_test(c, places, scenarios, Priority::least_time, 3); }));
  s.require("invalid probability mass refused",
            refused([&] { stress_test(c, places, {{0.6, {}}}, Priority::least_time); }));
  s.require("nonfinite scenario probability refused",
            refused([&] { stress_test(c, places, {{NAN, {}}}, Priority::least_time); }));
  s.require("zero-mass scenario refused",
            refused([&] { stress_test(c, places, {{1, {}}, {0, {}}}, Priority::least_time); }));
}

void melbourne(Suite& s, const char* file) {
  std::ifstream input(file);
  Index stops = 0, trains = 0, queries = 0;
  Seconds change = 0;
  if (!(input >> stops >> trains >> change >> queries) || !stops || !trains || !queries)
    throw std::invalid_argument("invalid Melbourne reference header");
  std::vector<Trip> trips(trains);
  for (auto& t : trips) {
    Index count = 0;
    if (!(input >> count)) throw std::invalid_argument("truncated Melbourne reference");
    t.calls.resize(count);
    for (auto& c : t.calls)
      if (!(input >> c.stop >> c.arrival >> c.departure >> c.pickup >> c.dropoff))
        throw std::invalid_argument("invalid Melbourne stop time");
  }
  const Timetable table(stops, std::move(trips), {}, std::vector<Seconds>(stops, change));
  Index arrivals = 0, departures = 0, gaps = 0;
  for (Index i = 0; i < queries; ++i) {
    Index u, limit;
    bool reverse;
    Seconds t;
    if (!(input >> u >> reverse >> t >> limit)) throw std::invalid_argument("invalid Melbourne query");
    auto times = reverse ? table.latest_departures(u, t, {limit}) : table.arrivals(u, t, {limit});
    for (Seconds actual : times) {
      Seconds expected;
      if (!(input >> expected)) throw std::invalid_argument("truncated Melbourne query");
      if (expected == -1) {
        ++gaps;
        expected = never;
      }
      if (actual == expected) ++(reverse ? departures : arrivals);
    }
  }
  s.require("Melbourne event graph, all earliest arrivals", arrivals == queries * stops / 2);
  s.require("Melbourne reversed event graph, all latest departures", departures == queries * stops / 2);
  s.require("Melbourne reachable and unreachable pairs both present", gaps > 0 && gaps < queries * stops);
}
} // namespace

int main() {
  Suite s;
  schedules(s);
  durations(s);
  generated(s);
  service(s);
  assignments(s);
  disruptions(s);
  if (const char* path = std::getenv("URBAN_JOURNEYS_GTFS"))
    melbourne(s, path);
  else
    std::cout << "Optional Melbourne comparison skipped. Set URBAN_JOURNEYS_GTFS to the prepared TSV.\n";
  return s.done();
}
