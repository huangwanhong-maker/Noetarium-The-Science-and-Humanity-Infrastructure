// Checks of the measure of what a search misses.
//
// - A planet put into a curve without noise is the model's light, and nothing else is touched.
// - Of planets far above the noise nearly all are found and kept; of planets far below it none.
// - The search near a planet's period agrees with the blind search over all periods, planet by planet.
// - The answer does not depend on the number of threads; the share found falls with size.

#include "star.hpp"

#include <calx/verification/check.hpp>

#include <cstdio>
#include <string>

namespace ts = tyche::time_series;
namespace at = astronomy::transits;

int main() {
  calx::verification::Suite s;
  const at::Star sun;

  const auto curve = check::star({});
  const at::Transit p{11.1, 135, 0.04, 0.3, at::axis_ratio(sun, 11.1)};
  const auto with = at::inject(curve, p, at::SUNLIKE);
  double worst = 0;
  std::size_t touched = 0, inside = 0;
  for (std::size_t i = 0; i < curve.size(); i++) {
    worst = std::max(worst, std::fabs(with.flux[i] / curve.flux[i] - at::flux(p, curve.time[i], at::SUNLIKE, curve.exposure)));
    touched += with.flux[i] != curve.flux[i];
    inside += std::fabs(ts::BoxSeries::offset(curve.time[i], p.period, p.epoch)) < 0.5 * at::duration(p) + 0.5 * curve.exposure;
  }
  s.check("a planet put in is the model's light, at every time", worst, 1e-12);
  s.require("and nothing outside its transits is touched", touched <= inside && touched > inside / 2);

  at::SearchOptions o;
  o.last = 40;
  o.nulls = 0;
  o.threads = 4;
  const auto before = at::search(curve, sun, o);
  s.require("the star is empty before", before.signals.empty());
  const std::vector<at::Cell> cells{{2, 5, 2.5, 3}, {10, 20, 3.5, 4.5}, {10, 20, 0.7, 1.0}, {10, 20, 0.3, 0.4}};
  std::vector<at::Injected> all, again;
  const auto r = at::completeness(curve, before, cells, 40, at::SUNLIKE, 3, 4, &all);
  const auto alone = at::completeness(curve, before, cells, 40, at::SUNLIKE, 3, 1, &again);
  bool same = true;
  for (std::size_t i = 0; i < all.size(); i++) same = same && all[i].strength == again[i].strength && all[i].kept == again[i].kept;
  s.require("one thread and four give the same planets and the same answers", same);
  const auto share = [](int k, int n) { return std::to_string(k) + " of " + std::to_string(n); };
  s.require("large planets on short orbits are found", r[0].found >= 36, share(r[0].found, r[0].tried));
  s.require("and kept", r[0].kept >= 35, share(r[0].kept, r[0].tried));
  s.require("so are larger ones farther out", r[1].found >= 36, share(r[1].found, r[1].tried));
  s.require("of small ones some are found and some missed", r[2].found >= 8 && r[2].found <= 32, share(r[2].found, r[2].tried));
  s.require("the smallest are not found", r[3].found == 0, share(r[3].found, r[3].tried));
  s.require("none is kept that was not found", r[0].kept <= r[0].found && r[1].kept <= r[1].found && r[2].kept <= r[2].found);
  s.require("Wilson's interval holds the share", r[2].found_interval.first <= r[2].found / 40.0 && r[2].found / 40.0 <= r[2].found_interval.second);

  // Planet by planet against the blind search, on the cell where it matters.
  int agree = 0, n = 0;
  for (std::size_t i = 80; i < 100; i++, n++) {
    const auto blind = at::search(at::inject(curve, all[i].planet, at::SUNLIKE), sun, o);
    bool found = false;
    for (const auto& q : blind.signals) found |= at::matches(q.box, all[i].planet, curve.time.back() - curve.time.front());
    agree += found == all[i].found;
    if (found != all[i].found) std::printf("      planet %zu: P %.4f, %.2f Earth radii, b %.2f: strength near its period %.2f, %s; blind %zu signals, next %.2f at %.4f d\n", i, all[i].planet.period, all[i].radius, all[i].planet.impact, all[i].strength, all[i].found ? "found" : all[i].reason.c_str(), blind.signals.size(), blind.next.strength, blind.next.box.period);
  }
  s.require("the search near the period and the blind search agree", agree >= n - 1, share(agree, n));
  return s.done();
}
