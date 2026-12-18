#include "fixture.hpp"
#include <peira/quasi/staggered.hpp>

namespace {
void baseline(Suite& checks, Controls controls) {
  auto p = fixture();
  std::vector<std::int64_t> unit, time, first;
  Series outcomes;
  for (std::size_t i = 0; i < p.size(); ++i) {
    p[i].weight = 1;
    p[i].donor_stop.reset();
    for (std::size_t j = 0; j < p[i].outcome.size(); ++j) {
      unit.push_back(i);
      time.push_back(j);
      first.push_back(p[i].first ? *p[i].first : peira::quasi::never);
      outcomes.push_back(p[i].outcome[j]);
    }
  }
  using peira::quasi::Comparison;
  auto ref = peira::quasi::staggered(
      outcomes, unit, time, first, controls == Controls::never ? Comparison::never_treated : Comparison::not_yet_treated);
  auto study = event_study(p, {-6, 4, false}, {Method::unadjusted, controls});
  checks.require("same exposure support as Peira", study.events.size() == ref.by_exposure.size());
  double maximum = 0;
  for (auto& event : study.events)
    maximum = std::max(maximum, std::abs(event.effect.value - ref.by_exposure.at(event.time)));
  checks.check("unbalanced exposure aggregation matches Peira", maximum, 1e-14);
  double cells = 0;
  for (auto& e : ref.effects) {
    auto m = group_time(p, static_cast<int>(e.group), static_cast<int>(e.period), {Method::unadjusted, controls});
    cells = std::max(cells, std::abs(m.effect.value - e.att));
  }
  checks.check("all group-time effects match Peira", cells, 1e-14);
}
} // namespace

int main() {
  Suite checks;
  baseline(checks, Controls::never);
  baseline(checks, Controls::not_yet);
  auto p = fixture();
  Window w{-3, 1};
  auto s = event_study(p, w);
  checks.require("complete common support", s.events.size() == 4 && s.omitted.empty());
  std::array oracle{.0033881687122903, .0156547631395095, -.0417931376996267, .0333134546845799};
  for (std::size_t i = 0; i < s.events.size(); ++i) {
    const auto& e = s.events[i];
    checks.check("independent stacked estimate", e.effect.value - oracle[i], 2e-13);
    checks.check("cohort shares", sum(e.shares) - 1, 2e-15);
    checks.check("weight-derivative mean", sum(e.effect.score), 1e-14);
    checks.require("identical cohorts and comparison weights",
                   e.cells.size() == 3 && e.shares == s.events[0].shares &&
                       e.cells[1].control_weights == s.events[0].cells[1].control_weights);
  }
  // Signed contrast with cross-date covariance and changing cohort shares.
  std::array b{-.8, .3, .5, 1.};
  auto c = contrast(s, b);
  double discrepancy = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    auto left = p, right = p;
    double h = 1e-5;
    left[i].weight *= std::exp(-h);
    right[i].weight *= std::exp(h);
    double derivative = (contrast(event_study(right, w), b).value - contrast(event_study(left, w), b).value) / (2 * h);
    discrepancy = std::max(discrepancy, std::abs(derivative - c.score[i]));
  }
  checks.check("contrast derivatives including cohort shares", discrepancy, 2e-10);
  auto selected = event_study(p, {-3, 1, true, {5}});
  checks.require("explicit target cohort",
                 selected.events.front().cells.size() == 1 && selected.events.front().cells.front().group == 5);
  auto fixed = event_study(p, {-4, 2}), available = event_study(p, {-4, 2, false});
  checks.require("full-window cohort identified",
                 fixed.events.size() == 6 && fixed.events[0].cells.size() == 1 && fixed.events[0].cells[0].group == 5);
  checks.require("unsupported cohorts reported",
                 fixed.omitted.size() == 12 && fixed.omitted[0].reason == Reason::missing_period);
  checks.require("changing support visible", available.omitted.size() == 2 && available.events[0].cells.size() == 2 &&
                                                 available.events[3].cells.size() == 3 &&
                                                 available.events[5].cells.size() == 2);
  checks.require("donors fixed to end of window", fixed.events.front().cells[0].support.controls == 16);
  checks.require("rolling comparisons end at later date in pair",
                 available.events.front().cells[0].support.controls == 20);
  auto mix = rollout_change(p, -4, 2);
  checks.require("entry and exit groups", mix.entering == std::vector<int>{3} && mix.departing == std::vector<int>{6} &&
                                              mix.common == std::vector<int>{5});
  checks.check("decomposed event change",
               mix.change.value - (available.events.back().effect.value - available.events.front().effect.value), 1e-14);
  checks.check("continuing change has fixed cohorts and controls",
               mix.continuing.value - (fixed.events.back().effect.value - fixed.events.front().effect.value), 1e-14);
  checks.require("donor pool changes the estimate", std::abs(mix.controls.value) > 1e-5);
  checks.check("four-part identity",
               mix.change.value - mix.entry.value - mix.exit.value - mix.continuing.value - mix.controls.value, 1e-14);
  double err = 0;
  for (std::size_t j = 0; j < p.size(); ++j) {
    double total = mix.exit.score[j] + mix.controls.score[j] + mix.continuing.score[j] + mix.entry.score[j];
    err = std::max(err, std::abs(total - mix.change.score[j]));
  }
  checks.check("four-part score identity", err, 1e-14);
  auto stable = rollout_change(p, -3, 0);
  checks.check("constant support has no entry or exit", std::abs(stable.exit.value) + std::abs(stable.entry.value), 0);
  checks.require("without common cohorts change decomposition rejected",
                 rejects<std::domain_error>([&] { rollout_change(p, -6, 4); }));
  checks.require("reference change rejected", rejects([&] { rollout_change(p, -1, 2); }));

  // Anticipation changes the common clean base and donor exit date.
  Design anticipation{Method::unadjusted, Controls::not_yet, 1};
  auto before = group_time(p, 3, 0, anticipation);
  checks.require("clean base before anticipation",
                 before.base == 1 && before.donor_through == 1 && before.support.controls == 38);
  auto affected = group_time(p, 3, 4, anticipation);
  checks.require("future adopters in anticipation window removed",
                 affected.support.controls == 28 && affected.control_weights[10] == 0);
  auto early = event_study(p, {-2, 0, true, {3}}, anticipation);
  checks.require("zero denotes first potential exposure",
                 early.events.back().cells[0].period == 2 && early.events.front().time == -2);
  auto later = group_time(p, 6, 0, {Method::unadjusted, Controls::not_yet});
  checks.require("pre comparisons exclude earlier adopters", later.support.controls == 16);
  auto untreated = p;
  for (auto& u : untreated)
    if (!u.first) u.donor_stop = 0;
  auto overlap = event_study(untreated, {-2, 0, true}, {Method::unadjusted, Controls::not_yet});
  checks.require("unsupported risk sets distinguished", overlap.omitted.front().reason == Reason::no_controls);
  checks.require("empty selected comparison rejected", rejects<std::domain_error>([&] { event_study(untreated, w); }));
  checks.require("duplicate cohorts rejected", rejects([&] { event_study(p, {-2, 0, true, {3, 3}}); }));
  checks.require("unknown cohort rejected", rejects([&] { event_study(p, {-2, 0, true, {7}}); }));
  checks.require("extreme horizon rejected", rejects([&] { event_study(p, {std::numeric_limits<int>::min(), 0}); }));
  checks.require("contrast size checked", rejects([&] { contrast(s, Series{1., 2.}); }));
  checks.require("contrast values checked", rejects([&] { contrast(s, Series{NAN, 2., 3., 4.}); }));
  return checks.done();
}
