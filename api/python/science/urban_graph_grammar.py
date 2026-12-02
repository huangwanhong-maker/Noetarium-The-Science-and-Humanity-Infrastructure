"""Typed Heterogeneous Urban Graph Grammar, Multi-Resolution Derivation Features,
Partial-Order Dominance Learning, Exact 5-Family Shapley Attribution, and
Constructive Procedural Urban Design API (ADR 0202).

Drives the pure C++20 compiled engine (`api/cpp/engines/urban-graph-grammar/main.cpp`
wrapping `api/cpp/science/urban_graph_grammar.hpp`, which composes
`syntaxis::typed_hrg` and `klimax::cycles`) through `science.engines.Engine`.

Exposes six validated JSON operations (single-shot and persistent `--serve` sessions):
  1. `induce_city_hrg`              - lossless TP-HRG induction (single-level or L1/L2/L3 multiresolution)
  2. `extract_derivation_features`  - 32-feature derivation profile + klimax::cycles cascade holonomy
  3. `score_partial_order_features` - C-index, Kendall tau, MI, mRMR, LOCO/5-fold/LOSRO CV, 5-family Shapley
  4. `run_causal_rule_ablation`     - matched-seed baseline vs constructive boost vs bridge-ablated counterfactuals
  5. `sample_resilient_city`        - exponentially tilted TP-HRG procedural city synthesis
  6. `audit_urban_firewall`         - Neutrality Declaration Section 3.6 Care-Ethics Firewall audit
"""

from __future__ import annotations

import json
import subprocess
import threading
from contextlib import contextmanager
from typing import Any, Iterator, Mapping, Sequence

from .engines import ROOT, Engine, EngineError, clean  # noqa: F401

ENGINE = Engine(
    "api/urban-graph-grammar",
    source=ROOT / "api" / "cpp" / "engines" / "urban-graph-grammar" / "main.cpp",
    env="NOETARIUM_URBAN_GRAPH_GRAMMAR_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/urban-graph-grammar` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def _ensure_built() -> None:
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/urban-graph-grammar could not be built")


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
    """Send one JSON request to `api/urban-graph-grammar`."""
    _ensure_built()
    op, payload = _normalize_request(op_or_request, kwargs)
    return ENGINE.ask(op, timeout=timeout, **payload)


class UrbanGraphGrammarSession:
    """Persistent `--serve` session against one long-lived `api/urban-graph-grammar` process."""

    def __init__(self, timeout: float = 600.0) -> None:
        self._timeout = float(timeout)
        self._proc: subprocess.Popen[bytes] | None = None
        self._next_id = 1
        self._lock = threading.Lock()

    def __enter__(self) -> "UrbanGraphGrammarSession":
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
                raise EngineError("urban-graph-grammar session is closed or terminated")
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
                raise EngineError(f"urban-graph-grammar session I/O failed: {error}") from error
            finally:
                watchdog.cancel()
        if not line:
            raise EngineError("urban-graph-grammar session returned empty response")
        try:
            answer = json.loads(line.decode("utf-8", errors="replace"))
        except ValueError as error:
            raise EngineError(f"invalid JSON from urban-graph-grammar: {error}") from error
        if not answer.get("ok"):
            raise EngineError(str(answer.get("error", "urban-graph-grammar request failed")))
        return answer["result"]

    def induce_city_hrg(self, graph: Mapping[str, Any], **kwargs: Any) -> dict[str, Any]:
        return _induce_city_hrg_impl(self.ask, graph, **kwargs)

    def extract_derivation_features(self, graph: Mapping[str, Any], **kwargs: Any) -> dict[str, Any]:
        return _extract_derivation_features_impl(self.ask, graph, **kwargs)

    def score_partial_order_features(self, **kwargs: Any) -> dict[str, Any]:
        return _score_partial_order_features_impl(self.ask, **kwargs)

    def run_causal_rule_ablation(self, graph: Mapping[str, Any], **kwargs: Any) -> dict[str, Any]:
        return _run_causal_rule_ablation_impl(self.ask, graph, **kwargs)

    def sample_resilient_city(self, graph: Mapping[str, Any], **kwargs: Any) -> dict[str, Any]:
        return _sample_resilient_city_impl(self.ask, graph, **kwargs)

    def audit_urban_firewall(self, **kwargs: Any) -> dict[str, Any]:
        return _audit_urban_firewall_impl(self.ask, **kwargs)


@contextmanager
def session(timeout: float = 600.0) -> Iterator[UrbanGraphGrammarSession]:
    """Open a persistent `--serve` session to `api/urban-graph-grammar`."""
    sess = UrbanGraphGrammarSession(timeout=timeout)
    with sess:
        yield sess


# ============================================================================
# Shared Payload Builders & Module-Level Typed Wrappers (6 Operations)
# ============================================================================


def _induce_city_hrg_impl(
    caller,
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    multiresolution: bool = False,
    max_leaf_size: int = 5,
    verify_replay: bool = True,
    include_rules: bool = False,
    seed: int = 20261202,
    mc_trials: int = 8,
    compute_null_kl: bool = False,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "graph": _plain_deep(graph),
        "level": int(level),
        "multiresolution": bool(multiresolution),
        "max_leaf_size": int(max_leaf_size),
        "verify_replay": bool(verify_replay),
        "include_rules": bool(include_rules),
        "seed": int(seed),
        "mc_trials": int(mc_trials),
        "compute_null_kl": bool(compute_null_kl),
        "purpose_mode": str(purpose_mode),
    }
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("induce_city_hrg", **payload)


def induce_city_hrg(
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    multiresolution: bool = False,
    max_leaf_size: int = 5,
    verify_replay: bool = True,
    include_rules: bool = False,
    seed: int = 20261202,
    mc_trials: int = 8,
    compute_null_kl: bool = False,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Induce a lossless Typed Probabilistic HRG at level 1/2/3 or across all three levels."""
    return _induce_city_hrg_impl(
        ask,
        graph,
        level=level,
        multiresolution=multiresolution,
        max_leaf_size=max_leaf_size,
        verify_replay=verify_replay,
        include_rules=include_rules,
        seed=seed,
        mc_trials=mc_trials,
        compute_null_kl=compute_null_kl,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _extract_derivation_features_impl(
    caller,
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    multiresolution: bool = True,
    max_leaf_size: int = 5,
    seed: int = 20261202,
    mc_trials: int = 12,
    max_trajectory_stages: int = 8,
    compute_null_kl: bool = True,
    verify_replay: bool = True,
    effective_radius_m: float | None = None,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "graph": _plain_deep(graph),
        "level": int(level),
        "multiresolution": bool(multiresolution),
        "max_leaf_size": int(max_leaf_size),
        "seed": int(seed),
        "mc_trials": int(mc_trials),
        "max_trajectory_stages": int(max_trajectory_stages),
        "compute_null_kl": bool(compute_null_kl),
        "verify_replay": bool(verify_replay),
        "purpose_mode": str(purpose_mode),
    }
    if effective_radius_m is not None:
        payload["effective_radius_m"] = float(effective_radius_m)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("extract_derivation_features", **payload)


def extract_derivation_features(
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    multiresolution: bool = True,
    max_leaf_size: int = 5,
    seed: int = 20261202,
    mc_trials: int = 12,
    max_trajectory_stages: int = 8,
    compute_null_kl: bool = True,
    verify_replay: bool = True,
    effective_radius_m: float | None = None,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Extract 32 TP-HRG derivation features, static baselines, and klimax::cycles cascade holonomy."""
    return _extract_derivation_features_impl(
        ask,
        graph,
        level=level,
        multiresolution=multiresolution,
        max_leaf_size=max_leaf_size,
        seed=seed,
        mc_trials=mc_trials,
        max_trajectory_stages=max_trajectory_stages,
        compute_null_kl=compute_null_kl,
        verify_replay=verify_replay,
        effective_radius_m=effective_radius_m,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _score_partial_order_features_impl(
    caller,
    *,
    cities: Sequence[Mapping[str, Any]] | None = None,
    feature_matrix: Sequence[Sequence[float]] | None = None,
    city_ids: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    tiers: Sequence[int | str] | None = None,
    confounds: Sequence[Sequence[float]] | None = None,
    feature_names: Sequence[str] | None = None,
    feature_families: Sequence[int] | None = None,
    strict_pairs: Sequence[Any] | None = None,
    majority_pairs: Sequence[Any] | None = None,
    ledger: Mapping[str, Any] | None = None,
    preq_matrix: Sequence[Sequence[float]] | None = None,
    seed: int = 20261202,
    n_permutations: int = 500,
    l2_lambda: float = 1.0,
    mrmr_max_k: int = 8,
    n_cv_folds: int = 5,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "seed": int(seed),
        "n_permutations": int(n_permutations),
        "l2_lambda": float(l2_lambda),
        "mrmr_max_k": int(mrmr_max_k),
        "n_cv_folds": int(n_cv_folds),
        "purpose_mode": str(purpose_mode),
    }
    if cities is not None:
        payload["cities"] = _plain_deep(cities)
    if feature_matrix is not None:
        payload["feature_matrix"] = _plain_deep(feature_matrix)
    if city_ids is not None:
        payload["city_ids"] = [str(c) for c in city_ids]
    if regions is not None:
        payload["regions"] = [str(r) for r in regions]
    if tiers is not None:
        payload["tiers"] = _plain_deep(tiers)
    if confounds is not None:
        payload["confounds"] = _plain_deep(confounds)
    if feature_names is not None:
        payload["feature_names"] = [str(f) for f in feature_names]
    if feature_families is not None:
        payload["feature_families"] = [int(f) for f in feature_families]
    if strict_pairs is not None:
        payload["strict_pairs"] = _plain_deep(strict_pairs)
    if majority_pairs is not None:
        payload["majority_pairs"] = _plain_deep(majority_pairs)
    if ledger is not None:
        payload["ledger"] = _plain_deep(ledger)
    if preq_matrix is not None:
        payload["preq_matrix"] = _plain_deep(preq_matrix)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("score_partial_order_features", **payload)


def score_partial_order_features(
    *,
    cities: Sequence[Mapping[str, Any]] | None = None,
    feature_matrix: Sequence[Sequence[float]] | None = None,
    city_ids: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    tiers: Sequence[int | str] | None = None,
    confounds: Sequence[Sequence[float]] | None = None,
    feature_names: Sequence[str] | None = None,
    feature_families: Sequence[int] | None = None,
    strict_pairs: Sequence[Any] | None = None,
    majority_pairs: Sequence[Any] | None = None,
    ledger: Mapping[str, Any] | None = None,
    preq_matrix: Sequence[Sequence[float]] | None = None,
    seed: int = 20261202,
    n_permutations: int = 500,
    l2_lambda: float = 1.0,
    mrmr_max_k: int = 8,
    n_cv_folds: int = 5,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Evaluate single-feature C-index/tau/MI, mRMR, LOCO/5-fold/LOSRO CV, and 5-family Shapley."""
    return _score_partial_order_features_impl(
        ask,
        cities=cities,
        feature_matrix=feature_matrix,
        city_ids=city_ids,
        regions=regions,
        tiers=tiers,
        confounds=confounds,
        feature_names=feature_names,
        feature_families=feature_families,
        strict_pairs=strict_pairs,
        majority_pairs=majority_pairs,
        ledger=ledger,
        preq_matrix=preq_matrix,
        seed=seed,
        n_permutations=n_permutations,
        l2_lambda=l2_lambda,
        mrmr_max_k=mrmr_max_k,
        n_cv_folds=n_cv_folds,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _run_causal_rule_ablation_impl(
    caller,
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    seed: int = 101,
    n_samples: int = 12,
    target_nodes: int = 0,
    inject_constructive_rules: bool = True,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "graph": _plain_deep(graph),
        "level": int(level),
        "max_leaf_size": int(max_leaf_size),
        "seed": int(seed),
        "n_samples": int(n_samples),
        "target_nodes": int(target_nodes),
        "inject_constructive_rules": bool(inject_constructive_rules),
        "purpose_mode": str(purpose_mode),
    }
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("run_causal_rule_ablation", **payload)


def run_causal_rule_ablation(
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    seed: int = 101,
    n_samples: int = 12,
    target_nodes: int = 0,
    inject_constructive_rules: bool = True,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Run matched-seed baseline vs constructive boost vs bridge-ablated causal rule ablation."""
    return _run_causal_rule_ablation_impl(
        ask,
        graph,
        level=level,
        max_leaf_size=max_leaf_size,
        seed=seed,
        n_samples=n_samples,
        target_nodes=target_nodes,
        inject_constructive_rules=inject_constructive_rules,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _sample_resilient_city_impl(
    caller,
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    seed: int = 42,
    target_nodes: int = 64,
    bridge_boost: float = 0.0,
    dendritic_penalty: float = 0.0,
    lifeline_boost: float = 0.0,
    max_depth: int = 16,
    ablate_positive_ricci_bridges: bool = False,
    inject_constructive_rules: bool = False,
    include_graph: bool = True,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "graph": _plain_deep(graph),
        "level": int(level),
        "max_leaf_size": int(max_leaf_size),
        "seed": int(seed),
        "target_nodes": int(target_nodes),
        "bridge_boost": float(bridge_boost),
        "dendritic_penalty": float(dendritic_penalty),
        "lifeline_boost": float(lifeline_boost),
        "max_depth": int(max_depth),
        "ablate_positive_ricci_bridges": bool(ablate_positive_ricci_bridges),
        "inject_constructive_rules": bool(inject_constructive_rules),
        "include_graph": bool(include_graph),
        "purpose_mode": str(purpose_mode),
    }
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("sample_resilient_city", **payload)


def sample_resilient_city(
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    seed: int = 42,
    target_nodes: int = 64,
    bridge_boost: float = 0.0,
    dendritic_penalty: float = 0.0,
    lifeline_boost: float = 0.0,
    max_depth: int = 16,
    ablate_positive_ricci_bridges: bool = False,
    inject_constructive_rules: bool = False,
    include_graph: bool = True,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Generate a procedural heterogeneous urban graph via exponentially tilted TP-HRG."""
    return _sample_resilient_city_impl(
        ask,
        graph,
        level=level,
        max_leaf_size=max_leaf_size,
        seed=seed,
        target_nodes=target_nodes,
        bridge_boost=bridge_boost,
        dendritic_penalty=dendritic_penalty,
        lifeline_boost=lifeline_boost,
        max_depth=max_depth,
        ablate_positive_ricci_bridges=ablate_positive_ricci_bridges,
        inject_constructive_rules=inject_constructive_rules,
        include_graph=include_graph,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _audit_urban_firewall_impl(
    caller,
    *,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "full_suite": bool(full_suite),
    }
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("audit_urban_firewall", **payload)


def audit_urban_firewall(
    *,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    """Audit Neutrality Declaration Section 3.6 PurposeMode and demographic attribute firewall."""
    return _audit_urban_firewall_impl(
        ask,
        purpose_mode=purpose_mode,
        attributes=attributes,
        full_suite=full_suite,
    )
