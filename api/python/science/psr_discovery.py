"""Multivariate Phase-Space Reconstruction & Strongly-Typed Multi-Objective
Evolutionary Poverty-Cascade Marker Discovery API (ADR 0198).

Drives the pure C++20 compiled engine (`api/cpp/engines/psr-poverty-discovery/main.cpp`
wrapping `api/cpp/science/psr_discovery.hpp`, which composes `klimax::psr`,
`klimax::cycles`, `ploke::topalg`, `heuresis::programs`, `heuresis::multiobjective::Nsga2`,
and `heuresis::diversity::MapElites`) through `science.engines.Engine`.

Exposes five validated JSON operations (single-shot and persistent `--serve` sessions):
  1. `compute_psr_primitives`       - rolling 19-D PSR primitive slab (Holonomy, RQA, TDA, CCM/FTLE, CSD) + Stage B
  2. `run_surrogate_null_audit`     - multivariate Prichard-Theiler IAAFT & block time-reversal null audit
  3. `evolve_cascade_markers`       - deterministic ST-NSGA-II + MAP-Elites five-pillar marker discovery
  4. `benchmark_stage_a_vs_stage_b` - Stage A PSR vs Classical CSD vs Linear Ridge-Logistic/VAR vs Stage B
  5. `audit_section36_firewall`     - Neutrality Declaration Section 3.6 PurposeMode & attribute firewall audit
"""

from __future__ import annotations

import json
import subprocess
import threading
from contextlib import contextmanager
from typing import Any, Iterator, Mapping, Sequence

from .engines import ROOT, Engine, EngineError, clean  # noqa: F401

ENGINE = Engine(
    "api/psr-poverty-discovery",
    source=ROOT / "api" / "cpp" / "engines" / "psr-poverty-discovery" / "main.cpp",
    env="NOETARIUM_PSR_POVERTY_DISCOVERY_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/psr-poverty-discovery` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def _ensure_built() -> None:
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/psr-poverty-discovery could not be built")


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
    """Send one JSON request to `api/psr-poverty-discovery`."""
    _ensure_built()
    op, payload = _normalize_request(op_or_request, kwargs)
    return ENGINE.ask(op, timeout=timeout, **payload)


class PsrDiscoverySession:
    """Persistent `--serve` session against one long-lived `api/psr-poverty-discovery` process."""

    def __init__(self, timeout: float = 600.0) -> None:
        self._timeout = float(timeout)
        self._proc: subprocess.Popen[bytes] | None = None
        self._next_id = 1
        self._lock = threading.Lock()

    def __enter__(self) -> "PsrDiscoverySession":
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
                raise EngineError("psr-poverty-discovery session is closed or terminated")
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
                raise EngineError(f"psr-poverty-discovery session I/O failed: {error}") from error
            finally:
                watchdog.cancel()
        if not line:
            raise EngineError("psr-poverty-discovery session returned empty response")
        try:
            answer = json.loads(line.decode("utf-8", errors="replace"))
        except ValueError as error:
            raise EngineError(f"invalid JSON from psr-poverty-discovery: {error}") from error
        if not answer.get("ok"):
            raise EngineError(str(answer.get("error", "psr-poverty-discovery request failed")))
        return answer["result"]

    def compute_psr_primitives(self, channels: Sequence[Sequence[float]], **kwargs: Any) -> dict[str, Any]:
        return _compute_psr_primitives_impl(self.ask, channels, **kwargs)

    def run_surrogate_null_audit(self, channels: Sequence[Sequence[float]], **kwargs: Any) -> dict[str, Any]:
        return _run_surrogate_null_audit_impl(self.ask, channels, **kwargs)

    def evolve_cascade_markers(self, panel: Mapping[str, Any], **kwargs: Any) -> dict[str, Any]:
        return _evolve_cascade_markers_impl(self.ask, panel, **kwargs)

    def benchmark_stage_a_vs_stage_b(self, panel: Mapping[str, Any], **kwargs: Any) -> dict[str, Any]:
        return _benchmark_stage_a_vs_stage_b_impl(self.ask, panel, **kwargs)

    def audit_section36_firewall(self, **kwargs: Any) -> dict[str, Any]:
        return _audit_section36_firewall_impl(self.ask, **kwargs)


@contextmanager
def session(timeout: float = 600.0) -> Iterator[PsrDiscoverySession]:
    """Open a persistent `--serve` session to `api/psr-poverty-discovery`."""
    sess = PsrDiscoverySession(timeout=timeout)
    with sess:
        yield sess


# ============================================================================
# Shared Operation Payload Builders & Module-Level Typed Wrappers
# ============================================================================

def _compute_psr_primitives_impl(
    caller,
    channels: Sequence[Sequence[float]],
    *,
    window: int = 7,
    standardize: bool = True,
    robust_mad: bool = True,
    fit_end: int | None = None,
    include_stage_b: bool = True,
    channel_names: Sequence[str] | None = None,
    purpose_mode: str = "DiagnosticCascadeAudit",
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "channels": _plain_deep(channels),
        "window": int(window),
        "standardize": bool(standardize),
        "robust_mad": bool(robust_mad),
        "include_stage_b": bool(include_stage_b),
        "purpose_mode": str(purpose_mode),
    }
    if fit_end is not None:
        payload["fit_end"] = int(fit_end)
    if channel_names is not None:
        payload["channel_names"] = [str(c) for c in channel_names]
    return caller("compute_psr_primitives", **payload)


def compute_psr_primitives(
    channels: Sequence[Sequence[float]],
    *,
    window: int = 7,
    standardize: bool = True,
    robust_mad: bool = True,
    fit_end: int | None = None,
    include_stage_b: bool = True,
    channel_names: Sequence[str] | None = None,
    purpose_mode: str = "DiagnosticCascadeAudit",
) -> dict[str, Any]:
    """Extract rolling causal 19-D multivariate PSR primitive tensor and optional Stage B vector."""
    return _compute_psr_primitives_impl(
        ask,
        channels,
        window=window,
        standardize=standardize,
        robust_mad=robust_mad,
        fit_end=fit_end,
        include_stage_b=include_stage_b,
        channel_names=channel_names,
        purpose_mode=purpose_mode,
    )


def _run_surrogate_null_audit_impl(
    caller,
    channels: Sequence[Sequence[float]],
    *,
    window: int = 7,
    n_surrogates: int = 39,
    seed: int = 20261202,
    block_len: int | None = None,
    standardize: bool = True,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "channels": _plain_deep(channels),
        "window": int(window),
        "n_surrogates": int(n_surrogates),
        "seed": int(seed),
        "standardize": bool(standardize),
    }
    if block_len is not None:
        payload["block_len"] = int(block_len)
    return caller("run_surrogate_null_audit", **payload)


def run_surrogate_null_audit(
    channels: Sequence[Sequence[float]],
    *,
    window: int = 7,
    n_surrogates: int = 39,
    seed: int = 20261202,
    block_len: int | None = None,
    standardize: bool = True,
) -> dict[str, Any]:
    """Compare real multivariate PSR primitives against Prichard-Theiler IAAFT & block-reversed nulls."""
    return _run_surrogate_null_audit_impl(
        ask,
        channels,
        window=window,
        n_surrogates=n_surrogates,
        seed=seed,
        block_len=block_len,
        standardize=standardize,
    )


def _evolve_cascade_markers_impl(
    caller,
    panel: Mapping[str, Any],
    *,
    io_ledger: Mapping[str, Any] | None = None,
    pop_size: int = 32,
    generations: int = 20,
    b_inner: int = 15,
    b_final: int | None = None,
    migrate_interval: int = 5,
    migrate_count: int = 4,
    window: int = 7,
    seed: int = 20261202,
    p_cx: float = 0.80,
    p_mut: float = 0.35,
    use_capped_labels: bool = False,
    purpose_mode: str = "PreventiveInfrastructureSupport",
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "panel": _plain_deep(panel),
        "pop_size": int(pop_size),
        "generations": int(generations),
        "b_inner": int(b_inner),
        "b_final": int(b_inner if b_final is None else b_final),
        "migrate_interval": int(migrate_interval),
        "migrate_count": int(migrate_count),
        "window": int(window),
        "seed": int(seed),
        "p_cx": float(p_cx),
        "p_mut": float(p_mut),
        "use_capped_labels": bool(use_capped_labels),
        "purpose_mode": str(purpose_mode),
    }
    if io_ledger is not None:
        payload["io_ledger"] = _plain_deep(io_ledger)
    return caller("evolve_cascade_markers", **payload)


def evolve_cascade_markers(
    panel: Mapping[str, Any],
    *,
    io_ledger: Mapping[str, Any] | None = None,
    pop_size: int = 32,
    generations: int = 20,
    b_inner: int = 15,
    b_final: int | None = None,
    migrate_interval: int = 5,
    migrate_count: int = 4,
    window: int = 7,
    seed: int = 20261202,
    p_cx: float = 0.80,
    p_mut: float = 0.35,
    use_capped_labels: bool = False,
    purpose_mode: str = "PreventiveInfrastructureSupport",
) -> dict[str, Any]:
    """Run deterministic ST-NSGA-II + MAP-Elites five-pillar cascade-marker evolution on a panel."""
    return _evolve_cascade_markers_impl(
        ask,
        panel,
        io_ledger=io_ledger,
        pop_size=pop_size,
        generations=generations,
        b_inner=b_inner,
        b_final=b_final,
        migrate_interval=migrate_interval,
        migrate_count=migrate_count,
        window=window,
        seed=seed,
        p_cx=p_cx,
        p_mut=p_mut,
        use_capped_labels=use_capped_labels,
        purpose_mode=purpose_mode,
    )


def _benchmark_stage_a_vs_stage_b_impl(
    caller,
    panel: Mapping[str, Any],
    *,
    io_ledger: Mapping[str, Any] | None = None,
    stage_a_trees: Sequence[Any] | None = None,
    evolve_champion: bool = True,
    pop_size: int = 24,
    generations: int = 12,
    window: int = 7,
    n_surrogates: int = 15,
    seed: int = 20261202,
    purpose_mode: str = "DiagnosticCascadeAudit",
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "panel": _plain_deep(panel),
        "evolve_champion": bool(evolve_champion),
        "pop_size": int(pop_size),
        "generations": int(generations),
        "window": int(window),
        "n_surrogates": int(n_surrogates),
        "seed": int(seed),
        "purpose_mode": str(purpose_mode),
    }
    if io_ledger is not None:
        payload["io_ledger"] = _plain_deep(io_ledger)
    if stage_a_trees is not None:
        payload["stage_a_trees"] = _plain_deep(stage_a_trees)
    return caller("benchmark_stage_a_vs_stage_b", **payload)


def benchmark_stage_a_vs_stage_b(
    panel: Mapping[str, Any],
    *,
    io_ledger: Mapping[str, Any] | None = None,
    stage_a_trees: Sequence[Any] | None = None,
    evolve_champion: bool = True,
    pop_size: int = 24,
    generations: int = 12,
    window: int = 7,
    n_surrogates: int = 15,
    seed: int = 20261202,
    purpose_mode: str = "DiagnosticCascadeAudit",
) -> dict[str, Any]:
    """Benchmark Stage A PSR markers against Classical CSD, Linear Ridge/VAR, and Stage B local dynamics."""
    return _benchmark_stage_a_vs_stage_b_impl(
        ask,
        panel,
        io_ledger=io_ledger,
        stage_a_trees=stage_a_trees,
        evolve_champion=evolve_champion,
        pop_size=pop_size,
        generations=generations,
        window=window,
        n_surrogates=n_surrogates,
        seed=seed,
        purpose_mode=purpose_mode,
    )


def _audit_section36_firewall_impl(
    caller,
    *,
    purpose_mode: str = "PreventiveInfrastructureSupport",
    attributes: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "full_suite": bool(full_suite),
    }
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("audit_section36_firewall", **payload)


def audit_section36_firewall(
    *,
    purpose_mode: str = "PreventiveInfrastructureSupport",
    attributes: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    """Audit Neutrality Declaration Section 3.6 PurposeMode and demographic attribute firewall verdicts."""
    return _audit_section36_firewall_impl(
        ask,
        purpose_mode=purpose_mode,
        attributes=attributes,
        full_suite=full_suite,
    )
