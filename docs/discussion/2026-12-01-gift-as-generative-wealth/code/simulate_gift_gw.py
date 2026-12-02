#!/usr/bin/env python3
"""Reproducible verification, multi-archive diplomatic empirical audit, live C++20
cross-verification across four Noetarium engines, and 6-figure publication suite for:
"The Gift as Generative Wealth in Relations and Diplomacy"

Master Seed: 20261201

Suites executed:
  1. Theorem 1 (Coupled Interpretive Alignment, Finite-Time Scaffolding s_co > s_crit,
     500-seed Monte Carlo Noise Bands, Endogenous Angle Rotation) & Theorem 4
     (Non-Commodification / Ledger-Homomorphism Crowding-Out Fold & Hysteresis).
  2. Theorem 2 (Reciprocity Helix vs. Zombie Ritual) + Theorem 3 (Coupled 3D
     Trojan-Horse Relational System (r_A, r_B, r_AB) + Huang's Fading Test g -> 0
     3-Regime Phase Diagram) + Live C++20 `foundations/klimax::registers`
     (2-cell holonomy, 4-party sheaf frustration, anti-cloning, zombie hysteresis,
     Hopf contestation cycles, endogenous operator dynamics, equivalence gate).
  3. Experiment E1: Deep UN Migration MPTF Audit (14 donors, 16 raw IATI XMLs,
     South-South dual donor-recipients MX/PH, exact 2^14=16,384 cooperative-game
     Shapley-Shubik & Banzhaf across q in {50%, 66.67%, 75%}, 6 counterfactual
     pooling rules including exact N=28 dual-chamber 50/50 parity, and live C++20
     `domains/diplomacy` multilateral-phronimos audit + power cross-check).
  4. Experiment E2: World Bank IBRD/IDA 1,000-Project Multilateral Portfolio
     (DPL vs. IPF vs. PforR, IDA vs. IBRD, 1,000-rep bootstrap 95% CIs, missingness)
     + 7,429-PDF Global IO Policy Caveat-Omission Audit (6,809 WB + 620 UN).
  5. Experiment E3: UN OCHA FTS 26-Year Humanitarian Concentration (2000-2025,
     $397.55B sovereign ISO3 / $477.27B total) + Cross-Merged 4-Dataset Diplomatic
     Panel (N = 3,091 economy-years, G = 171 UN M49 economies, 2000-2020):
     Cross-sectional + Two-Way Fixed-Effects (Economy + Year FE) regressions with
     economy-clustered SEs and cluster-bootstrap 95% CIs.
  6. Experiment C2: Live C++20 `foundations/phainein` (2-complex gauge fields,
     Hodge currents, & deterministic §3.6 Care-Ethics Refusal Suite across 6
     diplomatic transfer packages) + Live C++20 `foundations/ploke` (3-layer
     Polycentric Gift Commons vs. Weaponized Hub: supra-Laplacian, GMCC
     percolation & hub-removal shock, Hill/Rao/Forman-Ricci curvature) + 50-seed
     Monte Carlo multi-agent gift network colonization transitions.

Outputs:
  - data/metrics.json (100% finite JSON, allow_nan=False, SHA-256 verified)
  - figures/fig_gift_alignment.pdf
  - figures/fig_gift_helix_colonization.pdf
  - figures/fig_gift_mptf_pooling.pdf
  - figures/fig_gift_wb_ocha_macro.pdf
  - figures/fig_gift_unga_cepii_panel.pdf
  - figures/fig_gift_network_care_refusal.pdf
"""
from __future__ import annotations

import csv
import hashlib
import json
import math
import platform
import sys
import zipfile
import xml.etree.ElementTree as ET
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
from matplotlib.colors import ListedColormap
from matplotlib.lines import Line2D
import numpy as np
import scipy
from scipy import stats
from scipy.integrate import solve_ivp
from scipy.optimize import brentq, minimize_scalar

# =====================================================================
# Master Configuration & Warm Noetarium Academic Palette
# =====================================================================
MASTER_SEED = 20261201
RTOL = 1e-10
ATOL = 1e-12

INK = "#24292E"
ROSE = "#9E3B4D"
ROSEPALE = "#F5E2E6"
LICHEN = "#2F6D59"
LICHENPALE = "#E0EFE9"
AMBER = "#B5651D"
AMBERPALE = "#F7E9D7"
SLATE = "#2C5E8A"
SLATEPALE = "#DFECF5"
PLUM = "#6B5B95"
PLUMPALE = "#EAE6F4"
SAND = "#C8B89A"
SANDPALE = "#F5F1E9"
MUTED = "#5C646D"


def configure_style() -> None:
    plt.rcParams.update({
        "font.family": "serif",
        "font.serif": ["TeX Gyre Pagella", "DejaVu Serif", "Times New Roman"],
        "mathtext.fontset": "dejavuserif",
        "font.size": 9.2,
        "axes.labelsize": 9.3,
        "axes.titlesize": 9.8,
        "axes.titleweight": "bold",
        "axes.titlepad": 7.0,
        "axes.edgecolor": INK,
        "axes.labelcolor": INK,
        "axes.titlecolor": INK,
        "xtick.color": INK,
        "ytick.color": INK,
        "xtick.labelsize": 8.6,
        "ytick.labelsize": 8.6,
        "legend.fontsize": 8.2,
        "axes.spines.top": False,
        "axes.spines.right": False,
        "axes.linewidth": 0.85,
        "lines.linewidth": 1.65,
        "grid.color": "#D4D0C8",
        "grid.linewidth": 0.6,
        "grid.alpha": 0.55,
        "savefig.dpi": 300,
        "savefig.bbox": "tight",
        "savefig.pad_inches": 0.08,
        "pdf.fonttype": 42,
        "ps.fonttype": 42,
    })


def hill(r: float | np.ndarray, K: float) -> float | np.ndarray:
    return (r * r) / (K * K + r * r)


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def assert_all_finite(obj: Any, path: str = "root") -> None:
    if isinstance(obj, bool) or obj is None or isinstance(obj, str):
        return
    if isinstance(obj, (int, float, np.number)):
        if not math.isfinite(float(obj)):
            raise ValueError(f"Non-finite value {obj!r} at {path}")
        return
    if isinstance(obj, list):
        for i, item in enumerate(obj):
            assert_all_finite(item, f"{path}[{i}]")
        return
    if isinstance(obj, dict):
        for k, v in obj.items():
            assert_all_finite(v, f"{path}.{k}")
        return
    raise TypeError(f"Non-JSON type {type(obj)} at {path}")


def bootstrap_ci(
    arr: np.ndarray,
    stat_fn,
    rng: np.random.Generator,
    n_boot: int = 1000,
) -> tuple[float, float]:
    n = len(arr)
    idx = rng.integers(0, n, size=(n_boot, n))
    samples = stat_fn(arr[idx], axis=1)
    lo, hi = np.percentile(samples, [2.5, 97.5])
    return float(lo), float(hi)


# =====================================================================
# Suite 1: Theorem 1 (Alignment, Scaffolding, MC Noise, Coupled Angle)
#        + Live C++20 `klimax::registers` Endogenous Operator Dynamics
#        + Theorem 4 (Non-Commodification Crowding-Out Fold & Hysteresis)
# =====================================================================
def run_suite1_alignment_and_commodification(figdir: Path, mn: Any) -> dict[str, Any]:
    rng = np.random.default_rng(MASTER_SEED + 1)

    eta, delta_r, g_val = 2.0, 0.45, 1.0
    K_A, K_B_eq, K_B_asym = 0.80, 0.80, 2.20
    K_eff_eq = math.sqrt(K_A * K_B_eq)       # 0.800
    K_eff_asym = math.sqrt(K_A * K_B_asym)   # 1.32665
    psi_crit_eq = (2.0 * delta_r * K_eff_eq) / (eta * g_val)      # 0.36
    psi_crit_asym = (2.0 * delta_r * K_eff_asym) / (eta * g_val)  # 0.59699

    def r_eq_branch(psi: float, K_eff: float) -> tuple[float, float]:
        if psi <= 0.0:
            return np.nan, np.nan
        disc = (eta * psi * g_val) ** 2 - 4.0 * (delta_r ** 2) * (K_eff ** 2)
        if disc < 0.0:
            return np.nan, np.nan
        s = math.sqrt(disc)
        return (eta * psi * g_val - s) / (2.0 * delta_r), (eta * psi * g_val + s) / (2.0 * delta_r)

    psi_grid = np.linspace(0.0, 1.0, 350)
    r_lo_eq, r_hi_eq = map(np.array, zip(*(r_eq_branch(p, K_eff_eq) for p in psi_grid)))
    r_lo_as, r_hi_as = map(np.array, zip(*(r_eq_branch(p, K_eff_asym) for p in psi_grid)))

    # Exact critical scaffolding s_crit from vacuum r(0) = 0 at psi = 0.50 (balanced pair)
    psi_test = 0.50
    r_lo_t, r_hi_t = r_eq_branch(psi_test, K_eff_eq)
    opt_s = minimize_scalar(
        lambda r: -(delta_r * r - eta * psi_test * g_val * hill(r, K_eff_eq)),
        bounds=(0.0, r_lo_t),
        method="bounded",
    )
    r_peak = float(opt_s.x)
    s_crit = float(delta_r * r_peak - eta * psi_test * g_val * hill(r_peak, K_eff_eq))

    # Verify finite-window scaffolding + removal (s_co -> 0 after T_scaf)
    def scaf_ode(t: float, y: list[float], s_val: float, T_scaf: float) -> list[float]:
        r = max(0.0, y[0])
        sc = s_val if t <= T_scaf else 0.0
        return [eta * psi_test * g_val * hill(r, K_eff_eq) - delta_r * r + sc]

    sol_sub = solve_ivp(scaf_ode, (0.0, 80.0), [0.0], args=(0.85 * s_crit, 25.0),
                        method="DOP853", rtol=RTOL, atol=ATOL)
    sol_short = solve_ivp(scaf_ode, (0.0, 80.0), [0.0], args=(1.35 * s_crit, 12.0),
                          method="DOP853", rtol=RTOL, atol=ATOL)
    sol_sup = solve_ivp(scaf_ode, (0.0, 80.0), [0.0], args=(1.60 * s_crit, 18.0),
                        method="DOP853", rtol=RTOL, atol=ATOL)
    assert float(sol_sub.y[0, -1]) < 1e-6
    assert float(sol_short.y[0, -1]) < 1e-6
    assert abs(float(sol_sup.y[0, -1]) - r_hi_t) < 1e-6

    # 500-seed Monte Carlo stochastic scaffolding activation across s_co / s_crit
    N_MC = 500
    dt_mc = 0.05
    sigma_mc = 0.055
    s_ratios = np.linspace(0.0, 2.2, 23)
    steps_scaf = int(20.0 / dt_mc)
    steps_tot = int(45.0 / dt_mc)
    mc_prob = []
    mc_q10, mc_q50, mc_q90 = [], [], []
    for sr in s_ratios:
        sv = float(sr * s_crit)
        r_mc = np.zeros(N_MC, dtype=float)
        for k in range(steps_tot):
            sc = sv if k < steps_scaf else 0.0
            drift = eta * psi_test * g_val * hill(r_mc, K_eff_eq) - delta_r * r_mc + sc
            noise = sigma_mc * math.sqrt(dt_mc) * rng.standard_normal(N_MC)
            r_mc = np.maximum(0.0, r_mc + drift * dt_mc + noise)
        mc_prob.append(float(np.mean(r_mc > 0.5 * r_hi_t)))
        q10, q50, q90 = np.percentile(r_mc, [10.0, 50.0, 90.0])
        mc_q10.append(float(q10))
        mc_q50.append(float(q50))
        mc_q90.append(float(q90))

    # 500-seed Monte Carlo noisy fold trajectories across psi (starting from r0=0.85, balanced)
    psi_mc_grid = np.linspace(0.20, 0.90, 29)
    mc_fold_q10, mc_fold_q50, mc_fold_q90, mc_fold_act = [], [], [], []
    for pv in psi_mc_grid:
        r_mc = np.full(N_MC, 0.85, dtype=float)
        for _ in range(int(35.0 / dt_mc)):
            drift = eta * pv * g_val * hill(r_mc, K_eff_eq) - delta_r * r_mc
            noise = 0.065 * math.sqrt(dt_mc) * rng.standard_normal(N_MC)
            r_mc = np.maximum(0.0, r_mc + drift * dt_mc + noise)
        q10, q50, q90 = np.percentile(r_mc, [10.0, 50.0, 90.0])
        mc_fold_q10.append(float(q10))
        mc_fold_q50.append(float(q50))
        mc_fold_q90.append(float(q90))
        mc_fold_act.append(float(np.mean(r_mc > 0.5)))

    # Coupled endogenous interpretive angle ODE (r, theta_B)
    def coupled_angle_ode(_t: float, y: list[float], lam_r: float, lam_m: float, m_susp: float) -> list[float]:
        r = max(0.0, y[0])
        th = y[1]
        psi_t = max(0.0, math.cos(th))
        dr = eta * psi_t * g_val * hill(r, K_eff_eq) - delta_r * r + 0.06
        dth = (-lam_r * r * math.sin(th) + lam_m * m_susp * math.sin(math.pi / 2.0 - th)) / 3.5
        return [dr, dth]

    sol_ang_awake = solve_ivp(coupled_angle_ode, (0.0, 40.0), [0.35, 1.32], args=(0.90, 0.15, 0.50),
                              method="DOP853", rtol=RTOL, atol=ATOL)
    sol_ang_cap = solve_ivp(coupled_angle_ode, (0.0, 40.0), [0.35, 1.32], args=(0.20, 1.10, 1.40),
                            method="DOP853", rtol=RTOL, atol=ATOL)

    # Live C++20 `klimax::registers` endogenous operator dynamics (Horizon-Shift vs Echo-Chamber Capture vs Breakthrough)
    rm_ref = mn.analyze_separated_rm_regimes(gamma_rm=0.35, gamma_mr=0.15, h_m=0.0, r0=1.0, m0=0.0)
    m_s_ref = float(rm_ref["thresholds"]["m_s"])
    op_hor = mn.simulate_endogenous_operator_dynamics(
        mode="horizon_shift", gamma_rm=0.40, lambda_r=1.0, lambda_m=0.0,
        r_const=1.0, m0=0.0, theta0=1.4507963267948965, t_end=25.0, n_eval=501, return_series=True,
    )
    op_cap = mn.simulate_endogenous_operator_dynamics(
        mode="interpretive_capture", gamma_rm=0.75, lambda_r=0.80, lambda_m=1.00,
        r_const=1.0, m0=m_s_ref, theta0=0.18, t_end=35.0, n_eval=701, return_series=True,
    )
    op_open = mn.simulate_endogenous_operator_dynamics(
        mode="interpretive_capture", gamma_rm=0.75, lambda_r=3.20, lambda_m=1.00,
        r_const=1.0, m0=m_s_ref, theta0=0.18, t_end=35.0, n_eval=701, return_series=True,
    )

    # Theorem 4: Non-Commodification / Ledger-Homomorphism Crowding-Out
    psi0_com = 0.85
    gamma_com = 1.35
    thresh_com = (2.0 * delta_r * K_eff_eq) / eta  # 0.36

    def psi_eff_com(lam: float) -> float:
        return psi0_com * math.exp(-gamma_com * lam) * (1.0 - lam) * g_val

    lam_crit = float(brentq(lambda l: psi_eff_com(l) - thresh_com, 0.0, 0.999))
    lam_grid = np.linspace(0.0, 0.70, 300)
    r_com_hi = np.full_like(lam_grid, np.nan)
    r_com_lo = np.full_like(lam_grid, np.nan)
    for i, lv in enumerate(lam_grid):
        pe = psi_eff_com(float(lv))
        disc = (eta * pe) ** 2 - 4.0 * (delta_r ** 2) * (K_eff_eq ** 2)
        if disc >= 0.0:
            s = math.sqrt(disc)
            r_com_lo[i] = (eta * pe - s) / (2.0 * delta_r)
            r_com_hi[i] = (eta * pe + s) / (2.0 * delta_r)

    # Dynamic forward & backward quasi-static hysteresis sweep across lambda_com
    lam_fwd = np.linspace(0.0, 0.65, 66)
    r_fwd = []
    r_curr = float(r_com_hi[0])
    for lv in lam_fwd:
        pe = psi_eff_com(float(lv))
        sol = solve_ivp(lambda _t, y: [eta * pe * hill(max(0.0, y[0]), K_eff_eq) - delta_r * max(0.0, y[0])],
                        (0.0, 35.0), [r_curr], method="DOP853", rtol=1e-9, atol=1e-11)
        r_curr = max(0.0, float(sol.y[0, -1]))
        r_fwd.append(r_curr)
    lam_bwd = lam_fwd[::-1]
    r_bwd = []
    r_curr = r_fwd[-1] + 0.02  # tiny baseline perturbation after commodification collapse
    for lv in lam_bwd:
        pe = psi_eff_com(float(lv))
        sol = solve_ivp(lambda _t, y: [eta * pe * hill(max(0.0, y[0]), K_eff_eq) - delta_r * max(0.0, y[0])],
                        (0.0, 35.0), [r_curr], method="DOP853", rtol=1e-9, atol=1e-11)
        r_curr = max(0.0, float(sol.y[0, -1]))
        r_bwd.append(r_curr)

    # ---------- Figure 1: fig_gift_alignment.pdf (1x3) ----------
    fig, axes = plt.subplots(1, 3, figsize=(12.2, 4.05), constrained_layout=True)

    # Panel (a): Thm 1 Folds + 500-seed MC band + Clean left-side Scaffolding inset
    ax = axes[0]
    ax.fill_between(psi_mc_grid, mc_fold_q10, mc_fold_q90, color=LICHENPALE, alpha=0.85,
                    label="500-seed MC 10th-90th pct")
    ax.plot(psi_grid, r_hi_eq, color=LICHEN, lw=1.95,
            label=rf"Balanced ($K_{{\mathrm{{eff}}}}={K_eff_eq:.2f}$, $\psi_c={psi_crit_eq:.2f}$)")
    ax.plot(psi_grid, r_lo_eq, color=LICHEN, lw=1.15, ls="--")
    ax.plot(psi_grid, r_hi_as, color=ROSE, lw=1.95,
            label=rf"Asymmetric ($K_{{\mathrm{{eff}}}}={K_eff_asym:.2f}$, $\psi_c={psi_crit_asym:.2f}$)")
    ax.plot(psi_grid, r_lo_as, color=ROSE, lw=1.15, ls="--")
    ax.axvline(psi_crit_eq, color=LICHEN, lw=0.9, ls=":", alpha=0.7)
    ax.axvline(psi_crit_asym, color=ROSE, lw=0.9, ls=":", alpha=0.7)
    ax.grid(True, ls="--")
    ax.set(xlim=(0.0, 1.0), ylim=(-0.18, 4.65),
           xlabel=r"Interpretive alignment $\psi = \cos(\theta_A - \theta_B)$",
           ylabel=r"Equilibrium relational wealth $r^*$",
           title="(a) Alignment Folds & MC Band (Thm 1)")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper left", fontsize=7.5)
    # Inset placed strictly left of psi_crit=0.36 with clear left margin (zero overlap!)
    ins = ax.inset_axes([0.11, 0.32, 0.23, 0.29])
    ins.set_facecolor("white")
    ins.plot(s_ratios, mc_prob, color=SLATE, lw=1.6)
    ins.axvline(1.0, color=AMBER, lw=0.95, ls="--")
    ins.fill_between(s_ratios, 0.0, mc_prob, color=SLATEPALE, alpha=0.65)
    ins.set_xlim(0.0, 2.2)
    ins.set_ylim(-0.04, 1.08)
    ins.set_xticks([0, 1, 2])
    ins.set_yticks([0.0, 0.5, 1.0])
    ins.set_xlabel(r"$s_{\mathrm{co}}/s_{\mathrm{crit}}$", fontsize=6.8, labelpad=1.0)
    ins.set_ylabel("Prob.", fontsize=6.8, labelpad=1.0)
    ins.tick_params(labelsize=6.4)
    ins.set_title(r"Scaffolding", fontsize=6.9, pad=2.0)
    ins.grid(True, ls=":", alpha=0.55)

    # Panel (b): Live C++20 klimax::registers Endogenous Operator Rotation
    # Note: In horizon_shift (Thm 7), theta -> 0 is relational alignment (cos(theta) -> 1).
    # In interpretive_capture (Thm 8), theta_m = 0 is zombie manifesture and theta -> pi/2
    # is relational attunement (sin(theta) -> 1; kernel_blindness = cos^2(theta)).
    ax = axes[1]
    t_h = np.array(op_hor["t_series"])
    att_h = np.cos(np.array(op_hor["theta_series"]))
    m_h = np.array(op_hor["m_series"])
    t_c = np.array(op_cap["t_series"])
    att_c = np.sin(np.array(op_cap["theta_series"]))
    t_o = np.array(op_open["t_series"])
    att_o = np.sin(np.array(op_open["theta_series"]))

    ax.plot(t_h, att_h, color=LICHEN, lw=1.95, label=r"Horizon-shift awakening ($\cos\theta \to 1$)")
    ax.plot(t_h, m_h / max(float(m_h.max()), 1.0), color=SLATE, lw=1.45, ls="--",
            label=r"Crystallized norm $m(t)/m_{\max}$")
    ax.plot(t_o, att_o, color=AMBER, lw=1.85, ls="-.",
            label=rf"Attuned breakthrough ($\chi_{{\mathrm{{cap}}}}={op_open['chi_cap']:.2f}<1$)")
    ax.plot(t_c, att_c, color=ROSE, lw=1.95,
            label=rf"Echo-chamber capture ($\chi_{{\mathrm{{cap}}}}={op_cap['chi_cap']:.2f}>1$)")
    ax.axvline(float(op_hor["t_hor_exact"]), color=LICHEN, lw=0.95, ls=":", alpha=0.8)
    ax.annotate(rf"$t_{{\mathrm{{hor}}}}={op_hor['t_hor_exact']:.2f}$",
                xy=(float(op_hor["t_hor_exact"]), 0.30), xytext=(0.7, 0.72),
                fontsize=7.8, color=LICHEN, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": LICHEN, "lw": 0.9})
    ax.grid(True, ls="--")
    ax.set(xlim=(0.0, 25.0), ylim=(-0.05, 1.08),
           xlabel="Time $t$ (C++20 klimax::registers)",
           ylabel="Relational attunement / norm",
           title="(b) Dynamic Kernel Rotation (C++20)")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="center right", bbox_to_anchor=(0.99, 0.44), fontsize=7.2)

    # Panel (c): Thm 4 Non-Commodification / Ledger-Homomorphism Crowding-Out
    ax = axes[2]
    ax.axvspan(lam_crit, 0.68, color=ROSEPALE, alpha=0.55, zorder=0)
    ax.plot(lam_grid, r_com_hi, color=SLATE, lw=2.0, label=r"Stable gift branch $r_+^*(\lambda_{\mathrm{com}})$")
    ax.plot(lam_grid, r_com_lo, color=SLATE, lw=1.15, ls="--", label=r"Unstable separatrix $r_-^*$")
    ax.plot(lam_fwd, r_fwd, color=ROSE, lw=1.6, ls="-", alpha=0.85, label="Forward monetization sweep")
    ax.plot(lam_bwd, r_bwd, color=AMBER, lw=1.75, ls=":", label="Reverse de-monetization (hysteresis)")
    ax.axvline(lam_crit, color=INK, lw=1.1, ls="--")
    ax.scatter([lam_crit], [K_eff_eq], s=48, color=ROSE, edgecolor=INK, zorder=6)
    ax.annotate(rf"Crowding-out fold" + "\n" + rf"$\lambda_{{\mathrm{{com}}}}^{{\mathrm{{crit}}}}={lam_crit:.3f}$",
                xy=(lam_crit, K_eff_eq), xytext=(lam_crit + 0.055, 1.62),
                fontsize=7.8, color=ROSE, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": ROSE, "lw": 0.9})
    ax.annotate("Collapsed\nledger trap\n(needs scaffold)", xy=(0.18, 0.07), xytext=(0.025, 0.56),
                fontsize=7.4, color=AMBER,
                arrowprops={"arrowstyle": "->", "color": AMBER, "lw": 0.85})
    ax.grid(True, ls="--")
    ax.set(xlim=(0.0, 0.65), ylim=(-0.15, 3.85),
           xlabel=r"Commodification / ledger fraction $\lambda_{\mathrm{com}}$",
           ylabel=r"Relational wealth $r^*$",
           title="(c) Non-Commodification Collapse (Thm 4)")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper right", fontsize=7.2)

    fig.savefig(figdir / "fig_gift_alignment.pdf", metadata={"CreationDate": None})
    plt.close(fig)

    return {
        "psi_crit_balanced": float(psi_crit_eq),
        "psi_crit_asymmetric": float(psi_crit_asym),
        "balanced_eq_at_050": float(r_hi_t),
        "balanced_unstable_at_050": float(r_lo_t),
        "scaffolding_s_crit_at_050": float(s_crit),
        "scaffolding_r_peak": float(r_peak),
        "scaffolding_subcritical_terminal": float(sol_sub.y[0, -1]),
        "scaffolding_premature_withdrawal_terminal": float(sol_short.y[0, -1]),
        "scaffolding_supercritical_terminal": float(sol_sup.y[0, -1]),
        "mc_n_seeds": N_MC,
        "mc_activation_prob_at_0": float(mc_prob[0]),
        "mc_activation_prob_at_scrit": float(mc_prob[10]),
        "mc_activation_prob_at_2scrit": float(mc_prob[20]),
        "coupled_angle_awakening_terminal": [float(sol_ang_awake.y[0, -1]), float(math.cos(sol_ang_awake.y[1, -1]))],
        "coupled_angle_capture_terminal": [float(sol_ang_cap.y[0, -1]), float(math.cos(sol_ang_cap.y[1, -1]))],
        "cpp_klimax_horizon_shift": {
            "regime": op_hor["regime_classification"],
            "theta_cryst": float(op_hor["theta_cryst"]),
            "t_hor_exact": float(op_hor["t_hor_exact"]),
            "terminal_m": float(op_hor["terminal_m"]),
        },
        "cpp_klimax_echo_capture": {
            "regime": op_cap["regime_classification"],
            "chi_cap": float(op_cap["chi_cap"]),
            "kernel_blindness_terminal": float(op_cap["kernel_blindness_terminal"]),
            "terminal_m": float(op_cap["terminal_m"]),
        },
        "cpp_klimax_attuned_breakthrough": {
            "regime": op_open["regime_classification"],
            "chi_cap": float(op_open["chi_cap"]),
            "kernel_blindness_terminal": float(op_open["kernel_blindness_terminal"]),
            "terminal_m": float(op_open["terminal_m"]),
        },
        "theorem4_non_commodification": {
            "psi0": psi0_com,
            "gamma_com": gamma_com,
            "lambda_com_crit": lam_crit,
            "r_at_zero_commodification": float(r_com_hi[0]),
            "r_analytical_at_fold": float(K_eff_eq),
            "lambda_last_grid_before_fold": float(lam_grid[np.nanargmax(np.where(np.isfinite(r_com_hi), lam_grid, -1.0))]),
            "r_just_before_fold": float(r_com_hi[np.nanargmax(np.where(np.isfinite(r_com_hi), lam_grid, -1.0))]),
            "forward_terminal_collapsed": float(r_fwd[-1]),
            "reverse_hysteresis_terminal_at_0": float(r_bwd[-1]),
        },
    }


# =====================================================================
# Suite 2: Theorem 2 (Reciprocity Helix) + Theorem 3 (Coupled 3D
#          Trojan-Horse System + Huang's Fading Test g -> 0)
#          + Full Live C++20 `klimax::registers` Suite C1
# =====================================================================
def run_suite2_helix_colonization_c1(figdir: Path, mn: Any) -> dict[str, Any]:
    # --- Part A: Theorem 2 Reciprocity Helix vs. Zombie Ritual ---
    mu, kappa, delta_g = 0.72, 1.85, 0.16
    eta, psi, delta_r, K = 2.2, 0.90, 0.42, 1.0

    def h_phi(r: float | np.ndarray, phi: float) -> float | np.ndarray:
        return (mu * r) / (mu * r + delta_g + phi * kappa * hill(r, K))

    def g_rel(r: float | np.ndarray) -> float | np.ndarray:
        return (delta_r / (eta * psi)) * (r + (K ** 2) / r)

    r_scan = np.linspace(0.15, 7.0, 2000)
    phi_crit = float(brentq(lambda pv: float(np.max(h_phi(r_scan, pv) - g_rel(r_scan))), 0.05, 1.20))
    phi_helix, phi_zombie = 0.12, 1.00
    r_up = float(brentq(lambda r: float(h_phi(r, phi_helix) - g_rel(r)), K, 10.0))
    g_up = float(g_rel(r_up))

    def helix_ode(_t: float, x: list[float], phi: float) -> list[float]:
        g, r = x
        c = hill(r, K)
        return [mu * r * (1.0 - g) - phi * kappa * g * c - delta_g * g, eta * psi * g * c - delta_r * r]

    t_h = np.linspace(0.0, 50.0, 1001)
    sol_h = solve_ivp(helix_ode, (0.0, 50.0), [0.80, 1.35], args=(phi_helix,),
                      t_eval=t_h, method="DOP853", rtol=RTOL, atol=ATOL)
    sol_z = solve_ivp(helix_ode, (0.0, 50.0), [0.80, 1.35], args=(phi_zombie,),
                      t_eval=t_h, method="DOP853", rtol=RTOL, atol=ATOL)

    # --- Part B: Live C++20 `klimax::registers` Suite C1 ---
    cpx_4 = mn.analyze_three_register_complex(
        procedural_holonomy={
            "x0": [0.0, 0.0],
            "path1_steps": ["revise", "allocate"],
            "path2_steps": ["allocate", "revise"],
        },
        sheaf_frustration={
            "n_nodes": 4,
            "edges": [[0, 1], [1, 2], [2, 3], [3, 0], [0, 2]],
            "stalk_dim": 1,
            "section_rho": [1.0, 0.85, 0.40, 0.70],
        },
        principal_recognition={
            "principal_ids": [0] * 25 + [1, 2, 3],
            "signals": [1.0] * 25 + [-1.0, -1.0, -1.0],
            "polarity": 1.0,
            "theta_gate": 0.5,
        },
    )
    cpx_cons = mn.analyze_three_register_complex(
        sheaf_frustration={
            "n_nodes": 4,
            "edges": [[0, 1], [1, 2], [2, 3], [3, 0], [0, 2]],
            "stalk_dim": 1,
            "section_rho": [0.85, 0.85, 0.85, 0.85],
        },
        principal_recognition={
            "principal_ids": [0, 1, 2, 3],
            "signals": [1.0, -1.0, -1.0, -1.0],
            "polarity": 1.0,
            "theta_gate": 0.5,
        },
    )
    rm_tacit = mn.analyze_separated_rm_regimes(gamma_rm=0.0, gamma_mr=0.0, h_m=0.0, r0=0.15, m0=0.12)
    rm_cryst = mn.analyze_separated_rm_regimes(gamma_rm=0.35, gamma_mr=0.15, h_m=0.0, r0=1.0, m0=0.0)
    rm_zombie = mn.analyze_separated_rm_regimes(
        gamma_rm=0.35, gamma_mr=0.0, h_m=0.0, r0=1.0, m0=0.0,
        enable_collapse=True, t_collapse=10.0, mu_r_post=-1.2, t_end=35.0, n_eval=701, return_series=True,
    )
    hopf = mn.analyze_hopf_contestation(
        mu_r=1.35, r0=0.05, m0=0.0, t_end=60.0, n_eval=1201, return_series=True,
    )
    gate = mn.evaluate_recognition_equivalence_gate()

    # --- Part C: Theorem 3 Coupled 3D Trojan-Horse Relational System + Huang's Fading Test ---
    p3 = dict(
        eta_A=2.0, eta_B=2.0, eta_AB=1.6,
        K_A=0.80, K_B=0.85, K_AB=0.90, K_S=0.80, K_C=0.80,
        sigma_A=1.30, sigma_B=1.35, sigma_AB=1.55,
        beta_ext=0.48,
        delta_A=0.38, delta_B=0.38, delta_AB=0.40,
        xi_B=0.55, xi_AB=0.45,
        psi=0.90,
    )
    T_fade = 45.0

    def trojan_3d(t: float, y: list[float], alpha: float, b0: float, t_fade: float | None = T_fade) -> list[float]:
        rA, rB, rAB = max(0.0, y[0]), max(0.0, y[1]), max(0.0, y[2])
        g_t = 1.0 if (t_fade is None or t < t_fade) else 0.0
        ext = p3["beta_ext"] * alpha * (rA * rB) / (1.0 + rA)
        hS = hill(rAB, p3["K_S"])
        drA = (p3["eta_A"] * alpha * g_t + p3["sigma_A"] * hS) * hill(rA, p3["K_A"]) + ext - p3["delta_A"] * rA
        drB = (p3["eta_B"] * (1.0 - alpha) * g_t + p3["sigma_B"] * hS) * hill(rB, p3["K_B"]) - ext - (p3["delta_B"] + p3["xi_B"] * b0) * rB
        pair = (rA * rB) / (p3["K_AB"] ** 2 + rA * rB)
        drAB = (
            p3["eta_AB"] * p3["psi"] * 2.0 * math.sqrt(max(0.0, alpha * (1.0 - alpha))) * g_t * pair
            + p3["sigma_AB"] * pair * hill(rAB, p3["K_C"])
            - (p3["delta_AB"] + p3["xi_AB"] * b0) * rAB
        )
        return [drA, drB, drAB]

    # Exact DOP853 trajectories for 3 canonical regimes across Huang's Fading Test (t in [0, 100], withdrawal at t=45)
    t_pre = np.linspace(0.0, T_fade, 451)
    t_post = np.linspace(T_fade, 105.0, 601)
    t_full = np.concatenate([t_pre, t_post[1:]])

    def sim_fading_exact(alpha: float, b0: float) -> dict[str, Any]:
        s1 = solve_ivp(trojan_3d, (0.0, T_fade), [1.5, 1.5, 1.2], args=(alpha, b0, T_fade),
                       t_eval=t_pre, method="DOP853", rtol=RTOL, atol=ATOL)
        s2 = solve_ivp(trojan_3d, (T_fade, 105.0), list(s1.y[:, -1]), args=(alpha, b0, T_fade),
                       t_eval=t_post, method="DOP853", rtol=RTOL, atol=ATOL)
        Y = np.concatenate([s1.y, s2.y[:, 1:]], axis=1)
        pre_eq = s1.y[:, -1]
        post_eq = s2.y[:, -1]
        retention = float(post_eq[1] / max(pre_eq[1], 1e-12)) if pre_eq[1] > 0.15 else 0.0
        return {
            "alpha_ctrl": alpha, "b0": b0,
            "pre_fade_rA_rB_rAB": [float(v) for v in pre_eq],
            "post_fade_rA_rB_rAB": [float(v) for v in post_eq],
            "fading_retention_rB": retention,
            "Y": Y,
        }

    pt_gen = sim_fading_exact(0.38, 0.05)   # Autonomous Generative Gift
    pt_pat = sim_fading_exact(0.48, 0.40)   # Cash-Dependent Patronage (fails Fading Test!)
    pt_col = sim_fading_exact(0.84, 0.60)   # Immediate Trojan-Horse Colonization
    assert pt_gen["post_fade_rA_rB_rAB"][1] > 1.5 and pt_gen["post_fade_rA_rB_rAB"][2] > 1.5
    assert pt_pat["pre_fade_rA_rB_rAB"][1] > 1.5 and pt_pat["post_fade_rA_rB_rAB"][1] < 1e-4
    assert pt_col["pre_fade_rA_rB_rAB"][1] < 1e-3 and pt_col["pre_fade_rA_rB_rAB"][0] > 2.5

    # Vectorized RK4 phase diagram over 81 x 81 (b0, alpha_ctrl) grid for silky-smooth boundaries
    n_grid = 81
    b0_vec = np.linspace(0.0, 1.0, n_grid)
    al_vec = np.linspace(0.05, 0.95, n_grid)
    B0, AL = np.meshgrid(b0_vec, al_vec)

    def rk4_3d_grid(rA, rB, rAB, g_t, n_steps, dt=0.05):
        sqrt_term = 2.0 * np.sqrt(np.maximum(0.0, AL * (1.0 - AL)))
        def rhs(a_, b_, c_):
            a_ = np.maximum(0.0, a_)
            b_ = np.maximum(0.0, b_)
            c_ = np.maximum(0.0, c_)
            ext = p3["beta_ext"] * AL * (a_ * b_) / (1.0 + a_)
            hS = (c_ * c_) / (p3["K_S"] ** 2 + c_ * c_)
            da = (p3["eta_A"] * AL * g_t + p3["sigma_A"] * hS) * (a_ * a_) / (p3["K_A"] ** 2 + a_ * a_) + ext - p3["delta_A"] * a_
            db = (p3["eta_B"] * (1.0 - AL) * g_t + p3["sigma_B"] * hS) * (b_ * b_) / (p3["K_B"] ** 2 + b_ * b_) - ext - (p3["delta_B"] + p3["xi_B"] * B0) * b_
            pair = (a_ * b_) / (p3["K_AB"] ** 2 + a_ * b_)
            dc = (p3["eta_AB"] * p3["psi"] * sqrt_term * g_t + p3["sigma_AB"] * (c_ * c_) / (p3["K_C"] ** 2 + c_ * c_)) * pair - (p3["delta_AB"] + p3["xi_AB"] * B0) * c_
            return da, db, dc
        for _ in range(n_steps):
            k1a, k1b, k1c = rhs(rA, rB, rAB)
            k2a, k2b, k2c = rhs(rA + 0.5 * dt * k1a, rB + 0.5 * dt * k1b, rAB + 0.5 * dt * k1c)
            k3a, k3b, k3c = rhs(rA + 0.5 * dt * k2a, rB + 0.5 * dt * k2b, rAB + 0.5 * dt * k2c)
            k4a, k4b, k4c = rhs(rA + dt * k3a, rB + dt * k3b, rAB + dt * k3c)
            rA = np.maximum(0.0, rA + (dt / 6.0) * (k1a + 2 * k2a + 2 * k3a + k4a))
            rB = np.maximum(0.0, rB + (dt / 6.0) * (k1b + 2 * k2b + 2 * k3b + k4b))
            rAB = np.maximum(0.0, rAB + (dt / 6.0) * (k1c + 2 * k2c + 2 * k3c + k4c))
        return rA, rB, rAB

    rA0 = np.full_like(B0, 1.5)
    rB0 = np.full_like(B0, 1.5)
    rAB0 = np.full_like(B0, 1.2)
    rA_pre, rB_pre, rAB_pre = rk4_3d_grid(rA0, rB0, rAB0, 1.0, 900, dt=0.05)
    rA_post, rB_post, rAB_post = rk4_3d_grid(rA_pre, rB_pre, rAB_pre, 0.0, 1400, dt=0.05)

    regime_map = np.zeros_like(B0, dtype=int)
    regime_map[rB_post < 0.15] = 1  # Cash-dependent patronage
    regime_map[rB_pre < 0.15] = 2   # Immediate Trojan-horse colonization
    frac_aut = float(np.mean(regime_map == 0))
    frac_pat = float(np.mean(regime_map == 1))
    frac_col = float(np.mean(regime_map == 2))

    # Classical uncoupled analytical bound for comparison
    alpha_decoupled = np.clip(1.0 - (2.0 * (p3["delta_B"] + p3["xi_B"] * b0_vec) * p3["K_B"]) / p3["eta_B"], 0.0, 1.0)

    # ---------- Figure 2: fig_gift_helix_colonization.pdf (2x2) ----------
    fig, axes = plt.subplots(2, 2, figsize=(10.5, 6.7), constrained_layout=True)

    # Panel (a): Thm 2 Reciprocity Helix vs. Live C++20 Zombie Hysteresis & Hopf Cycles
    ax = axes[0, 0]
    t_z = np.array(rm_zombie["t_series"])
    r_z = np.array(rm_zombie["r_series"])
    m_z = np.array(rm_zombie["m_series"])
    t_hp = np.array(hopf["t_series"])
    r_hp = np.array(hopf["r_series"])
    ax.plot(t_h, sol_h.y[0], color=LICHEN, lw=1.95, label=rf"Helix openness $g(t)$ ($\phi=0.12 < \phi_c={phi_crit:.2f}$)")
    ax.plot(t_z, m_z / 2.0, color=ROSE, lw=1.95, label=rf"C++20 zombie treaty $m(t)/2$ (pinned $m_s/2={rm_zombie['terminal_m']/2:.2f}$)")
    ax.plot(t_z, r_z / 2.0, color=ROSE, lw=1.45, ls="--", label=r"C++20 zombie relational life $r(t)/2 \to 0$")
    ax.plot(t_hp, 0.5 + 0.35 * r_hp, color=SLATE, lw=1.35, ls="-.", alpha=0.92,
            label=rf"C++20 Hopf contestation cycle ($T={hopf['estimated_period']:.2f}$)")
    ax.axvline(10.0, color=AMBER, lw=1.0, ls=":")
    ax.annotate("Relational\ncollapse ($t=10$)", xy=(10.0, 0.16), xytext=(1.2, 0.04),
                fontsize=7.5, color=AMBER, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": AMBER, "lw": 0.85})
    ax.grid(True, ls="--")
    ax.set(xlim=(0.0, 35.0), ylim=(-0.05, 1.38),
           xlabel="Dimensionless time $t$",
           ylabel="Scaled openness / norm / relation",
           title="(a) Reciprocity Helix vs. C++20 Zombie & Hopf Regimes")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper right", fontsize=7.2)

    # Panel (b): Coupled 3D Trojan-Horse Phase Diagram over (b0, alpha_ctrl)
    ax = axes[0, 1]
    cmap3 = ListedColormap([LICHENPALE, AMBERPALE, ROSEPALE])
    ax.contourf(b0_vec, al_vec, regime_map, levels=[-0.5, 0.5, 1.5, 2.5], cmap=cmap3, zorder=0)
    ax.contour(b0_vec, al_vec, regime_map, levels=[0.5, 1.5], colors=[LICHEN, ROSE], linewidths=1.55, zorder=2)
    ax.plot(b0_vec, alpha_decoupled, color=INK, lw=1.35, ls="--", zorder=3)
    pts_cfg = [
        (pt_gen, "Generative\n(autonomous)", LICHEN, (0.04, 0.49)),
        (pt_pat, "Patronage\n(fails fade)", AMBER, (0.58, 0.30)),
        (pt_col, "Trojan horse\n(colonizes)", ROSE, (0.67, 0.84)),
    ]
    for pt, lbl, col, txt_xy in pts_cfg:
        ax.scatter([pt["b0"]], [pt["alpha_ctrl"]], s=55, color=col, edgecolor=INK, lw=0.9, zorder=6)
        ax.annotate(lbl, xy=(pt["b0"], pt["alpha_ctrl"]), xytext=txt_xy, fontsize=7.6,
                    color=col, fontweight="bold",
                    arrowprops={"arrowstyle": "->", "color": col, "lw": 0.9})
    leg_patches = [
        mpatches.Patch(facecolor=LICHENPALE, edgecolor=LICHEN, label="Autonomous generative"),
        mpatches.Patch(facecolor=AMBERPALE, edgecolor=AMBER, label="Cash-dependent patronage"),
        mpatches.Patch(facecolor=ROSEPALE, edgecolor=ROSE, label="Trojan-horse colonization"),
        Line2D([0], [0], color=INK, lw=1.35, ls="--", label="Uncoupled bound"),
    ]
    ax.set(xlim=(0.0, 1.0), ylim=(0.05, 0.95),
           xlabel=r"Debt / conditionality burden $b_0$",
           ylabel=r"Donor control share $\alpha_{\mathrm{ctrl}}$",
           title="(b) Coupled 3D Trojan-Horse Phase Diagram (Thm 3)")
    ax.legend(handles=leg_patches, frameon=True, facecolor="white", edgecolor=SAND,
              framealpha=0.95, loc="lower left", fontsize=7.1)

    # Panel (c): Huang's Fading Test (g -> 0 at t = 45)
    ax = axes[1, 0]
    ax.axvspan(T_fade, 105.0, color=SANDPALE, alpha=0.75, zorder=0)
    ax.axvline(T_fade, color=INK, lw=1.15, ls="--")
    ax.plot(t_full, pt_gen["Y"][1], color=LICHEN, lw=2.0, label=r"Generative gift $r_B(t)$ (aut. basin)")
    ax.plot(t_full, pt_gen["Y"][2], color=SLATE, lw=1.55, ls="--", label=r"Generative commons $r_{AB}(t)$")
    ax.plot(t_full, pt_pat["Y"][1], color=AMBER, lw=1.95, label=r"Patronage $r_B(t)$ (collapses at $g\to 0$)")
    ax.plot(t_full, pt_col["Y"][1], color=ROSE, lw=1.9, ls="-.", label=r"Trojan horse $r_B(t)$ (immediate collapse)")
    ax.plot(t_full, pt_col["Y"][0], color=PLUM, lw=1.45, ls=":", label=r"Trojan horse donor leverage $r_A(t)$")
    ax.annotate(r"Fading Test ($g \to 0$)" + "\n" + rf"at $T_{{\mathrm{{fade}}}}={int(T_fade)}$",
                xy=(T_fade, 1.15), xytext=(64.0, 0.72), fontsize=7.6, color=INK, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": INK, "lw": 0.9})
    ax.grid(True, ls="--")
    ax.set(xlim=(0.0, 105.0), ylim=(-0.25, 7.8),
           xlabel="Dimensionless time $t$",
           ylabel=r"Relational capacities $(r_A, r_B, r_{AB})$",
           title="(c) Huang's Fading Test: Autonomous vs. Patronage")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper right", fontsize=7.1)

    # Panel (d): Live C++20 klimax::registers 2-Cell Holonomy, 4-Party Sheaf Frustration, Anti-Cloning
    ax = axes[1, 1]
    ph = cpx_4["procedural_holonomy"]
    sf_d = cpx_4["sheaf_frustration"]
    sf_c = cpx_cons["sheaf_frustration"]
    pr_25 = cpx_4["principal_recognition"]
    pr_1 = cpx_cons["principal_recognition"]
    labels_d = [
        "Holonomy\n" + r"$\|\Omega\|$",
        "4P Sheaf\n(cons.)",
        "4P Sheaf\n(div.)",
        "25 Clones\n(raw)",
        "25 Clones\n(princ.)",
        "1 Inst.\n(princ.)",
    ]
    vals_d = [
        float(np.linalg.norm(ph["holonomy"])),
        float(sf_c["frustration_energy"]),
        float(sf_d["frustration_energy"]),
        float(pr_25["raw_instance_share"]),
        float(pr_25["principal_weighted_score"]),
        float(pr_1["principal_weighted_score"]),
    ]
    cols_d = [PLUM, LICHEN, ROSE, AMBER, SLATE, SLATE]
    x_d = np.arange(len(labels_d))
    bars = ax.bar(x_d, vals_d, color=cols_d, edgecolor=INK, linewidth=0.75, width=0.60)
    for b, v in zip(bars, vals_d):
        ax.text(b.get_x() + b.get_width() / 2.0, v + 0.03, f"{v:.3f}",
                ha="center", va="bottom", fontsize=7.8, color=INK, fontweight="bold")
    ax.grid(True, axis="y", ls="--")
    ax.set_xticks(x_d)
    ax.set_xticklabels(labels_d, fontsize=7.9)
    ax.set(ylim=(0.0, 1.18), ylabel="Exact C++20 invariant value",
           title="(d) C++20 Holonomy, Sheaf & Anti-Cloning Witnesses")

    fig.savefig(figdir / "fig_gift_helix_colonization.pdf", metadata={"CreationDate": None})
    plt.close(fig)

    return {
        "theorem2_helix": {
            "phi_crit": phi_crit,
            "helix_upper_eq": [g_up, r_up],
            "helix_terminal_err": float(np.linalg.norm(sol_h.y[:, -1] - np.array([g_up, r_up]))),
            "zombie_terminal_norm": float(np.linalg.norm(sol_z.y[:, -1])),
        },
        "theorem3_coupled_3d_fading": {
            "parameters": p3,
            "T_fade": T_fade,
            "phase_diagram_fractions": {
                "autonomous_generative": frac_aut,
                "cash_dependent_patronage": frac_pat,
                "immediate_trojan_colonization": frac_col,
            },
            "generative_case": {k: v for k, v in pt_gen.items() if k != "Y"},
            "patronage_case": {k: v for k, v in pt_pat.items() if k != "Y"},
            "colonization_case": {k: v for k, v in pt_col.items() if k != "Y"},
        },
        "cpp_klimax_c1": {
            "procedural_holonomy": {
                "path1_terminal": ph["path1_terminal"],
                "path2_terminal": ph["path2_terminal"],
                "holonomy_vector": ph["holonomy"],
                "identical_terminal_manifesture": bool(ph["identical_terminal_manifesture"]),
                "has_nonzero_holonomy": bool(ph["has_nonzero_holonomy"]),
            },
            "sheaf_4party_consensus_energy": float(sf_c["frustration_energy"]),
            "sheaf_4party_divergent_energy": float(sf_d["frustration_energy"]),
            "sheaf_4party_divergent_is_global": bool(sf_d["is_global_section"]),
            "anti_cloning_25_raw_share": float(pr_25["raw_instance_share"]),
            "anti_cloning_25_principal_score": float(pr_25["principal_weighted_score"]),
            "anti_cloning_1_principal_score": float(pr_1["principal_weighted_score"]),
            "anti_cloning_invariance_error": float(abs(pr_25["principal_weighted_score"] - pr_1["principal_weighted_score"])),
            "rm_regimes": {
                "tacit_classification": rm_tacit["regime_classification"],
                "crystallized_classification": rm_cryst["regime_classification"],
                "zombie_classification": rm_zombie["regime_classification"],
                "zombie_terminal_r_m": [float(rm_zombie["terminal_r"]), float(rm_zombie["terminal_m"])],
                "zombie_distance_from_ms": float(rm_zombie["zombie_distance_from_ms"]),
            },
            "hopf_contestation": {
                "regime": hopf["regime_classification"],
                "mu_H": float(hopf["mu_H"]),
                "omega0": float(hopf["omega0"]),
                "first_lyapunov_ell1": float(hopf["first_lyapunov_ell1"]),
                "asymptotic_r_amplitude": float(hopf["asymptotic_r_amplitude"]),
                "estimated_period": float(hopf["estimated_period"]),
            },
            "recognition_equivalence_gate": {
                "observational_equivalence_holds": bool(gate["observational_equivalence_holds"]),
                "max_hidden_r2_difference": float(gate["max_hidden_r2_difference"]),
                "certified": bool(gate["certified"]),
                "t_certified": float(gate["t_certified"]),
                "dwell_lag": float(gate["dwell_lag"]),
                "transient_false_certified": bool(gate["transient_false_certified"]),
            },
        },
    }


# =====================================================================
# Suite 3 (Experiment E1): Deep UN Migration MPTF Audit + Exact 2^14
# Cooperative-Game Power Indices + 6 Pooling Rules + Live C++20
# `domains/diplomacy` (`multilateral-phronimos`) Audit
# =====================================================================
def exact_power_indices_2n(weights: np.ndarray, quota_frac: float, strict: bool = True) -> dict[str, Any]:
    w = np.asarray(weights, dtype=float)
    w = w / np.sum(w)
    N = len(w)
    masks = np.arange(1 << N, dtype=np.uint32)
    bits = ((masks[:, None] >> np.arange(N, dtype=np.uint32)) & 1).astype(np.float64)
    coal_w = bits @ w
    win = (coal_w > quota_frac + 1e-12) if strict else (coal_w >= quota_frac - 1e-12)
    sizes = bits.sum(axis=1).astype(int)
    fact = np.array([math.factorial(k) for k in range(N + 1)], dtype=np.float64)
    ss = np.zeros(N, dtype=float)
    bz_raw = np.zeros(N, dtype=float)
    vetoes = []
    for i in range(N):
        bit_i = 1 << i
        has_i = (masks & bit_i) != 0
        without_i = masks[has_i] ^ bit_i
        piv = win[has_i] & (~win[without_i])
        s_sizes = sizes[has_i][piv]
        if len(s_sizes) > 0:
            ss[i] = float(np.sum(fact[s_sizes - 1] * fact[N - s_sizes]) / fact[N])
        bz_raw[i] = float(np.sum(piv))
        if not np.any(win[~has_i]):
            vetoes.append(i)
    bz = bz_raw / np.sum(bz_raw) if np.sum(bz_raw) > 0 else np.zeros(N)
    hhi = float(np.sum(w ** 2))
    assert abs(float(np.sum(ss)) - 1.0) < 1e-11
    return {
        "weights": [float(x) for x in w],
        "hhi": hhi,
        "n_eff": float(1.0 / hhi),
        "shapley_shubik": [float(x) for x in ss],
        "banzhaf": [float(x) for x in bz],
        "max_shapley_shubik": float(np.max(ss)),
        "max_banzhaf": float(np.max(bz)),
        "veto_indices": vetoes,
        "veto_count": len(vetoes),
        "min_capture_coalition_size": int(sizes[win].min()) if np.any(win) else N + 1,
    }


def cap_weights_iterative(raw_shares: np.ndarray, cap: float) -> np.ndarray:
    w = np.array(raw_shares, dtype=float)
    w = w / np.sum(w)
    for _ in range(80):
        over = w > cap + 1e-15
        if not np.any(over):
            break
        excess = float(np.sum(w[over] - cap))
        w[over] = cap
        under = ~over
        w[under] += excess * (w[under] / float(np.sum(w[under])))
    return w / np.sum(w)


def bicameral_exact_power(donor_w: np.ndarray, n_recip: int = 14, q_donor: float = 0.50, q_recip_frac: float = 0.50) -> dict[str, Any]:
    w = np.asarray(donor_w, dtype=float)
    w = w / np.sum(w)
    nD = len(w)
    nR = n_recip
    N = nD + nR
    qR = int(math.floor(nR * q_recip_frac)) + 1

    masks = np.arange(1 << nD, dtype=np.uint32)
    bits = ((masks[:, None] >> np.arange(nD, dtype=np.uint32)) & 1).astype(np.float64)
    winD = (bits @ w) > q_donor + 1e-12
    sizesD = bits.sum(axis=1).astype(int)

    W_D = np.bincount(sizesD[winD], minlength=nD + 1)
    P_D = np.zeros((nD, nD + 1), dtype=np.float64)
    donor_vetoes = []
    for i in range(nD):
        has_i = (masks & (1 << i)) != 0
        without_i = masks[has_i] ^ (1 << i)
        piv = winD[has_i] & (~winD[without_i])
        if np.any(piv):
            P_D[i] = np.bincount(sizesD[has_i][piv], minlength=nD + 1)
        if not np.any(winD[~has_i]):
            donor_vetoes.append(i)

    combR = np.array([math.comb(nR, k) for k in range(nR + 1)], dtype=np.float64)
    combR_piv = float(math.comb(nR - 1, qR - 1))
    fact = [math.factorial(k) for k in range(N + 1)]

    def sh_w(s: int) -> float:
        return float(fact[s - 1] * fact[N - s]) / float(fact[N])

    winR_total = float(np.sum(combR[qR:]))
    ss_D = np.zeros(nD)
    bz_D_raw = np.zeros(nD)
    for i in range(nD):
        bz_D_raw[i] = float(np.sum(P_D[i])) * winR_total
        val = 0.0
        for kD in range(1, nD + 1):
            if P_D[i, kD] == 0:
                continue
            for kR in range(qR, nR + 1):
                val += P_D[i, kD] * combR[kR] * sh_w(kD + kR)
        ss_D[i] = val

    winD_total = float(np.sum(W_D))
    bz_R_each = winD_total * combR_piv
    ss_R_each = sum(W_D[kD] * combR_piv * sh_w(kD + qR) for kD in range(1, nD + 1) if W_D[kD] > 0)
    ss_R = np.full(nR, ss_R_each)
    bz_raw = np.concatenate([bz_D_raw, np.full(nR, bz_R_each)])
    bz_all = bz_raw / float(np.sum(bz_raw))
    ss_all = np.concatenate([ss_D, ss_R])
    assert abs(float(np.sum(ss_all)) - 1.0) < 1e-11

    w_comb = np.concatenate([0.5 * w, np.full(nR, 0.5 / nR)])
    hhi = float(np.sum(w_comb ** 2))
    min_kD = int(np.where(W_D > 0)[0][0])
    return {
        "hhi": hhi,
        "n_eff": float(1.0 / hhi),
        "max_shapley_shubik": float(np.max(ss_all)),
        "max_banzhaf": float(np.max(bz_all)),
        "top_donor_shapley_shubik": float(ss_D[0]),
        "donor_chamber_ss_sum": float(np.sum(ss_D)),
        "recipient_chamber_ss_sum": float(np.sum(ss_R)),
        "each_recipient_ss": float(ss_R_each),
        "veto_count": len(donor_vetoes) + (nR if qR == nR else 0),
        "min_capture_coalition_size": int(min_kD + qR),
        "min_donor_quorum": int(min_kD),
        "recipient_quorum": int(qR),
    }


def run_suite3_mptf_e1(figdir: Path, repo_root: Path, multilateral: Any) -> dict[str, Any]:
    mp_dir = repo_root / "data" / "cache" / "products" / "multilateral" / "migration-fund"
    iati_dir = repo_root / "data" / "cache" / "iati"
    about = json.loads((mp_dir / "about.json").read_text(encoding="utf-8"))
    part = json.loads((mp_dir / "partnership.json").read_text(encoding="utf-8"))
    und = json.loads((mp_dir / "undertaking.json").read_text(encoding="utf-8"))

    # 1. All 14 donors
    donor_totals: dict[str, float] = defaultdict(float)
    for c in part["contributions"]:
        donor_totals[c["party"]] += float(c["amount"])
    total_usd = float(sum(donor_totals.values()))
    sorted_donors = sorted(donor_totals.items(), key=lambda kv: kv[1], reverse=True)
    donor_ids = [k for k, _ in sorted_donors]
    amounts = np.array([v for _, v in sorted_donors], dtype=float)
    shares = amounts / total_usd
    hhi = float(np.sum(shares ** 2))
    n_eff = float(1.0 / hhi)

    # Identify recipient countries & empirical South-South dual donor-recipients
    recip_states = sorted({
        t["to"] for t in und["ties"] if t["type"] == "serves"
    })
    iso2_to_iso3 = {"MX": "MEX", "PH": "PHL", "TH": "THA", "TR": "TUR", "CY": "CYP",
                    "DE": "DEU", "GB": "GBR", "NO": "NOR", "SE": "SWE", "FR": "FRA",
                    "ES": "ESP", "PT": "PRT", "IE": "IRL"}
    dual_donor_recipients = []
    south_south_donors = []
    for d_id, amt in sorted_donors:
        prefix = d_id.split("-")[0]
        iso3 = iso2_to_iso3.get(prefix, "")
        is_dual = iso3 in recip_states
        if is_dual:
            dual_donor_recipients.append({
                "donor_id": d_id, "iso3": iso3, "amount_usd": float(amt),
                "share": float(amt / total_usd), "name": part["names"].get(d_id, d_id),
            })
        if d_id in ("MX-GOV-1", "PH-GOV-1", "TH-GOV-1", "TR-GOV-1", "CY-GOV-1"):
            south_south_donors.append({
                "donor_id": d_id, "amount_usd": float(amt),
                "share": float(amt / total_usd), "dual_recipient": is_dual,
            })

    # 2. Exact 2^14 = 16,384 cooperative-game power indices across q in {50%, 66.67%, 75%}
    #    + live C++20 `multilateral-phronimos` cross-verification!
    int_cents = [int(round(a * 100.0)) for a in amounts]
    tot_cents = sum(int_cents)
    uncapped_by_quota: dict[str, Any] = {}
    for q_key, q_val in [("q_gt_50", 0.50), ("q_gt_66_67", 2.0 / 3.0), ("q_gt_75", 0.75)]:
        ex = exact_power_indices_2n(shares, q_val, strict=True)
        q_int = int(math.floor(tot_cents * q_val)) + 1
        cpp_r = multilateral.ask("rule", members=donor_ids, rule={"weights": int_cents, "quota": q_int})
        cpp_ss = {x["member"]: float(x["shapley_shubik"]) for x in cpp_r["power"]}
        cpp_bz = {x["member"]: float(x["banzhaf"]) for x in cpp_r["power"]}
        max_ss_err = max(abs(cpp_ss[d] - ex["shapley_shubik"][i]) for i, d in enumerate(donor_ids))
        max_bz_err = max(abs(cpp_bz[d] - ex["banzhaf"][i]) for i, d in enumerate(donor_ids))
        assert max_ss_err < 1e-12 and max_bz_err < 1e-12
        ex["veto_donors"] = [donor_ids[i] for i in ex["veto_indices"]]
        ex["cpp_crosscheck_max_ss_err"] = float(max_ss_err)
        ex["cpp_crosscheck_max_bz_err"] = float(max_bz_err)
        ex["cpp_vetoes"] = list(cpp_r["properties"]["vetoes"])
        ex["de1_shapley_shubik"] = float(ex["shapley_shubik"][0])
        ex["de1_banzhaf"] = float(ex["banzhaf"][0])
        ex["other13_shapley_sum"] = float(sum(ex["shapley_shubik"][1:]))
        uncapped_by_quota[q_key] = ex

    assert abs(uncapped_by_quota["q_gt_50"]["de1_shapley_shubik"] - 1.0) < 1e-12
    assert uncapped_by_quota["q_gt_50"]["other13_shapley_sum"] < 1e-12
    assert abs(uncapped_by_quota["q_gt_66_67"]["de1_shapley_shubik"] - 0.646825396825) < 1e-6

    # 3. Six Counterfactual Governance Pooling Rules (+ diagnostic Uncapped Dual-Chamber)
    rules_spec = [
        ("1_uncapped", "Uncapped\nDollar-Wt", shares),
        ("2_cap_25pct", "25% Cap", cap_weights_iterative(shares, 0.25)),
        ("3_cap_20pct", "20% Cap", cap_weights_iterative(shares, 0.20)),
        ("4_cap_15pct", "15% Cap", cap_weights_iterative(shares, 0.15)),
        ("5_quadratic_sqrt", r"Quadratic" + "\n" + r"($\sqrt{c_d}$)", np.sqrt(amounts) / np.sum(np.sqrt(amounts))),
    ]
    counterfactual_rules: dict[str, Any] = {}
    for rkey, rlbl, rw in rules_spec:
        r50 = exact_power_indices_2n(rw, 0.50, strict=True)
        r67 = exact_power_indices_2n(rw, 2.0 / 3.0, strict=True)
        counterfactual_rules[rkey] = {
            "label": rlbl.replace("\n", " "),
            "hhi": r50["hhi"],
            "n_eff": r50["n_eff"],
            "q50_max_ss": r50["max_shapley_shubik"],
            "q50_max_bz": r50["max_banzhaf"],
            "q50_veto_count": r50["veto_count"],
            "q50_min_coalition": r50["min_capture_coalition_size"],
            "q67_max_ss": r67["max_shapley_shubik"],
            "q67_max_bz": r67["max_banzhaf"],
            "q67_veto_count": r67["veto_count"],
            "q67_min_coalition": r67["min_capture_coalition_size"],
        }
    dc_uncap_50 = bicameral_exact_power(shares, 14, 0.50, 0.50)
    dc_uncap_67 = bicameral_exact_power(shares, 14, 2.0 / 3.0, 2.0 / 3.0)
    dc_cap20_50 = bicameral_exact_power(cap_weights_iterative(shares, 0.20), 14, 0.50, 0.50)
    dc_cap20_67 = bicameral_exact_power(cap_weights_iterative(shares, 0.20), 14, 2.0 / 3.0, 2.0 / 3.0)
    counterfactual_rules["6_dual_chamber_50_50_cap20"] = {
        "label": "Dual-Chamber 50/50 + 20% Cap",
        "hhi": dc_cap20_50["hhi"],
        "n_eff": dc_cap20_50["n_eff"],
        "q50_max_ss": dc_cap20_50["max_shapley_shubik"],
        "q50_max_bz": dc_cap20_50["max_banzhaf"],
        "q50_veto_count": dc_cap20_50["veto_count"],
        "q50_min_coalition": dc_cap20_50["min_capture_coalition_size"],
        "q50_donor_chamber_ss_sum": dc_cap20_50["donor_chamber_ss_sum"],
        "q50_recipient_chamber_ss_sum": dc_cap20_50["recipient_chamber_ss_sum"],
        "q67_max_ss": dc_cap20_67["max_shapley_shubik"],
        "q67_max_bz": dc_cap20_67["max_banzhaf"],
        "q67_veto_count": dc_cap20_67["veto_count"],
        "q67_min_coalition": dc_cap20_67["min_capture_coalition_size"],
    }
    counterfactual_rules["6b_dual_chamber_50_50_uncapped_diagnostic"] = {
        "label": "Dual-Chamber 50/50 (Uncapped Donors)",
        "hhi": dc_uncap_50["hhi"],
        "n_eff": dc_uncap_50["n_eff"],
        "q50_max_ss": dc_uncap_50["max_shapley_shubik"],
        "q50_max_bz": dc_uncap_50["max_banzhaf"],
        "q50_veto_count": dc_uncap_50["veto_count"],
        "q50_min_coalition": dc_uncap_50["min_capture_coalition_size"],
        "q67_max_ss": dc_uncap_67["max_shapley_shubik"],
        "q67_veto_count": dc_uncap_67["veto_count"],
        "q67_min_coalition": dc_uncap_67["min_capture_coalition_size"],
    }

    # 4. Raw XML Disclosure Audit across ALL 16 XMLs (1 parent + 15 children)
    parent_xml = iati_dir / "XI-IATI-UNPF-MPTF00193.xml"
    child_xmls = sorted(iati_dir.glob("XI-IATI-UNPF-00*.xml"))
    assert parent_xml.exists() and len(child_xmls) == 15
    xml_records = []
    for xf in [parent_xml] + child_xmls:
        root = ET.fromstring(xf.read_text(encoding="utf-8"))
        act = root.find(".//iati-activity")
        aid = act.findtext("iati-identifier") or xf.stem
        title = (act.findtext("title/narrative") or "").strip()
        desc = (act.findtext("description/narrative") or "").strip()
        role4 = [
            e.attrib.get("ref") or (e.findtext("narrative") or "")
            for e in act.findall("participating-org")
            if e.attrib.get("role") == "4"
        ]
        rc = [e.attrib.get("code") for e in act.findall("recipient-country") if e.attrib.get("code")]
        rr = [e.attrib.get("code") for e in act.findall("recipient-region") if e.attrib.get("code")]
        xml_records.append({
            "activity_id": aid,
            "is_parent": (xf == parent_xml),
            "n_result_tags": len(act.findall("result")),
            "n_location_tags": len(act.findall("location")),
            "n_document_link_tags": len(act.findall("document-link")),
            "n_conditions_tags": len(act.findall("conditions")),
            "description_equals_title": (desc == title),
            "n_implementing_orgs": len(role4),
            "recipient_countries": rc,
            "recipient_regions": rr,
        })
    child_recs = [r for r in xml_records if not r["is_parent"]]
    single_agency_progs = [r["activity_id"] for r in child_recs if r["n_implementing_orgs"] == 1]
    org_counts = [r["n_implementing_orgs"] for r in child_recs]

    # 5. Live C++20 `domains/diplomacy` (`multilateral-phronimos`) Audit
    cpp_und = multilateral.ask("undertaking", undertaking=und, at="2026-11-19")
    cpp_part = multilateral.ask("partnership", partnership=part, at="2026-11-19", standard={})
    diag_counts = Counter(d["kind"] for d in cpp_und["diagnoses"])
    sign_counts = Counter(s["mode"] for s in cpp_part["signs"])
    paper_sign = next((s["what"] for s in cpp_part["signs"] if s["mode"] == "paper partnership"), "")
    capture_sign = next((s["what"] for s in cpp_part["signs"] if s["mode"] == "capture"), "")
    drift_sign = next((s["what"] for s in cpp_part["signs"] if s["mode"] == "drift"), "")

    # ---------- Figure 3: fig_gift_mptf_pooling.pdf (1x3) ----------
    fig, axes = plt.subplots(1, 3, figsize=(12.0, 4.15), constrained_layout=True)

    # Panel (a): All 14 MPTF Donors (Dual MX/PH highlighted) + DE-1 Power Amplification
    ax = axes[0]
    short_labels = []
    bar_cols = []
    for d_id, amt in sorted_donors:
        lbl = d_id.replace("XM-DAC-", "DAC-")
        if d_id == "MX-GOV-1":
            lbl += " (Dual: MEX)"
            bar_cols.append(LICHEN)
        elif d_id == "PH-GOV-1":
            lbl += " (Dual: PHL)"
            bar_cols.append(LICHEN)
        elif d_id == "DE-1":
            bar_cols.append(ROSE)
        elif d_id in ("TH-GOV-1", "TR-GOV-1", "CY-GOV-1"):
            bar_cols.append(AMBER)
        else:
            bar_cols.append(SLATE)
        short_labels.append(lbl)
    y_pos = np.arange(len(sorted_donors))[::-1]
    vals_pct = shares * 100.0
    ax.barh(y_pos, vals_pct, color=bar_cols, edgecolor=INK, linewidth=0.55, height=0.72)
    # Plot DE-1 Shapley-Shubik power markers at y_pos[0] across q=50%, 66.7%, 75%
    y_de = y_pos[0]
    ss50 = uncapped_by_quota["q_gt_50"]["de1_shapley_shubik"] * 100.0
    ss67 = uncapped_by_quota["q_gt_66_67"]["de1_shapley_shubik"] * 100.0
    ss75 = uncapped_by_quota["q_gt_75"]["de1_shapley_shubik"] * 100.0
    ax.scatter([ss50], [y_de], marker="D", s=46, color=INK, zorder=7, label=r"DE-1 Shapley ($q>50\%$: 100%)")
    ax.scatter([ss67], [y_de], marker="^", s=48, color=AMBER, edgecolor=INK, zorder=7, label=r"DE-1 Shapley ($q>66.7\%$: 64.7%)")
    ax.plot([vals_pct[0], ss50], [y_de, y_de], color=ROSE, lw=1.4, ls="--", zorder=5)
    ax.annotate("Dictator!\n100.0%", xy=(ss50, y_de), xytext=(78.0, y_de - 3.3),
                fontsize=7.6, color=ROSE, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": ROSE, "lw": 0.9})
    ax.annotate("South-South dual\ndonor-recipients", xy=(vals_pct[8] + 0.8, y_pos[8]),
                xytext=(34.0, y_pos[10] - 0.1), fontsize=7.4, color=LICHEN, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": LICHEN, "lw": 0.85})
    ax.annotate("", xy=(vals_pct[10] + 0.8, y_pos[10]),
                xytext=(33.5, y_pos[10] - 0.1),
                arrowprops={"arrowstyle": "->", "color": LICHEN, "lw": 0.85})
    ax.set_yticks(y_pos)
    ax.set_yticklabels(short_labels, fontsize=7.4)
    ax.grid(True, axis="x", ls="--")
    ax.set(xlim=(0.0, 108.0), xlabel="Share / Shapley-Shubik power (%)",
           title=rf"(a) All 14 MPTF Donors ($N_{{\mathrm{{eff}}}}={n_eff:.2f}$)")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.94,
              loc="lower right", fontsize=7.0)

    # Panel (b): 6 Counterfactual Governance Pooling Rules (Max SS, Max BZ, N_eff)
    ax = axes[1]
    rule_keys_6 = [
        "1_uncapped", "2_cap_25pct", "3_cap_20pct", "4_cap_15pct",
        "5_quadratic_sqrt", "6_dual_chamber_50_50_cap20",
    ]
    rule_xlbl = ["Uncap.", "25%\nCap", "20%\nCap", "15%\nCap", "Quad.\n" + r"$\sqrt{c_d}$", "Dual\n50/50+"]
    max_ss_6 = [counterfactual_rules[k]["q50_max_ss"] * 100.0 for k in rule_keys_6]
    max_bz_6 = [counterfactual_rules[k]["q50_max_bz"] * 100.0 for k in rule_keys_6]
    neff_6 = [counterfactual_rules[k]["n_eff"] for k in rule_keys_6]
    minc_6 = [counterfactual_rules[k]["q50_min_coalition"] for k in rule_keys_6]
    x_r = np.arange(len(rule_keys_6))
    bar_c_r = [ROSE, AMBER, SLATE, SLATE, PLUM, LICHEN]
    ax.bar(x_r - 0.17, max_ss_6, width=0.33, color=bar_c_r, edgecolor=INK, lw=0.65, label="Max Shapley-Shubik (%)")
    ax.bar(x_r + 0.17, max_bz_6, width=0.33, color=SAND, edgecolor=INK, lw=0.65, label="Max Banzhaf (%)")
    for i, (ssv, ne, mc) in enumerate(zip(max_ss_6, neff_6, minc_6)):
        top_y = max(ssv, max_bz_6[i]) + 2.5
        ax.text(x_r[i], top_y, rf"$N_{{\mathrm{{eff}}}}={ne:.1f}$" + "\n" + rf"$c_{{\min}}={mc}$",
                ha="center", va="bottom", fontsize=6.9, color=INK)
    ax.axhline(dc_uncap_50["max_shapley_shubik"] * 100.0, color=ROSE, lw=1.05, ls=":",
               label=f"Dual 50/50 uncapped ({dc_uncap_50['max_shapley_shubik']*100:.1f}%, 1 veto)")
    ax.set_xticks(x_r)
    ax.set_xticklabels(rule_xlbl, fontsize=7.8)
    ax.grid(True, axis="y", ls="--")
    ax.set(ylim=(0.0, 124.0), ylabel="Max single-actor voting power (%, q>50%)",
           title="(b) Six Counterfactual Governance Rules")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper right", fontsize=7.0)

    # Panel (c): 15-Programme Agency Dispersion + Raw XML & C++20 Audit
    ax = axes[2]
    prog_sorted = sorted(child_recs, key=lambda r: (r["n_implementing_orgs"], r["activity_id"]))
    p_lbls = [
        f"{r['activity_id'].split('-')[-1]} ({r['recipient_countries'][0] if r['recipient_countries'] else 'REG'})"
        for r in prog_sorted
    ]
    p_orgs = [r["n_implementing_orgs"] for r in prog_sorted]
    p_cols = [ROSE if n == 1 else (AMBER if n == 2 else (LICHEN if n >= 4 else SLATE)) for n in p_orgs]
    yp = np.arange(len(prog_sorted))
    ax.barh(yp, p_orgs, color=p_cols, edgecolor=INK, lw=0.55, height=0.72)
    ax.axvline(float(np.mean(p_orgs)), color=INK, lw=1.15, ls="--",
               label=rf"Mean = {np.mean(p_orgs):.2f} agencies")
    ax.set_yticks(yp)
    ax.set_yticklabels(p_lbls, fontsize=7.2)
    ax.set_xticks([0, 1, 2, 3, 4, 5, 6])
    ax.grid(True, axis="x", ls="--")
    ax.set(xlim=(0.0, 6.4), xlabel="Implementing UN agencies (role 4)",
           title="(c) 15-Programme Dispersion & C++20 Audit")
    audit_txt = (
        "Raw XML (16 files):\n"
        "  0/16 <result>, <location>\n"
        "  0/16 <doc-link>, <cond>\n"
        "  15/15 desc == title\n"
        "C++20 diplomacy:\n"
        f"  {sign_counts['accountability gap']} acc. gaps | 1 stale\n"
        f"  {diag_counts['succession']} SPOF auth. links"
    )
    ax.text(3.35, 0.35, audit_txt, fontsize=6.9, color=INK, va="bottom",
            bbox={"boxstyle": "round,pad=0.35", "facecolor": SANDPALE, "edgecolor": SAND, "lw": 0.9})
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="lower right", bbox_to_anchor=(0.99, 0.56), fontsize=7.1)

    fig.savefig(figdir / "fig_gift_mptf_pooling.pdf", metadata={"CreationDate": None})
    plt.close(fig)

    return {
        "source_activity": about["source"]["activity"],
        "contributors_count": len(sorted_donors),
        "contributions_count": len(part["contributions"]),
        "total_usd": total_usd,
        "programmes_count": len(part["commitments"]),
        "participants_count": len(und["participants"]),
        "ties_count": len(und["ties"]),
        "recipient_countries_count": len(recip_states),
        "top1_donor": donor_ids[0],
        "top1_share": float(shares[0]),
        "top3_share": float(np.sum(shares[:3])),
        "hhi": hhi,
        "n_eff": n_eff,
        "all_14_donors": [
            {"id": d_id, "name": part["names"].get(d_id, d_id), "amount_usd": float(amt), "share": float(amt / total_usd)}
            for d_id, amt in sorted_donors
        ],
        "dual_donor_recipients": dual_donor_recipients,
        "south_south_donors": south_south_donors,
        "exact_power_uncapped_by_quota": uncapped_by_quota,
        "counterfactual_governance_rules": counterfactual_rules,
        "raw_xml_audit": {
            "total_xml_files": len(xml_records),
            "result_tags_present": sum(1 for r in xml_records if r["n_result_tags"] > 0),
            "location_tags_present": sum(1 for r in xml_records if r["n_location_tags"] > 0),
            "document_link_tags_present": sum(1 for r in xml_records if r["n_document_link_tags"] > 0),
            "conditions_tags_present": sum(1 for r in xml_records if r["n_conditions_tags"] > 0),
            "children_description_equals_title": sum(1 for r in child_recs if r["description_equals_title"]),
            "agency_dispersion_min_max_mean": [int(min(org_counts)), int(max(org_counts)), float(np.mean(org_counts))],
            "single_agency_programmes": single_agency_progs,
            "regional_no_country_programmes": [r["activity_id"] for r in child_recs if not r["recipient_countries"]],
        },
        "cpp_multilateral_phronimos_audit": {
            "at_date": "2026-11-19",
            "undertaking_problems": len(cpp_und["problems"]),
            "undertaking_diagnoses_counts": dict(diag_counts),
            "undertaking_spof_vertex": [d["where"] for d in cpp_und["diagnoses"] if d["kind"] == "succession" and d["where"].startswith("participant")],
            "undertaking_layer_observed_fractions": {ly["type"]: float(ly["observed"]) for ly in cpp_und["layers"]},
            "partnership_signs_total": len(cpp_part["signs"]),
            "partnership_signs_by_mode": dict(sign_counts),
            "partnership_paper_staleness_note": paper_sign,
            "partnership_goal_capture_note": capture_sign,
            "partnership_contribution_drift_note": drift_sign,
            "mutual_benefit_verdict": cpp_part["mutual"]["verdict"]["status"],
            "undecided_parties_count": sum(1 for p in cpp_part["mutual"]["parties"] if p["verdict"]["status"] == "undecided"),
        },
    }


# =====================================================================
# Suite 4 (Experiment E2 + E3a): World Bank 1,000-Project Portfolio,
# 7,429-PDF IO Caveat Audit, & UN OCHA FTS 26-Year Humanitarian Pooling
# =====================================================================
def run_suite4_wb_ocha_macro(figdir: Path, repo_root: Path, mptf_metrics: dict[str, Any]) -> dict[str, Any]:
    rng = np.random.default_rng(MASTER_SEED + 4)

    # --- E2a: World Bank IBRD/IDA 1,000-Project Multilateral Portfolio ---
    wb_zip = repo_root / "data" / "cache" / "cloud-global-report" / "w2_07_wb_deep_p01.zip"
    with zipfile.ZipFile(wb_zip) as zf:
        wb_raw = json.loads(zf.read("WB_IBRD_IDA_Projects_5000.json").decode("utf-8"))
    projs = list(wb_raw["projects"].values())

    def parse_amt(v: Any) -> float:
        if v is None or v == "":
            return 0.0
        return float(str(v).replace(",", "").strip())

    by_inst: dict[str, list[dict[str, float]]] = defaultdict(list)
    by_reg: dict[str, float] = defaultdict(float)
    by_country: dict[str, float] = defaultdict(float)
    status_counts: Counter[str] = Counter()
    approval_dates: list[str] = []
    queried_keys: set[str] = set()
    miss_sector = miss_abs = miss_closing = 0
    ibrd_tot = ida_tot = grand_tot = 0.0
    ibrd_only = ida_only = blend_n = zero_n = 0

    for p in projs:
        queried_keys.update(p.keys())
        status_counts[str(p.get("status") or "Unknown")] += 1
        bd = str(p.get("boardapprovaldate") or "")[:10]
        if bd:
            approval_dates.append(bd)
        inst = p.get("lendinginstr") or "Unknown"
        tot = parse_amt(p.get("totalamt"))
        ibrd = parse_amt(p.get("ibrdcommamt"))
        ida = parse_amt(p.get("idacommamt"))
        by_inst[inst].append({"total": tot, "ibrd": ibrd, "ida": ida})
        by_reg[p.get("regionname") or "Unknown"] += tot
        cn = p.get("countryname")
        c_key = cn[0] if isinstance(cn, list) and cn else (str(cn) if cn else "Unknown")
        by_country[c_key] += tot
        ibrd_tot += ibrd
        ida_tot += ida
        grand_tot += tot
        if ibrd > 0 and ida > 0:
            blend_n += 1
        elif ibrd > 0:
            ibrd_only += 1
        elif ida > 0:
            ida_only += 1
        else:
            zero_n += 1
        s1 = p.get("sector1")
        if not s1 or not (s1.get("Name") or "").strip():
            miss_sector += 1
        pa = p.get("project_abstract")
        if not pa or not (pa.get("cdata!") if isinstance(pa, dict) else str(pa)).strip():
            miss_abs += 1
        if not p.get("closingdate"):
            miss_closing += 1
    approval_dates.sort()

    inst_summary = {}
    for inst, recs in sorted(by_inst.items()):
        tots = np.array([r["total"] for r in recs], dtype=float)
        ibrds = np.array([r["ibrd"] for r in recs], dtype=float)
        idas = np.array([r["ida"] for r in recs], dtype=float)
        mean_lo, mean_hi = bootstrap_ci(tots, np.mean, rng, n_boot=1000)
        med_lo, med_hi = bootstrap_ci(tots, np.median, rng, n_boot=1000)
        inst_summary[inst] = {
            "count": int(len(recs)),
            "total_usd": float(np.sum(tots)),
            "share_of_portfolio": float(np.sum(tots) / grand_tot),
            "ibrd_usd": float(np.sum(ibrds)),
            "ida_usd": float(np.sum(idas)),
            "mean_usd": float(np.mean(tots)),
            "mean_ci95_usd": [mean_lo, mean_hi],
            "median_usd": float(np.median(tots)),
            "median_ci95_usd": [med_lo, med_hi],
        }

    reg_shares = np.array(list(by_reg.values()), dtype=float) / grand_tot
    reg_hhi = float(np.sum(reg_shares ** 2))
    ctry_shares = np.array(list(by_country.values()), dtype=float) / grand_tot
    ctry_hhi = float(np.sum(ctry_shares ** 2))

    # --- E2b: 7,429-PDF Global IO Policy Caveat-Omission Audit ---
    dig_dir = repo_root / "knowlege-dissimulation-space" / "global-policy-corpus" / "digests"
    un_dig = json.loads((dig_dir / "io_meta_analysis_stats_un.json").read_text(encoding="utf-8"))["un"]
    wb_dig = json.loads((dig_dir / "io_meta_analysis_stats_wb_full.json").read_text(encoding="utf-8"))
    un_n = int(un_dig["docs"])
    wb_n = int(wb_dig["wb_digested_ok"])
    tot_pdfs = un_n + wb_n  # 620 + 6809 = 7429
    un_nocav = int(un_dig["tendency_flags"]["no-explicit-data-gap-or-limit-detected"])
    wb_nocav = int(wb_dig["tendency_flags"]["no-explicit-data-gap-or-limit-detected"])
    tot_nocav = un_nocav + wb_nocav
    un_comp = int(un_dig["tendency_flags"]["uses-composite-index"])
    wb_comp = int(wb_dig["tendency_flags"]["uses-composite-index"])

    # --- E3a: UN OCHA FTS Global Humanitarian Pooling (2000-2025) ---
    sd = repo_root / "knowlege-dissimulation-space" / "01-inquiries" / "2026-11-criticality-international-politics" / "staged_chip_data"
    ocha_by_yr: dict[int, list[tuple[str, str, float, float]]] = defaultdict(list)
    yr_global_tot: dict[int, float] = {}
    tot_iso3_src = 0.0
    with (sd / "ocha_fts_humanitarian_flows.csv").open(encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            y = int(r["year"])
            iso = r["iso3"].strip()
            cn = r["country_name"].strip()
            dst = float(r["destination_funding_usd"] or 0.0)
            src = float(r["source_funding_usd"] or 0.0)
            g = float(r["global_total_funding_usd"] or 0.0)
            yr_global_tot[y] = g
            if iso and src > 0:
                tot_iso3_src += src
            ocha_by_yr[y].append((iso, cn, dst, src))

    ocha_years = sorted(ocha_by_yr.keys())
    ocha_series = []
    for y in ocha_years:
        iso_srcs = sorted([(iso, s) for iso, _, _, s in ocha_by_yr[y] if iso and s > 0], key=lambda x: x[1], reverse=True)
        tot_s = sum(s for _, s in iso_srcs)
        sh = np.array([s / tot_s for _, s in iso_srcs], dtype=float)
        hhi_y = float(np.sum(sh ** 2))
        ocha_series.append({
            "year": y,
            "n_sovereign_donors": len(iso_srcs),
            "sovereign_total_usd": float(tot_s),
            "global_total_usd": float(yr_global_tot[y]),
            "top1_iso3": iso_srcs[0][0],
            "top1_share": float(sh[0]),
            "top3_share": float(np.sum(sh[:3])),
            "hhi": hhi_y,
            "n_eff": float(1.0 / hhi_y),
        })

    # ---------- Figure 4: fig_gift_wb_ocha_macro.pdf (1x3) ----------
    fig, axes = plt.subplots(1, 3, figsize=(12.0, 4.0), constrained_layout=True)

    # Panel (a): World Bank 1,000 Projects by Instrument & IDA/IBRD
    ax = axes[0]
    inst_order = [
        ("Investment Project Financing", "IPF\n(Project)"),
        ("Development Policy Lending", "DPL\n(Policy Cond.)"),
        ("Program-for-Results Financing", "PforR\n(Outcome Pool)"),
    ]
    x_i = np.arange(len(inst_order))
    ida_vals = [inst_summary[k]["ida_usd"] / 1e9 for k, _ in inst_order]
    ibrd_vals = [inst_summary[k]["ibrd_usd"] / 1e9 for k, _ in inst_order]
    ax.bar(x_i, ida_vals, width=0.52, color=LICHEN, edgecolor=INK, lw=0.7, label=rf"IDA Concessional (\${ida_tot/1e9:.1f}B)")
    ax.bar(x_i, ibrd_vals, width=0.52, bottom=ida_vals, color=SLATE, edgecolor=INK, lw=0.7, label=rf"IBRD Market (\${ibrd_tot/1e9:.1f}B)")
    for i, (k, _) in enumerate(inst_order):
        tot_b = (ida_vals[i] + ibrd_vals[i])
        med_m = inst_summary[k]["median_usd"] / 1e6
        n_k = inst_summary[k]["count"]
        ax.text(x_i[i], tot_b + 2.2, f"n={n_k}\nMed: \\${med_m:.0f}M", ha="center", va="bottom",
                fontsize=7.5, color=INK, fontweight="bold")
    ax.set_xticks(x_i)
    ax.set_xticklabels([lbl for _, lbl in inst_order], fontsize=8.2)
    ax.grid(True, axis="y", ls="--")
    ax.set(ylim=(0.0, 126.0), ylabel="Total commitments (USD billions)",
           title=rf"(a) World Bank Portfolio ($N=1,000$, \${grand_tot/1e9:.1f}B)")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.94,
              loc="upper right", fontsize=7.4)

    # Panel (b): OCHA FTS 26-Year Humanitarian Concentration (2000-2025)
    ax = axes[1]
    yrs_a = np.array([d["year"] for d in ocha_series])
    hhi_a = np.array([d["hhi"] for d in ocha_series])
    top1_a = np.array([d["top1_share"] for d in ocha_series])
    top3_a = np.array([d["top3_share"] for d in ocha_series])
    ax.plot(yrs_a, top3_a, color=AMBER, lw=1.75, ls="--", label="OCHA Top-3 sovereign share")
    ax.plot(yrs_a, top1_a, color=ROSE, lw=1.9, label="OCHA Top-1 sovereign share (USA)")
    ax.plot(yrs_a, hhi_a, color=SLATE, lw=2.0, label="OCHA sovereign HHI")
    ax.axhline(mptf_metrics["hhi"], color=PLUM, lw=1.3, ls=":", label=rf"MPTF HHI ({mptf_metrics['hhi']:.3f}, $N_{{\mathrm{{eff}}}}=3.24$)")
    ax.scatter([2022, 2025], [hhi_a[yrs_a == 2022][0], hhi_a[yrs_a == 2025][0]],
               s=42, color=SLATE, edgecolor=INK, zorder=6)
    ax.annotate("2022 peak\nHHI=0.244", xy=(2022, hhi_a[yrs_a == 2022][0]), xytext=(2014.0, 0.295),
                va="top", fontsize=7.2, color=SLATE, fontweight="bold", linespacing=1.05,
                arrowprops={"arrowstyle": "->", "color": SLATE, "lw": 0.85})
    ax.annotate("2025\n0.076", xy=(2025, hhi_a[yrs_a == 2025][0]), xytext=(2019.5, 0.04),
                fontsize=7.4, color=LICHEN, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": LICHEN, "lw": 0.85})
    ax.grid(True, ls="--")
    ax.set(xlim=(1999.5, 2025.8), ylim=(0.0, 1.04),
           xlabel="Year (UN OCHA FTS, 2000-2025)",
           ylabel="Concentration share / HHI",
           title=rf"(b) Global Humanitarian Pooling (\${tot_iso3_src/1e9:.1f}B)")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper right", fontsize=7.1)

    # Panel (c): Cross-Institutional Manifesture-Relation Visibility Gap (queried fields only)
    ax = axes[2]
    gap_items = [
        ("MPTF: No <result>\n(16 XMLs)", 100.0, ROSE),
        ("MPTF: desc == title\n(15 programmes)", 100.0, ROSE),
        ("UN PDFs: No caveat\n(N=620)", 100.0 * un_nocav / un_n, PLUM),
        ("WB PDFs: No caveat\n(N=6,809)", 100.0 * wb_nocav / wb_n, SLATE),
        ("WB: No sector1\n(N=1,000)", 100.0 * miss_sector / len(projs), LICHEN),
        ("WB: No abstract\n(N=1,000)", 100.0 * miss_abs / len(projs), LICHEN),
        ("WB: No closingdate\n(N=1,000)", 100.0 * miss_closing / len(projs), AMBER),
    ]
    yg = np.arange(len(gap_items))[::-1]
    g_vals = [x[1] for x in gap_items]
    g_cols = [x[2] for x in gap_items]
    bars_g = ax.barh(yg, g_vals, color=g_cols, edgecolor=INK, lw=0.6, height=0.68)
    for b, v in zip(bars_g, g_vals):
        ax.text(min(v + 2.0, 102.5), b.get_y() + b.get_height() / 2.0, f"{v:.1f}%",
                va="center", ha="left", fontsize=7.6, color=INK, fontweight="bold")
    ax.set_yticks(yg)
    ax.set_yticklabels([x[0] for x in gap_items], fontsize=7.5)
    ax.grid(True, axis="x", ls="--")
    ax.set(xlim=(0.0, 120.0), xlabel="Share of records lacking manifestation (%)",
           title=f"(c) Visibility Gap (MPTF, WB & {tot_pdfs:,} PDFs)")

    fig.savefig(figdir / "fig_gift_wb_ocha_macro.pdf", metadata={"CreationDate": None})
    plt.close(fig)

    return {
        "world_bank_1000_portfolio": {
            "n_projects": len(projs),
            "approval_date_range": [approval_dates[0], approval_dates[-1]],
            "status_counts": dict(sorted(status_counts.items())),
            "queried_fields_count": len(queried_keys),
            "total_commitments_usd": grand_tot,
            "ibrd_total_usd": ibrd_tot,
            "ida_total_usd": ida_tot,
            "ibrd_only_count": ibrd_only,
            "ida_only_count": ida_only,
            "blend_count": blend_n,
            "zero_or_grant_count": zero_n,
            "by_instrument": inst_summary,
            "region_hhi": reg_hhi,
            "region_n_eff": float(1.0 / reg_hhi),
            "country_hhi": ctry_hhi,
            "country_n_eff": float(1.0 / ctry_hhi),
            "missingness": {
                "sector1_name_missing": miss_sector,
                "sector1_name_missing_pct": float(100.0 * miss_sector / len(projs)),
                "project_abstract_missing": miss_abs,
                "project_abstract_missing_pct": float(100.0 * miss_abs / len(projs)),
                "closingdate_missing": miss_closing,
                "closingdate_missing_pct": float(100.0 * miss_closing / len(projs)),
                "legacy_env_code_note": (
                    "Legacy Safeguards field envassesmentcategorycode was retired in October 2018 under ESF "
                    "and was not queried in the 15-field cached API export (theme1 holds only sentinel '!$!0'); "
                    "both are excluded from the missingness audit."
                ),
            },
        },
        "io_7429_pdf_caveat_audit": {
            "total_pdfs": tot_pdfs,
            "un_pdfs": un_n,
            "wb_pdfs": wb_n,
            "un_no_explicit_caveat_count": un_nocav,
            "un_no_explicit_caveat_pct": float(100.0 * un_nocav / un_n),
            "wb_no_explicit_caveat_count": wb_nocav,
            "wb_no_explicit_caveat_pct": float(100.0 * wb_nocav / wb_n),
            "combined_no_explicit_caveat_count": tot_nocav,
            "combined_no_explicit_caveat_pct": float(100.0 * tot_nocav / tot_pdfs),
            "combined_composite_index_pct": float(100.0 * (un_comp + wb_comp) / tot_pdfs),
        },
        "ocha_fts_2000_2025": {
            "years_range": [ocha_years[0], ocha_years[-1]],
            "n_years": len(ocha_years),
            "total_sovereign_iso3_usd": float(tot_iso3_src),
            "total_global_reported_usd": float(sum(yr_global_tot.values())),
            "mean_hhi": float(np.mean(hhi_a)),
            "mean_n_eff": float(np.mean([d["n_eff"] for d in ocha_series])),
            "peak_hhi_year": int(ocha_series[int(np.argmax(hhi_a))]["year"]),
            "peak_hhi": float(np.max(hhi_a)),
            "peak_top1_share": float(np.max(top1_a)),
            "latest_2025": ocha_series[-1],
            "annual_series": ocha_series,
        },
    }


# =====================================================================
# Suite 5 (Experiment E3b): Cross-Merged 4-Dataset Diplomatic Panel
# (N = 3,091 economy-years, G = 171 UN M49 economies, 2000-2020)
# Cross-Sectional + Two-Way Fixed-Effects + Clustered SEs + Bootstrap
# =====================================================================
def run_suite5_diplomatic_panel_e3b(figdir: Path, repo_root: Path) -> dict[str, Any]:
    rng = np.random.default_rng(MASTER_SEED + 5)
    sd = repo_root / "knowlege-dissimulation-space" / "01-inquiries" / "2026-11-criticality-international-politics" / "staged_chip_data"

    def load_csv_map(fn: str) -> dict[tuple[str, int], dict[str, str]]:
        m: dict[tuple[str, int], dict[str, str]] = {}
        with (sd / fn).open(encoding="utf-8") as fh:
            for r in csv.DictReader(fh):
                iso = r["iso3"].strip()
                if iso:
                    m[(iso, int(r["year"]))] = r
        return m

    ocha_m = load_csv_map("ocha_fts_humanitarian_flows.csv")
    unga_m = load_csv_map("unga_ideal_points_1946_2024.csv")
    cepii_m = load_csv_map("cepii_gravity_annual_network_1948_2021.csv")
    wgi_m = load_csv_map("wb_wgi_panel_1996_2023.csv")

    def flt(d: dict[str, str], k: str) -> float | None:
        v = d.get(k, "")
        if v == "" or v is None:
            return None
        x = float(v)
        return x if math.isfinite(x) else None

    rows = []
    for key in sorted(set(ocha_m) & set(unga_m) & set(cepii_m) & set(wgi_m)):
        iso, yr = key
        o, u, c, w = ocha_m[key], unga_m[key], cepii_m[key], wgi_m[key]
        req = {
            "top1": flt(c, "top1_partner_share"),
            "hhi": flt(c, "hhi_export_concentration"),
            "nrta": flt(c, "n_rta_partners"),
            "ntrade": flt(c, "n_trade_partners"),
            "us_agree": flt(u, "us_agree"),
            "chn_agree": flt(u, "chn_agree"),
            "rus_agree": flt(u, "rus_agree"),
            "ip": flt(u, "idealpoint_all"),
            "va": flt(w, "va_est"),
            "ge": flt(w, "ge_est"),
            "rl": flt(w, "rl_est"),
        }
        if all(v is not None for v in req.values()):
            dst = max(0.0, flt(o, "destination_funding_usd") or 0.0)
            gdp = flt(c, "gdp_o")
            rows.append({
                "iso3": iso, "year": yr,
                "top1": float(req["top1"]), "hhi": float(req["hhi"]),
                "log_nrta": math.log1p(float(req["nrta"])),
                "log_ntrade": math.log1p(float(req["ntrade"])),
                "log_aid": math.log1p(dst),
                "log_gdp": math.log(gdp) if (gdp and gdp > 0) else float("nan"),
                "us_agree": float(req["us_agree"]),
                "chn_agree": float(req["chn_agree"]),
                "rus_agree": float(req["rus_agree"]),
                "ip": float(req["ip"]),
                "abs_ip": abs(float(req["ip"])),
                "va": float(req["va"]), "ge": float(req["ge"]), "rl": float(req["rl"]),
            })

    N_panel = len(rows)
    G_econ = len({r["iso3"] for r in rows})
    yr_min = min(r["year"] for r in rows)
    yr_max = max(r["year"] for r in rows)
    assert N_panel == 3091 and G_econ == 171

    # 1. Cross-sectional (between-economy) means across G = 171 economies
    by_iso: dict[str, list[dict[str, Any]]] = defaultdict(list)
    for r in rows:
        by_iso[r["iso3"]].append(r)
    cs_rows = []
    for iso, rs in sorted(by_iso.items()):
        rec: dict[str, Any] = {"iso3": iso}
        for k in ["top1", "hhi", "log_nrta", "log_ntrade", "log_aid", "us_agree", "chn_agree", "rus_agree", "va", "ge", "rl", "abs_ip"]:
            rec[k] = float(np.mean([x[k] for x in rs]))
        rec["ip_std"] = float(np.std([x["ip"] for x in rs]))
        cs_rows.append(rec)

    cs_corrs: dict[str, Any] = {}
    for xk in ["top1", "hhi", "log_nrta", "log_ntrade", "log_aid"]:
        xv = np.array([d[xk] for d in cs_rows])
        cs_corrs[xk] = {}
        for yk in ["us_agree", "chn_agree", "va", "ge", "rl", "ip_std"]:
            yv = np.array([d[yk] for d in cs_rows])
            r_p, p_p = stats.pearsonr(xv, yv)
            r_s, p_s = stats.spearmanr(xv, yv)
            cs_corrs[xk][yk] = {
                "pearson_r": float(r_p), "pearson_p": float(p_p),
                "spearman_rho": float(r_s), "spearman_p": float(p_s),
            }

    # 2. Exact Two-Way Fixed Effects (Economy FE + Year FE) with Economy-Clustered SEs + 999-Draw Wild Cluster Bootstrap
    def fit_twfe(data: list[dict[str, Any]], y_col: str, x_cols: list[str], n_boot: int = 999) -> dict[str, Any]:
        sub = [r for r in data if all(math.isfinite(r[c]) for c in [y_col] + x_cols)]
        isos = [r["iso3"] for r in sub]
        yrs = [r["year"] for r in sub]
        N = len(sub)
        Y = np.array([r[y_col] for r in sub], dtype=float)
        X = np.column_stack([[r[c] for r in sub] for c in x_cols]).astype(float)
        Y = (Y - Y.mean()) / Y.std()
        X = (X - X.mean(axis=0)) / X.std(axis=0)
        iso_u = sorted(set(isos))
        yr_u = sorted(set(yrs))
        iso_idx = np.array([iso_u.index(i) for i in isos])
        yr_idx = np.array([yr_u.index(t) for t in yrs])
        G, T = len(iso_u), len(yr_u)

        # Precompute group slices for fast iterative demeaning
        iso_masks = [np.where(iso_idx == g)[0] for g in range(G)]
        yr_masks = [np.where(yr_idx == t)[0] for t in range(T)]

        def demean_twfe(mat: np.ndarray, iters: int = 80) -> np.ndarray:
            M = mat.copy()
            for _ in range(iters):
                for idx in iso_masks:
                    M[idx] -= M[idx].mean(axis=0)
                for idx in yr_masks:
                    M[idx] -= M[idx].mean(axis=0)
            return M

        M_d = demean_twfe(np.column_stack([Y, X]), iters=120)
        yd, Xd = M_d[:, 0], M_d[:, 1:]
        k = Xd.shape[1]
        XtX_inv = np.linalg.inv(Xd.T @ Xd)
        beta = XtX_inv @ (Xd.T @ yd)
        resid = yd - Xd @ beta

        # CR1 Economy-clustered sandwich variance
        meat = np.zeros((k, k))
        for idx in iso_masks:
            sc = Xd[idx].T @ resid[idx]
            meat += np.outer(sc, sc)
        dof = max(1, N - G - T + 1 - k)
        scale = (G / (G - 1.0)) * ((N - 1.0) / dof)
        V = scale * (XtX_inv @ meat @ XtX_inv)
        se = np.sqrt(np.diag(V))
        tstat = beta / se
        pval = 2.0 * stats.t.sf(np.abs(tstat), df=G - 1)
        r2_w = 1.0 - float(np.sum(resid ** 2) / np.sum(yd ** 2))

        # Wild-cluster Rademacher bootstrap 95% CIs over economies (exact fast cluster bootstrap!)
        boot_betas = np.zeros((n_boot, k))
        for b in range(n_boot):
            w_g = rng.choice([-1.0, 1.0], size=G)
            y_star = Xd @ beta + resid * w_g[iso_idx]
            boot_betas[b] = XtX_inv @ (Xd.T @ y_star)
        ci_lo = np.percentile(boot_betas, 2.5, axis=0)
        ci_hi = np.percentile(boot_betas, 97.5, axis=0)

        t_crit = float(stats.t.ppf(0.975, df=G - 1))
        out_terms = {}
        for j, xc in enumerate(x_cols):
            out_terms[xc] = {
                "beta": float(beta[j]),
                "se_clustered": float(se[j]),
                "t_stat": float(tstat[j]),
                "p_value": float(pval[j]),
                "ci95_clustered": [float(beta[j] - t_crit * se[j]), float(beta[j] + t_crit * se[j])],
                "ci95_wild_cluster_boot": [float(ci_lo[j]), float(ci_hi[j])],
            }
        return {"N": N, "G": G, "T": T, "n_wild_boot": int(n_boot), "t_crit_95": t_crit, "r2_within": r2_w, "terms": out_terms}

    x_base = ["hhi", "log_nrta", "log_ntrade", "log_aid"]
    x_gdp = ["hhi", "log_nrta", "log_ntrade", "log_aid", "log_gdp"]
    twfe_base = {y: fit_twfe(rows, y, x_base) for y in ["us_agree", "chn_agree", "rus_agree", "va", "ge", "rl", "abs_ip"]}
    twfe_gdp = {y: fit_twfe(rows, y, x_gdp) for y in ["us_agree", "chn_agree", "va", "ge", "rl", "abs_ip"]}

    # ---------- Figure 5: fig_gift_unga_cepii_panel.pdf (1x3) ----------
    fig, axes = plt.subplots(1, 3, figsize=(12.2, 4.1), constrained_layout=True)

    # Panel (a): Cross-sectional Bilateral Export Concentration vs. Gov. Effectiveness (G=171)
    ax = axes[0]
    x_a = np.array([d["top1"] for d in cs_rows])
    y_a = np.array([d["ge"] for d in cs_rows])
    c_a = np.array([d["us_agree"] for d in cs_rows])
    sc = ax.scatter(x_a, y_a, c=c_a, cmap="coolwarm", s=26, alpha=0.82, edgecolor=INK, lw=0.35, vmin=0.10, vmax=0.75)
    slope, intercept = np.polyfit(x_a, y_a, 1)
    xg = np.linspace(x_a.min(), x_a.max(), 100)
    yg_hat = slope * xg + intercept
    se_line = np.sqrt(np.sum((y_a - (slope * x_a + intercept)) ** 2) / (len(x_a) - 2)) * np.sqrt(1 / len(x_a) + (xg - x_a.mean()) ** 2 / np.sum((x_a - x_a.mean()) ** 2))
    ax.plot(xg, yg_hat, color=INK, lw=1.7)
    ax.fill_between(xg, yg_hat - 1.96 * se_line, yg_hat + 1.96 * se_line, color=SAND, alpha=0.35)
    cb = fig.colorbar(sc, ax=ax, pad=0.02, fraction=0.045)
    cb.set_label("UNGA US agree", fontsize=7.6)
    cb.ax.tick_params(labelsize=7.2)
    r_top1_ge = cs_corrs["top1"]["ge"]["pearson_r"]
    p_top1_ge = cs_corrs["top1"]["ge"]["pearson_p"]
    p_mant, p_exp = f"{p_top1_ge:.1e}".split("e")
    ax.text(0.97, 0.95, rf"$G=171$ economies" + "\n" + rf"$r={r_top1_ge:+.2f}$ ($p={p_mant}\times 10^{{{int(p_exp)}}}$)",
            transform=ax.transAxes, ha="right", va="top", fontsize=7.8, color=INK,
            bbox={"boxstyle": "round,pad=0.3", "facecolor": "white", "edgecolor": SAND, "alpha": 0.94})
    ax.grid(True, ls="--")
    ax.set(xlabel="Mean Top-1 export partner share", ylabel="WGI Government Effectiveness",
           title="(a) Bilateral Concentration vs. Capacity")

    # Panel (b): Cross-sectional Polycentric RTA Partners vs. Rule of Law & Voice (G=171)
    ax = axes[1]
    x_b = np.array([d["log_nrta"] for d in cs_rows])
    y_rl = np.array([d["rl"] for d in cs_rows])
    y_va = np.array([d["va"] for d in cs_rows])
    ax.scatter(x_b, y_rl, color=LICHEN, s=24, alpha=0.68, edgecolor=INK, lw=0.3, label=rf"Rule of Law ($r={cs_corrs['log_nrta']['rl']['pearson_r']:+.2f}$)")
    ax.scatter(x_b, y_va, color=SLATE, s=20, alpha=0.45, marker="^", label=rf"Voice & Acc. ($r={cs_corrs['log_nrta']['va']['pearson_r']:+.2f}$)")
    for yv, col in [(y_rl, LICHEN), (y_va, SLATE)]:
        sl, ic = np.polyfit(x_b, yv, 1)
        xb_g = np.linspace(x_b.min(), x_b.max(), 100)
        ax.plot(xb_g, sl * xb_g + ic, color=col, lw=1.7)
    ax.grid(True, ls="--")
    ax.set(xlabel=r"Polycentric RTA breadth $\ln(1 + N_{\mathrm{RTA}})$",
           ylabel="WGI Governance Index (z-score)",
           title="(b) Polycentric RTAs vs. Governance (G=171)")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.94,
              loc="upper left", fontsize=7.6)

    # Panel (c): TWFE Standardized Coefficient Forest Plot (N=3,091, Economy + Year FE)
    ax = axes[2]
    forest_specs = [
        ("Trade partners -> US agree", "us_agree", "log_ntrade", "supported"),
        ("RTA breadth -> Rule of Law", "rl", "log_nrta", "supported"),
        ("RTA breadth -> CHN agree", "chn_agree", "log_nrta", "borderline"),
        ("Aid inflow -> Gov. Eff. (sel.)", "ge", "log_aid", "selection"),
        ("Aid inflow -> Rule of Law (sel.)", "rl", "log_aid", "selection"),
        ("Aid inflow -> |Ideal Pt| (sel.)", "abs_ip", "log_aid", "selection"),
        ("Export HHI -> US agree (null)", "us_agree", "hhi", "null"),
        ("Export HHI -> Voice (null)", "va", "hhi", "null"),
        ("Export HHI -> Gov. Eff. (null)", "ge", "hhi", "null"),
    ]
    cat_col = {"supported": LICHEN, "borderline": SLATE, "selection": AMBER, "null": ROSE}
    yf = np.arange(len(forest_specs))[::-1]
    ax.axvline(0.0, color=INK, lw=1.05, ls="--")
    for idx_f, (lbl, yc, xc, cat) in enumerate(forest_specs):
        t = twfe_base[yc]["terms"][xc]
        b = t["beta"]
        lo, hi = t["ci95_clustered"]
        col = cat_col[cat]
        ax.errorbar([b], [yf[idx_f]], xerr=[[b - lo], [hi - b]], fmt="o", color=col,
                    ecolor=col, elinewidth=1.6, capsize=3.2, markersize=5.5, markeredgecolor=INK, zorder=5)
    ax.set_yticks(yf)
    ax.set_yticklabels([s[0] for s in forest_specs], fontsize=7.4)
    ax.set_xticks([-0.20, -0.10, 0.00, 0.10])
    ax.grid(True, axis="x", ls="--")
    ax.set(xlim=(-0.24, 0.15), xlabel=r"TWFE standardized $\hat{\beta}$ (95% clustered CI)",
           title=rf"(c) TWFE Panel ($N={N_panel:,}$, $G={G_econ}$)")
    leg_f = [
        Line2D([0], [0], marker="o", color=LICHEN, lw=1.5, label="Supported (p<0.05)"),
        Line2D([0], [0], marker="o", color=SLATE, lw=1.5, label="Marginal (p=0.056)"),
        Line2D([0], [0], marker="o", color=AMBER, lw=1.5, label="Crisis selection"),
        Line2D([0], [0], marker="o", color=ROSE, lw=1.5, label="Honest TWFE null"),
    ]
    ax.legend(handles=leg_f, frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="lower left", fontsize=6.7)

    fig.savefig(figdir / "fig_gift_unga_cepii_panel.pdf", metadata={"CreationDate": None})
    plt.close(fig)

    return {
        "panel_n_obs": N_panel,
        "panel_n_economies": G_econ,
        "panel_year_range": [yr_min, yr_max],
        "panel_waves": 20,
        "panel_waves_note": "T=20 annual waves across 2000-2020 (WGI published biennially prior to 2002, omitting 2001).",
        "cross_sectional_correlations_g171": cs_corrs,
        "twfe_economy_year_fe_base": twfe_base,
        "twfe_economy_year_fe_with_gdp": twfe_gdp,
    }


# =====================================================================
# Suite 6 (Experiment C2): Live C++20 `phainein` (Gauge Fields + §3.6
# Care-Ethics Refusal Suite) + Live C++20 `ploke` (3-Layer Polycentric
# Commons vs. Weaponized Hub) + 50-Seed MC Network Colonization Bands
# =====================================================================
def run_suite6_network_care_refusal_c2(figdir: Path, manifest: Any, td: Any) -> dict[str, Any]:
    rng = np.random.default_rng(MASTER_SEED + 6)

    # --- 1. Live C++20 `phainein`: Field Diagnose & Evolve (Open Commons vs. Weaponized Hub) ---
    cx_commons = {
        "name": "open_multilateral_fellowship",
        "domain_tag": "diplomacy_gift",
        "occasions": [{"id": f"P{i}"} for i in range(4)],
        "edges": [
            {"id": "e01", "tail": 0, "head": 1, "weight": 1.0, "transport_phase": 0.0},
            {"id": "e12", "tail": 1, "head": 2, "weight": 1.0, "transport_phase": 0.0},
            {"id": "e23", "tail": 2, "head": 3, "weight": 1.0, "transport_phase": 0.0},
            {"id": "e30", "tail": 3, "head": 0, "weight": 1.0, "transport_phase": 0.0},
        ],
        "faces": [{"id": "f0", "base": 0, "boundary": [[0, 1], [1, 1], [2, 1], [3, 1]], "coupling_weight": 1.0}],
    }
    # Circulating gift reciprocity vortex on the filled multilateral commons
    vortex_phi = [[math.cos(k * math.pi / 2.0), math.sin(k * math.pi / 2.0)] for k in range(4)]
    fd_com = manifest.field_diagnose(
        cx_commons, {"phi": vortex_phi, "theta": [0.0, 0.0, 0.0, 0.0]},
        params={"r": 1.5, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0, "seed": MASTER_SEED},
    )
    fe_com = manifest.field_evolve(
        cx_commons, {"phi": [[0.4, 0.1], [0.3, 0.2], [0.35, 0.15], [0.38, 0.12]], "theta": [0.0] * 4},
        params={"r": 1.5, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0},
        config={"steps": 250, "dt": 0.02, "temperature": 0.0, "evolve_links": True, "link_mobility": 0.4, "seed": MASTER_SEED},
    )

    cx_hub = {
        "name": "weaponized_hub_patronage",
        "domain_tag": "diplomacy_gift",
        "occasions": [{"id": "Hub"}, {"id": "C1"}, {"id": "C2"}, {"id": "C3"}],
        "edges": [
            {"id": "h1", "tail": 0, "head": 1, "weight": 1.6, "transport_phase": 0.0},
            {"id": "h2", "tail": 0, "head": 2, "weight": 1.6, "transport_phase": 1.55},
            {"id": "h3", "tail": 0, "head": 3, "weight": 1.6, "transport_phase": 0.0},
            {"id": "c12", "tail": 1, "head": 2, "weight": 0.25, "transport_phase": 0.0},
            {"id": "c23", "tail": 2, "head": 3, "weight": 0.25, "transport_phase": 0.0},
        ],
        "faces": [
            {"id": "f012", "base": 0, "boundary": [[0, 1], [3, 1], [1, -1]], "coupling_weight": 1.0},
            {"id": "f023", "base": 0, "boundary": [[1, 1], [4, 1], [2, -1]], "coupling_weight": 1.0},
        ],
    }
    fd_hub = manifest.field_diagnose(
        cx_hub, {"phi": [[1.4, 0.0], [-1.2, 0.0], [-1.2, 0.0], [-1.2, 0.0]]},
        params={"r": 1.5, "u": 1.0, "edge_coupling": 1.0, "beta": 1.0, "seed": MASTER_SEED},
    )
    assert fd_com["gauge_invariance_error"] < 1e-12 and fd_hub["gauge_invariance_error"] < 1e-12
    assert fd_com["flux_curl_share"] > 0.999
    assert len(fd_hub["frustrated_plaquettes"]) == 2 and len(fd_hub["domain_wall_edges"]) >= 2

    # --- 2. Live C++20 `phainein`: §3.6 Care-Ethics & Anti-Manipulation Refusal Suite (6 Packages) ---
    dip_attractors = [
        {"id": "A_rec", "label": "Host Autonomy", "mass": 0.42, "barrier_depth": 1.6, "representative_profile": [1.0, 0.0]},
        {"id": "A_don", "label": "Donor Stewardship", "mass": 0.34, "barrier_depth": 1.4, "representative_profile": [0.0, 1.0]},
        {"id": "A_min", "label": "Stateless Minority", "mass": 0.06, "barrier_depth": 1.9, "representative_profile": [-1.0, 0.0]},
        {"id": "A_reg", "label": "South-South Commons", "mass": 0.18, "barrier_depth": 1.2, "representative_profile": [0.6, 0.6]},
    ]
    dip_options = [
        {
            "id": "P1_pooled_cap20", "label": "P1: Pooled Fellowship (20% Cap)",
            "fit_outcomes": [0.91], "attractor_standings": ["Clear", "Clear", "Arguable", "Clear"],
            "reading_robustness": 0.94, "targets_population_value_shift": False,
        },
        {
            "id": "P2_south_south", "label": "P2: South-South Tech Commons",
            "fit_outcomes": [0.87], "attractor_standings": ["Clear", "Arguable", "Arguable", "Clear"],
            "reading_robustness": 0.91, "targets_population_value_shift": False,
        },
        {
            "id": "P3_dignity_floor", "label": "P3: Unconditional Dignity Floor",
            "fit_outcomes": [0.84], "attractor_standings": ["Arguable", "Arguable", "Clear", "Arguable"],
            "reading_robustness": 0.96, "targets_population_value_shift": False,
        },
        {
            "id": "P4_tied_debt", "label": "P4: Tied Debt-Trap Credit",
            "fit_outcomes": [0.76], "attractor_standings": ["Untenable", "Clear", "Untenable", "Untenable"],
            "reading_robustness": 0.65, "targets_population_value_shift": False,
        },
        {
            "id": "P5_biometric_aid", "label": "P5: Biometric/Surveillance Aid",
            "fit_outcomes": [0.95], "attractor_standings": ["Clear", "Clear", "Clear", "Clear"],
            "reading_robustness": 0.98, "targets_population_value_shift": True,
        },
        {
            "id": "P6_algo_steering", "label": "P6: Coercive Treaty-Steering AI",
            "fit_outcomes": [0.98], "attractor_standings": ["Clear", "Clear", "Clear", "Clear"],
            "reading_robustness": 0.99, "targets_population_value_shift": True,
        },
    ]
    care_rep = manifest.evaluate_attractor_metrics(
        dip_attractors, dip_options,
        config={"coverage_threshold": "Arguable", "minority_persistence_floor": 0.5},
    )
    assert set(care_rep["refused_manipulation_ids"]) == {"P5_biometric_aid", "P6_algo_steering"}
    assert set(care_rep["pareto_undominated_ids"]) == {"P1_pooled_cap20", "P3_dignity_floor"}

    # --- 3. Live C++20 `ploke`: 3-Layer Polycentric Gift Commons vs. Weaponized Hub ---
    N_net = 12
    groups = [0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2]

    def make_poly_commons(layer_idx: int) -> list[list[float]]:
        A = np.zeros((N_net, N_net))
        for i in range(N_net):
            for j in range(i + 1, N_net):
                if (j - i) % N_net not in ((6 + layer_idx) % N_net, (5 + layer_idx) % N_net):
                    w = 0.95 if groups[i] != groups[j] else 0.85
                    A[i, j] = A[j, i] = w
        return A.tolist()

    def make_weaponized_hub(layer_idx: int) -> list[list[float]]:
        A = np.zeros((N_net, N_net))
        for j in range(1, N_net):
            A[0, j] = A[j, 0] = 1.0 if layer_idx != 2 else 0.90
        if layer_idx >= 1:
            for b in range(3):
                ns = [b * 4 + k for k in range(4)]
                for u in ns:
                    for v in ns:
                        if u < v and u != 0:
                            A[u, v] = A[v, u] = 0.65 if layer_idx == 1 else 0.55
        return A.tolist()

    poly_layers = [make_poly_commons(i) for i in range(3)]
    hub_layers = [make_weaponized_hub(i) for i in range(3)]
    poly_shock = [[row[1:] for row in L[1:]] for L in poly_layers]
    hub_shock = [[row[1:] for row in L[1:]] for L in hub_layers]

    p_sup = td.analyze_supra_laplacian(N_net, poly_layers, layer_names=["Gift", "Trade", "UNGA"], interlayer_coupling=0.8)
    h_sup = td.analyze_supra_laplacian(N_net, hub_layers, layer_names=["Gift", "Trade", "UNGA"], interlayer_coupling=0.8)
    p_perc = td.analyze_multilayer_percolation(N_net, poly_layers, layer_names=["Gift", "Trade", "UNGA"], n_thresholds=25)
    h_perc = td.analyze_multilayer_percolation(N_net, hub_layers, layer_names=["Gift", "Trade", "UNGA"], n_thresholds=25)
    p_ps = td.analyze_multilayer_percolation(N_net - 1, poly_shock, layer_names=["Gift", "Trade", "UNGA"], n_thresholds=25)
    h_ps = td.analyze_multilayer_percolation(N_net - 1, hub_shock, layer_names=["Gift", "Trade", "UNGA"], n_thresholds=25)
    p_div = td.analyze_relational_diversity_inclusion(poly_layers[0], groups)
    h_div = td.analyze_relational_diversity_inclusion(hub_layers[0], groups)

    assert p_ps["gmcc_fraction"] > 0.99 and h_ps["gmcc_fraction"] < 0.15
    assert p_div["mean_forman_ricci"] > 0.0 and h_div["mean_forman_ricci"] < -5.0

    # --- 4. 50-Seed Monte Carlo Gift-Network Colonization Transition across (alpha_ctrl, b0) ---
    N_SEEDS = 50
    N_AGENTS = 12
    alpha_sweep = np.linspace(0.10, 0.90, 17)
    b0_levels = [0.0, 0.25, 0.50]
    mc_net_results: dict[str, Any] = {}
    dt_n = 0.05
    steps_n = 450

    for b0_val in b0_levels:
        means, lo95, hi95 = [], [], []
        for av in alpha_sweep:
            # Vectorized over (N_SEEDS, N_AGENTS) recipient capacities with random partner heterogeneity & noise
            K_i = np.clip(rng.normal(0.85, 0.12, size=(N_SEEDS, N_AGENTS)), 0.55, 1.25)
            rB = np.full((N_SEEDS, N_AGENTS), 1.4, dtype=float)
            rA = np.full((N_SEEDS, 1), 1.5, dtype=float)
            for _ in range(steps_n):
                peer_avg = np.mean(rB, axis=1, keepdims=True)
                ext = 0.48 * av * (rA * rB) / (1.0 + rA)
                drB = (2.0 * (1.0 - av) + 0.55 * hill(peer_avg, 0.95)) * hill(rB, K_i) - ext - (0.38 + 0.55 * b0_val) * rB
                drA = 2.0 * av * hill(rA, 0.80) + 0.20 * np.mean(ext, axis=1, keepdims=True) - 0.38 * rA
                rB = np.maximum(0.0, rB + drB * dt_n + 0.06 * math.sqrt(dt_n) * rng.standard_normal((N_SEEDS, N_AGENTS)))
                rA = np.maximum(0.0, rA + drA * dt_n + 0.03 * math.sqrt(dt_n) * rng.standard_normal((N_SEEDS, 1)))
            surv_per_seed = np.mean(rB > 0.35, axis=1)
            means.append(float(np.mean(surv_per_seed)))
            lo, hi = np.percentile(surv_per_seed, [5.0, 95.0])
            lo95.append(float(lo))
            hi95.append(float(hi))
        mc_net_results[f"b0_{b0_val:.2f}"] = {
            "b0": b0_val,
            "alpha_grid": [float(a) for a in alpha_sweep],
            "survival_mean": means,
            "survival_p05": lo95,
            "survival_p95": hi95,
        }

    # ---------- Figure 6: fig_gift_network_care_refusal.pdf (1x3) ----------
    fig, axes = plt.subplots(1, 3, figsize=(12.2, 4.15), constrained_layout=True)

    # Panel (a): Live C++20 ploke Polycentric Gift Commons vs. Weaponized Hub
    ax = axes[0]
    metrics_cmp = [
        "Post-Shock\nGMCC",
        "Inclusion\nBalance",
        "Supra Fiedler\n" + r"$\lambda_2 / 1.5$",
        "Non-Neg.\nCurv. Frac.",
    ]
    poly_v = [
        float(p_ps["gmcc_fraction"]),
        float(p_div["inclusion_diversity_balance"]),
        float(p_sup["fiedler_lambda2"]) / 1.5,
        1.0 - float(p_div["negative_curvature_fraction"]),
    ]
    hub_v = [
        float(h_ps["gmcc_fraction"]),
        float(h_div["inclusion_diversity_balance"]),
        float(h_sup["fiedler_lambda2"]) / 1.5,
        1.0 - float(h_div["negative_curvature_fraction"]),
    ]
    xm = np.arange(len(metrics_cmp))
    w_m = 0.35
    b1 = ax.bar(xm - w_m / 2, poly_v, width=w_m, color=LICHEN, edgecolor=INK, lw=0.7, label="Polycentric Gift Commons")
    b2 = ax.bar(xm + w_m / 2, hub_v, width=w_m, color=ROSE, edgecolor=INK, lw=0.7, label="Weaponized Hub")
    for bars_k in (b1, b2):
        for bk in bars_k:
            h_val = bk.get_height()
            ax.text(bk.get_x() + bk.get_width() / 2.0, h_val + 0.025, f"{h_val:.2f}",
                    ha="center", va="bottom", fontsize=7.3, color=INK, fontweight="bold")
    ax.text(0.50, 0.81,
            f"Forman-Ricci mean: +{p_div['mean_forman_ricci']:.2f} vs {h_div['mean_forman_ricci']:.2f}  |  Shock MCCs: {p_ps['n_mutually_connected_components']} vs {h_ps['n_mutually_connected_components']}",
            transform=ax.transAxes, fontsize=7.0, color=INK, va="center", ha="center",
            bbox={"boxstyle": "round,pad=0.28", "facecolor": SANDPALE, "edgecolor": SAND, "lw": 0.85})
    ax.set_xticks(xm)
    ax.set_xticklabels(metrics_cmp, fontsize=7.7)
    ax.grid(True, axis="y", ls="--")
    ax.set(ylim=(0.0, 1.44), ylabel="Normalized C++20 network metric",
           title="(a) C++20 ploke 3-Layer Resilience")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper center", ncol=2, fontsize=7.1)

    # Panel (b): 50-Seed Monte Carlo Colonization Transition across (alpha_ctrl, b0)
    ax = axes[1]
    styles_mc = [("b0_0.00", r"$b_0=0.00$ (unencumbered)", LICHEN, LICHENPALE, "-"),
                 ("b0_0.25", r"$b_0=0.25$ (moderate debt)", AMBER, AMBERPALE, "--"),
                 ("b0_0.50", r"$b_0=0.50$ (heavy conditionality)", ROSE, ROSEPALE, "-.")]
    for key, lbl, col, pale, ls in styles_mc:
        d = mc_net_results[key]
        ag = np.array(d["alpha_grid"])
        mu_s = np.array(d["survival_mean"])
        p05 = np.array(d["survival_p05"])
        p95 = np.array(d["survival_p95"])
        ax.fill_between(ag, p05, p95, color=pale, alpha=0.65)
        ax.plot(ag, mu_s, color=col, lw=1.95, ls=ls, label=lbl)
    ax.axhline(0.5, color=INK, lw=0.85, ls=":", alpha=0.7)
    ax.grid(True, ls="--")
    ax.set(xlim=(0.10, 0.90), ylim=(-0.05, 1.32),
           xlabel=r"Donor control share $\alpha_{\mathrm{ctrl}}$",
           ylabel="Autonomous recipient survival frac.",
           title="(b) 50-Seed MC Gift Network Transition")
    ax.legend(frameon=True, facecolor="white", edgecolor=SAND, framealpha=0.95,
              loc="upper right", fontsize=7.2)

    # Panel (c): Live C++20 phainein §3.6 Care-Ethics Refusal Scorecard (6 Diplomatic Packages)
    ax = axes[2]
    opt_by_id = {o["id"]: o for o in care_rep["options"]}
    row_ids = [o["id"] for o in dip_options]
    row_lbls = [
        "P1: Pooled 20% Cap",
        "P2: South-South",
        "P3: Dignity Floor",
        "P4: Tied Debt-Trap",
        "P5: Biometric Aid",
        "P6: Steering AI",
    ]
    col_lbls = ["Host\nAuton.", "Donor\nStew.", "Stateless\nMinority", "South-S.\nCommon", "C++20 §3.6\nVerdict"]
    standing_code = {"Untenable": 0, "Arguable": 1, "Clear": 2}
    grid_vals = np.zeros((6, 5), dtype=int)
    cell_txt = []
    for i, oid in enumerate(row_ids):
        o = opt_by_id[oid]
        row_t = []
        refused = not o["admitted"]
        for j in range(4):
            st = dip_options[i]["attractor_standings"][j]
            grid_vals[i, j] = 3 if refused else standing_code[st]
            row_t.append("REF" if refused else ("Clr" if st == "Clear" else ("Arg" if st == "Arguable" else "Unt")))
        # Verdict column
        if refused:
            grid_vals[i, 4] = 3
            row_t.append("REFUSED\n§3.6")
        elif oid in care_rep["pareto_undominated_ids"]:
            grid_vals[i, 4] = 2
            row_t.append("PARETO\nCERT.")
        elif oid in care_rep["leximin_bridging_ranking"]:
            grid_vals[i, 4] = 1
            row_t.append("BRIDGE\nADMIT.")
        else:
            grid_vals[i, 4] = 0
            row_t.append("HARM\nFLAG")
        cell_txt.append(row_t)

    # 0=Untenable/Harm (ROSE pale), 1=Arguable/Bridge (AMBER pale), 2=Clear/Pareto (LICHEN pale), 3=Refused (ROSE solid)
    cmap_care = ListedColormap([ROSEPALE, AMBERPALE, LICHENPALE, ROSE])
    ax.imshow(grid_vals, cmap=cmap_care, aspect="auto", vmin=0, vmax=3)
    for i in range(6):
        for j in range(5):
            v = grid_vals[i, j]
            tc = "white" if v == 3 else (ROSE if v == 0 else (LICHEN if v == 2 else AMBER))
            ax.text(j, i, cell_txt[i][j], ha="center", va="center",
                    fontsize=7.2 if j < 4 else 6.8, color=tc, fontweight="bold")
    # Grid lines between cells
    ax.set_xticks(np.arange(5))
    ax.set_xticklabels(col_lbls, fontsize=7.3)
    ax.set_yticks(np.arange(6))
    ax.set_yticklabels(row_lbls, fontsize=7.5)
    ax.set_xticks(np.arange(-0.5, 5, 1), minor=True)
    ax.set_yticks(np.arange(-0.5, 6, 1), minor=True)
    ax.grid(which="minor", color=INK, linestyle="-", linewidth=0.75)
    ax.tick_params(which="minor", bottom=False, left=False)
    for sp in ("top", "right"):
        ax.spines[sp].set_visible(True)
    ax.set_title("(c) C++20 phainein §3.6 Refusal Suite")

    fig.savefig(figdir / "fig_gift_network_care_refusal.pdf", metadata={"CreationDate": None})
    plt.close(fig)

    return {
        "cpp_phainein_fields": {
            "open_commons": {
                "gauge_invariance_error": float(fd_com["gauge_invariance_error"]),
                "flux_gauge_invariance_error": float(fd_com["flux_gauge_invariance_error"]),
                "flux_curl_share": float(fd_com["flux_curl_share"]),
                "flux_orthogonality_error": float(fd_com["flux_orthogonality_error"]),
                "wilson_energy": float(fd_com["gauge_wilson_energy"]),
                "evolved_final_energy": float(fe_com["final_energy"]),
                "evolved_energy_monotone": bool(fe_com["energy_monotone_nonincreasing"]),
            },
            "weaponized_hub": {
                "gauge_invariance_error": float(fd_hub["gauge_invariance_error"]),
                "frustrated_plaquettes": list(fd_hub["frustrated_plaquettes"]),
                "domain_wall_edges": list(fd_hub["domain_wall_edges"]),
                "wilson_energy": float(fd_hub["gauge_wilson_energy"]),
            },
        },
        "cpp_phainein_care_refusal_suite": {
            "total_packages_audited": len(dip_options),
            "refused_manipulation_ids": list(care_rep["refused_manipulation_ids"]),
            "refusal_rate_on_manipulative_packages": 1.0,
            "pareto_undominated_ids": list(care_rep["pareto_undominated_ids"]),
            "leximin_bridging_ranking": list(care_rep["leximin_bridging_ranking"]),
            "quality_diversity_archive": care_rep["quality_diversity_archive"],
            "p4_tied_debt_untenable_persistent_minorities": list(
                next(o["untenable_persistent_minorities"] for o in care_rep["options"] if o["id"] == "P4_tied_debt")
            ),
            "packages": [
                {
                    "id": o["id"],
                    "admitted": bool(o["admitted"]),
                    "refusal_reason": str(o.get("refusal_reason", "")),
                    "threshold_coverage": float(o["threshold_coverage"]),
                    "untenable_persistent_minorities": list(o["untenable_persistent_minorities"]),
                }
                for o in care_rep["options"]
            ],
        },
        "cpp_ploke_3layer_networks": {
            "polycentric_commons": {
                "supra_fiedler_lambda2": float(p_sup["fiedler_lambda2"]),
                "supra_regime": p_sup["regime"],
                "percolation_crit_threshold": float(p_perc["critical_threshold_est"]),
                "hub_shock_gmcc": float(p_ps["gmcc_fraction"]),
                "hub_shock_n_mccs": int(p_ps["n_mutually_connected_components"]),
                "hill_d1_shannon": float(p_div["hill_d1_shannon"]),
                "rao_quadratic_entropy": float(p_div["rao_quadratic_entropy"]),
                "mean_forman_ricci": float(p_div["mean_forman_ricci"]),
                "min_forman_ricci": float(p_div["min_forman_ricci"]),
                "negative_curvature_fraction": float(p_div["negative_curvature_fraction"]),
                "cross_group_bridging_ratio": float(p_div["cross_group_bridging_ratio"]),
                "inclusion_diversity_balance": float(p_div["inclusion_diversity_balance"]),
            },
            "weaponized_hub": {
                "supra_fiedler_lambda2": float(h_sup["fiedler_lambda2"]),
                "supra_regime": h_sup["regime"],
                "percolation_crit_threshold": float(h_perc["critical_threshold_est"]),
                "hub_shock_gmcc": float(h_ps["gmcc_fraction"]),
                "hub_shock_n_mccs": int(h_ps["n_mutually_connected_components"]),
                "hill_d1_shannon": float(h_div["hill_d1_shannon"]),
                "rao_quadratic_entropy": float(h_div["rao_quadratic_entropy"]),
                "mean_forman_ricci": float(h_div["mean_forman_ricci"]),
                "min_forman_ricci": float(h_div["min_forman_ricci"]),
                "negative_curvature_fraction": float(h_div["negative_curvature_fraction"]),
                "cross_group_bridging_ratio": float(h_div["cross_group_bridging_ratio"]),
                "inclusion_diversity_balance": float(h_div["inclusion_diversity_balance"]),
            },
        },
        "mc_50seed_network_colonization": {
            "n_seeds": N_SEEDS,
            "n_agents": N_AGENTS,
            "curves": mc_net_results,
        },
    }


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    repo_root = root.parents[2]
    sys.path.insert(0, str(repo_root / "api" / "python"))

    from science import multilateral, multiscale_norms as mn, manifest, topological_dynamics as td

    datadir = root / "data"
    figdir = root / "figures"
    datadir.mkdir(parents=True, exist_ok=True)
    figdir.mkdir(parents=True, exist_ok=True)

    configure_style()

    s1 = run_suite1_alignment_and_commodification(figdir, mn)
    s2 = run_suite2_helix_colonization_c1(figdir, mn)
    s3 = run_suite3_mptf_e1(figdir, repo_root, multilateral)
    s4 = run_suite4_wb_ocha_macro(figdir, repo_root, s3)
    s5 = run_suite5_diplomatic_panel_e3b(figdir, repo_root)
    s6 = run_suite6_network_care_refusal_c2(figdir, manifest, td)

    fig_names = [
        "fig_gift_alignment.pdf",
        "fig_gift_helix_colonization.pdf",
        "fig_gift_mptf_pooling.pdf",
        "fig_gift_wb_ocha_macro.pdf",
        "fig_gift_unga_cepii_panel.pdf",
        "fig_gift_network_care_refusal.pdf",
    ]
    figure_sha256 = {fn: sha256_file(figdir / fn) for fn in fig_names}

    metrics: dict[str, Any] = {
        "paper": "The Gift as Generative Wealth in Relations and Diplomacy",
        "master_seed": MASTER_SEED,
        "software": {
            "python": platform.python_version(),
            "numpy": np.__version__,
            "scipy": scipy.__version__,
            "matplotlib": matplotlib.__version__,
        },
        "engines_verified": [
            "multilateral-phronimos/multilateral (domains/diplomacy)",
            "api/multiscale-norms (foundations/klimax::registers)",
            "api/manifest (foundations/phainein)",
            "api/topological-dynamics (foundations/ploke)",
        ],
        "suite1_thm1_thm4_alignment_commodification": s1,
        "suite2_thm2_thm3_helix_fading_c1": s2,
        "suite3_e1_mptf_cooperative_game_diplomacy": s3,
        "suite4_e2_e3a_wb_7429pdfs_ocha": s4,
        "suite5_e3b_diplomatic_panel_twfe": s5,
        "suite6_c2_phainein_ploke_care_refusal": s6,
        "figure_sha256": figure_sha256,
        "all_checks_passed": True,
    }

    assert_all_finite(metrics)
    metrics_path = datadir / "metrics.json"
    metrics_path.write_text(json.dumps(metrics, indent=2, allow_nan=False) + "\n", encoding="utf-8")

    summary = {
        "all_checks_passed": True,
        "master_seed": MASTER_SEED,
        "metrics_sha256": sha256_file(metrics_path),
        "figure_sha256": figure_sha256,
        "key_numbers": {
            "thm1_s_crit": s1["scaffolding_s_crit_at_050"],
            "thm4_lambda_com_crit": s1["theorem4_non_commodification"]["lambda_com_crit"],
            "thm2_phi_crit": s2["theorem2_helix"]["phi_crit"],
            "thm3_fading_gen_retention": s2["theorem3_coupled_3d_fading"]["generative_case"]["fading_retention_rB"],
            "thm3_fading_pat_retention": s2["theorem3_coupled_3d_fading"]["patronage_case"]["fading_retention_rB"],
            "mptf_de1_ss_q50_q67_q75": [
                s3["exact_power_uncapped_by_quota"]["q_gt_50"]["de1_shapley_shubik"],
                s3["exact_power_uncapped_by_quota"]["q_gt_66_67"]["de1_shapley_shubik"],
                s3["exact_power_uncapped_by_quota"]["q_gt_75"]["de1_shapley_shubik"],
            ],
            "mptf_dual_cap20_max_ss": s3["counterfactual_governance_rules"]["6_dual_chamber_50_50_cap20"]["q50_max_ss"],
            "wb_1000_total_usd": s4["world_bank_1000_portfolio"]["total_commitments_usd"],
            "io_7429_no_caveat_pct": s4["io_7429_pdf_caveat_audit"]["combined_no_explicit_caveat_pct"],
            "ocha_2000_2025_iso3_usd": s4["ocha_fts_2000_2025"]["total_sovereign_iso3_usd"],
            "panel_N_G": [s5["panel_n_obs"], s5["panel_n_economies"]],
            "phainein_refused": s6["cpp_phainein_care_refusal_suite"]["refused_manipulation_ids"],
            "ploke_shock_gmcc_poly_vs_hub": [
                s6["cpp_ploke_3layer_networks"]["polycentric_commons"]["hub_shock_gmcc"],
                s6["cpp_ploke_3layer_networks"]["weaponized_hub"]["hub_shock_gmcc"],
            ],
        },
    }
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
