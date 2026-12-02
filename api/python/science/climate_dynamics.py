"""Climate-Geometry-Chemistry-Memory-Renormalization, Weather Predictability,
Snowball-Cycle Holonomy, Tipping Cascades, Rate-Induced Tipping, Optimal
Fingerprinting Attribution & Adaptation Resilience (Wave 2, ADR 0195; Wave 3, ADR 0197).

Drives the pure C++20 compiled engine (`api/cpp/engines/climate-dynamics/main.cpp`
wrapping `api/cpp/science/climate_dynamics.hpp`) through `science.engines.Engine`.

Exposes all 18 compiled operations across `klimax::{memory,cycles}` and all nine
Wave 2-3 `domains/climate` modules (`landscape`, `geochem_sphere`, `memory_lag`,
`renormalization`, `predictability`, `cascades`, `rtipping`, `attribution`,
`adaptation`):
  1. `solve_dde_memory`                    - Multi-lag DDE + multi-exponential Volterra lifting
  2. `extract_mori_zwanzig_kernel`         - Exact linear MZ projection + empirical Volterra GLE
  3. `reconstruct_climate_potential`       - Radiative-chemical EBM potential + empirical KDE quasi-potential
  4. `compute_thermodynamic_metric`        - 4D chemistry-warped Ruppeiner metric, Ricci, curvature R & geodesic
  5. `analyze_tipping_and_basins`          - Saddle-node/Hopf continuation, Menck basin stability & EWS/flickering
  6. `simulate_spherical_geochem_climate`  - ROS2 stiff atmospheric kinetics + IMEX spherical coupled PDE
  7. `analyze_spherical_turing_patterns`   - Spherical-harmonic Turing dispersion, R_crit & curvature shift
  8. `simulate_multiscale_climate_memory`  - 4-timescale Geoffroy + Joos + cryosphere ECS/TCR/RWF/ZEC
  9. `analyze_climate_masking_and_dde`     - ENSO/permafrost DDE + Mori-Zwanzig + criticality masking
 10. `analyze_field_spatial_rg`            - cos(phi) 2D block-spin spatial RG, DPI & teleconnection LRG
 11. `analyze_spectral_climate_rg`         - One-loop momentum-shell spectral RG & Wilson-Fisher cross-check
 12. `evaluate_predictability_and_subgrid` - CRPS, Murphy Brier, Lorenz T_pred, L96 Lyapunov/BV, FFT cascade & closure
 13. `detect_snowball_cycles`              - Helmholtz-Hodge circulation, non-Hermitian holonomy, Schnakenberg & early cut
 14. `analyze_trajectory_snowball`         - Multivariate Levy area, recurrent loops, surrogate null & T_crit lead time
 15. `analyze_tipping_cascades`            - Earth-system/custom domino thresholds, RK4 cascade & live snowball loops
 16. `analyze_rate_induced_tipping`        - R-tipping critical ramp rate r_crit, pullback lag & safety margin (4 models)
 17. `attribute_climate_fingerprint`       - Ledoit-Wolf/Ribes covariance, GLS/Allen-Stott TLS attribution & AR(1) ToE
 18. `evaluate_adaptation_resilience`      - Adaptation-lag ratio, depletion ratchet, sweep & s3.6-guarded territory rank
"""

from __future__ import annotations

import json
import subprocess
import threading
from contextlib import contextmanager
from typing import Any, Iterator, Mapping, Sequence

from .engines import ROOT, Engine, EngineError, clean  # noqa: F401

ENGINE = Engine(
    "api/climate-dynamics",
    source=ROOT / "api" / "cpp" / "engines" / "climate-dynamics" / "main.cpp",
    env="NOETARIUM_CLIMATE_DYNAMICS_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/climate-dynamics` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def _ensure_built() -> None:
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/climate-dynamics could not be built")


def _to_plain(x: Any) -> Any:
    return x.tolist() if hasattr(x, "tolist") else x


def _plain_deep(x: Any) -> Any:
    if hasattr(x, "tolist"):
        return x.tolist()
    if isinstance(x, Mapping):
        return {str(k): _plain_deep(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [_plain_deep(v) for v in x]
    return x


def _normalize_request(op_or_request: str | Mapping[str, Any], kwargs: Mapping[str, Any]) -> tuple[str, dict[str, Any]]:
    if isinstance(op_or_request, Mapping):
        req = dict(op_or_request)
        req.update(kwargs)
        op = req.pop("op", None)
        if not isinstance(op, str) or not op:
            raise EngineError("request mapping must contain a non-empty string 'op'")
        return op, req
    return str(op_or_request), dict(kwargs)


def ask(op_or_request: str | Mapping[str, Any], timeout: float = 600.0, **kwargs: Any) -> dict[str, Any]:
    """Send one JSON request (`ask('op', ...)` or `ask({'op': ...})`) to `api/climate-dynamics`."""
    _ensure_built()
    op, payload = _normalize_request(op_or_request, kwargs)
    return ENGINE.ask(op, timeout=timeout, **payload)


class ClimateDynamicsSession:
    """Persistent `--serve` session against one long-lived `api/climate-dynamics` process."""

    def __init__(self, timeout: float = 600.0) -> None:
        self._timeout = float(timeout)
        self._proc: subprocess.Popen[bytes] | None = None
        self._next_id = 1
        self._lock = threading.Lock()

    def __enter__(self) -> "ClimateDynamicsSession":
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

    def ask(self, op_or_request: str | Mapping[str, Any], timeout: float | None = None, **kwargs: Any) -> dict[str, Any]:
        """Send one line-delimited JSON request over the persistent `--serve` stream."""
        op, payload = _normalize_request(op_or_request, kwargs)
        wait_s = self._timeout if timeout is None else float(timeout)
        with self._lock:
            if self._proc is None or self._proc.poll() is not None:
                raise EngineError("climate-dynamics session is closed or terminated")
            assert self._proc.stdin is not None and self._proc.stdout is not None
            req_id = self._next_id
            self._next_id += 1
            wire = json.dumps(clean({"id": req_id, "op": op, **payload}), allow_nan=False).encode("utf-8")
            watchdog = threading.Timer(wait_s, self._proc.kill)
            watchdog.start()
            try:
                self._proc.stdin.write(wire.replace(b"\n", b" ") + b"\n")
                self._proc.stdin.flush()
                line = self._proc.stdout.readline()
            except OSError as error:
                raise EngineError(f"climate-dynamics session I/O failed: {error}") from error
            finally:
                watchdog.cancel()
            if not line.strip():
                err = ""
                if self._proc.stderr is not None:
                    try:
                        err = self._proc.stderr.read().decode("utf-8", errors="replace").strip()[-400:]
                    except OSError:
                        err = ""
                raise EngineError(err or "climate-dynamics session gave no answer")
            try:
                answer = json.loads(line.decode("utf-8", errors="replace"))
            except ValueError as error:
                raise EngineError(line.decode("utf-8", errors="replace").strip()[-400:]) from error
            if answer.get("id") != req_id:
                raise EngineError(f"climate-dynamics session id mismatch: expected {req_id}, got {answer.get('id')}")
            if not answer.get("ok"):
                raise EngineError(str(answer.get("error", "the engine failed")))
            return answer["result"]

    # Convenience typed methods mirrored on the persistent session
    def solve_dde_memory(self, **kwargs: Any) -> dict[str, Any]:
        return solve_dde_memory(_caller=self.ask, **kwargs)

    def extract_mori_zwanzig_kernel(self, **kwargs: Any) -> dict[str, Any]:
        return extract_mori_zwanzig_kernel(_caller=self.ask, **kwargs)

    def reconstruct_climate_potential(self, **kwargs: Any) -> dict[str, Any]:
        return reconstruct_climate_potential(_caller=self.ask, **kwargs)

    def compute_thermodynamic_metric(self, **kwargs: Any) -> dict[str, Any]:
        return compute_thermodynamic_metric(_caller=self.ask, **kwargs)

    def analyze_tipping_and_basins(self, **kwargs: Any) -> dict[str, Any]:
        return analyze_tipping_and_basins(_caller=self.ask, **kwargs)

    def simulate_spherical_geochem_climate(self, **kwargs: Any) -> dict[str, Any]:
        return simulate_spherical_geochem_climate(_caller=self.ask, **kwargs)

    def analyze_spherical_turing_patterns(self, **kwargs: Any) -> dict[str, Any]:
        return analyze_spherical_turing_patterns(_caller=self.ask, **kwargs)

    def simulate_multiscale_climate_memory(self, **kwargs: Any) -> dict[str, Any]:
        return simulate_multiscale_climate_memory(_caller=self.ask, **kwargs)

    def analyze_climate_masking_and_dde(self, **kwargs: Any) -> dict[str, Any]:
        return analyze_climate_masking_and_dde(_caller=self.ask, **kwargs)

    def analyze_field_spatial_rg(self, **kwargs: Any) -> dict[str, Any]:
        return analyze_field_spatial_rg(_caller=self.ask, **kwargs)

    def analyze_spectral_climate_rg(self, **kwargs: Any) -> dict[str, Any]:
        return analyze_spectral_climate_rg(_caller=self.ask, **kwargs)

    def evaluate_predictability_and_subgrid(self, **kwargs: Any) -> dict[str, Any]:
        return evaluate_predictability_and_subgrid(_caller=self.ask, **kwargs)

    def detect_snowball_cycles(self, **kwargs: Any) -> dict[str, Any]:
        return detect_snowball_cycles(_caller=self.ask, **kwargs)

    def analyze_trajectory_snowball(self, *args: Any, **kwargs: Any) -> dict[str, Any]:
        return analyze_trajectory_snowball(*args, _caller=self.ask, **kwargs)

    def analyze_tipping_cascades(self, **kwargs: Any) -> dict[str, Any]:
        return analyze_tipping_cascades(_caller=self.ask, **kwargs)

    def analyze_rate_induced_tipping(self, **kwargs: Any) -> dict[str, Any]:
        return analyze_rate_induced_tipping(_caller=self.ask, **kwargs)

    def attribute_climate_fingerprint(self, **kwargs: Any) -> dict[str, Any]:
        return attribute_climate_fingerprint(_caller=self.ask, **kwargs)

    def evaluate_adaptation_resilience(self, **kwargs: Any) -> dict[str, Any]:
        return evaluate_adaptation_resilience(_caller=self.ask, **kwargs)


@contextmanager
def session(timeout: float = 600.0) -> Iterator[ClimateDynamicsSession]:
    """Context manager opening one persistent `--serve` engine session."""
    sess = ClimateDynamicsSession(timeout=timeout)
    with sess:
        yield sess


# ============================================================================
# 1. solve_dde_memory (klimax::memory)
# ============================================================================

def solve_dde_memory(
    *,
    mode: str = "dde",
    model: str = "scalar_delay",
    t0: float = 0.0,
    t1: float = 10.0,
    dt: float = 0.02,
    delays: Sequence[float] | None = None,
    initial_history: Sequence[float] | None = None,
    a: float = 0.0,
    b: float = 1.0,
    b_coeffs: Sequence[float] | None = None,
    c: float = 0.0,
    forcing: float = 0.0,
    A: Sequence[Sequence[float]] | None = None,
    B_matrices: Sequence[Sequence[Sequence[float]]] | None = None,
    constant_forcing: Sequence[float] | None = None,
    beta: float = 0.2,
    gamma: float = 0.1,
    n: float = 10.0,
    modes: Sequence[Mapping[str, float]] | None = None,
    x0: Sequence[float] | None = None,
    decay_rate: float = 1.0,
    forcing_const: float = 0.0,
    forcing_amp: float = 0.0,
    forcing_freq: float = 0.0,
    g_scale: float = 1.0,
    compare_direct_trapezoidal: bool = False,
    max_picard_iters: int = 8,
    picard_tol: float = 1e-12,
    return_series: bool = True,
    _caller=None,
) -> dict[str, Any]:
    """Solve a multi-lag DDE (RK4 + C^1 cubic Hermite + Picard) or multi-exponential Volterra system."""
    payload: dict[str, Any] = {
        "mode": str(mode),
        "model": str(model),
        "t0": float(t0),
        "t1": float(t1),
        "dt": float(dt),
        "a": float(a),
        "b": float(b),
        "c": float(c),
        "forcing": float(forcing),
        "beta": float(beta),
        "gamma": float(gamma),
        "n": float(n),
        "decay_rate": float(decay_rate),
        "forcing_const": float(forcing_const),
        "forcing_amp": float(forcing_amp),
        "forcing_freq": float(forcing_freq),
        "g_scale": float(g_scale),
        "compare_direct_trapezoidal": bool(compare_direct_trapezoidal),
        "max_picard_iters": int(max_picard_iters),
        "picard_tol": float(picard_tol),
        "return_series": bool(return_series),
    }
    if delays is not None:
        payload["delays"] = _to_plain(delays)
    if initial_history is not None:
        payload["initial_history"] = _to_plain(initial_history)
    if b_coeffs is not None:
        payload["b_coeffs"] = _to_plain(b_coeffs)
    if A is not None:
        payload["A"] = _to_plain(A)
    if B_matrices is not None:
        payload["B_matrices"] = _to_plain(B_matrices)
    if constant_forcing is not None:
        payload["constant_forcing"] = _to_plain(constant_forcing)
    if modes is not None:
        payload["modes"] = [{"weight": float(m["weight"]), "tau": float(m["tau"])} for m in modes]
    if x0 is not None:
        payload["x0"] = _to_plain(x0)
    call = _caller or ask
    return call("solve_dde_memory", **payload)


# ============================================================================
# 2. extract_mori_zwanzig_kernel (klimax::memory)
# ============================================================================

def extract_mori_zwanzig_kernel(
    *,
    mode: str | None = None,
    A: Sequence[Sequence[float]] | None = None,
    B: Sequence[Sequence[float]] | None = None,
    C: Sequence[Sequence[float]] | None = None,
    D: Sequence[Sequence[float]] | None = None,
    tau_grid: Sequence[float] | None = None,
    x_series: Sequence[float] | None = None,
    forcing_u: Sequence[float] | None = None,
    dt: float = 0.01,
    max_lag: int = 40,
    tikhonov_lambda: float = 1e-3,
    smoothness_lambda: float = 5e-3,
    return_noise: bool = False,
    _caller=None,
) -> dict[str, Any]:
    """Extract exact linear Mori-Zwanzig memory kernel K(tau) or empirical Volterra GLE kernel."""
    payload: dict[str, Any] = {
        "dt": float(dt),
        "max_lag": int(max_lag),
        "tikhonov_lambda": float(tikhonov_lambda),
        "smoothness_lambda": float(smoothness_lambda),
        "return_noise": bool(return_noise),
    }
    if mode is not None:
        payload["mode"] = str(mode)
    if A is not None:
        payload["A"] = _to_plain(A)
    if B is not None:
        payload["B"] = _to_plain(B)
    if C is not None:
        payload["C"] = _to_plain(C)
    if D is not None:
        payload["D"] = _to_plain(D)
    if tau_grid is not None:
        payload["tau_grid"] = _to_plain(tau_grid)
    if x_series is not None:
        payload["x_series"] = _to_plain(x_series)
    if forcing_u is not None:
        payload["forcing_u"] = _to_plain(forcing_u)
    call = _caller or ask
    return call("extract_mori_zwanzig_kernel", **payload)


# ============================================================================
# 3. reconstruct_climate_potential (climate::landscape)
# ============================================================================

def reconstruct_climate_potential(
    *,
    mode: str | None = None,
    samples: Sequence[float] | None = None,
    bandwidth: float = 0.0,
    return_grids: bool = True,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Reconstruct radiative-chemical EBM potential V(T; dF_chem) or empirical KDE quasi-potential."""
    payload: dict[str, Any] = {k: _to_plain(v) for k, v in params.items()}
    payload["bandwidth"] = float(bandwidth)
    payload["return_grids"] = bool(return_grids)
    if mode is not None:
        payload["mode"] = str(mode)
    if samples is not None:
        payload["samples"] = _to_plain(samples)
    call = _caller or ask
    return call("reconstruct_climate_potential", **payload)


# ============================================================================
# 4. compute_thermodynamic_metric (climate::landscape)
# ============================================================================

def compute_thermodynamic_metric(
    state: Mapping[str, float] | None = None,
    *,
    target_state: Mapping[str, float] | None = None,
    return_christoffel: bool = False,
    return_geodesic_path: bool = True,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Compute 4D chemistry-warped Ruppeiner metric, Ricci tensor, scalar curvature R & geodesic distance."""
    payload: dict[str, Any] = {k: _to_plain(v) for k, v in params.items()}
    payload["return_christoffel"] = bool(return_christoffel)
    payload["return_geodesic_path"] = bool(return_geodesic_path)
    if state is not None:
        payload["state"] = {k: float(v) for k, v in state.items()}
    if target_state is not None:
        payload["target_state"] = {k: float(v) for k, v in target_state.items()}
    call = _caller or ask
    return call("compute_thermodynamic_metric", **payload)


# ============================================================================
# 5. analyze_tipping_and_basins (climate::landscape)
# ============================================================================

def analyze_tipping_and_basins(
    *,
    continuation: Mapping[str, Any] | None = None,
    hopf_2d: Mapping[str, Any] | None = None,
    basin_stability: Mapping[str, Any] | None = None,
    ews: Mapping[str, Any] | None = None,
    x_series: Sequence[float] | None = None,
    run_continuation: bool | None = None,
    run_hopf_2d: bool | None = None,
    run_basin_stability: bool | None = None,
    run_ews: bool | None = None,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Run 1D/2D bifurcation continuation, Menck basin stability, and rolling EWS/flickering diagnostics."""
    payload: dict[str, Any] = {k: _to_plain(v) for k, v in params.items()}
    if continuation is not None:
        payload["continuation"] = {k: _to_plain(v) for k, v in continuation.items()}
    if hopf_2d is not None:
        payload["hopf_2d"] = {k: _to_plain(v) for k, v in hopf_2d.items()}
    if basin_stability is not None:
        payload["basin_stability"] = {k: _to_plain(v) for k, v in basin_stability.items()}
    if ews is not None:
        payload["ews"] = {k: _to_plain(v) for k, v in ews.items()}
    if x_series is not None:
        payload["x_series"] = _to_plain(x_series)
    if run_continuation is not None:
        payload["run_continuation"] = bool(run_continuation)
    if run_hopf_2d is not None:
        payload["run_hopf_2d"] = bool(run_hopf_2d)
    if run_basin_stability is not None:
        payload["run_basin_stability"] = bool(run_basin_stability)
    if run_ews is not None:
        payload["run_ews"] = bool(run_ews)
    call = _caller or ask
    return call("analyze_tipping_and_basins", **payload)


# ============================================================================
# 6. simulate_spherical_geochem_climate (climate::geochem_sphere)
# ============================================================================

def simulate_spherical_geochem_climate(
    *,
    mode: str = "pde",
    return_profiles: bool = True,
    return_series: bool = False,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Simulate stiff ROS2 atmospheric kinetics and/or IMEX coupled spherical climate-chemistry PDE on S^2."""
    payload: dict[str, Any] = {k: _to_plain(v) for k, v in params.items()}
    payload["mode"] = str(mode)
    payload["return_profiles"] = bool(return_profiles)
    payload["return_series"] = bool(return_series)
    call = _caller or ask
    return call("simulate_spherical_geochem_climate", **payload)


# ============================================================================
# 7. analyze_spherical_turing_patterns (climate::geochem_sphere)
# ============================================================================

def analyze_spherical_turing_patterns(
    *,
    preset: str = "schnakenberg",
    radius: float = 10.0,
    l_max: int = 60,
    param_a: float = 0.1,
    param_b: float = 0.9,
    D_u: float = 1.0,
    D_v: float = 40.0,
    custom_J: Sequence[Sequence[float]] | None = None,
    custom_D: Sequence[float] | None = None,
    _caller=None,
) -> dict[str, Any]:
    """Compute exact spherical-harmonic Turing dispersion lambda(ell), R_crit & curvature shifts on S^2."""
    payload: dict[str, Any] = {
        "preset": str(preset),
        "radius": float(radius),
        "l_max": int(l_max),
        "param_a": float(param_a),
        "param_b": float(param_b),
        "D_u": float(D_u),
        "D_v": float(D_v),
    }
    if custom_J is not None:
        payload["custom_J"] = _to_plain(custom_J)
    if custom_D is not None:
        payload["custom_D"] = _to_plain(custom_D)
    call = _caller or ask
    return call("analyze_spherical_turing_patterns", **payload)


# ============================================================================
# 8. simulate_multiscale_climate_memory (climate::memory_lag)
# ============================================================================

def simulate_multiscale_climate_memory(
    *,
    return_series: bool = False,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Simulate coupled 4-timescale Earth-system memory (Geoffroy + Joos + cryosphere) for ECS/TCR/RWF/ZEC."""
    payload: dict[str, Any] = {k: _to_plain(v) for k, v in params.items()}
    payload["return_series"] = bool(return_series)
    call = _caller or ask
    return call("simulate_multiscale_climate_memory", **payload)


# ============================================================================
# 9. analyze_climate_masking_and_dde (climate::memory_lag)
# ============================================================================

def analyze_climate_masking_and_dde(
    *,
    mode: str = "all",
    observed_T_series: Sequence[float] | None = None,
    observed_F_series: Sequence[float] | None = None,
    return_series: bool = False,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Run ENSO/permafrost DDE, Mori-Zwanzig climate kernel extraction & out-of-equilibrium criticality masking."""
    payload: dict[str, Any] = {k: _to_plain(v) for k, v in params.items()}
    payload["mode"] = str(mode)
    payload["return_series"] = bool(return_series)
    if observed_T_series is not None:
        payload["observed_T_series"] = _to_plain(observed_T_series)
    if observed_F_series is not None:
        payload["observed_F_series"] = _to_plain(observed_F_series)
    call = _caller or ask
    return call("analyze_climate_masking_and_dde", **payload)


# ============================================================================
# 10. analyze_field_spatial_rg (climate::renormalization)
# ============================================================================

def analyze_field_spatial_rg(
    *,
    mode: str | None = None,
    grid: Sequence[Sequence[float]] | None = None,
    lat_deg: Sequence[float] | None = None,
    block_sizes: Sequence[int] | None = None,
    periodic_lon: bool = True,
    max_corr_lag: int = 0,
    marginal_tol: float = 0.05,
    anomaly_series: Sequence[Sequence[float]] | None = None,
    corr_threshold: float = 0.0,
    soft_power: float = 1.0,
    use_absolute_corr: bool = False,
    tau_grid: Sequence[float] | None = None,
    cluster_quantile: float = 0.5,
    target_supernodes: int = 0,
    return_matrices: bool = False,
    _caller=None,
) -> dict[str, Any]:
    """Run cos(phi) 2D spatial block-spin RG (with Umegaki DPI) and/or teleconnection network LRG."""
    payload: dict[str, Any] = {
        "periodic_lon": bool(periodic_lon),
        "max_corr_lag": int(max_corr_lag),
        "marginal_tol": float(marginal_tol),
        "corr_threshold": float(corr_threshold),
        "soft_power": float(soft_power),
        "use_absolute_corr": bool(use_absolute_corr),
        "cluster_quantile": float(cluster_quantile),
        "target_supernodes": int(target_supernodes),
        "return_matrices": bool(return_matrices),
    }
    if mode is not None:
        payload["mode"] = str(mode)
    if grid is not None:
        payload["grid"] = _to_plain(grid)
    if lat_deg is not None:
        payload["lat_deg"] = _to_plain(lat_deg)
    if block_sizes is not None:
        payload["block_sizes"] = [int(b) for b in block_sizes]
    if anomaly_series is not None:
        payload["anomaly_series"] = _to_plain(anomaly_series)
    if tau_grid is not None:
        payload["tau_grid"] = _to_plain(tau_grid)
    call = _caller or ask
    return call("analyze_field_spatial_rg", **payload)


# ============================================================================
# 11. analyze_spectral_climate_rg (climate::renormalization)
# ============================================================================

def analyze_spectral_climate_rg(
    *,
    dimension: float = 3.0,
    D0: float = 1.0,
    r0: float = 0.2,
    u0: float = 0.5,
    sigma: float = 1.0,
    lambda_uv: float = 1.0,
    l_max: float = 3.0,
    n_steps: int = 120,
    albedo_ice: float = 0.62,
    albedo_open: float = 0.30,
    albedo_center_T: float = -5.0,
    albedo_width: float = 4.0,
    mean_temperature: float = 1.0,
    marginal_tol: float = 1e-3,
    return_flow: bool = True,
    _caller=None,
) -> dict[str, Any]:
    """Run one-loop momentum-shell spectral RG for diffusive climate PDE & Wilson-Fisher cross-check."""
    call = _caller or ask
    return call(
        "analyze_spectral_climate_rg",
        dimension=float(dimension),
        D0=float(D0),
        r0=float(r0),
        u0=float(u0),
        sigma=float(sigma),
        lambda_uv=float(lambda_uv),
        l_max=float(l_max),
        n_steps=int(n_steps),
        albedo_ice=float(albedo_ice),
        albedo_open=float(albedo_open),
        albedo_center_T=float(albedo_center_T),
        albedo_width=float(albedo_width),
        mean_temperature=float(mean_temperature),
        marginal_tol=float(marginal_tol),
        return_flow=bool(return_flow),
    )


# ============================================================================
# 12. evaluate_predictability_and_subgrid (climate::predictability)
# ============================================================================

def evaluate_predictability_and_subgrid(
    *,
    mode: str = "ensemble_skill",
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Evaluate CRPS, Murphy Brier, Lorenz T_pred, Lorenz-96 Lyapunov/BV, 1D/2D spectral cascade & subgrid closure."""
    payload: dict[str, Any] = {k: _to_plain(v) for k, v in params.items()}
    payload["mode"] = str(mode)
    call = _caller or ask
    return call("evaluate_predictability_and_subgrid", **payload)


# ============================================================================
# 13. detect_snowball_cycles (klimax::cycles, ADR 0197)
# ============================================================================

def detect_snowball_cycles(
    *,
    mode: str | None = None,
    circulation: Mapping[str, Any] | None = None,
    holonomy: Mapping[str, Any] | None = None,
    schnakenberg: Mapping[str, Any] | None = None,
    intervention: Mapping[str, Any] | None = None,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Detect directed snowball cycles, Helmholtz-Hodge circulation, non-Hermitian loop holonomy,
    Schnakenberg stochastic affinities, and minimal-cost early-intervention edge cuts."""
    payload: dict[str, Any] = {k: _plain_deep(v) for k, v in params.items()}
    if mode is not None:
        payload["mode"] = str(mode)
    if circulation is not None:
        payload["circulation"] = _plain_deep(circulation)
    if holonomy is not None:
        payload["holonomy"] = _plain_deep(holonomy)
    if schnakenberg is not None:
        payload["schnakenberg"] = _plain_deep(schnakenberg)
    if intervention is not None:
        payload["intervention"] = _plain_deep(intervention)
    call = _caller or ask
    return call("detect_snowball_cycles", **payload)


# ============================================================================
# 14. analyze_trajectory_snowball (klimax::cycles, ADR 0197)
# ============================================================================

def analyze_trajectory_snowball(
    X: Sequence[Sequence[float]],
    D: Sequence[float],
    *,
    dt: float = 1.0,
    recurrence_radius: float = 0.0,
    recurrence_percentile: float = 0.08,
    min_loop_length: int = 8,
    max_loop_length: int = 0,
    n_surrogates: int = 200,
    seed: int | None = None,
    damage_threshold: float | None = None,
    significance_alpha: float = 0.05,
    transient_ratio_threshold: float = 1.25,
    _caller=None,
) -> dict[str, Any]:
    """Detect empirical multivariate trajectory snowball loops, Signed Levy Area circulation,
    loop-conditioned secular damage drift, surrogate null p-values, and lead time T_crit."""
    payload: dict[str, Any] = {
        "X": _to_plain(X),
        "D": _to_plain(D),
        "dt": float(dt),
        "recurrence_radius": float(recurrence_radius),
        "recurrence_percentile": float(recurrence_percentile),
        "min_loop_length": int(min_loop_length),
        "max_loop_length": int(max_loop_length),
        "n_surrogates": int(n_surrogates),
        "significance_alpha": float(significance_alpha),
        "transient_ratio_threshold": float(transient_ratio_threshold),
    }
    if seed is not None:
        payload["seed"] = int(seed)
    if damage_threshold is not None:
        payload["damage_threshold"] = float(damage_threshold)
    call = _caller or ask
    return call("analyze_trajectory_snowball", **payload)


# ============================================================================
# 15. analyze_tipping_cascades (climate::cascades + klimax::cycles, ADR 0197)
# ============================================================================

def analyze_tipping_cascades(
    *,
    mode: str = "all",
    preset: str | None = None,
    elements: Sequence[Mapping[str, Any]] | None = None,
    couplings: Sequence[Mapping[str, Any]] | None = None,
    domino: Mapping[str, Any] | None = None,
    forcing: Mapping[str, Any] | None = None,
    loops: Mapping[str, Any] | None = None,
    state_x: Sequence[float] | None = None,
    return_series: bool = False,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Analyze coupled Earth-system or custom tipping cascades: isolated vs. domino thresholds,
    RK4 trajectory propagation (Constant/LinearRamp/OvershootAndDecline), and live snowball loops."""
    payload: dict[str, Any] = {k: _plain_deep(v) for k, v in params.items()}
    payload["mode"] = str(mode)
    payload["return_series"] = bool(return_series)
    if preset is not None:
        payload["preset"] = str(preset)
    if elements is not None:
        payload["elements"] = _plain_deep(elements)
    if couplings is not None:
        payload["couplings"] = _plain_deep(couplings)
    if domino is not None:
        payload["domino"] = _plain_deep(domino)
    if forcing is not None:
        payload["forcing"] = _plain_deep(forcing)
    if loops is not None:
        payload["loops"] = _plain_deep(loops)
    if state_x is not None:
        payload["state_x"] = _to_plain(state_x)
    call = _caller or ask
    return call("analyze_tipping_cascades", **payload)


# ============================================================================
# 16. analyze_rate_induced_tipping (climate::rtipping, ADR 0197)
# ============================================================================

def analyze_rate_induced_tipping(
    *,
    model: str = "compost_bomb",
    mode: str = "analyze",
    ramp_rate: float = 0.2,
    rel_tol: float = 1e-7,
    return_series: bool = False,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Compute critical ramp rate r_crit, zero-static-bifurcation verification, pullback tracking lag,
    escape time, and R-tipping safety margin across compost_bomb, shifted_double_well,
    shifted_quadratic_basin, and amoc_rate_ramp."""
    payload: dict[str, Any] = {k: _plain_deep(v) for k, v in params.items()}
    payload["model"] = str(model)
    payload["mode"] = str(mode)
    payload["ramp_rate"] = float(ramp_rate)
    payload["rel_tol"] = float(rel_tol)
    payload["return_series"] = bool(return_series)
    call = _caller or ask
    return call("analyze_rate_induced_tipping", **payload)


# ============================================================================
# 17. attribute_climate_fingerprint (climate::attribution, ADR 0197)
# ============================================================================

def attribute_climate_fingerprint(
    *,
    mode: str | None = None,
    y_obs: Sequence[float] | None = None,
    X_signals: Sequence[Sequence[float]] | None = None,
    signal_columns: Sequence[Sequence[float]] | None = None,
    control_samples: Sequence[Sequence[float]] | None = None,
    sigma0: Sequence[Sequence[float]] | None = None,
    ensemble_sizes: Sequence[float] | None = None,
    signal_names: Sequence[str] | None = None,
    years: Sequence[float] | None = None,
    series: Sequence[float] | None = None,
    fingerprint: Mapping[str, Any] | None = None,
    toe: Mapping[str, Any] | None = None,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Run Ledoit-Wolf/Ribes regularized covariance, GLS & Allen-Stott TLS optimal fingerprinting
    with residual consistency chi-square tests, and/or AR(1)-corrected Signal-to-Noise Time of Emergence."""
    payload: dict[str, Any] = {k: _plain_deep(v) for k, v in params.items()}
    if mode is not None:
        payload["mode"] = str(mode)
    if y_obs is not None:
        payload["y_obs"] = _to_plain(y_obs)
    if X_signals is not None:
        payload["X_signals"] = _to_plain(X_signals)
    if signal_columns is not None:
        payload["signal_columns"] = _to_plain(signal_columns)
    if control_samples is not None:
        payload["control_samples"] = _to_plain(control_samples)
    if sigma0 is not None:
        payload["sigma0"] = _to_plain(sigma0)
    if ensemble_sizes is not None:
        payload["ensemble_sizes"] = _to_plain(ensemble_sizes)
    if signal_names is not None:
        payload["signal_names"] = [str(s) for s in signal_names]
    if years is not None:
        payload["years"] = _to_plain(years)
    if series is not None:
        payload["series"] = _to_plain(series)
    if fingerprint is not None:
        payload["fingerprint"] = _plain_deep(fingerprint)
    if toe is not None:
        payload["toe"] = _plain_deep(toe)
    call = _caller or ask
    return call("attribute_climate_fingerprint", **payload)


# ============================================================================
# 18. evaluate_adaptation_resilience (climate::adaptation, ADR 0197)
# ============================================================================

def evaluate_adaptation_resilience(
    *,
    mode: str = "timescales",
    timescales: Mapping[str, Any] | None = None,
    ratchet: Mapping[str, Any] | None = None,
    sweep: Mapping[str, Any] | None = None,
    rank: Mapping[str, Any] | None = None,
    territories: Sequence[Mapping[str, Any]] | None = None,
    purpose_mode: str | None = None,
    return_series: bool = False,
    _caller=None,
    **params: Any,
) -> dict[str, Any]:
    """Evaluate adaptation timescales (R_adapt = tau_adapt / tau_phase), multi-cycle disaster-depletion
    ratchet, early-intervention counterfactual sweep, and Neutrality Declaration s3.6-guarded territory ranking."""
    payload: dict[str, Any] = {k: _plain_deep(v) for k, v in params.items()}
    payload["mode"] = str(mode)
    payload["return_series"] = bool(return_series)
    if timescales is not None:
        payload["timescales"] = _plain_deep(timescales)
    if ratchet is not None:
        payload["ratchet"] = _plain_deep(ratchet)
    if sweep is not None:
        payload["sweep"] = _plain_deep(sweep)
    if rank is not None:
        payload["rank"] = _plain_deep(rank)
    if territories is not None:
        payload["territories"] = _plain_deep(territories)
    if purpose_mode is not None:
        payload["purpose_mode"] = str(purpose_mode)
    call = _caller or ask
    return call("evaluate_adaptation_resilience", **payload)
