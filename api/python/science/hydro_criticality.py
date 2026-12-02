"""Five-Class Multi-Hazard Extreme Weather and Urban Water Criticality Discovery API (ADR 0201).

Drives the pure C++20 compiled engine (`api/cpp/engines/hydro-criticality/main.cpp`
wrapping `api/cpp/science/hydro_criticality.hpp`, which composes `klimax::psr`,
`klimax::cycles`, `klimax::rg`, `physis::spacetime`, `ploke::topalg`,
`ploke::multilayer`, `climate::rtipping`, `climate::adaptation`, and
`civil_engineering::water`) through `science.engines.Engine`.

Exposes seven validated JSON operations (single-shot and persistent `--serve` sessions):
  1. `deseasonalize_causal_anomalies`     : Zero-lookahead seasonal climatology, SPI/SPEI, seasonal IAAFT
  2. `analyze_class_i_impulsive_events`   : Marked Hawkes/ETAS MLE vs Poisson, shock jump, CausalSet cones
  3. `analyze_class_ii_persistent_states` : Multivariate PSR, Levy holonomy, Petermann K_P, H1 TDA & 4 nulls
  4. `analyze_class_iii_secular_drift`    : Drift velocity, climate::rtipping, climate::adaptation DAPP window
  5. `analyze_class_iv_oscillatory_cycles`: Analytic phase, PLV, Arnold tongue, Pancharatnam & shift nulls
  6. `analyze_class_v_compound_whiplash`  : Four-type IPCC AR6/Zscheischler compound + whiplash + RG scaling
  7. `audit_hydro_firewall`               : Neutrality Declaration Sections 3.5/3.6 & Geophysical Honesty audit
"""

from __future__ import annotations

import json
import subprocess
import threading
from contextlib import contextmanager
from typing import Any, Iterator, Mapping, Sequence

from .engines import ROOT, Engine, EngineError, clean  # noqa: F401

ENGINE = Engine(
    "api/hydro-criticality",
    source=ROOT / "api" / "cpp" / "engines" / "hydro-criticality" / "main.cpp",
    env="NOETARIUM_HYDRO_CRITICALITY_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/hydro-criticality` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def _ensure_built() -> None:
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/hydro-criticality could not be built")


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
    """Send one JSON request to `api/hydro-criticality`."""
    _ensure_built()
    op, payload = _normalize_request(op_or_request, kwargs)
    return ENGINE.ask(op, timeout=timeout, **payload)


class HydroCriticalitySession:
    """Persistent `--serve` session against one long-lived `api/hydro-criticality` process."""

    def __init__(self, timeout: float = 600.0) -> None:
        self._timeout = float(timeout)
        self._proc: subprocess.Popen[bytes] | None = None
        self._next_id = 1
        self._lock = threading.Lock()

    def __enter__(self) -> "HydroCriticalitySession":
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
                raise EngineError("hydro-criticality session is closed or terminated")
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
                raise EngineError(f"hydro-criticality session I/O failed: {error}") from error
            finally:
                watchdog.cancel()
        if not line:
            raise EngineError("hydro-criticality session returned empty response")
        try:
            answer = json.loads(line.decode("utf-8", errors="replace"))
        except ValueError as error:
            raise EngineError(f"invalid JSON from hydro-criticality: {error}") from error
        if not answer.get("ok"):
            raise EngineError(str(answer.get("error", "hydro-criticality request failed")))
        return answer["result"]

    def deseasonalize_causal_anomalies(self, **kwargs: Any) -> dict[str, Any]:
        return _deseasonalize_causal_anomalies_impl(self.ask, **kwargs)

    def analyze_class_i_impulsive_events(
        self, event_times: Sequence[float], **kwargs: Any
    ) -> dict[str, Any]:
        return _analyze_class_i_impulsive_events_impl(self.ask, event_times, **kwargs)

    def analyze_class_ii_persistent_states(
        self, channels: Sequence[Sequence[float]], **kwargs: Any
    ) -> dict[str, Any]:
        return _analyze_class_ii_persistent_states_impl(self.ask, channels, **kwargs)

    def analyze_class_iii_secular_drift(self, **kwargs: Any) -> dict[str, Any]:
        return _analyze_class_iii_secular_drift_impl(self.ask, **kwargs)

    def analyze_class_iv_oscillatory_cycles(
        self, oscillators: Sequence[Sequence[float]], **kwargs: Any
    ) -> dict[str, Any]:
        return _analyze_class_iv_oscillatory_cycles_impl(self.ask, oscillators, **kwargs)

    def analyze_class_v_compound_whiplash(self, **kwargs: Any) -> dict[str, Any]:
        return _analyze_class_v_compound_whiplash_impl(self.ask, **kwargs)

    def audit_hydro_firewall(self, **kwargs: Any) -> dict[str, Any]:
        return _audit_hydro_firewall_impl(self.ask, **kwargs)


@contextmanager
def session(timeout: float = 600.0) -> Iterator[HydroCriticalitySession]:
    """Open a persistent `--serve` session to `api/hydro-criticality`."""
    sess = HydroCriticalitySession(timeout=timeout)
    with sess:
        yield sess


# ============================================================================
# Shared Operation Payload Builders & Module-Level Typed Wrappers
# ============================================================================

def _attach_optional(payload: dict[str, Any], mapping: Mapping[str, Any]) -> None:
    for k, v in mapping.items():
        if v is not None:
            payload[k] = _plain_deep(v)


def _deseasonalize_causal_anomalies_impl(
    caller,
    *,
    channels: Sequence[Sequence[float]] | None = None,
    series: Sequence[float] | None = None,
    season_indices: Sequence[int] | None = None,
    period: int = 12,
    train_end: int | None = None,
    scale_method: str = "robust_mad",
    min_stratum_samples: int = 2,
    precipitation: Sequence[float] | None = None,
    pet: Sequence[float] | None = None,
    compute_spi: bool | None = None,
    spi_scales: Sequence[int] | None = None,
    n_surrogates: int = 0,
    iaaft_max_iter: int = 40,
    return_surrogates: bool | None = None,
    seed: int = 20261202,
    purpose_mode: str = "MunicipalWaterResilience",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "period": int(period),
        "scale_method": str(scale_method),
        "min_stratum_samples": int(min_stratum_samples),
        "n_surrogates": int(n_surrogates),
        "iaaft_max_iter": int(iaaft_max_iter),
        "seed": int(seed),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "channels": channels,
            "series": series,
            "season_indices": season_indices,
            "train_end": int(train_end) if train_end is not None else None,
            "precipitation": precipitation,
            "pet": pet,
            "compute_spi": bool(compute_spi) if compute_spi is not None else None,
            "spi_scales": spi_scales,
            "return_surrogates": bool(return_surrogates) if return_surrogates is not None else None,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
        },
    )
    return caller("deseasonalize_causal_anomalies", **payload)


def deseasonalize_causal_anomalies(**kwargs: Any) -> dict[str, Any]:
    """Causal seasonal deseasonalization, rolling SPI/SPEI, and seasonal Prichard-Theiler IAAFT."""
    return _deseasonalize_causal_anomalies_impl(ask, **kwargs)


def _analyze_class_i_impulsive_events_impl(
    caller,
    event_times: Sequence[float],
    *,
    event_magnitudes: Sequence[float] | None = None,
    t_start: float | None = None,
    t_end: float | None = None,
    hazard_type: str = "impulsive_shock",
    kernel_type: str = "exponential",
    significance_alpha: float = 0.05,
    state_series: Sequence[float] | None = None,
    state_times: Sequence[float] | None = None,
    shock_time: float | None = None,
    pre_window: int = 5,
    post_window: int = 15,
    lat_deg: Sequence[float] | None = None,
    lon_deg: Sequence[float] | None = None,
    x_km: Sequence[float] | None = None,
    y_km: Sequence[float] | None = None,
    propagation_speed_km_per_unit_time: float = 50.0,
    claim_atmospheric_earthquake_prediction: bool = False,
    prediction_claim: str | None = None,
    purpose_mode: str = "PublicEarlyWarningPreparedness",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "event_times": _plain_deep(event_times),
        "hazard_type": str(hazard_type),
        "kernel_type": str(kernel_type),
        "significance_alpha": float(significance_alpha),
        "pre_window": int(pre_window),
        "post_window": int(post_window),
        "propagation_speed_km_per_unit_time": float(propagation_speed_km_per_unit_time),
        "claim_atmospheric_earthquake_prediction": bool(claim_atmospheric_earthquake_prediction),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "event_magnitudes": event_magnitudes,
            "t_start": float(t_start) if t_start is not None else None,
            "t_end": float(t_end) if t_end is not None else None,
            "state_series": state_series,
            "state_times": state_times,
            "shock_time": float(shock_time) if shock_time is not None else None,
            "lat_deg": lat_deg,
            "lon_deg": lon_deg,
            "x_km": x_km,
            "y_km": y_km,
            "prediction_claim": str(prediction_claim) if prediction_claim is not None else None,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
        },
    )
    return caller("analyze_class_i_impulsive_events", **payload)


def analyze_class_i_impulsive_events(
    event_times: Sequence[float], **kwargs: Any
) -> dict[str, Any]:
    """Class I marked Hawkes/ETAS MLE vs Poisson null, shock jump impact, and CausalSet cones."""
    return _analyze_class_i_impulsive_events_impl(ask, event_times, **kwargs)


def _analyze_class_ii_persistent_states_impl(
    caller,
    channels: Sequence[Sequence[float]],
    *,
    train_end: int | None = None,
    robust_mad: bool = True,
    deseasonalize: bool = False,
    period: int = 12,
    season_indices: Sequence[int] | None = None,
    damage_series: Sequence[float] | None = None,
    embedding_dim: int = 2,
    embedding_tau: int = 1,
    rr_target: float = 0.15,
    csd_window: int | None = None,
    n_surrogates: int = 19,
    seed: int = 20261202,
    significance_alpha: float = 0.05,
    control_channels: Sequence[Sequence[float]] | None = None,
    purpose_mode: str = "AnticipatoryReservoirOperation",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "channels": _plain_deep(channels),
        "robust_mad": bool(robust_mad),
        "deseasonalize": bool(deseasonalize),
        "period": int(period),
        "embedding_dim": int(embedding_dim),
        "embedding_tau": int(embedding_tau),
        "rr_target": float(rr_target),
        "n_surrogates": int(n_surrogates),
        "seed": int(seed),
        "significance_alpha": float(significance_alpha),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "train_end": int(train_end) if train_end is not None else None,
            "season_indices": season_indices,
            "damage_series": damage_series,
            "csd_window": int(csd_window) if csd_window is not None else None,
            "control_channels": control_channels,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
        },
    )
    return caller("analyze_class_ii_persistent_states", **payload)


def analyze_class_ii_persistent_states(
    channels: Sequence[Sequence[float]], **kwargs: Any
) -> dict[str, Any]:
    """Class II persistent hydroclimatic states: PSR, Levy holonomy, Petermann K_P, H1 TDA & 4 nulls."""
    return _analyze_class_ii_persistent_states_impl(ask, channels, **kwargs)


def _analyze_class_iii_secular_drift_impl(
    caller,
    *,
    drift_series: Sequence[float] | None = None,
    drift_channels: Sequence[Sequence[float]] | None = None,
    timestamps: Sequence[float] | None = None,
    ramp_rate: float | None = None,
    forcing_scale: float = 1.0,
    drift_rate_uncertainty: float | None = None,
    rtipping_model: str = "ShiftedQuadraticBasin",
    lambda_start: float = 0.0,
    lambda_end: float | None = None,
    qb_tau: float = 1.0,
    qb_alpha: float = 0.5,
    dw_tau: float = 1.0,
    dw_mu0: float = 0.0,
    cb_epsilon: float = 0.05,
    cb_alpha: float = 0.65,
    cb_pi: float = 1.0,
    dt: float = 0.02,
    post_ramp_relax_time: float = 20.0,
    hazard_rate: float | None = None,
    phase_transition_distance: float = 1.5,
    tau_recognition: float = 2.0,
    tau_governance: float = 4.0,
    tau_build: float = 8.0,
    r_safe: float = 0.75,
    exponential_growth_rate: float = 0.0,
    run_ratchet_simulation: bool = False,
    ratchet_t_end: float = 35.0,
    purpose_mode: str = "SolidarityAdaptationPlanning",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "forcing_scale": float(forcing_scale),
        "rtipping_model": str(rtipping_model),
        "lambda_start": float(lambda_start),
        "qb_tau": float(qb_tau),
        "qb_alpha": float(qb_alpha),
        "dw_tau": float(dw_tau),
        "dw_mu0": float(dw_mu0),
        "cb_epsilon": float(cb_epsilon),
        "cb_alpha": float(cb_alpha),
        "cb_pi": float(cb_pi),
        "dt": float(dt),
        "post_ramp_relax_time": float(post_ramp_relax_time),
        "phase_transition_distance": float(phase_transition_distance),
        "tau_recognition": float(tau_recognition),
        "tau_governance": float(tau_governance),
        "tau_build": float(tau_build),
        "r_safe": float(r_safe),
        "exponential_growth_rate": float(exponential_growth_rate),
        "run_ratchet_simulation": bool(run_ratchet_simulation),
        "ratchet_t_end": float(ratchet_t_end),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "drift_series": drift_series,
            "drift_channels": drift_channels,
            "timestamps": timestamps,
            "ramp_rate": float(ramp_rate) if ramp_rate is not None else None,
            "drift_rate_uncertainty": float(drift_rate_uncertainty) if drift_rate_uncertainty is not None else None,
            "lambda_end": float(lambda_end) if lambda_end is not None else None,
            "hazard_rate": float(hazard_rate) if hazard_rate is not None else None,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
        },
    )
    return caller("analyze_class_iii_secular_drift", **payload)


def analyze_class_iii_secular_drift(**kwargs: Any) -> dict[str, Any]:
    """Class III secular baseline drift, rate-induced tipping, and DAPP adaptation-time ratio."""
    return _analyze_class_iii_secular_drift_impl(ask, **kwargs)


def _analyze_class_iv_oscillatory_cycles_impl(
    caller,
    oscillators: Sequence[Sequence[float]],
    *,
    harmonic_p: int = 1,
    harmonic_q: int = 1,
    n_surrogates: int = 99,
    seed: int = 20261202,
    significance_alpha: float = 0.05,
    edge_trim: int | None = None,
    purpose_mode: str = "AnticipatoryReservoirOperation",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "oscillators": _plain_deep(oscillators),
        "harmonic_p": int(harmonic_p),
        "harmonic_q": int(harmonic_q),
        "n_surrogates": int(n_surrogates),
        "seed": int(seed),
        "significance_alpha": float(significance_alpha),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "edge_trim": int(edge_trim) if edge_trim is not None else None,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
        },
    )
    return caller("analyze_class_iv_oscillatory_cycles", **payload)


def analyze_class_iv_oscillatory_cycles(
    oscillators: Sequence[Sequence[float]], **kwargs: Any
) -> dict[str, Any]:
    """Class IV oscillatory cycles: analytic phase, PLV, Arnold tongue, Pancharatnam & shift nulls."""
    return _analyze_class_iv_oscillatory_cycles_impl(ask, oscillators, **kwargs)


def _analyze_class_v_compound_whiplash_impl(
    caller,
    *,
    state_channels: Sequence[Sequence[float]] | None = None,
    state_series: Sequence[float] | None = None,
    precondition_series: Sequence[float] | None = None,
    event_times: Sequence[float] | None = None,
    snowpack_series: Sequence[float] | None = None,
    rain_series: Sequence[float] | None = None,
    spatial_catchments: Sequence[Sequence[float]] | None = None,
    catchment_adjacency: Sequence[Sequence[float]] | None = None,
    rg_scales: Sequence[float] | None = None,
    rg_couplings_by_scale: Sequence[Sequence[float]] | None = None,
    rg_cluster_quantile: float = 0.5,
    rg_target_supernodes: int = 0,
    rg_marginal_tol: float = 0.05,
    water_network: Mapping[str, Any] | None = None,
    whiplash_threshold: float = 1.0,
    whiplash_max_window: int | None = None,
    tail_threshold: float = 1.25,
    multivariate_two_sided: bool = False,
    n_surrogates: int = 99,
    seed: int = 20261202,
    significance_alpha: float = 0.05,
    purpose_mode: str = "MunicipalWaterResilience",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "rg_cluster_quantile": float(rg_cluster_quantile),
        "rg_target_supernodes": int(rg_target_supernodes),
        "rg_marginal_tol": float(rg_marginal_tol),
        "whiplash_threshold": float(whiplash_threshold),
        "tail_threshold": float(tail_threshold),
        "multivariate_two_sided": bool(multivariate_two_sided),
        "n_surrogates": int(n_surrogates),
        "seed": int(seed),
        "significance_alpha": float(significance_alpha),
        "purpose_mode": str(purpose_mode),
    }
    _attach_optional(
        payload,
        {
            "state_channels": state_channels,
            "state_series": state_series,
            "precondition_series": precondition_series,
            "event_times": event_times,
            "snowpack_series": snowpack_series,
            "rain_series": rain_series,
            "spatial_catchments": spatial_catchments,
            "catchment_adjacency": catchment_adjacency,
            "rg_scales": rg_scales,
            "rg_couplings_by_scale": rg_couplings_by_scale,
            "water_network": water_network,
            "whiplash_max_window": int(whiplash_max_window) if whiplash_max_window is not None else None,
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
        },
    )
    return caller("analyze_class_v_compound_whiplash", **payload)


def analyze_class_v_compound_whiplash(**kwargs: Any) -> dict[str, Any]:
    """Class V four-type IPCC AR6 / Zscheischler compound & whiplash analysis with RG scaling."""
    return _analyze_class_v_compound_whiplash_impl(ask, **kwargs)


def _audit_hydro_firewall_impl(
    caller,
    *,
    purpose_mode: str = "MunicipalWaterResilience",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
    claim_atmospheric_earthquake_prediction: bool = False,
    prediction_claim: str | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "claim_atmospheric_earthquake_prediction": bool(claim_atmospheric_earthquake_prediction),
        "full_suite": bool(full_suite),
    }
    _attach_optional(
        payload,
        {
            "attributes": [str(a) for a in attributes] if attributes is not None else None,
            "sdg_regions": [str(r) for r in sdg_regions] if sdg_regions is not None else None,
            "prediction_claim": str(prediction_claim) if prediction_claim is not None else None,
        },
    )
    return caller("audit_hydro_firewall", **payload)


def audit_hydro_firewall(
    *,
    purpose_mode: str = "MunicipalWaterResilience",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
    claim_atmospheric_earthquake_prediction: bool = False,
    prediction_claim: str | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    """Audit Neutrality Declaration Sections 3.5/3.6 HydroPurposeMode, attributes, and Geophysical Honesty."""
    return _audit_hydro_firewall_impl(
        ask,
        purpose_mode=purpose_mode,
        attributes=attributes,
        sdg_regions=sdg_regions,
        claim_atmospheric_earthquake_prediction=claim_atmospheric_earthquake_prediction,
        prediction_claim=prediction_claim,
        full_suite=full_suite,
    )
