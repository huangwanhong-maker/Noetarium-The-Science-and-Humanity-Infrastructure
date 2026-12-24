// Checks of optimization::event_scheduling::travel_route:
//   - Civil calendar & Haversine baseline invariants.
//   - Test 1:  10:00 AM horizon profile (Tokyo -> Kanazawa) retains Shinkansen, DayHighwayBus, AND 23:00 NightBus.
//   - Test 1b: Rural POI gateway staging G(A) (Eiheiji 14:30 -> Stage[Fukui Station Hub]+NightBus -> Tokyo).
//   - Test 2:  3-node full multi-strategy horizon exhaustive check with decentralized `.define_cost` overrides:
//              ExactParetoDPSolver === ExhaustiveTreeSolver (exact 1,012 leaves -> 54 Pareto vectors).
//   - Test 3:  Event-distributed `.define_proposal("target_access", ..., augment)` on a rural mountain event
//              injecting a direct charter/taxi-sprint transfer into the search queue: preserves DP === Tree
//              and unlocks a strictly faster itinerary on the global Pareto front.
//   - Test 4:  4-node 5-objective exact DP with CalendarPreferenceObjective verifying cache hits and
//              night-bus economy vs zero-night-bus fatigue trade-offs.
//   - Test 5:  10-node 5-objective full Japan catalog solved by `OpenEvolutionaryScheduler` (NSGA-II) with
//              dynamic mid-run search-space expansion via `on_generation` hook (open-system scaling).

#include <optimization/event_scheduling/travel_route/travel_route.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

using namespace optimization::event_scheduling;
using namespace optimization::event_scheduling::travel_route;

namespace {

std::unordered_map<std::string, GeoLocation> japan_locations() {
  return {
      {"tokyo", {"tokyo", "Tokyo", "Kanto", 35.6812, 139.7671, 4, 0, 3500}},
      {"ise_jingu", {"ise_jingu", "Ise Jingu", "Mie", 34.4559, 136.7258, 25, 13000, 6500}},
      {"koyasan", {"koyasan", "Koyasan", "Wakayama", 34.2143, 135.5843, 820, 19000, 6000}},
      {"eiheiji", {"eiheiji", "Eiheiji", "Fukui", 36.0558, 136.3556, 320, 16000, 7500}},
      {"kisokomagatake", {"kisokomagatake", "Kisokomagatake", "Nagano", 35.7894, 137.8039, 2956, 12000, 5500}},
      {"akadake", {"akadake", "Akadake", "Nagano", 35.9708, 138.3700, 2899, 14000, 5500}},
      {"nishihotaka_doppyo", {"nishihotaka_doppyo", "Nishihotaka Doppyo", "Gifu", 36.2789, 137.6247, 2701, 17000, 6500}},
      {"toyama_bay_city", {"toyama_bay_city", "Toyama Bay", "Toyama", 36.8172, 137.0394, 10, 12000, 8500}},
      {"kanazawa", {"kanazawa", "Kanazawa", "Ishikawa", 36.5621, 136.6627, 55, 13500, 9000}},
      {"yamanaka_natadera", {"yamanaka_natadera", "Yamanaka Onsen & Natadera", "Ishikawa", 36.2456, 136.3739, 170, 18000, 7500}},
      {"takayama", {"takayama", "Hida Takayama", "Gifu", 36.1461, 137.2522, 573, 15000, 7500}},
  };
}

std::unordered_map<std::string, GatewayConnectorSpec> japan_gateways() {
  return {
      {"kisokomagatake",
       {"kisokomagatake", "Komagane/Nagoya Hub", "Ina Bus Winter Line", 0.75, 1070,
        {8.0, 9.0, 10.0, 12.0, 14.0, 15.5}, 17.0, 0.45, 6400, 0, std::nullopt}},
      {"eiheiji",
       {"eiheiji", "Fukui Station Hub", "Keifuku Bus Eiheiji Liner", 0.50, 750,
        {8.3, 9.8, 10.8, 12.8, 14.3, 15.8}, 17.8, 0.35, 5600, 0, std::nullopt}},
      {"nishihotaka_doppyo",
       {"nishihotaka_doppyo", "Takayama Nohi Hub", "Nohi Bus Shinhotaka Line", 1.45, 2200,
        {7.0, 8.67, 9.67, 11.67, 13.67, 15.67}, 16.8, 1.05, 16000, 0, std::nullopt}},
      {"akadake",
       {"akadake", "Chino Station Hub", "Alpico Minoto Winter Line", 0.65, 1500,
        {8.6, 10.2, 14.5}, 16.5, 0.40, 6200, 0, std::nullopt}},
  };
}

std::unordered_map<std::string, TravelRouteProblem::ActivityPtr> japan_activities() {
  auto shukubo_halfboard = [](const TravelEvent&, const TravelExecutionContext& ctx, const TravelState& nxt) {
    int new_days = 0;
    for (int d : nxt.food_charged_days) {
      if (!ctx.state.food_charged_days.contains(d)) ++new_days;
    }
    return 19000.0 + 2000.0 * static_cast<double>(std::max(0, new_days - 1));
  };

  auto senjojiki_windchill = [](const TravelEvent& ev, const TravelExecutionContext& ctx, const TravelState& nxt) {
    const double base = ctx.env().eval_default_cost("alpine_fatigue_and_risk", ev, ctx, nxt);
    const auto* act = dynamic_cast<const ActivityEvent*>(&ev);
    const double actual_start = std::max(ctx.state.hour(), act ? act->earliest_start : 8.0);
    return base + 1.8 * std::max(0.0, actual_start - 9.0);
  };

  auto post_climb_onsen = [](const TravelEvent& ev, const TravelExecutionContext& ctx, const TravelState& nxt) {
    const double base = ctx.env().eval_default_cost("alpine_fatigue_and_risk", ev, ctx, nxt);
    if (AlpineFatigueAndRiskCost::recent_climb_flag(ctx.state) == 1) {
      return std::max(0.5, base - 2.2);
    }
    return base;
  };

  SiteVisitActivity koyasan_base("koyasan", "koyasan", "Koyasan Shukubo", "sacred", 5.5, 7.0, 15.0, true, 19000, 2.5, 1.2);
  auto koyasan = with_cost_override<SiteVisitActivity, TravelStaticContext, TravelState>(
      koyasan_base, "monetary_cost", shukubo_halfboard, "shukubo_halfboard");

  MountainClimbActivity kiso_base("kisokomagatake", "kisokomagatake", "Kisokomagatake", "mountain", 5.5, 8.0, 10.5,
                                  false, 0, 7.5, 2.8, 2956, 344);
  auto kiso = with_cost_override<MountainClimbActivity, TravelStaticContext, TravelState>(
      kiso_base, "alpine_fatigue_and_risk", senjojiki_windchill, "senjojiki_windchill_ridge");

  SiteVisitActivity yamanaka_base("yamanaka_natadera", "yamanaka_natadera", "Yamanaka Onsen & Natadera",
                                  "snow_nature", 4.5, 8.5, 13.5, false, 0, 1.8, 1.2);
  auto yamanaka = with_cost_override<SiteVisitActivity, TravelStaticContext, TravelState>(
      yamanaka_base, "alpine_fatigue_and_risk", post_climb_onsen, "post_climb_onsen_recovery", {"last_climb_day"});

  SiteVisitActivity takayama_base("takayama", "takayama", "Hida Takayama Onsen", "city_culture",
                                  6.0, 8.5, 13.0, false, 0, 2.4, 1.4);
  auto takayama = with_cost_override<SiteVisitActivity, TravelStaticContext, TravelState>(
      takayama_base, "alpine_fatigue_and_risk", post_climb_onsen, "post_climb_onsen_recovery", {"last_climb_day"});

  return {
      {"ise_jingu", std::make_shared<const SiteVisitActivity>("ise_jingu", "ise_jingu", "Ise Jingu", "sacred", 4.5, 6.0, 15.5, false, 0, 2.0, 0.5)},
      {"koyasan", koyasan},
      {"eiheiji", std::make_shared<const SiteVisitActivity>("eiheiji", "eiheiji", "Eiheiji", "sacred", 3.0, 8.5, 14.5, false, 0, 1.5, 1.0)},
      {"kisokomagatake", kiso},
      {"akadake", std::make_shared<const MountainClimbActivity>("akadake", "akadake", "Akadake", "mountain", 9.5, 7.0, 12.5, true, 14000, 9.0, 2.2, 2899, 1399)},
      {"nishihotaka_doppyo", std::make_shared<const MountainClimbActivity>("nishihotaka_doppyo", "nishihotaka_doppyo", "Nishihotaka Doppyo", "mountain", 5.5, 8.0, 10.0, false, 0, 7.5, 3.2, 2701, 545)},
      {"toyama_bay_city", std::make_shared<const SiteVisitActivity>("toyama_bay_city", "toyama_bay_city", "Toyama Bay", "sea", 6.5, 8.0, 14.0, false, 0, 2.0, 2.0)},
      {"kanazawa", std::make_shared<const SiteVisitActivity>("kanazawa", "kanazawa", "Kanazawa", "city_culture", 6.0, 7.5, 14.0, false, 0, 2.2, 1.2)},
      {"yamanaka_natadera", yamanaka},
      {"takayama", takayama},
  };
}

std::shared_ptr<CachedHorizonRouteOperator> make_japan_operator() {
  MultiModalRegimeConfig cfg;
  cfg.night_bus_label = "NightBus";
  auto ferry_pred = [](const GeoLocation& u, const GeoLocation& v) {
    return (u.lat > 37.85) != (v.lat > 37.85);
  };
  auto base = std::make_shared<GatewayHorizonMultiModalOperator>(
      japan_gateways(), /*enable_night_bus=*/true, /*enable_last_mile_taxi=*/true, /*num_travelers=*/2,
      default_haversine_road_resolver, ferry_pred, cfg);
  return std::make_shared<CachedHorizonRouteOperator>(
      base, /*bucket_minutes=*/30, std::set<std::string>{"2027-01-01", "2027-01-02", "2027-01-03", "2027-01-11"});
}

int count_night_buses(const TravelExecutionContext& ctx) {
  int n = 0;
  for (const auto& ev : ctx.trajectory) {
    if (const auto* mv = dynamic_cast<const MoveEvent*>(ev.get())) {
      if (mv->strategy.covers_overnight_lodging) ++n;
    }
  }
  return n;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const auto locs = japan_locations();
  const auto acts = japan_activities();

  // 0. Civil calendar & Haversine sanity checks.
  {
    const CivilDate d = CivilDate::parse_iso("2027-01-05");
    s.require("2027-01-05 ISO round-trip and weekday (Tuesday = 1)", d.to_iso() == "2027-01-05" && d.weekday() == 1);
    const CivilDate d2 = d.add_days(6);
    s.require("2027-01-11 is Monday (weekday = 0)", d2.to_iso() == "2027-01-11" && d2.weekday() == 0);
    const double km = haversine_km(locs.at("tokyo"), locs.at("kanazawa"));
    s.check("Tokyo-Kanazawa great-circle distance ~296 km", std::abs(km - 296.3), 1.0, "km");
  }

  // Test 1 & 1b: 10:00 AM Shinkansen vs 23:00 Night Bus + Rural POI Gateway Staging G(A).
  {
    auto op = make_japan_operator();
    const DateTime ready_10am = DateTime::parse_iso("2027-01-05T10:00:00");
    const auto strats = op->search_same_day_horizon(locs.at("tokyo"), locs.at("kanazawa"), ready_10am);

    bool has_shinkansen = false, has_day_bus = false, has_night_bus = false;
    for (const auto& st : strats) {
      if (st.provider_label.find("Shinkansen") != std::string::npos && st.fare == 14100 && !st.covers_overnight_lodging) {
        has_shinkansen = true;
      }
      if (st.provider_label.find("DayHighwayBus") != std::string::npos && st.fare == 7700 && !st.covers_overnight_lodging) {
        has_day_bus = true;
      }
      if (st.provider_label.find("NightBus") != std::string::npos && st.fare == 7200 && st.covers_overnight_lodging) {
        has_night_bus = true;
      }
    }
    s.require("Test 1: 10:00 AM horizon scan retains all 3 non-dominated regimes (Shinkansen ¥14,100, DayBus ¥7,700, NightBus ¥7,200)",
              strats.size() == 3 && has_shinkansen && has_day_bus && has_night_bus);

    const DateTime ready_eiheiji = DateTime::parse_iso("2027-01-06T14:30:00");
    const auto rural_strats = op->search_same_day_horizon(locs.at("eiheiji"), locs.at("tokyo"), ready_eiheiji);
    const bool has_staged_nb = std::any_of(rural_strats.begin(), rural_strats.end(), [](const TransportStrategy& st) {
      return st.provider_label.find("Stage[Fukui Station Hub]+NightBus") != std::string::npos &&
             st.covers_overnight_lodging;
    });
    s.require("Test 1b: Rural POI gateway staging (Eiheiji 14:30 -> Stage[Fukui Station Hub]+NightBus -> Tokyo)",
              has_staged_nb);
  }

  // Test 2: Formal equivalence `ExactParetoDPSolver === ExhaustiveTreeSolver` on 3-node multi-strategy horizon MOTSP
  // with decentralized per-event `.define_cost` overrides and non-monotone `last_climb_day` tag.
  double baseline_3n_min_duration = 0.0;
  std::set<optimization::problem::CostVector> exact_3n_vecs;
  {
    auto op = make_japan_operator();
    TravelStaticContext env;
    env.locations = locs;
    env.route_operator = op;
    env.start_date = "2027-01-05";

    TSPProblem prob("3-Node Full Multi-Strategy Horizon Exhaustive Check", "tokyo",
                    {acts.at("kisokomagatake"), acts.at("yamanaka_natadera"), acts.at("eiheiji")});
    prob.add_cost(std::make_shared<ElapsedDurationCost>())
        .add_cost(std::make_shared<FullTripMonetaryCost>())
        .add_cost(std::make_shared<TransitBurdenCost>())
        .add_cost(std::make_shared<AlpineFatigueAndRiskCost>());

    ExactParetoDPSolver dp;
    ExhaustiveTreeSolver bf;
    const auto dp_res = dp.solve(prob, env);
    const auto bf_res = bf.solve(prob, env);

    exact_3n_vecs = dp_res.unique_internal_cost_vectors();
    const auto bf_vecs = bf_res.unique_internal_cost_vectors();
    baseline_3n_min_duration = dp_res.front.solutions[dp_res.front.extreme_indices()[0]].public_costs[0];

    s.require("Test 2a: Full exhaustive tree evaluates exact 1,012 multi-strategy horizon trajectories",
              bf_res.terminal_count == 1012,
              "leaves=" + std::to_string(bf_res.terminal_count));
    s.require("Test 2b: ExactParetoDPSolver === ExhaustiveTreeSolver (exact 50 true Pareto vectors, zero rounding artefacts)",
              exact_3n_vecs == bf_vecs && exact_3n_vecs.size() == 50,
              "DP=" + std::to_string(exact_3n_vecs.size()) + " vs Tree=" + std::to_string(bf_vecs.size()));
    s.require("Test 2c: Pareto front is a valid antichain", dp_res.front.is_valid_antichain());

    // Verify OpenEvolutionaryScheduler recovers the exact extremes & high front coverage on 3-node benchmark.
    EvolutionaryOptions<TravelStaticContext> ga_opts;
    ga_opts.population_size = 48;
    ga_opts.generations = 40;
    ga_opts.seed = 2027;
    const auto ga_res = OpenEvolutionaryScheduler().solve(prob, env, ga_opts);
    const double ga_min_dur = ga_res.report.front.solutions[ga_res.report.front.extreme_indices()[0]].public_costs[0];
    const double dp_min_cost = dp_res.front.solutions[dp_res.front.extreme_indices()[1]].public_costs[1];
    const double ga_min_cost = ga_res.report.front.solutions[ga_res.report.front.extreme_indices()[1]].public_costs[1];
    s.require("Test 2d: OpenEvolutionaryScheduler recovers exact min-duration and min-cost extremes on 3-node MOTSP",
              ga_res.report.front.is_valid_antichain() &&
                  std::abs(ga_min_dur - baseline_3n_min_duration) <= 1e-4 &&
                  std::abs(ga_min_cost - dp_min_cost) <= 1.0,
              "GA_dur=" + std::to_string(ga_min_dur) + " (DP=" + std::to_string(baseline_3n_min_duration) +
                  "), GA_cost=" + std::to_string(ga_min_cost) + " (DP=" + std::to_string(dp_min_cost) + ")");
  }

  // Test 3: Dual Event-Distributed Proposal Control on `kisokomagatake`:
  // The mountain event itself injects a direct early-morning Tokyo -> Kisokomagatake Alpine Charter Taxi
  // into the candidate queue via `.define_proposal("target_access", ..., ProposalMergeMode::augment)`,
  // enabling a same-day summit before the 10:30 safe winter cutoff without waiting for a local feeder bus!
  {
    auto op = make_japan_operator();
    TravelStaticContext env;
    env.locations = locs;
    env.route_operator = op;
    env.start_date = "2027-01-05";

    const auto kiso_orig = std::static_pointer_cast<const MountainClimbActivity>(acts.at("kisokomagatake"));
    auto kiso_with_charter = with_proposal_override<MountainClimbActivity, TravelStaticContext, TravelState>(
        *kiso_orig,
        TravelRouteProblem::TARGET_ACCESS_PROPOSAL_KEY,
        [kiso_orig](const TravelEvent&, const TravelExecutionContext& ctx) -> std::vector<TransitionBundle<TravelStaticContext, TravelState>> {
          const auto& st = ctx.env();
          const auto& cur = ctx.state;
          if (cur.current_loc != "tokyo" || cur.hour() > 7.5) return {};
          const DateTime dep = st.to_datetime(cur.day(), cur.hour());
          const DateTime arr = dep.add_hours(2.75);  // Direct alpine charter arrives 09:45 -> makes 10:30 cutoff!
          TransportStrategy charter{
              "tokyo", "kisokomagatake", "AlpineCharterTaxi", "taxi",
              dep, arr, 24000, 235.0, 0, false, 0.2, false, {}, std::nullopt, false};
          auto mv = std::make_shared<const MoveEvent>(charter);
          return {TransitionBundle<TravelStaticContext, TravelState>{
              "kisokomagatake_via_AlpineCharterTaxi", {mv, kiso_orig}, "kisokomagatake"}};
        },
        ProposalMergeMode::augment,
        "alpine_charter_sprint_proposal");

    TSPProblem prob("3-Node + Event-Distributed Proposal", "tokyo",
                    {kiso_with_charter, acts.at("yamanaka_natadera"), acts.at("eiheiji")});
    prob.add_cost(std::make_shared<ElapsedDurationCost>())
        .add_cost(std::make_shared<FullTripMonetaryCost>())
        .add_cost(std::make_shared<TransitBurdenCost>())
        .add_cost(std::make_shared<AlpineFatigueAndRiskCost>());

    const auto dp_res = ExactParetoDPSolver().solve(prob, env);
    const auto bf_res = ExhaustiveTreeSolver().solve(prob, env);
    const double new_min_dur = dp_res.front.solutions[dp_res.front.extreme_indices()[0]].public_costs[0];

    s.require("Test 3a: Event-distributed `.define_proposal` grows search tree while keeping Exact DP === Exhaustive Tree",
              bf_res.terminal_count > 1012 &&
                  dp_res.unique_internal_cost_vectors() == bf_res.unique_internal_cost_vectors(),
              "leaves=" + std::to_string(bf_res.terminal_count) + ", pareto=" + std::to_string(dp_res.front.size()));
    s.require("Test 3b: Event-injected AlpineCharterTaxi strictly improves minimum elapsed trip duration",
              new_min_dur < baseline_3n_min_duration - 0.1,
              "baseline=" + std::to_string(baseline_3n_min_duration) + "d -> charter=" + std::to_string(new_min_dur) + "d");
  }

  // Test 4: 4-node 5-objective exact DP with CalendarPreferenceObjective verifying cache hits and
  // night-bus economy vs zero-night-bus fatigue trade-offs.
  {
    auto op = make_japan_operator();
    TravelStaticContext env;
    env.locations = locs;
    env.route_operator = op;
    env.start_date = "2027-01-05";
    env.num_travelers = 2;
    env.enable_lookahead_horizon = true;
    env.calendar_scores = {
        {"2027-01-05", 5.0}, {"2027-01-06", 0.5}, {"2027-01-07", 4.5},
        {"2027-01-08", 2.0}, {"2027-01-09", -0.5}, {"2027-01-10", -0.5}, {"2027-01-11", 3.0},
    };

    CalendarPreferenceParams cal_params;
    cal_params.return_date_bonuses["2027-01-08"] = 1.0;

    TSPProblem prob("4-Node 5-Objective Gateway-Horizon Winter Japan MOTSP", "tokyo",
                    {acts.at("kanazawa"), acts.at("eiheiji"), acts.at("kisokomagatake"), acts.at("koyasan")});
    prob.add_cost(std::make_shared<ElapsedDurationCost>())
        .add_cost(std::make_shared<FullTripMonetaryCost>())
        .add_cost(std::make_shared<TransitBurdenCost>())
        .add_cost(std::make_shared<AlpineFatigueAndRiskCost>())
        .add_cost(std::make_shared<CalendarPreferenceObjective>("auspiciousness", cal_params, "Calendar Preference", "pt"));

    const auto res = ExactParetoDPSolver().solve(prob, env);
    const auto ext = res.front.extreme_indices();
    const int cheap_nb = count_night_buses(res.front.solutions[ext[1]].decision.ctx);
    const int low_fat_nb = count_night_buses(res.front.solutions[ext[3]].decision.ctx);
    const double cheap_cost = res.front.solutions[ext[1]].public_costs[1];
    const double low_fat_cost = res.front.solutions[ext[3]].public_costs[1];
    const double cheap_fat = res.front.solutions[ext[1]].public_costs[3];
    const double low_fat_fat = res.front.solutions[ext[3]].public_costs[3];

    s.require("Test 4a: 4-node 5-objective exact DP yields valid Pareto antichain with high cache hit ratio",
              !res.front.empty() && res.front.is_valid_antichain() && op->cache_hits() > op->api_calls(),
              "pareto=" + std::to_string(res.front.size()) + ", hits=" + std::to_string(op->cache_hits()) +
                  "/" + std::to_string(op->api_calls()));
    s.require("Test 4b: Cheapest solution uses overnight night buses while lowest-fatigue uses zero night buses",
              cheap_nb >= 1 && low_fat_nb == 0 && cheap_cost < low_fat_cost && low_fat_fat < cheap_fat,
              "cheap(cost=" + std::to_string(cheap_cost) + ", nb=" + std::to_string(cheap_nb) +
                  ") vs low_fat(cost=" + std::to_string(low_fat_cost) + ", nb=" + std::to_string(low_fat_nb) + ")");
  }

  // Test 5: Full 10-node 5-objective Japan Winter Catalog solved by OpenEvolutionaryScheduler (NSGA-II)
  // with dynamic mid-run open-system search-space expansion (widening departure probe hours at generation 15).
  {
    auto op = make_japan_operator();
    TravelStaticContext env;
    env.locations = locs;
    env.route_operator = op;
    env.start_date = "2027-01-05";
    env.num_travelers = 2;
    env.enable_lookahead_horizon = true;
    env.probe_hours = {17.0};  // Starts narrow; open-system hook widens horizon mid-run!
    env.calendar_scores = {
        {"2027-01-05", 5.0}, {"2027-01-06", 0.5}, {"2027-01-07", 4.5},
        {"2027-01-08", 2.0}, {"2027-01-09", -0.5}, {"2027-01-10", -0.5}, {"2027-01-11", 3.0},
    };

    std::vector<TravelRouteProblem::ActivityPtr> all_ten = {
        acts.at("ise_jingu"), acts.at("koyasan"), acts.at("eiheiji"), acts.at("kisokomagatake"),
        acts.at("akadake"), acts.at("nishihotaka_doppyo"), acts.at("toyama_bay_city"),
        acts.at("kanazawa"), acts.at("yamanaka_natadera"), acts.at("takayama"),
    };
    TSPProblem prob("10-Node Full Open-System Japan Winter MOTSP", "tokyo", all_ten);
    prob.add_cost(std::make_shared<ElapsedDurationCost>())
        .add_cost(std::make_shared<FullTripMonetaryCost>())
        .add_cost(std::make_shared<TransitBurdenCost>())
        .add_cost(std::make_shared<AlpineFatigueAndRiskCost>())
        .add_cost(std::make_shared<CalendarPreferenceObjective>("auspiciousness", CalendarPreferenceParams{}, "Calendar Preference", "pt"));

    bool expanded_mid_run = false;
    EvolutionaryOptions<TravelStaticContext> opts;
    opts.population_size = 56;
    opts.generations = 35;
    opts.seed = 20270105;
    opts.on_generation = [&](std::size_t gen, std::size_t, std::vector<TravelStaticContext>& ctxs) {
      if (gen == 12) {
        // Dynamically widen departure-time lookahead probes mid-evolution (open-system queue expansion)!
        ctxs[0].probe_hours = {13.0, 17.0, 22.5};
        ctxs[0].enable_optional_origin_stay = true;
        expanded_mid_run = true;
      }
    };

    const auto ga_res = OpenEvolutionaryScheduler().solve(prob, env, opts);
    const auto& front = ga_res.report.front;
    const auto ext = front.extreme_indices();
    const int cheap_nb = count_night_buses(front.solutions[ext[1]].decision.ctx);
    const int low_fat_nb = count_night_buses(front.solutions[ext[3]].decision.ctx);

    s.require("Test 5a: OpenEvolutionaryScheduler solves 10-node 5-objective open problem with valid Pareto archive",
              expanded_mid_run && front.size() >= 10 && front.is_valid_antichain() && ga_res.feasible_evaluations > 100,
              "pareto=" + std::to_string(front.size()) + ", evals=" + std::to_string(ga_res.evaluations) +
                  ", elapsed=" + std::to_string(ga_res.report.elapsed_seconds) + "s");
    s.require("Test 5b: Open GA discovers night-bus economy vs lower-fatigue trade-off across 10 destinations",
              cheap_nb >= 1 && front.solutions[ext[1]].public_costs[1] < front.solutions[ext[3]].public_costs[1] &&
                  low_fat_nb <= cheap_nb,
              "cheap_nb=" + std::to_string(cheap_nb) + ", low_fat_nb=" + std::to_string(low_fat_nb));
  }

  // Test 6: Hub-staged overnight arrival + morning feeder, shinkansen_predicate, optional activities,
  // TripValueObjective, and strict max_trip_days enforcement including depot return.
  {
    std::unordered_map<std::string, GatewayConnectorSpec> gws = {
        {"kisokomagatake", {"kisokomagatake", "駒ヶ根駅枢纽", "伊那バス+RW", 1.20, 1070,
                            {8.0, 9.0, 10.0}, 16.0, std::nullopt, std::nullopt, 1300, std::nullopt}},
        {"koyasan", {"koyasan", "大阪難波/橋本枢纽", "南海高野線+ケーブル", 1.55, 1430,
                     {8.0, 9.0, 10.0, 11.0, 12.0, 13.0, 14.0}, 17.0, std::nullopt, std::nullopt, 0, 10000}},
    };
    MultiModalRegimeConfig cfg;
    cfg.accurate_staged_in_vehicle_hours = true;
    cfg.stage_overnight_at_hub = true;
    cfg.max_night_bus_wait_hours = 6.5;
    auto base_op = std::make_shared<GatewayHorizonMultiModalOperator>(
        gws, /*enable_night_bus=*/true, /*enable_last_mile_taxi=*/true, /*num_travelers=*/2,
        default_haversine_road_resolver, nullptr, cfg,
        std::vector<DirectCorridorSpec>{},
        [](const GeoLocation& u, const GeoLocation& v) { return u.region != v.region; },
        [](const GeoLocation& u, const GeoLocation& v) { return u.key == "tokyo" && v.key == "kanazawa"; });
    auto op = std::make_shared<CachedHorizonRouteOperator>(base_op, 30);

    TravelStaticContext env;
    env.locations = locs;
    env.route_operator = op;
    env.start_date = "2027-01-05";
    env.num_travelers = 2;

    auto kiso_v = std::make_shared<MountainClimbActivity>(
        "kisokomagatake", "kisokomagatake", "木曽駒ヶ岳", "mountain", 5.0, 9.2, 10.2, false, 0, 8.5, 3.5, 2956, 344, 9.5, "駒ヶ根");
    auto koya_v = std::make_shared<SiteVisitActivity>(
        "koyasan", "koyasan", "高野山", "sacred", 5.5, 7.0, 15.0, true, 19000, 2.2, 1.2, 9.5, "大阪難波");
    auto kana_v = std::make_shared<SiteVisitActivity>(
        "kanazawa", "kanazawa", "金沢", "city_culture", 4.5, 8.5, 15.0, false, 0, 1.2, 0.8, 7.0, "金沢");

    TSPProblem prob("Hub-Staged + Optional + MaxDays", "tokyo", {kiso_v, koya_v, kana_v}, 7.0,
                    /*optional_activity_ids=*/{"koyasan", "kanazawa"}, /*max_trip_days=*/3);
    prob.add_cost(std::make_shared<ElapsedDurationCost>())
        .add_cost(std::make_shared<FullTripMonetaryCost>())
        .add_cost(std::make_shared<AlpineFatigueAndRiskCost>())
        .add_cost(std::make_shared<TripValueObjective>());

    const auto res = ExactParetoDPSolver().solve(prob, env);
    bool all_within_3d = !res.front.empty();
    bool saw_morning_feeder = false;
    bool saw_skip = false;
    for (const auto& sol : res.front.solutions) {
      if (sol.decision.ctx.state.day() >= 3) all_within_3d = false;
      for (const auto& ev : sol.decision.ctx.trajectory) {
        if (const auto* mv = dynamic_cast<const MoveEvent*>(ev.get())) {
          if (mv->strategy.mode == "last_mile_feeder") saw_morning_feeder = true;
        }
        if (dynamic_cast<const SkipActivityEvent*>(ev.get()) != nullptr) saw_skip = true;
      }
    }
    s.require("Test 6a: Hub-staged overnight arrival emits real morning feeder without evening trailhead teleport",
              saw_morning_feeder && res.front.is_valid_antichain(),
              "pareto=" + std::to_string(res.front.size()));
    s.require("Test 6b: Strict max_trip_days=3 holds including depot return with optional SkipActivityEvent",
              all_within_3d && saw_skip,
              "all_within_3d=" + std::to_string(all_within_3d) + ", saw_skip=" + std::to_string(saw_skip));

    // Test 6c: Level-2 hard cost upper bound (`set_cost_upper_bound`) strictly caps monetary cost across all Pareto optima.
    prob.set_cost_upper_bound("monetary_cost", 45000.0);
    const auto res_cap = ExactParetoDPSolver().solve(prob, env);
    bool all_under_cap = !res_cap.front.empty();
    for (const auto& sol : res_cap.front.solutions) {
      if (sol.public_costs[1] > 45000.0 + 1e-6) all_under_cap = false;
    }
    s.require("Test 6c: Level-2 set_cost_upper_bound enforces hard monetary ceiling across Pareto front",
              all_under_cap && res_cap.front.is_valid_antichain(),
              "pareto=" + std::to_string(res_cap.front.size()));

    // Test 6d: Structured EventSchedule + WGS 84 GeoPoint + geodesy::geodesic + ADR 0079 SpaceTime & GeoJSON GIS export.
    const auto& sol0 = res.front.solutions.front().decision;
    const auto& sched = sol0.schedule;
    bool has_geo_coords = !sched.empty();
    bool has_move_endpoints = false;
    for (const auto& entry : sched.entries) {
      if (entry.end_time.period < entry.start_time.period ||
          (entry.end_time.period == entry.start_time.period && entry.end_time.clock + 1e-9 < entry.start_time.clock)) {
        has_geo_coords = false;
      }
      if (entry.kind() != "skip_activity") {
        if (!tag_as_double(entry.annotation("lat")).has_value() ||
            !tag_as_double(entry.annotation("lon")).has_value()) {
          has_geo_coords = false;
        }
      }
      if (entry.kind() == "move" &&
          tag_as_double(entry.annotation("origin_lat")).has_value() &&
          tag_as_double(entry.annotation("dest_lat")).has_value()) {
        has_move_endpoints = true;
      }
    }
    const double geo_tokyo_kiso = geodesic_km(locs.at("tokyo"), locs.at("kisokomagatake"));
    const double hav_tokyo_kiso = haversine_km(locs.at("tokyo"), locs.at("kisokomagatake"));
    const auto geod_roundtrip = GeoPoint::from_geodetic(locs.at("kisokomagatake").geo_point().to_geodetic());
    const auto gis_sum = gis::summarize_schedule_gis(sched, env);
    const std::string st_json = gis::schedule_to_spacetime_json(sched, env, "TestTrip");
    const std::string geojson = gis::schedule_to_geojson(sched, env, "TestTrip");
    s.require("Test 6d: EventSchedule carries expected times, WGS 84 GeoPoint (geodesy::figure/geodesic), and GIS SpaceTime/GeoJSON export",
              has_geo_coords && has_move_endpoints &&
                  std::abs(geo_tokyo_kiso - hav_tokyo_kiso) < 1.5 &&
                  geod_roundtrip == locs.at("kisokomagatake").geo_point() &&
                  gis_sum.total_geodesic_km > 100.0 &&
                  st_json.find("\"kind\":\"events\"") != std::string::npos &&
                  st_json.find("\"kind\":\"tracks\"") != std::string::npos &&
                  st_json.find("\"kind\":\"flows\"") != std::string::npos &&
                  geojson.find("\"FeatureCollection\"") != std::string::npos &&
                  geojson.find("\"LineString\"") != std::string::npos,
              "entries=" + std::to_string(sched.size()) + ", geodesic_km=" + std::to_string(gis_sum.total_geodesic_km));
  }

  return s.done();
}
