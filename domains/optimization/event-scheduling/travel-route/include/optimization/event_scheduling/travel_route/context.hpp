// Travel-route specialization of StaticContext and RuntimeState.

#pragma once

#include <optimization/event_scheduling/context.hpp>
#include <optimization/event_scheduling/travel_route/calendar.hpp>
#include <optimization/event_scheduling/travel_route/transport.hpp>

#include <cmath>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace optimization::event_scheduling::travel_route {

struct TravelState : public optimization::event_scheduling::ScheduleState {
  std::string current_loc;
  std::set<int> food_charged_days;
  bool returned_depot = false;

  int day() const noexcept { return period; }
  double hour() const noexcept { return clock; }

  TravelState with_travel_updates(
      std::optional<int> new_day = std::nullopt,
      std::optional<double> new_hour = std::nullopt,
      std::optional<std::string> new_loc = std::nullopt,
      std::optional<std::string> add_completed = std::nullopt,
      const std::vector<int>& charge_food_days = {},
      const TagMap& update_tags = {},
      std::optional<bool> new_returned_depot = std::nullopt) const {
    TravelState nxt = *this;
    if (new_day.has_value()) nxt.period = *new_day;
    if (new_hour.has_value()) nxt.clock = round_decimals(*new_hour, 4);
    if (new_loc.has_value()) nxt.current_loc = std::move(*new_loc);
    if (add_completed.has_value()) nxt.completed_events.insert(*add_completed);
    for (int d : charge_food_days) nxt.food_charged_days.insert(d);
    for (const auto& [k, v] : update_tags) nxt.tags[k] = v;
    if (new_returned_depot.has_value()) nxt.returned_depot = *new_returned_depot;
    return nxt;
  }
};

struct TravelStaticContext
    : public optimization::event_scheduling::StaticContextBase<TravelStaticContext, TravelState> {
  std::unordered_map<std::string, GeoLocation> locations;
  std::shared_ptr<const RouteSearchOperator> route_operator;
  std::string start_date = "2027-01-05";
  int num_travelers = 2;
  double day_curfew_hour = 22.0;
  double morning_departure_hour = 7.0;
  bool enable_lookahead_horizon = true;
  bool enable_optional_origin_stay = false;
  std::vector<double> probe_hours = {13.0, 17.0, 22.5};
  std::unordered_map<std::string, std::set<std::string>> closed_dates;
  std::unordered_map<std::string, std::set<std::string>> congestion_dates;
  std::unordered_map<std::string, double> calendar_scores;

  const GeoLocation& location(const std::string& key) const {
    auto it = locations.find(key);
    if (it == locations.end()) {
      throw std::out_of_range("travel_route::TravelStaticContext: unknown location '" + key + "'");
    }
    return it->second;
  }

  CivilDate base_date() const { return CivilDate::parse_iso(start_date); }

  std::string date_at(int day_offset) const { return base_date().add_days(day_offset).to_iso(); }

  DateTime to_datetime(int day_offset, double hour_float) const {
    return DateTime::from_date_and_hour(base_date().add_days(day_offset), hour_float);
  }

  std::pair<int, double> from_datetime(const DateTime& dt) const {
    const DateTime base = DateTime::from_date_and_seconds(base_date(), 0);
    const std::int64_t sec = dt.epoch_seconds - base.epoch_seconds;
    const std::int64_t d = sec >= 0 ? (sec / 86400) : ((sec - 86399) / 86400);
    const double h = round_decimals(static_cast<double>(sec - d * 86400) / 3600.0, 4);
    return {static_cast<int>(d), h};
  }

  bool is_closed(const std::string& activity_id, int day_offset) const {
    auto it = closed_dates.find(activity_id);
    return it != closed_dates.end() && it->second.contains(date_at(day_offset));
  }

  bool is_congested(const std::string& activity_id, int day_offset) const {
    auto it = congestion_dates.find(activity_id);
    return it != congestion_dates.end() && it->second.contains(date_at(day_offset));
  }

  double calendar_score(const std::string& iso_date, double fallback = 0.5) const {
    auto it = calendar_scores.find(iso_date);
    return it == calendar_scores.end() ? fallback : it->second;
  }
};

using TravelExecutionContext = optimization::event_scheduling::ExecutionContext<TravelStaticContext, TravelState>;
using TravelEvent = optimization::event_scheduling::Event<TravelStaticContext, TravelState>;
using TravelEventPtr = std::shared_ptr<const TravelEvent>;

}  // namespace optimization::event_scheduling::travel_route
