// Plates 45-46. See observations.py for the two public data experiments.
#include "../../domains/ecology/forest/analysis/examples/biomass.hpp"
#include <ecology/forest/estimation.hpp>
#include <geography/overlay/overlay.hpp>

#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
std::ofstream table(const char* name, const char* columns) {
  std::ofstream out(name);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << columns << '\n' << std::setprecision(15);
  return out;
}

void forest() {
  using namespace ecology::forest;
  const auto training = forest_example::calibration(), target = forest_example::external();
  const CoverageRule support{100, 1.};
  const BiomassModel model(training, support);
  const auto cv = leave_block_out(training, support), external = model.validate(target);
  auto points = table("biomass.csv", "block,truth,prediction,external,extrapolated");
  for (bool test : {false, true}) {
    const auto& plots = test ? target : training;
    const auto& est = test ? external : cv;
    for (std::size_t i = 0; i < plots.size(); ++i)
      points << plots[i].block << ',' << plots[i].aboveground_Mg_ha << ',' << est.predictions[i].mean << ',' << test << ','
             << est.predictions[i].outside_range << '\n';
  }
  double predicted = 0, known = 0;
  for (std::size_t i = 0; i < target.size(); ++i) {
    predicted += external.predictions[i].mean / target.size();
    known += target[i].aboveground_Mg_ha / target.size();
  }
  // All equally likely samples of two out of the four 0.25 ha plots.
  const std::array frame{InventoryStratum{1, 1, target.size(), DensityPair::single(predicted)}};
  auto totals = table("samples.csv", "i,j,direct,corrected,map,known");
  double direct = 0, assisted = 0;
  for (std::size_t i = 0; i < target.size(); ++i)
    for (std::size_t j = i + 1; j < target.size(); ++j) {
      std::vector<InventoryPlot> sample;
      for (const auto k : {i, j})
        sample.push_back({target[k].id, 1, DensityPair::single(target[k].aboveground_Mg_ha),
                          DensityPair::single(external.predictions[k].mean)});
      const auto v = stratified_inventory(frame, sample, .25).overall;
      direct += v.direct.closing.total;
      assisted += v.assisted->closing.total;
      totals << i + 1 << ',' << j + 1 << ',' << v.direct.closing.total << ',' << v.assisted->closing.total << ','
             << predicted << ',' << known << '\n';
    }
  if (std::abs(direct / 6 - known) > 1e-9 || std::abs(assisted / 6 - known) > 1e-9)
    throw std::runtime_error("finite sample expectations disagree");
}

void district() {
  using namespace geography::overlay;
  const Grid people(1, 1, {0, 0}, {1000, 0}, {0, 1000}, "local-m");
  const Grid flood(5, 5, {0, 0}, {200, 0}, {0, 200}, "local-m");
  const std::array population{1000.};
  const std::array depth{0., 0., .1, .3, .7, 0., 0., .2, .5, .9, 0., .1, .5,
                         .8, 1., .1, .5, .7, .6, .9, .3, .3, .4, .7, .8};
  auto hazard = table("depth.csv", "x,y,level");
  for (int j = 0; j < 25; ++j)
    hazard << 100 + 200 * (j % 5) << ',' << 100 + 200 * (j / 5) << ',' << depth[j] << '\n';
  const auto full = Plan(people, flood).exposure({population}, {depth}, .5);
  const auto share = full.exposed_population / full.known_population;
  auto log = table("district.csv", "edge,residents,exact,product");
  for (int x = -200; x <= 1000; x += 5) {
    const Region area({Polygon({{-1000, 0}, {x, 0}, {x + 200, 1000}, {-1000, 1000}})}, "local-m");
    const Plan plan(people, flood, area);
    const auto result = plan.exposure({population}, {depth}, .5);
    log << x << ',' << result.known_population.to_double() << ',' << result.exposed_population.to_double() << ','
        << (result.known_population * share).to_double() << '\n';
    if (result.assessed_population != result.known_population || result.exposed_population > full.exposed_population)
      throw std::runtime_error("inconsistent district overlay");
  }
}
} // namespace
int main() {
  try {
    forest();
    district();
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
