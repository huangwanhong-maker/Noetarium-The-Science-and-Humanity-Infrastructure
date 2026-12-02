"""Criticality-Driven Multi-Objective Urban Water Optimization API (ADR 0203).

Drives the pure C++20 compiled engine (`api/cpp/engines/urban-water-opt/main.cpp`
wrapping `api/cpp/science/urban_water_opt.hpp`, which composes
`heuresis::multiobjective::{Nsga3, Moead, Nsga2}`,
`heuresis::diversity::MapElites`, `civil_engineering::water`,
`climate::adaptation`, and `risk_management::{financing, wellbeing, criticality}`)
through `science.engines.Engine`.

Exposes six validated JSON operations (single-shot and persistent `--serve` sessions):
  1. `evaluate_urban_water_portfolio`          : Five-objective hybrid portfolio evaluation
  2. `optimize_five_class_portfolios`          : NSGA-III, MOEA/D, NSGA-II+MAP-Elites vs baselines
  3. `stress_test_epanet_counterfactuals`      : Live EPANET 2.2 hydraulic & N-1 counterfactuals
  4. `evaluate_dapp_pathway_sequencing`        : Haasnoot DAPP sequencing & lock-in regret
  5. `benchmark_anticipatory_vs_reactive_regret`: Criticality-triggered vs reactive/IDF Sarlin regret
  6. `audit_water_opt_firewall`                : Neutrality Declaration Sections 3.5/3.6 & WHO floor
"""

from __future__ import annotations

import json
import subprocess
import threading
from contextlib import contextmanager
from typing import Any, Iterator, Mapping, Sequence

from .engines import ROOT, Engine, EngineError, clean  # noqa: F401

ENGINE = Engine(
    "api/urban-water-opt",
    source=ROOT / "api" / "cpp" / "engines" / "urban-water-opt" / "main.cpp",
    env="NOETARIUM_URBAN_WATER_OPT_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/urban-water-opt` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def _ensure_built() -> None:
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/urban-water-opt could not be built")


def _plain_deep(x: Any) -> Any:
    if hasattr(x, "tolist"):
        return x.tolist()
    if isinstance(x, Mapping):
        return {str(k): _plain_deep(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [_plain_deep(v) for v in x]
    return x


def _normalize_request(
    op_or_request: str | Mapping[str, Any], kwargs: Mapping[str, Any]
) -> tuple[str, dict[str, Any]]:
    if isinstance(op_or_request, Mapping):
        req = dict(op_or_request)
        req.update(kwargs)
        op = req.pop("op", None)
        if not isinstance(op, str) or not op:
            raise EngineError("request mapping must contain a non-empty string 'op'")
        return op, req
    return str(op_or_request), dict(kwargs)


def ask(
    op_or_request: str | Mapping[str, Any], timeout: float = 600.0, **kwargs: Any
) -> dict[str, Any]:
    """Send one JSON request to `api/urban-water-opt`."""
    _ensure_built()
    op, payload = _normalize_request(op_or_request, kwargs)
    return ENGINE.ask(op, timeout=timeout, **payload)


class UrbanWaterOptSession:
    """Persistent `--serve` session against one long-lived `api/urban-water-opt` process."""

    def __init__(self, timeout: float = 600.0) -> None:
        self._timeout = float(timeout)
        self._proc: subprocess.Popen[bytes] | None = None
        self._next_id = 1
        self._lock = threading.Lock()

    def __enter__(self) -> "UrbanWaterOptSession":
        _ensure_built()
        args, _ = ENGINE._args()
        self._proc = subprocess.Popen(
            [*args, "--serve"],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        return self

    def close(self) -> None:
        proc = self._proc
        self._proc = None
        if proc is None:
            return
        try:
            if proc.stdin is not None and not proc.stdin.closed:
                proc.stdin.close()
        except OSError:
            pass
        try:
            proc.wait(timeout=5.0)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5.0)

    def __exit__(self, exc_type, exc, tb) -> None:
        self.close()

    def ask(
        self,
        op_or_request: str | Mapping[str, Any],
        timeout: float | None = None,
        **kwargs: Any,
    ) -> dict[str, Any]:
        """Send one line-delimited JSON request over the persistent `--serve` stream."""
        op, payload = _normalize_request(op_or_request, kwargs)
        wait_s = self._timeout if timeout is None else float(timeout)
        with self._lock:
            if self._proc is None or self._proc.poll() is not None:
                raise EngineError("urban-water-opt session is closed or terminated")
            assert self._proc.stdin is not None and self._proc.stdout is not None
            req_id = self._next_id
            self._next_id += 1
            wire = json.dumps(
                clean({"id": req_id, "op": op, **payload}), allow_nan=False
            ).encode("utf-8")
            watchdog = threading.Timer(wait_s, self._proc.kill)
            watchdog.start()
            try:
                self._proc.stdin.write(wire.replace(b"\n", b" ") + b"\n")
                self._proc.stdin.flush()
                line = self._proc.stdout.readline()
            except OSError as error:
                raise EngineError(f"urban-water-opt session I/O failed: {error}") from error
            finally:
                watchdog.cancel()
        if not line:
            raise EngineError("urban-water-opt session returned empty response")
        try:
            answer = json.loads(line.decode("utf-8", errors="replace"))
        except ValueError as error:
            raise EngineError(f"invalid JSON from urban-water-opt: {error}") from error
        if not answer.get("ok"):
            raise EngineError(str(answer.get("error", "urban-water-opt request failed")))
        return answer["result"]

    def evaluate_urban_water_portfolio(self, **kwargs: Any) -> dict[str, Any]:
        return _evaluate_urban_water_portfolio_impl(self.ask, **kwargs)

    def optimize_five_class_portfolios(self, **kwargs: Any) -> dict[str, Any]:
        return _optimize_five_class_portfolios_impl(self.ask, **kwargs)

    def stress_test_epanet_counterfactuals(self, **kwargs: Any) -> dict[str, Any]:
        return _stress_test_epanet_counterfactuals_impl(self.ask, **kwargs)

    def evaluate_dapp_pathway_sequencing(self, **kwargs: Any) -> dict[str, Any]:
        return _evaluate_dapp_pathway_sequencing_impl(self.ask, **kwargs)

    def benchmark_anticipatory_vs_reactive_regret(self, **kwargs: Any) -> dict[str, Any]:
        return _benchmark_anticipatory_vs_reactive_regret_impl(self.ask, **kwargs)

    def audit_water_opt_firewall(self, **kwargs: Any) -> dict[str, Any]:
        return _audit_water_opt_firewall_impl(self.ask, **kwargs)


@contextmanager
def session(timeout: float = 600.0) -> Iterator[UrbanWaterOptSession]:
    """Open a persistent `--serve` session to `api/urban-water-opt`."""
    sess = UrbanWaterOptSession(timeout=timeout)
    with sess:
        yield sess


# ============================================================================
# Shared Operation Payload Builders & Module-Level Typed Wrappers
# ============================================================================

def _attach_optional(payload: dict[str, Any], mapping: Mapping[str, Any]) -> None:
    for k, v in mapping.items():
        if v is not None:
            payload[k] = _plain_deep(v)


def _evaluate_urban_water_portfolio_impl(
    caller,
    *,
    portfolio: Sequence[float] | Mapping[str, float] | None = None,
    city_name: str | None = None,
    districts: Sequence[Mapping[str, Any]] | None = None,
    return_periods: Sequence[float] | None = None,
    criticality_triggers: Mapping[str, float] | None = None,
    budget_ceiling_musd: float | None = None,
    discount_rate: float | None = None,
    horizon_years: float | None = None,
    tau_tip_years: float | None = None,
    sarlin_mu: float | None = None,
    atkinson_epsilon: float | None = None,
    min_liters_per_capita_day: float = 50.0,
    min_hydraulic_head_m: float | None = None,
    max_allowed_r_adapt: float | None = None,
    strict_tau_feasibility: bool = False,
    inp_text: str | None = None,
    fracture_pipe_id: str | None = None,
    purpose_mode: str = "EquitableMunicipalWaterProtection",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "min_liters_per_capita_day": float(min_liters_per_capita_day),
        "strict_tau_feasibility": bool(strict_tau_feasibility),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "portfolio": portfolio,
            "city_name": city_name,
            "districts": districts,
            "return_periods": return_periods,
            "criticality_triggers": criticality_triggers,
            "budget_ceiling_musd": float(budget_ceiling_musd) if budget_ceiling_musd is not None else None,
            "discount_rate": float(discount_rate) if discount_rate is not None else None,
            "horizon_years": float(horizon_years) if horizon_years is not None else None,
            "tau_tip_years": float(tau_tip_years) if tau_tip_years is not None else None,
            "sarlin_mu": float(sarlin_mu) if sarlin_mu is not None else None,
            "atkinson_epsilon": float(atkinson_epsilon) if atkinson_epsilon is not None else None,
            "min_hydraulic_head_m": float(min_hydraulic_head_m) if min_hydraulic_head_m is not None else None,
            "max_allowed_r_adapt": float(max_allowed_r_adapt) if max_allowed_r_adapt is not None else None,
            "inp_text": inp_text,
            "fracture_pipe_id": fracture_pipe_id,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
            "sdg_regions": [str(s) for s in sdg_regions] if sdg_regions is not None else None,
        },
    )
    return caller("evaluate_urban_water_portfolio", **payload)


def evaluate_urban_water_portfolio(**kwargs: Any) -> dict[str, Any]:
    """Evaluate a hybrid Gray + Blue-Green + Operational + Financing + Solidarity portfolio."""
    return _evaluate_urban_water_portfolio_impl(ask, **kwargs)


def _optimize_five_class_portfolios_impl(
    caller,
    *,
    solver: str = "all",
    population_size: int = 35,
    generations: int = 36,
    p_divisions: int = 3,
    moead_scalarisation: str = "tchebycheff",
    map_elites_bg_bins: int = 6,
    map_elites_lead_bins: int = 5,
    max_front_export: int = 25,
    seed: int = 20261202,
    city_name: str | None = None,
    districts: Sequence[Mapping[str, Any]] | None = None,
    return_periods: Sequence[float] | None = None,
    criticality_triggers: Mapping[str, float] | None = None,
    budget_ceiling_musd: float | None = None,
    discount_rate: float | None = None,
    horizon_years: float | None = None,
    tau_tip_years: float | None = None,
    sarlin_mu: float | None = None,
    atkinson_epsilon: float | None = None,
    min_liters_per_capita_day: float = 50.0,
    min_hydraulic_head_m: float | None = None,
    max_allowed_r_adapt: float | None = None,
    strict_tau_feasibility: bool = False,
    purpose_mode: str = "EquitableMunicipalWaterProtection",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "solver": str(solver),
        "population_size": int(population_size),
        "generations": int(generations),
        "p_divisions": int(p_divisions),
        "moead_scalarisation": str(moead_scalarisation),
        "map_elites_bg_bins": int(map_elites_bg_bins),
        "map_elites_lead_bins": int(map_elites_lead_bins),
        "max_front_export": int(max_front_export),
        "seed": int(seed),
        "min_liters_per_capita_day": float(min_liters_per_capita_day),
        "strict_tau_feasibility": bool(strict_tau_feasibility),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "city_name": city_name,
            "districts": districts,
            "return_periods": return_periods,
            "criticality_triggers": criticality_triggers,
            "budget_ceiling_musd": float(budget_ceiling_musd) if budget_ceiling_musd is not None else None,
            "discount_rate": float(discount_rate) if discount_rate is not None else None,
            "horizon_years": float(horizon_years) if horizon_years is not None else None,
            "tau_tip_years": float(tau_tip_years) if tau_tip_years is not None else None,
            "sarlin_mu": float(sarlin_mu) if sarlin_mu is not None else None,
            "atkinson_epsilon": float(atkinson_epsilon) if atkinson_epsilon is not None else None,
            "min_hydraulic_head_m": float(min_hydraulic_head_m) if min_hydraulic_head_m is not None else None,
            "max_allowed_r_adapt": float(max_allowed_r_adapt) if max_allowed_r_adapt is not None else None,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
            "sdg_regions": [str(s) for s in sdg_regions] if sdg_regions is not None else None,
        },
    )
    return caller("optimize_five_class_portfolios", **payload)


def optimize_five_class_portfolios(**kwargs: Any) -> dict[str, Any]:
    """Run pure C++20 NSGA-III, MOEA/D, and NSGA-II + MAP-Elites vs deterministic baselines."""
    return _optimize_five_class_portfolios_impl(ask, **kwargs)


def _stress_test_epanet_counterfactuals_impl(
    caller,
    *,
    inp_text: str | None = None,
    portfolio: Sequence[float] | Mapping[str, float] | None = None,
    required_pressure_m: float = 20.0,
    minimum_pressure_m: float = 0.0,
    fracture_pipe_id: str | None = None,
    blackout_pump_id: str | None = None,
    drawdown_head_drop_m: float = 18.0,
    drawdown_tank_drop_fraction: float = 0.72,
    demand_surge_multiplier: float = 1.35,
    min_liters_per_capita_day: float = 50.0,
    purpose_mode: str = "EquitableMunicipalWaterProtection",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "required_pressure_m": float(required_pressure_m),
        "minimum_pressure_m": float(minimum_pressure_m),
        "drawdown_head_drop_m": float(drawdown_head_drop_m),
        "drawdown_tank_drop_fraction": float(drawdown_tank_drop_fraction),
        "demand_surge_multiplier": float(demand_surge_multiplier),
        "min_liters_per_capita_day": float(min_liters_per_capita_day),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "inp_text": inp_text,
            "portfolio": portfolio,
            "fracture_pipe_id": fracture_pipe_id,
            "blackout_pump_id": blackout_pump_id,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
            "sdg_regions": [str(s) for s in sdg_regions] if sdg_regions is not None else None,
        },
    )
    return caller("stress_test_epanet_counterfactuals", **payload)


def stress_test_epanet_counterfactuals(**kwargs: Any) -> dict[str, Any]:
    """Compare baseline vs hybrid-upgraded EPANET 2.2 hydraulics across Classes I, II, and V."""
    return _stress_test_epanet_counterfactuals_impl(ask, **kwargs)


def _evaluate_dapp_pathway_sequencing_impl(
    caller,
    *,
    initial_hazard_level: float = 0.45,
    secular_drift_rate: float = 0.045,
    horizon_years: float = 40.0,
    r_safe: float = 0.75,
    custom_pathways: Sequence[Mapping[str, Any]] | None = None,
    min_liters_per_capita_day: float = 50.0,
    purpose_mode: str = "BlueGreenSpongeAdaptation",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "initial_hazard_level": float(initial_hazard_level),
        "secular_drift_rate": float(secular_drift_rate),
        "horizon_years": float(horizon_years),
        "r_safe": float(r_safe),
        "min_liters_per_capita_day": float(min_liters_per_capita_day),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "custom_pathways": custom_pathways,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
            "sdg_regions": [str(s) for s in sdg_regions] if sdg_regions is not None else None,
        },
    )
    return caller("evaluate_dapp_pathway_sequencing", **payload)


def evaluate_dapp_pathway_sequencing(**kwargs: Any) -> dict[str, Any]:
    """Evaluate Haasnoot DAPP phased adaptation pathways, tipping points, and lock-in regret."""
    return _evaluate_dapp_pathway_sequencing_impl(ask, **kwargs)


def _benchmark_anticipatory_vs_reactive_regret_impl(
    caller,
    *,
    mu_grid: Sequence[float] | None = None,
    n_periods: int = 360,
    event_base_rate: float = 0.16,
    signal_snr: float = 2.15,
    mean_event_damage_musd: float = 48.0,
    anticipatory_mitigation_share: float = 0.58,
    anticipatory_mobilization_cost_musd: float = 3.2,
    static_idf_carrying_cost_musd: float = 4.6,
    static_idf_mitigation_share: float = 0.34,
    reactive_lifeline_outage_hours: float = 42.0,
    event_labels: Sequence[float] | None = None,
    criticality_scores: Sequence[float] | None = None,
    seed: int = 20261202,
    min_liters_per_capita_day: float = 50.0,
    purpose_mode: str = "AnticipatoryEmergencyStaging",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "n_periods": int(n_periods),
        "event_base_rate": float(event_base_rate),
        "signal_snr": float(signal_snr),
        "mean_event_damage_musd": float(mean_event_damage_musd),
        "anticipatory_mitigation_share": float(anticipatory_mitigation_share),
        "anticipatory_mobilization_cost_musd": float(anticipatory_mobilization_cost_musd),
        "static_idf_carrying_cost_musd": float(static_idf_carrying_cost_musd),
        "static_idf_mitigation_share": float(static_idf_mitigation_share),
        "reactive_lifeline_outage_hours": float(reactive_lifeline_outage_hours),
        "seed": int(seed),
        "min_liters_per_capita_day": float(min_liters_per_capita_day),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "mu_grid": mu_grid,
            "event_labels": event_labels,
            "criticality_scores": criticality_scores,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
            "sdg_regions": [str(s) for s in sdg_regions] if sdg_regions is not None else None,
        },
    )
    return caller("benchmark_anticipatory_vs_reactive_regret", **payload)


def benchmark_anticipatory_vs_reactive_regret(**kwargs: Any) -> dict[str, Any]:
    """Compare criticality-driven anticipatory staging vs reactive and static-IDF baselines."""
    return _benchmark_anticipatory_vs_reactive_regret_impl(ask, **kwargs)


def _audit_water_opt_firewall_impl(
    caller,
    *,
    purpose_mode: str = "EquitableMunicipalWaterProtection",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
    min_liters_per_capita_day: float = 50.0,
    full_suite: bool = False,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "min_liters_per_capita_day": float(min_liters_per_capita_day),
        "full_suite": bool(full_suite),
    }
    _attach_optional(
        payload,
        {
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
            "sdg_regions": [str(s) for s in sdg_regions] if sdg_regions is not None else None,
        },
    )
    return caller("audit_water_opt_firewall", **payload)


def audit_water_opt_firewall(
    *,
    purpose_mode: str = "EquitableMunicipalWaterProtection",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
    min_liters_per_capita_day: float = 50.0,
    full_suite: bool = False,
) -> dict[str, Any]:
    """Audit Neutrality Declaration Sections 3.5/3.6 modes, attributes, WHO floor, and UNSD regions."""
    return _audit_water_opt_firewall_impl(
        ask,
        purpose_mode=purpose_mode,
        attributes=attributes,
        sdg_regions=sdg_regions,
        min_liters_per_capita_day=min_liters_per_capita_day,
        full_suite=full_suite,
    )
