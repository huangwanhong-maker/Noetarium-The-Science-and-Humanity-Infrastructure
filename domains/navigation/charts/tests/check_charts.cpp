#include <calx/verification/check.hpp>
#include <navigation/charts/charts.hpp>

#include <cmath>

int main() {
  using namespace navigation::charts;
  calx::verification::Suite s;

  // 1. Exact Mercator Gudermannian inverse round-trip across latitudes
  {
    for (double deg : {-75.0, -35.0, 0.0, 45.0, 70.0}) {
      const double rad = deg * kDegToRad;
      const double rt = inverse_mercator_lat(mercator_isometric_lat(rad));
      s.require("Mercator Gudermannian round-trip exact", std::fabs(rt - rad) < 1e-14);
    }
  }

  // 2. Equatorial and meridional exact equality between Great Circle and Rhumb Line
  {
    const auto gc_eq = great_circle({0.0, 0.0}, {0.0, 90.0});
    const auto rh_eq = rhumb_line({0.0, 0.0}, {0.0, 90.0});
    const double quarter_circ = 0.5 * kPi * kEarthMeanR;
    s.require("equatorial 90 deg great circle equals exact (pi/2)*R",
              std::fabs(gc_eq.distance_m - quarter_circ) < 1e-6);
    s.require("equatorial rhumb line equals great circle identically (bearing 90 deg)",
              std::fabs(rh_eq.distance_m - gc_eq.distance_m) < 1e-6 &&
              std::fabs(rh_eq.bearing_deg - 90.0) < 1e-12);

    const auto gc_mer = great_circle({10.0, 135.0}, {55.0, 135.0});
    const auto rh_mer = rhumb_line({10.0, 135.0}, {55.0, 135.0});
    s.require("meridional rhumb line equals great circle identically (bearing 0 deg)",
              std::fabs(rh_mer.distance_m - gc_mer.distance_m) < 1e-6 &&
              std::fabs(rh_mer.bearing_deg) < 1e-12);
  }

  // 3. Trans-Pacific geodesic optimality: Tokyo (35.68 N, 139.69 E) -> San Francisco (37.77 N, -122.42 W)
  {
    const GeoPoint tokyo{35.6762, 139.6503};
    const GeoPoint sf{37.7749, -122.4194};
    const auto gc = great_circle(tokyo, sf);
    const auto rh = rhumb_line(tokyo, sf);
    const auto gc_rev = great_circle(sf, tokyo);

    s.require("great circle symmetry d(A,B) == d(B,A)",
              std::fabs(gc.distance_m - gc_rev.distance_m) < 1e-6);
    s.require("Tokyo-SF great circle distance near 8280 km and saves > 350 km over rhumb line",
              gc.distance_m > 8.20e6 && gc.distance_m < 8.35e6 &&
              (rh.distance_m - gc.distance_m) > 350.0e3);

    // Midpoint waypoint splits great circle distance into two exact halves
    const auto mid = great_circle_waypoint(tokyo, sf, 0.5);
    const double d1 = great_circle(tokyo, mid).distance_m;
    const double d2 = great_circle(mid, sf).distance_m;
    s.require("great-circle slerp midpoint splits arc into two equal halves and arches north of 46 N",
              std::fabs(d1 - d2) < 1e-5 &&
              std::fabs((d1 + d2) - gc.distance_m) < 1e-5 &&
              mid.lat_deg > 46.0);
  }

  return s.done();
}
