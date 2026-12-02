"""Multi-Scale Global Value Circulation API (ADR 0200).

Drives the pure C++20 compiled engine (`api/cpp/engines/value-circulation/main.cpp`
wrapping `api/cpp/science/value_circulation.hpp`, which composes `klimax::cycles`,
`klimax::fock`, `klimax::rg`, `klimax::manifold`, `klimax::psr`, `physis::quantum`,
`ploke::opalg`, `kinesis::braids`, `morphe::algebra`, `ploke::topalg`, and
`ploke::multilayer`) through `science.engines.Engine`.

Exposes eight validated JSON operations (single-shot and persistent `--serve` sessions):
  1. `decompose_circulation_graph`         : Helmholtz-Hodge split, Stokes curl, Schnakenberg, Fock bundles
  2. `renormalize_circulation_scales`      : Laplacian RG, empirical beta flow, fixed points, DPI loss
  3. `evolve_manifold_value_flow`          : Riemannian relational equilibration, curvature barrier, anisotropy
  4. `encode_open_quantum_phase`           : Lindblad density-matrix evolution, von Neumann entropy, Petermann K_P
  5. `analyze_value_braids_and_topology`   : Artin braids, Dynnikov entropy, Jones-Wenzl TL, Rips, Conley-Morse
  6. `detect_circulation_phase_transitions`: Two-axis attractor vs circulation-structure phase transition audit
  7. `compute_gis_corridor_field_summary`  : Geodesic corridor divergence, curl density, crossings, Moran's I
  8. `audit_circulation_firewall`          : Neutrality Declaration Sections 3.5 and 3.6 Care-Ethics firewall
"""

from __future__ import annotations

import json
import subprocess
import threading
from contextlib import contextmanager
from typing import Any, Iterator, Mapping, Sequence

from .engines import ROOT, Engine, EngineError, clean  # noqa: F401

ENGINE = Engine(
    "api/value-circulation",
    source=ROOT / "api" / "cpp" / "engines" / "value-circulation" / "main.cpp",
    env="NOETARIUM_VALUE_CIRCULATION_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/value-circulation` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def _ensure_built() -> None:
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/value-circulation could not be built")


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
    """Send one JSON request to `api/value-circulation`."""
    _ensure_built()
    op, payload = _normalize_request(op_or_request, kwargs)
    return ENGINE.ask(op, timeout=timeout, **payload)


class ValueCirculationSession:
    """Persistent `--serve` session against one long-lived `api/value-circulation` process."""

    def __init__(self, timeout: float = 600.0) -> None:
        self._timeout = float(timeout)
        self._proc: subprocess.Popen[bytes] | None = None
        self._next_id = 1
        self._lock = threading.Lock()

    def __enter__(self) -> "ValueCirculationSession":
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
                raise EngineError("value-circulation session is closed or terminated")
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
                raise EngineError(f"value-circulation session I/O failed: {error}") from error
            finally:
                watchdog.cancel()
        if not line:
            raise EngineError("value-circulation session returned empty response")
        try:
            answer = json.loads(line.decode("utf-8", errors="replace"))
        except ValueError as error:
            raise EngineError(f"invalid JSON from value-circulation: {error}") from error
        if not answer.get("ok"):
            raise EngineError(str(answer.get("error", "value-circulation request failed")))
        return answer["result"]

    def decompose_circulation_graph(self, n_vertices: int, edges: Sequence[Mapping[str, Any]], **kwargs: Any) -> dict[str, Any]:
        return _decompose_circulation_graph_impl(self.ask, n_vertices, edges, **kwargs)

    def renormalize_circulation_scales(self, **kwargs: Any) -> dict[str, Any]:
        return _renormalize_circulation_scales_impl(self.ask, **kwargs)

    def evolve_manifold_value_flow(self, agents: Sequence[Mapping[str, Any]], **kwargs: Any) -> dict[str, Any]:
        return _evolve_manifold_value_flow_impl(self.ask, agents, **kwargs)

    def encode_open_quantum_phase(self, **kwargs: Any) -> dict[str, Any]:
        return _encode_open_quantum_phase_impl(self.ask, **kwargs)

    def analyze_value_braids_and_topology(self, **kwargs: Any) -> dict[str, Any]:
        return _analyze_value_braids_and_topology_impl(self.ask, **kwargs)

    def detect_circulation_phase_transitions(self, channels: Sequence[Sequence[float]], **kwargs: Any) -> dict[str, Any]:
        return _detect_circulation_phase_transitions_impl(self.ask, channels, **kwargs)

    def compute_gis_corridor_field_summary(
        self,
        nodes: Sequence[Mapping[str, Any]],
        corridors: Sequence[Mapping[str, Any]],
        **kwargs: Any,
    ) -> dict[str, Any]:
        return _compute_gis_corridor_field_summary_impl(self.ask, nodes, corridors, **kwargs)

    def audit_circulation_firewall(self, **kwargs: Any) -> dict[str, Any]:
        return _audit_circulation_firewall_impl(self.ask, **kwargs)


@contextmanager
def session(timeout: float = 600.0) -> Iterator[ValueCirculationSession]:
    """Open a persistent `--serve` session to `api/value-circulation`."""
    sess = ValueCirculationSession(timeout=timeout)
    with sess:
        yield sess


# ============================================================================
# Shared Operation Payload Builders & Module-Level Typed Wrappers
# ============================================================================

def _decompose_circulation_graph_impl(
    caller,
    n_vertices: int,
    edges: Sequence[Mapping[str, Any]],
    *,
    two_cells: Sequence[Any] | None = None,
    transition_rates: Sequence[Sequence[float]] | None = None,
    register_bundles: Mapping[str, Any] | None = None,
    snowball_threshold: float = 1e-9,
    target_gain_threshold: float = 0.95,
    target_circulation_threshold: float = 0.0,
    purpose_mode: str = "GlobalPublicGoodsDiagnostic",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "n_vertices": int(n_vertices),
        "edges": _plain_deep(edges),
        "snowball_threshold": float(snowball_threshold),
        "target_gain_threshold": float(target_gain_threshold),
        "target_circulation_threshold": float(target_circulation_threshold),
        "purpose_mode": str(purpose_mode),
    }
    if two_cells is not None:
        payload["two_cells"] = _plain_deep(two_cells)
    if transition_rates is not None:
        payload["transition_rates"] = _plain_deep(transition_rates)
    if register_bundles is not None:
        payload["register_bundles"] = _plain_deep(register_bundles)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("decompose_circulation_graph", **payload)


def decompose_circulation_graph(
    n_vertices: int,
    edges: Sequence[Mapping[str, Any]],
    *,
    two_cells: Sequence[Any] | None = None,
    transition_rates: Sequence[Sequence[float]] | None = None,
    register_bundles: Mapping[str, Any] | None = None,
    snowball_threshold: float = 1e-9,
    target_gain_threshold: float = 0.95,
    target_circulation_threshold: float = 0.0,
    purpose_mode: str = "GlobalPublicGoodsDiagnostic",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    """Run Helmholtz-Hodge decomposition, Stokes curl, Schnakenberg affinity, and Fock bundle accounting."""
    return _decompose_circulation_graph_impl(
        ask,
        n_vertices,
        edges,
        two_cells=two_cells,
        transition_rates=transition_rates,
        register_bundles=register_bundles,
        snowball_threshold=snowball_threshold,
        target_gain_threshold=target_gain_threshold,
        target_circulation_threshold=target_circulation_threshold,
        purpose_mode=purpose_mode,
        attributes=attributes,
    )


def _renormalize_circulation_scales_impl(
    caller,
    *,
    adjacency: Sequence[Sequence[float]] | None = None,
    tau_grid: Sequence[float] | None = None,
    cluster_quantile: float = 0.5,
    target_supernodes: int = 0,
    scales: Sequence[float] | None = None,
    couplings_by_scale: Sequence[Sequence[float]] | None = None,
    marginal_tol: float = 0.05,
    micro_prob: Sequence[float] | None = None,
    nested_partitions: Sequence[Sequence[int]] | None = None,
    wilson_fisher: Mapping[str, Any] | None = None,
    purpose_mode: str = "GlobalPublicGoodsDiagnostic",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "cluster_quantile": float(cluster_quantile),
        "target_supernodes": int(target_supernodes),
        "marginal_tol": float(marginal_tol),
        "purpose_mode": str(purpose_mode),
    }
    if adjacency is not None:
        payload["adjacency"] = _plain_deep(adjacency)
    if tau_grid is not None:
        payload["tau_grid"] = _plain_deep(tau_grid)
    if scales is not None:
        payload["scales"] = _plain_deep(scales)
    if couplings_by_scale is not None:
        payload["couplings_by_scale"] = _plain_deep(couplings_by_scale)
    if micro_prob is not None:
        payload["micro_prob"] = _plain_deep(micro_prob)
    if nested_partitions is not None:
        payload["nested_partitions"] = _plain_deep(nested_partitions)
    if wilson_fisher is not None:
        payload["wilson_fisher"] = _plain_deep(wilson_fisher)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("renormalize_circulation_scales", **payload)


def renormalize_circulation_scales(**kwargs: Any) -> dict[str, Any]:
    """Run multi-scale Laplacian RG, empirical beta-flow, fixed points, and DPI coarse-graining."""
    return _renormalize_circulation_scales_impl(ask, **kwargs)


def _evolve_manifold_value_flow_impl(
    caller,
    agents: Sequence[Mapping[str, Any]],
    *,
    manifold_type: str = "fisher_simplex",
    dim: int = 0,
    dt: float = 0.04,
    steps: int = 250,
    intra_community_coupling: float = 1.0,
    inter_community_coupling: float = 0.35,
    rotational_curl: float = 0.15,
    weight_plasticity: float = 0.12,
    power_reinforcement: float = 0.20,
    noise_sigma: float = 0.0,
    seed: int = 20261202,
    agent_weights: Sequence[float] | None = None,
    return_trajectories: bool = False,
    purpose_mode: str = "EcologicalCareBalanceAccounting",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "agents": _plain_deep(agents),
        "manifold_type": str(manifold_type),
        "dim": int(dim),
        "dt": float(dt),
        "steps": int(steps),
        "intra_community_coupling": float(intra_community_coupling),
        "inter_community_coupling": float(inter_community_coupling),
        "rotational_curl": float(rotational_curl),
        "weight_plasticity": float(weight_plasticity),
        "power_reinforcement": float(power_reinforcement),
        "noise_sigma": float(noise_sigma),
        "seed": int(seed),
        "return_trajectories": bool(return_trajectories),
        "purpose_mode": str(purpose_mode),
    }
    if agent_weights is not None:
        payload["agent_weights"] = _plain_deep(agent_weights)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("evolve_manifold_value_flow", **payload)


def evolve_manifold_value_flow(
    agents: Sequence[Mapping[str, Any]], **kwargs: Any
) -> dict[str, Any]:
    """Simulate Riemannian value-manifold flow over coupled heterogeneous registers."""
    return _evolve_manifold_value_flow_impl(ask, agents, **kwargs)


def _encode_open_quantum_phase_impl(
    caller,
    *,
    hamiltonian_real: Sequence[Sequence[float]] | None = None,
    hamiltonian_imag: Sequence[Sequence[float]] | None = None,
    register_amplitudes: Sequence[float] | None = None,
    register_phases: Sequence[float] | None = None,
    register_energies: Sequence[float] | None = None,
    coupling_matrix: Sequence[Sequence[float]] | None = None,
    coupling_phases: Sequence[Sequence[float]] | None = None,
    default_coupling: float = 0.0,
    initial_rho_real: Sequence[Sequence[float]] | None = None,
    initial_rho_imag: Sequence[Sequence[float]] | None = None,
    initial_state_amplitudes: Sequence[float] | None = None,
    initial_state_phases: Sequence[float] | None = None,
    jumps: Sequence[Any] | None = None,
    dephasing_rates: Sequence[float] | None = None,
    dissipation_edges: Sequence[Mapping[str, Any]] | None = None,
    times: Sequence[float] | None = None,
    holonomy_transfer_edges: Sequence[Any] | None = None,
    cycle_period: float = 1.0,
    purpose_mode: str = "GlobalPublicGoodsDiagnostic",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "default_coupling": float(default_coupling),
        "cycle_period": float(cycle_period),
        "purpose_mode": str(purpose_mode),
    }
    opt_fields = {
        "hamiltonian_real": hamiltonian_real,
        "hamiltonian_imag": hamiltonian_imag,
        "register_amplitudes": register_amplitudes,
        "register_phases": register_phases,
        "register_energies": register_energies,
        "coupling_matrix": coupling_matrix,
        "coupling_phases": coupling_phases,
        "initial_rho_real": initial_rho_real,
        "initial_rho_imag": initial_rho_imag,
        "initial_state_amplitudes": initial_state_amplitudes,
        "initial_state_phases": initial_state_phases,
        "jumps": jumps,
        "dephasing_rates": dephasing_rates,
        "dissipation_edges": dissipation_edges,
        "times": times,
        "holonomy_transfer_edges": holonomy_transfer_edges,
    }
    for k, v in opt_fields.items():
        if v is not None:
            payload[k] = _plain_deep(v)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("encode_open_quantum_phase", **payload)


def encode_open_quantum_phase(**kwargs: Any) -> dict[str, Any]:
    """Evolve open-quantum Lindblad density matrix and compute Pancharatnam/Petermann holonomy."""
    return _encode_open_quantum_phase_impl(ask, **kwargs)


def _analyze_value_braids_and_topology_impl(
    caller,
    *,
    braid_word: Mapping[str, Any] | None = None,
    compare_braid_word: Mapping[str, Any] | None = None,
    trajectories: Mapping[str, Any] | None = None,
    jones_level_k: int = 5,
    point_cloud: Sequence[Sequence[float]] | None = None,
    comparison_cloud: Sequence[Sequence[float]] | None = None,
    max_radius: float = 0.0,
    max_dim: int = 2,
    transition_matrix: Sequence[Sequence[float]] | None = None,
    transition_threshold: float = 0.0,
    cell_adjacency: Sequence[Sequence[int]] | None = None,
    purpose_mode: str = "MultipolarResilienceAudit",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "jones_level_k": int(jones_level_k),
        "max_radius": float(max_radius),
        "max_dim": int(max_dim),
        "transition_threshold": float(transition_threshold),
        "purpose_mode": str(purpose_mode),
    }
    opt_fields = {
        "braid_word": braid_word,
        "compare_braid_word": compare_braid_word,
        "trajectories": trajectories,
        "point_cloud": point_cloud,
        "comparison_cloud": comparison_cloud,
        "transition_matrix": transition_matrix,
        "cell_adjacency": cell_adjacency,
    }
    for k, v in opt_fields.items():
        if v is not None:
            payload[k] = _plain_deep(v)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("analyze_value_braids_and_topology", **payload)


def analyze_value_braids_and_topology(**kwargs: Any) -> dict[str, Any]:
    """Analyze Artin braid topology, unitary Jones-Wenzl TL invariants, Rips persistence, and Conley-Morse posets."""
    return _analyze_value_braids_and_topology_impl(ask, **kwargs)


def _detect_circulation_phase_transitions_impl(
    caller,
    channels: Sequence[Sequence[float]],
    *,
    window: int | None = None,
    n_surrogates: int = 19,
    seed: int = 20261202,
    fit_end: int | None = None,
    robust_mad: bool = False,
    n_vertices: int | None = None,
    early_edges: Sequence[Mapping[str, Any]] | None = None,
    late_edges: Sequence[Mapping[str, Any]] | None = None,
    early_braid: Mapping[str, Any] | None = None,
    late_braid: Mapping[str, Any] | None = None,
    early_cloud: Sequence[Sequence[float]] | None = None,
    late_cloud: Sequence[Sequence[float]] | None = None,
    early_dephasing_rate: float | None = None,
    late_dephasing_rate: float | None = None,
    quantum_probe_time: float = 1.0,
    rg_scales: Sequence[float] | None = None,
    rg_couplings_by_scale: Sequence[Sequence[float]] | None = None,
    purpose_mode: str = "PreventiveCorridorStabilization",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "channels": _plain_deep(channels),
        "n_surrogates": int(n_surrogates),
        "seed": int(seed),
        "robust_mad": bool(robust_mad),
        "quantum_probe_time": float(quantum_probe_time),
        "purpose_mode": str(purpose_mode),
    }
    if window is not None:
        payload["window"] = int(window)
    if fit_end is not None:
        payload["fit_end"] = int(fit_end)
    if n_vertices is not None:
        payload["n_vertices"] = int(n_vertices)
    opt_fields = {
        "early_edges": early_edges,
        "late_edges": late_edges,
        "early_braid": early_braid,
        "late_braid": late_braid,
        "early_cloud": early_cloud,
        "late_cloud": late_cloud,
        "early_dephasing_rate": early_dephasing_rate,
        "late_dephasing_rate": late_dephasing_rate,
        "rg_scales": rg_scales,
        "rg_couplings_by_scale": rg_couplings_by_scale,
    }
    for k, v in opt_fields.items():
        if v is not None:
            payload[k] = _plain_deep(v)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("detect_circulation_phase_transitions", **payload)


def detect_circulation_phase_transitions(
    channels: Sequence[Sequence[float]], **kwargs: Any
) -> dict[str, Any]:
    """Run two-axis attractor vs circulation-structure phase-transition diagnostic with IAAFT nulls."""
    return _detect_circulation_phase_transitions_impl(ask, channels, **kwargs)


def _compute_gis_corridor_field_summary_impl(
    caller,
    nodes: Sequence[Mapping[str, Any]],
    corridors: Sequence[Mapping[str, Any]],
    *,
    two_cells: Sequence[Sequence[int]] | None = None,
    k_nearest: int = 4,
    idw_power: float = 1.0,
    purpose_mode: str = "GlobalPublicGoodsDiagnostic",
    attributes: Sequence[str] | None = None,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "nodes": _plain_deep(nodes),
        "corridors": _plain_deep(corridors),
        "k_nearest": int(k_nearest),
        "idw_power": float(idw_power),
        "purpose_mode": str(purpose_mode),
    }
    if two_cells is not None:
        payload["two_cells"] = _plain_deep(two_cells)
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    return caller("compute_gis_corridor_field_summary", **payload)


def compute_gis_corridor_field_summary(
    nodes: Sequence[Mapping[str, Any]],
    corridors: Sequence[Mapping[str, Any]],
    **kwargs: Any,
) -> dict[str, Any]:
    """Compute geospatial flow divergence, curl density, crossings, and Moran's I for GIS plates."""
    return _compute_gis_corridor_field_summary_impl(ask, nodes, corridors, **kwargs)


def _audit_circulation_firewall_impl(
    caller,
    *,
    purpose_mode: str = "GlobalPublicGoodsDiagnostic",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "full_suite": bool(full_suite),
    }
    if attributes is not None:
        payload["attributes"] = [str(a) for a in attributes]
    if sdg_regions is not None:
        payload["sdg_regions"] = [str(r) for r in sdg_regions]
    return caller("audit_circulation_firewall", **payload)


def audit_circulation_firewall(
    *,
    purpose_mode: str = "GlobalPublicGoodsDiagnostic",
    attributes: Sequence[str] | None = None,
    sdg_regions: Sequence[str] | None = None,
    full_suite: bool = False,
) -> dict[str, Any]:
    """Audit Neutrality Declaration Sections 3.5 and 3.6 PurposeMode, attributes, and UNSD regions."""
    return _audit_circulation_firewall_impl(
        ask,
        purpose_mode=purpose_mode,
        attributes=attributes,
        sdg_regions=sdg_regions,
        full_suite=full_suite,
    )
