#include "common.hpp"

namespace {
void sensitivity(Suite& s) {
  Posterior sky(sample());
  const auto f = face(1);
  const std::array v{Visit{f, 1., .5, 0}, Visit{f, 2., .8, 1}, Visit{f, 1., .25, 1}, Visit{face(2), 3., .4, 2},
                     Visit{face(2), INFINITY, .7, 3}};
  Campaign campaign(sky, v);
  const Distance d(0, 1);
  double p = d.cdf(1), q = d.cdf(2);
  s.check("shared distance", campaign.evaluate(3, 2).lower - .25 * p * .4, 1e-14);
  s.check("at least one", campaign.evaluate(3).lower - .25 * (.8 * q + .1 * p), 1e-14);
  s.check("unknown distance minimum", campaign.evaluate(24).lower - .25 * .7, 1e-15);
  s.check("unknown distance maximum", campaign.evaluate(24).upper - .25 * (.7 + .3 * .4), 1e-15);
  s.check("disjoint for two", campaign.evaluate(17, 2).upper, 0);
  s.check("all for none", campaign.evaluate(0, 0).upper - 1., 0);
  s.require("optimistic plan different", campaign.optimize(2, 2).optimistic > campaign.optimize(2, 2).detection.upper);
  s.require("reject unknown bit", rejects([&] { campaign.evaluate(32); }));
  s.require("finite budget fails explicitly", rejects<std::length_error>([&] { campaign.optimize(4, 2, {}, 1); }));
}
void oracle(Suite& s) {
  // Compute all possible detection patterns directly on the 48 order-one cells.
  auto map = sample();
  Posterior sky(map);
  auto masks = std::array{face(0) | face(2), face(0) | face(1), face(1) | face(2),
                          Coverage(std::array{Cell(4).child(0), Cell(5).child(1)}), face(2)};
  std::vector<Visit> visits;
  for (unsigned j = 0; j < masks.size(); ++j)
    visits.push_back({masks[j], INFINITY, .12 + .2 * j, j / 2});
  Campaign c(sky, visits);
  const std::array conflicts{std::pair{0u, 2u}};
  for (unsigned required = 1; required <= 3; ++required) {
    double best = 0;
    auto solution = c.optimize(3, required, conflicts);
    for (unsigned chosen = 0; chosen < 32; ++chosen) {
      double total = 0;
      for (unsigned k = 0; k < 48; ++k) {
        auto cell = Cell::nested(1, k);
        double p = sky.locate(cell).density * cell.area();
        if (!p) continue;
        for (unsigned detections = 0; detections < 32; ++detections) {
          if (static_cast<unsigned>(std::popcount(detections)) < required) continue;
          double event = p;
          for (unsigned j = 0; j < 5; ++j) {
            double prob = ((chosen >> j) % 2 && masks[j].covered(cell)) ? visits[j].efficiency : 0.;
            event *= (detections >> j) % 2 ? prob : 1 - prob;
          }
          total += event;
        }
      }
      auto actual = c.evaluate(chosen, required);
      s.check("enumerated visit patterns", total - actual.lower, 3e-15);
      s.check("no radial uncertainty", actual.lower - actual.upper, 0);
      if ((chosen & 3) == 3 || (chosen & 12) == 12 || (chosen & 5) == 5) continue;
      best = std::max(best, total);
    }
    s.check("exhaustive optimum", solution.detection.lower - best, 3e-15);
    s.require("16 valid plans", solution.enumerated == 16);
  }
  std::vector<Visit> visits64(64, Visit{Coverage::sky(), INFINITY, 1.});
  Campaign all(sky, visits64);
  s.check("64 visits", all.evaluate(~Index{0}, 64).lower - 1., 1e-15);
  visits64.push_back(visits64.back());
  s.require("too many visits", rejects([&] { Campaign invalid(sky, visits64); }));
}
} // namespace
int main() {
  Suite s;
  sensitivity(s);
  oracle(s);
  return s.done();
}
