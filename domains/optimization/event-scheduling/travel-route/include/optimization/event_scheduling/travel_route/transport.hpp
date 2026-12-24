// Spatial anchors, multi-modal transport strategies, the 7-attribute sufficient Pareto interface Phi(S),
// and the pure RouteSearchOperator protocol with 24h horizon-profile scanning.

#pragma once

#include <geodesy/figure/ellipsoid.hpp>
#include <geodesy/figure/local.hpp>
#include <geodesy/geodesic/geodesic.hpp>
#include <optimization/event_scheduling/tags.hpp>
#include <optimization/event_scheduling/travel_route/calendar.hpp>
#include <optimization/problem/pareto.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace optimization::event_scheduling::travel_route {

struct TravelStaticContext;
struct TravelState;

struct GeoPoint {
  double lat = 0.0;
  double lon = 0.0;
  int elev_m = 0;

  bool operator==(const GeoPoint& o) const noexcept {
    return std::abs(lat - o.lat) <= 1e-9 && std::abs(lon - o.lon) <= 1e-9 && elev_m == o.elev_m;
  }

  geodesy::figure::Geodetic to_geodetic() const noexcept {
    constexpr double deg2rad = std::numbers::pi / 180.0;
    return geodesy::figure::Geodetic{lat * deg2rad, lon * deg2rad, static_cast<double>(elev_m)};
  }

  static GeoPoint from_geodetic(const geodesy::figure::Geodetic& g) noexcept {
    constexpr double rad2deg = 180.0 / std::numbers::pi;
    return GeoPoint{g.latitude * rad2deg, g.longitude * rad2deg, static_cast<int>(std::llround(g.height))};
  }

  geodesy::figure::Vec3 to_ecef() const {
    return geodesy::figure::Ellipsoid::wgs84().cartesian(to_geodetic());
  }

  geodesy::figure::Place to_local_frame() const {
    return geodesy::figure::Place::at(geodesy::figure::Ellipsoid::wgs84(), to_geodetic());
  }
};

struct GeoLocation {
  std::string key;
  std::string name;
  std::string region;
  double lat = 0.0;
  double lon = 0.0;
  int elev_m = 0;
  int default_lodge_cost = 13000;
  int default_food_cost = 6000;
  optimization::event_scheduling::TagMap metadata;

  GeoLocation() = default;
  GeoLocation(std::string k, std::string n, std::string r, double la = 0.0, double lo = 0.0,
              int el = 0, int lodge = 13000, int food = 6000,
              optimization::event_scheduling::TagMap meta = {})
      : key(std::move(k)), name(std::move(n)), region(std::move(r)), lat(la), lon(lo),
        elev_m(el), default_lodge_cost(lodge), default_food_cost(food), metadata(std::move(meta)) {}

  GeoLocation with_info(std::string k, optimization::event_scheduling::TagValue v) const {
    GeoLocation copy = *this;
    copy.metadata[std::move(k)] = std::move(v);
    return copy;
  }

  optimization::event_scheduling::TagValue info(
      const std::string& k,
      const optimization::event_scheduling::TagValue& default_val = std::monostate{}) const {
    auto it = metadata.find(k);
    return it == metadata.end() ? default_val : it->second;
  }

  GeoPoint geo_point() const noexcept { return GeoPoint{lat, lon, elev_m}; }
};

// Spherical great-circle distance (km) on mean Earth radius R = 6371.0088 km.
inline double haversine_km(const GeoLocation& u, const GeoLocation& v) noexcept {
  constexpr double R = 6371.0088;
  constexpr double deg2rad = std::numbers::pi / 180.0;
  const double p1 = u.lat * deg2rad;
  const double p2 = v.lat * deg2rad;
  const double s_lat = std::sin((v.lat - u.lat) * deg2rad * 0.5);
  const double s_lon = std::sin((v.lon - u.lon) * deg2rad * 0.5);
  const double a = s_lat * s_lat + std::cos(p1) * std::cos(p2) * s_lon * s_lon;
  return 2.0 * R * std::asin(std::sqrt(std::clamp(a, 0.0, 1.0)));
}

// Exact WGS84 ellipsoidal geodesic distance (km) via domains/geodesy (Karney 2013).
inline double geodesic_km(const GeoPoint& u, const GeoPoint& v) {
  if (std::abs(u.lat - v.lat) <= 1e-12 && std::abs(u.lon - v.lon) <= 1e-12) return 0.0;
  static const geodesy::geodesic::Geodesic wgs84 = geodesy::geodesic::Geodesic::wgs84();
  return wgs84.inverse_degrees(u.lat, u.lon, v.lat, v.lon).s12 / 1000.0;
}

inline double geodesic_km(const GeoLocation& u, const GeoLocation& v) {
  return geodesic_km(u.geo_point(), v.geo_point());
}

// Sample (segments + 1) WGS84 geodesic arc points as (lat_deg, lon_deg) pairs for GIS line rendering.
inline std::vector<std::pair<double, double>> sample_geodesic_polyline(
    const GeoPoint& u, const GeoPoint& v, std::size_t segments = 10) {
  if (segments == 0 || (std::abs(u.lat - v.lat) <= 1e-9 && std::abs(u.lon - v.lon) <= 1e-9)) {
    return {{u.lat, u.lon}, {v.lat, v.lon}};
  }
  static const geodesy::geodesic::Geodesic wgs84 = geodesy::geodesic::Geodesic::wgs84();
  constexpr double deg2rad = std::numbers::pi / 180.0;
  constexpr double rad2deg = 180.0 / std::numbers::pi;
  const auto line = wgs84.inverse_line(u.lat * deg2rad, u.lon * deg2rad, v.lat * deg2rad, v.lon * deg2rad);
  const auto pts = line.points(static_cast<int>(segments));
  std::vector<std::pair<double, double>> out;
  out.reserve(pts.size());
  for (const auto& p : pts) {
    out.emplace_back(p.lat2 * rad2deg, p.lon2 * rad2deg);
  }
  return out;
}

struct RouteQuery {
  GeoLocation origin;
  GeoLocation destination;
  DateTime departure_dt;
};

struct TransportStrategy {
  std::string origin_key;
  std::string destination_key;
  std::string provider_label;              // Includes staging hub and last-mile operator when applicable
  std::string mode;                        // "transit" | "bus" | "night_bus" | "driving" | "taxi"
  DateTime departure_dt;                   // Departure from origin (or feeder departure to staging hub)
  DateTime arrival_dt;                     // Arrival at destination
  int fare = 0;                            // Monetary fare per traveler in context currency
  double distance_km = 0.0;
  int transfers = 0;
  bool covers_overnight_lodging = false;   // True for sleeper / night bus / overnight ferry (saves 1 hotel night)
  double onboard_fatigue_penalty = 0.0;
  bool is_time_shiftable = false;
  std::vector<std::pair<double, double>> polyline;  // Optional (lat, lon) path coordinates
  std::optional<double> in_vehicle_hours;           // Optional true riding time (excludes hub staging/dinner slack)
  bool staged_at_dest_hub = false;                  // True when trunk stops at destination gateway hub overnight

  double travel_hours() const noexcept {
    return std::max(0.0, diff_hours(arrival_dt, departure_dt));
  }

  double effective_in_vehicle_hours() const noexcept {
    return in_vehicle_hours.has_value() ? std::max(0.0, *in_vehicle_hours) : travel_hours();
  }
};

// Complete 7-attribute sufficient Pareto interface Phi(S):
//   (arrival_timestamp, fare, travel_hours, wait_hours, transfers, -covers_overnight, onboard_fatigue)
// Retaining all strategies non-dominated under Phi(S) guarantees that no downstream Pareto-optimal
// schedule (e.g. sacrificing arrival time for a 23:00 night bus that saves one hotel night) is pruned.
inline std::vector<TransportStrategy> filter_sufficient_pareto_strategies(
    const std::vector<TransportStrategy>& strategies,
    const DateTime& ready_dt) {
  std::vector<TransportStrategy> valid;
  valid.reserve(strategies.size());
  for (const auto& s : strategies) {
    if (s.departure_dt.epoch_seconds >= ready_dt.epoch_seconds - 60) {
      valid.push_back(s);
    }
  }
  if (valid.size() <= 1) return valid;

  std::vector<optimization::problem::CostVector> phis;
  phis.reserve(valid.size());
  for (const auto& s : valid) {
    const double wait_h = std::max(0.0, diff_hours(s.departure_dt, ready_dt));
    phis.push_back({
        static_cast<double>(s.arrival_dt.epoch_seconds),
        static_cast<double>(s.fare),
        round_decimals(s.effective_in_vehicle_hours(), 4),
        round_decimals(wait_h, 4),
        static_cast<double>(s.transfers),
        s.covers_overnight_lodging ? -1.0 : 0.0,
        round_decimals(s.onboard_fatigue_penalty, 4),
    });
  }

  using Sig = std::tuple<std::int64_t, int, std::int64_t, int, bool, std::string>;
  std::set<Sig> seen;
  std::vector<TransportStrategy> kept;
  kept.reserve(valid.size());

  for (std::size_t i = 0; i < valid.size(); ++i) {
    bool dom = false;
    for (std::size_t j = 0; j < valid.size(); ++j) {
      if (i != j && optimization::problem::dominates(phis[j], phis[i], 1e-6)) {
        dom = true;
        break;
      }
    }
    if (dom) continue;

    const auto& s_i = valid[i];
    const Sig sig{
        round_half_even_i64(phis[i][0]),
        s_i.fare,
        round_half_even_i64(phis[i][2] * 100.0),
        s_i.transfers,
        s_i.covers_overnight_lodging,
        s_i.mode,
    };
    if (seen.insert(sig).second) {
      kept.push_back(s_i);
    }
  }
  return kept;
}

// Pure route-search operator protocol.
// Resolves point-query route-searcher myopia by scanning immediate readiness PLUS later-day/night-bus probes
// over [t_ready, t_ready + 24h] and filtering only by the 7-attribute sufficient Pareto interface Phi(S).
class RouteSearchOperator {
 public:
  virtual ~RouteSearchOperator() = default;

  virtual std::vector<TransportStrategy> search_at_time(const RouteQuery& query) const = 0;

  virtual std::optional<double> max_overnight_wait_hours() const {
    return std::nullopt;
  }

  virtual std::vector<TransportStrategy> search_same_day_horizon(
      const GeoLocation& origin,
      const GeoLocation& destination,
      const DateTime& ready_dt,
      const std::vector<double>& probe_hours = {13.0, 17.0, 22.5}) const {
    std::vector<TransportStrategy> candidates = search_at_time(RouteQuery{origin, destination, ready_dt});
    const DateTime day0 = ready_dt.day_start();
    const double ready_h = ready_dt.hour_of_day();
    for (double ph : probe_hours) {
      if (ph > ready_h + 0.75) {
        const DateTime p_dt = day0.add_hours(ph);
        auto more = search_at_time(RouteQuery{origin, destination, p_dt});
        candidates.insert(candidates.end(), more.begin(), more.end());
      }
    }
    if (const auto cap = max_overnight_wait_hours(); cap.has_value()) {
      std::vector<TransportStrategy> filtered;
      filtered.reserve(candidates.size());
      for (auto& s : candidates) {
        if (!s.covers_overnight_lodging || diff_hours(s.departure_dt, ready_dt) <= *cap + 1e-6) {
          filtered.push_back(std::move(s));
        }
      }
      candidates = std::move(filtered);
    }
    return filter_sufficient_pareto_strategies(candidates, ready_dt);
  }

  // Optional (hub_name, hub_lodge_cost) when overnight staging occurs at destination's gateway hub.
  virtual std::optional<std::pair<std::string, std::optional<int>>> gateway_hub_stay_info(
      const GeoLocation& /*destination*/) const {
    return std::nullopt;
  }

  // Optional daytime trunk arrival terminating at destination's gateway hub without evening last-mile feeder.
  virtual std::vector<TransportStrategy> search_hub_staged_arrival(const RouteQuery& /*query*/) const {
    return {};
  }

  // Optional morning last-mile feeder legs (wake_hour, strategy) from destination's gateway hub to destination.
  virtual std::vector<std::pair<double, TransportStrategy>> build_morning_inbound_feeders(
      const GeoLocation& /*destination*/,
      const DateTime& /*next_day_midnight*/,
      double /*earliest_activity_hour*/,
      double /*latest_activity_hour*/) const {
    return {};
  }
};

}  // namespace optimization::event_scheduling::travel_route
