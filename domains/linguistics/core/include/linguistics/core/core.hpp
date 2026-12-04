// The linguistics domain's core (ADR 0215): what every module of the domain says things with.
//
//   Fault        where something fails and what fails, as kategoria's problems are named;
//   When         a time of civil life after ISO 8601: an instant or an interval, with the precision it was given at, read into
//                seconds of UTC since 1970-01-01T00:00:00Z on the proleptic Gregorian calendar (ISO 8601-1:2019, §4.3 and §5.4);
//   Place        a point on WGS 84 in degrees (input and output) with the radius of its uncertainty in metres, or none;
//   distance_m   the great-circle distance on a sphere of the Earth's mean radius (IUGG's R1 = 6,371,008.8 m; Moritz 2000, Geodetic
//                Reference System 1980, Journal of Geodesy 74, 128–133). On the ellipsoid a distance differs by up to about 0.5%, which
//                the corpus's uses (who stood near what) do not need; geodesy's geodesics are the domain of geodesy;
//   cell         the H3 cell of a resolution holding a place (physis's H3, held to h3-py).
//
// Conventions (CLAUDE.md §4.1): a time states its scale (UTC, here civil time read with its offset; a time of day given without an
// offset is refused, since its instant is unknown); a place states its frame (WGS 84, degrees at the boundary, radians within).

#pragma once

#include <physis/computational_geometry/h3.hpp>
#include <physis/computational_geometry/sphere.hpp>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

namespace linguistics {

struct Fault {
  std::string where, what;
  bool operator==(const Fault&) const = default;
};

inline std::string join_faults(const std::vector<Fault>& faults, std::size_t most = 3) {
  std::string out;
  for (std::size_t i = 0; i < faults.size() && i < most; i++) out += (i ? "; " : "") + faults[i].where + ": " + faults[i].what;
  if (faults.size() > most) out += "; and " + std::to_string(faults.size() - most) + " more";
  return out;
}

// ---- time ------------------------------------------------------------------------------------------------------------------------

enum class Precision { none, year, month, day, minute, second };

inline const char* precision_name(Precision p) {
  switch (p) {
    case Precision::none: return "none";
    case Precision::year: return "year";
    case Precision::month: return "month";
    case Precision::day: return "day";
    case Precision::minute: return "minute";
    case Precision::second: return "second";
  }
  return "none";
}

// A time: [start, end) in seconds of UTC since the epoch; an instant has end = start. `text` keeps what was written.
struct When {
  bool known = false;
  double start = 0, end = 0;
  Precision precision = Precision::none;
  std::string text;
  bool instant() const { return known && end == start; }
  // Whether the time lies wholly at or before an instant (an interval counts from its end).
  bool by(double t) const { return known && (instant() ? start <= t : end <= t); }
  // Whether an instant lies in the time: an interval is half-open, [start, end), so that one period ends where the next begins
  // and the two never overlap; an instant covers only itself.
  bool covers(double t) const { return known && (instant() ? t == start : start <= t && t < end); }
  double middle() const { return (start + end) / 2; }
};

// Whether two times share an instant, read as covers() reads them.
inline bool meet(const When& a, const When& b) {
  if (!a.known || !b.known) return false;
  if (a.instant()) return b.covers(a.start);
  if (b.instant()) return a.covers(b.start);
  return a.start < b.end && b.start < a.end;
}

namespace detail {

// Days from 1970-01-01 to y-m-d on the proleptic Gregorian calendar (Hinnant, "chrono-compatible low-level date algorithms").
inline long long days_from_civil(long long y, unsigned m, unsigned d) {
  y -= m <= 2;
  const long long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<long long>(doe) - 719468;
}

inline bool leap(long long y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
inline unsigned month_days(long long y, unsigned m) {
  static const unsigned d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return m == 2 && leap(y) ? 29 : d[m - 1];
}

inline bool digits(const std::string& s, std::size_t at, std::size_t n, long long& out) {
  if (at + n > s.size()) return false;
  out = 0;
  for (std::size_t i = at; i < at + n; i++) {
    if (s[i] < '0' || s[i] > '9') return false;
    out = out * 10 + (s[i] - '0');
  }
  return true;
}

// One instant's text: its start, the end of the span its precision implies, the precision; or a fault.
struct One {
  double start = 0, end = 0;
  Precision precision = Precision::none;
  std::string fault;
};

inline One read_one(const std::string& s) {
  One o;
  long long y = 0, mo = 1, d = 1, h = 0, mi = 0, se = 0;
  double frac = 0;
  std::size_t at = 0;
  int sign = 1;
  if (!s.empty() && (s[0] == '-' || s[0] == '+')) { sign = s[0] == '-' ? -1 : 1; at = 1; }
  if (!digits(s, at, 4, y)) { o.fault = "a year of four digits is expected"; return o; }
  y *= sign;
  at += 4;
  o.precision = Precision::year;
  if (at < s.size()) {
    if (s[at] != '-' || !digits(s, at + 1, 2, mo) || mo < 1 || mo > 12) { o.fault = "a month 01 to 12 is expected after the year"; return o; }
    at += 3;
    o.precision = Precision::month;
  }
  if (at < s.size()) {
    if (s[at] != '-' || !digits(s, at + 1, 2, d) || d < 1 || d > static_cast<long long>(month_days(y, static_cast<unsigned>(mo)))) { o.fault = "a day within the month is expected"; return o; }
    at += 3;
    o.precision = Precision::day;
  }
  long long offset_s = 0;
  if (at < s.size()) {
    if (s[at] != 'T' && s[at] != ' ') { o.fault = "a time of day after 'T' is expected"; return o; }
    if (!digits(s, at + 1, 2, h) || h > 23 || s.size() < at + 6 || s[at + 3] != ':' || !digits(s, at + 4, 2, mi) || mi > 59) { o.fault = "a time hh:mm is expected"; return o; }
    at += 6;
    o.precision = Precision::minute;
    if (at < s.size() && s[at] == ':') {
      if (!digits(s, at + 1, 2, se) || se > 60) { o.fault = "seconds 00 to 60 are expected"; return o; }
      at += 3;
      o.precision = Precision::second;
      if (at < s.size() && (s[at] == '.' || s[at] == ',')) {
        std::size_t b = ++at;
        double scale = 0.1;
        while (at < s.size() && s[at] >= '0' && s[at] <= '9') { frac += (s[at] - '0') * scale; scale /= 10; at++; }
        if (at == b) { o.fault = "digits are expected after the decimal sign"; return o; }
      }
    }
    if (at >= s.size()) { o.fault = "a time of day needs its offset (Z or ±hh:mm): its instant is otherwise unknown"; return o; }
    if (s[at] == 'Z') {
      at += 1;
    } else if (s[at] == '+' || s[at] == '-') {
      long long oh = 0, om = 0;
      if (!digits(s, at + 1, 2, oh) || oh > 14) { o.fault = "an offset of hours 00 to 14 is expected"; return o; }
      std::size_t next = at + 3;
      if (next < s.size() && s[next] == ':') next++;
      if (!digits(s, next, 2, om) || om > 59) { o.fault = "an offset's minutes are expected"; return o; }
      offset_s = (s[at] == '-' ? -1 : 1) * (oh * 3600 + om * 60);
      at = next + 2;
    } else {
      o.fault = "Z or an offset ±hh:mm is expected after the time";
      return o;
    }
  }
  if (at != s.size()) { o.fault = "something follows the time: " + s.substr(at); return o; }
  const double day0 = static_cast<double>(days_from_civil(y, static_cast<unsigned>(mo), static_cast<unsigned>(d))) * 86400.0;
  o.start = day0 + static_cast<double>(h * 3600 + mi * 60 + se) + frac - static_cast<double>(offset_s);
  switch (o.precision) {
    case Precision::year: o.end = static_cast<double>(days_from_civil(y + 1, 1, 1)) * 86400.0; break;
    case Precision::month: o.end = static_cast<double>(mo == 12 ? days_from_civil(y + 1, 1, 1) : days_from_civil(y, static_cast<unsigned>(mo + 1), 1)) * 86400.0; break;
    case Precision::day: o.end = o.start + 86400.0; break;
    case Precision::minute: o.end = o.start + 60.0; break;
    default: o.end = o.start; break;
  }
  return o;
}

}  // namespace detail

// Reads a time: an instant ("2024-05-03T14:20:00+10:00"), a day, a month or a year (each an interval of its length), or an interval
// "start/end" (each part read so, the interval from the first's start to the second's end). Empty text is an unknown time.
inline When read_when(const std::string& text, std::string* fault = nullptr) {
  When w;
  w.text = text;
  if (text.empty()) return w;
  const auto slash = text.find('/');
  if (slash == std::string::npos) {
    const auto o = detail::read_one(text);
    if (!o.fault.empty()) { if (fault) *fault = o.fault; return w; }
    w.known = true;
    w.start = o.start;
    w.end = o.end;
    w.precision = o.precision;
    return w;
  }
  const auto a = detail::read_one(text.substr(0, slash)), b = detail::read_one(text.substr(slash + 1));
  if (!a.fault.empty() || !b.fault.empty()) { if (fault) *fault = !a.fault.empty() ? a.fault : b.fault; return w; }
  if (b.end < a.start) { if (fault) *fault = "an interval ends before it begins"; return w; }
  w.known = true;
  w.start = a.start;
  w.end = std::max(b.end, b.start);
  w.precision = static_cast<int>(a.precision) < static_cast<int>(b.precision) ? a.precision : b.precision;
  return w;
}

// An instant written in UTC to the second ("2024-05-03T04:20:00Z").
inline std::string iso_utc(double t) {
  const long long s = static_cast<long long>(std::floor(t));
  long long days = s >= 0 ? s / 86400 : -((-s + 86399) / 86400);
  long long rem = s - days * 86400;
  // civil_from_days (Hinnant)
  days += 719468;
  const long long era = (days >= 0 ? days : days - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(days - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  long long y = static_cast<long long>(yoe) + era * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned d = doy - (153 * mp + 2) / 5 + 1;
  const unsigned m = mp < 10 ? mp + 3 : mp - 9;
  y += m <= 2;
  char buf[96];
  std::snprintf(buf, sizeof buf, "%04lld-%02u-%02uT%02lld:%02lld:%02lldZ", y, m, d, rem / 3600, (rem / 60) % 60, rem % 60);
  return buf;
}

// ---- place -----------------------------------------------------------------------------------------------------------------------

inline constexpr double EARTH_MEAN_RADIUS_M = 6371008.8;

struct Place {
  bool known = false;
  double lat_deg = 0, lon_deg = 0;  // WGS 84
  double radius_m = 0;              // the radius of its uncertainty
  bool operator==(const Place&) const = default;
};

inline Place at(double lat_deg, double lon_deg, double radius_m = 0) { return {true, lat_deg, lon_deg, radius_m}; }

inline std::string place_fault(const Place& p) {
  if (!p.known) return {};
  if (!(p.lat_deg >= -90 && p.lat_deg <= 90)) return "a latitude lies within ±90°";
  if (!(p.lon_deg >= -180 && p.lon_deg <= 180)) return "a longitude lies within ±180°";
  if (!(p.radius_m >= 0) || !std::isfinite(p.radius_m)) return "the radius of uncertainty is a finite length, not negative";
  return {};
}

inline double radians(double deg) { return deg * std::numbers::pi / 180.0; }
inline double degrees(double rad) { return rad * 180.0 / std::numbers::pi; }

inline double distance_m(const Place& a, const Place& b) {
  using physis::computational_geometry::angle;
  using physis::computational_geometry::unit_vector;
  return EARTH_MEAN_RADIUS_M * angle(unit_vector(radians(a.lat_deg), radians(a.lon_deg)), unit_vector(radians(b.lat_deg), radians(b.lon_deg)));
}

// The H3 cell of a resolution holding a place, and a cell's centre as a place.
inline std::uint64_t cell(const Place& p, int resolution) {
  return physis::computational_geometry::h3::cell_at({radians(p.lat_deg), radians(p.lon_deg)}, resolution);
}
inline Place centre(std::uint64_t h) {
  const auto c = physis::computational_geometry::h3::centre(h);
  return at(degrees(c.lat), degrees(c.lng));
}
inline std::string cell_name(std::uint64_t h) { return physis::computational_geometry::h3::to_string(h); }

// Local metres east and north of an origin, on the sphere's tangent plane (equirectangular; good within a city).
inline std::pair<double, double> local_metres(const Place& origin, const Place& p) {
  const double k = EARTH_MEAN_RADIUS_M;
  return {k * radians(p.lon_deg - origin.lon_deg) * std::cos(radians(origin.lat_deg)), k * radians(p.lat_deg - origin.lat_deg)};
}

}  // namespace linguistics
