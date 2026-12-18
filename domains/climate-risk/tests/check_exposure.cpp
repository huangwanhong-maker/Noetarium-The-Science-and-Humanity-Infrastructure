#include <climate_risk/freetown.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
using namespace climate_risk::exposure;
using calx::verification::Suite;
using climate_risk::hazards::AnnualMax;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}
void events(Suite& s) {
  const std::array losses{Loss{0, 11, 12}, Loss{0, 12, 9}, Loss{2, 11, 17}, Loss{0, 11, 6}};
  const auto a = catalogue(4, losses, {5, 11, 14});
  s.require("group before deductibles", a.events == 3 && a.recovered[0] == 14 && a.retained[0] == 13);
  s.require("event IDs local to each year", a.largest[2] == 17 && a.retained[2] == 6);
  s.require("years with zero damage", a.aggregate[1] == 0 && a.aggregate[3] == 0);
  s.check("annual average", a.mean() - 11, 0);
  s.check("one in four aggregate", a.annual_curve({4})[0] - 27, 0);
  s.check("one in four occurrence", a.occurrence_curve({4})[0] - 18, 0);
  s.check("fractional tail", expected_shortfall(a.aggregate, .375) - (27 + 17 * .5) / 1.5, 1e-13);
  s.check("atom split at tied losses", expected_shortfall({9, 6, 6, 3, 0}, .5) - 7.2, 1e-14);
  s.check("rarest tail", expected_shortfall(a.aggregate, .01) - 27, 1e-13);
  s.require("invalid duration", rejects([&] { catalogue(2, losses); }));
  s.require("negative limit", rejects([&] { catalogue(3, losses, {0, -1, 0}); }));
  s.require("invalid tail", rejects([&] { expected_shortfall(a.largest, 0); }));
  std::istringstream data(
      "areacode,event_id,period_no,occ_year,occ_month,occ_day,loss\r\nFreetown,94,10000,10000,1,1,3.14\r\n");
  const auto row = freetown_plt(data).front();
  s.require("last year with CRLF", row.event == 94 && row.period == 9999 && row.amount == 3.14);
  s.require("reject another loss table", rejects([] {
              std::istringstream f("areacode,loss\n");
              freetown_plt(f);
            }));
  s.require("reject missing period", rejects([] {
              std::istringstream f("areacode,event_id,period_no,occ_year,occ_month,occ_day,loss\nA,1,,4,1,1,0\n");
              freetown_plt(f);
            }));
}

void curves(Suite& s) {
  const Response damage({{0, 0}, {1, .2}, {3, .8}, {4, 1}});
  const Response days({{.5, 0}, {1, 2}, {2, 21}});
  s.check("between knots", damage(1.5) - .35, 1e-14);
  s.check("bounded beyond knots", damage(16) - 1, 0);
  s.require("reject unsorted curve", rejects([] { Response d({{1, 0}, {1, 1}}); }));
  // xi=-1 gives a reversed exponential with upper endpoint 1.
  const AnnualMax h{0, 1, -1};
  const Response linear({{0, 0}, {1, 1}});
  s.check("analytic clipped mean", linear.expected(h) - std::exp(-1.), 1e-13);
  s.check("shift above physical maximum", linear.expected(h, 1.), 0);
  s.check("constant response", Response({{0, 5}}).expected(h) - 5, 0);
  const AnnualMax flood{1.6, .4, .21};
  const std::array groups{Group{50, 6, 0, damage, days}, Group{100, 5, .6, damage, days}};
  const auto r = impacts(flood, groups);
  const auto improved = impacts(flood, groups, .3);
  s.require("elevation reduces interruption", r.group_days[0] > r.group_days[1]);
  s.require("risk reduction in both units", improved.direct_loss < r.direct_loss && improved.person_days < r.person_days);
  s.check("population weighting", r.person_days - 6 * r.group_days[0] - 5 * r.group_days[1], 2e-13);
  double loss = 0, interruption = 0;
  constexpr int n = 1000000;
  for (int i = 0; i < n; ++i) {
    const double x = flood.level(n / (i + .5));
    for (const auto& g : groups) {
      loss += g.assets * g.damage_fraction(x - g.datum);
      interruption += g.people * g.interruption_days(x - g.datum);
    }
  }
  s.check("direct quantile integration of damage", r.direct_loss - loss / n, 1e-6);
  s.check("direct quantile integration of service", r.person_days - interruption / n, 1e-6);
}

#ifdef SCIENCE_DATA
void observed(Suite& s) {
  const char* cache = std::getenv("SCIENCE_CACHE");
  const auto root = std::filesystem::path(cache ? cache : SCIENCE_DATA) / "freetown-flood-risk";
  const auto file = [&](const char* tag) { return root / (std::string("2023s0512_SLE_Freetown_03_gul_") + tag + ".csv"); };
  if (!exists(file("S2_pltcalc"))) {
    std::puts("skipped World Bank/JBA Freetown period-loss comparison, no cache");
    return;
  }
  std::ifstream area(file("S2_pltcalc")), occupancy(file("S1_pltcalc"));
  const auto city = catalogue(freetown_years, freetown_plt(area));
  const auto grouped = catalogue(freetown_years, freetown_plt(occupancy));
  s.require("area catalogue", city.events == 1775 && grouped.events == 1775);
  s.require("nonempty years",
            std::count_if(city.aggregate.begin(), city.aggregate.end(), [](double v) { return v > 0; }) == 1715);
  s.check("reported average annual loss", city.mean() - 808904.9073, .0002);
  s.check("occupancy totals, independent rounding", city.mean() - grouped.mean(), 1.);
  s.check("one percent tail mean", expected_shortfall(city.aggregate, .01) - 41203366.9847, 1e-5);
  std::ifstream annual(file("S2_leccalc_wheatsheaf_mean_aep")), occurrence(file("S2_leccalc_wheatsheaf_mean_oep"));
  for (auto* table : {&annual, &occurrence}) {
    std::string line;
    std::getline(*table, line);
    int tested = 0;
    while (std::getline(*table, line)) {
      std::replace(line.begin(), line.end(), ',', ' ');
      std::istringstream row(line);
      std::string place;
      double years, reported;
      if (!(row >> place >> years >> reported)) throw std::runtime_error("malformed reference");
      // The published fractional ranks use a different interpolation convention.
      if (std::fmod(double(freetown_years), years) != 0) continue;
      const auto value = table == &annual ? city.annual_curve({years}) : city.occurrence_curve({years});
      s.check("published integer-rank exceedance loss", value.front() - reported, .011);
      ++tested;
    }
    s.require("complete exceedance comparison", tested == 10);
  }
}
#endif
} // namespace
int main() {
  Suite s;
  events(s);
  curves(s);
#ifdef SCIENCE_DATA
  observed(s);
#endif
  return s.done();
}
