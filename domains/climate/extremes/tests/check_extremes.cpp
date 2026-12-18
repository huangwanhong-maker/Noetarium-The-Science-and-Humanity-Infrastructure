#include <climate/extremes/extremes.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace std::chrono;
using namespace climate::extremes;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

std::vector<Day> constant(int y, double tx = 25, double tn = 0, double pr = 0) {
  std::vector<Day> v;
  for (auto d = sys_days{year{y} / January / 1}; d < sys_days{year{y + 1} / January / 1}; d += days{1})
    v.push_back({year_month_day{d}, tx, tn, pr});
  return v;
}

void calendar(Suite& s) {
  auto v = constant(2000);
  auto result = annual(v)[0];
  s.require("century leap year", result.tx_days == 366 && result.pr_days == 366 && result.cdd == 366);
  s.require("threshold equality", result.summer_days == 0 && result.frost_days == 0);
  s.require("no wet-day denominator", result.prcptot == 0 && std::isnan(result.sdii) && result.rx5day == 0);
  s.require("no percentile presented without reference", std::isnan(result.tx90p) && std::isnan(result.r95p));
  s.require("1900 is common", annual(constant(1900))[0].cdd == 365);
  v[1].pr = 10;
  v[2].pr = 20;
  v[3].pr = 1;
  v[4].pr = .1;
  v[5].pr = 99;
  v[15].tn = -1;
  v[16].tx = 26;
  v[19].tn = 21;
  result = annual(v)[0];
  s.check("wet-day totals exclude drizzle", result.prcptot - 130, 1e-13);
  s.check("wet-day mean intensity", result.sdii - 32.5, 1e-13);
  s.check("five-day maximizer includes drizzle", result.rx5day - 130.1, 1e-12);
  s.require("threshold counts", result.r10mm == 3 && result.r20mm == 2 && result.cwd == 3 && result.cdd == 360);
  s.require("absolute temperatures", result.tropical_nights == 1 && result.frost_days == 1 && result.summer_days == 1);
  v.erase(v.begin() + 4);
  result = annual(v)[0];
  s.check("gap cannot be bridged", result.rx5day - 99, 1e-13);
  s.require("omitted date counted", result.pr_days == 365);
  s.require("strict policy", std::isnan(annual(v, Coverage{0, 0})[0].tnn));
  for (int j = 20; j < 23; ++j)
    v[j].tx = missing;
  result = annual(v)[0];
  s.require("independent coverage masks",
            std::isnan(result.txx) && std::isnan(result.dtr) && result.tnn == -1 && result.rx1day == 99);
  auto next = constant(2002);
  v.insert(v.end(), next.begin(), next.end());
  const auto gap = annual(v);
  s.require("an absent year remains missing", gap.size() == 3 && gap[1].year == 2001 && std::isnan(gap[1].rx5day));
  auto sparse = constant(2003);
  for (int i = 0; i < 16; ++i)
    sparse[i * 20].tn = missing;
  s.require("accumulated annual gaps", std::isnan(annual(sparse)[0].tnn));
  sparse[300].tn = 0;
  s.require("annual boundary accepted", annual(sparse)[0].tnn == 0);
}

void spells(Suite& s) {
  auto base = constant(1999, 22, 5, 2);
  const auto ref = reference(base, 1999, 1999);
  auto target = constant(2000, 22, 5, 2);
  for (int i = 54; i <= 60; ++i)
    target[i] = {target[i].date, 30, 4, 0};
  for (int i = 95; i < 100; ++i)
    target[i].tx = 30;
  target[65].pr = 6;
  target[66].pr = 4;
  auto r = annual(target, ref)[0];
  s.check("strict warm-day exceedances", r.tx90p - 1200. / 366, 1e-12);
  s.require("seven-day span across leap day, isolated five-day span", r.wsdi == 7 && r.csdi == 7 && r.hot_dry_days == 7);
  s.require("rainfall percentiles are sums", r.r95p == 10 && r.r99p == 10);
  target[59].tx = missing;
  r = annual(target, ref)[0];
  s.require("gaps break only matching spell", r.wsdi == 0 && r.csdi == 7 && r.hot_dry_days == 6);
  s.check("valid-day denominator", r.tx90p - 1100. / 365, 1e-12);
  for (auto& d : base)
    d.pr = 0;
  auto dry = reference(base, 1999, 1999);
  s.require("no wet thresholds in a dry baseline", dry.wet_days == 0 && std::isnan(dry.wet95));
  for (auto& d : base)
    d.tx = missing;
  auto partial = annual(target, reference(base, 1999, 1999))[0];
  s.require("baseline gaps suppress associated percentiles",
            std::isnan(partial.tx90p) && partial.csdi == 7 && partial.txx == 30);
  const auto after = constant(2001, 28);
  auto before = constant(2000, 20);
  before.insert(before.end(), after.begin(), after.end());
  const auto boot = bootstrap_annual(before, 2000, 2001);
  s.require("replacement years included at both ends", boot[0].tx90p == 0 && boot[1].tx90p == 100 && boot[1].wsdi == 365);
  s.require("fixed-reference equality differs", annual(before, reference(before, 2000, 2001))[1].tx90p == 0);
  s.require("bootstrap needs several years", rejects([&] { bootstrap_annual(before, 2001, 2001); }));
}

void synthetic(Suite& s) {
  std::vector<Day> series;
  for (int x = 0; x < 12; ++x) {
    auto v = constant(2009 + x);
    int k = 0;
    for (auto& d : v) {
      d.tx = 25 + (3 * x + k * 5) % 18;
      d.tn = -4 + (7 * x + k * 3) % 22;
      d.pr = k % 5 < 2 ? (17 * x + 3 * k) % 60 : 0;
      if (x == 11 && k >= 45 && k < 105) {
        d.tx += 10;
        d.tn -= 8;
      }
      ++k;
    }
    series.insert(series.end(), v.begin(), v.end());
  }
  const auto ref = reference(series, 2009, 2018);
  const auto result = annual(series, ref).back();
  s.check("wrapped type-8 January threshold", ref.tx90[0] - 40.63333333333333, 1e-12);
  s.check("wrapped cold threshold", ref.tn10[0] + 2.6333333333333337, 1e-12);
  s.require("wet quantiles", ref.wet95 == 56 && ref.wet99 == 59);
  s.check("NumPy TX90p", result.tx90p - 20.21857923497268, 1e-12);
  s.check("NumPy TN90p", result.tn90p - 7.650273224043716, 1e-12);
  s.check("NumPy TN10p", result.tn10p - 11.748633879781421, 1e-12);
  s.check("paired daily range", result.dtr - 29.983606557377048, 1e-12);
  s.require("hot and dry days", result.hot_dry_days == 45);
  s.require("daily precipitation", result.prcptot == 4503 && result.rx5day == 107 && result.rx1day == 55);
}

void trends(Suite& s) {
  std::vector<double> t{2001, 2002, 2003, 2004, 2005, 2007, 2008, 2010, 2013, 2014, 2016, 2017, 2019};
  std::vector<double> x{4, 2, 9, missing, 3, 7, 7, 10, 9, 20, 1, 8, 11};
  const auto q = trend(t, x);
  s.require("trend drops missing values only", q.samples == 12 && q.score == 24);
  s.check("SciPy Theil-Sen", q.slope - .3762626262626263, 1e-13);
  s.check("SciPy joint intercept", q.intercept + 748.604797979798, 1e-10);
  s.check("score variance with ties", q.variance - 210.66666666666666, 1e-12);
  s.check("asymptotic two-sided p", q.p_two_sided - .11304872373174109, 1e-12);
  std::fill(x.begin(), x.end(), 1);
  s.require("constant series", trend(t, x).p_two_sided == 1 && trend(t, x).slope == 0);
  t[1] = t[0];
  s.require("repeated time rejected", rejects([&] { trend(t, x); }));
}

void errors(Suite& s) {
  auto v = constant(2003);
  s.require("invalid reference coverage", rejects([&] { reference(v, 2003, 2003, 0); }));
  v[0].pr = -1;
  s.require("negative precipitation", rejects([&] { annual(v); }));
  v[0].pr = 1;
  v[0].tn = 40;
  s.require("interchanged temperatures", rejects([&] { annual(v); }));
  v[0].tn = 0;
  v[0].tx = std::numeric_limits<double>::infinity();
  s.require("infinite record", rejects([&] { annual(v); }));
  v[0] = v[1];
  s.require("duplicate date", rejects([&] { annual(v); }));
  v[0].date = 2003y / February / 29;
  s.require("invalid date", rejects([&] { annual(v); }));
}

int table() {
  std::vector<Day> rows;
  int y, m, d;
  double x, n, p;
  while (std::cin >> y >> m >> d >> x >> n >> p)
    rows.push_back({year{y} / m / d, x, n, p});
  if (!std::cin.eof() || rows.empty()) return 2;
  std::cout << std::setprecision(17);
  for (const auto& r : annual(rows, reference(rows, 2009, 2018))) {
    std::cout << r.year;
    for (double z : {r.txx, r.tnn, r.dtr, r.tx90p, r.tn90p, r.tn10p, r.wsdi, r.csdi, r.hot_dry_days, r.rx1day, r.rx5day,
                     r.prcptot, r.sdii, r.cdd, r.cwd, r.r95p, r.r99p})
      std::cout << ' ' << z;
    std::cout << '\n';
  }
  return 0;
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--series") return table();
  Suite s;
  calendar(s);
  spells(s);
  synthetic(s);
  trends(s);
  errors(s);
  return s.done();
}
