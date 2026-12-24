// Centered default CostDimension proposals for travel-route scheduling:
//   - ElapsedDurationCost      ("elapsed_duration", min, days)
//   - FullTripMonetaryCost     ("monetary_cost", min, currency)
//   - TransitBurdenCost        ("transit_burden", min, effective hours)
//   - AlpineFatigueAndRiskCost ("alpine_fatigue_and_risk", min, index; with exact tag projection & dominance hooks)
//   - CalendarPreferenceObjective ("auspiciousness" / calendar preference score, max, points)

#pragma once

#include <optimization/event_scheduling/cost.hpp>
#include <optimization/event_scheduling/travel_route/events.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>

namespace optimization::event_scheduling::travel_route {

using TravelCostDim = optimization::event_scheduling::CostDimension<TravelStaticContext, TravelState>;
using TravelCostStrategy = optimization::event_scheduling::CostStrategy<TravelStaticContext, TravelState>;
using optimization::event_scheduling::make_cost_strategy;
using optimization::event_scheduling::tag_as_int;
using optimization::event_scheduling::TagValue;
using optimization::problem::ObjectiveSense;

class ElapsedDurationCost final : public TravelCostDim {
 public:
  static constexpr const char* KEY = "elapsed_duration";

  explicit ElapsedDurationCost(std::string key = KEY, std::string name = "Elapsed Duration", std::string unit = "days",
                               double origin_hour = 7.0, StrategyPtr default_strategy = nullptr)
      : TravelCostDim(std::move(key), std::move(name), std::move(unit), ObjectiveSense::minimize,
                      std::move(default_strategy)),
        origin_hour_(origin_hour) {}

 protected:
  StrategyPtr build_default_strategy() const override {
    const double h0 = origin_hour_;
    return make_cost_strategy<TravelStaticContext, TravelState>(
        [h0](const TravelEvent&, const TravelExecutionContext& ctx_before, const TravelState& state_after) {
          const double t0 = static_cast<double>(ctx_before.state.day()) + (ctx_before.state.hour() - h0) / 24.0;
          const double t1 = static_cast<double>(state_after.day()) + (state_after.hour() - h0) / 24.0;
          return std::max(0.0, t1 - t0);
        },
        "default_elapsed_duration");
  }

 private:
  double origin_hour_;
};

class FullTripMonetaryCost final : public TravelCostDim {
 public:
  static constexpr const char* KEY = "monetary_cost";

  explicit FullTripMonetaryCost(std::string key = KEY, std::string name = "Monetary Cost", std::string unit = "JPY",
                                StrategyPtr default_strategy = nullptr)
      : TravelCostDim(std::move(key), std::move(name), std::move(unit), ObjectiveSense::minimize,
                      std::move(default_strategy)) {}

 protected:
  StrategyPtr build_default_strategy() const override {
    return make_cost_strategy<TravelStaticContext, TravelState>(
        [](const TravelEvent& event, const TravelExecutionContext& ctx_before, const TravelState& state_after) {
          double total = 0.0;
          const auto& st = ctx_before.env();
          if (const auto* mv = dynamic_cast<const MoveEvent*>(&event)) {
            total += static_cast<double>(mv->strategy.fare);
          } else if (const auto* stay = dynamic_cast<const OvernightStayEvent*>(&event)) {
            total += static_cast<double>(stay->lodge_cost_per_night(st) * stay->nights);
          } else if (const auto* act = dynamic_cast<const ActivityEvent*>(&event)) {
            if (act->overnight_in_activity) {
              const int lodge = act->activity_lodge_cost > 0 ? act->activity_lodge_cost
                                                             : st.location(act->location_key).default_lodge_cost;
              total += static_cast<double>(lodge);
            }
          }

          int new_food_count = 0;
          for (int d : state_after.food_charged_days) {
            if (!ctx_before.state.food_charged_days.contains(d)) ++new_food_count;
          }
          total += static_cast<double>(new_food_count * st.location(state_after.current_loc).default_food_cost);
          return total;
        },
        "default_transit_lodge_food_cost");
  }
};

class TransitBurdenCost final : public TravelCostDim {
 public:
  static constexpr const char* KEY = "transit_burden";

  explicit TransitBurdenCost(std::string key = KEY, double transfer_weight = 0.35,
                             std::string name = "Transit Burden", std::string unit = "h*")
      : TravelCostDim(std::move(key), std::move(name), std::move(unit), ObjectiveSense::minimize),
        transfer_weight_(transfer_weight) {}

 protected:
  StrategyPtr build_default_strategy() const override {
    const double tw = transfer_weight_;
    return make_cost_strategy<TravelStaticContext, TravelState>(
        [tw](const TravelEvent& event, const TravelExecutionContext&, const TravelState&) {
          const auto* mv = dynamic_cast<const MoveEvent*>(&event);
          if (!mv) return 0.0;
          return mv->strategy.effective_in_vehicle_hours() + tw * static_cast<double>(mv->strategy.transfers);
        },
        "default_transit_burden");
  }

 private:
  double transfer_weight_;
};

class AlpineFatigueAndRiskCost final : public TravelCostDim {
 public:
  static constexpr const char* KEY = "alpine_fatigue_and_risk";

  explicit AlpineFatigueAndRiskCost(std::string key = KEY, double back_to_back_climb_penalty = 4.5,
                                    double congestion_penalty = 2.5, double transit_hour_weight = 0.30,
                                    std::string name = "Fatigue & Exposure Risk", std::string unit = "idx")
      : TravelCostDim(std::move(key), std::move(name), std::move(unit), ObjectiveSense::minimize),
        back_to_back_climb_penalty_(back_to_back_climb_penalty),
        congestion_penalty_(congestion_penalty),
        transit_hour_weight_(transit_hour_weight) {}

  static int recent_climb_flag(const TravelState& s) {
    const auto lc = tag_as_int(s.get_tag("last_climb_day"));
    return (lc.has_value() && (s.day() - static_cast<int>(*lc)) <= 1) ? 1 : 0;
  }

  TagValue project_tag_for_equality(const std::string& tag_name, const TravelState& state) const override {
    if (tag_name == "last_climb_day") return static_cast<std::int64_t>(recent_climb_flag(state));
    return state.get_tag(tag_name);
  }

  bool state_dominance_le(const TravelState& a, const TravelState& b, const TravelStaticContext&) const override {
    return recent_climb_flag(a) <= recent_climb_flag(b);
  }

  bool state_strictly_better(const TravelState& a, const TravelState& b, const TravelStaticContext&) const override {
    return recent_climb_flag(a) < recent_climb_flag(b);
  }

 protected:
  StrategyPtr build_default_strategy() const override {
    const double pen = back_to_back_climb_penalty_;
    const double cong_pen = congestion_penalty_;
    const double thw = transit_hour_weight_;
    return make_cost_strategy<TravelStaticContext, TravelState>(
        [pen, cong_pen, thw](const TravelEvent& event, const TravelExecutionContext& ctx_before, const TravelState&) {
          const auto& st = ctx_before.env();
          const auto& s_prev = ctx_before.state;
          if (const auto* mv = dynamic_cast<const MoveEvent*>(&event)) {
            return thw * mv->strategy.effective_in_vehicle_hours() + mv->strategy.onboard_fatigue_penalty;
          }
          if (const auto* act = dynamic_cast<const ActivityEvent*>(&event)) {
            double val = act->base_fatigue + act->weather_exposure;
            if (st.is_congested(act->activity_id, s_prev.day())) val += cong_pen;
            if (dynamic_cast<const MountainClimbActivity*>(act) != nullptr) {
              if (recent_climb_flag(s_prev) == 1) val += pen;
            }
            return val;
          }
          return 0.0;
        },
        "default_alpine_fatigue_and_risk");
  }

 private:
  double back_to_back_climb_penalty_;
  double congestion_penalty_;
  double transit_hour_weight_;
};

// Generalized calendar-scored preference objective (e.g. seasonal events, cultural/auspicious calendar alignment).
struct CalendarPreferenceParams {
  double initial_weight = 1.5;
  double overnight_weight = 0.5;
  double default_category_weight = 0.7;
  std::map<std::string, double> category_weights = {{"sacred", 1.2}};
  double congestion_penalty = -2.0;
  double default_date_score = 0.5;
  std::map<std::string, double> return_date_bonuses;  // e.g. {"2027-01-08": 1.0}
};

class CalendarPreferenceObjective final : public TravelCostDim {
 public:
  static constexpr const char* KEY = "calendar_preference";
  using Params = CalendarPreferenceParams;

  explicit CalendarPreferenceObjective(std::string key = KEY, Params params = Params{},
                                       std::string name = "Calendar Preference", std::string unit = "pt")
      : TravelCostDim(std::move(key), std::move(name), std::move(unit), ObjectiveSense::maximize),
        params_(std::move(params)) {}

  double initial_value(const TravelStaticContext& static_ctx, const TravelState&) const override {
    return params_.initial_weight * static_ctx.calendar_score(static_ctx.date_at(0), params_.default_date_score);
  }

 protected:
  StrategyPtr build_default_strategy() const override {
    const Params p = params_;
    return make_cost_strategy<TravelStaticContext, TravelState>(
        [p](const TravelEvent& event, const TravelExecutionContext& ctx_before, const TravelState& state_after) {
          const auto& st = ctx_before.env();
          if (dynamic_cast<const OvernightStayEvent*>(&event) != nullptr) {
            return p.overnight_weight * st.calendar_score(st.date_at(state_after.day()), p.default_date_score);
          }
          if (const auto* mv = dynamic_cast<const MoveEvent*>(&event)) {
            if (mv->strategy.covers_overnight_lodging) {
              return p.overnight_weight * st.calendar_score(st.date_at(state_after.day()), p.default_date_score);
            }
            return 0.0;
          }
          if (const auto* act = dynamic_cast<const ActivityEvent*>(&event)) {
            const std::string ymd = st.date_at(ctx_before.state.day());
            auto it = p.category_weights.find(act->category);
            const double w = it != p.category_weights.end() ? it->second : p.default_category_weight;
            const double pen = st.is_congested(act->activity_id, ctx_before.state.day()) ? p.congestion_penalty : 0.0;
            return w * st.calendar_score(ymd, p.default_date_score) + pen;
          }
          if (dynamic_cast<const MarkDepotReturnEvent*>(&event) != nullptr) {
            auto it = p.return_date_bonuses.find(st.date_at(state_after.day()));
            return it != p.return_date_bonuses.end() ? it->second : 0.0;
          }
          return 0.0;
        },
        "default_calendar_preference");
  }

 private:
  Params params_;
};

// Maximizes total experiential value across visited activities (0 for skipped activities).
class TripValueObjective final : public TravelCostDim {
 public:
  static constexpr const char* KEY = "trip_value";

  explicit TripValueObjective(std::string key = KEY, std::string name = "Trip Value", std::string unit = "pt")
      : TravelCostDim(std::move(key), std::move(name), std::move(unit), ObjectiveSense::maximize) {}

 protected:
  StrategyPtr build_default_strategy() const override {
    return make_cost_strategy<TravelStaticContext, TravelState>(
        [](const TravelEvent& event, const TravelExecutionContext&, const TravelState&) {
          if (const auto* act = dynamic_cast<const ActivityEvent*>(&event)) {
            return act->value_score;
          }
          return 0.0;
        },
        "default_trip_value");
  }
};

}  // namespace optimization::event_scheduling::travel_route
