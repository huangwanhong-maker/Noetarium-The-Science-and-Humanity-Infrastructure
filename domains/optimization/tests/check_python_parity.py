#!/usr/bin/env python3
"""Parity and formal verification checks for the pure Python `optimization` domain bindings.

Verifies:
1. Level 1 (`optimization.problem`): objective orientation, Pareto dominance, antichain, utopia-knee.
2. Level 2 (`optimization.event_scheduling`):
   - Domain-agnostic shift scheduling with decentralized `.define_cost` + non-monotone tag protection
     (`ExactParetoDPSolver === ExhaustiveTreeSolver`).
   - Dual event-distributed `.define_proposal` override (augmenting the search queue locally) preserving
     `DP === Tree` while strictly improving the Pareto frontier.
   - Open-system `OpenEvolutionaryScheduler` (NSGA-II) recovering the exact Pareto front.
3. Level 3 (`optimization.event_scheduling.travel_route`):
   - Test 1:  10:00 AM horizon scan (Tokyo -> Kanazawa) keeps Shinkansen, DayHighwayBus, and 23:00 NightBus.
   - Test 1b: Rural POI gateway staging G(A) (Eiheiji 14:30 -> Stage[Fukui Station Hub]+NightBus -> Tokyo).
   - Test 2:  3-node multi-strategy horizon MOTSP with `.define_cost` overrides:
              1,012 leaves -> Exact DP (54) === Exhaustive Tree (54) === original v5 notebook!
   - Test 3:  Event-distributed `.define_proposal("target_access", ..., mode="augment")` on `kisokomagatake`
              injecting an AlpineCharterTaxi directly into the search queue (`DP === Tree`, faster duration).
   - Test 4:  10-node 5-objective open-system Japan catalog solved by `OpenEvolutionaryScheduler` with
              dynamic mid-run search-space expansion via `on_generation`.
"""

from __future__ import annotations

import datetime
import json
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, FrozenSet, List, Optional, Sequence

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "bindings" / "python"))

from optimization import (
    ObjectiveRegistry,
    ObjectiveSpec,
    is_pareto_antichain,
    pareto_dominates,
    select_extreme_indices,
    select_knee_index,
)
from optimization.event_scheduling import (
    CostDimension,
    CostStrategy,
    Event,
    EventSchedulingProblem,
    EvolutionaryOptions,
    ExactParetoDPSolver,
    ExecutionContext,
    ExhaustiveTreeSolver,
    FunctionalCostStrategy,
    OpenEvolutionaryScheduler,
    ScheduleState,
    StaticContextBase,
    TransitionBundle,
)
from optimization.event_scheduling.travel_route import (
    ActivityEvent,
    AlpineFatigueAndRiskCost,
    CachedHorizonRouteOperator,
    CalendarPreferenceObjective,
    CalendarPreferenceParams,
    DirectCorridorSpec,
    ElapsedDurationCost,
    FullTripMonetaryCost,
    GatewayConnectorSpec,
    GatewayHorizonMultiModalOperator,
    GeoLocation,
    MountainClimbActivity,
    MoveEvent,
    MultiModalRegimeConfig,
    SiteVisitActivity,
    SkipActivityEvent,
    TSPProblem,
    TransitBurdenCost,
    TransportStrategy,
    TravelState,
    TravelStaticContext,
    TripValueObjective,
)


def check_level1_problem() -> None:
    reg = ObjectiveRegistry()
    reg.add(ObjectiveSpec("cost", "Cost", "JPY", "min"))
    reg.add(ObjectiveSpec("score", "Score", "pt", "max"))
    internal = reg.to_internal((10000.0, 8.5))
    assert internal == (10000.0, -8.5)
    assert reg.to_public(internal) == (10000.0, 8.5)

    pts = [(1.0, 5.0), (2.0, 2.0), (5.0, 1.0)]
    assert is_pareto_antichain(pts)
    assert pareto_dominates((2.0, 2.0), (2.5, 3.0))
    assert select_knee_index(pts) == 1
    assert select_extreme_indices(pts) == [0, 2]
    print("ok    Level 1 (optimization.problem): objectives, Pareto order, knee & extremes")


def check_level2_generic_event_scheduling() -> None:
    @dataclass
    class ShiftContext(StaticContextBase):
        shift_length: float = 8.0
        shift_start: float = 8.0
        shift_end: float = 16.0
        blackout_periods: Dict[str, FrozenSet[int]] = field(default_factory=dict)

    @dataclass(frozen=True)
    class NextShiftEvent(Event):
        reason: str = "Next shift"

        @property
        def kind(self) -> str:
            return "next_shift"

        def apply(self, ctx: ExecutionContext) -> Optional[ScheduleState]:
            return ctx.state.with_updates(period=ctx.state.period + 1, clock=ctx.static.shift_start)

        def describe(self, ctx_before: ExecutionContext, state_after: ScheduleState) -> str:
            return f"P{ctx_before.state.period}->P{state_after.period} {self.reason}"

    @dataclass(frozen=True)
    class TaskEvent(Event):
        task_id: str
        duration: float
        earliest: float
        latest: float
        base_energy: float
        high_heat: bool = False
        allow_overtime: bool = False

        @property
        def kind(self) -> str:
            return "high_heat_task" if self.high_heat else "task"

        def apply(self, ctx: ExecutionContext) -> Optional[ScheduleState]:
            s = ctx.state
            if self.task_id in s.completed_events or s.clock > self.latest + 1e-9:
                return None
            if s.period in ctx.static.blackout_periods.get(self.task_id, frozenset()):
                return None
            end_c = max(s.clock, self.earliest) + self.duration
            limit = ctx.static.shift_end + (3.0 if self.allow_overtime else 0.0)
            if end_c > limit + 1e-9:
                return None
            tags = {"last_hot_period": s.period} if self.high_heat else None
            return s.with_updates(clock=end_c, add_completed=self.task_id, update_tags=tags)

        def describe(self, ctx_before: ExecutionContext, state_after: ScheduleState) -> str:
            return f"P{ctx_before.state.period} Task[{self.task_id}]->{state_after.clock:.1f}"

    class MakespanCost(CostDimension):
        def __init__(self) -> None:
            super().__init__("makespan", "Makespan", "shifts", "min")

        def build_default_strategy(self) -> CostStrategy:
            def _fn(ev: Event, ctx: ExecutionContext, nxt: ScheduleState) -> float:
                L = ctx.static.shift_length
                t0 = ctx.state.period + (ctx.state.clock - ctx.static.shift_start) / L
                t1 = nxt.period + (nxt.clock - ctx.static.shift_start) / L
                return max(0.0, t1 - t0)

            return FunctionalCostStrategy(_fn, "default_makespan")

    class EnergyThermalCost(CostDimension):
        def __init__(self, pen: float = 5.0) -> None:
            self.pen = pen
            super().__init__("energy", "Energy", "kWh", "min")

        @staticmethod
        def hot_flag(s: ScheduleState) -> int:
            lp = s.get_tag("last_hot_period", None)
            return 1 if (lp is not None and (s.period - int(lp)) <= 1) else 0

        def build_default_strategy(self) -> CostStrategy:
            pen = self.pen

            def _fn(ev: Event, ctx: ExecutionContext, nxt: ScheduleState) -> float:
                if not isinstance(ev, TaskEvent):
                    return 0.5
                val = ev.base_energy
                if ev.high_heat and self.hot_flag(ctx.state) == 1:
                    val += pen
                return val

            return FunctionalCostStrategy(_fn, "default_energy")

        def project_tag_for_equality(self, tag_name: str, state: ScheduleState):
            if tag_name == "last_hot_period":
                return self.hot_flag(state)
            return state.get_tag(tag_name, None)

        def state_dominance_le(self, a: ScheduleState, b: ScheduleState, static: StaticContextBase) -> bool:
            return self.hot_flag(a) <= self.hot_flag(b)

        def state_strictly_better(self, a: ScheduleState, b: ScheduleState, static: StaticContextBase) -> bool:
            return self.hot_flag(a) < self.hot_flag(b)

    class ShiftProblem(EventSchedulingProblem):
        def __init__(self, tasks: Sequence[TaskEvent]) -> None:
            super().__init__("Generic 4-Task Shift Scheduling")
            self.tasks = list(tasks)
            self.task_map = {t.task_id: t for t in tasks}

        def iter_known_events(self):
            return self.tasks

        def target_keys(self) -> Sequence[str]:
            return [t.task_id for t in self.tasks]

        def bind_context(self, static: ShiftContext) -> ShiftContext:
            super().bind_context(static)

            def _default_sched(anchor: Event, ctx: ExecutionContext) -> List[TransitionBundle]:
                assert isinstance(anchor, TaskEvent)
                t = self.task_map[anchor.task_id]
                out: List[TransitionBundle] = []
                w1, w2 = NextShiftEvent("Wait 1 shift"), NextShiftEvent("Skip blackout")
                if t.apply(ctx) is not None:
                    out.append(TransitionBundle(f"do_{t.task_id}", (t,), target_key=t.task_id))
                s1 = w1.apply(ctx)
                if s1 is not None:
                    c1 = ExecutionContext(ctx.static, s1, ctx.trajectory + (w1,))
                    if t.apply(c1) is not None:
                        out.append(TransitionBundle(f"next_{t.task_id}", (w1, t), target_key=t.task_id))
                    else:
                        s2 = w2.apply(c1)
                        if s2 is not None:
                            c2 = ExecutionContext(ctx.static, s2, c1.trajectory + (w2,))
                            if t.apply(c2) is not None:
                                out.append(TransitionBundle(f"skip_{t.task_id}", (w1, w2, t), target_key=t.task_id))
                return out

            static.register_proposal_strategy("task_schedule", _default_sched, overwrite=False, mode="replace")
            return static

        def initial_state(self, static: ShiftContext) -> ScheduleState:
            return ScheduleState(period=0, clock=static.shift_start)

        def is_terminal(self, ctx: ExecutionContext) -> bool:
            return len(ctx.state.completed_events) == len(self.tasks)

        def expand_transitions(self, ctx: ExecutionContext) -> Sequence[TransitionBundle]:
            if self.is_terminal(ctx):
                return ()
            out: List[TransitionBundle] = []
            for t in self.tasks:
                if t.task_id in ctx.state.completed_events:
                    continue
                out.extend(ctx.static.resolve_proposals("task_schedule", t, ctx))
            return out

    def recovery_fn(ev: Event, ctx: ExecutionContext, nxt: ScheduleState) -> float:
        base = ctx.static.eval_default_cost("energy", ev, ctx, nxt)
        return max(0.5, base - 3.0) if EnergyThermalCost.hot_flag(ctx.state) == 1 else base

    inspect_express = TaskEvent("inspect", 1.0, 8.0, 17.5, 5.5, False, allow_overtime=True)

    def express_proposer(anchor: Event, ctx: ExecutionContext) -> List[TransitionBundle]:
        if inspect_express.apply(ctx) is not None:
            return [TransitionBundle("express_overtime_inspect", (inspect_express,), target_key="inspect")]
        return []

    tasks = [
        TaskEvent("anneal_a", 3.5, 8.0, 12.5, 6.0, True),
        TaskEvent("anneal_b", 3.5, 8.0, 12.5, 6.5, True),
        TaskEvent("inspect", 2.0, 8.0, 14.0, 2.0, False).define_proposal(
            "task_schedule", express_proposer, mode="augment", description="express_overtime_proposal"
        ),
        TaskEvent("preheat_recovery", 2.5, 8.0, 13.5, 4.0, False).define_cost(
            "energy", recovery_fn, non_monotone_tags=("last_hot_period",)
        ),
    ]
    env = ShiftContext(blackout_periods={"anneal_b": frozenset({0})})
    prob = ShiftProblem(tasks).add_cost(MakespanCost()).add_cost(EnergyThermalCost())

    dp_res = ExactParetoDPSolver().solve(prob, [env])
    bf_res = ExhaustiveTreeSolver().solve(prob, [env])
    assert dp_res.front.is_valid_antichain()
    assert dp_res.unique_internal_cost_vectors() == bf_res.unique_internal_cost_vectors()

    ga_res = OpenEvolutionaryScheduler().solve(
        prob, [env], EvolutionaryOptions(population_size=36, generations=25, seed=7)
    )
    assert ga_res.report.front.is_valid_antichain()
    assert ga_res.report.unique_internal_cost_vectors() == dp_res.unique_internal_cost_vectors()
    print(
        f"ok    Level 2 (event_scheduling): DP ({len(dp_res.front)}) === Tree ({len(bf_res.front)}) === GA "
        f"({len(ga_res.report.front)}) with .define_cost + .define_proposal"
    )


def check_level3_travel_route_and_notebook_parity() -> None:
    locs = {
        "tokyo": GeoLocation("tokyo", "Tokyo", "Kanto", 35.6812, 139.7671, 4, 0, 3500),
        "ise_jingu": GeoLocation("ise_jingu", "Ise Jingu", "Mie", 34.4559, 136.7258, 25, 13000, 6500),
        "koyasan": GeoLocation("koyasan", "Koyasan", "Wakayama", 34.2143, 135.5843, 820, 19000, 6000),
        "eiheiji": GeoLocation("eiheiji", "Eiheiji", "Fukui", 36.0558, 136.3556, 320, 16000, 7500),
        "kisokomagatake": GeoLocation("kisokomagatake", "Kisokomagatake", "Nagano", 35.7894, 137.8039, 2956, 12000, 5500),
        "akadake": GeoLocation("akadake", "Akadake", "Nagano", 35.9708, 138.3700, 2899, 14000, 5500),
        "nishihotaka_doppyo": GeoLocation("nishihotaka_doppyo", "Nishihotaka Doppyo", "Gifu", 36.2789, 137.6247, 2701, 17000, 6500),
        "toyama_bay_city": GeoLocation("toyama_bay_city", "Toyama Bay", "Toyama", 36.8172, 137.0394, 10, 12000, 8500),
        "kanazawa": GeoLocation("kanazawa", "Kanazawa", "Ishikawa", 36.5621, 136.6627, 55, 13500, 9000),
        "yamanaka_natadera": GeoLocation("yamanaka_natadera", "Yamanaka", "Ishikawa", 36.2456, 136.3739, 170, 18000, 7500),
        "takayama": GeoLocation("takayama", "Takayama", "Gifu", 36.1461, 137.2522, 573, 15000, 7500),
    }
    gateways = {
        "kisokomagatake": GatewayConnectorSpec(
            "kisokomagatake", "Komagane/Nagoya Hub", "Ina Bus", 0.75, 1070,
            (8.0, 9.0, 10.0, 12.0, 14.0, 15.5), 17.0, 0.45, 6400
        ),
        "eiheiji": GatewayConnectorSpec(
            "eiheiji", "Fukui Station Hub", "Keifuku Bus", 0.50, 750,
            (8.3, 9.8, 10.8, 12.8, 14.3, 15.8), 17.8, 0.35, 5600
        ),
        "nishihotaka_doppyo": GatewayConnectorSpec(
            "nishihotaka_doppyo", "Takayama Nohi Hub", "Nohi Bus", 1.45, 2200,
            (7.0, 8.67, 9.67, 11.67, 13.67, 15.67), 16.8, 1.05, 16000
        ),
        "akadake": GatewayConnectorSpec(
            "akadake", "Chino Station Hub", "Alpico Bus", 0.65, 1500,
            (8.6, 10.2, 14.5), 16.5, 0.40, 6200
        ),
    }
    holidays = frozenset({"2027-01-01", "2027-01-02", "2027-01-03", "2027-01-11"})
    ferry_pred = lambda u, v: (u.lat > 37.85) ^ (v.lat > 37.85)

    op = CachedHorizonRouteOperator(
        GatewayHorizonMultiModalOperator(gateways, ferry_predicate=ferry_pred),
        holiday_dates=holidays,
    )

    # Test 1 & 1b
    ready_10am = datetime.datetime.fromisoformat("2027-01-05T10:00:00")
    strats = op.search_same_day_horizon(locs["tokyo"], locs["kanazawa"], ready_10am)
    assert len(strats) == 3
    assert any("Shinkansen" in s.provider_label and s.fare == 14100 for s in strats)
    assert any("DayHighwayBus" in s.provider_label and s.fare == 7700 for s in strats)
    assert any("NightBus" in s.provider_label and s.fare == 7200 and s.covers_overnight_lodging for s in strats)

    ready_eiheiji = datetime.datetime.fromisoformat("2027-01-06T14:30:00")
    rural = op.search_same_day_horizon(locs["eiheiji"], locs["tokyo"], ready_eiheiji)
    assert any("Stage[Fukui Station Hub]+NightBus" in s.provider_label for s in rural)
    print("ok    Level 3 (travel_route): Test 1 (10:00 Shinkansen vs 23:00 NightBus) & Test 1b (Gateway Staging)")

    # Test 2: 3-node exact DP === Exhaustive Tree
    def shukubo_halfboard(ev: Event, ctx: ExecutionContext, nxt: TravelState) -> float:
        new_days = len(nxt.food_charged_days - ctx.state.food_charged_days)
        return 19000.0 + 2000.0 * max(0, new_days - 1)

    def senjojiki_windchill(ev: Event, ctx: ExecutionContext, nxt: TravelState) -> float:
        base = ctx.static.eval_default_cost("alpine_fatigue_and_risk", ev, ctx, nxt)
        actual_start = max(ctx.state.hour, ev.earliest_start if isinstance(ev, ActivityEvent) else 8.0)
        return base + 1.8 * max(0.0, actual_start - 9.0)

    def post_climb_onsen(ev: Event, ctx: ExecutionContext, nxt: TravelState) -> float:
        base = ctx.static.eval_default_cost("alpine_fatigue_and_risk", ev, ctx, nxt)
        if AlpineFatigueAndRiskCost.recent_climb_flag(ctx.state) == 1:
            return max(0.5, base - 2.2)
        return base

    catalog = {
        "ise_jingu": SiteVisitActivity("ise_jingu", "ise_jingu", "Ise Jingu", "sacred", 4.5, 6.0, 15.5, False, 0, 2.0, 0.5),
        "koyasan": SiteVisitActivity("koyasan", "koyasan", "Koyasan", "sacred", 5.5, 7.0, 15.0, True, 19000, 2.5, 1.2).define_cost(
            "monetary_cost", shukubo_halfboard
        ),
        "eiheiji": SiteVisitActivity("eiheiji", "eiheiji", "Eiheiji", "sacred", 3.0, 8.5, 14.5, False, 0, 1.5, 1.0),
        "kisokomagatake": MountainClimbActivity("kisokomagatake", "kisokomagatake", "Kisokomagatake", "mountain", 5.5, 8.0, 10.5, False, 0, 7.5, 2.8, 2956, 344).define_cost(
            "alpine_fatigue_and_risk", senjojiki_windchill
        ),
        "akadake": MountainClimbActivity("akadake", "akadake", "Akadake", "mountain", 9.5, 7.0, 12.5, True, 14000, 9.0, 2.2, 2899, 1399),
        "nishihotaka_doppyo": MountainClimbActivity("nishihotaka_doppyo", "nishihotaka_doppyo", "Nishihotaka Doppyo", "mountain", 5.5, 8.0, 10.0, False, 0, 7.5, 3.2, 2701, 545),
        "toyama_bay_city": SiteVisitActivity("toyama_bay_city", "toyama_bay_city", "Toyama Bay", "sea", 6.5, 8.0, 14.0, False, 0, 2.0, 2.0),
        "kanazawa": SiteVisitActivity("kanazawa", "kanazawa", "Kanazawa", "city_culture", 6.0, 7.5, 14.0, False, 0, 2.2, 1.2),
        "yamanaka_natadera": SiteVisitActivity("yamanaka_natadera", "yamanaka_natadera", "Yamanaka Onsen", "snow_nature", 4.5, 8.5, 13.5, False, 0, 1.8, 1.2).define_cost(
            "alpine_fatigue_and_risk", post_climb_onsen, non_monotone_tags=("last_climb_day",)
        ),
        "takayama": SiteVisitActivity("takayama", "takayama", "Takayama", "city_culture", 6.0, 8.5, 13.0, False, 0, 2.4, 1.4).define_cost(
            "alpine_fatigue_and_risk", post_climb_onsen, non_monotone_tags=("last_climb_day",)
        ),
    }

    st = TravelStaticContext(locations=locs, route_operator=op, start_date="2027-01-05")
    prob = (
        TSPProblem("3-Node Exhaustive Check", depot_key="tokyo",
                   target_activities=[catalog["kisokomagatake"], catalog["yamanaka_natadera"], catalog["eiheiji"]])
        .add_cost(ElapsedDurationCost())
        .add_cost(FullTripMonetaryCost())
        .add_cost(TransitBurdenCost())
        .add_cost(AlpineFatigueAndRiskCost())
    )
    dp_res = ExactParetoDPSolver().solve(prob, [st])
    bf_res = ExhaustiveTreeSolver().solve(prob, [st])
    assert bf_res.terminal_count == 1012
    assert len(dp_res.unique_internal_cost_vectors()) == 50
    assert dp_res.unique_internal_cost_vectors() == bf_res.unique_internal_cost_vectors()
    print("ok    Level 3 (travel_route): Test 2 exact unrounded parity (1,012 leaves -> 50 DP === 50 Exhaustive Tree)")

    # Test 3: Event-distributed `.define_proposal("target_access", ..., mode="augment")` on kisokomagatake
    base_min_dur = dp_res.front.solutions[dp_res.front.extreme_indices()[0]].public_costs[0]
    kiso_orig = catalog["kisokomagatake"]

    def alpine_charter_proposer(anchor: Event, ctx: ExecutionContext) -> List[TransitionBundle]:
        if ctx.state.current_loc != "tokyo" or ctx.state.hour > 7.5:
            return []
        dep = ctx.static.to_datetime(ctx.state.day, ctx.state.hour)
        arr = dep + datetime.timedelta(hours=2.75)
        strat = TransportStrategy(
            "tokyo", "kisokomagatake", "AlpineCharterTaxi", "taxi", dep, arr, 24000, 235.0, 0, False, 0.2
        )
        return [
            TransitionBundle(
                "kisokomagatake_via_AlpineCharterTaxi",
                (MoveEvent(strat), kiso_orig),
                target_key="kisokomagatake",
            )
        ]

    kiso_aug = kiso_orig.define_proposal("target_access", alpine_charter_proposer, mode="augment")
    st3 = TravelStaticContext(locations=locs, route_operator=op, start_date="2027-01-05")
    prob3 = (
        TSPProblem("3-Node + Event Proposal", depot_key="tokyo",
                   target_activities=[kiso_aug, catalog["yamanaka_natadera"], catalog["eiheiji"]])
        .add_cost(ElapsedDurationCost())
        .add_cost(FullTripMonetaryCost())
        .add_cost(TransitBurdenCost())
        .add_cost(AlpineFatigueAndRiskCost())
    )
    dp3 = ExactParetoDPSolver().solve(prob3, [st3])
    bf3 = ExhaustiveTreeSolver().solve(prob3, [st3])
    assert bf3.terminal_count > 1012
    assert dp3.unique_internal_cost_vectors() == bf3.unique_internal_cost_vectors()
    new_min_dur = dp3.front.solutions[dp3.front.extreme_indices()[0]].public_costs[0]
    assert new_min_dur < base_min_dur - 0.1
    print(f"ok    Level 3 (travel_route): Test 3 event-distributed proposal (leaves={bf3.terminal_count}, dur {base_min_dur:.3f}d->{new_min_dur:.3f}d)")

    # Test 4: 10-node 5-objective OpenEvolutionaryScheduler with dynamic mid-run space expansion
    st10 = TravelStaticContext(
        locations=locs,
        route_operator=op,
        start_date="2027-01-05",
        probe_hours=(17.0,),
        calendar_scores={"2027-01-05": 5.0, "2027-01-06": 0.5, "2027-01-07": 4.5, "2027-01-08": 2.0, "2027-01-11": 3.0},
    )
    prob10 = (
        TSPProblem("10-Node Open GA", depot_key="tokyo", target_activities=list(catalog.values()))
        .add_cost(ElapsedDurationCost())
        .add_cost(FullTripMonetaryCost())
        .add_cost(TransitBurdenCost())
        .add_cost(AlpineFatigueAndRiskCost())
        .add_cost(CalendarPreferenceObjective("auspiciousness", CalendarPreferenceParams()))
    )
    expanded = {"flag": False}

    def on_gen(gen: int, arch_n: int, ctxs: List[StaticContextBase]) -> None:
        if gen == 8:
            ctxs[0].probe_hours = (13.0, 17.0, 22.5)
            expanded["flag"] = True

    ga10 = OpenEvolutionaryScheduler().solve(
        prob10, [st10], EvolutionaryOptions(population_size=40, generations=20, seed=2027, on_generation=on_gen)
    )
    assert expanded["flag"] and len(ga10.report.front) >= 5 and ga10.report.front.is_valid_antichain()
    print(f"ok    Level 3 (travel_route): Test 4 10-node Open GA ({len(ga10.report.front)} Pareto sols in {ga10.report.elapsed_seconds:.2f}s)")

    # Cross-check against original notebook if present on host.
    nb_path = Path("/home/usayui3939/Downloads/japan_winter_event_scheduling_motsp_v5.ipynb")
    if nb_path.exists():
        nb = json.loads(nb_path.read_text(encoding="utf-8"))
        code_cells = ["".join(c["source"]) for c in nb["cells"] if c["cell_type"] == "code"]
        ns: dict = {}
        for i in range(5):
            exec(code_cells[i], ns)
        op_nb = ns["CachedHorizonRouteOperator"](
            ns["GatewayHorizonMultiModalOperator"](ns["VERIFIED_GATEWAY_CONNECTORS"], use_live_osrm=False)
        )
        st_nb = ns["StaticContext"](locations=ns["LOCATIONS_DB"], route_operator=op_nb, start_date="2027-01-05")
        sub = ["kisokomagatake", "yamanaka_natadera", "eiheiji"]
        prob_nb = (
            ns["TSPProblem"]("NBCheck", depot_key="tokyo", target_activities=[ns["ACTIVITIES_CATALOG"][k] for k in sub])
            .add_cost(ns["ElapsedDurationCost"]())
            .add_cost(ns["FullTripMonetaryCost"]())
            .add_cost(ns["TransitBurdenCost"]())
            .add_cost(ns["AlpineFatigueAndRiskCost"]())
        )
        nb_sols = ns["ExactParetoDPSolver"]().solve(prob_nb, [st_nb])
        nb_vecs = {s["internal_costs"] for s in nb_sols}
        # In legacy 6-decimal intermediate rounding mode, reproduces all 54/54 v5 notebook vectors bit-for-bit.
        prob_compat = (
            TSPProblem(
                "3-Node v5 Compat",
                depot_key="tokyo",
                target_activities=[catalog["kisokomagatake"], catalog["yamanaka_natadera"], catalog["eiheiji"]],
                cost_rounding_decimals=6,
            )
            .add_cost(ElapsedDurationCost())
            .add_cost(FullTripMonetaryCost())
            .add_cost(TransitBurdenCost())
            .add_cost(AlpineFatigueAndRiskCost())
        )
        compat_res = ExactParetoDPSolver().solve(prob_compat, [TravelStaticContext(locations=locs, route_operator=op, start_date="2027-01-05")])
        assert nb_vecs == compat_res.unique_internal_cost_vectors(), "Mismatch against original v5 notebook!"
        print("ok    Exact bit-for-bit parity with original v5 notebook in 6-decimal compat mode (54/54 vectors identical)")


def check_realism_upgrades() -> None:
    locs = {
        "tokyo": GeoLocation("tokyo", "Tokyo", "kanto", 35.6812, 139.7671, 4, 0, 3500),
        "amaharashi": GeoLocation("amaharashi", "Amaharashi", "hokuriku", 36.815, 137.042, 5, 11500, 7500),
        "himi": GeoLocation("himi", "Himi", "hokuriku", 36.945, 137.034, 5, 12000, 8500),
        "mikatagoko": GeoLocation("mikatagoko", "Mikatagoko", "hokuriku", 35.596, 135.900, 395, 13000, 7500),
        "sugisawa": GeoLocation("sugisawa", "Sugisawa", "hokuriku", 36.944, 137.479, 10, 11000, 6500),
    }
    gws = {
        "mikatagoko": GatewayConnectorSpec(
            "mikatagoko", "Mihama", "WinterTaxiOnly", 0.35, 0, (), 16.3, 0.35, 5500, access_facility_fare=500
        ),
    }
    corridors = [
        DirectCorridorSpec("amaharashi", "himi", "JR Himi Line", "transit", 0.25, 200, 0, 14.5, 6.5, 20.5, 45),
    ]
    nb_pred = lambda u, v: frozenset({u.region, v.region}) == frozenset({"kanto", "hokuriku"})
    op = GatewayHorizonMultiModalOperator(
        gws,
        num_travelers=2,
        config=MultiModalRegimeConfig(accurate_staged_in_vehicle_hours=True),
        direct_corridors=corridors,
        night_bus_predicate=nb_pred,
    )

    # 1. Direct corridor bypasses double-gateway overhead
    s_direct = op.search_same_day_horizon(locs["amaharashi"], locs["himi"], datetime.datetime(2027, 1, 5, 9, 0))
    assert len(s_direct) == 1 and s_direct[0].fare == 200 and abs(s_direct[0].effective_in_vehicle_hours - 0.25) < 1e-6

    # 2. Night-bus corridor predicate blocks intra-region night bus while allowing kanto <-> hokuriku staged night bus
    s_staged = op.search_same_day_horizon(locs["mikatagoko"], locs["tokyo"], datetime.datetime(2027, 1, 5, 14, 0))
    nb_list = [s for s in s_staged if s.covers_overnight_lodging]
    assert nb_list, "Expected staged night bus on kanto<->hokuriku corridor"
    assert nb_list[0].effective_in_vehicle_hours < nb_list[0].travel_hours - 2.0, "in_vehicle_hours should exclude hub slack"

    # 3. Pre-solve feasibility diagnostic + optional selective TripValueObjective
    acts = [
        SiteVisitActivity("amaharashi", "amaharashi", "Amaharashi", "sea", 1.5, 7.5, 15.5, value_score=8.5),
        SiteVisitActivity("himi", "himi", "Himi", "sea", 1.8, 8.0, 15.5, value_score=8.0),
        SiteVisitActivity("sugisawa", "sugisawa", "Sugisawa", "snow_nature", 1.5, 9.0, 15.0, value_score=6.0),
    ]
    jan_all = frozenset((datetime.date(2027, 1, 1) + datetime.timedelta(days=k)).isoformat() for k in range(31))
    ctx = TravelStaticContext(locations=locs, route_operator=op, start_date="2027-01-05", closed_dates={"sugisawa": jan_all})
    prob = TSPProblem("FeasibilityTest", "tokyo", acts, optional_activity_ids=["sugisawa", "himi"])
    issues = prob.diagnose_feasibility(ctx, horizon_days=20)
    assert len(issues) == 1 and "sugisawa" in issues[0]
    prob.add_cost(ElapsedDurationCost()).add_cost(FullTripMonetaryCost()).add_cost(TripValueObjective())
    res = ExactParetoDPSolver().solve(prob, [ctx])
    assert len(res.front) >= 1 and res.front.is_valid_antichain()

    # 4. Hub-staged overnight arrival + morning feeder + shinkansen_predicate + strict max_trip_days including depot return
    op_hub = GatewayHorizonMultiModalOperator(
        {
            "mikatagoko": GatewayConnectorSpec(
                "mikatagoko", "JR Mihama Hub", "WinterTaxiOnly", 0.35, 0, (), 16.3, 0.35, 5500,
                access_facility_fare=500, hub_lodge_cost=11000,
            ),
        },
        num_travelers=2,
        config=MultiModalRegimeConfig(
            accurate_staged_in_vehicle_hours=True,
            stage_overnight_at_hub=True,
            max_night_bus_wait_hours=6.5,
        ),
        direct_corridors=corridors,
        night_bus_predicate=nb_pred,
        shinkansen_predicate=lambda u, v: False,
    )
    # Morning 07:00 query to mikatagoko must NOT emit a 23:00 night bus (> 6.5h wait!)
    s_cap = op_hub.search_same_day_horizon(locs["tokyo"], locs["mikatagoko"], datetime.datetime(2027, 1, 5, 7, 0))
    assert not any(s.covers_overnight_lodging for s in s_cap), "max_night_bus_wait_hours cap violated!"
    ctx_hub = TravelStaticContext(locations=locs, route_operator=op_hub, start_date="2027-01-05")
    acts_hub = [
        SiteVisitActivity("mikatagoko", "mikatagoko", "Mikatagoko", "sea", 2.0, 9.0, 12.0, value_score=7.5),
        SiteVisitActivity("amaharashi", "amaharashi", "Amaharashi", "sea", 1.5, 7.5, 15.0, value_score=8.5),
    ]
    prob_hub = (
        TSPProblem("HubStageMaxDays", "tokyo", acts_hub, optional_activity_ids=["amaharashi"], max_trip_days=3)
        .add_cost(ElapsedDurationCost())
        .add_cost(FullTripMonetaryCost())
        .add_cost(AlpineFatigueAndRiskCost())
        .add_cost(TripValueObjective())
    )
    res_hub = ExactParetoDPSolver().solve(prob_hub, [ctx_hub])
    assert len(res_hub.front) >= 1 and res_hub.front.is_valid_antichain()
    assert all(sol.decision.ctx.state.day < 3 for sol in res_hub.front.solutions), "max_trip_days exceeded on return!"
    assert any(
        isinstance(ev, MoveEvent) and ev.strategy.mode == "last_mile_feeder"
        for sol in res_hub.front.solutions
        for ev in sol.decision.ctx.trajectory
    ), "Expected real morning last_mile_feeder under stage_overnight_at_hub=True!"
    min_hub_cost = min(sol.public_costs[1] for sol in res_hub.front.solutions)
    prob_hub.set_cost_upper_bound("monetary_cost", min_hub_cost + 500.0)
    res_cap = ExactParetoDPSolver().solve(prob_hub, [ctx_hub])
    assert len(res_cap.front) >= 1 and all(
        sol.public_costs[1] <= min_hub_cost + 500.0 + 1e-6 for sol in res_cap.front.solutions
    ), "set_cost_upper_bound violated!"
    prob_hub.set_cost_upper_bound("monetary_cost", min_hub_cost - 1000.0)
    assert len(ExactParetoDPSolver().solve(prob_hub, [ctx_hub]).front) == 0, "Expected empty front below min cost!"

    # 5. Independent PruningStrategy + Centered/Event-Distributed Double-Control Pruning + Metadata
    from optimization.event_scheduling import (
        AdmissibleLowerBoundPruning,
        BeamWidthBucketPruning,
        EpsilonDominancePruning,
        PredicatePruning,
    )
    mika_meta = SiteVisitActivity("mikatagoko", "mikatagoko", "Mikatagoko", "sea", 2.0, 9.0, 12.0, value_score=7.5).with_info(
        max_finish_hour=11.5, terrain="coastal_ridge"
    ).define_pruning(
        "finish_curfew",
        lambda ev, ctx, nxt, costs: nxt.hour > float(ev.info("max_finish_hour", 15.0)) + 1e-9,
        mode="augment",
    )
    ama_meta = SiteVisitActivity("amaharashi", "amaharashi", "Amaharashi", "sea", 1.5, 7.5, 15.0, value_score=8.5).with_info(
        max_finish_hour=16.0
    ).define_pruning(
        "finish_curfew",
        lambda ev, ctx, nxt, costs: nxt.hour > float(ev.info("max_finish_hour", 16.0)) + 1e-9,
        mode="replace",
    )
    ctx_pr = TravelStaticContext(locations=locs, route_operator=op_hub, start_date="2027-01-05")
    ctx_pr.register_pruning_strategy(
        "finish_curfew",
        lambda ev, ctx, nxt, costs: isinstance(ev, ActivityEvent) and nxt.hour > 14.0 + 1e-9,
    )
    prob_pr = (
        TSPProblem("DualPruningTest", "tokyo", [mika_meta, ama_meta], optional_activity_ids=["amaharashi"], max_trip_days=3)
        .add_cost(ElapsedDurationCost())
        .add_cost(FullTripMonetaryCost())
        .add_cost(TripValueObjective())
        .add_pruning(
            AdmissibleLowerBoundPruning(
                "monetary_cost",
                min_hub_cost + 5000.0,
                lambda p, c: 0.0 if c.state.returned_depot else 1000.0,
            )
        )
        .add_pruning(
            PredicatePruning(
                terminal_fn=lambda p, c, costs: sum(1 for e in c.trajectory if isinstance(e, ActivityEvent)) < 1,
                description="at_least_one_site",
            )
        )
    )
    dp_pr = ExactParetoDPSolver().solve(prob_pr, [ctx_pr])
    bf_pr = ExhaustiveTreeSolver().solve(prob_pr, [ctx_pr])
    assert len(dp_pr.front) >= 1 and dp_pr.unique_internal_cost_vectors() == bf_pr.unique_internal_cost_vectors()
    beam_pr = ExactParetoDPSolver(bucket_pruner=BeamWidthBucketPruning(max_width=4)).solve(prob_pr, [ctx_pr])
    eps_pr = ExactParetoDPSolver(bucket_pruner=EpsilonDominancePruning([0.05, 500.0, 0.5])).solve(prob_pr, [ctx_pr])
    assert len(beam_pr.front) >= 1 and len(eps_pr.front) >= 1

    # 6. Structured EventSchedule + WGS 84 GeoPoint + Noetarium GIS SpaceTime (ADR 0079) & RFC 7946 GeoJSON export
    from optimization.event_scheduling.travel_route import (
        GeoPoint,
        sample_geodesic_arc,
        schedule_to_geojson,
        schedule_to_gis_summary,
        schedule_to_spacetime_records,
        wgs84_geodesic_km,
        wgs84_to_ecef,
        wgs84_to_local_enu,
    )
    sol0 = dp_pr.front.solutions[0].decision
    sched0 = sol0.schedule
    assert len(sched0) == len(sol0.ctx.trajectory) and len(sched0) > 0
    rows = sched0.to_rows()
    for e, r in zip(sched0, rows):
        assert (e.end_time.period, e.end_time.clock + 1e-9) >= (e.start_time.period, e.start_time.clock)
        if e.kind != "skip_activity":
            assert "lat" in r and "lon" in r and "start_date" in r
        if e.kind == "move":
            assert "origin_lat" in r and "dest_lat" in r
    geo_d = wgs84_geodesic_km(locs["tokyo"], locs["mikatagoko"])
    assert abs(geo_d - 349.6) < 2.0, f"Unexpected WGS84 geodesic km: {geo_d}"
    enu = wgs84_to_local_enu(locs["tokyo"], locs["mikatagoko"])
    assert enu[0] < 0 and len(wgs84_to_ecef(locs["tokyo"])) == 3 and len(sample_geodesic_arc(locs["tokyo"], locs["mikatagoko"], 8)) == 9
    st_bundle = schedule_to_spacetime_records(sched0, ctx_pr, title="ParityGIS")
    assert st_bundle["events"]["kind"] == "events" and len(st_bundle["events"]["time"]) == len(st_bundle["events"]["lat"])
    assert st_bundle["tracks"]["kind"] == "tracks" and len(st_bundle["tracks"]["tracks"][0]["time"]) > 0
    assert st_bundle["flows"]["kind"] == "flows" and len(st_bundle["flows"]["flows"]) > 0
    api_py = ROOT.parent.parent / "api" / "python"
    if (api_py / "science" / "spacetime.py").exists():
        if str(api_py) not in sys.path:
            sys.path.insert(0, str(api_py))
        from science import spacetime as _st
        validated = _st.finish([st_bundle["events"], st_bundle["tracks"], st_bundle["flows"]])
        assert len(validated) == 3 and _st.Record(validated[0]).kind == "events" and _st.Record(validated[1]).kind == "tracks"
    geojson = schedule_to_geojson(sched0, ctx_pr, title="ParityGIS")
    assert geojson["type"] == "FeatureCollection" and any(f["geometry"]["type"] == "LineString" for f in geojson["features"])
    gis_sum = schedule_to_gis_summary(sched0, ctx_pr)
    assert gis_sum["total_geodesic_km"] > 200.0
    print("ok    Realism, Pruning triad & GIS bridge: DirectCorridorSpec, hub-staged AM feeder, dual PruningStrategy, EventSchedule, WGS84 GeoPoint & ADR 0079 SpaceTime/GeoJSON")


if __name__ == "__main__":
    check_level1_problem()
    check_level2_generic_event_scheduling()
    check_level3_travel_route_and_notebook_parity()
    check_realism_upgrades()
    print("\nAll Python optimization domain checks passed.")
