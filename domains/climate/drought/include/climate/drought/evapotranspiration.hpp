// FAO Irrigation and Drainage Paper 56, chapters 3 and 4. Daily reference
// evapotranspiration of well-watered short grass, soil heat flux G = 0.
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace climate::drought {

struct SolarDay {
  double extraterrestrial_mj_m2, daylight_hours;
};

inline SolarDay solar_day(std::chrono::year_month_day date, double latitude_deg) {
  using namespace std::chrono;
  constexpr double pi = std::numbers::pi;
  if (!date.ok() || !(std::abs(latitude_deg) <= 90)) throw std::invalid_argument("solar day: invalid date or latitude");
  const auto ordinal = (sys_days{date} - sys_days{date.year() / January / 1}).count() + 1;
  // FAO's 365-day empirical cycle, with Gregorian day of year.
  const double phase = 2 * pi * ordinal / 365.;
  const double phi = pi * latitude_deg / 180., declination = .409 * std::sin(phase - 1.39);
  const double inverse_distance = 1 + .033 * std::cos(phase);
  const double sunset = std::acos(std::clamp(-std::tan(phi) * std::tan(declination), -1., 1.));
  const double insolation =
      sunset * std::sin(phi) * std::sin(declination) + std::cos(phi) * std::cos(declination) * std::sin(sunset);
  return {std::max(0., 1440 * .0820 / pi * inverse_distance * insolation), 24 * sunset / pi};
}

// Angström coefficients may be replaced by a station calibration.
inline double solar_from_sunshine(SolarDay sun, double sunshine_hours, double a = .25, double b = .5) {
  if (!(sun.daylight_hours > 0 && sun.daylight_hours <= 24 && sunshine_hours >= 0 &&
        sunshine_hours <= sun.daylight_hours && sun.extraterrestrial_mj_m2 >= 0 &&
        std::isfinite(sun.extraterrestrial_mj_m2) && a >= 0 && b >= 0 && a + b <= 1))
    throw std::invalid_argument("sunshine: invalid daylight or coefficients");
  return (a + b * sunshine_hours / sun.daylight_hours) * sun.extraterrestrial_mj_m2;
}

struct DailyWeather {
  std::chrono::year_month_day date;
  double latitude_deg, elevation_m;
  double tx, tn; // Celsius
  double rh_max_pct, rh_min_pct;
  double wind_ms, wind_height_m;
  double solar_mj_m2; // daily incoming shortwave, measured or estimated
};

struct ReferenceET {
  double et0_mm, radiative_mm, aerodynamic_mm;
  double net_mj_m2, shortwave_mj_m2, longwave_mj_m2, clear_sky_mj_m2;
  double pressure_kpa, wind_2m_ms, actual_vapour_kpa, vpd_kpa;
  bool limited_solar_ratio, atypical_longwave;
};

inline ReferenceET fao56(const DailyWeather& w) {
  // A conservative terrestrial input envelope guards the empirical formulae.
  if (!(w.tx >= w.tn && w.tx <= 70 && w.tn >= -90 && w.elevation_m >= -500 && w.elevation_m <= 9000 && w.rh_min_pct >= 0 &&
        w.rh_max_pct <= 100 && w.rh_max_pct >= w.rh_min_pct && w.wind_ms >= 0 && std::isfinite(w.wind_ms) &&
        w.wind_height_m >= 1 && w.wind_height_m <= 100 && w.solar_mj_m2 >= 0 && std::isfinite(w.solar_mj_m2)))
    throw std::invalid_argument("FAO-56: invalid daily observations");
  const auto sun = solar_day(w.date, w.latitude_deg);
  const double clear = (.75 + 2e-5 * w.elevation_m) * sun.extraterrestrial_mj_m2;
  if (!(clear > 0)) throw std::domain_error("FAO-56: no daily clear-sky radiation for cloud estimate");
  const double mean = (w.tx + w.tn) / 2;
  const double pressure = 101.3 * std::pow((293 - .0065 * w.elevation_m) / 293, 5.26);
  const double psychrometric = .000665 * pressure;
  const auto sat = [](double t) { return .6108 * std::exp(17.27 * t / (t + 237.3)); };
  const double slope = 4098 * sat(mean) / std::pow(mean + 237.3, 2);
  const double u2 = w.wind_ms * 4.87 / std::log(67.8 * w.wind_height_m - 5.42);
  const double vapour = (sat(w.tn) * (w.rh_max_pct / 100) + sat(w.tx) * (w.rh_min_pct / 100)) / 2;
  const double deficit = std::max(0., (sat(w.tn) + sat(w.tx)) / 2 - vapour);
  const double rs = .77 * w.solar_mj_m2;
  const double ratio = std::min(1., w.solar_mj_m2 / clear);
  const double cloud = 1.35 * ratio - .35, humidity = .34 - .14 * std::sqrt(vapour);
  const double rl = 4.903e-9 * (std::pow(w.tx + 273.16, 4) + std::pow(w.tn + 273.16, 4)) * .5 * humidity * cloud;
  const double denominator = slope + psychrometric * (1 + .34 * u2);
  const double radiation = .408 * slope * (rs - rl) / denominator;
  const double aerodynamic = psychrometric * 900 / (mean + 273) * u2 * deficit / denominator;
  if (!std::isfinite(radiation + aerodynamic)) throw std::overflow_error("FAO-56: nonfinite daily flux");
  return {radiation + aerodynamic,
          radiation,
          aerodynamic,
          rs - rl,
          rs,
          rl,
          clear,
          pressure,
          u2,
          vapour,
          deficit,
          w.solar_mj_m2 > clear,
          cloud < 0 || humidity < 0};
}

} // namespace climate::drought
