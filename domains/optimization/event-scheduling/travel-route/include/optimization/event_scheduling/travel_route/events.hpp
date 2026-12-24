// Concrete travel-route events: OvernightStayEvent, MoveEvent, ActivityEvent,
// SiteVisitActivity, MountainClimbActivity, and MarkDepotReturnEvent.

#pragma once

#include <optimization/event_scheduling/event.hpp>
#include <optimization/event_scheduling/travel_route/context.hpp>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace optimization::event_scheduling::travel_route {

inline std::string fmt_h(double h) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.1f", h);
  return std::string(buf);
}

// Spatial base class for travel-route events exposing WGS84 geo-position (lat, lon, elev_m).
class SpatialTravelEvent : public TravelEvent {
 public:
  virtual std::optional<GeoPoint> geo_position(const TravelStaticContext& /*static_ctx*/) const {
    return std::nullopt;
  }
  virtual std::optional<GeoPoint> start_geo_position(const TravelStaticContext& static_ctx) const {
    return geo_position(static_ctx);
  }
  virtual std::optional<GeoPoint> end_geo_position(const TravelStaticContext& static_ctx) const {
    return geo_position(static_ctx);
  }

  TagMap schedule_annotations(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    const auto& st = ctx_before.env();
    const auto t0 = scheduled_start_time(ctx_before, state_after);
    const auto t1 = scheduled_end_time(ctx_before, state_after);
    TagMap ann;
    ann["start_date"] = st.date_at(t0.period);
    ann["end_date"] = st.date_at(t1.period);
    if (const auto pt = geo_position(st); pt.has_value()) {
      ann["lat"] = round_decimals(pt->lat, 6);
      ann["lon"] = round_decimals(pt->lon, 6);
      ann["elev_m"] = static_cast<std::int64_t>(pt->elev_m);
    }
    const auto p0 = start_geo_position(st);
    const auto p1 = end_geo_position(st);
    if (p0.has_value() && p1.has_value() &&
        (std::abs(p0->lat - p1->lat) > 1e-9 || std::abs(p0->lon - p1->lon) > 1e-9)) {
      ann["origin_lat"] = round_decimals(p0->lat, 6);
      ann["origin_lon"] = round_decimals(p0->lon, 6);
      ann["dest_lat"] = round_decimals(p1->lat, 6);
      ann["dest_lon"] = round_decimals(p1->lon, 6);
    }
    return ann;
  }
};

class OvernightStayEvent final : public SpatialTravelEvent {
 public:
  std::string location_key;
  double wake_hour = 7.0;
  int nights = 1;
  std::string reason = "Overnight hotel stay";
  std::optional<int> custom_lodge_cost;

  OvernightStayEvent(std::string loc, double wake = 7.0, int n = 1, std::string r = "Overnight hotel stay",
                     std::optional<int> custom_cost = std::nullopt)
      : location_key(std::move(loc)),
        wake_hour(wake),
        nights(n),
        reason(std::move(r)),
        custom_lodge_cost(custom_cost) {}

  std::string kind() const override { return "overnight_stay"; }

  int lodge_cost_per_night(const TravelStaticContext& static_ctx) const {
    if (custom_lodge_cost.has_value()) return *custom_lodge_cost;
    const auto& loc = static_ctx.location(location_key);
    return loc.default_lodge_cost > 0 ? loc.default_lodge_cost : 12000;
  }

  std::optional<TravelState> apply(const TravelExecutionContext& ctx) const override {
    const auto& s = ctx.state;
    std::vector<int> food_days;
    food_days.reserve(static_cast<std::size_t>(nights + 1));
    for (int k = 0; k <= nights; ++k) food_days.push_back(s.day() + k);
    return s.with_travel_updates(s.day() + nights, wake_hour, std::nullopt, std::nullopt, food_days);
  }

  std::optional<GeoPoint> geo_position(const TravelStaticContext& static_ctx) const override {
    auto it = static_ctx.locations.find(location_key);
    return it == static_ctx.locations.end() ? std::nullopt : std::optional<GeoPoint>{it->second.geo_point()};
  }

  TagMap schedule_annotations(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    auto ann = SpatialTravelEvent::schedule_annotations(ctx_before, state_after);
    ann["location_key"] = location_key;
    ann["nights"] = static_cast<std::int64_t>(nights);
    ann["lodge_cost"] = static_cast<std::int64_t>(lodge_cost_per_night(ctx_before.env()) * nights);
    return ann;
  }

  std::string describe(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    const auto& st = ctx_before.env();
    const auto& loc_name = st.location(location_key).name;
    const auto ymd = st.date_at(ctx_before.state.day());
    const int cost = lodge_cost_per_night(st) * nights;
    return "D" + std::to_string(ctx_before.state.day() + 1) + "(" + ymd + ") Stay @[" + loc_name + "] (" + reason +
           ", " + std::to_string(nights) + "N " + std::to_string(cost) + ", wake " + fmt_h(state_after.hour()) + "h)";
  }

  std::shared_ptr<TravelEvent> clone_event() const override {
    return std::make_shared<OvernightStayEvent>(*this);
  }
};

class MoveEvent final : public SpatialTravelEvent {
 public:
  TransportStrategy strategy;

  explicit MoveEvent(TransportStrategy strat) : strategy(std::move(strat)) {}

  std::string kind() const override { return "move"; }

  std::optional<TravelState> apply(const TravelExecutionContext& ctx) const override {
    const auto& st = ctx.env();
    const auto& s = ctx.state;
    if (s.current_loc != strategy.origin_key) return std::nullopt;
    const DateTime ready_dt = st.to_datetime(s.day(), s.hour());
    if (strategy.departure_dt.epoch_seconds < ready_dt.epoch_seconds - 60) return std::nullopt;

    const auto [dep_day, _dep_h] = st.from_datetime(strategy.departure_dt);
    const auto [arr_day, arr_hour] = st.from_datetime(strategy.arrival_dt);
    if (dep_day != s.day()) return std::nullopt;

    std::vector<int> charged_days;
    if (strategy.covers_overnight_lodging) {
      if (arr_day != s.day() + 1) return std::nullopt;
      charged_days = {s.day(), arr_day};
    } else {
      if (arr_day != s.day() || arr_hour > st.day_curfew_hour + 1e-9) return std::nullopt;
      charged_days = {s.day()};
    }

    return s.with_travel_updates(arr_day, arr_hour, strategy.destination_key, std::nullopt, charged_days);
  }

  std::optional<GeoPoint> geo_position(const TravelStaticContext& static_ctx) const override {
    return end_geo_position(static_ctx);
  }

  std::optional<GeoPoint> start_geo_position(const TravelStaticContext& static_ctx) const override {
    auto it = static_ctx.locations.find(strategy.origin_key);
    return it == static_ctx.locations.end() ? std::nullopt : std::optional<GeoPoint>{it->second.geo_point()};
  }

  std::optional<GeoPoint> end_geo_position(const TravelStaticContext& static_ctx) const override {
    auto it = static_ctx.locations.find(strategy.destination_key);
    return it == static_ctx.locations.end() ? std::nullopt : std::optional<GeoPoint>{it->second.geo_point()};
  }

  ScheduleTime scheduled_start_time(const TravelExecutionContext& ctx_before, const TravelState&) const override {
    const auto [d, h] = ctx_before.env().from_datetime(strategy.departure_dt);
    return ScheduleTime{d, h};
  }

  ScheduleTime scheduled_end_time(const TravelExecutionContext& ctx_before, const TravelState&) const override {
    const auto [d, h] = ctx_before.env().from_datetime(strategy.arrival_dt);
    return ScheduleTime{d, h};
  }

  TagMap schedule_annotations(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    auto ann = SpatialTravelEvent::schedule_annotations(ctx_before, state_after);
    const auto& st = ctx_before.env();
    if (const auto p0 = start_geo_position(st); p0.has_value()) {
      ann["origin_lat"] = round_decimals(p0->lat, 6);
      ann["origin_lon"] = round_decimals(p0->lon, 6);
    }
    if (const auto p1 = end_geo_position(st); p1.has_value()) {
      ann["dest_lat"] = round_decimals(p1->lat, 6);
      ann["dest_lon"] = round_decimals(p1->lon, 6);
    }
    ann["origin_key"] = strategy.origin_key;
    ann["destination_key"] = strategy.destination_key;
    ann["mode"] = strategy.mode;
    ann["provider"] = strategy.provider_label;
    ann["fare"] = static_cast<std::int64_t>(strategy.fare);
    ann["distance_km"] = round_decimals(strategy.distance_km, 2);
    ann["overnight"] = strategy.covers_overnight_lodging;
    return ann;
  }

  std::string describe(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    const auto& st = ctx_before.env();
    const auto& u_name = st.location(strategy.origin_key).name;
    const auto& v_name = st.location(strategy.destination_key).name;
    const auto [dep_d, dep_h] = st.from_datetime(strategy.departure_dt);
    const double wait_h = std::max(0.0, diff_hours(strategy.departure_dt, st.to_datetime(ctx_before.state.day(), ctx_before.state.hour())));
    const std::string wait_str = wait_h >= 0.15 ? (", wait " + fmt_h(wait_h) + "h") : "";
    const std::string span = strategy.covers_overnight_lodging
                                 ? ("D" + std::to_string(dep_d + 1) + "(" + st.date_at(dep_d) + ")->D" +
                                    std::to_string(state_after.day() + 1) + "(" + st.date_at(state_after.day()) + ")")
                                 : ("D" + std::to_string(state_after.day() + 1) + "(" + st.date_at(state_after.day()) + ")");
    const std::string night_tag = strategy.covers_overnight_lodging ? " [Overnight]" : "";
    if (strategy.mode == "last_mile_feeder" && strategy.origin_key == strategy.destination_key) {
      return "D" + std::to_string(state_after.day() + 1) + "(" + st.date_at(state_after.day()) + ") Feeder[" +
             strategy.provider_label + " -> " + v_name + "] (" + fmt_h(dep_h) + "h->" + fmt_h(state_after.hour()) +
             "h" + wait_str + ", tr=" + std::to_string(strategy.transfers) + ", fare=" + std::to_string(strategy.fare) +
             ")";
    }
    return span + " Move[" + u_name + " -> " + v_name + "] [" + strategy.provider_label + "]" + night_tag +
           " (" + fmt_h(dep_h) + "h->" + fmt_h(state_after.hour()) + "h" + wait_str + ", tr=" +
           std::to_string(strategy.transfers) + ", fare=" + std::to_string(strategy.fare) + ")";
  }

  std::shared_ptr<TravelEvent> clone_event() const override {
    return std::make_shared<MoveEvent>(*this);
  }
};

class ActivityEvent : public SpatialTravelEvent {
 public:
  std::string activity_id;
  std::string location_key;
  std::string title;
  std::string category;
  double duration_hours = 4.0;
  double earliest_start = 8.0;
  double latest_start = 15.0;
  bool overnight_in_activity = false;
  int activity_lodge_cost = 0;
  double base_fatigue = 2.0;
  double weather_exposure = 1.0;
  double value_score = 5.0;
  std::string lodge_hub_name;

  ActivityEvent(std::string id, std::string loc, std::string t, std::string cat, double dur,
                double earliest = 8.0, double latest = 15.0, bool overnight = false, int lodge = 0,
                double fatigue = 2.0, double exposure = 1.0, double value = 5.0, std::string lodge_hub = "")
      : activity_id(std::move(id)),
        location_key(std::move(loc)),
        title(std::move(t)),
        category(std::move(cat)),
        duration_hours(dur),
        earliest_start(earliest),
        latest_start(latest),
        overnight_in_activity(overnight),
        activity_lodge_cost(lodge),
        base_fatigue(fatigue),
        weather_exposure(exposure),
        value_score(value),
        lodge_hub_name(std::move(lodge_hub)) {}

  std::string kind() const override { return "activity"; }

  bool is_open_on(const TravelStaticContext& static_ctx, int day_offset) const {
    return !static_ctx.is_closed(activity_id, day_offset);
  }

  std::optional<TravelState> apply(const TravelExecutionContext& ctx) const override {
    const auto& st = ctx.env();
    const auto& s = ctx.state;
    if (s.current_loc != location_key || s.hour() > latest_start + 1e-9) return std::nullopt;
    if (!is_open_on(st, s.day())) return std::nullopt;

    const double start_h = std::max(s.hour(), earliest_start);
    const double cong_h = st.is_congested(activity_id, s.day()) ? 2.0 : 0.0;

    int d_end = s.day();
    double h_end = start_h + duration_hours + cong_h;
    std::vector<int> charged = {s.day()};
    if (overnight_in_activity) {
      d_end = s.day() + 1;
      h_end = std::min(13.5, earliest_start + 0.55 * duration_hours + cong_h);
      charged = {s.day(), d_end};
    }

    return s.with_travel_updates(d_end, h_end, std::nullopt, activity_id, charged, update_domain_tags(s, d_end));
  }

  std::optional<GeoPoint> geo_position(const TravelStaticContext& static_ctx) const override {
    auto it = static_ctx.locations.find(location_key);
    return it == static_ctx.locations.end() ? std::nullopt : std::optional<GeoPoint>{it->second.geo_point()};
  }

  ScheduleTime scheduled_start_time(const TravelExecutionContext& ctx_before, const TravelState&) const override {
    return ScheduleTime{ctx_before.state.day(), std::max(ctx_before.state.hour(), earliest_start)};
  }

  TagMap schedule_annotations(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    auto ann = SpatialTravelEvent::schedule_annotations(ctx_before, state_after);
    ann["activity_id"] = activity_id;
    ann["location_key"] = location_key;
    ann["category"] = category;
    ann["title"] = title;
    return ann;
  }

  std::string describe(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    const auto& st = ctx_before.env();
    const int d0 = ctx_before.state.day();
    const int d1 = state_after.day();
    const std::string span = (d0 == d1)
                                 ? ("D" + std::to_string(d0 + 1) + "(" + st.date_at(d0) + ")")
                                 : ("D" + std::to_string(d0 + 1) + "(" + st.date_at(d0) + ")~D" +
                                    std::to_string(d1 + 1) + "(" + st.date_at(d1) + ")");
    const double start_h = std::max(ctx_before.state.hour(), earliest_start);
    return span + " Activity[" + title + "] (" + fmt_h(start_h) + "h->" + fmt_h(state_after.hour()) + "h)";
  }

  std::shared_ptr<TravelEvent> clone_event() const override {
    return std::make_shared<ActivityEvent>(*this);
  }

 protected:
  virtual TagMap update_domain_tags(const TravelState& /*state_before*/, int /*end_day*/) const { return {}; }
};

class SiteVisitActivity final : public ActivityEvent {
 public:
  using ActivityEvent::ActivityEvent;

  std::shared_ptr<TravelEvent> clone_event() const override {
    return std::make_shared<SiteVisitActivity>(*this);
  }
};

class MountainClimbActivity final : public ActivityEvent {
 public:
  int summit_elev_m = 2000;
  int climb_gain_m = 800;

  MountainClimbActivity(std::string id, std::string loc, std::string t, std::string cat, double dur,
                        double earliest = 8.0, double latest = 15.0, bool overnight = false, int lodge = 0,
                        double fatigue = 2.0, double exposure = 1.0, int summit_m = 2000, int gain_m = 800,
                        double value = 5.0, std::string lodge_hub = "")
      : ActivityEvent(std::move(id), std::move(loc), std::move(t), std::move(cat), dur,
                      earliest, latest, overnight, lodge, fatigue, exposure, value, std::move(lodge_hub)),
        summit_elev_m(summit_m),
        climb_gain_m(gain_m) {}

  std::string kind() const override { return "mountain_climb"; }

  std::optional<GeoPoint> geo_position(const TravelStaticContext& static_ctx) const override {
    auto it = static_ctx.locations.find(location_key);
    if (it == static_ctx.locations.end()) return std::nullopt;
    return GeoPoint{it->second.lat, it->second.lon, summit_elev_m > 0 ? summit_elev_m : it->second.elev_m};
  }

  std::string describe(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    const auto& st = ctx_before.env();
    const int d0 = ctx_before.state.day();
    const int d1 = state_after.day();
    const std::string span = (d0 == d1)
                                 ? ("D" + std::to_string(d0 + 1) + "(" + st.date_at(d0) + ")")
                                 : ("D" + std::to_string(d0 + 1) + "(" + st.date_at(d0) + ")~D" +
                                    std::to_string(d1 + 1) + "(" + st.date_at(d1) + ")");
    const double start_h = std::max(ctx_before.state.hour(), earliest_start);
    const std::string hut = overnight_in_activity ? ", +1N hut" : "";
    return span + " SummitClimb[" + title + "] (" + std::to_string(summit_elev_m) + "m / +" +
           std::to_string(climb_gain_m) + "m" + hut + ", " + fmt_h(start_h) + "h->" + fmt_h(state_after.hour()) + "h)";
  }

  std::shared_ptr<TravelEvent> clone_event() const override {
    return std::make_shared<MountainClimbActivity>(*this);
  }

 protected:
  TagMap update_domain_tags(const TravelState&, int end_day) const override {
    return {{"last_climb_day", static_cast<std::int64_t>(end_day)}};
  }
};

class SkipActivityEvent final : public SpatialTravelEvent {
 public:
  std::string activity_id;
  std::string title;
  std::string reason = "Skipped (winter closure / optional budget trade-off)";
  std::string location_key;

  SkipActivityEvent(std::string id, std::string t,
                    std::string r = "Skipped (winter closure / optional budget trade-off)",
                    std::string loc_key = "")
      : activity_id(std::move(id)), title(std::move(t)), reason(std::move(r)), location_key(std::move(loc_key)) {}

  std::string kind() const override { return "skip_activity"; }

  std::optional<GeoPoint> geo_position(const TravelStaticContext& static_ctx) const override {
    if (location_key.empty()) return std::nullopt;
    auto it = static_ctx.locations.find(location_key);
    return it == static_ctx.locations.end() ? std::nullopt : std::optional<GeoPoint>{it->second.geo_point()};
  }

  TagMap schedule_annotations(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    auto ann = SpatialTravelEvent::schedule_annotations(ctx_before, state_after);
    ann["activity_id"] = activity_id;
    ann["skipped"] = true;
    return ann;
  }

  std::optional<TravelState> apply(const TravelExecutionContext& ctx) const override {
    if (ctx.state.completed_events.contains(activity_id)) return std::nullopt;
    return ctx.state.with_travel_updates(std::nullopt, std::nullopt, std::nullopt, activity_id);
  }

  std::string describe(const TravelExecutionContext&, const TravelState&) const override {
    return "Skip [" + title + "] (" + reason + ")";
  }

  std::shared_ptr<TravelEvent> clone_event() const override {
    return std::make_shared<SkipActivityEvent>(*this);
  }
};

class MarkDepotReturnEvent final : public SpatialTravelEvent {
 public:
  std::string depot_key;

  explicit MarkDepotReturnEvent(std::string depot) : depot_key(std::move(depot)) {}

  std::string kind() const override { return "depot_arrival"; }

  std::optional<GeoPoint> geo_position(const TravelStaticContext& static_ctx) const override {
    auto it = static_ctx.locations.find(depot_key);
    return it == static_ctx.locations.end() ? std::nullopt : std::optional<GeoPoint>{it->second.geo_point()};
  }

  ScheduleTime scheduled_start_time(const TravelExecutionContext&, const TravelState& state_after) const override {
    return ScheduleTime{state_after.day(), state_after.hour()};
  }

  TagMap schedule_annotations(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    auto ann = SpatialTravelEvent::schedule_annotations(ctx_before, state_after);
    ann["location_key"] = depot_key;
    return ann;
  }

  std::optional<TravelState> apply(const TravelExecutionContext& ctx) const override {
    if (ctx.state.current_loc != depot_key) return std::nullopt;
    return ctx.state.with_travel_updates(std::nullopt, std::nullopt, std::nullopt, std::nullopt, {},
                                         {{"returned_depot", true}}, /*new_returned_depot=*/true);
  }

  std::string describe(const TravelExecutionContext& ctx_before, const TravelState& state_after) const override {
    const auto& st = ctx_before.env();
    return "D" + std::to_string(state_after.day() + 1) + "(" + st.date_at(state_after.day()) + ") Return Depot[" +
           st.location(depot_key).name + "] (" + fmt_h(state_after.hour()) + "h)";
  }

  std::shared_ptr<TravelEvent> clone_event() const override {
    return std::make_shared<MarkDepotReturnEvent>(*this);
  }
};

}  // namespace optimization::event_scheduling::travel_route
