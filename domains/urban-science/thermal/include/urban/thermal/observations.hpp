#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>

namespace urban::thermal {

inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();
inline constexpr double kelvin_offset = 273.15;
using Instant = std::chrono::sys_seconds;
using Seconds = std::chrono::seconds;

// The receiver and the physical quantity must agree before subtraction.
enum class Field { air, surface, radiant_sphere, radiant_standing };

struct Reading {
  Field field;
  double celsius = missing;
};

namespace detail {
inline void check_celsius(double x) {
  if (!std::isnan(x) && !(std::isfinite(x) && x > -kelvin_offset)) throw std::invalid_argument("invalid thermal reading");
}
inline void check_date(Instant t) {
  using namespace std::chrono;
  if (t < sys_days{year::min() / January / 1} || t >= sys_days{year::max() / December / 31} + days{1})
    throw std::invalid_argument("invalid thermal instant");
}
inline void check_field(Field field) {
  switch (field) {
  case Field::air:
  case Field::surface:
  case Field::radiant_sphere:
  case Field::radiant_standing:
    return;
  }
  throw std::invalid_argument("unknown thermal field");
}
} // namespace detail

struct SurfaceScreen {
  double max_uncertainty_k;
  double min_cloud_distance_km;
  bool include_water = false;
};

struct SurfacePixel {
  Reading temperature{Field::surface};
  double uncertainty_k = missing;
  double cloud_distance_km = missing;
  bool water = false;
};

// Landsat 8/9 Collection 2 Level-2 thermal data. QA uncertainty is kept distinct
// from the independent error SDs used by contrast().
inline SurfacePixel landsat_temperature(std::uint16_t st_b10, std::int16_t st_qa, std::int16_t st_cdist,
                                        std::uint16_t qa_pixel, SurfaceScreen limits) {
  if (!(std::isfinite(limits.max_uncertainty_k) && limits.max_uncertainty_k >= 0 &&
        std::isfinite(limits.min_cloud_distance_km) && limits.min_cloud_distance_km >= 0))
    throw std::invalid_argument("invalid thermal screening limits");
  SurfacePixel p;
  p.water = (qa_pixel & 128) != 0;
  if (st_qa >= 0) p.uncertainty_k = .01 * st_qa;
  if (st_cdist >= 0 && st_cdist <= 24000) p.cloud_distance_km = .01 * st_cdist;
  // Require valid ST, QA and cloud distance. Exclude fill, dilated cloud, cirrus,
  // cloud, shadow, snow, and medium, reserved or high confidence codes.
  if (st_b10 < 293 || (qa_pixel & 0x3f) || (qa_pixel & 0xaa00) || (p.water && !limits.include_water) ||
      !(p.uncertainty_k <= limits.max_uncertainty_k && p.cloud_distance_km >= limits.min_cloud_distance_km))
    return p;
  p.temperature.celsius = st_b10 * .00341802 + 149 - kelvin_offset;
  return p;
}

enum class Zone { urban, reference };
struct Sample {
  Instant time;
  Zone zone;
  double weight; // Area, population or another explicitly defined positive support.
  Reading temperature;
  double instrument_sd = missing;
};

struct ZoneMean {
  double requested_weight = 0, valid_weight = 0;
  double mean_c = missing, measurement_se = missing;
  std::size_t valid_count = 0;
  double coverage() const { return requested_weight > 0 ? valid_weight / requested_weight : missing; }
};

struct Contrast {
  Field field;
  ZoneMean urban, reference;
  double urban_minus_reference = missing;
  double measurement_se = missing;
};

// One matched scene or observation window. Instrument uncertainty is propagated
// only when every contributing error SD is known, assuming independence.
inline Contrast contrast(std::span<const Sample> samples, Seconds max_skew = Seconds{0}) {
  if (samples.empty() || max_skew < Seconds{0}) throw std::invalid_argument("invalid thermal contrast inputs");
  Contrast out{samples.front().temperature.field, {}, {}};
  detail::check_field(out.field);
  Instant first = samples.front().time, last = first;
  struct Accumulator {
    double error = 0;
    bool known = true;
  };
  Accumulator urban, reference;
  for (const auto& x : samples) {
    detail::check_date(x.time);
    first = std::min(first, x.time);
    last = std::max(last, x.time);
    if (x.temperature.field != out.field || (x.zone != Zone::urban && x.zone != Zone::reference) ||
        !(x.weight > 0 && std::isfinite(x.weight)) ||
        (!std::isnan(x.instrument_sd) && !(std::isfinite(x.instrument_sd) && x.instrument_sd >= 0)))
      throw std::invalid_argument("incompatible thermal sample");
    auto& group = x.zone == Zone::urban ? out.urban : out.reference;
    auto& acc = x.zone == Zone::urban ? urban : reference;
    group.requested_weight += x.weight;
    if (!std::isfinite(group.requested_weight)) throw std::overflow_error("thermal weight overflow");
    const double t = x.temperature.celsius;
    detail::check_celsius(t);
    if (std::isnan(t)) continue;
    group.valid_weight += x.weight;
    group.mean_c = group.valid_count ? std::lerp(group.mean_c, t, x.weight / group.valid_weight) : t;
    ++group.valid_count;
    if (std::isnan(x.instrument_sd))
      acc.known = false;
    else
      acc.error = std::hypot(acc.error, x.weight * x.instrument_sd);
  }
  if (last - first > max_skew || !out.urban.requested_weight || !out.reference.requested_weight)
    throw std::invalid_argument("contrast requires contemporaneous urban and reference support");
  auto finish = [](ZoneMean& zone, const Accumulator& acc) {
    if (!std::isfinite(acc.error)) throw std::overflow_error("thermal error overflow");
    if (zone.valid_weight && acc.known) zone.measurement_se = acc.error / zone.valid_weight;
  };
  finish(out.urban, urban);
  finish(out.reference, reference);
  out.urban_minus_reference = out.urban.mean_c - out.reference.mean_c;
  out.measurement_se = std::hypot(out.urban.measurement_se, out.reference.measurement_se);
  return out;
}
} // namespace urban::thermal
