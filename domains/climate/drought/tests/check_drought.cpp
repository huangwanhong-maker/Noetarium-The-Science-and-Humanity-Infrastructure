#include <climate/drought/drought.hpp>
#include <climate/drought/evapotranspiration.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace climate::drought;
using namespace std::chrono;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

void gamma_checks(Suite& s) {
  std::array totals{0., 0., 4., 19., 30., 22., 18., 60., 51., 21., 45., 31., 92., missing};
  auto fit1 = fit(totals, 10);
  s.require("positive and zero sample counts",
            fit1.positive == 11 && fit1.samples == 13 && fit1.status == FitStatus::fitted);
  s.check("Scipy gamma shape", fit1.shape - 2.1239656404501566, 2e-12);
  s.check("Scipy gamma scale", fit1.scale - 16.821021982116733, 1e-11);
  s.check("zero atom", fit1.zero_mass - 2. / 13, 1e-15);
  s.check("SPI at zero", standardized(fit1, 0) + 1.4260768722728474, 1e-12);
  s.check("SPI at 15 mm", standardized(fit1, 15) + .47259353530721815, 1e-12);
  s.check("SPI at 40 mm", standardized(fit1, 40) - .5455706475210396, 1e-12);
  s.check("SPI at 80 mm", standardized(fit1, 80) - 1.652294477085063, 1e-12);
  s.require("upper endpoint option", standardized(fit1, 0, ZeroRule::upper) > standardized(fit1, 0));
  s.require("probability floor keeps extreme finite",
            std::isfinite(standardized(fit1, 1.e6)) && standardized(fit1, 1.e6) > 7.);
  for (double& v : totals)
    v *= .001;
  const auto scaled = fit(totals, 10);
  s.check("precipitation unit invariance", standardized(scaled, .04) - standardized(fit1, 40), 1e-12);
  s.require("insufficient baseline", fit(totals).status == FitStatus::insufficient);
  s.require("unidentified positive shape", fit(std::array{0., 0., 5.}, 3).status == FitStatus::insufficient);
  s.require("constant baseline", fit(std::array{3., 3., 3.}, 2).status == FitStatus::degenerate);
  s.require("invalid minimum", rejects([&] { fit(totals, 1); }));
  s.require("invalid floor", rejects([&] { standardized(fit1, 2., ZeroRule::midpoint, 0); }));
  s.require("negative total", rejects([&] { standardized(fit1, -1.); }));
}

void seasons(Suite& s) {
  std::vector<Month> input;
  for (int i = 0; i < 42 * 12; ++i)
    input.push_back({1980y / January + months{i}, double((i * 17 + (i / 12) * (i / 12)) % 59)});
  const auto record = spi(input, 3, 1980, 2019);
  s.require("season-specific reference counts",
            record.fits[0].samples == 39 && record.fits[1].samples == 39 && record.fits[2].samples == 40);
  s.require("incomplete leading accumulation", std::isnan(record.series[0].spi) && std::isnan(record.series[1].total));
  const auto check = [&](int m, double total, double shape, double scale, double index) {
    const auto& g = record.fits[m - 1];
    const auto& p = record.series[41 * 12 + m - 1];
    s.check("three-month total", p.total - total, 1e-10);
    s.check("SciPy shape", g.shape - shape, 1e-11);
    s.check("SciPy scale", g.scale - scale, 1e-11);
    s.check("SciPy seasonal SPI", p.spi - index, 1e-11);
  };
  check(1, 68., 11.607850456324337, 8.338742143437486, -1.0354738858663086);
  check(2, 82., 10.214911581042108, 8.660039566638497, -.13422103057711884);
  check(4, 88., 15.595581891928987, 5.429422293234274, .23735109322768316);
  check(12, 83., 22.813872226730698, 4.074275470478518, -.4602718931006282);
  const auto before = record.series[478].spi;
  input.back().precipitation_mm = 10000;
  s.check("future data cannot alter calibration", spi(input, 3, 1980, 2019).series[478].spi - before, 1e-15);
  input.erase(input.begin() + 490);
  const auto with_gap = spi(input, 3, 1980, 2019);
  s.require("one omitted month masks three windows",
            with_gap.series.size() == record.series.size() && std::isfinite(with_gap.series[489].spi) &&
                std::isnan(with_gap.series[490].total) && std::isnan(with_gap.series[491].spi) &&
                std::isnan(with_gap.series[492].spi) && std::isfinite(with_gap.series[493].spi));
  s.require("zero scale", rejects([&] { spi(input, 0, 1980, 2019); }));
  s.require("oversize scale", rejects([&] { spi(input, 505, 1980, 2019); }));
  input[1].date = input[0].date;
  s.require("duplicate month", rejects([&] { spi(input, 3, 1980, 2019); }));
}

void runs(Suite& s) {
  std::vector<Point> series;
  int i = 0;
  for (double x : {-.2, -1., 0., -.4, 0., -.7, -1.5, -.2, missing, -1.25, .4, -1.4})
    series.push_back({1980y / January + months{i++}, 0, x});
  const auto e = events(series);
  s.require("threshold crossings only", e.size() == 4);
  s.require("first event censored", e.at(0).left_censored && !e.at(0).right_censored && e.at(0).duration == 2);
  s.require("peak time", e.at(1).peak == 1980y / July && e.at(1).minimum == -1.5);
  s.check("cumulative severity", e.at(1).severity - 2.4, 1e-15);
  s.require("missing month censors both sides", e.at(1).right_censored && e.at(2).left_censored);
  s.require("right censoring", e.at(3).right_censored && e.at(3).last == 1980y / December);
  series.erase(series.begin() + 2);
  s.require("nonconsecutive dates", rejects([&] { events(series); }));
}

void reference_grass(Suite& s) {
  const auto south = solar_day(2001y / September / 3, -20.);
  s.check("FAO example 8 extraterrestrial flux", south.extraterrestrial_mj_m2 - 32.2, .06);
  const auto sun = solar_day(2001y / July / 6, 50.8);
  s.check("FAO example 18 extraterrestrial flux", sun.extraterrestrial_mj_m2 - 41.09, .03);
  s.check("FAO daylight duration", sun.daylight_hours - 16.1, .05);
  const double incoming = solar_from_sunshine(sun, 9.25);
  s.check("Angstrom sunshine", incoming - 22.07, .06);
  DailyWeather weather{2001y / July / 6, 50.8, 100., 21.5, 12.3, 84., 63., 10. / 3.6, 10., incoming};
  const auto et = fao56(weather);
  s.check("FAO wind at two metres", et.wind_2m_ms - 2.078, .001);
  s.check("FAO atmospheric pressure", et.pressure_kpa - 100.1, .06);
  s.check("FAO atmospheric vapour", et.actual_vapour_kpa - 1.409, .001);
  s.check("FAO vapour pressure deficit", et.vpd_kpa - .589, .001);
  s.check("FAO net longwave", et.longwave_mj_m2 - 3.71, .025);
  s.check("FAO net shortwave", et.shortwave_mj_m2 - 17., .05);
  s.check("FAO net radiation", et.net_mj_m2 - 13.28, .05);
  s.check("FAO radiative part", et.radiative_mm - 2.81, .02);
  s.check("FAO aerodynamic part", et.aerodynamic_mm - 1.07, .02);
  s.check("FAO grass reference daily ET0", et.et0_mm - 3.88, .02);
  s.require("suitable radiation ratios", !et.atypical_longwave && !et.limited_solar_ratio);
  weather.solar_mj_m2 = 40.;
  s.require("solar ratio capped", fao56(weather).limited_solar_ratio);
  weather.solar_mj_m2 = 0;
  s.require("atypical cloud factor reported", fao56(weather).atypical_longwave);
  weather.solar_mj_m2 = incoming;
  weather.wind_ms = 0.;
  s.check("calm surface", fao56(weather).aerodynamic_mm, 0);
  weather.wind_ms = 1.;
  weather.rh_max_pct = weather.rh_min_pct = 100.;
  s.check("saturated air", fao56(weather).vpd_kpa, 1e-12);
  weather.latitude_deg = -90.;
  s.require("polar night guarded", rejects([&] { fao56(weather); }));
  s.check("polar day", solar_day(weather.date, 90.).daylight_hours - 24., 1e-12);
  s.require("excess sunshine", rejects([&] { solar_from_sunshine(sun, 18.); }));
  weather.latitude_deg = 50.;
  weather.rh_min_pct = 101.;
  s.require("humidity outside bounds", rejects([&] { fao56(weather); }));
}
void balances(Suite& s) {
  std::vector<Flux> weather;
  for (int d = 1; d <= 29; ++d)
    weather.push_back({2000y / February / d, 2., 3.});
  weather.push_back({2000y / April / 1, 4., 1.});
  const auto valid = monthly_balance(weather);
  s.require("leap February flux", valid.at(0).rain.precipitation_mm == 58 && valid[0].et0_mm == 87);
  s.check("signed climatic deficit", valid[0].balance_mm + 29, 1e-13);
  s.require("omitted month", valid.at(1).rain_days == 0 && std::isnan(valid[1].balance_mm));
  s.require("partial endpoint", valid.at(2).rain_days == 1 && std::isnan(valid[2].rain.precipitation_mm));
  weather[0].et0_mm = missing;
  const auto partial = monthly_balance(weather);
  s.require("missing demand preserves rainfall",
            partial[0].rain.precipitation_mm == 58 && partial[0].et0_days == 28 && std::isnan(partial[0].balance_mm));
  weather[0].date = weather[1].date;
  s.require("duplicate flux dates", rejects([&] { monthly_balance(weather); }));
}
} // namespace

int main() {
  Suite s;
  gamma_checks(s);
  seasons(s);
  runs(s);
  reference_grass(s);
  balances(s);
  return s.done();
}
