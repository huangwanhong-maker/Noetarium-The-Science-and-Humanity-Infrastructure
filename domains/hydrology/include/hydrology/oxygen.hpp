// Freshwater equilibrium and oxygen gas exchange. USGS OWQ 2011.03
// (Benson and Krause) and Wanninkhof (2014). See river_oxygen.md.
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace hydrology::oxygen {
namespace detail {
inline void require(bool condition, const char* why) {
  if (!condition) throw std::invalid_argument(why);
}
inline void nonnegative(double x) {
  require(std::isfinite(x) && x >= 0, "oxygen: expected a finite nonnegative quantity");
}
inline void positive(double x) { require(std::isfinite(x) && x > 0, "oxygen: expected a finite positive quantity"); }
inline double checked(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("oxygen: numerical range exceeded");
  return static_cast<double>(x);
}
// Integral of exp(-rate*t) on [0,days]. Includes zero and tiny rates.
inline long double residence(long double rate, long double days) {
  return rate == 0 || rate * days == 0 ? days : -std::expm1(-rate * days) / rate;
}
} // namespace detail

// Temperature in degrees Celsius. Pressure is local absolute barometric
// pressure in kPa, not pressure reduced to sea level. Zero salinity.
inline double saturation_mg_l(double celsius, double pressure_kpa = 101.325) {
  detail::require(celsius >= 0 && celsius <= 40, "oxygen: freshwater solubility requires 0 to 40 Celsius");
  const double p = pressure_kpa / 101.325;
  detail::require(p >= .5 && p <= 1.1, "oxygen: pressure outside 0.5 to 1.1 atmospheres");
  const double r = 1 / (273.15 + celsius);
  const double standard =
      std::exp(-139.34411 + r * (1.575701e5 + r * (-6.642308e7 + r * (1.243800e10 - 8.621949e11 * r))));
  const double vapor = std::exp(11.8571 - r * (3840.70 + 216961 * r));
  const double theta = .000975 + celsius * (-1.426e-5 + 6.436e-8 * celsius);
  return standard * (p - vapor) * (1 - theta * p) / ((1 - vapor) * (1 - theta));
}

inline double schmidt(double celsius) {
  detail::require(celsius >= 0 && celsius <= 30, "oxygen: Schmidt polynomial requires 0 to 30 Celsius");
  return 1745.1 + celsius * (-124.34 + celsius * (4.8055 + celsius * (-.10115 + celsius * .00086842)));
}

// The Schmidt-normalized reaeration coefficient K600 is in day^-1.
// An exchange velocity (m/day) must first be divided by depth in m.
inline double exchange_per_day(double k600, double celsius, double exponent = .5) {
  detail::nonnegative(k600);
  detail::require(exponent >= 0 && exponent <= 1, "oxygen: Schmidt exponent outside [0, 1]");
  return detail::checked(k600 * std::pow(600. / schmidt(celsius), exponent));
}
} // namespace hydrology::oxygen
