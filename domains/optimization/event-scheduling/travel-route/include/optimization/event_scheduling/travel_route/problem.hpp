// TravelRouteProblem (alias TSPProblem): horizon-lookahead multi-objective travel route scheduling
// specializing optimization::event_scheduling::EventSchedulingProblem with Dual Centering +
// Event-Distributed Proposal Control ("target_access" and "post_event_egress").

#pragma once

#include <optimization/event_scheduling/problem.hpp>
#include <optimization/event_scheduling/travel_route/events.hpp>

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace optimization::event_scheduling::travel_route {

using TravelBucketKey = std::tuple<std::set<std::string>, std::string, bool>;

class TravelRouteProblem
    : public optimization::event_scheduling::EventSchedulingProblem<TravelStaticContext, TravelState, TravelBucketKey> {
 public:
  using ActivityPtr = std::shared_ptr<const ActivityEvent>;

  static constexpr const char* TARGET_ACCESS_PROPOSAL_KEY = "target_access";
  static constexpr const char* POST_EVENT_EGRESS_PROPOSAL_KEY = "post_event_egress";
  static constexpr const char* DEPOT_RETURN_TARGET_KEY = "__depot_return__";

  TravelRouteProblem(std::string name, std::string depot_key, std::vector<ActivityPtr> target_activities,
                     double start_hour = 7.0, std::set<std::string> optional_activity_ids = {},
                     std::optional<int> max_trip_days = std::nullopt)
      : EventSchedulingProblem(std::move(name)),
        depot_key_(std::move(depot_key)),
        start_hour_(start_hour),
        optional_activity_ids_(std::move(optional_activity_ids)),
        max_trip_days_(max_trip_days) {
    activity_order_.reserve(target_activities.size());
    for (auto& act : target_activities) {
      activity_order_.push_back(act->activity_id);
      activities_.emplace(act->activity_id, std::move(act));
    }
  }

  const std::string& depot_key() const noexcept { return depot_key_; }
  double start_hour() const noexcept { return start_hour_; }

  std::vector<EventPtr> iter_known_events() const override {
    std::vector<EventPtr> out;
    out.reserve(activity_order_.size());
    for (const auto& id : activity_order_) out.push_back(activities_.at(id));
    return out;
  }

  std::vector<std::string> target_keys() const override { return activity_order_; }

  // Geographic seed tours (nearest-neighbor from multiple anchors + CW/CCW angular sweeps around centroid)
  // so OpenEvolutionaryScheduler rapidly finds spatially coherent regional loops on 10-30+ destinations.
  std::vector<std::vector<std::string>> seed_priority_orders(const TravelStaticContext& static_ctx) const override {
    std::vector<std::vector<std::string>> seeds;
    if (activity_order_.size() <= 2) return seeds;

    auto nn_tour = [&](const std::string& start_loc, const std::string& first_id) {
      std::vector<std::string> tour;
      std::set<std::string> used;
      std::string cur = start_loc;
      if (!first_id.empty()) {
        tour.push_back(first_id);
        used.insert(first_id);
        cur = activities_.at(first_id)->location_key;
      }
      while (tour.size() < activity_order_.size()) {
        std::string best_id;
        double best_d = 1e18;
        for (const auto& aid : activity_order_) {
          if (used.contains(aid)) continue;
          const double d = haversine_km(static_ctx.location(cur), static_ctx.location(activities_.at(aid)->location_key));
          if (d < best_d) {
            best_d = d;
            best_id = aid;
          }
        }
        tour.push_back(best_id);
        used.insert(best_id);
        cur = activities_.at(best_id)->location_key;
      }
      return tour;
    };

    auto two_opt_polish = [&](std::vector<std::string> tour) {
      const std::size_t n = tour.size();
      if (n < 4) return tour;
      auto leg_d = [&](const std::string& a, const std::string& b) {
        return haversine_km(static_ctx.location(a), static_ctx.location(b));
      };
      bool improved = true;
      for (int iter = 0; improved && iter < 50; ++iter) {
        improved = false;
        for (std::size_t i = 0; i + 1 < n && !improved; ++i) {
          const std::string& prev_loc = (i == 0) ? depot_key_ : activities_.at(tour[i - 1])->location_key;
          const std::string& loc_i = activities_.at(tour[i])->location_key;
          for (std::size_t j = i + 1; j < n; ++j) {
            const std::string& loc_j = activities_.at(tour[j])->location_key;
            const std::string& next_loc = (j + 1 == n) ? depot_key_ : activities_.at(tour[j + 1])->location_key;
            if (leg_d(prev_loc, loc_j) + leg_d(loc_i, next_loc) + 1e-6 <
                leg_d(prev_loc, loc_i) + leg_d(loc_j, next_loc)) {
              std::reverse(tour.begin() + static_cast<std::ptrdiff_t>(i),
                           tour.begin() + static_cast<std::ptrdiff_t>(j + 1));
              improved = true;
              break;
            }
          }
        }
      }
      return tour;
    };

    auto base_nn = two_opt_polish(nn_tour(depot_key_, ""));
    auto base_nn_rev = base_nn;
    std::reverse(base_nn_rev.begin(), base_nn_rev.end());
    seeds.push_back(std::move(base_nn));
    seeds.push_back(std::move(base_nn_rev));
    for (const auto& aid : activity_order_) {
      seeds.push_back(two_opt_polish(nn_tour(depot_key_, aid)));
      if (seeds.size() >= 10) break;
    }

    // Angular sweep around the centroid of all targets (CW and CCW).
    double clat = 0.0, clon = 0.0;
    for (const auto& aid : activity_order_) {
      const auto& loc = static_ctx.location(activities_.at(aid)->location_key);
      clat += loc.lat;
      clon += loc.lon;
    }
    clat /= static_cast<double>(activity_order_.size());
    clon /= static_cast<double>(activity_order_.size());
    std::vector<std::pair<double, std::string>> angs;
    angs.reserve(activity_order_.size());
    for (const auto& aid : activity_order_) {
      const auto& loc = static_ctx.location(activities_.at(aid)->location_key);
      angs.emplace_back(std::atan2(loc.lat - clat, loc.lon - clon), aid);
    }
    std::sort(angs.begin(), angs.end());
    std::vector<std::string> cw, ccw;
    for (const auto& [_, aid] : angs) cw.push_back(aid);
    ccw = cw;
    std::reverse(ccw.begin(), ccw.end());
    seeds.push_back(two_opt_polish(std::move(cw)));
    seeds.push_back(two_opt_polish(std::move(ccw)));

    std::set<std::vector<std::string>> seen;
    std::vector<std::vector<std::string>> uniq;
    for (auto& s_ord : seeds) {
      if (seen.insert(s_ord).second) uniq.push_back(std::move(s_ord));
    }
    return uniq;
  }

  // Pre-solve feasibility diagnostic identifying activities closed across the entire planning window.
  std::vector<std::string> diagnose_feasibility(const TravelStaticContext& static_ctx, int horizon_days = 21) const {
    std::vector<std::string> issues;
    for (const auto& aid : activity_order_) {
      const auto& act = activities_.at(aid);
      bool any_open = false;
      for (int d = 0; d < horizon_days; ++d) {
        if (act->is_open_on(static_ctx, d)) {
          any_open = true;
          break;
        }
      }
      if (!any_open) {
        issues.push_back(aid + " (" + act->title + "): closed across all " + std::to_string(horizon_days) +
                         " days starting " + static_ctx.start_date);
      }
    }
    return issues;
  }

  // Binds both centered default CostDimensions AND centered default ProposalStrategies ("target_access").
  TravelStaticContext& bind_context(TravelStaticContext& static_ctx) const override {
    EventSchedulingProblem::bind_context(static_ctx);
    auto default_access = make_proposal_strategy<TravelStaticContext, TravelState>(
        [this](const TravelEvent& anchor_ev, const ExecCtx& ctx) -> std::vector<Bundle> {
          const auto* act_raw = dynamic_cast<const ActivityEvent*>(&anchor_ev);
          if (!act_raw) return {};
          auto it = activities_.find(act_raw->activity_id);
          if (it == activities_.end()) return {};
          return build_default_target_access_bundles(ctx, it->second);
        },
        "default_horizon_gateway_target_access",
        ProposalMergeMode::replace);
    static_ctx.register_proposal_strategy(TARGET_ACCESS_PROPOSAL_KEY, std::move(default_access), /*overwrite=*/false);
    return static_ctx;
  }

  TravelState initial_state(const TravelStaticContext&) const override {
    TravelState s;
    s.period = 0;
    s.clock = start_hour_;
    s.current_loc = depot_key_;
    s.returned_depot = false;
    s.tags["returned_depot"] = false;
    return s;
  }

  bool is_terminal(const ExecCtx& ctx) const override {
    const auto& s = ctx.state;
    return s.completed_events.size() == activities_.size() && s.current_loc == depot_key_ && s.returned_depot;
  }

  TravelBucketKey bucket_key(const TravelState& s) const override {
    return TravelBucketKey{s.completed_events, s.current_loc, s.returned_depot};
  }

  bool states_comparable_for_dominance(const TravelState& a, const TravelState& b,
                                       const TravelStaticContext&, double eps = 1e-9) const override {
    return a.day() == b.day() && a.current_loc == b.current_loc && a.completed_events == b.completed_events &&
           (a.food_charged_days.contains(a.day()) == b.food_charged_days.contains(b.day())) &&
           a.hour() <= b.hour() + eps;
  }

  std::string terminal_signature(const ExecCtx& ctx, const CostVector&) const override {
    const auto& st = ctx.env();
    std::string route;
    std::string modes;
    bool first_move = true;
    for (const auto& ev : ctx.trajectory) {
      if (const auto* mv = dynamic_cast<const MoveEvent*>(ev.get())) {
        if (!modes.empty()) modes += " / ";
        modes += mv->strategy.provider_label;
        if (mv->strategy.mode == "last_mile_feeder" && mv->strategy.origin_key == mv->strategy.destination_key) {
          continue;
        }
        if (first_move) {
          route = st.location(mv->strategy.origin_key).name;
          first_move = false;
        }
        route += " -> " + st.location(mv->strategy.destination_key).name;
      }
    }
    return st.start_date + "|" + route + "|" + modes;
  }

  // Public helper so event-local `.define_proposal` functions can also reuse pre-activity wait synthesis.
  std::optional<std::vector<EventPtr>> synthesize_pre_activity_wait(
      const TravelStaticContext& st, int arr_day, double arr_hour, const ActivityEvent& act) const {
    std::vector<EventPtr> evs;
    int d = arr_day;
    if (arr_hour > act.latest_start + 1e-9) {
      const std::string reason = dynamic_cast<const MountainClimbActivity*>(&act) != nullptr
                                     ? "Past safe trailhead cutoff; rest for morning summit"
                                     : "Past entry cutoff; overnight stay";
      evs.push_back(std::make_shared<const OvernightStayEvent>(act.location_key, act.earliest_start, 1, reason));
      ++d;
    }
    if (!act.is_open_on(st, d)) {
      if (!act.is_open_on(st, d + 1)) return std::nullopt;
      evs.push_back(std::make_shared<const OvernightStayEvent>(
          act.location_key, act.earliest_start, 1, "Closed on " + st.date_at(d) + "; wait 1N"));
    }
    return evs;
  }

  std::vector<Bundle> build_default_target_access_bundles(const ExecCtx& ctx, const ActivityPtr& act) const {
    const auto& s = ctx.state;
    const auto& st = ctx.env();
    const std::string& aid = act->activity_id;
    std::vector<Bundle> bundles;

    if (s.current_loc == act->location_key) {
      auto waits = synthesize_pre_activity_wait(st, s.day(), s.hour(), *act);
      if (waits.has_value()) {
        waits->push_back(act);
        bundles.push_back(Bundle{"do_" + aid, std::move(*waits), aid});
      }
      return bundles;
    }

    const GeoLocation& v_loc = st.location(act->location_key);
    const bool hub_staged_mode = st.route_operator && st.route_operator->gateway_hub_stay_info(v_loc).has_value();
    bool has_ontime_arrival = false;

    for (auto& [op_label, mv_evs] : query_all_non_myopic_move_chains(ctx, act->location_key)) {
      ExecCtx tmp_ctx = ctx;
      bool ok = true;
      for (const auto& ev : mv_evs) {
        auto ns = ev->apply(tmp_ctx);
        if (!ns.has_value()) {
          ok = false;
          break;
        }
        tmp_ctx = tmp_ctx.advance(std::move(*ns), ev);
      }
      if (!ok) continue;

      if (hub_staged_mode) {
        if (tmp_ctx.state.hour() <= act->latest_start + 1e-9 && act->is_open_on(st, tmp_ctx.state.day())) {
          std::vector<EventPtr> chain = std::move(mv_evs);
          chain.push_back(act);
          bundles.push_back(Bundle{aid + "_via_" + op_label, std::move(chain), aid});
          has_ontime_arrival = true;
        }
      } else {
        auto waits = synthesize_pre_activity_wait(st, tmp_ctx.state.day(), tmp_ctx.state.hour(), *act);
        if (!waits.has_value()) continue;
        std::vector<EventPtr> chain = std::move(mv_evs);
        chain.insert(chain.end(), waits->begin(), waits->end());
        chain.push_back(act);
        bundles.push_back(Bundle{aid + "_via_" + op_label, std::move(chain), aid});
      }
    }

    if (hub_staged_mode) {
      const bool added_today = append_hub_staged_bundles(ctx, act, {}, s.day(), s.hour(), "", bundles);
      if (!added_today && !has_ontime_arrival) {
        const auto u_hub = st.route_operator->gateway_hub_stay_info(st.location(s.current_loc));
        const std::string r = u_hub.has_value()
                                  ? ("Return to " + u_hub->first + " & stay overnight before morning departure")
                                  : "Overnight stay before morning departure";
        auto stay_origin = std::make_shared<const OvernightStayEvent>(
            s.current_loc, st.morning_departure_hour, 1, r, u_hub.has_value() ? u_hub->second : std::nullopt);
        append_hub_staged_bundles(ctx, act, {stay_origin}, s.day() + 1, st.morning_departure_hour, "StayOrigin+",
                                  bundles);
      }
    }
    return bundles;
  }

  std::vector<Bundle> expand_transitions(const ExecCtx& ctx) const override {
    if (is_terminal(ctx)) return {};
    const auto& s = ctx.state;
    const auto& st = ctx.env();
    std::vector<std::string> remaining;
    for (const auto& aid : activity_order_) {
      if (!s.completed_events.contains(aid)) remaining.push_back(aid);
    }

    std::vector<Bundle> bundles;
    if (remaining.empty()) {
      auto mark = std::make_shared<const MarkDepotReturnEvent>(depot_key_);
      if (s.current_loc == depot_key_) {
        Bundle b{"return_depot_noop", {mark}, DEPOT_RETURN_TARGET_KEY};
        if (within_max_days(ctx, b)) bundles.push_back(std::move(b));
      } else {
        for (auto& [label, mv_evs] : query_all_non_myopic_move_chains(ctx, depot_key_)) {
          mv_evs.push_back(mark);
          Bundle b{"return_via_" + label, std::move(mv_evs), DEPOT_RETURN_TARGET_KEY};
          if (within_max_days(ctx, b)) bundles.push_back(std::move(b));
        }
      }
    } else {
      for (const auto& aid : remaining) {
        const auto& act = activities_.at(aid);
        auto act_bundles = st.find_proposal_strategy(TARGET_ACCESS_PROPOSAL_KEY)
                               ? st.resolve_proposals(TARGET_ACCESS_PROPOSAL_KEY, *act, ctx)
                               : build_default_target_access_bundles(ctx, act);
        for (auto& b : act_bundles) {
          if (!within_max_days(ctx, b)) continue;
          if (b.target_key.empty()) b.target_key = aid;
          bundles.push_back(std::move(b));
        }
        if (optional_activity_ids_.contains(aid)) {
          bundles.push_back(Bundle{
              "skip_" + aid,
              {std::make_shared<const SkipActivityEvent>(
                  aid, act->title, "Skipped (winter closure / optional budget trade-off)", act->location_key)},
              aid});
        }
      }
    }

    if (!ctx.trajectory.empty() && ctx.trajectory.back()) {
      const auto& last_ev = *ctx.trajectory.back();
      if (last_ev.get_proposal_strategy(POST_EVENT_EGRESS_PROPOSAL_KEY) ||
          st.find_proposal_strategy(POST_EVENT_EGRESS_PROPOSAL_KEY)) {
        auto egress = st.resolve_proposals(POST_EVENT_EGRESS_PROPOSAL_KEY, last_ev, ctx);
        for (auto& b : egress) bundles.push_back(std::move(b));
      }
    }
    return bundles;
  }

  std::optional<std::vector<Bundle>> expand_transitions_for_target(
      const ExecCtx& ctx, const std::string& target_key) const override {
    if (is_terminal(ctx)) return std::vector<Bundle>{};
    const auto& s = ctx.state;
    const auto& st = ctx.env();
    std::vector<Bundle> bundles;

    if (s.completed_events.size() == activities_.size()) {
      auto mark = std::make_shared<const MarkDepotReturnEvent>(depot_key_);
      if (s.current_loc == depot_key_) {
        Bundle b{"return_depot_noop", {mark}, DEPOT_RETURN_TARGET_KEY};
        if (within_max_days(ctx, b)) bundles.push_back(std::move(b));
      } else {
        for (auto& [label, mv_evs] : query_all_non_myopic_move_chains(ctx, depot_key_)) {
          mv_evs.push_back(mark);
          Bundle b{"return_via_" + label, std::move(mv_evs), DEPOT_RETURN_TARGET_KEY};
          if (within_max_days(ctx, b)) bundles.push_back(std::move(b));
        }
      }
    } else {
      auto it = activities_.find(target_key);
      if (it == activities_.end() || s.completed_events.contains(target_key)) return std::nullopt;
      const auto& act = it->second;
      auto act_bundles = st.find_proposal_strategy(TARGET_ACCESS_PROPOSAL_KEY)
                             ? st.resolve_proposals(TARGET_ACCESS_PROPOSAL_KEY, *act, ctx)
                             : build_default_target_access_bundles(ctx, act);
      for (auto& b : act_bundles) {
        if (!within_max_days(ctx, b)) continue;
        if (b.target_key.empty()) b.target_key = target_key;
        bundles.push_back(std::move(b));
      }
      if (optional_activity_ids_.contains(target_key)) {
        bundles.push_back(Bundle{
            "skip_" + target_key,
            {std::make_shared<const SkipActivityEvent>(
                target_key, act->title, "Skipped (winter closure / optional budget trade-off)", act->location_key)},
            target_key});
      }
    }
    for (const auto& inj : this->open_proposers()) {
      auto extra = inj(ctx);
      bundles.insert(bundles.end(), std::make_move_iterator(extra.begin()), std::make_move_iterator(extra.end()));
    }
    return bundles;
  }

 private:
  bool within_max_days(const ExecCtx& ctx, const Bundle& bundle) const {
    if (!max_trip_days_.has_value()) return true;
    ExecCtx tmp = ctx;
    for (const auto& ev : bundle.events) {
      auto ns = ev->apply(tmp);
      if (!ns.has_value() || ns->day() >= *max_trip_days_) return false;
      tmp = tmp.advance(std::move(*ns), ev);
    }
    return true;
  }

  bool append_hub_staged_bundles(const ExecCtx& ctx, const ActivityPtr& act,
                                 const std::vector<EventPtr>& prefix_evs, int dep_day, double dep_hour,
                                 const std::string& prefix_label, std::vector<Bundle>& out) const {
    const auto& st = ctx.env();
    if (!st.route_operator) return false;
    const GeoLocation& u_loc = st.location(ctx.state.current_loc);
    const GeoLocation& v_loc = st.location(act->location_key);
    const auto hub_info = st.route_operator->gateway_hub_stay_info(v_loc);
    if (!hub_info.has_value()) return false;

    const auto& [hub_name, hub_lodge_cost] = *hub_info;
    const DateTime dep_dt = st.to_datetime(dep_day, dep_hour);
    const auto hub_strats = st.route_operator->search_hub_staged_arrival(RouteQuery{u_loc, v_loc, dep_dt});
    bool added = false;
    for (const auto& hs : hub_strats) {
      const auto [arr_d, arr_h] = st.from_datetime(hs.arrival_dt);
      if (arr_d != dep_day || arr_h > st.day_curfew_hour + 1e-9) continue;
      int nights = 1;
      int target_d = arr_d + 1;
      if (!act->is_open_on(st, target_d)) {
        if (!act->is_open_on(st, target_d + 1)) continue;
        nights = 2;
        ++target_d;
      }
      const auto feeders = st.route_operator->build_morning_inbound_feeders(
          v_loc, st.to_datetime(target_d, 0.0), act->earliest_start, act->latest_start);
      for (const auto& [wake_h, feeder_strat] : feeders) {
        auto stay = std::make_shared<const OvernightStayEvent>(
            act->location_key, wake_h, nights,
            "Stay @ " + hub_name + "; catch morning " + feeder_strat.provider_label, hub_lodge_cost);
        std::vector<EventPtr> chain = prefix_evs;
        chain.push_back(std::make_shared<const MoveEvent>(hs));
        chain.push_back(std::move(stay));
        chain.push_back(std::make_shared<const MoveEvent>(feeder_strat));
        chain.push_back(act);
        out.push_back(Bundle{act->activity_id + "_via_" + prefix_label + hs.provider_label + "+AM(" +
                                 feeder_strat.provider_label + ")",
                             std::move(chain), act->activity_id});
        added = true;
      }
    }
    return added;
  }
  std::vector<std::pair<std::string, std::vector<EventPtr>>> query_all_non_myopic_move_chains(
      const ExecCtx& ctx, const std::string& dest_key) const {
    const auto& st = ctx.env();
    const auto& s = ctx.state;
    const GeoLocation& u_loc = st.location(s.current_loc);
    const GeoLocation& v_loc = st.location(dest_key);
    const DateTime now_dt = st.to_datetime(s.day(), s.hour());

    std::vector<std::pair<std::string, std::vector<EventPtr>>> chains;
    const auto same_day_strats = st.enable_lookahead_horizon
                                     ? st.route_operator->search_same_day_horizon(u_loc, v_loc, now_dt, st.probe_hours)
                                     : st.route_operator->search_at_time(RouteQuery{u_loc, v_loc, now_dt});

    bool has_daytime_move = false;
    for (const auto& strat : same_day_strats) {
      const auto [dep_d, _dep_h] = st.from_datetime(strat.departure_dt);
      const auto [arr_d, arr_h] = st.from_datetime(strat.arrival_dt);
      if (dep_d != s.day()) continue;
      if (strat.covers_overnight_lodging && arr_d == s.day() + 1) {
        chains.emplace_back(strat.provider_label + "@Night",
                            std::vector<EventPtr>{std::make_shared<const MoveEvent>(strat)});
      } else if (!strat.covers_overnight_lodging && arr_d == s.day() && arr_h <= st.day_curfew_hour + 1e-9) {
        chains.emplace_back(strat.provider_label,
                            std::vector<EventPtr>{std::make_shared<const MoveEvent>(strat)});
        has_daytime_move = true;
      }
    }

    const bool explore_tmr = (!has_daytime_move) || (st.enable_optional_origin_stay && s.current_loc != depot_key_);
    if (explore_tmr) {
      const auto u_hub = st.route_operator ? st.route_operator->gateway_hub_stay_info(u_loc) : std::nullopt;
      const bool is_free_home = (s.current_loc == depot_key_ && u_loc.default_lodge_cost == 0);
      const std::string r = is_free_home
                                ? "Depart next morning from home depot"
                                : (u_hub.has_value()
                                       ? ("Return to " + u_hub->first + " & stay overnight before morning departure")
                                       : "Overnight stay before morning departure");
      const std::optional<int> stay_cost = is_free_home ? std::optional<int>(0)
                                                        : (u_hub.has_value() ? u_hub->second : std::nullopt);
      auto stay = std::make_shared<const OvernightStayEvent>(
          s.current_loc, st.morning_departure_hour, 1, r, stay_cost);
      const DateTime tmr_dt = st.to_datetime(s.day() + 1, st.morning_departure_hour);
      for (const auto& strat : st.route_operator->search_at_time(RouteQuery{u_loc, v_loc, tmr_dt})) {
        const auto [arr_d, arr_h] = st.from_datetime(strat.arrival_dt);
        if (!strat.covers_overnight_lodging && arr_d == s.day() + 1 && arr_h <= st.day_curfew_hour + 1e-9) {
          chains.emplace_back("StayOrigin+" + strat.provider_label,
                              std::vector<EventPtr>{stay, std::make_shared<const MoveEvent>(strat)});
        }
      }
    }
    return chains;
  }

  std::string depot_key_;
  std::unordered_map<std::string, ActivityPtr> activities_;
  std::vector<std::string> activity_order_;
  double start_hour_;
  std::set<std::string> optional_activity_ids_;
  std::optional<int> max_trip_days_;
};

// Alias preserving compatibility with MOTSP nomenclature.
using TSPProblem = TravelRouteProblem;

}  // namespace optimization::event_scheduling::travel_route
