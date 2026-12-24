"""TravelRouteProblem (alias TSPProblem) specializing EventSchedulingProblem with dual proposal control."""

from __future__ import annotations

from typing import Any, Dict, Iterable, List, Optional, Sequence, Tuple

from ..context import ExecutionContext
from ..event import Event, TransitionBundle
from ..problem import EventSchedulingProblem
from .context import TravelState, TravelStaticContext
from .events import (
    ActivityEvent,
    MarkDepotReturnEvent,
    MountainClimbActivity,
    MoveEvent,
    OvernightStayEvent,
    SkipActivityEvent,
)
from .transport import RouteQuery, haversine_km


class TravelRouteProblem(EventSchedulingProblem):
    TARGET_ACCESS_PROPOSAL_KEY = "target_access"
    POST_EVENT_EGRESS_PROPOSAL_KEY = "post_event_egress"
    DEPOT_RETURN_TARGET_KEY = "__depot_return__"

    def __init__(
        self,
        name: str,
        depot_key: str,
        target_activities: Sequence[ActivityEvent],
        start_hour: float = 7.0,
        cost_rounding_decimals: Optional[int] = None,
        optional_activity_ids: Optional[Sequence[str]] = None,
        max_trip_days: Optional[int] = None,
    ) -> None:
        super().__init__(name=name, cost_rounding_decimals=cost_rounding_decimals)
        self.depot_key = depot_key
        self.activities: Dict[str, ActivityEvent] = {a.activity_id: a for a in target_activities}
        self.activity_order: Tuple[str, ...] = tuple(a.activity_id for a in target_activities)
        self.start_hour = start_hour
        self.optional_activity_ids = frozenset(optional_activity_ids or ())
        self.max_trip_days = max_trip_days

    def iter_known_events(self) -> Iterable[Event]:
        return self.activities.values()

    def target_keys(self) -> Sequence[str]:
        return self.activity_order

    def seed_priority_orders(self, static: TravelStaticContext) -> List[List[str]]:
        """Geographic nearest-neighbor and CW/CCW angular-sweep seed permutations for scalable open GA."""
        import math

        if len(self.activity_order) <= 2:
            return []

        def nn_tour(first_id: Optional[str] = None) -> List[str]:
            tour: List[str] = []
            used = set()
            cur = self.depot_key
            if first_id is not None:
                tour.append(first_id)
                used.add(first_id)
                cur = self.activities[first_id].location_key
            while len(tour) < len(self.activity_order):
                best = min(
                    (aid for aid in self.activity_order if aid not in used),
                    key=lambda aid: haversine_km(static.locations[cur], static.locations[self.activities[aid].location_key]),
                )
                tour.append(best)
                used.add(best)
                cur = self.activities[best].location_key
            return tour

        def two_opt_polish(tour: List[str]) -> List[str]:
            """Fast O(N^2) Haversine 2-opt uncrossing of closed depot tour for geometrically clean GA seeds."""
            best = list(tour)
            n = len(best)
            if n < 4:
                return best

            def leg_d(a_key: str, b_key: str) -> float:
                return haversine_km(static.locations[a_key], static.locations[b_key])

            improved = True
            iters = 0
            while improved and iters < 50:
                improved = False
                iters += 1
                for i in range(n - 1):
                    prev_loc = self.depot_key if i == 0 else self.activities[best[i - 1]].location_key
                    loc_i = self.activities[best[i]].location_key
                    for j in range(i + 1, n):
                        loc_j = self.activities[best[j]].location_key
                        next_loc = self.depot_key if j == n - 1 else self.activities[best[j + 1]].location_key
                        before = leg_d(prev_loc, loc_i) + leg_d(loc_j, next_loc)
                        after = leg_d(prev_loc, loc_j) + leg_d(loc_i, next_loc)
                        if after + 1e-6 < before:
                            best[i : j + 1] = list(reversed(best[i : j + 1]))
                            improved = True
                            break
                    if improved:
                        break
            return best

        seeds: List[List[str]] = [two_opt_polish(nn_tour(None)), list(reversed(two_opt_polish(nn_tour(None))))]
        for aid in self.activity_order[:8]:
            t = nn_tour(aid)
            seeds.append(two_opt_polish(t))

        clat = sum(static.locations[self.activities[aid].location_key].lat for aid in self.activity_order) / len(self.activity_order)
        clon = sum(static.locations[self.activities[aid].location_key].lon for aid in self.activity_order) / len(self.activity_order)
        cw = sorted(
            self.activity_order,
            key=lambda aid: math.atan2(
                static.locations[self.activities[aid].location_key].lat - clat,
                static.locations[self.activities[aid].location_key].lon - clon,
            ),
        )
        seeds.append(two_opt_polish(cw))
        seeds.append(two_opt_polish(list(reversed(cw))))
        # Deduplicate while preserving order
        uniq: List[List[str]] = []
        seen_t = set()
        for s_ord in seeds:
            tup = tuple(s_ord)
            if tup not in seen_t:
                seen_t.add(tup)
                uniq.append(s_ord)
        return uniq

    def diagnose_feasibility(self, static: TravelStaticContext, horizon_days: int = 21) -> List[str]:
        """Pre-solve audit reporting activities closed across the entire planning horizon."""
        issues: List[str] = []
        for aid in self.activity_order:
            act = self.activities[aid]
            if not any(act.is_open_on(static, d) for d in range(horizon_days)):
                issues.append(
                    f"{aid} ({act.title}): closed across all {horizon_days} days starting {static.start_date}"
                )
        return issues

    def bind_context(self, static: TravelStaticContext) -> TravelStaticContext:
        super().bind_context(static)

        def _default_access(anchor_ev: Event, ctx: ExecutionContext) -> List[TransitionBundle]:
            if not isinstance(anchor_ev, ActivityEvent):
                return []
            act = self.activities.get(anchor_ev.activity_id)
            return self.build_default_target_access_bundles(ctx, act) if act is not None else []

        static.register_proposal_strategy(
            self.TARGET_ACCESS_PROPOSAL_KEY, _default_access, overwrite=False, mode="replace"
        )
        return static

    def initial_state(self, static: TravelStaticContext) -> TravelState:
        return TravelState(
            period=0,
            clock=self.start_hour,
            completed_events=frozenset(),
            tags=(("returned_depot", False),),
            current_loc=self.depot_key,
            food_charged_days=frozenset(),
            returned_depot=False,
        )

    def is_terminal(self, ctx: ExecutionContext) -> bool:
        s: TravelState = ctx.state
        return (
            len(s.completed_events) == len(self.activities)
            and s.current_loc == self.depot_key
            and s.returned_depot
        )

    def bucket_key(self, state: TravelState) -> Any:
        return (state.completed_events, state.current_loc, state.returned_depot)

    def states_comparable_for_dominance(
        self, state_a: TravelState, state_b: TravelState, static: TravelStaticContext, eps: float = 1e-9
    ) -> bool:
        return (
            state_a.day == state_b.day
            and state_a.current_loc == state_b.current_loc
            and state_a.completed_events == state_b.completed_events
            and (state_a.day in state_a.food_charged_days) == (state_b.day in state_b.food_charged_days)
            and state_a.hour <= state_b.hour + eps
        )

    def terminal_signature(self, ctx: ExecutionContext, internal_costs: Tuple[float, ...]) -> Any:
        st: TravelStaticContext = ctx.static
        moves = [ev for ev in ctx.trajectory if isinstance(ev, MoveEvent)]
        inter_moves = [m for m in moves if not (m.strategy.mode == "last_mile_feeder" and m.strategy.origin_key == m.strategy.destination_key)]
        chain = (
            [st.locations[inter_moves[0].strategy.origin_key].name]
            + [st.locations[m.strategy.destination_key].name for m in inter_moves]
            if inter_moves
            else []
        )
        return (st.start_date, " -> ".join(chain), " / ".join(m.strategy.provider_label for m in moves))

    def _query_all_non_myopic_move_chains(self, ctx: ExecutionContext, dest_key: str) -> List[Tuple[str, List[Event]]]:
        st: TravelStaticContext = ctx.static
        s: TravelState = ctx.state
        assert st.route_operator is not None
        u_loc, v_loc = st.locations[s.current_loc], st.locations[dest_key]
        now_dt = st.to_datetime(s.day, s.hour)
        chains: List[Tuple[str, List[Event]]] = []

        if st.enable_lookahead_horizon:
            same_day_strats = st.route_operator.search_same_day_horizon(
                u_loc, v_loc, now_dt, probe_hours=st.probe_hours, ctx=ctx
            )
        else:
            same_day_strats = st.route_operator.search_at_time(RouteQuery(u_loc, v_loc, now_dt), ctx)

        has_daytime_move = False
        for strat in same_day_strats:
            dep_d, _ = st.from_datetime(strat.departure_dt)
            arr_d, arr_h = st.from_datetime(strat.arrival_dt)
            if dep_d != s.day:
                continue
            if strat.covers_overnight_lodging and arr_d == s.day + 1:
                chains.append((f"{strat.provider_label}@Night", [MoveEvent(strat)]))
            elif not strat.covers_overnight_lodging and arr_d == s.day and arr_h <= st.day_curfew_hour + 1e-9:
                chains.append((strat.provider_label, [MoveEvent(strat)]))
                has_daytime_move = True

        explore_tmr = (not has_daytime_move) or (st.enable_optional_origin_stay and s.current_loc != self.depot_key)
        if explore_tmr:
            u_hub = st.route_operator.gateway_hub_stay_info(u_loc)
            is_free_home = (s.current_loc == self.depot_key and u_loc.default_lodge_cost == 0)
            stay_reason = (
                "Depart next morning from home depot"
                if is_free_home
                else (
                    f"Return to {u_hub[0]} & stay overnight before morning departure"
                    if u_hub is not None
                    else "Overnight stay before morning departure"
                )
            )
            stay_cost = 0 if is_free_home else (u_hub[1] if u_hub is not None else None)
            stay = OvernightStayEvent(
                location_key=s.current_loc,
                wake_hour=st.morning_departure_hour,
                nights=1,
                reason=stay_reason,
                custom_lodge_cost=stay_cost,
            )
            tmr_dt = st.to_datetime(s.day + 1, st.morning_departure_hour)
            for strat in st.route_operator.search_at_time(RouteQuery(u_loc, v_loc, tmr_dt), ctx):
                arr_d, arr_h = st.from_datetime(strat.arrival_dt)
                if not strat.covers_overnight_lodging and arr_d == s.day + 1 and arr_h <= st.day_curfew_hour + 1e-9:
                    chains.append((f"StayOrigin+{strat.provider_label}", [stay, MoveEvent(strat)]))

        return chains

    def synthesize_pre_activity_wait(
        self, static: TravelStaticContext, arr_day: int, arr_hour: float, act: ActivityEvent
    ) -> Optional[List[Event]]:
        evs: List[Event] = []
        d = arr_day
        if arr_hour > act.latest_start + 1e-9:
            hub_note = f" @ {act.lodge_hub_name}" if act.lodge_hub_name else ""
            reason = (
                f"Past safe trailhead cutoff; rest{hub_note} for morning summit"
                if isinstance(act, MountainClimbActivity)
                else f"Past entry cutoff; overnight stay{hub_note}"
            )
            evs.append(
                OvernightStayEvent(location_key=act.location_key, wake_hour=act.earliest_start, nights=1, reason=reason)
            )
            d += 1
        if not act.is_open_on(static, d):
            if not act.is_open_on(static, d + 1):
                return None
            evs.append(
                OvernightStayEvent(
                    location_key=act.location_key,
                    wake_hour=act.earliest_start,
                    nights=1,
                    reason=f"Closed on {static.date_at(d)}; wait 1N",
                )
            )
        return evs

    def _append_hub_staged_bundles(
        self,
        ctx: ExecutionContext,
        act: ActivityEvent,
        prefix_evs: List[Event],
        dep_day: int,
        dep_hour: float,
        prefix_label: str,
        out: List[TransitionBundle],
    ) -> bool:
        st: TravelStaticContext = ctx.static
        assert st.route_operator is not None
        u_loc = st.locations[ctx.state.current_loc]
        v_loc = st.locations[act.location_key]
        hub_info = st.route_operator.gateway_hub_stay_info(v_loc)
        if hub_info is None:
            return False
        hub_name, hub_lodge_cost = hub_info
        dep_dt = st.to_datetime(dep_day, dep_hour)
        hub_strats = st.route_operator.search_hub_staged_arrival(RouteQuery(u_loc, v_loc, dep_dt), ctx)
        added = False
        for hs in hub_strats:
            arr_d, arr_h = st.from_datetime(hs.arrival_dt)
            if arr_d != dep_day or arr_h > st.day_curfew_hour + 1e-9:
                continue
            nights = 1
            target_d = arr_d + 1
            if not act.is_open_on(st, target_d):
                if not act.is_open_on(st, target_d + 1):
                    continue
                nights = 2
                target_d += 1
            feeders = st.route_operator.build_morning_inbound_feeders(
                v_loc, st.to_datetime(target_d, 0.0), act.earliest_start, act.latest_start
            )
            for wake_h, feeder_strat in feeders:
                stay = OvernightStayEvent(
                    location_key=act.location_key,
                    wake_hour=wake_h,
                    nights=nights,
                    reason=f"Stay @ {hub_name}; catch morning {feeder_strat.provider_label}",
                    custom_lodge_cost=hub_lodge_cost,
                )
                chain = tuple(prefix_evs + [MoveEvent(hs), stay, MoveEvent(feeder_strat), act])
                lbl = f"{act.activity_id}_via_{prefix_label}{hs.provider_label}+AM({feeder_strat.provider_label})"
                out.append(TransitionBundle(lbl, chain, target_key=act.activity_id))
                added = True
        return added

    def build_default_target_access_bundles(self, ctx: ExecutionContext, act: ActivityEvent) -> List[TransitionBundle]:
        s: TravelState = ctx.state
        st: TravelStaticContext = ctx.static
        aid = act.activity_id
        bundles: List[TransitionBundle] = []
        if s.current_loc == act.location_key:
            waits = self.synthesize_pre_activity_wait(st, s.day, s.hour, act)
            if waits is not None:
                bundles.append(TransitionBundle(f"do_{aid}", tuple(waits + [act]), target_key=aid))
            return bundles

        v_loc = st.locations[act.location_key]
        hub_staged_mode = st.route_operator is not None and st.route_operator.gateway_hub_stay_info(v_loc) is not None
        has_ontime_arrival = False

        for op_label, mv_evs in self._query_all_non_myopic_move_chains(ctx, act.location_key):
            tmp_ctx = ctx
            ok = True
            for ev in mv_evs:
                ns = ev.apply(tmp_ctx)
                if ns is None:
                    ok = False
                    break
                tmp_ctx = ExecutionContext(st, ns, tmp_ctx.trajectory + (ev,))
            if not ok:
                continue

            if hub_staged_mode:
                # Only accept direct arrival when reaching the rural/mountain site ON TIME on an open day;
                # late evening arrivals must stage overnight at the gateway hub (never teleport to a closed trailhead).
                if tmp_ctx.state.hour <= act.latest_start + 1e-9 and act.is_open_on(st, tmp_ctx.state.day):
                    bundles.append(TransitionBundle(f"{aid}_via_{op_label}", tuple(mv_evs + [act]), target_key=aid))
                    has_ontime_arrival = True
            else:
                waits = self.synthesize_pre_activity_wait(st, tmp_ctx.state.day, tmp_ctx.state.hour, act)
                if waits is None:
                    continue
                bundles.append(TransitionBundle(f"{aid}_via_{op_label}", tuple(mv_evs + waits + [act]), target_key=aid))

        if hub_staged_mode:
            added_today = self._append_hub_staged_bundles(ctx, act, [], s.day, s.hour, "", bundles)
            if not added_today and not has_ontime_arrival:
                stay_origin = OvernightStayEvent(
                    location_key=s.current_loc,
                    wake_hour=st.morning_departure_hour,
                    nights=1,
                    reason="Overnight stay before morning departure",
                )
                self._append_hub_staged_bundles(
                    ctx, act, [stay_origin], s.day + 1, st.morning_departure_hour, "StayOrigin+", bundles
                )
        return bundles

    def _within_max_days(self, ctx: ExecutionContext, bundle: TransitionBundle) -> bool:
        if self.max_trip_days is None:
            return True
        tmp_ctx = ctx
        for ev in bundle.events:
            ns = ev.apply(tmp_ctx)
            if ns is None or ns.day >= self.max_trip_days:
                return False
            tmp_ctx = ExecutionContext(ctx.static, ns, tmp_ctx.trajectory + (ev,))
        return True

    def expand_transitions(self, ctx: ExecutionContext) -> Sequence[TransitionBundle]:
        if self.is_terminal(ctx):
            return ()
        s: TravelState = ctx.state
        st: TravelStaticContext = ctx.static
        remaining = [aid for aid in self.activity_order if aid not in s.completed_events]
        bundles: List[TransitionBundle] = []

        if not remaining:
            if s.current_loc == self.depot_key:
                b = TransitionBundle(
                    "return_depot_noop",
                    (MarkDepotReturnEvent(self.depot_key),),
                    target_key=self.DEPOT_RETURN_TARGET_KEY,
                )
                if self._within_max_days(ctx, b):
                    bundles.append(b)
            else:
                for label, mv_evs in self._query_all_non_myopic_move_chains(ctx, self.depot_key):
                    b = TransitionBundle(
                        f"return_via_{label}",
                        tuple(mv_evs + [MarkDepotReturnEvent(self.depot_key)]),
                        target_key=self.DEPOT_RETURN_TARGET_KEY,
                    )
                    if self._within_max_days(ctx, b):
                        bundles.append(b)
        else:
            for aid in remaining:
                act = self.activities[aid]
                if self.TARGET_ACCESS_PROPOSAL_KEY in st.proposal_strategies:
                    act_bundles = st.resolve_proposals(self.TARGET_ACCESS_PROPOSAL_KEY, act, ctx)
                else:
                    act_bundles = self.build_default_target_access_bundles(ctx, act)
                for b in act_bundles:
                    if not self._within_max_days(ctx, b):
                        continue
                    bundles.append(b if b.target_key else TransitionBundle(b.label, b.events, target_key=aid))
                if aid in self.optional_activity_ids:
                    bundles.append(
                        TransitionBundle(
                            f"skip_{aid}",
                            (SkipActivityEvent(aid, act.title, location_key=act.location_key),),
                            target_key=aid,
                        )
                    )

        if ctx.trajectory:
            last_ev = ctx.trajectory[-1]
            if (
                last_ev.get_proposal_strategy(self.POST_EVENT_EGRESS_PROPOSAL_KEY) is not None
                or self.POST_EVENT_EGRESS_PROPOSAL_KEY in st.proposal_strategies
            ):
                bundles.extend(st.resolve_proposals(self.POST_EVENT_EGRESS_PROPOSAL_KEY, last_ev, ctx))
        return bundles

    def expand_transitions_for_target(
        self, ctx: ExecutionContext, target_key: str
    ) -> Optional[List[TransitionBundle]]:
        if self.is_terminal(ctx):
            return []
        s: TravelState = ctx.state
        st: TravelStaticContext = ctx.static
        bundles: List[TransitionBundle] = []

        if len(s.completed_events) == len(self.activities):
            if s.current_loc == self.depot_key:
                b = TransitionBundle(
                    "return_depot_noop",
                    (MarkDepotReturnEvent(self.depot_key),),
                    target_key=self.DEPOT_RETURN_TARGET_KEY,
                )
                if self._within_max_days(ctx, b):
                    bundles.append(b)
            else:
                for label, mv_evs in self._query_all_non_myopic_move_chains(ctx, self.depot_key):
                    b = TransitionBundle(
                        f"return_via_{label}",
                        tuple(mv_evs + [MarkDepotReturnEvent(self.depot_key)]),
                        target_key=self.DEPOT_RETURN_TARGET_KEY,
                    )
                    if self._within_max_days(ctx, b):
                        bundles.append(b)
        else:
            act = self.activities.get(target_key)
            if act is None or target_key in s.completed_events:
                return None
            if self.TARGET_ACCESS_PROPOSAL_KEY in st.proposal_strategies:
                act_bundles = st.resolve_proposals(self.TARGET_ACCESS_PROPOSAL_KEY, act, ctx)
            else:
                act_bundles = self.build_default_target_access_bundles(ctx, act)
            for b in act_bundles:
                if not self._within_max_days(ctx, b):
                    continue
                bundles.append(b if b.target_key else TransitionBundle(b.label, b.events, target_key=target_key))
            if target_key in self.optional_activity_ids:
                bundles.append(
                    TransitionBundle(
                        f"skip_{target_key}",
                        (SkipActivityEvent(target_key, act.title, location_key=act.location_key),),
                        target_key=target_key,
                    )
                )
        for inj in self.open_proposers:
            bundles.extend(inj(ctx))
        return bundles


TSPProblem = TravelRouteProblem
