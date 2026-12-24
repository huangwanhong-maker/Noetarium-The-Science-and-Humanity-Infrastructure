// Catchment-gateway multi-modal route operator G(A) and time-bucketed horizon cache.
//
// Pure domain implementation: road distances default to analytic Haversine circuity and accept an optional
// injected RoadResolver callback (so effectful edge layers such as OSRM or pre-fetched road tables can be
// supplied without introducing any network I/O inside the domain).

#pragma once

#include <optimization/event_scheduling/travel_route/transport.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace optimization::event_scheduling::travel_route {

// Links a rural or mountain POI to its reachable regional rail/night-bus gateway hub G(A):
//   - Outbound staging: POI -> Hub before `last_outbound_hour` so travelers can board a late-night trunk service.
//   - Inbound last-mile: Hub -> POI via discrete scheduled feeder departures or optional station-taxi fallback.
struct GatewayConnectorSpec {
  std::string site_key;
  std::string hub_name;
  std::string bus_operator;
  double bus_duration_hours = 0.5;
  int bus_fare = 0;
  std::vector<double> inbound_departures;      // Scheduled Hub -> POI departure hours (empty => taxi-only!)
  double last_outbound_hour = 18.5;            // Latest POI -> Hub feeder departure hour
  std::optional<double> taxi_duration_hours;
  std::optional<int> taxi_total_vehicle_cost;
  int access_facility_fare = 0;                // Optional mandatory ropeway/cablecar/lift one-way fare
  std::optional<int> hub_lodge_cost;           // Optional hotel cost when staying overnight at gateway hub
};

// Verified direct local/regional transit or taxi corridor between two specific sites
// (eliminates synthetic double-gateway inflation on intra-cluster hops such as Amaharashi <-> Himi).
struct DirectCorridorSpec {
  std::string origin_key;
  std::string destination_key;
  std::string provider_label;
  std::string mode = "transit";
  double duration_hours = 0.5;
  int fare = 300;                              // Per-person fare (or vehicle fare if split_across_travelers=true)
  int transfers = 0;
  double distance_km = 15.0;
  double earliest_dep_hour = 6.5;
  double latest_dep_hour = 20.5;
  int headway_minutes = 30;
  double fatigue_penalty = 0.0;
  bool split_across_travelers = false;
  bool bidirectional = true;
};

struct RoadSegmentEstimate {
  double distance_km = 0.0;
  double drive_hours = 0.0;
  std::vector<std::pair<double, double>> polyline;
};

using RoadResolverFn = std::function<RoadSegmentEstimate(const GeoLocation&, const GeoLocation&)>;
using FerryPredicateFn = std::function<bool(const GeoLocation&, const GeoLocation&)>;
using NightBusCorridorFn = std::function<bool(const GeoLocation&, const GeoLocation&)>;
using ShinkansenCorridorFn = std::function<bool(const GeoLocation&, const GeoLocation&)>;

inline RoadSegmentEstimate default_haversine_road_resolver(const GeoLocation& u, const GeoLocation& v) {
  const double geo_km = haversine_km(u, v);
  const double km = round_decimals(geo_km * 1.36, 1);
  const double hrs = round_decimals((geo_km * 1.36) / 54.0, 2);
  return RoadSegmentEstimate{km, hrs, {{u.lat, u.lon}, {v.lat, v.lon}}};
}

// Configurable transport-regime parameters (defaults calibrated for inter-regional rail/highway/night-bus corridors).
struct MultiModalRegimeConfig {
  double long_haul_km = 210.0;
  double regional_km = 80.0;
  double local_direct_km = 45.0;
  double long_haul_speed_kmh = 112.0;
  double long_haul_fare_per_km = 34.0;
  std::string long_haul_label = "Shinkansen/LtdExp";
  double regional_speed_kmh = 66.0;
  double regional_fare_per_km = 28.5;
  std::string regional_label = "JR-RegionalExp";
  double local_speed_kmh = 46.0;
  double local_fare_per_km = 24.0;
  std::string local_label = "LocalRail";
  int trunk_base_fare = 450;
  double day_curfew_dep_hour = 20.5;
  double day_bus_min_km = 140.0;
  double day_bus_max_dep_hour = 17.5;
  double day_bus_duration_factor = 1.16;
  int day_bus_base_fare = 700;
  double day_bus_fare_per_km = 17.5;
  double day_bus_fatigue_penalty = 0.4;
  std::string day_bus_label = "DayHighwayBus";
  double night_bus_min_km = 180.0;
  double night_bus_long_km = 480.0;
  double night_bus_std_dep_hour = 23.0;
  double night_bus_long_dep_hour = 22.25;
  double night_bus_min_stage_hour = 16.5;
  double night_bus_min_travel_hours = 7.25;
  double night_bus_max_travel_hours = 9.25;
  double night_bus_drive_factor = 1.25;
  double night_bus_extra_hours = 1.2;
  int night_bus_base_fare = 1200;
  double night_bus_fare_per_km = 15.0;
  double night_bus_fatigue_penalty = 3.2;
  std::string night_bus_label = "NightBus";
  int ferry_surcharge = 3800;
  double ferry_extra_hours = 1.8;
  double rail_transfer_buffer_hours = 0.15;
  double inbound_bus_transfer_buffer_hours = 0.15;
  double taxi_trigger_wait_hours = 0.9;
  int high_elev_feeder_threshold_m = 1200;
  double high_elev_feeder_hours = 0.45;
  bool accurate_staged_in_vehicle_hours = false;  // When true, sets in_vehicle_hours excluding hub dinner slack
  bool stage_overnight_at_hub = false;            // When true, late arrivals stay at gateway hub + morning feeder
  double max_night_bus_wait_hours = 18.0;         // Max pre-night-bus idle wait hours
  double non_shinkansen_long_speed_kmh = 68.0;
  double non_shinkansen_long_fare_per_km = 29.0;
  std::string non_shinkansen_long_label = "JR-LtdExp/Local";
};

class GatewayHorizonMultiModalOperator final : public RouteSearchOperator {
 public:
  explicit GatewayHorizonMultiModalOperator(
      std::unordered_map<std::string, GatewayConnectorSpec> gateway_registry = {},
      bool enable_night_bus = true,
      bool enable_last_mile_taxi = true,
      int num_travelers = 2,
      RoadResolverFn road_resolver = default_haversine_road_resolver,
      FerryPredicateFn ferry_predicate = nullptr,
      MultiModalRegimeConfig config = {},
      std::vector<DirectCorridorSpec> direct_corridors = {},
      NightBusCorridorFn night_bus_predicate = nullptr,
      ShinkansenCorridorFn shinkansen_predicate = nullptr)
      : gateways_(std::move(gateway_registry)),
        enable_night_bus_(enable_night_bus),
        enable_last_mile_taxi_(enable_last_mile_taxi),
        num_travelers_(std::max(1, num_travelers)),
        road_resolver_(road_resolver ? std::move(road_resolver) : default_haversine_road_resolver),
        ferry_predicate_(std::move(ferry_predicate)),
        cfg_(std::move(config)),
        night_bus_predicate_(std::move(night_bus_predicate)),
        shinkansen_predicate_(std::move(shinkansen_predicate)) {
    for (const auto& c : direct_corridors) {
      corridors_[{c.origin_key, c.destination_key}].push_back(c);
      if (c.bidirectional) {
        DirectCorridorSpec rev = c;
        std::swap(rev.origin_key, rev.destination_key);
        corridors_[{rev.origin_key, rev.destination_key}].push_back(std::move(rev));
      }
    }
  }

  std::vector<TransportStrategy> search_at_time(const RouteQuery& query) const override {
    const GeoLocation& u = query.origin;
    const GeoLocation& v = query.destination;
    const DateTime day_base = query.departure_dt.day_start();
    const double q_hour = query.departure_dt.hour_of_day();

    std::vector<TransportStrategy> raw_out;
    bool has_direct_corridor = false;

    // 0. Verified direct local/regional daytime corridors (never suppresses long-haul overnight night buses!).
    if (auto cit = corridors_.find({u.key, v.key}); cit != corridors_.end()) {
      for (const auto& c : cit->second) {
        if (q_hour > c.latest_dep_hour + 1e-6) continue;
        const int dep_min = std::max(
            static_cast<int>(round_half_even_i64(c.earliest_dep_hour * 60.0)),
            static_cast<int>(std::ceil(q_hour * 60.0 / static_cast<double>(std::max(1, c.headway_minutes)))) *
                std::max(1, c.headway_minutes));
        if (static_cast<double>(dep_min) / 60.0 > c.latest_dep_hour + 1e-6) continue;
        const DateTime dep_dt = day_base.add_minutes(dep_min);
        const DateTime arr_dt = dep_dt.add_hours(c.duration_hours);
        const int eff_fare = c.split_across_travelers
                                 ? static_cast<int>(round_half_even_i64(
                                       static_cast<double>(c.fare) / static_cast<double>(num_travelers_)))
                                 : c.fare;
        raw_out.push_back(TransportStrategy{
            u.key, v.key, c.provider_label, c.mode, dep_dt, arr_dt, eff_fare, c.distance_km,
            c.transfers, false, c.fatigue_penalty, false, {{u.lat, u.lon}, {v.lat, v.lon}}, c.duration_hours, false});
        has_direct_corridor = true;
      }
    }

    const RoadSegmentEstimate road = resolve_road(u, v);
    const bool is_ferry = ferry_predicate_ ? ferry_predicate_(u, v) : false;

    const auto [u_gw, out_feeder_h, out_feeder_fare] = outbound_feeder(u);

    // 1. Daytime trunk regimes (respecting rural POI's outbound feeder cutoff `last_outbound_hour`).
    const bool can_leave_rural_day = (!u_gw) || (q_hour <= u_gw->last_outbound_hour + 1e-6);
    if (!has_direct_corridor && q_hour <= cfg_.day_curfew_dep_hour && can_leave_rural_day) {
      const auto [spd, f_km, tr, tag] = trunk_regime(u, v, road.distance_km);

      const int q_min = std::max(360, static_cast<int>(std::ceil(q_hour * 60.0 / 30.0)) * 30);
      const DateTime dep_dt = day_base.add_minutes(q_min);
      const double trunk_h =
          out_feeder_h + road.distance_km / spd + (is_ferry ? cfg_.ferry_extra_hours : cfg_.rail_transfer_buffer_hours);
      const DateTime hub_arr = dep_dt.add_hours(trunk_h);
      const int trunk_fare = round_nearest_hundred(
          cfg_.trunk_base_fare + road.distance_km * f_km + out_feeder_fare + (is_ferry ? cfg_.ferry_surcharge : 0));

      for (auto st_item : attach_inbound_gateway(hub_arr, v, trunk_fare, tr, tag, dep_dt, road.distance_km,
                                                 /*covers_overnight=*/false, 0.0, road.polyline)) {
        st_item.origin_key = u.key;
        raw_out.push_back(std::move(st_item));
      }

      if (road.distance_km >= cfg_.day_bus_min_km && !is_ferry && q_hour <= cfg_.day_bus_max_dep_hour) {
        const int bus_min = std::max(420, static_cast<int>(std::ceil(q_hour * 60.0 / 60.0)) * 60);
        const DateTime bus_dep = day_base.add_minutes(bus_min);
        const DateTime bus_hub_arr = bus_dep.add_hours(out_feeder_h + road.drive_hours * cfg_.day_bus_duration_factor);
        const int bus_fare = round_nearest_hundred(
            cfg_.day_bus_base_fare + road.distance_km * cfg_.day_bus_fare_per_km + out_feeder_fare);
        for (auto st_item : attach_inbound_gateway(bus_hub_arr, v, bus_fare, 1, cfg_.day_bus_label, bus_dep,
                                                   road.distance_km, /*covers_overnight=*/false,
                                                   cfg_.day_bus_fatigue_penalty, road.polyline)) {
          st_item.origin_key = u.key;
          raw_out.push_back(std::move(st_item));
        }
      }
    }

    // 2. Gateway-staged overnight night-bus regime (respecting optional verified corridor predicate).
    const bool allow_nb_corridor = (!night_bus_predicate_) || night_bus_predicate_(u, v);
    if (enable_night_bus_ && allow_nb_corridor && road.distance_km >= cfg_.night_bus_min_km && !is_ferry &&
        q_hour <= cfg_.night_bus_std_dep_hour) {
      const double nb_hub_dep_h =
          road.distance_km <= cfg_.night_bus_long_km ? cfg_.night_bus_std_dep_hour : cfg_.night_bus_long_dep_hour;

      std::optional<double> eff_dep_h;
      std::string stage_prefix;
      if (u_gw) {
        if (q_hour <= u_gw->last_outbound_hour + 1e-6) {
          eff_dep_h = std::min(std::max(q_hour, cfg_.night_bus_min_stage_hour), u_gw->last_outbound_hour);
          stage_prefix = "Stage[" + u_gw->hub_name + "]+";
        }
      } else if (q_hour <= nb_hub_dep_h + 1e-6) {
        eff_dep_h = nb_hub_dep_h;
      }

      if (eff_dep_h.has_value() && (*eff_dep_h - q_hour) <= cfg_.max_night_bus_wait_hours + 1e-6) {
        const DateTime eff_dep_dt = day_base.add_hours(*eff_dep_h);
        const DateTime nb_hub_dep_dt = day_base.add_hours(nb_hub_dep_h);
        const double nb_travel_h = std::clamp(
            road.drive_hours * cfg_.night_bus_drive_factor + cfg_.night_bus_extra_hours,
            cfg_.night_bus_min_travel_hours,
            cfg_.night_bus_max_travel_hours);
        const DateTime nb_hub_arr = nb_hub_dep_dt.add_hours(nb_travel_h);
        const int nb_fare = round_nearest_hundred(
            cfg_.night_bus_base_fare + road.distance_km * cfg_.night_bus_fare_per_km + out_feeder_fare);
        for (auto st_item : attach_inbound_gateway(nb_hub_arr, v, nb_fare, (u_gw ? 1 : 0),
                                                   stage_prefix + cfg_.night_bus_label, eff_dep_dt,
                                                   road.distance_km, /*covers_overnight=*/true,
                                                   cfg_.night_bus_fatigue_penalty, road.polyline)) {
          st_item.origin_key = u.key;
          if (cfg_.accurate_staged_in_vehicle_hours) {
            const double in_leg_h = std::max(0.0, diff_hours(st_item.arrival_dt, nb_hub_arr));
            st_item.in_vehicle_hours = out_feeder_h + nb_travel_h + std::min(in_leg_h, 2.0);
          }
          raw_out.push_back(std::move(st_item));
        }
      }
    }

    return filter_sufficient_pareto_strategies(raw_out, query.departure_dt);
  }

  std::optional<double> max_overnight_wait_hours() const override {
    return cfg_.max_night_bus_wait_hours;
  }

  std::optional<std::pair<std::string, std::optional<int>>> gateway_hub_stay_info(
      const GeoLocation& destination) const override {
    if (!cfg_.stage_overnight_at_hub) return std::nullopt;
    const GatewayConnectorSpec* gw = find_gateway(destination.key);
    if (!gw) return std::nullopt;
    return std::make_pair(gw->hub_name, gw->hub_lodge_cost);
  }

  std::vector<TransportStrategy> search_hub_staged_arrival(const RouteQuery& query) const override {
    if (!cfg_.stage_overnight_at_hub) return {};
    const GeoLocation& u = query.origin;
    const GeoLocation& v = query.destination;
    const GatewayConnectorSpec* v_gw = find_gateway(v.key);
    if (!v_gw) return {};

    const DateTime day_base = query.departure_dt.day_start();
    const double q_hour = query.departure_dt.hour_of_day();
    const auto [u_gw, out_feeder_h, out_feeder_fare] = outbound_feeder(u);
    const bool can_leave_rural_day = (!u_gw) || (q_hour <= u_gw->last_outbound_hour + 1e-6);
    if (q_hour > cfg_.day_curfew_dep_hour || !can_leave_rural_day) return {};

    const RoadSegmentEstimate road = resolve_road(u, v);
    const bool is_ferry = ferry_predicate_ ? ferry_predicate_(u, v) : false;
    const auto [spd, f_km, tr, tag] = trunk_regime(u, v, road.distance_km);

    const int q_min = std::max(360, static_cast<int>(std::ceil(q_hour * 60.0 / 30.0)) * 30);
    const DateTime dep_dt = day_base.add_minutes(q_min);
    const double trunk_h =
        out_feeder_h + road.distance_km / spd + (is_ferry ? cfg_.ferry_extra_hours : cfg_.rail_transfer_buffer_hours);
    const DateTime hub_arr = dep_dt.add_hours(trunk_h);
    const int trunk_fare = round_nearest_hundred(
        cfg_.trunk_base_fare + road.distance_km * f_km + out_feeder_fare + (is_ferry ? cfg_.ferry_surcharge : 0));

    std::vector<TransportStrategy> raw;
    raw.push_back(TransportStrategy{
        u.key, v.key, tag + "->[" + v_gw->hub_name + "]", "transit", dep_dt, hub_arr, trunk_fare, road.distance_km,
        tr, false, 0.0, false, road.polyline,
        cfg_.accurate_staged_in_vehicle_hours ? std::optional<double>(trunk_h) : std::nullopt, true});

    if (road.distance_km >= cfg_.day_bus_min_km && !is_ferry && q_hour <= cfg_.day_bus_max_dep_hour) {
      const int bus_min = std::max(420, static_cast<int>(std::ceil(q_hour * 60.0 / 60.0)) * 60);
      const DateTime bus_dep = day_base.add_minutes(bus_min);
      const double bus_h = out_feeder_h + road.drive_hours * cfg_.day_bus_duration_factor;
      const DateTime bus_hub_arr = bus_dep.add_hours(bus_h);
      const int bus_fare = round_nearest_hundred(
          cfg_.day_bus_base_fare + road.distance_km * cfg_.day_bus_fare_per_km + out_feeder_fare);
      raw.push_back(TransportStrategy{
          u.key, v.key, cfg_.day_bus_label + "->[" + v_gw->hub_name + "]", "bus", bus_dep, bus_hub_arr, bus_fare,
          road.distance_km, 1, false, cfg_.day_bus_fatigue_penalty, false, road.polyline,
          cfg_.accurate_staged_in_vehicle_hours ? std::optional<double>(bus_h) : std::nullopt, true});
    }
    return filter_sufficient_pareto_strategies(raw, query.departure_dt);
  }

  std::vector<std::pair<double, TransportStrategy>> build_morning_inbound_feeders(
      const GeoLocation& destination,
      const DateTime& next_day_midnight,
      double earliest_activity_hour,
      double latest_activity_hour) const override {
    if (!cfg_.stage_overnight_at_hub) return {};
    const GatewayConnectorSpec* gw = find_gateway(destination.key);
    if (!gw) return {};

    std::vector<std::pair<double, TransportStrategy>> out;
    std::vector<double> valid_buses;
    for (double bh : gw->inbound_departures) {
      if (bh + gw->bus_duration_hours <= latest_activity_hour + 1e-6) valid_buses.push_back(bh);
    }

    std::vector<double> chosen_buses;
    if (!valid_buses.empty()) {
      std::optional<double> best_before;
      std::optional<double> first_after;
      for (double bh : valid_buses) {
        if (bh + gw->bus_duration_hours <= earliest_activity_hour + 0.15) {
          if (!best_before.has_value() || bh > *best_before) best_before = bh;
        } else {
          if (!first_after.has_value() || bh < *first_after) first_after = bh;
        }
      }
      if (best_before.has_value()) chosen_buses.push_back(*best_before);
      if (first_after.has_value()) {
        if (chosen_buses.empty() ||
            (earliest_activity_hour - (chosen_buses[0] + gw->bus_duration_hours)) > 0.45) {
          chosen_buses.push_back(*first_after);
        }
      }
      for (double bh : chosen_buses) {
        const DateTime dep_dt = next_day_midnight.add_hours(bh);
        const DateTime arr_dt = dep_dt.add_hours(gw->bus_duration_hours);
        out.emplace_back(bh, TransportStrategy{
                                 destination.key, destination.key, gw->hub_name + "->" + gw->bus_operator,
                                 "last_mile_feeder", dep_dt, arr_dt, gw->bus_fare + gw->access_facility_fare,
                                 0.0, 1, false, 0.0, false, {}, gw->bus_duration_hours, false});
      }
    }

    double earliest_bus_arr = 99.0;
    for (double bh : chosen_buses) earliest_bus_arr = std::min(earliest_bus_arr, bh + gw->bus_duration_hours);
    const bool want_morning_taxi = valid_buses.empty() || (earliest_bus_arr > earliest_activity_hour + 0.6);
    if (want_morning_taxi && enable_last_mile_taxi_ && gw->taxi_duration_hours.has_value() &&
        gw->taxi_total_vehicle_cost.has_value()) {
      const double taxi_dep_h = std::max(6.0, earliest_activity_hour - *gw->taxi_duration_hours);
      if (taxi_dep_h + *gw->taxi_duration_hours <= latest_activity_hour + 1e-6) {
        const DateTime dep_dt = next_day_midnight.add_hours(taxi_dep_h);
        const DateTime arr_dt = dep_dt.add_hours(*gw->taxi_duration_hours);
        const int taxi_pp = static_cast<int>(round_half_even_i64(
            static_cast<double>(*gw->taxi_total_vehicle_cost) / static_cast<double>(num_travelers_)));
        out.emplace_back(taxi_dep_h, TransportStrategy{
                                         destination.key, destination.key, gw->hub_name + " AM Taxi",
                                         "last_mile_feeder", dep_dt, arr_dt, taxi_pp + gw->access_facility_fare,
                                         0.0, 0, false, 0.0, false, {}, *gw->taxi_duration_hours, false});
      }
    }
    return out;
  }

 private:
  std::tuple<const GatewayConnectorSpec*, double, int> outbound_feeder(const GeoLocation& u) const {
    const GatewayConnectorSpec* u_gw = find_gateway(u.key);
    if (u_gw) {
      if (u_gw->inbound_departures.empty() && u_gw->taxi_duration_hours.has_value() &&
          u_gw->taxi_total_vehicle_cost.has_value()) {
        const int fare = static_cast<int>(round_half_even_i64(
                             static_cast<double>(*u_gw->taxi_total_vehicle_cost) / static_cast<double>(num_travelers_))) +
                         u_gw->access_facility_fare;
        return {u_gw, *u_gw->taxi_duration_hours, fare};
      }
      return {u_gw, u_gw->bus_duration_hours, u_gw->bus_fare + u_gw->access_facility_fare};
    }
    const double h = u.elev_m >= cfg_.high_elev_feeder_threshold_m ? cfg_.high_elev_feeder_hours : 0.0;
    return {nullptr, h, 0};
  }

  std::tuple<double, double, int, std::string> trunk_regime(const GeoLocation& u, const GeoLocation& v,
                                                            double road_km) const {
    if (road_km >= cfg_.long_haul_km) {
      if (!shinkansen_predicate_ || shinkansen_predicate_(u, v)) {
        return {cfg_.long_haul_speed_kmh, cfg_.long_haul_fare_per_km, 1, cfg_.long_haul_label};
      }
      return {cfg_.non_shinkansen_long_speed_kmh, cfg_.non_shinkansen_long_fare_per_km, 2,
              cfg_.non_shinkansen_long_label};
    }
    if (road_km >= cfg_.regional_km) {
      return {cfg_.regional_speed_kmh, cfg_.regional_fare_per_km, 1, cfg_.regional_label};
    }
    return {cfg_.local_speed_kmh, cfg_.local_fare_per_km, road_km < cfg_.local_direct_km ? 0 : 1, cfg_.local_label};
  }
  const GatewayConnectorSpec* find_gateway(const std::string& key) const {
    auto it = gateways_.find(key);
    return it == gateways_.end() ? nullptr : &it->second;
  }

  RoadSegmentEstimate resolve_road(const GeoLocation& u, const GeoLocation& v) const {
    const auto pkey = std::make_pair(u.key, v.key);
    auto it = road_cache_.find(pkey);
    if (it != road_cache_.end()) return it->second;
    RoadSegmentEstimate est = road_resolver_(u, v);
    road_cache_.emplace(pkey, est);
    return est;
  }

  std::vector<TransportStrategy> attach_inbound_gateway(
      const DateTime& hub_arr_dt,
      const GeoLocation& dest,
      int base_fare,
      int base_transfers,
      const std::string& base_label,
      const DateTime& dep_dt,
      double road_km,
      bool covers_overnight,
      double fatigue_pen,
      const std::vector<std::pair<double, double>>& poly) const {
    const GatewayConnectorSpec* gw = find_gateway(dest.key);
    const std::string mode_str = covers_overnight ? "night_bus" : "transit";
    if (!gw) {
      return {TransportStrategy{
          "", dest.key, base_label, mode_str, dep_dt, hub_arr_dt, base_fare, road_km,
          base_transfers, covers_overnight, fatigue_pen, false, poly, std::nullopt, false}};
    }

    std::vector<TransportStrategy> out;
    const DateTime day0 = hub_arr_dt.day_start();
    const double arr_h = hub_arr_dt.hour_of_day();

    std::optional<double> next_bus_h;
    for (double bh : gw->inbound_departures) {
      if (bh >= arr_h + cfg_.inbound_bus_transfer_buffer_hours) {
        if (!next_bus_h.has_value() || bh < *next_bus_h) next_bus_h = bh;
      }
    }

    bool need_taxi = false;
    if (next_bus_h.has_value()) {
      const DateTime final_arr = day0.add_hours(*next_bus_h + gw->bus_duration_hours);
      out.push_back(TransportStrategy{
          "", dest.key, base_label + "+" + gw->bus_operator, mode_str, dep_dt, final_arr,
          base_fare + gw->bus_fare + gw->access_facility_fare, road_km, base_transfers + 1, covers_overnight,
          fatigue_pen, false, poly, std::nullopt, false});
      need_taxi = (*next_bus_h - arr_h) >= cfg_.taxi_trigger_wait_hours;
    } else {
      need_taxi = true;
    }

    if (need_taxi && enable_last_mile_taxi_ && gw->taxi_duration_hours.has_value() &&
        gw->taxi_total_vehicle_cost.has_value()) {
      const int taxi_pp = static_cast<int>(round_half_even_i64(
          static_cast<double>(*gw->taxi_total_vehicle_cost) / static_cast<double>(num_travelers_)));
      const DateTime final_taxi_arr = hub_arr_dt.add_hours(*gw->taxi_duration_hours);
      out.push_back(TransportStrategy{
          "", dest.key, base_label + "+" + gw->hub_name + "Taxi", mode_str, dep_dt, final_taxi_arr,
          base_fare + taxi_pp + gw->access_facility_fare, road_km, base_transfers + 1, covers_overnight,
          fatigue_pen, false, poly, std::nullopt, false});
    }
    return out;
  }

  std::unordered_map<std::string, GatewayConnectorSpec> gateways_;
  bool enable_night_bus_;
  bool enable_last_mile_taxi_;
  int num_travelers_;
  RoadResolverFn road_resolver_;
  FerryPredicateFn ferry_predicate_;
  MultiModalRegimeConfig cfg_;
  NightBusCorridorFn night_bus_predicate_;
  ShinkansenCorridorFn shinkansen_predicate_;
  std::map<std::pair<std::string, std::string>, std::vector<DirectCorridorSpec>> corridors_;
  mutable std::map<std::pair<std::string, std::string>, RoadSegmentEstimate> road_cache_;
};

// Time-bucketed calendar-aware cache wrapper around any RouteSearchOperator.
class CachedHorizonRouteOperator final : public RouteSearchOperator {
 public:
  explicit CachedHorizonRouteOperator(
      std::shared_ptr<const RouteSearchOperator> delegate,
      int bucket_minutes = 30,
      std::set<std::string> holiday_dates = {})
      : delegate_(std::move(delegate)),
        bucket_minutes_(std::max(1, bucket_minutes)),
        holiday_dates_(std::move(holiday_dates)) {}

  std::size_t api_calls() const noexcept { return api_calls_; }
  std::size_t cache_hits() const noexcept { return cache_hits_; }

  std::optional<double> max_overnight_wait_hours() const override {
    return delegate_->max_overnight_wait_hours();
  }

  std::optional<std::pair<std::string, std::optional<int>>> gateway_hub_stay_info(
      const GeoLocation& destination) const override {
    return delegate_->gateway_hub_stay_info(destination);
  }

  std::vector<std::pair<double, TransportStrategy>> build_morning_inbound_feeders(
      const GeoLocation& destination,
      const DateTime& next_day_midnight,
      double earliest_activity_hour,
      double latest_activity_hour) const override {
    return delegate_->build_morning_inbound_feeders(
        destination, next_day_midnight, earliest_activity_hour, latest_activity_hour);
  }

  std::vector<TransportStrategy> search_hub_staged_arrival(const RouteQuery& query) const override {
    const DateTime day0 = query.departure_dt.day_start();
    const double mins_since_midnight =
        static_cast<double>(query.departure_dt.epoch_seconds - day0.epoch_seconds) / 60.0;
    const int q_min = static_cast<int>(
        std::ceil((mins_since_midnight - 1e-6) / static_cast<double>(bucket_minutes_)) * bucket_minutes_);
    const CacheKey ckey{query.origin.key, query.destination.key, day_type(query.departure_dt), q_min};

    const std::vector<TransportStrategy>* proto_list = nullptr;
    auto it = hub_cache_.find(ckey);
    if (it != hub_cache_.end()) {
      ++cache_hits_;
      proto_list = &it->second;
    } else {
      ++api_calls_;
      const DateTime b_dt = day0.add_minutes(q_min);
      auto res = delegate_->search_hub_staged_arrival(RouteQuery{query.origin, query.destination, b_dt});
      auto [ins_it, _] = hub_cache_.emplace(ckey, std::move(res));
      proto_list = &ins_it->second;
    }

    std::vector<TransportStrategy> out;
    out.reserve(proto_list->size());
    for (const auto& s : *proto_list) {
      const DateTime p_day0 = s.departure_dt.day_start();
      const std::int64_t shift_sec = day0.epoch_seconds - p_day0.epoch_seconds;
      const DateTime dep = s.departure_dt.add_seconds(shift_sec);
      const DateTime arr = s.arrival_dt.add_seconds(shift_sec);
      if (dep.epoch_seconds >= query.departure_dt.epoch_seconds - 60) {
        TransportStrategy shifted = s;
        shifted.departure_dt = dep;
        shifted.arrival_dt = arr;
        out.push_back(std::move(shifted));
      }
    }
    return out;
  }

  std::vector<TransportStrategy> search_at_time(const RouteQuery& query) const override {
    const DateTime day0 = query.departure_dt.day_start();
    const double mins_since_midnight =
        static_cast<double>(query.departure_dt.epoch_seconds - day0.epoch_seconds) / 60.0;
    const int q_min = static_cast<int>(
        std::ceil((mins_since_midnight - 1e-6) / static_cast<double>(bucket_minutes_)) * bucket_minutes_);
    const CacheKey ckey{query.origin.key, query.destination.key, day_type(query.departure_dt), q_min};

    const std::vector<TransportStrategy>* proto_list = nullptr;
    auto it = cache_.find(ckey);
    if (it != cache_.end()) {
      ++cache_hits_;
      proto_list = &it->second;
    } else {
      ++api_calls_;
      const DateTime b_dt = day0.add_minutes(q_min);
      auto res = delegate_->search_at_time(RouteQuery{query.origin, query.destination, b_dt});
      auto [ins_it, _] = cache_.emplace(ckey, std::move(res));
      proto_list = &ins_it->second;
    }

    std::vector<TransportStrategy> out;
    out.reserve(proto_list->size());
    for (const auto& s : *proto_list) {
      const DateTime p_day0 = s.departure_dt.day_start();
      const std::int64_t shift_sec = day0.epoch_seconds - p_day0.epoch_seconds;
      const DateTime dep = s.departure_dt.add_seconds(shift_sec);
      const DateTime arr = s.arrival_dt.add_seconds(shift_sec);
      if (dep.epoch_seconds >= query.departure_dt.epoch_seconds - 60) {
        TransportStrategy shifted = s;
        shifted.departure_dt = dep;
        shifted.arrival_dt = arr;
        out.push_back(std::move(shifted));
      }
    }
    return out;
  }

 private:
  using CacheKey = std::tuple<std::string, std::string, std::string, int>;

  std::string day_type(const DateTime& dt) const {
    const CivilDate d = dt.date();
    if (d.weekday() >= 5 || holiday_dates_.contains(d.to_iso())) return "hol";
    return "wkd";
  }

  std::shared_ptr<const RouteSearchOperator> delegate_;
  int bucket_minutes_;
  std::set<std::string> holiday_dates_;
  mutable std::map<CacheKey, std::vector<TransportStrategy>> cache_;
  mutable std::map<CacheKey, std::vector<TransportStrategy>> hub_cache_;
  mutable std::size_t api_calls_ = 0;
  mutable std::size_t cache_hits_ = 0;
};

}  // namespace optimization::event_scheduling::travel_route
