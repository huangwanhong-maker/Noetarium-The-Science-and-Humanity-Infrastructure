#include <climate/adjustment/adjustment.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace climate::adjustment;
using calx::verification::Suite;
using Vec = std::vector<double>;
constexpr auto nan_value = std::numeric_limits<double>::quiet_NaN();

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

void same(Suite& s, const Vec& actual, const Vec& expected) {
  s.require("same length", actual.size() == expected.size());
  for (std::size_t i = 0; i < std::min(actual.size(), expected.size()); ++i) {
    if (std::isnan(expected[i]))
      s.require("same mask", std::isnan(actual[i]));
    else
      s.check("transferred quantile", actual[i] - expected[i], 1e-11);
  }
}

void temperature(Suite& s) {
  const Vec obs{1, 3, 12, 14, 24}, hist{-2, 7, 10, 29}, future{20, 7, 18, 25, 0, 7, 8, 34};
  same(s, temperature_qdm(obs, hist, future),
       {21, 5 + 13. / 14, 21 + 3. / 7, 22 + 3. / 7, 3, 5 + 13. / 14, 9 + 4. / 7, 29});
  same(s, temperature_qm(obs, hist, future), {17 + 13. / 19, 6, 16 + 16. / 57, 21 + 11. / 57, 1 + 16. / 27, 6, 10, 24});
  const Vec measured{1, 2, 3, 5, 7}, simulated{4, 6, 8, 10, 12}, warmer{15, 13, 11, 9, 7};
  same(s, temperature_qdm(measured, simulated, warmer), {10, 8, 6, 5, 4});
  same(s, temperature_qdm(simulated, simulated, future), future);
  same(s, temperature_qdm(measured, simulated, simulated), measured);
  same(s, temperature_qdm(Vec{1, 2, nan_value}, Vec{5, 6}, Vec{10, nan_value, 12}), {6, nan_value, 8});
  same(s, temperature_qdm(Vec{30}, Vec{25}, Vec{25}), {30});
  s.require("classical tail saturates", temperature_qm(measured, simulated, warmer)[0] == 7);
  s.require("missing period rejected", rejects([&] { temperature_qdm(Vec{nan_value}, hist, future); }));
  s.require("infinity rejected",
            rejects([&] { temperature_qm(obs, hist, Vec{std::numeric_limits<double>::infinity()}); }));
}

void rain(Suite& s) {
  const Vec obs{0, 1.2, 4, 8, 3, 5, 15, 0}, hist{0, 1.1, 6, 3, 2, 12, .4, 0}, future{3, 0, 0, 2, .25, 14, .6, 4};
  const auto q = precipitation_qdm(obs, hist, future);
  same(s, q.values, {5.25, 0, 0, 4.46875, 0, 17.5, 24. / 11, 7 + 41. / 48});
  s.require("occurrence bias transfers independently",
            q.projected_wet == 4 && q.adjusted_wet == 5 && q.target_frequency == .625);
  s.require("no clipping or ties", !q.frequency_clipped && !q.boundary_tie && q.rank_crossings == 0 && q.floor_hits == 0);
  same(s, precipitation_qdm(obs, obs, future).values, {3, 0, 0, 2, 0, 14, 0, 4});
  same(s, precipitation_qdm(Vec{2, 4, 8}, Vec{3, 6, 9}, Vec{12, 6, 18}).values, {8, 4, 16});
  const Vec dry{0, 0, 0};
  same(s, precipitation_qdm(dry, dry, dry).values, dry);
  const Vec rainy{2, 2, 2};
  const auto fewer = precipitation_qdm(dry, rainy, dry);
  s.require("frequency clipped below", fewer.frequency_clipped && fewer.adjusted_wet == 0);
  const auto more = precipitation_qdm(rainy, Vec{0, 0, 2}, rainy);
  s.require("frequency clipped above", more.frequency_clipped && more.adjusted_wet == 3);
  const auto half = precipitation_qdm(Vec{2, 3}, Vec{0, 2, 3, 4, 5, 6}, Vec{2, 0, 0, 0, 0, 0, 0, 0, 0});
  s.require("half-day tie rounds up", half.adjusted_wet == 3);
  const auto floor = precipitation_qdm(Vec{1, 1, 1}, Vec{10, 10, 10}, Vec{1, 1, 1});
  s.require("wet-day floor", floor.floor_hits == 3 && floor.values[0] == 1);
  const auto crosses = precipitation_qdm(Vec{2, 2}, Vec{1, 100}, Vec{2, 100});
  s.require("crossing diagnostic", crosses.rank_crossings == 1 && crosses.values[0] == 4 && crosses.values[1] == 2);
  const auto tie = precipitation_qdm(Vec{0, 3, 5}, Vec{0, 0, 4}, Vec{0, 0, nan_value, 8}, 1., Vec{2, 1, 0, 0});
  s.require("tie selection and missingness", tie.boundary_tie && tie.valid == 3 && tie.adjusted_wet == 2);
  same(s, tie.values, {6, 0, nan_value, 10});
  s.require("unknown conditional law", rejects([&] { precipitation_qdm(rainy, dry, rainy); }));
  s.require("negative rainfall", rejects([&] { precipitation_qdm(Vec{-1}, rainy, rainy); }));
  s.require("positive threshold", rejects([&] { precipitation_qdm(obs, hist, future, 0); }));
  s.require("missing tie labels", rejects([&] { precipitation_qdm(obs, hist, future, 1., Vec{0}); }));
}

void seasonal(Suite& s) {
  const std::array<unsigned, 4> groups{7, 1, 7, 1};
  const Vec obs{18, 2, 25, 4}, hist{20, 0, 27, 2}, future{22, 3, nan_value, 5};
  const auto output = by_month({obs, groups}, {hist, groups}, {future, groups}, temperature_qdm);
  same(s, output, {20, 5, nan_value, 7});
  const std::array<unsigned, 4> feb{2, 2, 2, 2};
  s.require("do not pool across missing month",
            rejects([&] { by_month({obs, feb}, {hist, groups}, {future, groups}, temperature_qdm); }));
  const std::array<unsigned, 4> invalid{0, 1, 2, 3};
  s.require("invalid month",
            rejects([&] { by_month({obs, invalid}, {hist, groups}, {future, groups}, temperature_qdm); }));
  s.require("invalid output shape", rejects([&] {
              by_month({obs, groups}, {hist, groups}, {future, groups}, [](auto, auto, auto) { return Vec{}; });
            }));
}
} // namespace

int main() {
  Suite s;
  temperature(s);
  rain(s);
  seasonal(s);
  return s.done();
}
