"""Context-Sensitive Double-Pushout (DPO) + Negative Application Conditions (NAC)
Urban Graph Grammars, Hardened Section 3.6 Care-Ethics Firewall, Zero-Artifact
Matched-Ladder Prequential CSG vs CFG Transfer, Nested 5-Model Partial-Order
Dominance Evaluation, Exact 64-Coalition 6-Family & 8-Coalition 3-Way Macro-Group
Shapley Attribution, and Matched-Seed 4-Way Constructive Ablation API (ADR 0204).

Drives the pure C++20 compiled engine (`api/cpp/engines/urban-csg-grammar/main.cpp`
wrapping `api/cpp/science/urban_csg_grammar.hpp`, which composes
`syntaxis::context_dpo`, `syntaxis::typed_hrg`, and
`science::urban_graph_grammar`) through `science.engines.Engine`.

Exposes five validated JSON operations (single-shot and persistent `--serve` sessions):
  1. `induce_context_dpo_city`           - lossless DPO+NAC induction, Ehrig gluing, DAG/CP, 50 grammar + 8 static features
  2. `compare_prequential_csg_vs_cfg`    - matched-ladder coarse-12 & fine-96 prequential CSG vs CFG + alpha_ctx parity
  3. `evaluate_nested_cfg_csg_poset`     - LOCO/5-Fold/LOSRO 5-model nested ladder, 64-coalition & 8-coalition Shapley, 4-axis & 3-axis
  4. `run_four_way_constructive_ablation` - matched-seed 4-way ablation with 0 NAC violations & paired Wilcoxon/sign-flip tests
  5. `audit_csg_firewall`                - hardened Section 3.6 per-node/per-edge/NAC & UNSD Pacific separation firewall suite
"""

from __future__ import annotations

import json
import subprocess
import threading
from contextlib import contextmanager
from typing import Any, Iterator, Mapping, Sequence

from .engines import ROOT, Engine, EngineError, clean  # noqa: F401

ENGINE = Engine(
    "api/urban-csg-grammar",
    source=ROOT / "api" / "cpp" / "engines" / "urban-csg-grammar" / "main.cpp",
    env="NOETARIUM_URBAN_CSG_GRAMMAR_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/urban-csg-grammar` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def _ensure_built() -> None:
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/urban-csg-grammar could not be built")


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
    """Send one JSON request to `api/urban-csg-grammar`."""
    _ensure_built()
    op, payload = _normalize_request(op_or_request, kwargs)
    return ENGINE.ask(op, timeout=timeout, **payload)


class UrbanCsgGrammarSession:
    """Persistent `--serve` session against one long-lived `api/urban-csg-grammar` process."""

    def __init__(self, timeout: float = 600.0) -> None:
        self._timeout = float(timeout)
        self._proc: subprocess.Popen[bytes] | None = None
        self._next_id = 1
        self._lock = threading.Lock()

    def __enter__(self) -> "UrbanCsgGrammarSession":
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
                raise EngineError("urban-csg-grammar session is closed or terminated")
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
                raise EngineError(f"urban-csg-grammar session I/O failed: {error}") from error
            finally:
                watchdog.cancel()
        if not line:
            raise EngineError("urban-csg-grammar session returned empty response")
        try:
            answer = json.loads(line.decode("utf-8", errors="replace"))
        except ValueError as error:
            raise EngineError(f"invalid JSON from urban-csg-grammar: {error}") from error
        if not answer.get("ok"):
            raise EngineError(str(answer.get("error", "urban-csg-grammar request failed")))
        return answer["result"]

    def induce_context_dpo_city(self, graph: Mapping[str, Any], **kwargs: Any) -> dict[str, Any]:
        return _induce_context_dpo_city_impl(self.ask, graph, **kwargs)

    def compare_prequential_csg_vs_cfg(
        self, graphs: Sequence[Mapping[str, Any]], **kwargs: Any
    ) -> dict[str, Any]:
        return _compare_prequential_csg_vs_cfg_impl(self.ask, graphs, **kwargs)

    def evaluate_nested_cfg_csg_poset(self, **kwargs: Any) -> dict[str, Any]:
        return _evaluate_nested_cfg_csg_poset_impl(self.ask, **kwargs)

    def run_four_way_constructive_ablation(
        self, graph: Mapping[str, Any], **kwargs: Any
    ) -> dict[str, Any]:
        return _run_four_way_constructive_ablation_impl(self.ask, graph, **kwargs)

    def audit_csg_firewall(self, **kwargs: Any) -> dict[str, Any]:
        return _audit_csg_firewall_impl(self.ask, **kwargs)


@contextmanager
def session(timeout: float = 600.0) -> Iterator[UrbanCsgGrammarSession]:
    """Open a persistent `--serve` session to `api/urban-csg-grammar`."""
    sess = UrbanCsgGrammarSession(timeout=timeout)
    with sess:
        yield sess


# ============================================================================
# Shared Payload Builders & Module-Level Typed Wrappers (5 Operations)
# ============================================================================


def _induce_context_dpo_city_impl(
    caller,
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    multiresolution: bool = False,
    max_leaf_size: int = 5,
    alpha_ctx: float = 2.0,
    verify_replay: bool = True,
    seed: int = 20261202,
    mc_trials: int = 12,
    max_trajectory_stages: int = 8,
    compute_null_kl: bool = True,
    effective_radius_m: float | None = None,
    nac_spec: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "graph": _plain_deep(graph),
        "level": int(level),
        "multiresolution": bool(multiresolution),
        "max_leaf_size": int(max_leaf_size),
        "alpha_ctx": float(alpha_ctx),
        "verify_replay": bool(verify_replay),
        "seed": int(seed),
        "mc_trials": int(mc_trials),
        "max_trajectory_stages": int(max_trajectory_stages),
        "compute_null_kl": bool(compute_null_kl),
        "purpose_mode": str(purpose_mode),
    }
    if effective_radius_m is not None:
        payload["effective_radius_m"] = float(effective_radius_m)
    if nac_spec is not None:
        payload["nac_spec"] = _plain_deep(nac_spec)
    if nac_labels is not None:
        payload["nac_labels"] = [str(x) for x in nac_labels]
    if regions is not None:
        payload["regions"] = [str(r) for r in regions]
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("induce_context_dpo_city", **payload)


def induce_context_dpo_city(
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    multiresolution: bool = False,
    max_leaf_size: int = 5,
    alpha_ctx: float = 2.0,
    verify_replay: bool = True,
    seed: int = 20261202,
    mc_trials: int = 12,
    max_trajectory_stages: int = 8,
    compute_null_kl: bool = True,
    effective_radius_m: float | None = None,
    nac_spec: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Induce a lossless Context-Sensitive DPO+NAC grammar, Causal DAG, critical pairs, and 58 features."""
    return _induce_context_dpo_city_impl(
        ask,
        graph,
        level=level,
        multiresolution=multiresolution,
        max_leaf_size=max_leaf_size,
        alpha_ctx=alpha_ctx,
        verify_replay=verify_replay,
        seed=seed,
        mc_trials=mc_trials,
        max_trajectory_stages=max_trajectory_stages,
        compute_null_kl=compute_null_kl,
        effective_radius_m=effective_radius_m,
        nac_spec=nac_spec,
        nac_labels=nac_labels,
        regions=regions,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _compare_prequential_csg_vs_cfg_impl(
    caller,
    graphs: Sequence[Mapping[str, Any]],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    laplace_alpha: float = 0.5,
    alpha_ctx: float = 2.0,
    include_fine_context: bool = True,
    include_parity_check: bool = False,
    include_pairs: bool = True,
    seed: int = 20261202,
    nac_spec: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "graphs": _plain_deep(list(graphs)),
        "level": int(level),
        "max_leaf_size": int(max_leaf_size),
        "laplace_alpha": float(laplace_alpha),
        "alpha_ctx": float(alpha_ctx),
        "include_fine_context": bool(include_fine_context),
        "include_parity_check": bool(include_parity_check),
        "include_pairs": bool(include_pairs),
        "seed": int(seed),
        "purpose_mode": str(purpose_mode),
    }
    if nac_spec is not None:
        payload["nac_spec"] = _plain_deep(nac_spec)
    if nac_labels is not None:
        payload["nac_labels"] = [str(x) for x in nac_labels]
    if regions is not None:
        payload["regions"] = [str(r) for r in regions]
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("compare_prequential_csg_vs_cfg", **payload)


def compare_prequential_csg_vs_cfg(
    graphs: Sequence[Mapping[str, Any]],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    laplace_alpha: float = 0.5,
    alpha_ctx: float = 2.0,
    include_fine_context: bool = True,
    include_parity_check: bool = False,
    include_pairs: bool = True,
    seed: int = 20261202,
    nac_spec: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Compare matched-ladder prequential CSG vs CFG codelength across all ordered city pairs."""
    return _compare_prequential_csg_vs_cfg_impl(
        ask,
        graphs,
        level=level,
        max_leaf_size=max_leaf_size,
        laplace_alpha=laplace_alpha,
        alpha_ctx=alpha_ctx,
        include_fine_context=include_fine_context,
        include_parity_check=include_parity_check,
        include_pairs=include_pairs,
        seed=seed,
        nac_spec=nac_spec,
        nac_labels=nac_labels,
        regions=regions,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _evaluate_nested_cfg_csg_poset_impl(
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
    strict_pairs_3axis: Sequence[Any] | None = None,
    majority_pairs_3axis: Sequence[Any] | None = None,
    poset_3axis: Mapping[str, Any] | None = None,
    ledger: Mapping[str, Any] | None = None,
    seed: int = 20261202,
    n_permutations: int = 500,
    l2_lambda: float = 1.0,
    n_cv_folds: int = 5,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
    nac_labels: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "seed": int(seed),
        "n_permutations": int(n_permutations),
        "l2_lambda": float(l2_lambda),
        "n_cv_folds": int(n_cv_folds),
        "purpose_mode": str(purpose_mode),
    }
    if cities is not None:
        payload["cities"] = _plain_deep(list(cities))
    if feature_matrix is not None:
        payload["feature_matrix"] = _plain_deep(feature_matrix)
    if city_ids is not None:
        payload["city_ids"] = [str(c) for c in city_ids]
    if regions is not None:
        payload["regions"] = [str(r) for r in regions]
    if tiers is not None:
        payload["tiers"] = _plain_deep(list(tiers))
    if confounds is not None:
        payload["confounds"] = _plain_deep(confounds)
    if feature_names is not None:
        payload["feature_names"] = [str(f) for f in feature_names]
    if feature_families is not None:
        payload["feature_families"] = [int(f) for f in feature_families]
    if strict_pairs is not None:
        payload["strict_pairs"] = _plain_deep(list(strict_pairs))
    if majority_pairs is not None:
        payload["majority_pairs"] = _plain_deep(list(majority_pairs))
    if strict_pairs_3axis is not None:
        payload["strict_pairs_3axis"] = _plain_deep(list(strict_pairs_3axis))
    if majority_pairs_3axis is not None:
        payload["majority_pairs_3axis"] = _plain_deep(list(majority_pairs_3axis))
    if poset_3axis is not None:
        payload["poset_3axis"] = _plain_deep(poset_3axis)
    if ledger is not None:
        payload["ledger"] = _plain_deep(ledger)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    if nac_labels is not None:
        payload["nac_labels"] = [str(x) for x in nac_labels]
    return caller("evaluate_nested_cfg_csg_poset", **payload)


def evaluate_nested_cfg_csg_poset(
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
    strict_pairs_3axis: Sequence[Any] | None = None,
    majority_pairs_3axis: Sequence[Any] | None = None,
    poset_3axis: Mapping[str, Any] | None = None,
    ledger: Mapping[str, Any] | None = None,
    seed: int = 20261202,
    n_permutations: int = 500,
    l2_lambda: float = 1.0,
    n_cv_folds: int = 5,
    purpose_mode: str = "DiagnosticResilienceAudit",
    attributes: Sequence[str] | None = None,
    nac_labels: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Run nested 5-model LOCO/5-Fold/LOSRO poset benchmarks and exact 64/8 Shapley on 4-axis & 3-axis posets."""
    return _evaluate_nested_cfg_csg_poset_impl(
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
        strict_pairs_3axis=strict_pairs_3axis,
        majority_pairs_3axis=majority_pairs_3axis,
        poset_3axis=poset_3axis,
        ledger=ledger,
        seed=seed,
        n_permutations=n_permutations,
        l2_lambda=l2_lambda,
        n_cv_folds=n_cv_folds,
        purpose_mode=purpose_mode,
        attributes=attributes,
        nac_labels=nac_labels,
    )


def _run_four_way_constructive_ablation_impl(
    caller,
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    alpha_ctx: float = 2.0,
    seed: int = 101,
    n_samples: int = 12,
    target_nodes: int = 0,
    verify_tier1_parity: bool = False,
    nac_spec: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "graph": _plain_deep(graph),
        "level": int(level),
        "max_leaf_size": int(max_leaf_size),
        "alpha_ctx": float(alpha_ctx),
        "seed": int(seed),
        "n_samples": int(n_samples),
        "target_nodes": int(target_nodes),
        "verify_tier1_parity": bool(verify_tier1_parity),
        "purpose_mode": str(purpose_mode),
    }
    if nac_spec is not None:
        payload["nac_spec"] = _plain_deep(nac_spec)
    if nac_labels is not None:
        payload["nac_labels"] = [str(x) for x in nac_labels]
    if regions is not None:
        payload["regions"] = [str(r) for r in regions]
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("run_four_way_constructive_ablation", **payload)


def run_four_way_constructive_ablation(
    graph: Mapping[str, Any],
    *,
    level: int = 1,
    max_leaf_size: int = 5,
    alpha_ctx: float = 2.0,
    seed: int = 101,
    n_samples: int = 12,
    target_nodes: int = 0,
    verify_tier1_parity: bool = False,
    nac_spec: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    regions: Sequence[str] | None = None,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Run matched-seed 4-way constructive ablation (bridge_ablated, cfg_baseline, cfg_constructive, csg_dpo_nac_constructive)."""
    return _run_four_way_constructive_ablation_impl(
        ask,
        graph,
        level=level,
        max_leaf_size=max_leaf_size,
        alpha_ctx=alpha_ctx,
        seed=seed,
        n_samples=n_samples,
        target_nodes=target_nodes,
        verify_tier1_parity=verify_tier1_parity,
        nac_spec=nac_spec,
        nac_labels=nac_labels,
        regions=regions,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _audit_csg_firewall_impl(
    caller,
    *,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
    graph: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    nac_spec: Mapping[str, Any] | None = None,
    regions: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "full_suite": bool(full_suite),
    }
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    if graph is not None:
        payload["graph"] = _plain_deep(graph)
    if nac_labels is not None:
        payload["nac_labels"] = [str(x) for x in nac_labels]
    if nac_spec is not None:
        payload["nac_spec"] = _plain_deep(nac_spec)
    if regions is not None:
        payload["regions"] = [str(r) for r in regions]
    return caller("audit_csg_firewall", **payload)


def audit_csg_firewall(
    *,
    purpose_mode: str = "PreventiveUrbanDesign",
    attributes: Sequence[str] | None = None,
    graph: Mapping[str, Any] | None = None,
    nac_labels: Sequence[str] | None = None,
    nac_spec: Mapping[str, Any] | None = None,
    regions: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    """Audit the hardened Section 3.6 Care-Ethics & UNSD Pacific Separation Firewall."""
    return _audit_csg_firewall_impl(
        ask,
        purpose_mode=purpose_mode,
        attributes=attributes,
        graph=graph,
        nac_labels=nac_labels,
        nac_spec=nac_spec,
        regions=regions,
        full_suite=full_suite,
    )
