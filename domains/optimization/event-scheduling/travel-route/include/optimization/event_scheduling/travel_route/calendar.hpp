// Pure civil calendar and naive timestamp utilities for travel-route scheduling.
//
// Uses Howard Hinnant's exact proleptic Gregorian calendar conversions so date/time calculations are
// completely independent of host OS locales and time zones.

#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace optimization::event_scheduling::travel_route {

// IEEE round-half-to-even helper matching Python's `round()` for exact parity on half-integer ties.
inline std::int64_t round_half_even_i64(double x) noexcept {
  const double f = std::floor(x);
  const double diff = x - f;
  if (diff < 0.5) return static_cast<std::int64_t>(f);
  if (diff > 0.5) return static_cast<std::int64_t>(f) + 1;
  const auto lo = static_cast<std::int64_t>(f);
  return (lo % 2 == 0) ? lo : (lo + 1);
}

inline double round_decimals(double x, int decimals) noexcept {
  const double factor = std::pow(10.0, decimals);
  return static_cast<double>(round_half_even_i64(x * factor)) / factor;
}

inline int round_nearest_hundred(double x) noexcept {
  return static_cast<int>(round_half_even_i64(x / 100.0) * 100);
}

struct CivilDate {
  int year = 1970;
  int month = 1;
  int day = 1;

  // Days since 1970-01-01 (Howard Hinnant, public domain civil calendar algorithm).
  std::int64_t days_since_epoch() const noexcept {
    const std::int64_t y = static_cast<std::int64_t>(year) - (month <= 2 ? 1 : 0);
    const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
    const std::int64_t yoe = y - era * 400;
    const std::int64_t doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const std::int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
  }

  static CivilDate from_days_since_epoch(std::int64_t z) noexcept {
    z += 719468;
    const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const std::int64_t doe = z - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t y = yoe + era * 400;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    const int d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const int m = static_cast<int>(mp + (mp < 10 ? 3 : -9));
    return CivilDate{static_cast<int>(y + (m <= 2 ? 1 : 0)), m, d};
  }

  static CivilDate parse_iso(std::string_view iso) {
    if (iso.size() < 10 || iso[4] != '-' || iso[7] != '-') {
      throw std::invalid_argument("travel_route::CivilDate::parse_iso: expected YYYY-MM-DD, got '" + std::string(iso) + "'");
    }
    const int y = std::stoi(std::string(iso.substr(0, 4)));
    const int m = std::stoi(std::string(iso.substr(5, 2)));
    const int d = std::stoi(std::string(iso.substr(8, 2)));
    if (m < 1 || m > 12 || d < 1 || d > 31) {
      throw std::invalid_argument("travel_route::CivilDate::parse_iso: invalid date '" + std::string(iso) + "'");
    }
    return CivilDate{y, m, d};
  }

  std::string to_iso() const {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", year, month, day);
    return std::string(buf);
  }

  // Monday = 0 .. Sunday = 6 (matches Python datetime.weekday()).
  int weekday() const noexcept {
    const std::int64_t z = days_since_epoch();
    // 1970-01-01 was Thursday (weekday 3).
    const std::int64_t rem = (z + 3) % 7;
    return static_cast<int>(rem < 0 ? rem + 7 : rem);
  }

  CivilDate add_days(int delta) const noexcept {
    return from_days_since_epoch(days_since_epoch() + delta);
  }
};

// Naive civil timestamp represented in integer seconds since 1970-01-01T00:00:00.
struct DateTime {
  std::int64_t epoch_seconds = 0;

  static DateTime from_date_and_seconds(const CivilDate& date, std::int64_t sec_of_day = 0) noexcept {
    return DateTime{date.days_since_epoch() * 86400 + sec_of_day};
  }

  static DateTime from_date_and_hour(const CivilDate& date, double hour_float) noexcept {
    return DateTime{date.days_since_epoch() * 86400 + round_half_even_i64(hour_float * 3600.0)};
  }

  static DateTime parse_iso(std::string_view iso) {
    const CivilDate d = CivilDate::parse_iso(iso.substr(0, 10));
    if (iso.size() <= 10) return from_date_and_seconds(d, 0);
    if (iso.size() < 16 || (iso[10] != 'T' && iso[10] != ' ')) {
      throw std::invalid_argument("travel_route::DateTime::parse_iso: invalid timestamp '" + std::string(iso) + "'");
    }
    const int hh = std::stoi(std::string(iso.substr(11, 2)));
    const int mm = std::stoi(std::string(iso.substr(14, 2)));
    const int ss = iso.size() >= 19 ? std::stoi(std::string(iso.substr(17, 2))) : 0;
    return from_date_and_seconds(d, static_cast<std::int64_t>(hh) * 3600 + mm * 60 + ss);
  }

  std::int64_t day_index() const noexcept {
    return epoch_seconds >= 0 ? (epoch_seconds / 86400) : ((epoch_seconds - 86399) / 86400);
  }

  DateTime day_start() const noexcept { return DateTime{day_index() * 86400}; }

  CivilDate date() const noexcept { return CivilDate::from_days_since_epoch(day_index()); }

  double hour_of_day() const noexcept {
    return static_cast<double>(epoch_seconds - day_start().epoch_seconds) / 3600.0;
  }

  DateTime add_seconds(std::int64_t sec) const noexcept { return DateTime{epoch_seconds + sec}; }
  DateTime add_minutes(std::int64_t min) const noexcept { return DateTime{epoch_seconds + min * 60}; }
  DateTime add_hours(double h) const noexcept { return DateTime{epoch_seconds + round_half_even_i64(h * 3600.0)}; }

  std::string format_md_hm() const {
    const CivilDate d = date();
    const std::int64_t rem = epoch_seconds - day_start().epoch_seconds;
    const int hh = static_cast<int>(rem / 3600);
    const int mm = static_cast<int>((rem % 3600) / 60);
    char buf[24];
    std::snprintf(buf, sizeof buf, "%02d-%02d %02d:%02d", d.month, d.day, hh, mm);
    return std::string(buf);
  }

  bool operator==(const DateTime& o) const noexcept { return epoch_seconds == o.epoch_seconds; }
  bool operator<(const DateTime& o) const noexcept { return epoch_seconds < o.epoch_seconds; }
  bool operator<=(const DateTime& o) const noexcept { return epoch_seconds <= o.epoch_seconds; }
  bool operator>(const DateTime& o) const noexcept { return epoch_seconds > o.epoch_seconds; }
  bool operator>=(const DateTime& o) const noexcept { return epoch_seconds >= o.epoch_seconds; }
};

inline double diff_hours(const DateTime& a, const DateTime& b) noexcept {
  return static_cast<double>(a.epoch_seconds - b.epoch_seconds) / 3600.0;
}

}  // namespace optimization::event_scheduling::travel_route
