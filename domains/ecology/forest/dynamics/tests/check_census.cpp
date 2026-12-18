#include <ecology/forest/census.hpp>
#include "common.hpp"

#include <array>
#include <cmath>
#include <vector>

namespace {
using namespace ecology::forest::dynamics;
using enum Fate;
void common_gap(Suite& s) {
  // Common gap binomial survival and conditional death/removal share.
  for (double t : {.1, 1., 7.5, 100.}) {
    std::vector<RiskInterval> trees(75, {t, survived});
    trees.insert(trees.end(), 15, {t, died});
    trees.insert(trees.end(), 10, {t, removed});
    trees.push_back({10 * t, unknown});
    const auto fit = fit_risks(trees);
    const auto p = fit.rates.probabilities(t);
    s.check("exact repeated-interval survival", p.survived - .75, 1e-14);
    s.check("exact competing death risk", p.died - .15, 1e-14);
    s.check("exact competing removal risk", p.removed - .1, 1e-14);
    s.check("annualized death rate", fit.rates.death + .6 * std::log(.75) / t, 1e-14);
    s.check("information from binomial", fit.total_se * t - std::sqrt(1. / 300), 1e-14);
    const double v = std::log(.75) * std::log(.75) * .6 * .4 / 25;
    s.check("delta death SE", fit.death_se * t - std::sqrt(.36 / 300 + v), 1e-14);
    s.check("delta removal SE", fit.removal_se * t - std::sqrt(.16 / 300 + v), 1e-14);
    s.require("unknown excluded", fit.excluded == 1 && fit.survived == 75);
  }
  auto f = fit_risks(std::array{RiskInterval{2, survived}});
  s.require("no losses on boundary", f.rates.death == 0 && f.rates.removal == 0 && std::isnan(f.total_se));
  s.require("no risks", f.rates.probabilities(3).survived == 1);
  f = fit_risks(std::array{RiskInterval{.1, survived}, RiskInterval{1e9, died}});
  s.require("well separated periods", f.rates.death > 0 && f.rates.death < 1e-6 && std::isfinite(f.total_se));
  s.require("one cause only", std::isnan(f.death_se) && f.rates.removal == 0);
  s.check("tiny risk", Hazards{1e-19, 2e-19}.probabilities(.5).died - 5e-20, 1e-34);
}
void panel(Suite& s) {
  std::vector<PanelPlot> p{
      {{{2, survived}, {1, died}, {3, survived}}, {{{1, 20, .1}, {2, 19.8, .2}, {5, 22, .3}}}},
      {{{6, removed}, {2, survived}, {2.5, survived}}, {{{0, 12, .3}, {4, 13.3, .1}}}},
      {{{7, died}, {5, survived}, {1, removed}}, {{{0, 11, .2}, {1, 11.6, .3}, {4, 13.8, .1}, {6, 14.5, .2}}}}};
  const auto r = fit_panel(p, .05);
  s.check("unrestricted scipy death fit", r.risks.rates.death - .096944688271427, 3e-9);
  s.check("unrestricted scipy removal fit", r.risks.rates.removal - .096944689053431, 3e-9);
  s.check("log likelihood", r.risks.log_likelihood + 9.727848965733202, 1e-12);
  s.check("dense GLS", r.growth.drift_cm_year - .493193095455183, 1e-14);
  s.check("model SE", r.growth.se_cm_year - .07002272354378593, 1e-14);
  s.check("chi squared", r.growth.residual_chisq - 10.455614409932132, 1e-12);
  s.check("Gaussian LL", r.growth.log_likelihood + 5.7222958452702795, 1e-12);
  s.require("shrink retained", r.growth.negative == 1 && r.growth.increments == 6);
  s.require("all plots omitted once", r.leave_one_out.size() == 3);
  s.check("death variance", r.covariance[0][0] - .002501397474213, 2e-9);
  s.check("death and removal covariance", r.covariance[0][1] + .00131202599985, 2e-9);
  s.check("death and drift covariance", r.covariance[0][2] - .002919177939165, 2e-9);
  s.check("removal variance", r.covariance[1][1] - .001386380231676, 2e-9);
  s.check("removal and drift covariance", r.covariance[1][2] - .000313460848277, 2e-9);
  s.check("jackknife drift variance", r.covariance[2][2] - .008280156397317, 1e-14);
  for (auto& q : p) {
    for (auto& t : q.risks)
      t.years *= 12;
    for (auto& series : q.survivors)
      for (auto& m : series)
        m.year = m.year * 12 + 200;
  }
  const auto m = fit_panel(p, .05 / 12);
  s.check("monthly hazard", m.risks.rates.death * 12 - r.risks.rates.death, 1e-14);
  s.check("monthly drift", m.growth.drift_cm_year * 12 - r.growth.drift_cm_year, 1e-14);
  s.check("monthly covariance", m.covariance[0][2] * 144 - r.covariance[0][2], 1e-14);
  p[0].risks = {{1, unknown}};
  s.require("unobserved plot", rejected([&] { fit_panel(p, .1); }));
  p.resize(1);
  s.require("single plot", rejected([&] { fit_panel(p, .1); }));
}
void errors(Suite& s) {
  for (auto r : std::array{RiskInterval{0, survived}, RiskInterval{NAN, died}, RiskInterval{1, died},
                           RiskInterval{1, unknown}, RiskInterval{1, static_cast<Fate>(313)}})
    s.require("unidentified census or invalid input", rejected([&] { fit_risks(std::array{r}); }));
  s.require("empty risk", rejected([] { fit_risks({}); }));
  s.require("negative risk", rejected([] { Hazards{-.5, 0}.probabilities(1); }));
  s.require("empty growth", rejected([] { fit_growth({}, .1); }));
  auto growth = [](History h, double variance = 0) { return fit_growth(std::vector<History>{h}, variance); };
  s.require("singular", rejected([&] { growth({{0, 1, 0}, {1, 2, 0}}); }));
  s.require("no interval", rejected([&] { growth({{0, 1, .1}}); }));
  s.require("negative variance", rejected([&] { growth({{0, 1, 0}, {1, 2, 0}}, -.1); }));
  for (auto m : std::array{Measurement{NAN, 2, .1}, Measurement{0, 2, .1}, Measurement{1, -1, .1}, Measurement{1, 1, -.1}})
    s.require("bad measurement", rejected([&] { growth({{0, 1, .1}, m}); }));
  const auto exact = growth({{0, 1, .1}, {1, 2, .1}, {2, 3, .1}});
  s.check("shared visit cancels", exact.se_cm_year - .1 / std::sqrt(2.), 1e-14);
  s.check("perfect affine history", exact.residual_chisq, 0);
  const auto precise = growth({{0, 1, 1e-12}, {1, 2, 1e6}, {2, 3, 0}});
  s.check("noisy shared visit cancels", precise.se_cm_year - 5e-13, 1e-26);
}
} // namespace

int main() {
  Suite s;
  common_gap(s);
  panel(s);
  errors(s);
  return s.done();
}
