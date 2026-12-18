#include "common.hpp"
#include <oceanography/reef_heat/transfer.hpp>

namespace {
void thresholds(Suite& s) {
  std::vector<int> dates;
  std::vector<double> x;
  for (int j = 0; j < 43; ++j) {
    dates.push_back(j + (j >= 19 ? 20 : 0));
    x.push_back(30. + ((j * j * 17) % 39 - 18) / 10.);
  }
  for (std::size_t n : {1u, 4u, 7u, 12u, 24u})
    for (double target : {.1, 1., 2., 3.1, 8.}) {
      auto a = sensitivity(dates, x, 30, target, n);
      auto b = sensitivity(dates, x, 30 - a.shift - 1e-9, target, n);
      auto c = sensitivity(dates, x, 30 - a.shift + 1e-9, target, n);
      auto top = [](auto& v) { return std::ranges::max_element(v.doses, {}, &Heat::weeks)->weeks; };
      s.require("smallest shift brackets jump", top(b) >= target && top(c) < target);
      s.require("attaining end day",
                std::ranges::any_of(b.doses, [&](auto p) { return p.day == a.first && p.weeks >= target; }));
    }
  auto y = sensitivity(dates, x, 30, 4, 19);
  s.require("no gap bridging", y.doses.size() == 7 && y.doses[0].day == 18 && y.doses[1].day == 57);
  rejects<std::domain_error>(s, "no windows", [&] { sensitivity(dates, x, 30, 1, 25); });
  std::vector<double> warm(7, 31);
  std::vector<int> week{0, 1, 2, 3, 4, 5, 6};
  auto hit = sensitivity(week, warm, 30, .5, 7);
  s.check("trigger discontinuity", hit.shift, 1e-12);
  s.check("one week at exactly one degree", hit.doses[0].weeks - 1., 1e-12);
  // An exact decimal gate can fall between floating-point values.
  // Use the centidegree path for observations published at that precision.
  const auto exact = stress(std::vector<Range>(7, {3201, 3201}), {3101, 3101}, {7});
  s.require("decimal measurements at the exact gate", exact[0].published.low == 100);
  auto decimal = sensitivity(week, std::vector<double>(7, 32.01), 31.01, .5, 7);
  const double represented = 32.01 - 31.01;
  s.require("continuous gate uses the represented anomaly",
            decimal.doses[0].weeks == (represented >= 1 ? represented : 0.));
  warm.assign(7, std::nextafter(31., 30.));
  const auto below = sensitivity(week, warm, 30., .5, 7);
  s.require("one floating-point step below gate", below.doses[0].weeks == 0 && below.shift > 0);
  rejects(s, "invalid target", [&] { sensitivity(week, warm, 30, 0, 7); });
  rejects(s, "negative gate", [&] { sensitivity(week, warm, 30, 4, 7, -1); });
  week.back() = 5;
  rejects(s, "duplicate dates", [&] { sensitivity(week, warm, 30); });
}
} // namespace
int main() {
  Suite s;
  thresholds(s);
  std::vector<Pair> p;
  for (int j = -3; j <= 3; ++j)
    p.push_back({j, 29. + j, 29.5 + 1.3 * j});
  auto m = fit(p, 1);
  s.check("temperature bias", m.offset - .5, 1e-12);
  s.check("slope", m.slope - 1.3, 1e-12);
  s.check("mean variance", m.mean_variance(28.5), 1e-22);
  auto v = compare(p, m, 2);
  s.check("exact forecast", v.linear_rmse, 1e-12);
  s.check("shift only", v.shifted_rmse - .6, 1e-12);
  s.check("paired change", v.change + .36, 1e-12);
  std::vector<Pair> records{{0, 29, 30}, {1, 29, 28}, {6, 31, 32}, {7, 31, 30}};
  auto u = fit(records, 1);
  s.check("lag zero", fit(records, 0).offset_variance - .5, 1e-12);
  s.check("one day pairs", u.offset_variance - .25, 1e-12);
  s.check("symmetric covariance", u.covariance, 1e-12);
  s.check("influence variance", u.mean_variance(30.5) - .3125, 1e-12);
  for (auto& r : records)
    r.day *= 2;
  s.check("not adjacent in time", fit(records, 1).offset_variance - .5, 1e-12);
  for (auto& r : records)
    r.surface = 20.;
  rejects<std::domain_error>(s, "constant surface", [&] { fit(records, 2); });
  p.back().day = 0;
  rejects(s, "unordered series", [&] { fit(p, 1); });
  rejects(s, "forecast order", [&] { compare(p, m, 2); });
  rejects(s, "nonfinite uncertainty input", [&] { u.mean_variance(std::numeric_limits<double>::quiet_NaN()); });
  const std::array extreme{Pair{0, 1, 3}, Pair{1, 2, 3}};
  const Calibration steep{0., 0., 1e90, 0., 0., 0.};
  const auto scaled = compare(extreme, steep, 0);
  s.check("finite SE when unscaled loss squares overflow", scaled.se / 1e180 - 1.5, 1e-12);
  rejects<std::overflow_error>(s, "unrepresentable loss", [&] { compare(extreme, {0., 0., 1e200, 0., 0., 0.}, 0); });
  p.back().surface = std::numeric_limits<double>::infinity();
  rejects(s, "nonfinite temperature", [&] { fit(p, 1); });
  rejects(s, "unusable comparison", [&] { compare({}, m, 1); });
  return s.done();
}
