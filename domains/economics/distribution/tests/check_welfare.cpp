#include "common.hpp"

#include <algorithm>
#include <array>
#include <random>

namespace {
void levels(Suite& s) {
  const auto data = sample();
  s.require("real amount per equivalent unit", data.welfare() == std::vector<double>{2, 4, 5, 6, 8, 10, 12, 20});
  s.require("households expanded to people", data.person_weight() == std::vector<double>{2, 2, 3, 4, 4, 4, 4, 3});
  const auto p = profile(data);
  s.check("people", p.people - 26, 0);
  s.check("population mean", p.mean - 231. / 26, 1e-13);
  s.check("weighted median", p.median - 8, 0);
  s.check("weighted Gini", p.gini - .2988677988678, 1e-13);
  s.check("fractional bottom 40 share", p.bottom40_share - 47.4 / 231, 1e-13);
  s.check("top decile fractional row", p.top10_share - 52. / 231, 1e-13);
  s.require("positive inequality indices", p.theil_t > 0 && p.mean_log_deviation > 0);
  const auto poor = poverty(data, 6);
  s.check("strict threshold", poor.poor - 7, 1e-13);
  s.check("headcount", poor.headcount - 7. / 26, 1e-13);
  s.check("gap", poor.gap - 2.5 / 26, 1e-13);
  s.check("severity", poor.severity - .0459401709402, 1e-13);
  const auto groups = poverty_groups(data, std::array{-8, -8, 1000000, 1000000, 1000000, -8, -8, -8}, 6);
  s.check("sparse group IDs", groups.at(-8).rate - 4. / 15, 1e-13);
  s.check("weighted group identity", groups.at(-8).contribution + groups.at(1000000).contribution - poor.headcount, 1e-13);
  s.check("local profile", profile(data, local).mean - 92. / 12, 1e-13);
  s.require("domain count", poverty(data, 6, local).people == 12);
  auto signed_rows = data.rows();
  signed_rows[0].amount = -400;
  auto debt = profile(Survey(signed_rows, data.design()));
  s.require("signed net worth", debt.negative_share > 0 && debt.bottom40_share < 0 && debt.gini > 1 &&
                                    std::isnan(debt.theil_t) && std::isnan(debt.mean_log_deviation));
  signed_rows[0].amount = -4000;
  auto deficit = Survey(signed_rows, data.design());
  s.require("negative total",
            profile(deficit).mean < 0 && std::isnan(profile(deficit).gini) && !welfare_estimates(deficit, 6).gini);
  signed_rows[0].amount = 0;
  auto zero = Survey(signed_rows, data.design());
  s.require("zeros permitted in Theil T", profile(zero).zero_share > 0 && std::isfinite(profile(zero).theil_t) &&
                                              std::isnan(profile(zero).mean_log_deviation));
  s.require("no hidden floor", rejects([&] { prosperity_gap(zero, 30); }));
}

void errors(Suite& s) {
  const auto data = sample();
  // Independent clustered finite differences in reference.py.
  const auto r = welfare_estimates(data, 6);
  s.check("mean SE", r.mean.se - 1.2207550626904, 1e-9);
  s.check("Gini SE", r.gini->se - .0583061980382, 1e-9);
  s.check("headcount SE", r.headcount.se - .0606553974416, 1e-9);
  s.check("gap SE", r.gap.se - .0596286435258, 1e-9);
  s.check("severity SE", r.severity.se - .0388446264171, 1e-9);
  s.check("mean recentered influence function", r.gini->value - profile(data).gini, 1e-13);
  s.check("survey degrees of freedom", r.headcount.df - 2, 0);
  const auto local_result = welfare_estimates(data, 6, local);
  s.check("domain mean SE", local_result.mean.se - 1.644294287463, 1e-9);
  s.check("domain Gini SE", local_result.gini->se - .0809797825029, 1e-9);
  s.check("retain empty domain PSU", local_result.headcount.se - .1924500897311, 1e-9);
  const auto prosperity = prosperity_gap(data, 30);
  s.check("mean reference factor", prosperity.value - 4.7884615384615, 1e-12);
  s.check("reference factor SE", prosperity.se - .7419126665921, 1e-9);
  auto d = data.design();
  for (auto& w : d.weight)
    w *= 2;
  const Survey scaled(data.rows(), d);
  s.check("weight rescaling", welfare_estimates(scaled, 6).gini->se - r.gini->se, 1e-13);
  std::fill(d.fraction.begin(), d.fraction.end(), 1.);
  s.check("census SE", welfare_estimates(Survey(data.rows(), d), 6).mean.se, 0);

  std::mt19937 gen(721);
  double max_error = 0;
  for (int rep = 0; rep < 100; ++rep) {
    auto rows = data.rows();
    for (auto& item : rows)
      item.amount = 1 + gen() % 100;
    const Survey result(rows, data.design());
    const auto& w = result.person_weight();
    const auto& x = result.welfare();
    double distances = 0;
    for (std::size_t i = 0; i < rows.size(); ++i)
      for (std::size_t j = 0; j < rows.size(); ++j)
        distances += w[i] * w[j] * std::abs(x[i] - x[j]);
    const auto stats = welfare_estimates(result, 6);
    const double checked = distances / (2 * 26 * 26 * stats.mean.value);
    max_error = std::max(max_error, std::abs(checked - stats.gini->value));
  }
  s.check("quadratic pairwise Gini identity", max_error, 1e-12);
}

void invalid(Suite& s) {
  const auto data = sample();
  auto rows = data.rows();
  auto design = data.design();
  const auto bad = [&] { return rejects([&] { Survey invalid(rows, design); }); };
  rows[1].id = rows[0].id;
  s.require("duplicate household", bad());
  rows = data.rows();
  rows[0].members = 0;
  s.require("nonempty household", bad());
  rows = data.rows();
  rows[0].amount = NAN;
  s.require("invalid amount", bad());
  rows = data.rows();
  rows[0].price_index = 0;
  s.require("invalid deflator", bad());
  rows = data.rows();
  rows[0].equivalent_units = -1;
  s.require("invalid scale", bad());
  rows = data.rows();
  design.weight.pop_back();
  s.require("weight shape", bad());
  design = data.design();
  design.psu.pop_back();
  s.require("PSU shape", bad());
  design = data.design();
  design.weight[0] = 0;
  s.require("positive weight", bad());
  design = data.design();
  design.fraction[0] = .1;
  s.require("consistent FPC", bad());
  design = data.design();
  design.fraction[0] = -1;
  s.require("invalid FPC", bad());
  design = data.design();
  std::fill(design.psu.begin(), design.psu.end(), 1);
  s.require("singleton strata", rejects([&] { welfare_estimates(Survey(rows, design), 6); }));
  s.require("domain shape", rejects([&] { profile(data, std::array{1, 0}); }));
  s.require("empty domain", rejects([&] { profile(data, std::array<int, 8>{}); }));
  auto mask = local;
  mask[0] = 2;
  s.require("nonbinary mask", rejects([&] { poverty(data, 6, mask); }));
  s.require("invalid line", rejects([&] { poverty(data, NAN); }));
  s.require("invalid confidence", rejects([&] { welfare_estimates(data, 6, {}, 1); }));
  s.require("group shape", rejects([&] { poverty_groups(data, std::array{1}, 6); }));
}
} // namespace
int main() {
  Suite s;
  levels(s);
  errors(s);
  invalid(s);
  return s.done();
}
