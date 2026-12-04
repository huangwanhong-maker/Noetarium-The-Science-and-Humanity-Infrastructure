// Checks of linguistics/core: times after ISO 8601 against counts by hand (the epoch, an offset, a leap day, a month's and a year's
// length, an interval), refusals named (a day not in its month, a time of day without its offset), instants written and read back
// over four centuries; distances on the sphere against the haversine formula and the length of a degree of the equator; H3 cells
// holding their places.

#include <linguistics/core/core.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <string>

using namespace linguistics;

int main() {
  calx::verification::Suite s;
  {
    s.check("time: the epoch is 0", read_when("1970-01-01T00:00:00Z").start, 0);
    s.check("time: 2000-01-01T00:00+10:00 is ten hours before midnight UTC", read_when("2000-01-01T00:00:00+10:00").start - (946684800.0 - 36000.0), 0);
    s.check("time: an offset written without its colon", read_when("2000-01-01T00:00:00+1000").start - (946684800.0 - 36000.0), 0);
    s.check("time: fractions of a second kept", read_when("1970-01-01T00:00:01.25Z").start - 1.25, 1e-12);
    const When leap = read_when("2024-02-29");
    s.require("time: 2024-02-29 is a day", leap.known && leap.precision == Precision::day && leap.end - leap.start == 86400);
    std::string fault;
    s.require("time: 2023-02-29 refused, no such day", !read_when("2023-02-29", &fault).known && fault.find("day within the month") != std::string::npos);
    s.check("time: May 2024 spans 31 days", read_when("2024-05").end - read_when("2024-05").start - 31 * 86400.0, 0);
    s.check("time: 2024 spans 366 days", read_when("2024").end - read_when("2024").start - 366 * 86400.0, 0);
    s.check("time: December 2023 ends where 2024 begins", read_when("2023-12").end - read_when("2024").start, 0);
    fault.clear();
    s.require("time: a time of day without its offset refused, its instant unknown", !read_when("2024-05-03T14:20", &fault).known && fault.find("offset") != std::string::npos);
    const When iv = read_when("2024-05-01/2024-05-03");
    s.check("time: the interval 1 to 3 May spans three days", iv.end - iv.start - 3 * 86400.0, 0);
    s.require("time: an interval ending before it begins refused", !read_when("2024-05-03/2024-05-01").known);
    s.require("time: a year before the common era read (astronomical year −44)", read_when("-0044-03-15").known);
    s.require("time: by(t) of an interval counts from its end", iv.by(iv.end) && !iv.by(iv.end - 1));
    s.require("time: the epoch written back", iso_utc(946684800) == "2000-01-01T00:00:00Z", iso_utc(946684800));
    calx::random::Stream rng(3, 1, 1, 1);
    bool round = true;
    for (int k = 0; k < 2000; k++) {
      const double t = std::floor(rng.uniform(-11676096000.0, 13569465600.0));  // 1600 to 2400
      round = round && read_when(iso_utc(t)).start == t;
    }
    s.require("time: 2,000 instants from 1600 to 2400 written and read back to the second", round);
  }
  {
    const Place melbourne = at(-37.8136, 144.9631), sydney = at(-33.8688, 151.2093);
    const double p1 = radians(melbourne.lat_deg), p2 = radians(sydney.lat_deg), dl = radians(sydney.lon_deg - melbourne.lon_deg);
    const double h = std::pow(std::sin((p2 - p1) / 2), 2) + std::cos(p1) * std::cos(p2) * std::pow(std::sin(dl / 2), 2);
    const double haversine = 2 * EARTH_MEAN_RADIUS_M * std::asin(std::sqrt(h));
    s.check("place: Melbourne to Sydney as the haversine gives it", distance_m(melbourne, sydney) - haversine, 1e-6, "m");
    s.check("place: a degree of the equator, 2πR/360", distance_m(at(0, 0), at(0, 1)) - 2 * std::numbers::pi * EARTH_MEAN_RADIUS_M / 360, 1e-6, "m");
    s.require("place: a latitude past 90° refused", !place_fault(at(91, 0)).empty() && place_fault(at(45, 10, 5)).empty());
    const auto c = cell(melbourne, 9);
    s.require("place: the cell of a resolution holds its place", cell(centre(c), 9) == c);
    s.require("place: a cell's parent holds it", physis::computational_geometry::h3::parent(c, 7) == cell(melbourne, 7));
    const auto [e, n] = local_metres(melbourne, at(-37.8136 + 0.001, 144.9631));
    s.check("place: a thousandth of a degree north is 111 m on the tangent plane", n - EARTH_MEAN_RADIUS_M * radians(0.001), 1e-9, "m");
    s.check("place: and nothing east", e, 1e-9, "m");
  }
  return s.done();
}
