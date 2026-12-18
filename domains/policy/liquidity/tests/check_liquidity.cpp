#include <policy/liquidity/design.hpp>
#include <calx/verification/check.hpp>
#include <random>
#include <string_view>

namespace {
using namespace policy::liquidity;
using calx::verification::Suite;

template <class F> void rejects(Suite& s, std::string_view msg, F fn) {
  bool caught = false;
  try {
    fn();
  } catch (const std::invalid_argument&) {
    caught = true;
  }
  s.require(msg, caught);
}
const Ambiguity exact{{1.}, {{0.}}};
std::vector<Schedule> fixed(double amount, Day access = 0) { return {Schedule(Year{100, access, {{1, amount}}, {}})}; }
void books(Suite& s) {
  // Cash is needed on days 1, 3 and 8. Receipts settle on days 6 and
  // 7, after both events have consumed cover. Access starts on day 3.
  const Year y{10, 3, {{8, 30.}, {3, 11.}, {1, 15.}}, {{1, 1.}, {2, 2.}, {3, 2.}}};
  const Cover c{0, 2, 10, 4, .25, 2, 5};
  const Costs costs{.1, .05, .04, .20, .001, .002};
  const Schedule history(y, c);
  s.check("annual limit", history.payout() - 14., 0);
  s.check("charge on restored amount", history.charges() - 1., 0);
  s.check("curtailed indicated payout", history.curtailed() - 11., 0);
  s.check("all needs", history.needs() - 56., 0);
  s.check("half trigger", history.bookings().front().paid - 5., 0);
  s.check("funds consumed at occurrence", history.bookings().at(1).paid - 9., 0);
  s.check("no third benefit", history.bookings().back().paid, 0);
  s.require("timing of receipts", history.bookings()[0].settlement == 6 && history.bookings()[1].settlement == 7);
  const auto a = replay(history, {10, 12}, costs);
  s.require("distinct clearing dates", a.entries.size() == 6);
  s.check("pre-activation exceptional draw", a.entries[1].emergency_draw - 5, 0);
  s.check("first draw after activation", a.entries[2].draw - 11, 0);
  s.check("first receipt after restoration fee", a.entries[3].cash - 4, 0);
  s.check("later settlement kept as cash", a.entries[4].cash - 13, 0);
  s.check("credit cap is cumulative", a.line - 12, 0);
  s.check("outstanding extraordinary funding", a.emergency - 21, 0);
  s.check("principal times days", a.debt_days - (5 * 9 + 11 * 7 + 17 * 2), 1.e-12);
  s.check("extra principal times days", a.emergency_days - (5 * 9 + 16 * 2), 1.e-12);
  s.check("annual fixed costs", a.setup - 3.6, 1.e-12);
  s.check("financing charges", a.financing - (.04 * 33 + .20 * 21 + .001 * 156 + .002 * 77), 1.e-12);
  s.check("principal is counted once", a.cost - 43 - a.financing - a.setup, 1.e-12);
  const auto plane = support(history, {10, 12}, costs);
  s.check("affine representation agrees", plane({10, 12}) - a.cost, 1.e-12);
  s.check("marginal reserve value", plane.reserve - (.1 - .04 - .20 - .001 * 9 - .002 * 9), 1.e-12);
  s.check("marginal credit value", plane.line - (.05 - .20 - .002 * 2), 1.e-12);

  auto revised = y;
  revised.needs.pop_back();
  revised.needs = {{1, 15.}, {3, 11.}};
  auto short_year = replay(Schedule(revised, c), {10, 12}, costs);
  s.check("later needs do not change earlier draw", short_year.entries[2].draw - a.entries[2].draw, 0);
  s.check("cash does not extinguish prior principal", short_year.line - 11, 0);
  s.check("cash surplus", short_year.cash - 13, 0);
  auto immediate = c;
  immediate.lag = 0;
  const auto fast = replay(Schedule(y, immediate), {10, 12}, costs);
  s.check("same-day obligations net with transfers", fast.entries[1].emergency_draw - 1, 0);
  s.require("timing affects financing at same payout", fast.cost < a.cost);
  const auto windfall = Schedule(Year{7, {}, {}, {{1, 2.}}}, c);
  const auto cash = replay(windfall, {}, costs);
  s.check("basis mismatch may leave surplus", cash.cash - 9, 0);
  s.check("negative net cost is allowed", cash.cost + 7, 0);
  const auto none = Schedule(Year{1, {}, {}, {}});
  s.check("silent season only charges holding and fees", replay(none, {4, 2}, costs).cost - .5, 1.e-12);
  s.check("no drawing when gate never opens", replay(Schedule(Year{5, {}, {{3, 4}}, {}}), {0, 12}, {}).line, 0);
}

void analytical(Suite& s) {
  // A slope jump at each frontier. Reserve costs .20, standby line .05.
  // Emergency borrowing is .30, ordinary borrowing .10.
  const Costs c{.2, .05, .1, .2};
  auto single = fixed(12.);
  const auto solution = design(single, c, {15, 15}, exact).value();
  s.check("optimal line", solution.capacity.line - 12, 1.e-9);
  s.check("optimal reserve", solution.capacity.reserve, 1.e-9);
  s.check("optimal cost", solution.upper - 13.8, 1.e-9);
  auto late = fixed(12., 2);
  const auto cash = design(late, c, {15, 15}, exact).value();
  s.check("when access comes too late only cash helps", cash.capacity.reserve - 12, 1.e-9);
  s.check("no value from late credit", cash.capacity.line, 1.e-9);
  const auto constrained = design(single, c, {15, 15, .3}, exact).value();
  s.check("binding budget", constrained.capacity.line - 6, 1.e-9);
  s.check("binding budget cost", constrained.upper - (12 + .3 + 1.2 + 1.2), 1.e-9);
  auto denied = design(single, c, {15, 15, .3, 5.}, exact);
  s.require("hard gap makes purchase infeasible", !denied);
  s.require("cap before access", !design(late, c, {5, 25, 12., 6}, exact));
  s.require("cap after access", !design(single, c, {1, 3, 3., 7.}, exact));
  const auto fixed_cash = design(single, c, {0, 0}, exact).value();
  s.check("point capacity feasible", fixed_cash.upper - (12 + .3 * 12), 1.e-9);
  const auto line = design(single, c, {0, 15, .6, 0.}, exact).value();
  s.check("edge-only feasible set", line.capacity.line - 12, 1.e-9);
  const auto both = design(std::vector<Schedule>{single[0], late[0]}, c, {12, 12, 3, 0}, {{1.}, {{0., 10.}}}).value();
  s.check("guardrail includes stress destinations without mass", both.capacity.reserve - 12., 1.e-9);
  // Cover can generate negative loss in all scenarios. Free threshold is essential.
  std::vector<Schedule> credit{Schedule(Year{3, {}, {}, {{1, 3.}}}, Cover{0, 1, 10., 0., 0., 1., 1})};
  const auto negative = design(credit, c, {0., 0.}, exact).value();
  s.check("negative expected loss", negative.upper + 9., 1.e-9);
  s.require("cannot buy package", !design(credit, c, {2., 3., .5}, exact));
}

void ambiguity(Suite& s) {
  std::vector<Schedule> seasons{fixed(0.)[0], fixed(10.)[0], fixed(30.)[0]};
  const Vector p{.7, .3};
  const Table costs{{0., 1., 4.}, {1., 0., 2.}};
  const Limits empty{0., 0.};
  // Shift .20 mass from 10 to 30 for .4, giving a tail of .20 at
  // 30 and .10 at 10. No source supplies any greater return per cost.
  const auto value = design(seasons, {}, empty, {p, costs, .4, .3}).value();
  s.check("nonuniform transport cost", value.upper - 70. / 3, 1.e-9);
  s.check("primal-dual agreement", value.lower - value.upper, 1.e-9);
  s.check("normalized adversarial law", value.transport[0][0] + value.transport[0][1] + value.transport[0][2] - .7, 1.e-9);
  s.check("tail shift", value.tail[1][2] - .2, 1.e-9);
  s.check("dual sensitivity per transport unit", value.price - 10., 1.e-9);
  s.check("value slope in radius",
          design(seasons, {}, empty, {p, costs, .401, .3}).value().upper - value.upper - .001 * value.price / .3, 1.e-9);
  const auto empirical = design(seasons, {}, empty, {p, costs, 0., .5}).value();
  s.check("fraction of a cutoff atom", empirical.upper - 6., 1.e-9);
  s.check("radius beyond diameter", design(seasons, {}, empty, {p, costs, 10., 1.}).value().lower - 30., 1.e-9);
  s.check("zero cost alternatives still compete", design(seasons, {}, empty, {{1.}, {{0, 0, 0}}}).value().upper - 30.,
          1.e-9);
  s.check("zero weight source", design(seasons, {}, empty, {{1., 0.}, costs, 0., 1.}).value().upper, 1.e-9);
  const auto rescaled = design(seasons, {}, empty, {p, {{0, 100., 400.}, {100, 0, 200.}}, 40., .3}).value();
  s.check("transport units", rescaled.upper - value.upper, 1.e-9);
}

void randomized(Suite& s) {
  std::mt19937 rng(71891);
  auto draw = [&](unsigned high) { return unsigned(rng() % high); };
  double worst_cash = 0, worst_loss = 0, worst_bound = 0, worst_cost = 0, worst_gap = 0;
  for (int k = 0; k < 240; ++k) {
    Year year{42, draw(36), {}, {}};
    for (Day d = 0; d < 36; ++d) {
      if (!draw(4)) year.needs.push_back({d, draw(41) * .5});
      if (!draw(6)) year.occurrences.push_back({d, draw(11) * .1});
    }
    Cover cover{0., 1., 10., 22., .13, 1., 6};
    const Schedule history(year, cover);
    Costs costs{.11, .03, .02, .10, .001, .002};
    Capacity x{draw(201) * .2, draw(101) * .4};
    Capacity z{draw(301) * .2, draw(151) * .4};
    const auto a = replay(history, x, costs);
    const auto b = replay(history, z, costs);
    const auto t = support(history, x, costs);
    const auto balance =
        x.reserve + a.line + a.emergency + history.payout() - history.needs() - history.charges() - a.cash;
    worst_cash = std::max(worst_cash, std::abs(balance));
    worst_loss = std::max(worst_loss, std::abs(t(x) - a.cost));
    worst_bound = std::max(worst_bound, t(z) - b.cost);
  }
  s.check("240 cash conservation identities", worst_cash, 1.e-10);
  s.check("240 affine touch tests", worst_loss, 1.e-10);
  s.check("240 affine global lower bounds", worst_bound, 1.e-10);

  // One season, independent exhaustive search. The only possibly
  // active kinks are vertical R=peak, diagonal R+C=after and horizontal
  // C=after-before. Try all intersections including the bounds.
  for (int k = 0; k < 120; ++k) {
    Year y{30, 10, {}, {}};
    for (Day d = 0; d < 25; d += 3)
      y.needs.push_back({d, double(draw(14))});
    y.occurrences = {{3, .2}, {14, .8}, {16, .5}};
    const Schedule history(y, {0., 1., 15., 10., .2, 1., 5});
    Costs costs{.015 + .005 * draw(41), .005 * draw(16), .03, .2, .0004, .002};
    const double R = draw(41), C = draw(41);
    Vector vertical{0., R}, horizontal{0., C}, diagonal{};
    for (auto day : history.dates()) {
      vertical.push_back(day.before);
      vertical.push_back(day.after);
      horizontal.push_back(day.after - day.before);
      diagonal.push_back(day.after);
    }
    double best = 1.e15;
    auto test = [&](double r, double l) {
      if (r >= 0 && r <= R && l >= 0 && l <= C) best = std::min(best, replay(history, {r, l}, costs).cost);
    };
    for (auto r : vertical) {
      for (auto l : horizontal)
        test(r, l);
      for (auto t : diagonal)
        test(r, t - r);
    }
    for (auto l : horizontal)
      for (auto t : diagonal)
        test(t - l, l);
    const auto fit = design(std::span(&history, 1), costs, {R, C}, exact).value();
    worst_cost = std::max(worst_cost, std::abs(best - replay(history, fit.capacity, costs).cost));
    worst_gap = std::max(worst_gap, std::max(fit.lower - best, best - fit.upper));
  }
  s.check("120 capacity optimizations against every kink", worst_cost, 1.e-7);
  s.check("120 optimization certificates", worst_gap, 1.e-7);
}

void transport(Suite& s) {
  // Unit distance between distinct seasons reduces to total variation.
  // Move mass from the cheapest atoms to the most expensive, then
  // integrate exactly the required tail by splitting its cutoff atom.
  const Vector p{.3, .15, .35, .05, .15};
  Table cost(5, Vector(5, 1.));
  std::vector<Schedule> seasons;
  for (unsigned j = 0; j < 5; ++j) {
    cost[j][j] = 0.;
    seasons.push_back(fixed(2 * j * j).front());
  }
  double score = 0, law = 0, excess = 0;
  for (double alpha : {.1, .25, .4, .7, .83, 1.})
    for (double radius : {0., .02, .125, .15, .5, .82, .9, 1.}) {
      auto result = design(seasons, {}, {0, 0}, {p, cost, radius, alpha}).value();
      Vector q = p;
      double shift = std::min(1. - p.back(), radius);
      q.back() += shift;
      for (std::size_t j = 0; j < 4; ++j) {
        const auto part = std::min(q[j], shift);
        q[j] -= part;
        shift -= part;
      }
      double needed = alpha, total = 0, move = 0, witness = 0;
      for (int i = 4; i >= 0; --i) {
        const auto part = std::min(needed, q[i]);
        total += part * 2 * i * i;
        needed -= part;
        double mass = 0;
        for (unsigned j = 0; j < 5; ++j) {
          auto x = result.transport[i][j], t = result.tail[i][j];
          move += cost[i][j] * x;
          mass += x;
          witness += t * 2 * j * j;
          excess = std::max({excess, t - x, -t});
        }
        law = std::max(law, std::abs(mass - p[i]));
      }
      score = std::max({score, std::abs(total / alpha - result.lower), std::abs(total / alpha - result.upper),
                        std::abs(witness - total)});
      excess = std::max(excess, move - radius);
    }
  s.check("48 total variation optima and witnesses", score, 1.e-8);
  s.check("48 reconstructed source marginals", law, 1.e-9);
  s.check("48 tail allocations satisfy the transport budgets", excess, 1.e-9);
  bool stopped = false;
  try {
    design(fixed(4.), {.2, .05, .1, .2}, {12., 12.}, exact, {1});
  } catch (const std::runtime_error&) {
    stopped = true;
  }
  s.require("unresolved gap is not a certificate", stopped);
}
void invalid(Suite& s) {
  const Year ok{10, 2, {{1, 3}}, {{1, 4}}};
  rejects(s, "unordered bookings", [] { Schedule({1, {}, {}, {{1, 1}, {0, 1}}}); });
  rejects(s, "unsorted access date", [] { Schedule({3, 5, {}, {}}); });
  rejects(s, "index missing", [] { Schedule({3, {}, {}, {{1, NAN}}}); });
  rejects(s, "negative need", [] { Schedule({3, {}, {{1, -1}}, {}}); });
  rejects(s, "deadline beyond horizon", [] { Schedule({3, {}, {{4, 1}}, {}}); });
  rejects(s, "reversed thresholds", [&] { Schedule(ok, {2., 1.}); });
  rejects(s, "uncovered reinstatements", [&] { Schedule(ok, {0., 1., 0., 1.}); });
  rejects(s, "settlement beyond horizon", [&] { Schedule(ok, {0., 1., 2., 0., 0., 0., 10}); });
  rejects(s, "settlement date wraparound", [&] {
    auto y = ok;
    y.extra_delay = 1;
    Schedule(y, {0., 1., 2., 0., 0., 0., std::numeric_limits<Day>::max()});
  });
  rejects(s, "negative spread", [&] { replay(Schedule(ok), {}, {0., 0., 0., -.01}); });
  rejects(s, "nonfinite reserve", [&] { support(Schedule(ok), {INFINITY, 1.}, {}); });
  auto sample = fixed(10.);
  auto invalid = [&](Ambiguity a) { design(sample, {}, {1, 2}, a); };
  rejects(s, "unnormalized masses", [&] { invalid({{.9}, {{0}}}); });
  rejects(s, "negative mass", [&] { invalid({{1.1, -.1}, {{0}, {0}}}); });
  rejects(s, "incomplete transport", [&] { invalid({{1.}, {{0, 0}}}); });
  rejects(s, "negative transport", [&] { invalid({{1.}, {{-1.}}}); });
  rejects(s, "missing zero-cost destination", [&] { invalid({{1.}, {{1.}}}); });
  rejects(s, "empty tail", [&] { invalid({{1.}, {{0.}}, 0., 0.}); });
  rejects(s, "negative radius", [&] { invalid({{1.}, {{0.}}, -1., .1}); });
  rejects(s, "missing capacity", [&] { design(sample, {}, {1, NAN}, exact); });
  rejects(s, "bad options", [&] { design(sample, {}, {1., 2.}, exact, {0}); });
  sample.emplace_back(ok, Cover{0, 1, 1, 0, 0, 1});
  rejects(s, "uncertain setup charge", [&] { design(sample, {}, {1., 2.}, {{1.}, {{0., 1.}}}); });
}
} // namespace
int main() {
  Suite s;
  books(s);
  analytical(s);
  ambiguity(s);
  randomized(s);
  transport(s);
  invalid(s);
  return s.done();
}
