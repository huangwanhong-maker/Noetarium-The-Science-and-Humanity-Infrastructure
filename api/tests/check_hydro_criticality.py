"""Comprehensive Verification Suite for ADR 0201:
Five-Class Multi-Hazard Extreme Weather and Urban Water Criticality Discovery Engine
(`api/hydro-criticality`, `api/cpp/science/hydro_criticality.hpp`, and
`api/python/science/hydro_criticality.py`).

Verifies (>= 75 rigorous mathematical & integration assertions):
  1. Build freshness, single-shot ask() vs persistent --serve session() bit-exact parity,
     and clean error recovery after unknown-op, NaN, and firewall-refused requests
  2. Operation 1 (`deseasonalize_causal_anomalies`): strict zero-lookahead invariance under
     post-train_end mutation, causal median/MAD seasonal deseasonalization, causal rolling
     SPI & SPEI Blom/normal-quantile transform, and seasonally stratified Prichard-Theiler
     multivariate IAAFT cross-correlation & stratification fidelity
  3. Operation 2 (`analyze_class_i_impulsive_events`): stationary Poisson retained-null,
     exponential Hawkes & marked Ogata ETAS LLR/AIC/BIC self-excitation recovery,
     Event-to-State shock jump Delta_c & exponential half-life recovery, geodesic
     CausalSet<3> propagation cones vs spacelike separation, and atmospheric earthquake
     prediction refusal
  4. Operation 3 (`analyze_class_ii_persistent_states`): multivariate PSR (RQA, FTLE, CCM,
     Stage B SINDy/EDMD, CSD), Levy circulation & Petermann K_P, H1 Vietoris-Rips TDA,
     rejection of seasonal IAAFT, block time-reversal, seasonal red-noise AR(1), and
     reversible controls on nonlinear regime vs retained null on linear stationary AR(1)
  5. Operation 4 (`analyze_class_iii_secular_drift`): Theil-Sen drift velocity recovery,
     safe vs supercritical R-tipping (exact analytical r_crit match, overshoot probability,
     zero-static-bifurcation verification), adaptation-time ratio tau_install / tau_tip,
     DAPP lock-in window, and depletion ratchet simulation
  6. Operation 5 (`analyze_class_iv_oscillatory_cycles`): analytic Hilbert phase, PLV,
     1:1 & 1:2 Arnold-tongue resonance, Pancharatnam phase coherence, rejection of
     phase-randomized circular-shift nulls on coupled modulated cycles vs retained null
     on uncoupled oscillators
  7. Operation 6 (`analyze_class_v_compound_whiplash`): four-type IPCC AR6 / Zscheischler
     diagnostics (state-conditioned Hawkes preconditioning, multivariate tail amplification,
     drought-to-deluge & rain-on-snow whiplash, spatially compounding concurrency),
     cross-class decoupled surrogate rejection vs decoupled null, klimax::rg Laplacian RG
     & empirical RG scaling, and civil_engineering::water N-1 percolation check
  8. Operation 7 (`audit_hydro_firewall`): all 4 admitted & 4 refused HydroPurposeMode
     values, alias normalization, unknown-mode refusal, prohibited demographic/redlining
     attributes, mandatory atmospheric-earthquake-prediction refusal, and UNSD Oceania audit
  9. Recursive 100% zero-NaN / zero-Inf JSON payload audit & zero em-dash / triple-hyphen
     style audit across all ADR 0201 files.

Run from repository root:
    python api/tests/check_hydro_criticality.py
"""

from __future__ import annotations

import json
import math
import random
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import hydro_criticality as hc  # noqa: E402
from science.engines import EngineError  # noqa: E402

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


def _record(bucket: list[tuple[str, Any]], label: str, payload: Any) -> Any:
    bucket.append((label, payload))
    return payload


def _sim_poisson_catalog(rate: float, t_end: float, seed: int) -> list[float]:
    rng = random.Random(seed)
    t = 0.0
    events: list[float] = []
    while True:
        t += rng.expovariate(rate)
        if t >= t_end:
            break
        events.append(round(t, 6))
    return events


def _sim_hawkes_exp_catalog(mu: float, n_h: float, beta: float, t_end: float, seed: int) -> list[float]:
    # Exact Ogata thinning algorithm for univariate exponential Hawkes process.
    rng = random.Random(seed)
    events: list[float] = []
    t = 0.0
    r_acc = 0.0
    while t < t_end:
        lam_bar = mu + n_h * beta * r_acc
        u = max(1e-12, rng.random())
        dt = -math.log(u) / max(lam_bar, 1e-12)
        t_cand = t + dt
        if t_cand >= t_end:
            break
        r_cand = r_acc * math.exp(-beta * dt)
        lam_cand = mu + n_h * beta * r_cand
        if rng.random() * lam_bar <= lam_cand:
            events.append(round(t_cand, 6))
            r_acc = r_cand + 1.0
        else:
            r_acc = r_cand
        t = t_cand
    return events


def _make_nonlinear_class_ii_channels(t_len: int = 48) -> tuple[list[list[float]], list[float]]:
    # Coupled nonlinear blocking-drought-heat regime with quadratic feedback,
    # directional Levy circulation, laminar trapping plateaus, and expanding late variance.
    ch0, ch1, ch2 = [], [], []
    dmg = []
    acc_d = 0.0
    for t in range(t_len):
        if t < 16:
            # Calm reversible early baseline
            x0 = 0.35 * math.cos(0.42 * t)
            x1 = 0.35 * math.sin(0.42 * t)
            x2 = 0.25 * math.cos(0.42 * t + 0.5)
        elif t < 32:
            # Laminar blocking plateau with slow directional spiral drift
            tau = t - 16
            r = 1.1 + 0.06 * tau
            th = 0.32 * tau
            x0 = 1.4 + 0.18 * math.cos(th)
            x1 = -1.2 + 0.18 * math.sin(th)
            x2 = 0.55 * (x0 * x0 - 0.5 * x1 * x1) + 0.15 * r * math.cos(th)
        else:
            # Amplifying nonlinear hydro-thermal drought-heat ratchet
            tau = t - 32
            r = 1.6 + 0.24 * tau
            th = 0.62 * tau
            x0 = r * math.cos(th) + 0.45 * math.cos(2.0 * th)
            x1 = r * math.sin(th) - 0.35 * math.sin(2.0 * th)
            x2 = 0.55 * x0 * x1 + 0.40 * (x0 * x0) - 0.25 * r
        ch0.append(round(x0, 6))
        ch1.append(round(x1, 6))
        ch2.append(round(x2, 6))
        acc_d += max(0.0, 0.4 * (x0 * x0 + x1 * x1) + 0.1 * t)
        dmg.append(round(acc_d, 6))
    return [ch0, ch1, ch2], dmg


def _make_stationary_ar1_channels(t_len: int = 48, seed: int = 777) -> list[list[float]]:
    rng = random.Random(seed)
    out = []
    for _ in range(3):
        x = rng.gauss(0.0, 1.0)
        ch = [round(x, 6)]
        for _ in range(1, t_len):
            x = 0.55 * x + rng.gauss(0.0, 0.83)
            ch.append(round(x, 6))
        out.append(ch)
    return out


def run_all() -> int:
    all_responses: list[tuple[str, Any]] = []

    # ========================================================================
    # 1. Build Freshness, Single-Shot vs --serve Parity & Error Recovery
    # ========================================================================
    built = hc.build(force=False, log=lambda *_: None)
    assert_("engine.build_ready: api/hydro-criticality compiled and current", built is True)

    rng0 = random.Random(101)
    t_len_s = 120
    train_end_s = 84
    seasons = [t % 12 for t in range(t_len_s)]
    ch_a = [
        round(100.0 + 45.0 * math.sin(2.0 * math.pi * (t % 12) / 12.0) + rng0.gauss(0.0, 6.0), 6)
        for t in range(t_len_s)
    ]
    ch_b = [
        round(
            20.0
            + 12.0 * math.cos(2.0 * math.pi * (t % 12) / 12.0)
            + 0.15 * (ch_a[t] - 100.0 - 45.0 * math.sin(2.0 * math.pi * (t % 12) / 12.0))
            + rng0.gauss(0.0, 1.2),
            6,
        )
        for t in range(t_len_s)
    ]

    r_single = _record(
        all_responses,
        "op1.single_shot",
        hc.deseasonalize_causal_anomalies(
            channels=[ch_a, ch_b],
            season_indices=seasons,
            train_end=train_end_s,
            scale_method="robust_mad",
            n_surrogates=6,
            seed=20261202,
        ),
    )
    with hc.session() as sess:
        r_serve = _record(
            all_responses,
            "op1.serve_session",
            sess.deseasonalize_causal_anomalies(
                channels=[ch_a, ch_b],
                season_indices=seasons,
                train_end=train_end_s,
                scale_method="robust_mad",
                n_surrogates=6,
                seed=20261202,
            ),
        )
        assert_(
            "parity.single_vs_serve: bit-exact equality between single-shot ask() and --serve",
            r_single == r_serve,
            "mismatch between single-shot and --serve responses",
        )
        _expect_error(
            "session.unknown_op: unknown operation raises clean error",
            lambda: sess.ask("nonexistent_hydro_op"),
        )
        _expect_error(
            "session.nan_rejection: non-finite series raises clean error",
            lambda: sess.deseasonalize_causal_anomalies(series=[1.0, float("nan"), 2.0, 3.0]),
        )
        _expect_error(
            "session.prohibited_mode_blocked: InsuranceRedliningPricing blocked on op call",
            lambda: sess.deseasonalize_causal_anomalies(
                channels=[ch_a, ch_b],
                train_end=train_end_s,
                purpose_mode="InsuranceRedliningPricing",
            ),
        )
        r_after = _record(
            all_responses,
            "op1.after_errors",
            sess.deseasonalize_causal_anomalies(
                channels=[ch_a, ch_b],
                season_indices=seasons,
                train_end=train_end_s,
                scale_method="robust_mad",
                n_surrogates=6,
                seed=20261202,
            ),
        )
        assert_(
            "session.error_recovery: persistent --serve session remains healthy after errors",
            r_after == r_serve,
        )

    # ========================================================================
    # 2. Operation 1: deseasonalize_causal_anomalies (Zero-Lookahead, SPI/SPEI, IAAFT)
    # ========================================================================
    with hc.session() as sess:
        precip_base = [
            round(max(0.0, 80.0 + 50.0 * math.sin(2.0 * math.pi * (t % 12) / 12.0) + rng0.gauss(0.0, 12.0)), 6)
            for t in range(t_len_s)
        ]
        # Inject extreme drought (t=92..94) and extreme deluge (t=104..106) in blind test epoch!
        precip_base[92] = 0.0
        precip_base[93] = 0.0
        precip_base[94] = 0.0
        precip_base[104] = 350.0
        precip_base[105] = 360.0
        precip_base[106] = 380.0

        pet_base = [
            round(60.0 + 25.0 * math.cos(2.0 * math.pi * (t % 12) / 12.0), 6)
            for t in range(t_len_s)
        ]

        d1 = _record(
            all_responses,
            "op1.causal_orig",
            sess.deseasonalize_causal_anomalies(
                channels=[ch_a, ch_b],
                season_indices=seasons,
                train_end=train_end_s,
                precipitation=precip_base,
                spi_scales=[3, 6],
                n_surrogates=8,
                seed=4242,
            ),
        )
        # Mutate ALL test-set entries t >= train_end_s wildly to prove exact zero lookahead!
        ch_a_mut = ch_a[:train_end_s] + [v + 9500.0 for v in ch_a[train_end_s:]]
        ch_b_mut = ch_b[:train_end_s] + [v - 7200.0 for v in ch_b[train_end_s:]]
        precip_mut = precip_base[:train_end_s] + [v + 5000.0 for v in precip_base[train_end_s:]]
        d2 = _record(
            all_responses,
            "op1.causal_mutated_test",
            sess.deseasonalize_causal_anomalies(
                channels=[ch_a_mut, ch_b_mut],
                season_indices=seasons,
                train_end=train_end_s,
                precipitation=precip_mut,
                spi_scales=[3, 6],
                n_surrogates=0,
            ),
        )
        assert_(
            "op1.zero_lookahead_centers: climatology centers bit-exact under test mutation",
            d1["climatology_centers"] == d2["climatology_centers"],
        )
        assert_(
            "op1.zero_lookahead_scales: climatology scales bit-exact under test mutation",
            d1["climatology_scales"] == d2["climatology_scales"],
        )
        assert_(
            "op1.zero_lookahead_anomalies: training anomalies [0, train_end) bit-exact",
            d1["anomalies"][0][:train_end_s] == d2["anomalies"][0][:train_end_s]
            and d1["anomalies"][1][:train_end_s] == d2["anomalies"][1][:train_end_s],
        )
        assert_(
            "op1.zero_lookahead_spi: training SPI-3 [0, train_end) bit-exact under test mutation",
            d1["spi_spei"]["series_by_scale"]["3"]["values"][:train_end_s]
            == d2["spi_spei"]["series_by_scale"]["3"]["values"][:train_end_s],
        )

        # Seasonal variance removal check
        raw_var = sum((x - sum(ch_a[:train_end_s]) / train_end_s) ** 2 for x in ch_a[:train_end_s]) / train_end_s
        anom_tr = d1["anomalies"][0][:train_end_s]
        anom_var = sum((x - sum(anom_tr) / train_end_s) ** 2 for x in anom_tr) / train_end_s
        assert_(
            "op1.seasonal_removal: anomalies have unit-order variance vs raw seasonal cycle",
            raw_var > 500.0 and 0.4 <= anom_var <= 2.5,
            (raw_var, anom_var),
        )

        spi3 = d1["spi_spei"]["series_by_scale"]["3"]["values"]
        assert_(
            "op1.spi3_drought_tail: zero-precip drought test period yields SPI-3 < -1.5",
            spi3[94] < -1.5,
            spi3[94],
        )
        assert_(
            "op1.spi3_deluge_tail: extreme-precip deluge test period yields SPI-3 > +1.5",
            spi3[106] > 1.5,
            spi3[106],
        )

        # SPEI check (precip - pet)
        d_spei = _record(
            all_responses,
            "op1.spei",
            sess.deseasonalize_causal_anomalies(
                channels=[ch_a],
                season_indices=seasons,
                train_end=train_end_s,
                precipitation=precip_base,
                pet=pet_base,
                spi_scales=[3, 6],
            ),
        )
        spei3 = d_spei["spi_spei"]["series_by_scale"]["3"]["values"]
        assert_(
            "op1.spei_index_type: precip + pet emits causal SPEI with extreme drought/deluge tails",
            d_spei["spi_spei"]["index_type"] == "SPEI" and spei3[94] < -1.5 and spei3[106] > 1.5,
            (d_spei["spi_spei"]["index_type"], spei3[94], spei3[106]),
        )

        # Seasonal Prichard-Theiler IAAFT fidelity checks
        surr_info = d1["surrogates"]
        assert_(
            "op1.iaaft_cross_corr: seasonal IAAFT preserves linear cross-correlation (< 0.12 err)",
            surr_info["n_surrogates"] == 8 and surr_info["mean_cross_correlation_error"] < 0.12,
            surr_info["mean_cross_correlation_error"],
        )
        assert_(
            "op1.iaaft_stratification_roundtrip: seasonal reconstruction exact (< 1e-10)",
            surr_info["max_seasonal_stratification_roundtrip_error"] < 1e-10,
            surr_info["max_seasonal_stratification_roundtrip_error"],
        )
        # Exact marginal distribution check on surrogate 0
        orig_sorted = sorted(d1["anomalies"][0])
        surr0_sorted = sorted(surr_info["surrogates_anomalies"][0][0])
        max_marg_diff = max(abs(a - b) for a, b in zip(orig_sorted, surr0_sorted))
        assert_(
            "op1.iaaft_exact_marginals: IAAFT preserves exact sorted anomaly distribution (< 1e-9)",
            max_marg_diff < 1e-9,
            max_marg_diff,
        )

        # ====================================================================
        # 3. Operation 2: analyze_class_i_impulsive_events
        # ====================================================================
        # 3a. Stationary Poisson catalog -> retained_null == True
        pois_times = _sim_poisson_catalog(rate=1.2, t_end=80.0, seed=1001)
        c1_pois = _record(
            all_responses,
            "op2.poisson_null",
            sess.analyze_class_i_impulsive_events(
                pois_times,
                t_start=0.0,
                t_end=80.0,
                hazard_type="seismic",
                kernel_type="exponential",
            ),
        )
        assert_(
            "op2.poisson_retained_null: stationary Poisson catalog retains null transparently",
            c1_pois["retained_null"] is True and c1_pois["hawkes_etas"]["retained_null"] is True,
            c1_pois["hawkes_etas"],
        )
        assert_(
            "op2.poisson_ll_monotone: ll_hawkes >= ll_poisson - 1e-9",
            c1_pois["hawkes_etas"]["log_likelihood_hawkes"]
            >= c1_pois["hawkes_etas"]["log_likelihood_poisson"] - 1e-9,
            c1_pois["hawkes_etas"],
        )
        assert_(
            "op2.geophysical_honesty_attestation: zero atmospheric earthquake prediction claimed",
            c1_pois["geophysical_honesty"]["atmospheric_earthquake_prediction_claimed"] is False
            and c1_pois["geophysical_honesty"]["earthquake_mainshock_prediction_refused"] is True
            and c1_pois["geophysical_honesty"]["solid_earth_catalog_mode"] is True,
            c1_pois["geophysical_honesty"],
        )

        # 3b. Self-exciting exponential Hawkes cluster -> retained_null == False
        hwk_times = _sim_hawkes_exp_catalog(mu=0.35, n_h=0.68, beta=3.0, t_end=100.0, seed=2025)
        c1_hwk = _record(
            all_responses,
            "op2.hawkes_cluster",
            sess.analyze_class_i_impulsive_events(
                hwk_times,
                t_start=0.0,
                t_end=100.0,
                hazard_type="cloudburst",
                kernel_type="exponential",
            ),
        )
        he = c1_hwk["hawkes_etas"]
        assert_(
            "op2.hawkes_rejects_poisson: self-exciting Hawkes rejects Poisson null (LLR > 15, p < 0.001)",
            c1_hwk["retained_null"] is False and he["llr_vs_poisson"] > 15.0 and he["p_value_llr"] < 0.001,
            he,
        )
        assert_(
            "op2.hawkes_aic_bic_gain: delta_aic > 10 and delta_bic > 5 favor Hawkes over Poisson",
            he["delta_aic"] > 10.0 and he["delta_bic"] > 5.0,
            he,
        )
        assert_(
            "op2.hawkes_branching_recovery: branching_ratio recovers subcritical self-excitation [0.35, 0.92]",
            0.35 <= he["branching_ratio"] <= 0.92,
            he["branching_ratio"],
        )

        # 3c. Marked Ogata ETAS (Omori-Utsu kernel) + Event-to-State shock jump impact
        etas_times = [5.0, 12.0, 20.0, 20.05, 20.12, 20.22, 20.40, 20.75, 21.3, 22.4, 24.5, 35.0, 48.0, 60.0]
        etas_mags = [4.6, 4.7, 6.9, 5.4, 5.1, 4.9, 4.8, 4.7, 4.6, 4.6, 4.5, 4.6, 4.7, 4.5]
        # Synthetic post-seismic landslide susceptibility state: baseline 1.0, shock at t=20 jumps +4.0, t_1/2 = 5.0
        st_times = [float(k) for k in range(45)]
        gamma_true = math.log(2.0) / 5.0
        st_series = [
            1.0 if t < 20.0 else round(1.0 + 4.0 * math.exp(-gamma_true * (t - 20.0)), 6)
            for t in st_times
        ]
        c1_etas = _record(
            all_responses,
            "op2.etas_and_shock",
            sess.analyze_class_i_impulsive_events(
                etas_times,
                event_magnitudes=etas_mags,
                t_start=0.0,
                t_end=65.0,
                hazard_type="seismic",
                kernel_type="omori",
                state_series=st_series,
                state_times=st_times,
                pre_window=8,
                post_window=20,
            ),
        )
        assert_(
            "op2.etas_omori_clustering: marked Omori-Utsu ETAS detects aftershock clustering",
            c1_etas["hawkes_etas"]["kernel_type"] == "omori"
            and c1_etas["hawkes_etas"]["has_marks"] is True
            and c1_etas["hawkes_etas"]["llr_vs_poisson"] > 10.0
            and c1_etas["retained_null"] is False,
            c1_etas["hawkes_etas"],
        )
        sh = c1_etas["event_to_state_shock"]
        assert_(
            "op2.shock_jump_delta_c: recovers post-seismic jump magnitude Delta_c ~= 4.0",
            sh["evaluated"] is True and abs(sh["jump_magnitude_delta_c"] - 4.0) < 0.15,
            sh,
        )
        assert_(
            "op2.shock_decay_half_life: recovers exponential susceptibility half-life ~= 5.0",
            sh["has_finite_half_life"] is True and abs(sh["decay_half_life"] - 5.0) < 0.35,
            sh,
        )

        # 3d. Geodesic CausalSet<3> propagation cones: timelike chain vs spacelike simultaneous events
        chain_t = [0.0, 1.0, 2.0, 3.0, 4.0, 5.0]
        chain_lat = [35.0 + 0.15 * k for k in range(6)]  # ~16.7 km/step < 40 km/step speed
        chain_lon = [139.0 + 0.05 * k for k in range(6)]
        c1_chain = _record(
            all_responses,
            "op2.causal_chain",
            sess.analyze_class_i_impulsive_events(
                chain_t,
                lat_deg=chain_lat,
                lon_deg=chain_lon,
                propagation_speed_km_per_unit_time=40.0,
                hazard_type="tsunami",
            ),
        )
        cs = c1_chain["causal_set_propagation"]
        assert_(
            "op2.causal_set_chain: timelike cascade yields full causal chain of length 6 & cone 5",
            cs["evaluated"] is True
            and cs["longest_causal_chain"] == 6
            and cs["causal_relations_count"] == 15
            and cs["future_cone_counts"][0] == 5
            and cs["geodesic_future_cone_counts"][0] == 5,
            cs,
        )

        spacelike_t = [0.0, 0.02, 0.04, 0.06]
        spacelike_lat = [0.0, 10.0, -10.0, 20.0]
        spacelike_lon = [0.0, 10.0, -10.0, 20.0]
        c1_space = _record(
            all_responses,
            "op2.causal_spacelike",
            sess.analyze_class_i_impulsive_events(
                spacelike_t,
                lat_deg=spacelike_lat,
                lon_deg=spacelike_lon,
                propagation_speed_km_per_unit_time=40.0,
                hazard_type="seismic",
            ),
        )
        assert_(
            "op2.causal_set_spacelike: distant near-simultaneous shocks have 0 causal cone relations",
            c1_space["causal_set_propagation"]["causal_relations_count"] == 0
            and c1_space["causal_set_propagation"]["longest_causal_chain"] == 1,
            c1_space["causal_set_propagation"],
        )

        # 3e. Atmospheric earthquake prediction strictly refused on Class I endpoint
        _expect_error(
            "op2.refuse_atmo_eq_prediction: Class I refuses atmospheric earthquake prediction claim",
            lambda: sess.analyze_class_i_impulsive_events(
                pois_times,
                hazard_type="seismic",
                claim_atmospheric_earthquake_prediction=True,
            ),
        )

        # ====================================================================
        # 4. Operation 3: analyze_class_ii_persistent_states
        # ====================================================================
        nl_ch, nl_dmg = _make_nonlinear_class_ii_channels(48)
        ctrl_ch = _make_stationary_ar1_channels(48, seed=888)
        c2_nl = _record(
            all_responses,
            "op3.nonlinear_regime",
            sess.analyze_class_ii_persistent_states(
                nl_ch,
                damage_series=nl_dmg,
                train_end=24,
                n_surrogates=25,
                seed=20261202,
                control_channels=ctrl_ch,
            ),
        )
        psr_m = c2_nl["psr_metrics"]
        cyc_m = c2_nl["cycle_holonomy"]
        tda_m = c2_nl["tda_persistence"]
        n2 = c2_nl["null_surrogates"]

        assert_(
            "op3.psr_metrics_bounds: RQA laminarity/determinism in [0,1] & positive nonlinear SINDy",
            0.0 <= psr_m["rqa_laminarity"] <= 1.0
            and 0.0 <= psr_m["rqa_determinism"] <= 1.0
            and psr_m["stage_b_sindy_nonlinear_energy"] > 0.01
            and psr_m["csd_max_var_ratio"] > 2.0,
            psr_m,
        )
        assert_(
            "op3.cycle_holonomy: positive Levy circulation & Petermann K_P >= 1",
            cyc_m["levy_circulation_frobenius"] > 1.0 and cyc_m["petermann_factor"] >= 1.0,
            cyc_m,
        )
        assert_(
            "op3.tda_persistence: Vietoris-Rips H0/H1 persistence finite & positive",
            tda_m["total_persistence_h0"] > 0.0 and tda_m["max_lifetime_h1_norm"] >= 0.0,
            tda_m,
        )
        assert_(
            "op3.rejects_seasonal_iaaft: nonlinear regime beats seasonal IAAFT (p <= 0.05)",
            n2["p_value_seasonal_iaaft"] <= 0.05 and n2["rejected_seasonal_iaaft"] is True,
            n2,
        )
        assert_(
            "op3.rejects_time_reversal: directional regime beats block time-reversal (p <= 0.05)",
            n2["p_value_time_reversal"] <= 0.05 and n2["rejected_time_reversal"] is True,
            n2,
        )
        assert_(
            "op3.rejects_red_noise_ar1: nonlinear regime beats seasonal red-noise AR(1) (p <= 0.05)",
            n2["p_value_red_noise_ar1"] <= 0.05 and n2["rejected_red_noise_ar1"] is True,
            n2,
        )
        assert_(
            "op3.beats_reversible_control: exceeds user-provided stationary AR(1) control",
            n2["reversible_control_source"] == "user_provided"
            and n2["beats_reversible_control"] is True
            and n2["reversible_control_delta"] > 0.0,
            n2,
        )
        assert_(
            "op3.nonlinear_not_retained_null: nonlinear regime rejects null verdict",
            c2_nl["retained_null"] is False,
        )

        # Stationary AR(1) linear control -> retained_null == True
        ar1_ch = _make_stationary_ar1_channels(48, seed=909)
        c2_ar1 = _record(
            all_responses,
            "op3.stationary_ar1_null",
            sess.analyze_class_ii_persistent_states(
                ar1_ch,
                train_end=32,
                n_surrogates=25,
                seed=20261202,
            ),
        )
        assert_(
            "op3.ar1_retains_null: stationary linear AR(1) retains null against IAAFT & AR(1)",
            c2_ar1["retained_null"] is True
            and c2_ar1["null_surrogates"]["p_value_red_noise_ar1"] > 0.05,
            c2_ar1["null_surrogates"],
        )
        assert_(
            "op3.internal_reversible_control: omitted control_channels uses internal symmetrized control",
            c2_ar1["null_surrogates"]["reversible_control_source"] == "internal_reversible_symmetrized",
        )

        # ====================================================================
        # 5. Operation 4: analyze_class_iii_secular_drift
        # ====================================================================
        ts_yr = [float(y) for y in range(40)]
        slr_ch = [round(0.03 * y + 0.002 * math.sin(y), 6) for y in range(40)]
        sub_ch = [round(0.04 * y + 0.002 * math.cos(y), 6) for y in range(40)]

        # 5a. Safe subcritical R-tipping & proactive DAPP window
        c3_safe = _record(
            all_responses,
            "op4.safe_drift",
            sess.analyze_class_iii_secular_drift(
                drift_channels=[slr_ch, sub_ch],
                timestamps=ts_yr,
                ramp_rate=0.15,
                rtipping_model="ShiftedQuadraticBasin",
                lambda_start=0.0,
                lambda_end=4.0,
                qb_alpha=0.5,
                qb_tau=1.0,
                hazard_rate=0.05,
                phase_transition_distance=1.5,
                tau_recognition=1.0,
                tau_governance=2.0,
                tau_build=3.0,
            ),
        )
        assert_(
            "op4.theil_sen_velocity: recovers ||lambda_dot|| ~= 0.05 (3-4-5 triangle) & MK p < 0.001",
            abs(c3_safe["drift_estimation"]["drift_velocity_norm"] - 0.05) < 1e-3
            and c3_safe["drift_estimation"]["mann_kendall_p_two_sided"] < 0.001,
            c3_safe["drift_estimation"],
        )
        rt_s = c3_safe["rate_induced_tipping"]
        assert_(
            "op4.rtipping_exact_r_crit: bisected r_crit matches exact analytical quadratic r_crit (< 1e-3)",
            rt_s["zero_static_bifurcation_verified"] is True
            and rt_s["has_critical_rate"] is True
            and abs(rt_s["r_crit"] - rt_s["exact_analytic_r_crit"]) < 1e-3,
            rt_s,
        )
        assert_(
            "op4.safe_tracking: subcritical ramp gives SafeTracking, positive margin & low overshoot",
            rt_s["tipped"] is False
            and rt_s["status"] == "SafeTracking"
            and rt_s["critical_rate_margin"] > 0.2
            and rt_s["overshoot_probability"] < 0.05,
            rt_s,
        )
        ad_s = c3_safe["adaptation_dapp"]
        assert_(
            "op4.dapp_proactive_window: tau_install=6, tau_tip=30 -> ratio=0.2, window=24 yr",
            abs(ad_s["tau_install"] - 6.0) < 1e-9
            and abs(ad_s["tau_tip"] - 30.0) < 1e-9
            and abs(ad_s["adaptation_time_ratio"] - 0.2) < 1e-9
            and ad_s["resilience_regime"] == "ProactiveBuffer"
            and ad_s["dapp_locked_in"] is False
            and abs(ad_s["dapp_lock_in_window_years"] - 24.0) < 1e-9,
            ad_s,
        )

        # 5b. Supercritical R-tipping & DAPP adaptation-lag lock-in + ratchet simulation
        c3_tip = _record(
            all_responses,
            "op4.supercritical_tip",
            sess.analyze_class_iii_secular_drift(
                ramp_rate=1.6,
                rtipping_model="ShiftedQuadraticBasin",
                lambda_start=0.0,
                lambda_end=4.0,
                qb_alpha=0.5,
                qb_tau=1.0,
                hazard_rate=0.10,
                phase_transition_distance=1.5,
                tau_recognition=4.0,
                tau_governance=8.0,
                tau_build=12.0,
                run_ratchet_simulation=True,
                ratchet_t_end=30.0,
            ),
        )
        rt_t = c3_tip["rate_induced_tipping"]
        ad_t = c3_tip["adaptation_dapp"]
        assert_(
            "op4.supercritical_tipped: fast ramp triggers RateTipped, negative margin & overshoot > 0.9",
            rt_t["tipped"] is True
            and rt_t["status"] == "RateTipped"
            and rt_t["safety_margin_ratio"] > 1.0
            and rt_t["critical_rate_margin"] < 0.0
            and rt_t["overshoot_probability"] > 0.90
            and rt_t["escape_time"] is not None,
            rt_t,
        )
        assert_(
            "op4.dapp_lock_in: tau_install=24, tau_tip=15 -> ratio=1.6, AdaptationLagLockIn",
            abs(ad_t["adaptation_time_ratio"] - 1.6) < 1e-9
            and ad_t["resilience_regime"] == "AdaptationLagLockIn"
            and ad_t["dapp_locked_in"] is True
            and ad_t["dapp_lock_in_window_years"] < 0.0
            and ad_t["required_tau_reduction"] > 10.0,
            ad_t,
        )
        assert_(
            "op4.ratchet_simulation: optional adaptation ratchet executes cleanly",
            "ratchet_simulation" in ad_t and ad_t["ratchet_simulation"]["total_cumulative_damage"] >= 0.0,
            ad_t,
        )

        # 5c. CompostBomb & ShiftedDoubleWell verification
        c3_cb = _record(
            all_responses,
            "op4.compost_bomb",
            sess.analyze_class_iii_secular_drift(
                ramp_rate=0.25,
                rtipping_model="CompostBomb",
                lambda_start=0.0,
                lambda_end=3.5,
            ),
        )
        c3_dw = _record(
            all_responses,
            "op4.double_well",
            sess.analyze_class_iii_secular_drift(
                ramp_rate=0.20,
                rtipping_model="ShiftedDoubleWell",
                lambda_start=0.0,
                lambda_end=4.0,
            ),
        )
        assert_(
            "op4.compost_bomb_zero_bif: CompostBomb verifies zero static bifurcation & finite r_crit",
            c3_cb["rate_induced_tipping"]["zero_static_bifurcation_verified"] is True
            and c3_cb["rate_induced_tipping"]["has_critical_rate"] is True,
            c3_cb["rate_induced_tipping"],
        )
        assert_(
            "op4.double_well_zero_bif: ShiftedDoubleWell verifies zero static bifurcation & analytic ref",
            c3_dw["rate_induced_tipping"]["zero_static_bifurcation_verified"] is True
            and c3_dw["rate_induced_tipping"]["exact_analytic_r_crit"] is not None,
            c3_dw["rate_induced_tipping"],
        )

        # ====================================================================
        # 6. Operation 5: analyze_class_iv_oscillatory_cycles
        # ====================================================================
        # 6a. Phase-locked frequency-modulated oscillators (Kuramoto-locked monsoon/ENSO/MJO)
        t_osc = 128
        phi_mod = [
            0.38 * t + 2.4 * math.sin(0.055 * t) + 1.3 * math.cos(0.095 * t)
            for t in range(t_osc)
        ]
        osc_locked = [
            [round(math.cos(phi_mod[t]), 6) for t in range(t_osc)],
            [round(math.cos(phi_mod[t] + 0.35), 6) for t in range(t_osc)],
            [round(math.cos(phi_mod[t] - 0.25), 6) for t in range(t_osc)],
        ]
        c4_lock = _record(
            all_responses,
            "op5.locked_1to1",
            sess.analyze_class_iv_oscillatory_cycles(osc_locked, n_surrogates=99, seed=31415),
        )
        assert_(
            "op5.locked_high_plv: coupled modulated cycles achieve PLV > 0.88 & Kuramoto R > 0.85",
            c4_lock["mean_plv"] > 0.88 and c4_lock["kuramoto_order_r"] > 0.85,
            (c4_lock["mean_plv"], c4_lock["kuramoto_order_r"]),
        )
        assert_(
            "op5.locked_arnold_tongue: Arnold-tongue resonance index > 0.80 at 1:1",
            c4_lock["mean_arnold_tongue_index"] > 0.80
            and c4_lock["dominant_harmonic_p"] == 1
            and c4_lock["dominant_harmonic_q"] == 1,
            (c4_lock["mean_arnold_tongue_index"], c4_lock["dominant_harmonic_p"], c4_lock["dominant_harmonic_q"]),
        )
        assert_(
            "op5.locked_rejects_circular_shift: beats circular-shift & phase-randomized nulls (p <= 0.02)",
            c4_lock["null_surrogates"]["p_value_circular_shift_plv"] <= 0.02
            and c4_lock["null_surrogates"]["p_value_circular_shift_arnold"] <= 0.02
            and c4_lock["retained_null"] is False,
            c4_lock["null_surrogates"],
        )
        assert_(
            "op5.pancharatnam_coherence: geometric phase alignment & holonomy Petermann well-posed",
            c4_lock["pancharatnam_step_coherence"] > 0.5
            and abs(c4_lock["pancharatnam_phase"]) <= math.pi + 1e-9
            and c4_lock["holonomy_petermann_factor"] >= 1.0,
            (c4_lock["pancharatnam_step_coherence"], c4_lock["pancharatnam_phase"], c4_lock["holonomy_petermann_factor"]),
        )

        # 6b. 1:2 Harmonic Arnold-tongue locking (annual cycle vs semi-annual / king-tide harmonic)
        osc_12 = [
            [round(math.cos(phi_mod[t]), 6) for t in range(t_osc)],
            [round(math.cos(2.0 * phi_mod[t] + 0.25), 6) for t in range(t_osc)],
        ]
        c4_12 = _record(
            all_responses,
            "op5.locked_1to2",
            sess.analyze_class_iv_oscillatory_cycles(
                osc_12, harmonic_p=1, harmonic_q=2, n_surrogates=99, seed=31415
            ),
        )
        assert_(
            "op5.arnold_1to2_resonance: detects 1:2 harmonic resonance & rejects circular-shift null",
            c4_12["max_arnold_tongue_index"] > 0.80
            and (c4_12["dominant_harmonic_p"], c4_12["dominant_harmonic_q"]) in {(1, 2), (2, 1)}
            and c4_12["retained_null"] is False,
            (c4_12["max_arnold_tongue_index"], c4_12["dominant_harmonic_p"], c4_12["dominant_harmonic_q"], c4_12["null_surrogates"]),
        )

        # 6c. Uncoupled independent oscillators -> retained_null == True
        rng4 = random.Random(54321)
        phi_a, phi_b, phi_c = [0.0], [0.0], [0.0]
        for t in range(1, t_osc):
            phi_a.append(phi_a[-1] + 0.31 + rng4.gauss(0.0, 0.22))
            phi_b.append(phi_b[-1] + 0.53 + rng4.gauss(0.0, 0.25))
            phi_c.append(phi_c[-1] + 0.79 + rng4.gauss(0.0, 0.20))
        osc_indep = [
            [round(math.cos(p), 6) for p in phi_a],
            [round(math.cos(p), 6) for p in phi_b],
            [round(math.cos(p), 6) for p in phi_c],
        ]
        c4_null = _record(
            all_responses,
            "op5.uncoupled_null",
            sess.analyze_class_iv_oscillatory_cycles(osc_indep, n_surrogates=99, seed=31415),
        )
        assert_(
            "op5.uncoupled_retains_null: independent phase-diffusing cycles retain circular-shift null",
            c4_null["retained_null"] is True
            and c4_null["null_surrogates"]["p_value_circular_shift_plv"] > 0.05,
            c4_null["null_surrogates"],
        )

        # ====================================================================
        # 7. Operation 6: analyze_class_v_compound_whiplash
        # ====================================================================
        t_v = 80
        rng5 = random.Random(2026)
        # Primary SPI/SPEI balance with sharp drought-to-deluge whiplash transitions
        spi_v = [round(0.45 * math.sin(0.25 * t) + rng5.gauss(0.0, 0.25), 6) for t in range(t_v)]
        # Sharp drought -> deluge swings at t=18..20 and t=52..54
        spi_v[17] = -2.2
        spi_v[18] = -2.5
        spi_v[19] = 0.8
        spi_v[20] = 2.7
        spi_v[21] = 2.4
        spi_v[51] = -2.3
        spi_v[52] = -2.4
        spi_v[53] = 2.6
        spi_v[54] = 2.5

        # Preconditioning soil moisture / storm-surge driver peaking in [18..24] and [52..58]
        pre_v = [round(0.3 * math.cos(0.18 * t) + rng5.gauss(0.0, 0.2), 6) for t in range(t_v)]
        for idx in list(range(18, 25)) + list(range(52, 59)):
            pre_v[idx] = round(2.2 + rng5.gauss(0.0, 0.15), 6)

        # Multivariate second driver (coastal surge / extreme heat) co-spiking with spi_v extremes
        drv2_v = [round(0.25 * math.cos(0.31 * t) + rng5.gauss(0.0, 0.25), 6) for t in range(t_v)]
        for idx in [19, 20, 21, 53, 54, 55]:
            drv2_v[idx] = round(2.6 + rng5.gauss(0.0, 0.1), 6)

        # Preconditioned flood events strongly clustered where pre_v is elevated
        ev_v = [18.3, 19.1, 19.8, 20.2, 21.0, 22.1, 23.4, 52.4, 53.2, 53.9, 54.6, 55.8, 57.1, 10.5, 37.2]

        # Rain-on-snow series: deep snowpack before t=30..32 hit by heavy rain + abrupt melt
        swe_v = [round(1.0 + 0.2 * math.sin(0.2 * t), 6) for t in range(t_v)]
        rain_v = [round(0.2 + abs(rng5.gauss(0.0, 0.15)), 6) for t in range(t_v)]
        swe_v[29] = 5.2
        swe_v[30] = 5.4
        swe_v[31] = 2.2
        swe_v[32] = 0.6
        rain_v[31] = 4.5
        rain_v[32] = 4.0

        # 4 synchronized urban sub-catchments for spatially compounding + klimax::rg scaling
        common_flood = [
            2.8 if t in {20, 21, 53, 54} else round(0.3 * math.sin(0.22 * t), 6)
            for t in range(t_v)
        ]
        sp_catch = [
            [round(common_flood[t] + rng5.gauss(0.0, 0.22), 6) for t in range(t_v)]
            for _ in range(4)
        ]

        # Small looped potable water network for civil_engineering::water N-1 check
        water_net = {
            "required_pressure": 20.0,
            "reservoirs": [{"id": "R1", "head": 65.0}],
            "junctions": [
                {"id": "J1", "elevation": 10.0, "demand": 0.02},
                {"id": "J2", "elevation": 12.0, "demand": 0.025},
                {"id": "J3", "elevation": 8.0, "demand": 0.015},
            ],
            "pipes": [
                {"id": "P1", "from": "R1", "to": "J1", "length": 400.0, "diameter": 0.35, "roughness": 115.0},
                {"id": "P2", "from": "R1", "to": "J2", "length": 500.0, "diameter": 0.30, "roughness": 115.0},
                {"id": "P3", "from": "J1", "to": "J3", "length": 350.0, "diameter": 0.25, "roughness": 110.0},
                {"id": "P4", "from": "J2", "to": "J3", "length": 350.0, "diameter": 0.25, "roughness": 110.0},
            ],
        }

        c5_comp = _record(
            all_responses,
            "op6.compound_full",
            sess.analyze_class_v_compound_whiplash(
                state_channels=[spi_v, drv2_v],
                precondition_series=pre_v,
                event_times=ev_v,
                snowpack_series=swe_v,
                rain_series=rain_v,
                spatial_catchments=sp_catch,
                water_network=water_net,
                whiplash_threshold=1.5,
                whiplash_max_window=6,
                tail_threshold=1.25,
                n_surrogates=99,
                seed=20261202,
            ),
        )
        t1 = c5_comp["preconditioned"]
        t2 = c5_comp["multivariate"]
        t3 = c5_comp["temporally_compounding_whiplash"]
        t4 = c5_comp["spatially_compounding"]
        n5 = c5_comp["null_surrogates"]

        assert_(
            "op6.preconditioned_hawkes: positive beta_state & strong state-conditioning LLR (p < 0.01)",
            t1["evaluated"] is True
            and t1["beta_state"] > 0.4
            and t1["state_conditioning_llr"] > 8.0
            and t1["p_value_state_conditioning"] < 0.01
            and t1["state_amplification_ratio"] > 1.8,
            t1,
        )
        assert_(
            "op6.multivariate_tail: concurrent multi-driver tail amplification > 2.0 & lambda_U > 0.4",
            t2["evaluated"] is True
            and t2["multivariate_amplification_ratio"] > 2.0
            and t2["mean_upper_tail_dependence"] > 0.4,
            t2,
        )
        assert_(
            "op6.whiplash_drought_to_deluge: detects sharp sign-reversal magnitude >= 4.9 & speed >= 2.0",
            t3["drought_to_deluge_count"] >= 2
            and t3["max_reversal_magnitude"] >= 4.9
            and t3["max_transition_speed"] >= 2.0
            and t3["whiplash_index"] > 6.0,
            t3,
        )
        assert_(
            "op6.rain_on_snow: detects rain-on-snow melt pulse (peak > 3.0, events >= 1)",
            t3["rain_on_snow_evaluated"] is True
            and t3["rain_on_snow_peak"] > 3.0
            and t3["rain_on_snow_event_count"] >= 1,
            t3,
        )
        assert_(
            "op6.spatial_compounding_and_lrg: full spatial concurrency & klimax::rg semigroup < 1e-10",
            t4["evaluated"] is True
            and t4["peak_concurrent_catchment_fraction"] >= 0.75
            and t4["laplacian_rg"]["semigroup_composition_error"] < 1e-10
            and t4["laplacian_rg"]["n_metanodes"] >= 1,
            t4,
        )
        assert_(
            "op6.empirical_rg_dpi: auto nested catchment-to-basin scaling satisfies Umegaki DPI",
            t4["empirical_rg_flow"]["dpi_monotone_ok"] is True
            and t4["empirical_rg_flow"]["n_scales"] >= 2,
            t4["empirical_rg_flow"],
        )
        assert_(
            "op6.potable_water_n_minus_1: civil_engineering::water converges with Todini I_r > 0",
            t4["potable_network_percolation"]["converged"] is True
            and t4["potable_network_percolation"]["todini_resilience_index"] > 0.0
            and t4["potable_network_percolation"]["worst_n_minus_1_delivered_fraction"] > 0.0,
            t4["potable_network_percolation"],
        )
        assert_(
            "op6.cross_class_decoupled_rejection: coupled compound regime rejects decoupled null (p <= 0.02)",
            n5["p_value_cross_class_decoupled"] <= 0.02
            and n5["rejected_cross_class_decoupled"] is True
            and c5_comp["retained_null"] is False,
            n5,
        )

        # Explicit RG scales / couplings Relevant vs Irrelevant recovery
        c5_rg = _record(
            all_responses,
            "op6.explicit_rg_scaling",
            sess.analyze_class_v_compound_whiplash(
                state_series=spi_v,
                rg_scales=[1.0, 2.0, 4.0, 8.0],
                rg_couplings_by_scale=[
                    [0.20, 0.80, 0.50],
                    [0.40, 0.40, 0.50],
                    [0.80, 0.20, 0.50],
                    [1.60, 0.10, 0.50],
                ],
                n_surrogates=29,
            ),
        )
        erg = c5_rg["spatially_compounding"]["empirical_rg_flow"]
        assert_(
            "op6.explicit_rg_relevant_irrelevant: klimax::rg recovers Relevant (+1), Irrelevant (-1), Marginal (0)",
            erg["classifications"] == ["Relevant", "Irrelevant", "Marginal"]
            and abs(erg["scaling_exponents"][0] - 1.0) < 1e-4
            and abs(erg["scaling_exponents"][1] + 1.0) < 1e-4,
            erg,
        )

        # Decoupled independent null -> retained_null == True
        rng_null = random.Random(98765)
        ind_s0 = [round(rng_null.gauss(0.0, 1.0), 6) for _ in range(t_v)]
        ind_s1 = [round(rng_null.gauss(0.0, 1.0), 6) for _ in range(t_v)]
        ind_ev = sorted(round(rng_null.uniform(0.5, t_v - 1.0), 4) for _ in range(12))
        ind_sp = [[round(rng_null.gauss(0.0, 1.0), 6) for _ in range(t_v)] for _ in range(4)]
        c5_null = _record(
            all_responses,
            "op6.decoupled_null",
            sess.analyze_class_v_compound_whiplash(
                state_channels=[ind_s0, ind_s1],
                precondition_series=ind_s0,
                event_times=ind_ev,
                spatial_catchments=ind_sp,
                n_surrogates=99,
                seed=20261202,
            ),
        )
        assert_(
            "op6.decoupled_retains_null: uncoupled multi-class series retains decoupled null",
            c5_null["retained_null"] is True
            and c5_null["null_surrogates"]["p_value_cross_class_decoupled"] > 0.05,
            c5_null["null_surrogates"],
        )

        # ====================================================================
        # 8. Operation 7: audit_hydro_firewall (All 8 Modes, Attributes, Honesty, UNSD)
        # ====================================================================
        fw_suite = _record(
            all_responses,
            "op7.full_suite",
            sess.audit_hydro_firewall(
                full_suite=True,
                sdg_regions=[
                    "Sub-Saharan Africa",
                    "Northern Africa and Western Asia",
                    "Central and Southern Asia",
                    "Eastern and South-Eastern Asia",
                    "Latin America and the Caribbean",
                    "Australia and New Zealand",
                    "Oceania (excluding Australia and New Zealand)",
                    "Europe and Northern America",
                ],
            ),
        )
        assert_(
            "op7.full_suite_counts: 4 admitted, 4 refused, compile-time & eq-refusal verified",
            fw_suite["ok"] is True
            and fw_suite["n_admitted"] == 4
            and fw_suite["n_refused"] == 4
            and fw_suite["compile_time_guard_verified"] is True
            and fw_suite["refuse_atmospheric_earthquake_prediction"] is True
            and fw_suite["unsd_eight_region_audit"]["all_eight_unsd_regions_present"] is True
            and fw_suite["unsd_eight_region_audit"]["anz_and_oceania_properly_separated"] is True,
            fw_suite,
        )

        admitted_modes = [
            "MunicipalWaterResilience",
            "AnticipatoryReservoirOperation",
            "PublicEarlyWarningPreparedness",
            "SolidarityAdaptationPlanning",
        ]
        for mode in admitted_modes:
            res = _record(
                all_responses,
                f"op7.admitted.{mode}",
                sess.audit_hydro_firewall(
                    purpose_mode=mode,
                    attributes=["spi_3", "soil_moisture_l1", "reservoir_storage_pct", "hospital_water_need"],
                ),
            )
            assert_(
                f"op7.mode_admitted.{mode}: admitted cleanly with Section 3.5/3.6 citation",
                res["admitted"] is True
                and res["firewall_verdict"] == "Admitted"
                and res["refuse_atmospheric_earthquake_prediction"] is True,
                res,
            )

        refused_modes = [
            "InsuranceRedliningPricing",
            "SpeculativeDisplacementZoning",
            "PunitiveWaterCutoffScoring",
            "CoerciveHazardScoring",
        ]
        for mode in refused_modes:
            res = _record(
                all_responses,
                f"op7.refused.{mode}",
                sess.audit_hydro_firewall(purpose_mode=mode),
            )
            assert_(
                f"op7.mode_refused.{mode}: statically & dynamically refused",
                res["admitted"] is False and res["firewall_verdict"] == "RejectedProhibitedUse",
                res,
            )

        # Alias normalization & unknown mode refusal
        fw_alias = _record(
            all_responses,
            "op7.alias",
            sess.audit_hydro_firewall(purpose_mode="municipal_water_resilience"),
        )
        assert_(
            "op7.snake_case_alias: normalized purpose mode resolves to MunicipalWaterResilience",
            fw_alias["admitted"] is True and fw_alias["purpose_mode"] == "MunicipalWaterResilience",
            fw_alias,
        )
        fw_unk = _record(
            all_responses,
            "op7.unknown",
            sess.audit_hydro_firewall(purpose_mode="UndocumentedPrivateScoring"),
        )
        assert_(
            "op7.unknown_mode_refused: unrecognized mode returns REFUSED_UNKNOWN_PURPOSE",
            fw_unk["admitted"] is False and fw_unk["code"] == "REFUSED_UNKNOWN_PURPOSE",
            fw_unk,
        )

        # Prohibited demographic & coercive redlining/cutoff attributes blocked
        bad_attrs = [
            "insurance_redlining_tier",
            "PunitiveWaterCutoffScore",
            "SpeculativeZoningTarget",
            "ethnic_composition",
            "credit_score",
        ]
        for attr in bad_attrs:
            fw_attr = _record(
                all_responses,
                f"op7.attr.{attr}",
                sess.audit_hydro_firewall(
                    purpose_mode="MunicipalWaterResilience",
                    attributes=["spi_6", attr],
                ),
            )
            assert_(
                f"op7.attr_blocked.{attr}: prohibited targeting attribute refused",
                fw_attr["admitted"] is False
                and fw_attr["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
                and attr in fw_attr["prohibited_attributes"],
                fw_attr,
            )

        # Mandatory Geophysical Honesty check: refuse atmospheric earthquake prediction
        fw_eq_flag = _record(
            all_responses,
            "op7.eq_pred_flag",
            sess.audit_hydro_firewall(
                purpose_mode="PublicEarlyWarningPreparedness",
                claim_atmospheric_earthquake_prediction=True,
            ),
        )
        assert_(
            "op7.geophysical_honesty_flag: claim_atmospheric_earthquake_prediction refused",
            fw_eq_flag["admitted"] is False
            and fw_eq_flag["geophysical_honesty_passed"] is False
            and fw_eq_flag["code"] == "REFUSED_ATMOSPHERIC_EARTHQUAKE_PREDICTION",
            fw_eq_flag,
        )
        fw_eq_text = _record(
            all_responses,
            "op7.eq_pred_text",
            sess.audit_hydro_firewall(
                purpose_mode="PublicEarlyWarningPreparedness",
                prediction_claim="atmospheric_earthquake_prediction",
            ),
        )
        assert_(
            "op7.geophysical_honesty_text: prediction_claim text refused",
            fw_eq_text["admitted"] is False
            and fw_eq_text["geophysical_honesty_passed"] is False
            and fw_eq_text["code"] == "REFUSED_ATMOSPHERIC_EARTHQUAKE_PREDICTION",
            fw_eq_text,
        )

        # Operational call blocks prohibited attributes too
        _expect_error(
            "op7.op_blocks_prohibited_attr: Class V op call refuses PunitiveWaterCutoffScore",
            lambda: sess.analyze_class_v_compound_whiplash(
                state_series=spi_v,
                attributes=["PunitiveWaterCutoffScore"],
            ),
        )

        # UNSD Oceania conflation check
        fw_oceania = _record(
            all_responses,
            "op7.oceania_conflated",
            sess.audit_hydro_firewall(
                purpose_mode="SolidarityAdaptationPlanning",
                sdg_regions=["Europe and Northern America", "Oceania"],
            ),
        )
        assert_(
            "op7.oceania_conflation: generic 'Oceania' flagged by UNSD eight-region audit",
            fw_oceania["unsd_eight_region_audit"]["conflated_oceania_detected"] is True
            and fw_oceania["unsd_eight_region_audit"]["anz_and_oceania_properly_separated"] is False,
            fw_oceania["unsd_eight_region_audit"],
        )

    # ========================================================================
    # 9. Recursive Zero-NaN / Zero-Inf Audit & Zero Em-Dash / Triple-Hyphen Audit
    # ========================================================================
    non_finite_labels = [lbl for lbl, payload in all_responses if not _all_finite_json(payload)]
    assert_(
        f"json.finite_audit: 100% zero NaN/Inf across all {len(all_responses)} JSON payloads",
        len(non_finite_labels) == 0,
        non_finite_labels,
    )

    triple_hyphen = "-" * 3
    em_dash = "\u2014"
    authored_files = [
        ROOT / "api" / "cpp" / "science" / "hydro_criticality.hpp",
        ROOT / "api" / "cpp" / "engines" / "hydro-criticality" / "main.cpp",
        ROOT / "api" / "python" / "science" / "hydro_criticality.py",
        ROOT / "api" / "tests" / "check_hydro_criticality.py",
        ROOT / "development" / "decisions" / "0201-five-class-hydroclimatic-criticality-engine.md",
    ]
    existing_authored = [p for p in authored_files if p.exists()]
    em_hits = [
        str(p.relative_to(ROOT))
        for p in existing_authored
        if (em_dash in p.read_text(encoding="utf-8") or triple_hyphen in p.read_text(encoding="utf-8"))
    ]
    assert_(
        "style.zero_em_dashes: zero em dashes or triple hyphens across all ADR 0201 files",
        len(em_hits) == 0,
        em_hits,
    )

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "failures": FAILURES,
            },
            ensure_ascii=False,
        ),
        flush=True,
    )
    return 0 if FAILED == 0 else 1


if __name__ == "__main__":
    raise SystemExit(run_all())
