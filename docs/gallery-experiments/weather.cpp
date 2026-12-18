// Plates 34 and 35. The Melbourne reanalysis and the controlled drought
// experiment are independent. The latter uses only synthetic weather.
#include <climate/adjustment/adjustment.hpp>
#include <climate/drought/drought.hpp>
#include <climate/drought/evapotranspiration.hpp>
#include <climate/extremes/extremes.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {
namespace ex = climate::extremes;
namespace water = climate::drought;
using namespace std::chrono;

auto csv(const char* path, const char* labels) {
  std::ofstream out(path);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(15) << labels << '\n';
  return out;
}

void melbourne(const char* path) {
  std::ifstream in(path);
  std::vector<ex::Day> days;
  int y, m, d;
  double tx, tn, pr;
  while (in >> y >> m >> d >> tx >> tn >> pr)
    days.push_back({year{y} / m / d, tx, tn, pr});
  if (!in.eof() || days.size() != 6209 || days.front().date != 2009y / January / 1 ||
      days.back().date != 2025y / December / 31)
    throw std::runtime_error("expected complete Melbourne UTC series");
  const auto thresholds = ex::reference(days, 2009, 2018);
  const auto annual = ex::annual(days, thresholds);
  auto daily = csv("melbourne.csv", "day,tx,reference");
  std::size_t i = 0, count = 0;
  for (const auto& day : days)
    if (day.date.year() == 2025y) {
      const double limit = thresholds.tx90.at(i);
      count += day.tx > limit;
      daily << ++i << ',' << day.tx << ',' << limit << '\n';
    }
  if (i != 365 || std::abs(100. * count / i - annual.back().tx90p) > 1e-10)
    throw std::runtime_error("inconsistent hot-day count");
  auto rain = csv("extremes.csv", "year,rx1,rx5");
  for (const auto& row : annual) {
    if (!(row.rx5day >= row.rx1day)) throw std::runtime_error("missing or inconsistent rainfall maxima");
    rain << row.year << ',' << row.rx1day << ',' << row.rx5day << '\n';
  }
}

void demand() {
  // Forty synthetic reference years. Seasonal variation plus deterministic
  // interannual and monthly variability gives positive monthly totals.
  std::vector<water::Month> rain;
  for (int i = 0; i < 480; ++i) {
    const double month = 2 * std::numbers::pi * (i % 12) / 12;
    const double amount = (95. + 20 * std::cos(month)) * (1. + .45 * std::sin(i * 1.372) + .41 * std::cos(i * .151));
    rain.push_back({1961y / January + months{i}, amount});
  }
  const std::array target{115., 135., 105., 140., 60., 30., 30., 25., 60., 145., 120., 145.};
  std::vector<double> observed, historical, projected;
  std::vector<year_month_day> dates;
  for (auto t = sys_days{2001y / January / 1}; t < sys_days{2002y / January / 1}; t += days{1}) {
    const int day = int((t - sys_days{2001y / January / 1}).count()) + 1;
    const double mean = 16 + 11 * std::cos(2 * std::numbers::pi * (day - 200) / 365);
    dates.emplace_back(t);
    observed.push_back(mean);
    historical.push_back(mean + 1);
    projected.push_back(mean + 5);
  }
  const auto warm = climate::adjustment::temperature_qdm(observed, historical, projected);
  std::array<std::vector<water::Flux>, 2> flux;
  for (std::size_t i = 0; i < dates.size(); ++i) {
    const auto date = dates[i];
    const auto month = date.month();
    const double pr = target[unsigned(month) - 1] / unsigned((2001y / month / last).day());
    const auto sun = water::solar_day(date, 37.);
    for (int j : {0, 1}) {
      const double t = j ? warm[i] : observed[i];
      if (std::abs(t - observed[i] - 4 * j) > 1e-10) throw std::runtime_error("temperature change lost");
      const auto et = water::fao56({date, 37., 100., t + 6, t - 6, 90., 45., 2.2, 2., .60 * sun.extraterrestrial_mj_m2});
      if (et.atypical_longwave || et.limited_solar_ratio) throw std::runtime_error("radiation outside model");
      flux[j].push_back({date, pr, et.et0_mm});
    }
  }
  const auto cool = water::monthly_balance(flux[0]), hot = water::monthly_balance(flux[1]);
  for (const auto& row : cool)
    rain.push_back(row.rain);
  const auto spi = water::spi(rain, 3, 1961, 2000);
  auto drought = csv("balance.csv", "month,rain,spi,et0,et0_warm,balance,balance_warm");
  double normal = 0, warmer = 0;
  for (std::size_t i = 0; i < 12; ++i) {
    const auto value = spi.series[480 + i].spi;
    const auto& a = cool[i];
    const auto& b = hot[i];
    if (!std::isfinite(value) || std::abs(a.rain.precipitation_mm - target[i]) > 1e-8 ||
        a.rain.precipitation_mm != b.rain.precipitation_mm)
      throw std::runtime_error("inconsistent water balance");
    normal += a.balance_mm;
    warmer += b.balance_mm;
    drought << i + 1 << ',' << a.rain.precipitation_mm << ',' << value << ',' << a.et0_mm << ',' << b.et0_mm << ','
            << normal << ',' << warmer << '\n';
  }
}
} // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  melbourne(argv[1]);
  demand();
}
