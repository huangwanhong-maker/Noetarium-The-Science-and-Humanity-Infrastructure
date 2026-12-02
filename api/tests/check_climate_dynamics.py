"""End-to-end API verification & live real-data Earth-system benchmark suite for
`science.climate_dynamics` (`api/climate-dynamics`, Wave 2, ADR 0195).

Verifies:
  Part I  - Build freshness, single-shot ask() & persistent `--serve` session()
            across all 12 compiled JSON ops, determinism, recursive zero-NaN/Inf
            audits, strict invalid-input guards, and analytical/C++ parity.
  Part II - Live real-data Earth-system benchmarks on local on-disk archives:
            (A) ERA5 1950-2022 + CMIP6 SSP1-2.6 / SSP5-8.5 (`w3_15_disasters_era5_all_m01.zip`):
                rolling tipping-point EWS, empirical quasi-potential shift,
                876-month ERA5 Mori-Zwanzig memory kernel, 4-timescale ECS/TCR/
                committed-warming check vs CMIP6, and 32-country ERA5 teleconnection LRG.
            (B) NOAA OISST v2.1 360x720 (`fields-oisst-latest.{json,bin}`):
                cos(phi)-weighted 2D spatial block-spin RG (xi, chi(b), Umegaki DPI)
                + spherical zonal temperature & sea-ice edge comparison.
            (C) ECMWF IFS vs. ECMWF AIFS vs. NOAA AIGEFS vs. ECMWF ENS
                (`fields-{ecmwf-ifs,ecmwf-aifs,aigefs,ecmwf-ens}-*.{json,bin}`):
                live 1D & 2D Spectral Error Cascade of physics IFS vs AI AIFS on
                gh@500hPa and t@2m, Gaussian CRPS & Spread-Skill Ratio on AIGEFS
                verified against IFS, and exact Murphy Brier decomposition on
                ECMWF ENS exceedance probabilities (`ptsa_gt_1stdev@850hPa`).
            (D) Open-Meteo Melbourne 17-year hourly weather
                (`data/cache/open-meteo-hourly/melbourne/hourly.json`):
                multi-day synoptic Mori-Zwanzig memory kernel & decorrelation horizon.

Saves real-data summary JSON to:
    data/cache/engines/api/climate-dynamics/real_data_benchmark_summary.json

Run from repository root:
    python api/tests/check_climate_dynamics.py
"""

from __future__ import annotations

import json
import math
import subprocess
import sys
import zipfile
from pathlib import Path
from typing import Any

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import climate_dynamics as cd  # noqa: E402
from science.engines import EngineError, toolchain, wsl_path  # noqa: E402

PRODUCTS_DIR = ROOT / "data" / "cache" / "products"
ERA5_ZIP = ROOT / "data" / "cache" / "cloud-global-report" / "w3_15_disasters_era5_all_m01.zip"
MELBOURNE_HOURLY = ROOT / "data" / "cache" / "open-meteo-hourly" / "melbourne" / "hourly.json"
SUMMARY_PATH = ROOT / "data" / "cache" / "engines" / "api" / "climate-dynamics" / "real_data_benchmark_summary.json"

PASSED = 0
FAILED = 0
FAILURES: list[str] = []


def assert_(name: str, condition: bool, detail: object = "") -> None:
    global PASSED, FAILED
    ok = bool(condition)
    if ok:
        PASSED += 1
    else:
        FAILED += 1
        FAILURES.append(f"{name}: {detail}")
    print(
        json.dumps(
            {"kind": "assert", "name": name, "ok": ok, "detail": "" if ok else str(detail)[:600]},
            ensure_ascii=False,
        ),
        flush=True,
    )


def _all_finite_json(obj: object) -> bool:
    if isinstance(obj, bool) or obj is None or isinstance(obj, str):
        return True
    if isinstance(obj, (int, float)):
        return math.isfinite(float(obj))
    if isinstance(obj, list):
        return all(_all_finite_json(x) for x in obj)
    if isinstance(obj, dict):
        return all(_all_finite_json(v) for v in obj.values())
    return False


def _expect_error(name: str, fn) -> None:
    try:
        res = fn()
        assert_(name, False, f"expected EngineError, got {str(res)[:200]}")
    except (EngineError, ValueError, TypeError) as exc:
        assert_(name, len(str(exc)) > 0, str(exc))


def _load_field_product(name: str) -> tuple[dict[str, Any], bytes]:
    meta = json.loads((PRODUCTS_DIR / f"{name}.json").read_text(encoding="utf-8"))
    raw = (PRODUCTS_DIR / f"{name}.bin").read_bytes()
    return meta, raw


def _read_field_slice(meta: dict[str, Any], raw: bytes, var_name: str, time_idx: int = 0) -> np.ndarray:
    var = next(v for v in meta["variables"] if v["name"] == var_name)
    nlat = int(meta["grid"]["nlat"])
    nlon = int(meta["grid"]["nlon"])
    offset = int(var["offsets"][time_idx])
    q = np.frombuffer(raw, dtype="<i2", count=nlat * nlon, offset=offset).reshape(nlat, nlon)
    arr = q.astype(np.float64) * float(var["scale"]) + float(var["offset"])
    arr[q == -32768] = np.nan
    return arr


def run_all() -> int:
    all_responses: list[tuple[str, Any]] = []
    benchmark_summary: dict[str, Any] = {}

    # ========================================================================
    # 0. Build Freshness, Single-Shot ask() & Persistent --serve session()
    # ========================================================================
    built = cd.build(force=False, log=lambda *_: None)
    status = cd.ENGINE.status()
    assert_("0.1 engine compiles and is current", built and status.get("current", False), status)
    assert_("0.2 engine binary exists on disk", cd.ENGINE.program.exists(), cd.ENGINE.program)

    # Single-shot ask() with both positional op and request dict forms
    r_ss1 = cd.ask("reconstruct_climate_potential", co2_ppm=280.0, return_grids=False)
    r_ss2 = cd.ask({"op": "reconstruct_climate_potential", "co2_ppm": 280.0, "return_grids": False})
    all_responses.append(("single_shot_1", r_ss1))
    all_responses.append(("single_shot_2", r_ss2))
    assert_(
        "0.3 single-shot ask() supports both op+kwargs and request-dict forms identically",
        r_ss1.get("ok") is True and r_ss1 == r_ss2 and r_ss1.get("is_bistable") is True,
        (r_ss1.get("is_bistable"), r_ss1 == r_ss2),
    )

    # Direct --serve subprocess stream preserving request ids & error recovery
    tc = toolchain()
    if tc in ("native", "wsl"):
        cmd = (
            ["wsl", "--exec", wsl_path(cd.ENGINE.program), "--serve"]
            if tc == "wsl"
            else [str(cd.ENGINE.program), "--serve"]
        )
        wire = (
            json.dumps({"id": 11, "op": "analyze_spherical_turing_patterns", "preset": "schnakenberg", "radius": 10.0}) + "\n"
            + json.dumps({"id": 12, "op": "nonexistent_climate_op"}) + "\n"
            + json.dumps({"id": 13, "op": "simulate_multiscale_climate_memory"}) + "\n"
        )
        proc = subprocess.run(cmd, input=wire, text=True, capture_output=True, timeout=90)
        lines = [ln for ln in proc.stdout.strip().splitlines() if ln.strip()]
        parsed = [json.loads(ln) for ln in lines] if len(lines) == 3 else []
        assert_(
            "0.4 raw --serve streams requests, preserves ids, and recovers from errors",
            proc.returncode == 0
            and len(parsed) == 3
            and parsed[0].get("id") == 11 and parsed[0].get("ok") is True
            and parsed[1].get("id") == 12 and parsed[1].get("ok") is False
            and parsed[2].get("id") == 13 and parsed[2].get("ok") is True,
            (proc.returncode, len(parsed), lines[:3]),
        )

    # Use persistent session() for all remaining unit, contract & real-data checks
    with cd.session(timeout=300.0) as sess:
        # ====================================================================
        # PART I: UNIT & CONTRACT CHECKS ACROSS ALL 12 COMPILED JSON OPS
        # ====================================================================

        # 1. solve_dde_memory (klimax::memory)
        r_dde = sess.solve_dde_memory(
            mode="dde", model="scalar_delay", t0=0.0, t1=4.0, dt=0.05,
            delays=[0.02], a=0.0, b=1.0, c=0.0, initial_history=[1.0], return_series=False
        )
        all_responses.append(("op1_dde_short_delay", r_dde))
        assert_(
            "1.1 solve_dde_memory: short delay (tau < h) activates Picard & converges",
            r_dde["ok"] is True
            and r_dde["n_picard_steps"] > 0
            and r_dde["max_picard_residual"] < 1e-10
            and 0.0 < r_dde["final_state"][0] < 0.05,
            r_dde,
        )

        r_dde_mat = sess.solve_dde_memory(
            mode="dde", model="linear_matrix", t0=0.0, t1=5.0, dt=0.02,
            delays=[0.5], A=[[-1.0, 0.2], [0.0, -0.8]],
            B_matrices=[[[-0.3, 0.0], [0.1, -0.2]]],
            initial_history=[1.0, 0.5], return_series=False
        )
        all_responses.append(("op1_dde_matrix", r_dde_mat))
        assert_(
            "1.2 solve_dde_memory: 2D linear_matrix multi-lag DDE decays cleanly",
            r_dde_mat["ok"] is True and len(r_dde_mat["final_state"]) == 2
            and abs(r_dde_mat["final_state"][0]) < 0.05,
            r_dde_mat,
        )

        r_volt = sess.solve_dde_memory(
            mode="volterra", t0=0.0, t1=6.0, dt=0.02,
            modes=[{"weight": -0.6, "tau": 0.5}, {"weight": -0.3, "tau": 2.0}],
            x0=[1.0], decay_rate=0.8, forcing_const=0.5,
            compare_direct_trapezoidal=True, return_series=False
        )
        all_responses.append(("op1_volterra", r_volt))
        assert_(
            "1.3 solve_dde_memory: Volterra lifting matches direct trapezoidal quadrature (< 2e-3)",
            r_volt["ok"] is True and r_volt["direct_trapezoidal_max_diff"] < 2e-3,
            r_volt,
        )

        # 2. extract_mori_zwanzig_kernel (klimax::memory)
        r_mz_lin = sess.extract_mori_zwanzig_kernel(
            mode="linear",
            A=[[-0.5]], B=[[1.0]], C=[[-0.8]], D=[[-2.0]],
            tau_grid=[0.0, 0.25, 0.5, 1.0, 2.0]
        )
        all_responses.append(("op2_mz_linear", r_mz_lin))
        # Exact M0 = -B D^-1 C = -(1)(-0.5)(-0.8) = -0.4; tau_mem = |B D^-2 C|/|M0| = 0.5
        assert_(
            "2.1 extract_mori_zwanzig_kernel: exact linear MZ projection matches M0=-0.4 & tau_mem=0.5",
            r_mz_lin["ok"] is True
            and r_mz_lin["fast_block_hurwitz"] is True
            and abs(r_mz_lin["integral_weight_M0"][0][0] - (-0.4)) < 1e-12
            and abs(r_mz_lin["tau_mem"] - 0.5) < 1e-12
            and abs(r_mz_lin["kernel_samples"][0][0][0] - (-0.8)) < 1e-12,
            r_mz_lin,
        )

        # Synthetic 2-layer colored-noise trajectory for empirical GLE deconvolution
        rng = np.random.default_rng(20261201)
        n_s = 6000
        dt_s = 0.05
        x_arr = np.zeros(n_s)
        y_var = 0.0
        x_var = 0.0
        for i in range(n_s + 500):
            for _ in range(4):
                h_s = dt_s / 4.0
                dw = rng.normal() * math.sqrt(h_s)
                dx = -0.4 * x_var + 1.0 * y_var
                dy = -0.8 * x_var - 1.2 * y_var
                x_var += h_s * dx
                y_var += h_s * dy + dw
            if i >= 500:
                x_arr[i - 500] = x_var
        r_mz_emp = sess.extract_mori_zwanzig_kernel(
            mode="empirical", x_series=x_arr.tolist(), dt=dt_s, max_lag=35,
            tikhonov_lambda=1e-3, smoothness_lambda=3e-3
        )
        all_responses.append(("op2_mz_empirical", r_mz_emp))
        assert_(
            "2.2 extract_mori_zwanzig_kernel: empirical GLE detects non-Markovian memory & orthogonality",
            r_mz_emp["ok"] is True
            and r_mz_emp["non_markovianity_index"] > 0.1
            and r_mz_emp["tau_mem"] > 0.1
            and r_mz_emp["orthogonality_residual"] < 0.05,
            {k: r_mz_emp[k] for k in ("non_markovianity_index", "tau_mem", "orthogonality_residual", "volterra_fit_rel_error")},
        )

        # 3. reconstruct_climate_potential (climate::landscape)
        r_pot_pi = sess.reconstruct_climate_potential(mode="analytical", co2_ppm=280.0, return_grids=True)
        r_pot_4x = sess.reconstruct_climate_potential(mode="analytical", co2_ppm=1120.0, return_grids=False)
        all_responses.append(("op3_pot_pi", r_pot_pi))
        all_responses.append(("op3_pot_4x", r_pot_4x))
        assert_(
            "3.1 reconstruct_climate_potential: preindustrial bistability (2 wells, 1 saddle) & 4xCO2 warming",
            r_pot_pi["ok"] is True
            and r_pot_pi["is_bistable"] is True
            and len(r_pot_pi["wells"]) == 2 and len(r_pot_pi["saddles"]) == 1
            and r_pot_pi["wells"][0]["T"] < -20.0 and r_pot_pi["wells"][1]["T"] > 10.0
            and abs(r_pot_4x["df_chem"] - 5.35 * math.log(4.0)) < 1e-10
            and r_pot_4x["wells"][-1]["T"] > r_pot_pi["wells"][-1]["T"] + 2.5,
            (r_pot_pi["wells"], r_pot_4x["wells"]),
        )

        bimodal = np.concatenate([rng.normal(-1.0, 0.25, 600), rng.normal(1.0, 0.25, 600)])
        r_pot_emp = sess.reconstruct_climate_potential(
            mode="empirical", samples=bimodal.tolist(), noise_sigma=0.5, n_grid=161, return_grids=False
        )
        all_responses.append(("op3_pot_emp", r_pot_emp))
        assert_(
            "3.2 reconstruct_climate_potential: empirical KDE recovers bimodal wells near +-1 & positive barrier",
            r_pot_emp["ok"] is True
            and len(r_pot_emp["well_positions"]) >= 2
            and r_pot_emp["well_positions"][0] < -0.5
            and r_pot_emp["well_positions"][-1] > 0.5
            and r_pot_emp["empirical_barrier"] > 0.1,
            r_pot_emp,
        )

        # 4. compute_thermodynamic_metric (climate::landscape)
        r_geo_warm = sess.compute_thermodynamic_metric(
            state={"T_C": 14.0, "co2_ppm": 280.0, "ch4_ppb": 722.0, "h2o_gkg": 10.0},
            target_state={"T_C": 18.0, "co2_ppm": 560.0, "ch4_ppb": 1800.0, "h2o_gkg": 13.0},
            return_christoffel=True,
        )
        r_geo_crit = sess.compute_thermodynamic_metric(
            state={"T_C": -4.8, "co2_ppm": 280.0, "ch4_ppb": 722.0, "h2o_gkg": 3.5},
        )
        all_responses.append(("op4_geo_warm", r_geo_warm))
        all_responses.append(("op4_geo_crit", r_geo_crit))
        assert_(
            "4.1 compute_thermodynamic_metric: strictly SPD, symmetric Ricci, geodesic <= straight path",
            r_geo_warm["ok"] is True
            and r_geo_warm["positive_definite"] is True
            and min(r_geo_warm["eigenvalues"]) > 0.0
            and r_geo_warm["ricci_symmetry_error"] < 1e-6
            and len(r_geo_warm["christoffel"]) == 64
            and r_geo_warm["geodesic_path_length"] > 0.0
            and r_geo_warm["geodesic_path_length"] <= r_geo_warm["straight_path_length"] + 1e-9,
            (r_geo_warm["eigenvalues"], r_geo_warm["ricci_symmetry_error"],
             r_geo_warm["geodesic_path_length"], r_geo_warm["straight_path_length"]),
        )
        assert_(
            "4.2 compute_thermodynamic_metric: Ruppeiner curvature |R| surges near critical fold",
            r_geo_crit["positive_definite"] is True
            and abs(r_geo_crit["scalar_curvature"]) > abs(r_geo_warm["scalar_curvature"]),
            (r_geo_warm["scalar_curvature"], r_geo_crit["scalar_curvature"]),
        )

        # 5. analyze_tipping_and_basins (climate::landscape)
        # Generate slowing-down OU series (restoring rate decreases linearly from 1.2 to 0.08)
        n_ews = 800
        ews_x = np.zeros(n_ews)
        for i in range(1, n_ews):
            lam_t = 1.2 - 1.12 * (i / n_ews)
            ews_x[i] = ews_x[i - 1] * math.exp(-lam_t * 0.2) + 0.15 * rng.normal()
        r_tip = sess.analyze_tipping_and_basins(
            continuation={"dF_min": -45.0, "dF_max": 65.0, "n_steps": 120},
            hopf_2d={"model": "stuart_landau", "omega": 1.5, "alpha": 1.0, "mu_min": -0.4, "mu_max": 0.4, "n_steps": 80},
            basin_stability={"n_samples": 300, "T_box_lo": -55.0, "T_box_hi": 35.0, "seed": 20261201},
            ews={"x_series": ews_x.tolist(), "dt": 0.2, "window_size": 120, "window_stride": 20, "return_series": False},
        )
        all_responses.append(("op5_tipping", r_tip))
        assert_(
            "5.1 analyze_tipping_and_basins: 1D folds + 2D supercritical Hopf (ell_1 < 0) verified",
            len(r_tip["continuation"]["saddle_nodes"]) == 2
            and len(r_tip["hopf_2d"]["hopf_points"]) == 1
            and abs(r_tip["hopf_2d"]["hopf_points"][0]["mu"]) < 1e-5
            and abs(r_tip["hopf_2d"]["hopf_points"][0]["omega0"] - 1.5) < 1e-4
            and r_tip["hopf_2d"]["hopf_points"][0]["supercritical"] is True
            and r_tip["hopf_2d"]["hopf_points"][0]["first_lyapunov_ell1"] < 0.0,
            (r_tip["continuation"]["saddle_nodes"], r_tip["hopf_2d"]["hopf_points"]),
        )
        assert_(
            "5.2 analyze_tipping_and_basins: Menck basin stability in (0, 1) & EWS detects critical slowing down",
            0.05 < r_tip["basin_stability"]["basin_stability"] < 0.95
            and r_tip["ews"]["kendall_ar1"]["tau"] > 0.3
            and r_tip["ews"]["kendall_variance"]["tau"] > 0.3,
            (r_tip["basin_stability"], r_tip["ews"]["kendall_ar1"], r_tip["ews"]["kendall_variance"]),
        )

        # 6. simulate_spherical_geochem_climate (climate::geochem_sphere)
        r_kin = sess.simulate_spherical_geochem_climate(
            mode="kinetics", temperature_C=15.0, t_end=15.0, return_series=False
        )
        r_pde = sess.simulate_spherical_geochem_climate(
            mode="pde", n_lat=36, t_end_yr=35.0, dt_yr=0.25, co2_init_ppm=560.0,
            compute_polar_amplification=True, return_profiles=True
        )
        all_responses.append(("op6_kinetics", r_kin))
        all_responses.append(("op6_pde", r_pde))
        assert_(
            "6.1 simulate_spherical_geochem_climate: ROS2 stiff kinetics (ratio > 1e5), positivity & CC H2O",
            r_kin["ok"] is True
            and r_kin["positivity_preserved"] is True
            and r_kin["stiffness_ratio"] > 1e5
            and abs(r_kin["clausius_clapeyron_h2o_eq"] - 10.0) < 1e-6
            and 7.0 < r_kin["ch4_lifetime_yr"] < 14.0,
            r_kin,
        )
        assert_(
            "6.2 simulate_spherical_geochem_climate: IMEX spherical PDE conserves mass (<1e-12) & polar amplification > 1",
            r_pde["ok"] is True
            and r_pde["mass_conservation_residual"] < 1e-12
            and r_pde["equator_T"] > r_pde["pole_T"] + 15.0
            and r_pde["polar_amplification_factor"] > 1.0,
            {k: r_pde[k] for k in ("global_mean_T", "equator_T", "pole_T", "polar_amplification_factor", "mass_conservation_residual", "ice_edge_latitude_deg")},
        )

        # 7. analyze_spherical_turing_patterns (climate::geochem_sphere)
        r_tur_big = sess.analyze_spherical_turing_patterns(
            preset="schnakenberg", radius=10.0, l_max=50, param_a=0.1, param_b=0.9, D_u=1.0, D_v=40.0
        )
        r_tur_small = sess.analyze_spherical_turing_patterns(
            preset="schnakenberg", radius=0.8 * r_tur_big["R_crit"], l_max=50,
            param_a=0.1, param_b=0.9, D_u=1.0, D_v=40.0
        )
        r_tur_cah = sess.analyze_spherical_turing_patterns(
            preset="cloud_aerosol_humidity", radius=12.0, l_max=40, param_a=0.75, param_b=1.15, D_u=1.0, D_v=30.0
        )
        all_responses.extend([("op7_tur_big", r_tur_big), ("op7_tur_small", r_tur_small), ("op7_tur_cah", r_tur_cah)])
        assert_(
            "7.1 analyze_spherical_turing_patterns: Schnakenberg instability for R > R_crit, suppressed for R < R_crit",
            r_tur_big["homogeneous_stable"] is True
            and r_tur_big["has_turing_instability"] is True
            and r_tur_big["l_star"] >= 1
            and r_tur_big["R_crit"] is not None and r_tur_big["R_crit"] > 0.0
            and r_tur_small["has_turing_instability"] is False
            and r_tur_cah["has_turing_instability"] is True,
            (r_tur_big["R_crit"], r_tur_big["l_star"], r_tur_small["has_turing_instability"], r_tur_cah["l_star"]),
        )

        # 8. simulate_multiscale_climate_memory (climate::memory_lag)
        r_mem = sess.simulate_multiscale_climate_memory(return_series=False)
        all_responses.append(("op8_multiscale_memory", r_mem))
        assert_(
            "8.1 simulate_multiscale_climate_memory: ECS, ESS > ECS, RWF in (0,1) & exact tau_eff integral parity",
            r_mem["ok"] is True
            and abs(r_mem["ecs_K"] - 3.7083 / 1.13) < 1e-6
            and r_mem["ess_K"] > r_mem["ecs_K"]
            and 0.4 < r_mem["rwf"] < 0.85
            and abs(r_mem["tau_eff_step_integral_yr"] - r_mem["tau_eff_analytic_yr"]) / r_mem["tau_eff_analytic_yr"] < 0.01
            and r_mem["committed_warming_const_conc_K"] > 0.3
            and abs(r_mem["zec_50yr_K"]) < 0.6,
            r_mem,
        )

        # 9. analyze_climate_masking_and_dde (climate::memory_lag)
        r_mask = sess.analyze_climate_masking_and_dde(
            mode="all",
            masking={"F_start_Wm2": -15.0, "ramp_rate_Wm2_yr": -0.45, "duration_yr": 55.0,
                     "heat_capacity": 25.0, "mz_n_samples": 4000, "mz_max_lag": 30},
            enso_dde={"a": 1.0, "b": 2.0, "c": 1.0, "tau": 0.85, "t_end": 45.0, "dt": 0.02},
            delayed_ebm={"tau_ice_yr": 8.0, "tau_permafrost_yr": 15.0, "df_ext": 3.7, "t_end_yr": 80.0},
            return_series=False,
        )
        all_responses.append(("op9_masking_dde", r_mask))
        assert_(
            "9.1 analyze_climate_masking_and_dde: out-of-equilibrium masking, ENSO limit cycle & delayed EBM",
            r_mask["masking"]["crossed_equilibrium_fold"] is True
            and r_mask["masking"]["committed_tipping_flag"] is True
            and r_mask["masking"]["peak_ews_masking_index"] > 0.1
            and r_mask["masking"]["linear_mz"]["fast_block_hurwitz"] is True
            and r_mask["enso_dde"]["supercritical_oscillation"] is True
            and r_mask["enso_dde"]["estimated_period"] > 2.0
            and r_mask["delayed_ebm"]["final_state"] > 15.0,
            (r_mask["masking"]["crossed_equilibrium_fold"], r_mask["masking"]["peak_ews_masking_index"],
             r_mask["enso_dde"], r_mask["delayed_ebm"]),
        )

        # 10. analyze_field_spatial_rg (climate::renormalization)
        lat_g = np.linspace(-85.0, 85.0, 32)
        lon_g = np.linspace(0.0, 360.0, 64, endpoint=False)
        LAT, LON = np.meshgrid(np.deg2rad(lat_g), np.deg2rad(lon_g), indexing="ij")
        syn_grid = np.cos(2.0 * LAT) * np.sin(3.0 * LON) + 0.5 * np.sin(LAT) * np.cos(LON)
        r_srg = sess.analyze_field_spatial_rg(
            mode="spatial", grid=syn_grid.tolist(), lat_deg=lat_g.tolist(), block_sizes=[1, 2, 4, 8]
        )
        all_responses.append(("op10_spatial_rg", r_srg))
        assert_(
            "10.1 analyze_field_spatial_rg (spatial): exact cos(phi) mean conservation & Umegaki DPI monotonicity",
            r_srg["used_latitude_weights"] is True
            and r_srg["max_mean_conservation_error"] < 1e-12
            and r_srg["dpi_monotone_ok"] is True
            and r_srg["correlation_length_xi"] > 1.0
            and len(r_srg["scales"]) == 4,
            {k: r_srg[k] for k in ("max_mean_conservation_error", "dpi_monotone_ok", "correlation_length_xi", "critical_opalescence_ratio")},
        )

        # Teleconnection network LRG on 2-cluster synthetic series
        t_ax = np.linspace(0.0, 20.0, 120)
        m1, m2 = np.sin(t_ax), np.cos(1.7 * t_ax)
        net_series = [
            (m1 + 0.15 * rng.normal(size=120)).tolist() if i < 6 else (m2 + 0.15 * rng.normal(size=120)).tolist()
            for i in range(12)
        ]
        r_nrg = sess.analyze_field_spatial_rg(mode="network", anomaly_series=net_series, corr_threshold=0.1)
        all_responses.append(("op10_network_lrg", r_nrg))
        assert_(
            "10.2 analyze_field_spatial_rg (network): detects teleconnection specific-heat peak & super-regions",
            r_nrg["n_nodes"] == 12
            and r_nrg["semigroup_composition_error"] < 1e-10
            and r_nrg["max_specific_heat"] > 0.05
            and r_nrg["n_super_regions"] >= 2,
            {k: r_nrg[k] for k in ("characteristic_tau", "max_specific_heat", "n_super_regions", "semigroup_composition_error")},
        )

        # 11. analyze_spectral_climate_rg (climate::renormalization)
        r_spec3 = sess.analyze_spectral_climate_rg(dimension=3.0, D0=1.0, r0=0.2, u0=0.6, sigma=1.0, l_max=2.5, n_steps=100, return_flow=True)
        r_spec4 = sess.analyze_spectral_climate_rg(dimension=4.0, D0=1.0, r0=0.2, u0=0.6, sigma=1.0, l_max=2.5, n_steps=60, return_flow=False)
        all_responses.extend([("op11_spec3", r_spec3), ("op11_spec4", r_spec4)])
        assert_(
            "11.1 analyze_spectral_climate_rg: 3D Wilson-Fisher vs 4D Gaussian, exact Fisher/Rushbrooke & klimax::rg cross-check",
            r_spec3["is_wilson_fisher_regime"] is True
            and r_spec3["nu"] > 0.55
            and r_spec3["fisher_residual"] < 1e-12
            and r_spec3["rushbrooke_residual"] < 1e-12
            and r_spec3["wf_g_star_diff"] < 1e-5
            and r_spec3["diffusivity_enhancement_ratio"] >= 1.0
            and r_spec4["is_wilson_fisher_regime"] is False
            and abs(r_spec4["nu"] - 0.5) < 1e-10,
            (r_spec3["nu"], r_spec3["wf_g_star_diff"], r_spec3["fisher_residual"], r_spec4["nu"]),
        )

        # 12. evaluate_predictability_and_subgrid (climate::predictability)
        n_obs = 250
        y_true = rng.normal(0.0, 2.0, n_obs)
        ens_mem = (y_true[:, None] * 0.8 + rng.normal(0.0, 1.2, (n_obs, 15))).tolist()
        r_ens = sess.evaluate_predictability_and_subgrid(
            mode="ensemble_skill", ensemble_members=ens_mem, observations=y_true.tolist(), event_threshold=0.5
        )
        all_responses.append(("op12_ens", r_ens))
        assert_(
            "12.1 evaluate_predictability_and_subgrid (ensemble_skill): exact Murphy identity (<1e-13) & positive BSS",
            r_ens["brier_murphy"]["murphy_identity_error"] < 1e-13
            and r_ens["brier_murphy"]["exact_decomposition_error"] < 1e-13
            and r_ens["brier_skill_score"] > 0.2
            and r_ens["mean_crps"] > 0.0,
            r_ens["brier_murphy"],
        )

        # Lorenz-96 chaotic predictability (K=8, F=8 fast check)
        r_l96 = sess.evaluate_predictability_and_subgrid(
            mode="chaotic_lorenz96", K=8, J=0, F=8.0, spinup_time=10.0, integration_time=30.0,
            n_bred_vectors=4, bred_cycles=25, seed=2026019501
        )
        all_responses.append(("op12_l96", r_l96))
        assert_(
            "12.2 evaluate_predictability_and_subgrid (chaotic_lorenz96): chaotic lambda_1 > 1, div=-8, D_KY > 4",
            r_l96["is_chaotic"] is True
            and r_l96["max_lyapunov"] > 1.0
            and r_l96["divergence_error"] < 0.2
            and 4.0 < r_l96["kaplan_yorke_dim"] < 6.5
            and r_l96["bred_vector_growth_rate"] > 0.5,
            {k: r_l96[k] for k in ("max_lyapunov", "sum_lyapunov", "divergence_error", "kaplan_yorke_dim", "bred_vector_growth_rate")},
        )

        # Renormalized subgrid closure on two-scale Lorenz-96
        r_sub = sess.evaluate_predictability_and_subgrid(
            mode="subgrid_closure", K=8, J=8, F=20.0, spinup_time=8.0, train_time=25.0,
            n_hindcasts=14, n_members=12, forecast_horizon=2.0, n_lead_eval=8, seed=2026019502
        )
        all_responses.append(("op12_subgrid", r_sub))
        assert_(
            "12.3 evaluate_predictability_and_subgrid (subgrid_closure): stochastic-memory closure beats unparam RMSE/CRPS & extends T_pred",
            r_sub["deterministic_r2"] > 0.5
            and r_sub["rmse_reduction_stoch_vs_unparam"] > 0.15
            and r_sub["crps_reduction_stoch_vs_unparam"] > 0.20
            and r_sub["horizon_gain_stoch_vs_unparam"] > 0.20,
            {k: r_sub[k] for k in ("deterministic_r2", "rmse_reduction_stoch_vs_unparam", "crps_reduction_stoch_vs_unparam", "horizon_gain_stoch_vs_unparam")},
        )

        # Determinism check (exact bit-for-bit reproducibility with fixed seed)
        r_det_a = sess.analyze_tipping_and_basins(basin_stability={"n_samples": 120, "seed": 7777})
        r_det_b = sess.analyze_tipping_and_basins(basin_stability={"n_samples": 120, "seed": 7777})
        assert_(
            "13.1 Determinism: identical seed produces bit-for-bit identical stochastic outputs",
            r_det_a == r_det_b,
            (r_det_a, r_det_b),
        )

        # Strict invalid-input error guards (also verifying --serve session stays alive!)
        _expect_error("13.2 Guard: unknown op raises EngineError", lambda: sess.ask("unknown_op_xyz"))
        _expect_error("13.3 Guard: negative DDE delay raises EngineError",
                      lambda: sess.solve_dde_memory(mode="dde", delays=[-0.5]))
        _expect_error("13.4 Guard: unknown mode in solve_dde_memory raises EngineError",
                      lambda: sess.solve_dde_memory(mode="invalid_mode"))
        _expect_error("13.5 Guard: non-positive dt in empirical MZ raises EngineError",
                      lambda: sess.extract_mori_zwanzig_kernel(mode="empirical", x_series=[1.0]*30, dt=-1.0))
        _expect_error("13.6 Guard: invalid CO2 <= 0 in climate potential raises EngineError",
                      lambda: sess.reconstruct_climate_potential(mode="analytical", co2_ppm=-10.0))
        _expect_error("13.7 Guard: invalid negative H2O in thermodynamic metric raises EngineError",
                      lambda: sess.compute_thermodynamic_metric(state={"T_C": 14.0, "co2_ppm": 280.0, "ch4_ppb": 722.0, "h2o_gkg": -1.0}))
        _expect_error("13.8 Guard: too-short EWS series raises EngineError",
                      lambda: sess.analyze_tipping_and_basins(ews={"x_series": [1.0, 2.0, 3.0]}))
        _expect_error("13.9 Guard: unknown Turing preset raises EngineError",
                      lambda: sess.analyze_spherical_turing_patterns(preset="bogus_kinetics"))
        _expect_error("13.10 Guard: invalid negative C_m in multiscale memory raises EngineError",
                      lambda: sess.simulate_multiscale_climate_memory(C_m=-5.0))
        _expect_error("13.11 Guard: mismatched lat_deg length in spatial RG raises EngineError",
                      lambda: sess.analyze_field_spatial_rg(mode="spatial", grid=[[1, 2], [3, 4]], lat_deg=[0.0]))
        _expect_error("13.12 Guard: NaN value in request raises EngineError",
                      lambda: sess.analyze_spectral_climate_rg(dimension=float("nan")))
        _expect_error("13.13 Guard: mismatched Brier probs/outcomes length raises EngineError",
                      lambda: sess.evaluate_predictability_and_subgrid(mode="brier_murphy", probs=[0.2, 0.8], outcomes=[1]))

        # ====================================================================
        # PART II: LIVE REAL-DATA BENCHMARKS ON LOCAL ON-DISK ARCHIVES
        # ====================================================================

        # --------------------------------------------------------------------
        # Benchmark A: ERA5 1950-2022 + CMIP6 SSP1-2.6 / SSP5-8.5
        # --------------------------------------------------------------------
        assert_("A.0 ERA5/CMIP6 zip archive exists on disk", ERA5_ZIP.is_file(), ERA5_ZIP)
        with zipfile.ZipFile(ERA5_ZIP, "r") as zf:
            era5_ann = json.loads(zf.read("WB_CCKP_ERA5_Annual_1950_2022_tas.json"))["data"]
            era5_mon = json.loads(zf.read("WB_CCKP_ERA5_Monthly_1950_2022_tas.json"))["data"]
            cmip_126 = json.loads(zf.read("WB_CCKP_CMIP6_SSP126_2015_2100_tas.json"))["data"]
            cmip_585 = json.loads(zf.read("WB_CCKP_CMIP6_SSP585_2015_2100_tas.json"))["data"]

        ann_years = sorted(next(iter(era5_ann.values())).keys())
        era5_global_ann = [
            float(np.mean([c[y] for c in era5_ann.values() if isinstance(c.get(y), (int, float))]))
            for y in ann_years
        ]
        # Empirical quasi-potential shift between early era (1950-1985) and recent era (1986-2022)
        qp_early = sess.reconstruct_climate_potential(
            mode="empirical", samples=era5_global_ann[:36], noise_sigma=0.35, n_grid=121, return_grids=False
        )
        qp_late = sess.reconstruct_climate_potential(
            mode="empirical", samples=era5_global_ann[36:], noise_sigma=0.35, n_grid=121, return_grids=False
        )
        all_responses.extend([("real_era5_qp_early", qp_early), ("real_era5_qp_late", qp_late)])
        early_well = float(qp_early["well_positions"][0])
        late_well = float(qp_late["well_positions"][-1])
        assert_(
            "A.1 ERA5 1950-2022: empirical quasi-potential equilibrium well shifts warmer (> +0.5 C)",
            qp_early["ok"] is True and qp_late["ok"] is True and (late_well - early_well) > 0.5,
            (early_well, late_well, late_well - early_well),
        )

        # Monthly deseasonalized ERA5 global temperature anomalies (1950-01 .. 2022-12, 876 months)
        mon_keys = sorted(next(iter(era5_mon.values())).keys())
        era5_global_mon = np.array([
            float(np.mean([c[m] for c in era5_mon.values() if isinstance(c.get(m), (int, float))]))
            for m in mon_keys
        ])
        # Remove 1950-1980 monthly climatology
        clim_12 = np.array([era5_global_mon[mo::12][:31].mean() for mo in range(12)])
        era5_mon_anom = np.array([era5_global_mon[i] - clim_12[i % 12] for i in range(len(era5_global_mon))])
        # Linearly detrended monthly anomalies for stationary Mori-Zwanzig memory kernel
        t_idx = np.arange(len(era5_mon_anom), dtype=float)
        slope_m, inter_m = np.polyfit(t_idx, era5_mon_anom, 1)
        era5_mon_detr = era5_mon_anom - (slope_m * t_idx + inter_m)

        era5_ews = sess.analyze_tipping_and_basins(
            ews={"x_series": era5_mon_anom.tolist(), "dt": 1.0 / 12.0, "window_size": 240, "window_stride": 12, "return_series": False}
        )
        era5_mz = sess.extract_mori_zwanzig_kernel(
            mode="empirical", x_series=era5_mon_detr.tolist(), dt=1.0 / 12.0, max_lag=36,
            tikhonov_lambda=5e-3, smoothness_lambda=2e-2
        )
        all_responses.extend([("real_era5_ews", era5_ews), ("real_era5_mz", era5_mz)])
        assert_(
            "A.2 ERA5 876-month anomalies: rolling tipping-point EWS & Mori-Zwanzig memory kernel extracted",
            era5_ews["ews"]["ok"] is True
            and era5_ews["ews"]["n_windows"] > 40
            and era5_mz["ok"] is True
            and era5_mz["tau_mem"] > 0.05
            and 0.0 < era5_mz["non_markovianity_index"] < 1.0
            and era5_mz["orthogonality_residual"] < 0.08,
            (era5_ews["ews"]["kendall_ar1"], era5_ews["ews"]["kendall_variance"],
             era5_mz["tau_mem"], era5_mz["non_markovianity_index"], era5_mz["orthogonality_residual"]),
        )

        # CMIP6 SSP1-2.6 vs SSP5-8.5 2015-2100 comparison with 4-timescale memory model
        cmip_years = sorted(next(iter(cmip_126.values())).keys())
        s126_mean = [float(np.mean([c[y] for c in cmip_126.values() if isinstance(c.get(y), (int, float))])) for y in cmip_years]
        s585_mean = [float(np.mean([c[y] for c in cmip_585.values() if isinstance(c.get(y), (int, float))])) for y in cmip_years]
        cmip_dT_126 = float(np.mean(s126_mean[-10:]) - np.mean(s126_mean[:10]))
        cmip_dT_585 = float(np.mean(s585_mean[-10:]) - np.mean(s585_mean[:10]))

        mem_low = sess.simulate_multiscale_climate_memory(
            emission_rate_gtc_yr=6.5, emission_duration_yr=45.0, post_cessation_yr=100.0, return_series=False
        )
        mem_high = sess.simulate_multiscale_climate_memory(
            emission_rate_gtc_yr=22.0, emission_duration_yr=100.0, post_cessation_yr=100.0, return_series=False
        )
        all_responses.extend([("real_cmip_low", mem_low), ("real_cmip_high", mem_high)])
        assert_(
            "A.3 CMIP6 SSP1-2.6 vs SSP5-8.5: 4-timescale memory reproduces strong low-vs-high warming divergence & ZEC",
            cmip_dT_585 > 4.0 * cmip_dT_126
            and mem_high["T_at_cessation_K"] > 3.0 * mem_low["T_at_cessation_K"]
            and mem_high["committed_warming_const_conc_K"] > mem_low["committed_warming_const_conc_K"]
            and abs(mem_low["zec_50yr_K"]) < 0.5,
            (cmip_dT_126, cmip_dT_585, mem_low["T_at_cessation_K"], mem_high["T_at_cessation_K"], mem_low["zec_50yr_K"]),
        )

        # Country-level ERA5 teleconnection network LRG (32 globally distributed countries, detrended 1950-2022)
        target_isos = [
            "USA", "CAN", "MEX", "BRA", "ARG", "CHL", "PER", "COL",
            "GBR", "FRA", "DEU", "ESP", "ITA", "NOR", "SWE", "POL",
            "RUS", "IND", "CHN", "JPN", "KOR", "IDN", "AUS", "NZL",
            "ZAF", "EGY", "NGA", "KEN", "ETH", "SAU", "TUR", "GRL",
        ]
        country_series = []
        used_isos = []
        y_ax = np.arange(len(ann_years), dtype=float)
        for iso in target_isos:
            if iso in era5_ann:
                vals = [era5_ann[iso].get(y) for y in ann_years]
                if all(isinstance(v, (int, float)) for v in vals):
                    arr = np.array(vals, dtype=float)
                    sl, ic = np.polyfit(y_ax, arr, 1)
                    country_series.append((arr - (sl * y_ax + ic)).tolist())
                    used_isos.append(iso)
        era5_lrg = sess.analyze_field_spatial_rg(
            mode="network", anomaly_series=country_series, corr_threshold=0.15, soft_power=1.0
        )
        all_responses.append(("real_era5_lrg", era5_lrg))
        assert_(
            "A.4 ERA5 32-country teleconnection LRG detects specific-heat scale transitions & Kadanoff super-regions",
            len(used_isos) >= 30
            and era5_lrg["max_specific_heat"] > 0.05
            and era5_lrg["characteristic_tau"] > 0.0
            and era5_lrg["semigroup_composition_error"] < 1e-10
            and 1 <= era5_lrg["n_super_regions"] < len(used_isos)
            and 1.0 < era5_lrg["correlation_effective_rank"] < len(used_isos),
            {k: era5_lrg[k] for k in ("n_nodes", "network_density", "characteristic_tau", "max_specific_heat", "n_super_regions", "correlation_effective_rank", "semigroup_composition_error")},
        )

        benchmark_summary["era5_cmip6"] = {
            "n_countries_total": len(era5_ann),
            "era5_annual_warming_1950s_to_2010s_C": round(float(np.mean(era5_global_ann[-10:]) - np.mean(era5_global_ann[:10])), 4),
            "quasipotential_well_early_C": round(early_well, 4),
            "quasipotential_well_late_C": round(late_well, 4),
            "quasipotential_shift_C": round(late_well - early_well, 4),
            "ews_n_windows": era5_ews["ews"]["n_windows"],
            "ews_kendall_ar1_tau": round(era5_ews["ews"]["kendall_ar1"]["tau"], 4),
            "ews_kendall_variance_tau": round(era5_ews["ews"]["kendall_variance"]["tau"], 4),
            "era5_monthly_mz_tau_mem_yr": round(era5_mz["tau_mem"], 4),
            "era5_monthly_mz_eta_nm": round(era5_mz["non_markovianity_index"], 4),
            "era5_monthly_mz_orthogonality_residual": round(era5_mz["orthogonality_residual"], 5),
            "cmip6_ssp126_warming_2015_2100_C": round(cmip_dT_126, 4),
            "cmip6_ssp585_warming_2015_2100_C": round(cmip_dT_585, 4),
            "multiscale_ecs_K": round(mem_low["ecs_K"], 4),
            "multiscale_tcr_K": round(mem_low["tcr_K"], 4),
            "multiscale_rwf": round(mem_low["rwf"], 4),
            "multiscale_low_T_cess_K": round(mem_low["T_at_cessation_K"], 4),
            "multiscale_high_T_cess_K": round(mem_high["T_at_cessation_K"], 4),
            "multiscale_low_zec50_K": round(mem_low["zec_50yr_K"], 4),
            "teleconnection_lrg_n_countries": era5_lrg["n_nodes"],
            "teleconnection_lrg_density": round(era5_lrg["network_density"], 4),
            "teleconnection_lrg_tau_star": round(era5_lrg["characteristic_tau"], 4),
            "teleconnection_lrg_max_C": round(era5_lrg["max_specific_heat"], 4),
            "teleconnection_lrg_super_regions": era5_lrg["n_super_regions"],
            "teleconnection_lrg_corr_eff_rank": round(era5_lrg["correlation_effective_rank"], 4),
            "teleconnection_lrg_semigroup_err": era5_lrg["semigroup_composition_error"],
        }

        # --------------------------------------------------------------------
        # Benchmark B: NOAA OISST v2.1 360x720 Spatial Block-Spin RG & Spherical PDE
        # --------------------------------------------------------------------
        oisst_meta, oisst_raw = _load_field_product("fields-oisst-latest")
        sst_full = _read_field_slice(oisst_meta, oisst_raw, "sst", 0)
        anom_full = _read_field_slice(oisst_meta, oisst_raw, "anom", 0)
        ice_full = _read_field_slice(oisst_meta, oisst_raw, "ice", 0)
        assert_("B.0 NOAA OISST v2.1 loads exact 360x720 global grid", sst_full.shape == (360, 720), sst_full.shape)

        # Clean 2x2 area-coarsened 180x360 (1 deg) anomaly grid (filling land with ocean anomaly mean so global anomaly mean is preserved)
        anom_blocks = anom_full.reshape(180, 2, 360, 2)
        valid_cnt = np.sum(np.isfinite(anom_blocks), axis=(1, 3))
        block_sum = np.sum(np.where(np.isfinite(anom_blocks), anom_blocks, 0.0), axis=(1, 3))
        anom_1deg = np.where(valid_cnt > 0, block_sum / np.maximum(valid_cnt, 1), np.nan)
        ocean_anom_mean = float(np.mean(anom_1deg[valid_cnt > 0]))
        anom_filled = np.where(np.isfinite(anom_1deg), anom_1deg, ocean_anom_mean)
        lat_oisst_1deg = (89.375 - np.arange(180) * 1.0).tolist()

        oisst_rg = sess.analyze_field_spatial_rg(
            mode="spatial", grid=anom_filled.tolist(), lat_deg=lat_oisst_1deg,
            block_sizes=[1, 2, 4, 8, 12, 24], periodic_lon=True, max_corr_lag=24
        )
        all_responses.append(("real_oisst_rg", oisst_rg))
        chi_b1 = oisst_rg["scales"][0]["susceptibility"]
        chi_max = max(s["susceptibility"] for s in oisst_rg["scales"])
        assert_(
            "B.1 NOAA OISST v2.1: cos(phi) 2D block-spin RG conserves mean (<1e-12), DPI monotone & coherent chi(b) growth",
            oisst_rg["used_latitude_weights"] is True
            and oisst_rg["max_mean_conservation_error"] < 1e-12
            and oisst_rg["dpi_monotone_ok"] is True
            and oisst_rg["correlation_length_xi"] > 3.0
            and chi_max > 25.0 * chi_b1,
            {k: oisst_rg[k] for k in ("global_mean", "global_variance", "max_mean_conservation_error", "correlation_length_xi", "critical_opalescence_ratio", "susceptibility_ratio_max_to_base", "dpi_monotone_ok")},
        )

        # Observed OISST zonal SST & sea-ice edge comparison vs spherical geochem PDE at modern CO2=425 ppm
        lat_full = 89.625 - np.arange(360) * 0.5
        sst_valid = np.sum(np.isfinite(sst_full), axis=1)
        zonal_sst = np.where(
            sst_valid > 0,
            np.sum(np.where(np.isfinite(sst_full), sst_full, 0.0), axis=1) / np.maximum(sst_valid, 1),
            np.nan,
        )
        eq_mask = (np.abs(lat_full) <= 5.0) & (sst_valid > 0)
        oisst_eq_T = float(np.mean(zonal_sst[eq_mask]))
        nh_ice_frac = np.nanmean(np.where(np.isfinite(ice_full), ice_full >= 0.15, False), axis=1)
        nh_ice_lats = lat_full[(lat_full > 40.0) & (nh_ice_frac > 0.15)]
        oisst_nh_ice_edge = float(np.min(nh_ice_lats)) if len(nh_ice_lats) else 90.0

        pde_2026 = sess.simulate_spherical_geochem_climate(
            mode="pde", n_lat=45, t_end_yr=45.0, dt_yr=0.25, co2_init_ppm=425.0,
            ch4_init_ppb=1920.0, compute_polar_amplification=True, return_profiles=False
        )
        all_responses.append(("real_oisst_pde", pde_2026))
        assert_(
            "B.2 NOAA OISST v2.1 vs Spherical Geochem PDE: equatorial T & NH ice-edge latitude physically consistent",
            abs(pde_2026["equator_T"] - oisst_eq_T) < 6.0
            and abs(pde_2026["ice_edge_latitude_deg"] - oisst_nh_ice_edge) < 20.0
            and pde_2026["mass_conservation_residual"] < 1e-12,
            (oisst_eq_T, pde_2026["equator_T"], oisst_nh_ice_edge, pde_2026["ice_edge_latitude_deg"]),
        )

        benchmark_summary["noaa_oisst"] = {
            "grid_native": "360x720",
            "grid_rg": "180x360",
            "date": oisst_meta["times"][0],
            "global_sst_mean_C": round(float(np.nanmean(sst_full)), 4),
            "global_anom_mean_C": round(oisst_rg["global_mean"], 4),
            "global_anom_var_C2": round(oisst_rg["global_variance"], 4),
            "correlation_length_xi_deg": round(oisst_rg["correlation_length_xi"], 4),
            "critical_opalescence_xi_over_L": round(oisst_rg["critical_opalescence_ratio"], 5),
            "susceptibility_gain_max": round(oisst_rg["susceptibility_ratio_max_to_base"], 3),
            "variance_exponent_zeta": round(oisst_rg["variance_scaling_exponent_zeta"], 4),
            "dpi_monotone_ok": oisst_rg["dpi_monotone_ok"],
            "mean_conservation_err": oisst_rg["max_mean_conservation_error"],
            "oisst_equator_sst_C": round(oisst_eq_T, 3),
            "spherical_pde_equator_T_C": round(pde_2026["equator_T"], 3),
            "oisst_nh_ice_edge_deg": round(oisst_nh_ice_edge, 2),
            "spherical_pde_ice_edge_deg": round(pde_2026["ice_edge_latitude_deg"], 2),
            "spherical_pde_polar_amp": round(pde_2026["polar_amplification_factor"], 3),
        }

        # --------------------------------------------------------------------
        # Benchmark C: ECMWF IFS vs. ECMWF AIFS vs. NOAA AIGEFS vs. ECMWF ENS
        # --------------------------------------------------------------------
        ifs_m, ifs_b = _load_field_product("fields-ecmwf-ifs-forecast")
        aifs_m, aifs_b = _load_field_product("fields-ecmwf-aifs-forecast")
        aigefs_m, aigefs_b = _load_field_product("fields-aigefs-forecast")
        ens_m, ens_b = _load_field_product("fields-ecmwf-ens-probabilities")

        # C.1 Head-to-head 1D zonal (45N, n_lon=360) & 2D global (91x180) Spectral Error Cascade: IFS vs AIFS
        lead_indices = [1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20]  # 6h .. 120h (in days)
        lead_days = [ti * 0.25 for ti in lead_indices]
        lat45_idx = 45  # lat0 = 90.0, dlat = 1.0 -> index 45 is exact 45 deg N

        ifs_gh_1d, aifs_gh_1d = [], []
        ifs_t2m_1d, aifs_t2m_1d = [], []
        ifs_gh_2d, aifs_gh_2d = [], []
        ifs_aifs_rmse_gh = []
        for ti in lead_indices:
            g_ifs = _read_field_slice(ifs_m, ifs_b, "gh@500hPa", ti)
            g_aifs = _read_field_slice(aifs_m, aifs_b, "gh@500hPa", ti)
            t_ifs = _read_field_slice(ifs_m, ifs_b, "t@2m", ti)
            t_aifs = _read_field_slice(aifs_m, aifs_b, "t@2m", ti)
            # Remove zonal mean so k=0 doesn't dominate
            ifs_gh_1d.append((g_ifs[lat45_idx] - g_ifs[lat45_idx].mean()).tolist())
            aifs_gh_1d.append((g_aifs[lat45_idx] - g_aifs[lat45_idx].mean()).tolist())
            ifs_t2m_1d.append((t_ifs[lat45_idx] - t_ifs[lat45_idx].mean()).tolist())
            aifs_t2m_1d.append((t_aifs[lat45_idx] - t_aifs[lat45_idx].mean()).tolist())
            # 2D global (2-deg stride 91x180) baroclinic eddy height Z500* = Z500 - zonal_mean(Z500)
            g_ifs_2 = g_ifs[::2, ::2]
            g_aifs_2 = g_aifs[::2, ::2]
            ifs_gh_2d.append((g_ifs_2 - g_ifs_2.mean(axis=1, keepdims=True)).tolist())
            aifs_gh_2d.append((g_aifs_2 - g_aifs_2.mean(axis=1, keepdims=True)).tolist())
            ifs_aifs_rmse_gh.append(float(np.sqrt(np.mean((g_ifs - g_aifs) ** 2))))

        casc_gh_1d = sess.evaluate_predictability_and_subgrid(
            mode="spectral_cascade_1d", lead_times=lead_days,
            truth_by_lead=ifs_gh_1d, forecast_by_lead=aifs_gh_1d,
            gamma_sat=0.25, inertial_k_min=6, inertial_k_max=30, return_spectra=False
        )
        casc_t2m_1d = sess.evaluate_predictability_and_subgrid(
            mode="spectral_cascade_1d", lead_times=lead_days,
            truth_by_lead=ifs_t2m_1d, forecast_by_lead=aifs_t2m_1d,
            gamma_sat=0.25, inertial_k_min=6, inertial_k_max=30, return_spectra=False
        )
        casc_gh_2d = sess.evaluate_predictability_and_subgrid(
            mode="spectral_cascade_2d", lead_times=lead_days[::2],
            truth_2d_by_lead=ifs_gh_2d[::2], forecast_2d_by_lead=aifs_gh_2d[::2],
            gamma_sat=0.25, inertial_k_min=5, inertial_k_max=20, return_spectra=False
        )
        lorenz_ifs_aifs = sess.evaluate_predictability_and_subgrid(
            mode="lorenz_growth", lead_times=lead_days, rmse_curve=ifs_aifs_rmse_gh
        )
        all_responses.extend([
            ("real_casc_gh_1d", casc_gh_1d),
            ("real_casc_t2m_1d", casc_t2m_1d),
            ("real_casc_gh_2d", casc_gh_2d),
            ("real_lorenz_ifs_aifs", lorenz_ifs_aifs),
        ])
        assert_(
            "C.1 ECMWF IFS vs AIFS gh@500hPa (1D 360-pt Bluestein FFT): Parseval exact, enstrophy slope < -2.3 & upscale cascade",
            casc_gh_1d["parseval_max_error"] < 1e-8
            and casc_gh_1d["inertial_slope"] < -2.3
            and casc_gh_1d["upscale_cascade_speed"] > 0.0
            and casc_gh_1d["leads"][-1]["total_error_energy"] > 10.0 * casc_gh_1d["leads"][0]["total_error_energy"],
            (casc_gh_1d["parseval_max_error"], casc_gh_1d["inertial_slope"], casc_gh_1d["upscale_cascade_speed"],
             casc_gh_1d["leads"][0]["saturation_wavenumber"], casc_gh_1d["leads"][-1]["saturation_wavenumber"]),
        )
        assert_(
            "C.2 ECMWF IFS vs AIFS t@2m 1D + gh@500hPa 2D baroclinic-eddy upscale cascade & Lorenz fit (R^2 > 0.98)",
            casc_t2m_1d["parseval_max_error"] < 1e-9
            and casc_gh_2d["parseval_max_error"] < 1e-8
            and casc_gh_2d["upscale_cascade_speed"] > 3.0
            and casc_gh_2d["leads"][-1]["saturation_wavenumber"] < 0.3 * casc_gh_2d["leads"][0]["saturation_wavenumber"]
            and lorenz_ifs_aifs["r_squared"] > 0.98
            and lorenz_ifs_aifs["lambda"] > 0.1,
            (casc_t2m_1d["upscale_cascade_speed"], casc_gh_2d["upscale_cascade_speed"],
             casc_gh_2d["leads"][0]["saturation_wavenumber"], casc_gh_2d["leads"][-1]["saturation_wavenumber"],
             lorenz_ifs_aifs["r_squared"], lorenz_ifs_aifs["lambda"], lorenz_ifs_aifs["predictability_horizon"]),
        )

        # C.2 NOAA AIGEFS verified against ECMWF IFS (multi-lead Gaussian CRPS, SSR, ACC & T_pred)
        ifs_tmap = {t: i for i, t in enumerate(ifs_m["times"])}
        aigefs_shared = [(ai, ifs_tmap[t], t) for ai, t in enumerate(aigefs_m["times"]) if t in ifs_tmap]
        # Take every 2nd shared lead (12h spacing, 9 leads from 18h to 114h/120h) on 6-deg global grid (~1800 pts/lead)
        chosen_aigefs = aigefs_shared[::2]
        aigefs_lead_days = [(ii * 6.0) / 24.0 for _, ii, _ in chosen_aigefs]
        means_gh_bl, stds_gh_bl, obs_gh_bl = [], [], []
        means_t2_bl, stds_t2_bl, obs_t2_bl = [], [], []
        for ai, ii, _ in chosen_aigefs:
            m_gh = _read_field_slice(aigefs_m, aigefs_b, "Geopotential_height_isobaric_unweightedMean@500hPa", ai)[::6, ::6]
            s_gh = _read_field_slice(aigefs_m, aigefs_b, "Geopotential_height_isobaric_stdDev@500hPa", ai)[::6, ::6]
            o_gh = _read_field_slice(ifs_m, ifs_b, "gh@500hPa", ii)[::6, ::6]
            means_gh_bl.append(m_gh.ravel().tolist())
            stds_gh_bl.append(s_gh.ravel().tolist())
            obs_gh_bl.append(o_gh.ravel().tolist())

            m_t2 = _read_field_slice(aigefs_m, aigefs_b, "Temperature_height_above_ground_unweightedMean@2m", ai)[::6, ::6]
            s_t2 = _read_field_slice(aigefs_m, aigefs_b, "Temperature_height_above_ground_stdDev@2m", ai)[::6, ::6]
            o_t2 = _read_field_slice(ifs_m, ifs_b, "t@2m", ii)[::6, ::6]
            means_t2_bl.append(m_t2.ravel().tolist())
            stds_t2_bl.append(s_t2.ravel().tolist())
            obs_t2_bl.append(o_t2.ravel().tolist())

        aigefs_gh_rep = sess.evaluate_predictability_and_subgrid(
            mode="ensemble_skill", lead_times=aigefs_lead_days,
            means_by_lead=means_gh_bl, stddevs_by_lead=stds_gh_bl, observations_by_lead=obs_gh_bl,
            event_threshold=5500.0, brier_bins=20
        )
        aigefs_t2_rep = sess.evaluate_predictability_and_subgrid(
            mode="ensemble_skill", lead_times=aigefs_lead_days,
            means_by_lead=means_t2_bl, stddevs_by_lead=stds_t2_bl, observations_by_lead=obs_t2_bl,
            event_threshold=288.15, brier_bins=20
        )
        all_responses.extend([("real_aigefs_gh", aigefs_gh_rep), ("real_aigefs_t2", aigefs_t2_rep)])
        assert_(
            "C.3 NOAA AIGEFS vs ECMWF IFS (gh@500hPa & t@2m): multi-lead Gaussian CRPS, SSR in (0.4,1.2) & growing RMSE",
            aigefs_gh_rep["is_parametric_gaussian"] is True
            and aigefs_gh_rep["rmse_by_lead"][-1] > 3.0 * aigefs_gh_rep["rmse_by_lead"][0]
            and aigefs_gh_rep["crps_by_lead"][-1] > 3.0 * aigefs_gh_rep["crps_by_lead"][0]
            and 0.5 < aigefs_gh_rep["mean_ssr"] < 1.1
            and aigefs_gh_rep["mean_acc"] > 0.95
            and aigefs_t2_rep["mean_crps"] > 0.3,
            (aigefs_gh_rep["rmse_by_lead"][0], aigefs_gh_rep["rmse_by_lead"][-1],
             aigefs_gh_rep["mean_crps"], aigefs_gh_rep["mean_ssr"], aigefs_t2_rep["mean_crps"]),
        )

        # C.3 ECMWF ENS Exceedance Probabilities (`ptsa_gt_1stdev@850hPa`) Brier Score & Murphy Decomposition
        ens_shared = [(ei, ifs_tmap[t], t) for ei, t in enumerate(ens_m["times"]) if t in ifs_tmap]
        ens_probs_all: list[float] = []
        ens_outcomes_all: list[int] = []
        for ei, ii, _ in ens_shared:
            p_grid = (_read_field_slice(ens_m, ens_b, "ptsa_gt_1stdev@850hPa", ei) / 100.0)[::4, ::4]
            t850 = _read_field_slice(ifs_m, ifs_b, "t@850hPa", ii)[::4, ::4]
            z_anom = (t850 - np.mean(t850, axis=1, keepdims=True)) / (np.std(t850, axis=1, keepdims=True) + 1e-6)
            o_grid = (z_anom > 1.0).astype(int)
            ens_probs_all.extend(p_grid.ravel().tolist())
            ens_outcomes_all.extend(o_grid.ravel().tolist())

        ens_brier = sess.evaluate_predictability_and_subgrid(
            mode="brier_murphy", probs=ens_probs_all, outcomes=ens_outcomes_all, n_bins=20
        )
        all_responses.append(("real_ens_brier", ens_brier))
        assert_(
            "C.4 ECMWF ENS ptsa_gt_1stdev@850hPa: exact Murphy decomposition (<1e-13) & genuine positive resolution",
            ens_brier["n_samples"] > 20000
            and ens_brier["murphy_identity_error"] < 1e-13
            and ens_brier["exact_decomposition_error"] < 1e-13
            and ens_brier["resolution"] > 0.02
            and 0.0 < ens_brier["brier_score"] < 0.25,
            ens_brier,
        )

        benchmark_summary["nwp_ecmwf_aigefs"] = {
            "run_utc": ifs_m["times"][0],
            "ifs_vs_aifs_gh500_rmse_6h_m": round(ifs_aifs_rmse_gh[0], 3),
            "ifs_vs_aifs_gh500_rmse_120h_m": round(ifs_aifs_rmse_gh[-1], 3),
            "ifs_vs_aifs_gh500_1d_slope": round(casc_gh_1d["inertial_slope"], 3),
            "ifs_vs_aifs_gh500_1d_slope_regime": casc_gh_1d["slope_regime"],
            "ifs_vs_aifs_gh500_1d_ksat_6h": round(casc_gh_1d["leads"][0]["saturation_wavenumber"], 2),
            "ifs_vs_aifs_gh500_1d_ksat_120h": round(casc_gh_1d["leads"][-1]["saturation_wavenumber"], 2),
            "ifs_vs_aifs_gh500_1d_upscale_speed_per_day": round(casc_gh_1d["upscale_cascade_speed"], 3),
            "ifs_vs_aifs_gh500_2d_slope": round(casc_gh_2d["inertial_slope"], 3),
            "ifs_vs_aifs_gh500_2d_ksat_6h": round(casc_gh_2d["leads"][0]["saturation_wavenumber"], 2),
            "ifs_vs_aifs_gh500_2d_ksat_120h": round(casc_gh_2d["leads"][-1]["saturation_wavenumber"], 2),
            "ifs_vs_aifs_gh500_2d_upscale_speed_per_day": round(casc_gh_2d["upscale_cascade_speed"], 3),
            "ifs_vs_aifs_t2m_1d_slope": round(casc_t2m_1d["inertial_slope"], 3),
            "ifs_vs_aifs_lorenz_lambda_per_day": round(lorenz_ifs_aifs["lambda"], 4),
            "ifs_vs_aifs_lorenz_r2": round(lorenz_ifs_aifs["r_squared"], 5),
            "aigefs_vs_ifs_gh500_mean_crps_m": round(aigefs_gh_rep["mean_crps"], 3),
            "aigefs_vs_ifs_gh500_mean_rmse_m": round(aigefs_gh_rep["mean_rmse"], 3),
            "aigefs_vs_ifs_gh500_mean_ssr": round(aigefs_gh_rep["mean_ssr"], 4),
            "aigefs_vs_ifs_gh500_mean_acc": round(aigefs_gh_rep["mean_acc"], 5),
            "aigefs_vs_ifs_gh500_T_pred_days": round(aigefs_gh_rep["predictability_horizon"], 3),
            "aigefs_vs_ifs_t2m_mean_crps_K": round(aigefs_t2_rep["mean_crps"], 3),
            "aigefs_vs_ifs_t2m_mean_ssr": round(aigefs_t2_rep["mean_ssr"], 4),
            "ecmwf_ens_ptsa_n_samples": ens_brier["n_samples"],
            "ecmwf_ens_ptsa_brier_score": round(ens_brier["brier_score"], 5),
            "ecmwf_ens_ptsa_reliability": round(ens_brier["reliability"], 5),
            "ecmwf_ens_ptsa_resolution": round(ens_brier["resolution"], 5),
            "ecmwf_ens_ptsa_uncertainty": round(ens_brier["uncertainty"], 5),
            "ecmwf_ens_ptsa_murphy_err": ens_brier["murphy_identity_error"],
        }

        # --------------------------------------------------------------------
        # Benchmark D: Open-Meteo Melbourne 17-Year Hourly Weather
        # --------------------------------------------------------------------
        assert_("D.0 Melbourne Open-Meteo hourly archive exists on disk", MELBOURNE_HOURLY.is_file(), MELBOURNE_HOURLY)
        om = json.loads(MELBOURNE_HOURLY.read_text(encoding="utf-8"))
        t2m_hr = np.array([v if v is not None else np.nan for v in om["hourly"]["temperature_2m"]], dtype=float)
        n_days = len(t2m_hr) // 24
        daily_t = np.nanmean(t2m_hr[: n_days * 24].reshape(n_days, 24), axis=1)
        # Fill any rare NaN day linearly and subtract annual + semi-annual harmonic climatology
        valid_mask = np.isfinite(daily_t)
        day_ax = np.arange(n_days, dtype=float)
        if not np.all(valid_mask):
            daily_t = np.interp(day_ax, day_ax[valid_mask], daily_t[valid_mask])
        omega_yr = 2.0 * math.pi / 365.2425
        X_harm = np.column_stack([
            np.ones(n_days),
            np.cos(omega_yr * day_ax), np.sin(omega_yr * day_ax),
            np.cos(2.0 * omega_yr * day_ax), np.sin(2.0 * omega_yr * day_ax),
            day_ax / 365.2425,
        ])
        beta_h, *_ = np.linalg.lstsq(X_harm, daily_t, rcond=None)
        melb_anom = daily_t - X_harm @ beta_h

        melb_mz = sess.extract_mori_zwanzig_kernel(
            mode="empirical", x_series=melb_anom.tolist(), dt=1.0, max_lag=25,
            tikhonov_lambda=2e-3, smoothness_lambda=1e-2
        )
        all_responses.append(("real_melb_mz", melb_mz))
        # Compute 1/e synoptic decorrelation horizon from empirical autocorrelation rho(tau)
        rho = melb_mz["autocorrelation"]
        tau_g = melb_mz["tau_grid"]
        inv_e = math.exp(-1.0)
        decorr_days = tau_g[-1]
        for k in range(len(rho) - 1):
            if rho[k] >= inv_e and rho[k + 1] <= inv_e:
                frac = (rho[k] - inv_e) / max(rho[k] - rho[k + 1], 1e-12)
                decorr_days = tau_g[k] + frac * (tau_g[k + 1] - tau_g[k])
                break
        assert_(
            "D.1 Melbourne 17-year daily anomalies: synoptic Mori-Zwanzig memory kernel & multi-day decorrelation horizon",
            melb_mz["ok"] is True
            and n_days > 6000
            and 1.0 < melb_mz["tau_mem"] < 20.0
            and 1.0 < decorr_days < 8.0
            and 0.0 < melb_mz["non_markovianity_index"] < 1.0
            and melb_mz["orthogonality_residual"] < 0.05,
            (n_days, melb_mz["tau_mem"], decorr_days, melb_mz["non_markovianity_index"], melb_mz["orthogonality_residual"]),
        )

        benchmark_summary["melbourne_open_meteo"] = {
            "n_hours": int(len(t2m_hr)),
            "n_days": int(n_days),
            "mean_temp_C": round(float(np.mean(daily_t)), 3),
            "anomaly_std_C": round(float(np.std(melb_anom)), 3),
            "lag1_autocorr": round(float(rho[1]), 4),
            "synoptic_decorrelation_1e_days": round(float(decorr_days), 3),
            "mz_tau_mem_days": round(float(melb_mz["tau_mem"]), 3),
            "mz_non_markovianity_eta_nm": round(float(melb_mz["non_markovianity_index"]), 4),
            "mz_orthogonality_residual": round(float(melb_mz["orthogonality_residual"]), 5),
        }

    # ========================================================================
    # FINAL: Recursive Zero-NaN/Inf Audit & Save Real-Data Summary JSON
    # ========================================================================
    bad = [label for label, resp in all_responses if not _all_finite_json(resp)]
    assert_(
        f"Z.1 Recursive zero-NaN/Inf audit across all {len(all_responses)} API responses",
        len(bad) == 0,
        bad,
    )

    SUMMARY_PATH.parent.mkdir(parents=True, exist_ok=True)
    SUMMARY_PATH.write_text(json.dumps(benchmark_summary, indent=2) + "\n", encoding="utf-8")
    assert_("Z.2 Real-data benchmark summary JSON written cleanly", SUMMARY_PATH.is_file(), SUMMARY_PATH)

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "benchmark_summary_path": str(SUMMARY_PATH),
                "real_data_benchmarks": benchmark_summary,
            },
            indent=2,
            ensure_ascii=False,
        ),
        flush=True,
    )
    return 0 if FAILED == 0 else 1


if __name__ == "__main__":
    raise SystemExit(run_all())
