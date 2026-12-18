#include "../examples/biomass.hpp"
#include <ecology/forest/estimation.hpp>
#include "common.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace {
using namespace ecology::forest;
using namespace forest_example;

void reference(Suite& s) {
  auto train = calibration();
  const auto test = external();
  const BiomassModel model(train, {100, 1});
  const auto& fit = model.log_fit();
  s.require("positive plot support", fit.n == 16 && fit.rank == 3 && fit.df_residual == 13);
  s.check("intercept", fit.beta[0] - .00113240602263822, 1e-12);
  s.check("height slope", fit.beta[1] - 1.50768158372624, 1e-12);
  s.check("cover slope", fit.beta[2] - .526859543631585, 1e-12);
  s.check("Duan factor", model.smear() - 1.015793404711207, 1e-12);
  const auto v = model.validate(test);
  s.require("external support", v.pooled.plots == 4 && v.pooled.outside_range == 2 && v.by_block.size() == 1);
  s.check("external bias", v.pooled.bias + 5.776139862809466, 1e-11);
  s.check("geometric comparison", v.pooled.geometric_bias + 6.654187037179849, 1e-11);
  s.check("external MAE", v.pooled.mae - 7.427571495672949, 1e-11);
  s.check("external RMSE", v.pooled.rmse - 12.3800969421877, 1e-11);
  s.check("external prediction", v.predictions[2].mean - 157.4488114236825, 1e-11);
  s.check("external leverage", v.predictions[3].leverage - .44925190742985, 1e-11);
  const auto cv = leave_block_out(train);
  s.require("four training blocks", cv.by_block.size() == 4 && cv.pooled.plots == 16 && cv.by_block.at(1).plots == 4);
  s.check("held-out bias", cv.pooled.bias + 1.115752593407267, 1e-11);
  s.check("held-out MAE", cv.pooled.mae - 12.8284277096737, 1e-11);
  s.check("held-out RMSE", cv.pooled.rmse - 19.51146774691707, 1e-11);
  s.check("held-out block 1", cv.predictions[0].mean - 8.72166572133254, 1e-11);
  s.check("held-out block 3", cv.predictions[11].mean - 112.22595766086185, 1e-11);
  // Replacing all outcomes in one test block must not affect its predictions,
  // including any adjustment estimated on the training folds.
  for (auto& p : train)
    if (p.block == 3) p.aboveground_Mg_ha *= 2;
  const auto changed = leave_block_out(train);
  s.check("no held-out outcome leakage", changed.predictions[11].mean - cv.predictions[11].mean, 0);
  s.require("other folds refit", std::abs(changed.predictions[0].mean - cv.predictions[0].mean) > .1);

  std::reverse(train.begin(), train.end());
  const auto reverse = leave_block_out(train);
  s.check("input order preserved", reverse.predictions[4].mean - cv.predictions[11].mean, 1e-11);

  // Illustrative finite frame separate from training. Freeze all four map
  // predictions, draw two units and correct the mapped mean by field residuals.
  double sum = 0;
  for (const auto& p : v.predictions)
    sum += p.mean;
  const std::array h{InventoryStratum{1, 1, 4, DensityPair::single(sum / 4)}};
  std::vector<InventoryPlot> sample;
  for (int i : {0, 2})
    sample.push_back(
        {test[i].id, 1, DensityPair::single(test[i].aboveground_Mg_ha), DensityPair::single(v.predictions[i].mean)});
  const auto r = stratified_inventory(h, sample, .25).overall;
  const auto y0 = 24. - v.predictions[0].mean, y2 = 182. - v.predictions[2].mean;
  s.check("separate prediction and survey", r.assisted->closing.total - (sum / 4 + (y0 + y2) / 2), 1e-12);
  s.check("sampled map residual SE", r.assisted->closing.se_total - std::abs(y0 - y2) / std::sqrt(8.), 1e-12);
}

void power(Suite& s) {
  // Exact response B=2 H^2 C. Then symmetric multiplicative residuals in
  // replicated plots give a geometric factor 1 and an arithmetic factor 1.25.
  auto x = calibration();
  for (auto& p : x)
    p.aboveground_Mg_ha = 2 * p.canopy.height95_m * p.canopy.height95_m * p.canopy.first_cover;
  const BiomassModel exact(x);
  s.check("power law recovery", exact.predict(tile(12, 50)).mean - 144, 1e-10);
  s.check("no noise", exact.smear() - 1, 1e-13);
  std::vector<BiomassPlot> replicas;
  for (auto p : x) {
    p.aboveground_Mg_ha *= .5;
    replicas.push_back(p);
    p.id += "*";
    p.aboveground_Mg_ha *= 4;
    replicas.push_back(p);
  }
  const BiomassModel noisy(replicas);
  s.check("exact symmetric smearing", noisy.smear() - 1.25, 1e-13);
  const auto pred = noisy.predict(tile(12, 50));
  s.check("geometric centre", pred.geometric - 144, 1e-10);
  s.check("arithmetic correction", pred.mean - 180, 1e-10);
  for (auto& p : replicas)
    p.aboveground_Mg_ha *= 1000;
  const BiomassModel kg(replicas);
  s.check("multiplicative unit equivariance", kg.predict(tile(12, 50)).mean / 1000 - pred.mean, 1e-10);
}

void invalid(Suite& s) {
  auto p = calibration();
  const BiomassModel fit(p, {50, 1});
  auto test = external();
  s.require("train field blocks withheld", rejects([&] { fit.validate(p); }));
  test.front().id = "a1";
  s.require("reused field ID refused", rejects([&] { fit.validate(test); }));
  test = external();
  test.back().block = 1;
  s.require("new IDs within training block refused", rejects([&] { fit.validate(test); }));
  test = external();
  test.back().id = test.front().id;
  s.require("unique validation IDs", rejects([&] { fit.validate(test); }));
  test = external();
  test.front().aboveground_Mg_ha = -1;
  s.require("negative holdout", rejects([&] { fit.validate(test); }));
  s.require("no validation rows", rejects([&] { fit.validate({}); }));
  s.require("invalid coverage rule", rejects([&] { BiomassModel m(p, {1, 1.1}); }));
  s.require("zero canopy domain", rejects([&] { tile(0, 100); }));
  LidarOptions o;
  o.probabilities = {.5};
  s.require("p95 required", rejects([&] {
              lidar_predictors(lidar_metrics({0, 0, 1, 1, 1}, std::array{LaserReturn{1, 1, 1, 0, 0, 4, 0}}, o));
            }));
  auto bad = [&] { return rejects([&] { BiomassModel m(p); }); };
  p.front().id = p.back().id;
  s.require("duplicate training ID", bad());
  p = calibration();
  p.back().aboveground_Mg_ha = 0;
  s.require("no implicit log offset", bad());
  p = calibration();
  p.front().canopy.first_cover = NAN;
  s.require("invalid cover", bad());
  p = calibration();
  p.front().canopy.cell_m = 2;
  s.require("equal footprint", bad());
  p = calibration();
  p.front().canopy.cutoff_m = 3;
  s.require("common threshold", bad());
  p = calibration();
  p.front().canopy.observed_cells = 24;
  s.require("coverage rule", bad());
  p = calibration();
  p.front().canopy.pulses = 49;
  s.require("prediction pulse support", rejects([&] { fit.predict(p.front().canopy); }));
  p = calibration();
  for (auto& row : p)
    row.block = 0;
  s.require("multiple blocks required", rejects([&] { leave_block_out(p); }));
  for (auto& row : p)
    row.canopy.first_cover = .5;
  s.require("aliased design", bad());
  p.resize(3);
  s.require("residual degrees of freedom", bad());
}
} // namespace
int main() {
  Suite s;
  reference(s);
  power(s);
  invalid(s);
  return s.done();
}
