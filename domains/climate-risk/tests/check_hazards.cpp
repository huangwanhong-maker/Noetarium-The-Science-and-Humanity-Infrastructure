#include <climate_risk/hazards.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace climate_risk::hazards;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}
void quantiles(Suite& s) {
  for (double xi : {-.28, -1e-11, 0., 1e-11, .28}) {
    const AnnualMax m{70, 12, xi};
    for (double t : {1.01, 2., 100., 1e6}) {
      s.check("annual exceedance at return level", m.exceedance(m.level(t)) * t - 1, 1e-10);
    }
    const double x = 90, h = .00001;
    s.check("survival derivative", (m.exceedance(x - h) - m.exceedance(x + h)) / (2 * h) - std::exp(m.log_density(x)),
            2e-10);
    std::vector<double> sample;
    for (int i = 0; i < 20000; ++i)
      sample.push_back(m.level(20000. / (i + .5)));
    const auto q = l_moments(sample);
    s.check("L-moment shape", q.shape - xi, .001);
    s.check("L-moment scale", q.scale - m.scale, .015);
    s.check("L-moment location", q.location - m.location, .005);
  }
  s.check("bounded tail", AnnualMax{0, 2, -.25}.exceedance(9), 0);
  s.check("lower endpoint", AnnualMax{0, 2, .25}.exceedance(-8) - 1, 0);
  s.require("invalid scale", rejects([] { AnnualMax{0, -1, 0}.exceedance(2); }));
  s.require("invalid return period", rejects([] { AnnualMax{0, 2, 0}.level(1); }));
  s.require("tied L-moments", rejects([] { l_moments({10, 10, 10, 10}); }));
}

void horizon(Suite& s) {
  const AnnualMax base{20, 3, 0};
  std::vector<AnnualMax> years(30, base);
  const double level = base.level(100);
  const auto r = risk(years, level);
  s.check("expected exceedances", r.expected_exceedances - .30, 1e-13);
  s.check("independent 30-year exceedance", r.any_exceedance - 1 + std::pow(.99, 30), 1e-13);
  s.check("constant design life", design_level(years, r.any_exceedance) - level, 1e-12);
  for (std::size_t i = 0; i < years.size(); ++i)
    years[i] = Trend{base, 0, .1, .002}(double(i));
  const double d = design_level(years, .05);
  s.require("higher level for increasing hazard", d > design_level(std::vector<AnnualMax>(30, base), .05));
  s.check("nonstationary design inversion", risk(years, d).any_exceedance - .05, 1e-14);
  s.check("rare design inversion", risk(years, design_level(years, 1e-12)).any_exceedance / 1e-12 - 1, 1e-12);
  std::reverse(years.begin(), years.end());
  s.check("order invariant with independence", design_level(years, .05) - d, 2e-13);
  s.require("zero years", rejects([] { design_level({}, .05); }));
}

void estimation(Suite& s) {
  std::vector<Peak> data;
  for (int i = 0; i < 120; ++i) {
    const double x = (i % 10 - 4.5) / 3, p = ((i * 47) % 121 + .5) / 121;
    data.push_back({x, AnnualMax{50 + 3 * x, 8 * std::exp(.07 * x), .12}.level(1 / (1 - p))});
  }
  const auto q = fit(data, {true, true, {}});
  const auto m = q.model(0);
  s.check("SciPy GEV intercept", m.location - 49.922332811657554, 2e-5);
  s.check("SciPy GEV scale", m.scale - 7.885804951689003, 2e-5);
  s.check("SciPy GEV shape", m.shape - .13485338184223544, 2e-6);
  s.check("SciPy location slope", q.model.location_slope - 3.1345230450337054, 2e-5);
  s.check("SciPy log scale slope", q.model.log_scale_slope - .025331134864159232, 2e-6);
  s.check("SciPy log likelihood", q.log_likelihood + 446.4878350650344, 1e-9);
  s.require("interior estimate", !q.shape_boundary && q.parameters == 5);
  const auto g = fit(data, {false, false, 0.});
  s.check("Gumbel location", g.model.baseline.location - 50.27651991744928, 1e-6);
  s.check("Gumbel scale", g.model.baseline.scale - 8.989632307560557, 1e-6);
  s.require("covariate supported by AIC in this example", g.aic() > q.aic());
  const auto b = bootstrap_level(data, {true, false, .12}, 1., 100., 16, 297);
  const auto b2 = bootstrap_level(data, {true, false, .12}, 1., 100., 16, 297);
  s.require("deterministic conditional bootstrap",
            b.levels == b2.levels && b.levels.size() == 16 && b.boundary_count == 0);
  const auto pair = std::minmax_element(b.levels.begin(), b.levels.end());
  s.require("uncertainty in both directions", *pair.first < b.estimate && *pair.second > b.estimate);
  for (auto& row : data)
    row.covariate = 3;
  s.require("unidentifiable slope", rejects([&] { fit(data); }));
  data[0].maximum = std::numeric_limits<double>::quiet_NaN();
  s.require("reject missing maxima", rejects([&] { fit(data, {false, false, 0.}); }));
}
} // namespace
int main() {
  Suite s;
  quantiles(s);
  horizon(s);
  estimation(s);
  return s.done();
}
