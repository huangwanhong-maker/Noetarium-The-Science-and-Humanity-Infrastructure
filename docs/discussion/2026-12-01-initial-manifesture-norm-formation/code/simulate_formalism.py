#!/usr/bin/env python3
"""Reproducible verification and publication-figure suite for:
"A Three-Register Operator Formalism for Initial Manifesture Norm Formation"

Verifies all ten formal results (Theorems 1, 3, 4, 5, 6, 7, 8 and
Propositions 2, 9, 10) numerically to tight tolerances, saves machine-readable
verification metrics to data/metrics.json, and generates publication-grade PDF
figures in the warm Noetarium palette under figures/.

All parameters and times are dimensionless analytical illustrations; no
empirical community parameters are fitted and no moral/legal validity is
computed.

Usage:
    python code/simulate_formalism.py
Dependencies:
    Python 3.10+, numpy, scipy, matplotlib.
"""
from __future__ import annotations

import json
import math
import platform
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import scipy
from scipy.integrate import solve_ivp
from scipy.optimize import brentq

# =====================================================================
# Warm Noetarium academic palette (matching paper.tex)
# =====================================================================
INK = "#3F2D44"
ROSE = "#B0587A"
ROSEPALE = "#F5E4EA"
LICHEN = "#557A4E"
LICHENPALE = "#E4EEE1"
AMBER = "#9C6F24"
AMBERPALE = "#F3EAD7"
VIOLET = "#6252A3"
VIOLETPALE = "#E8E4F4"
SLATE = "#3F6E8C"
SLATEPALE = "#E1EAF0"
MUTED = "#6E6273"
PAPERFILL = "#FBF7F4"

RTOL = 1e-10
ATOL = 1e-12


def configure_style() -> None:
    plt.rcParams.update({
        "font.family": "serif",
        "font.serif": ["TeX Gyre Pagella", "DejaVu Serif", "Times New Roman"],
        "mathtext.fontset": "dejavuserif",
        "font.size": 8.5,
        "axes.labelsize": 8.5,
        "axes.titlesize": 9.0,
        "axes.titleweight": "bold",
        "axes.edgecolor": INK,
        "axes.labelcolor": INK,
        "axes.titlecolor": INK,
        "xtick.color": INK,
        "ytick.color": INK,
        "xtick.labelsize": 7.8,
        "ytick.labelsize": 7.8,
        "legend.fontsize": 7.4,
        "axes.spines.top": False,
        "axes.spines.right": False,
        "axes.linewidth": 0.75,
        "lines.linewidth": 1.45,
        "savefig.bbox": "tight",
        "savefig.pad_inches": 0.05,
        "pdf.fonttype": 42,
        "ps.fonttype": 42,
    })


# =====================================================================
# Core nonlinear drift functions
# =====================================================================
def f_rel(r: float, mu_r: float, b_r: float) -> float:
    return mu_r * r - b_r * r**3


def f_man(m: float, kappa_m: float, c_m: float, b_m: float) -> float:
    return -kappa_m * m + c_m * m**3 - b_m * m**5


def f_man_prime(m: float, kappa_m: float, c_m: float, b_m: float) -> float:
    return -kappa_m + 3.0 * c_m * m**2 - 5.0 * b_m * m**4


def manifesture_thresholds(kappa_m: float, c_m: float, b_m: float) -> dict[str, float]:
    """Exact closed-form equilibria and saddle-node forcing thresholds for F_M."""
    disc_eq = c_m**2 - 4.0 * b_m * kappa_m
    disc_fold = 9.0 * c_m**2 - 20.0 * b_m * kappa_m
    if disc_eq <= 0 or disc_fold <= 0:
        raise ValueError("Parameters not in the retentive regime (c_m^2 > 4 b_m kappa_m).")
    m_u = math.sqrt((c_m - math.sqrt(disc_eq)) / (2.0 * b_m))
    m_s = math.sqrt((c_m + math.sqrt(disc_eq)) / (2.0 * b_m))
    m_minus = math.sqrt((3.0 * c_m - math.sqrt(disc_fold)) / (10.0 * b_m))
    m_plus = math.sqrt((3.0 * c_m + math.sqrt(disc_fold)) / (10.0 * b_m))
    f_cryst = -f_man(m_minus, kappa_m, c_m, b_m)
    f_diss = -f_man(m_plus, kappa_m, c_m, b_m)
    assert 0.0 < m_minus < m_u < m_plus < m_s
    assert f_diss < 0.0 < f_cryst
    return {
        "m_minus": m_minus,
        "m_u": m_u,
        "m_plus": m_plus,
        "m_s": m_s,
        "F_cryst": f_cryst,
        "F_diss": f_diss,
        "FM_prime_ms": f_man_prime(m_s, kappa_m, c_m, b_m),
    }


def relational_fold_threshold(mu_r: float, b_r: float) -> float:
    return (2.0 * (mu_r**1.5)) / (3.0 * math.sqrt(3.0 * b_r))


def dwell_gate(t: np.ndarray, raw: np.ndarray, dwell: float) -> np.ndarray:
    sustained = np.zeros(len(t), dtype=bool)
    start = None
    for i, ok in enumerate(raw):
        if not ok:
            start = None
        else:
            if start is None:
                start = i
            sustained[i] = (t[i] - t[start]) >= dwell - 1e-10
    return sustained


def first_true_time(t: np.ndarray, mask: np.ndarray) -> float | None:
    idx = np.flatnonzero(mask)
    return float(t[idx[0]]) if len(idx) else None


# =====================================================================
# Suite 1: Theorem 1 — Symbolic Closure vs. Relation-Seeded Coformation
# =====================================================================
def verify_theorem1(figdir: Path) -> dict:
    beta_n, beta_c, delta_n, delta_c = 1.6, 1.5, 1.0, 1.0
    R0 = (beta_n * beta_c) / (delta_n * delta_c)
    assert R0 > 1.0

    def coform_rhs(t, x, eta_fn, sigma=0.0):
        u, v = x
        eta = eta_fn(t)
        return [
            (eta + beta_n * v + sigma * u) * (1.0 - u) - delta_n * u,
            beta_c * u * (1.0 - v) - delta_c * v,
        ]

    t_eval = np.linspace(0.0, 30.0, 1501)

    # 1a. Closed symbolic vacuum (eta=0, start at (0,0)): remains strictly at (0,0)
    sol_vac = solve_ivp(
        coform_rhs, (0.0, 30.0), [0.0, 0.0],
        args=(lambda _t: 0.0, 0.0), t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL
    )
    assert float(np.max(np.abs(sol_vac.y))) == 0.0

    # Analytic unseeded supercritical equilibrium
    u_star_0 = (beta_n * beta_c - delta_n * delta_c) / (beta_c * (beta_n + delta_n))
    v_star_0 = (beta_n * beta_c - delta_n * delta_c) / (beta_n * (beta_c + delta_c))

    # 1b. Persistent relational seed eta=0.18 starting from symbolic vacuum (0,0)
    eta_const = 0.18
    sol_seeded = solve_ivp(
        coform_rhs, (0.0, 30.0), [0.0, 0.0],
        args=(lambda _t: eta_const, 0.0), t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL
    )
    # Exact unique equilibrium from monotone equation L(u) = R(u)
    u_star_eta = brentq(
        lambda u: (eta_const / u + (beta_n * beta_c) / (beta_c * u + delta_c)) - delta_n / (1.0 - u),
        1e-9, 1.0 - 1e-9
    )
    v_star_eta = (beta_c * u_star_eta) / (beta_c * u_star_eta + delta_c)
    seeded_err = float(np.linalg.norm(sol_seeded.y[:, -1] - np.array([u_star_eta, v_star_eta])))
    assert seeded_err < 1e-8

    # Check Dulac negative divergence on grid in (0,1)^2
    grid = np.linspace(0.05, 0.95, 25)
    U, V = np.meshgrid(grid, grid)
    dulac_div = -(eta_const + beta_n * V) / (V * U**2) - beta_c / (V**2)
    assert float(np.max(dulac_div)) < 0.0

    # 1c. Finite-window relational seed (T0 = 4.0) then withdrawn:
    #     Case i: supercritical (R0 = 2.4 > 1) -> persists at (u_star_0, v_star_0)
    T0 = 4.0
    sol_p1 = solve_ivp(
        coform_rhs, (0.0, T0), [0.0, 0.0],
        args=(lambda _t: eta_const, 0.0), t_eval=np.linspace(0.0, T0, 201),
        method="DOP853", rtol=RTOL, atol=ATOL
    )
    sol_p2 = solve_ivp(
        coform_rhs, (T0, 30.0), sol_p1.y[:, -1],
        args=(lambda _t: 0.0, 0.0), t_eval=np.linspace(T0, 30.0, 1301),
        method="DOP853", rtol=RTOL, atol=ATOL
    )
    t_pulse = np.concatenate([sol_p1.t, sol_p2.t[1:]])
    y_pulse = np.hstack([sol_p1.y, sol_p2.y[:, 1:]])
    pulse_err = float(np.linalg.norm(y_pulse[:, -1] - np.array([u_star_0, v_star_0])))
    assert pulse_err < 1e-4  # converges to (u_star_0, v_star_0)
    # Verify asymptotically on long horizon T=120
    sol_p_long = solve_ivp(
        coform_rhs, (T0, 120.0), sol_p1.y[:, -1],
        args=(lambda _t: 0.0, 0.0), method="DOP853", rtol=RTOL, atol=ATOL
    )
    pulse_long_err = float(np.linalg.norm(sol_p_long.y[:, -1] - np.array([u_star_0, v_star_0])))
    assert pulse_long_err < 1e-10

    #     Case ii: subcritical (beta_n=0.7, beta_c=0.7 -> R0=0.49 < 1) -> decays to (0,0) after seed ends
    def sub_rhs(_t, x, eta_val):
        u, v = x
        return [(eta_val + 0.7 * v) * (1.0 - u) - u, 0.7 * u * (1.0 - v) - v]

    s1 = solve_ivp(sub_rhs, (0.0, T0), [0.0, 0.0], args=(eta_const,),
                   t_eval=np.linspace(0.0, T0, 201), method="DOP853", rtol=RTOL, atol=ATOL)
    s2 = solve_ivp(sub_rhs, (T0, 30.0), s1.y[:, -1], args=(0.0,),
                   t_eval=np.linspace(T0, 30.0, 1301), method="DOP853", rtol=RTOL, atol=ATOL)
    t_sub = np.concatenate([s1.t, s2.t[1:]])
    y_sub = np.hstack([s1.y, s2.y[:, 1:]])
    assert float(np.linalg.norm(y_sub[:, -1])) < 1e-3

    #     Case iii: center-free distributed peer maintenance (beta_c=0, sigma=1.8 > delta_n=1.0)
    def peer_rhs(_t, x, eta_val):
        u, v = x
        return [(eta_val + 1.8 * u) * (1.0 - u) - u, -v]

    sp1 = solve_ivp(peer_rhs, (0.0, T0), [0.0, 0.0], args=(eta_const,),
                    t_eval=np.linspace(0.0, T0, 201), method="DOP853", rtol=RTOL, atol=ATOL)
    sp2 = solve_ivp(peer_rhs, (T0, 30.0), sp1.y[:, -1], args=(0.0,),
                    t_eval=np.linspace(T0, 30.0, 1301), method="DOP853", rtol=RTOL, atol=ATOL)
    t_peer = np.concatenate([sp1.t, sp2.t[1:]])
    y_peer = np.hstack([sp1.y, sp2.y[:, 1:]])
    u_peer_exact = 1.0 - 1.0 / 1.8
    assert abs(float(y_peer[0, -1]) - u_peer_exact) < 1e-5
    assert float(np.max(np.abs(y_peer[1]))) == 0.0

    # --- Plot Figure 2 (Coformation: Vacuum Trap vs. Relation-Seeded Breakthrough) ---
    fig, axes = plt.subplots(1, 2, figsize=(6.3, 2.75), constrained_layout=True)

    # Panel (a): Phase-plane vector field + nullclines for closed vs seeded
    ax = axes[0]
    uu = np.linspace(0.001, 0.99, 200)
    v_null = (beta_c * uu) / (beta_c * uu + delta_c)
    u_null_0 = (delta_n * uu) / (beta_n * (1.0 - uu))
    u_null_eta = (delta_n * uu / (1.0 - uu) - eta_const) / beta_n

    ax.plot(uu, v_null, color=SLATE, lw=1.35, ls="-", label=r"$\dot{v}=0$ nullcline")
    mask0 = (u_null_0 >= 0) & (u_null_0 <= 1.0)
    maske = (u_null_eta >= 0) & (u_null_eta <= 1.0)
    ax.plot(uu[mask0], u_null_0[mask0], color=MUTED, lw=1.15, ls=":", label=r"$\dot{u}=0$ ($\eta=0$)")
    ax.plot(uu[maske], u_null_eta[maske], color=ROSE, lw=1.35, ls="--", label=r"$\dot{u}=0$ ($\eta>0$)")

    # Trajectories from (0,0)
    ax.plot(sol_seeded.y[0], sol_seeded.y[1], color=LICHEN, lw=1.9, label=r"Seeded orbit from $(0,0)$")
    ax.plot(y_pulse[0], y_pulse[1], color=AMBER, lw=1.4, ls="-.", label=r"Finite seed ($t \leq 4$)")

    ax.scatter([0.0], [0.0], s=38, facecolor="white", edgecolor=INK, linewidth=1.3, zorder=6)
    ax.scatter([u_star_0], [v_star_0], s=36, facecolor=AMBER, edgecolor=INK, linewidth=0.8, zorder=6)
    ax.scatter([u_star_eta], [v_star_eta], s=38, facecolor=LICHEN, edgecolor=INK, linewidth=0.8, zorder=6)
    ax.annotate("Symbolic\nvacuum (0,0)", xy=(0.015, 0.01), xytext=(0.24, 0.03),
                fontsize=7.0, color=INK, arrowprops={"arrowstyle": "->", "color": INK, "lw": 0.7})
    ax.annotate(r"$(u_0^*, v_0^*)$", xy=(u_star_0, v_star_0), xytext=(0.45, 0.21),
                fontsize=7.3, color=AMBER, arrowprops={"arrowstyle": "->", "color": AMBER, "lw": 0.7})
    ax.annotate(r"$(u_\eta^*, v_\eta^*)$", xy=(u_star_eta, v_star_eta), xytext=(0.54, 0.35),
                fontsize=7.3, color=LICHEN, arrowprops={"arrowstyle": "->", "color": LICHEN, "lw": 0.7})
    ax.set(xlim=(-0.03, 0.72), ylim=(-0.03, 0.65),
           xlabel=r"Standard availability $u$", ylabel=r"Center competence $v$",
           title="(a) Breaking the (0,0) vacuum trap")
    ax.legend(frameon=False, loc="upper left", fontsize=6.6)

    # Panel (b): Time courses from (0,0) under four regimes
    ax = axes[1]
    ax.axvspan(0.0, T0, color=AMBERPALE, alpha=0.85, zorder=0, label=r"Seed window $t\in[0,4]$")
    ax.plot(t_eval, sol_vac.y[0], color=MUTED, lw=1.3, ls=":", label=r"Closed symbolic ($\eta=0$): $u\equiv 0$")
    ax.plot(t_pulse, y_pulse[0], color=AMBER, lw=1.6, ls="-", label=r"Supercritical ($\mathcal{R}_0=2.4$): $u(t)$")
    ax.plot(t_pulse, y_pulse[1], color=SLATE, lw=1.25, ls="--", label=r"Supercritical ($\mathcal{R}_0=2.4$): $v(t)$")
    ax.plot(t_sub, y_sub[0], color=ROSE, lw=1.35, ls="-.", label=r"Subcritical ($\mathcal{R}_0=0.49$): $u(t)$")
    ax.plot(t_peer, y_peer[0], color=VIOLET, lw=1.45, ls="-", label=r"Peer-maintained ($\sigma=1.8, v\equiv 0$)")
    ax.set(xlim=(0.0, 22.0), ylim=(-0.03, 0.84),
           xlabel="Dimensionless time $t$", ylabel="Coformation index",
           title="(b) Initialization and post-seed persistence")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.88,
              loc="upper right", fontsize=6.2, ncol=1)

    fig.savefig(figdir / "fig_coformation.pdf")
    plt.close(fig)

    return {
        "R0_supercritical": R0,
        "vacuum_max_norm": float(np.max(np.abs(sol_vac.y))),
        "unseeded_equilibrium": [u_star_0, v_star_0],
        "seeded_equilibrium": [u_star_eta, v_star_eta],
        "seeded_terminal_error": seeded_err,
        "dulac_max_divergence_on_grid": float(np.max(dulac_div)),
        "finite_seed_long_horizon_error": pulse_long_err,
        "subcritical_terminal_norm": float(np.linalg.norm(y_sub[:, -1])),
        "peer_maintained_u_exact": u_peer_exact,
        "peer_maintained_u_terminal": float(y_peer[0, -1]),
    }


# =====================================================================
# Suite 2: Proposition 2 & Theorem 3 & Proposition 10 (Algebraic Witnesses)
# =====================================================================
def verify_algebraic_witnesses() -> dict:
    # Proposition 2b: 2-cell procedural holonomy U_A o U_R vs U_R o U_A
    U_R = lambda x: (1, x[1])
    U_A = lambda x: (x[0], x[0])
    p1 = U_A(U_R((0, 0)))  # revise then allocate -> (1, 1)
    p2 = U_R(U_A((0, 0)))  # allocate then revise -> (1, 0)
    holonomy = (p1[0] - p2[0], p1[1] - p2[1])
    assert p1 == (1, 1) and p2 == (1, 0) and holonomy == (0, 1)
    assert p1[0] == p2[0] == 1  # identical terminal manifesture state

    # Proposition 2c: Cellular sheaf coboundary frustration on triangle audience graph
    # 3 audiences (A, B, C), 1D stalks R; disagreement on edge (A,B) despite same lexical m
    B_inc = np.array([
        [-1.0,  1.0,  0.0],  # edge AB
        [ 0.0, -1.0,  1.0],  # edge BC
        [-1.0,  0.0,  1.0],  # edge AC
    ])
    rho_consensus = np.array([1.0, 1.0, 1.0])
    rho_divergent = np.array([1.0, 0.2, 0.8])
    frust_cons = 0.5 * float(np.linalg.norm(B_inc @ rho_consensus) ** 2)
    frust_div = 0.5 * float(np.linalg.norm(B_inc @ rho_divergent) ** 2)
    assert frust_cons == 0.0 and frust_div > 0.5

    # Theorem 3c: Cross-interpreter noncommutativity [M_A, M_B] != 0
    # Two interpreters with angles theta_A = 0.0, theta_B = pi/3
    dt = 0.25
    g_rm, g_mr = 0.8, 0.6

    def M_step(rho, m, theta):
        w = np.array([math.cos(theta), math.sin(theta)])
        rho_next = rho + dt * g_mr * m * w
        m_next = m + dt * g_rm * float(w @ rho)
        return rho_next, m_next

    rho0, m0 = np.array([1.0, 0.5]), 0.4
    theta_a, theta_b = 0.0, math.pi / 3.0
    r_ab, m_ab = M_step(*M_step(rho0, m0, theta_b), theta_a)
    r_ba, m_ba = M_step(*M_step(rho0, m0, theta_a), theta_b)
    comm_vec = np.r_[r_ab - r_ba, m_ab - m_ba]
    exact_comm = np.array([
        (dt**2) * g_mr * g_rm * math.sin(theta_b - theta_a) * rho0[1],
        -(dt**2) * g_mr * g_rm * math.sin(theta_b - theta_a) * rho0[0],
        0.0,
    ])
    comm_norm = float(np.linalg.norm(comm_vec))
    assert float(np.linalg.norm(comm_vec - exact_comm)) < 1e-12
    assert comm_norm > 0.02

    # Proposition 10: Replication invariance under principal weighting vs instance counting
    # Principal P1 controls k clones all endorsing (+1); Principals P2, P3 each have 1 instance endorsing (-1)
    weights_by_principal = [1.0 / 10.0] * 10 + [1.0, 1.0]
    votes = [1.0] * 10 + [-1.0, -1.0]
    raw_instance_share = sum(v > 0 for v in votes) / len(votes)
    principal_weighted_share = sum(w for w, v in zip(weights_by_principal, votes) if v > 0) / sum(weights_by_principal)
    assert abs(raw_instance_share - 10.0 / 12.0) < 1e-12
    assert abs(principal_weighted_share - 1.0 / 3.0) < 1e-12

    return {
        "holonomy_revise_then_allocate": list(p1),
        "holonomy_allocate_then_revise": list(p2),
        "holonomy_vector": list(holonomy),
        "sheaf_frustration_consensus": frust_cons,
        "sheaf_frustration_divergent": frust_div,
        "interpreter_commutator_norm": comm_norm,
        "raw_instance_share_10_clones": raw_instance_share,
        "principal_weighted_share_10_clones": principal_weighted_share,
    }


# =====================================================================
# Suite 3: Theorems 4 & 5 — Separated R/M Regimes (Tacit, Crystallization,
#          Dead-Letter, Directive Capture, Zombie Hysteresis)
# =====================================================================
def verify_theorems4_5(figdir: Path) -> dict:
    # Shared canonical parameters in the retentive manifesture regime (c_m^2 > 4 b_m kappa_m)
    mu_r, b_r = 1.0, 1.0
    kappa_m, c_m, b_m = 0.60, 2.20, 1.00
    # Check c_m^2 = 4.84 > 4 * 1.0 * 0.6 = 2.40
    th = manifesture_thresholds(kappa_m, c_m, b_m)
    G_crit = relational_fold_threshold(mu_r, b_r)
    r_tacit = math.sqrt(mu_r / b_r)  # 1.0
    tau_r, tau_m = 1.5, 1.0

    def rm_rhs(_t, x, g_rm, g_mr, h_m, mu_r_fn=lambda _t: mu_r):
        r, m = x
        return [
            (f_rel(r, mu_r_fn(_t), b_r) + g_mr * m) / tau_r,
            (f_man(m, kappa_m, c_m, b_m) + g_rm * r + h_m) / tau_m,
        ]

    t_eval = np.linspace(0.0, 40.0, 2001)

    # 4a. Pre-symbolic tacit equilibrium (g_rm = 0, g_mr = 0, h_m = 0): r -> 1.0, m -> 0.0
    sol_tacit = solve_ivp(
        rm_rhs, (0.0, 40.0), [0.15, 0.12],
        args=(0.0, 0.0, 0.0), t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL
    )
    assert abs(float(sol_tacit.y[0, -1]) - r_tacit) < 1e-8
    assert abs(float(sol_tacit.y[1, -1]) - 0.0) < 1e-8

    # 4b. Bottom-up crystallization: g_rm = 0.35 * 1.0 > F_cryst (~0.123), start at (r_tacit, 0.0)
    g_rm_bu, g_mr_bu = 0.35, 0.15
    assert g_rm_bu * r_tacit > th["F_cryst"]
    sol_bu = solve_ivp(
        rm_rhs, (0.0, 40.0), [r_tacit, 0.0],
        args=(g_rm_bu, g_mr_bu, 0.0), t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL
    )
    r_bu_eq, m_bu_eq = float(sol_bu.y[0, -1]), float(sol_bu.y[1, -1])
    assert r_bu_eq > r_tacit and m_bu_eq > th["m_s"]
    res_bu = np.linalg.norm(rm_rhs(0.0, [r_bu_eq, m_bu_eq], g_rm_bu, g_mr_bu, 0.0))
    assert res_bu < 1e-9

    # 5a-i. Dead-letter norm: community starts at negative tacit equilibrium r = -1.0,
    #       external directive h_M = 0.65 stabilizes m > 0, weak downward g_mr = 0.18 -> g_mr*m < G_crit (~0.385)
    g_rm_dl, g_mr_dl, h_dl = 0.20, 0.18, 0.65
    sol_dl = solve_ivp(
        rm_rhs, (0.0, 40.0), [-r_tacit, 0.0],
        args=(g_rm_dl, g_mr_dl, h_dl), t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL
    )
    r_dl, m_dl = float(sol_dl.y[0, -1]), float(sol_dl.y[1, -1])
    assert r_dl < -0.5 and m_dl > 1.2
    assert g_mr_dl * m_dl < G_crit

    # 5a-ii. Top-down directive capture: stronger downward coupling g_mr = 0.45 -> g_mr*m > G_crit
    g_rm_cap, g_mr_cap, h_cap = 0.20, 0.45, 0.65
    sol_cap = solve_ivp(
        rm_rhs, (0.0, 40.0), [-r_tacit, 0.0],
        args=(g_rm_cap, g_mr_cap, h_cap), t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL
    )
    r_cap, m_cap = float(sol_cap.y[0, -1]), float(sol_cap.y[1, -1])
    assert r_cap > 1.0 and m_cap > 1.3
    assert g_mr_cap * m_cap > G_crit

    # 5b. Decoupled Zombie Norm (Hysteresis):
    #     Start at manifested norm (r_bu_eq, m_bu_eq); at t=10, relational substrate collapses
    #     (mu_r switches from +1.0 to -1.2 and g_mr = 0 so r -> 0), yet m stays locked at m_s > 0!
    #     Compare with strong counter-forcing (r forced to -2.2 so g_rm*r < F_diss) dissolving m!
    t_z1 = np.linspace(0.0, 10.0, 401)
    t_z2 = np.linspace(10.0, 40.0, 1201)
    sol_z1 = solve_ivp(
        rm_rhs, (0.0, 10.0), [r_tacit, 0.0],
        args=(g_rm_bu, 0.0, 0.0, lambda _t: 1.0), t_eval=t_z1, method="DOP853", rtol=RTOL, atol=ATOL
    )
    sol_z2 = solve_ivp(
        rm_rhs, (10.0, 40.0), sol_z1.y[:, -1],
        args=(g_rm_bu, 0.0, 0.0, lambda _t: -1.2), t_eval=t_z2, method="DOP853", rtol=RTOL, atol=ATOL
    )
    t_z = np.concatenate([sol_z1.t, sol_z2.t[1:]])
    y_z = np.hstack([sol_z1.y, sol_z2.y[:, 1:]])
    assert abs(float(y_z[0, -1])) < 1e-8
    assert abs(float(y_z[1, -1]) - th["m_s"]) < 1e-8

    # Hysteresis sweep of F_M(m) + F = 0
    m_grid = np.linspace(-1.75, 1.75, 900)
    F_curve = -f_man(m_grid, kappa_m, c_m, b_m)
    fp = f_man_prime(m_grid, kappa_m, c_m, b_m)
    stable_mask = fp < 0.0

    # --- Plot Figure 3 (Four Dynamical Regimes + Hysteresis Curve) ---
    fig, axes = plt.subplots(2, 2, figsize=(6.45, 5.15), constrained_layout=True)

    # (a) Pre-symbolic tacit vs bottom-up crystallization
    ax = axes[0, 0]
    ax.plot(t_eval, sol_tacit.y[0], color=SLATE, ls="--", lw=1.35, label=r"Tacit only ($r$): $\gamma_{R\to M}=0$")
    ax.plot(t_eval, sol_tacit.y[1], color=MUTED, ls=":", lw=1.35, label=r"Tacit only ($m\to 0$)")
    ax.plot(t_eval, sol_bu.y[0], color=LICHEN, ls="-", lw=1.6, label=r"Crystallization ($r$)")
    ax.plot(t_eval, sol_bu.y[1], color=ROSE, ls="-", lw=1.6, label=r"Crystallization ($m$)")
    ax.axhline(th["m_s"], color=ROSE, ls=":", lw=0.8, alpha=0.65)
    ax.set(xlim=(0, 25), ylim=(-0.08, 1.65), xlabel="Time $t$", ylabel="State",
           title="(a) Pre-symbolic norm and crystallization")
    ax.legend(frameon=False, loc="center right", bbox_to_anchor=(1.0, 0.34), fontsize=6.5)

    # (b) Dead-letter norm vs top-down directive capture
    ax = axes[0, 1]
    ax.plot(t_eval, sol_dl.y[0], color=SLATE, ls="--", lw=1.45, label=r"Dead-letter $r$ ($\gamma_{M\to R}=0.18$)")
    ax.plot(t_eval, sol_dl.y[1], color=AMBER, ls="--", lw=1.45, label=r"Dead-letter $m$")
    ax.plot(t_eval, sol_cap.y[0], color=LICHEN, ls="-", lw=1.6, label=r"Capture $r$ ($\gamma_{M\to R}=0.45$)")
    ax.plot(t_eval, sol_cap.y[1], color=ROSE, ls="-", lw=1.6, label=r"Capture $m$")
    ax.axhline(0.0, color=MUTED, lw=0.6, ls=":")
    ax.set(xlim=(0, 25), ylim=(-1.15, 1.78), xlabel="Time $t$", ylabel="State",
           title="(b) Dead-letter norm vs. directive capture")
    ax.legend(frameon=False, loc="center right", bbox_to_anchor=(1.0, 0.45), fontsize=6.5)

    # (c) Decoupled zombie norm hysteresis trajectory
    ax = axes[1, 0]
    ax.axvspan(10.0, 40.0, color=ROSEPALE, alpha=0.65, zorder=0, label=r"Relational collapse ($\mu_r=-1.2$)")
    ax.plot(t_z, y_z[0], color=LICHEN, lw=1.6, label=r"Relational state $r(t)\to 0$")
    ax.plot(t_z, y_z[1], color=ROSE, lw=1.65, label=r"Manifesture $m(t)\to m_s$ (zombie)")
    ax.axhline(th["m_s"], color=INK, ls=":", lw=0.85, label=rf"Retentive branch $m_s={th['m_s']:.2f}$")
    ax.axvline(10.0, color=ROSE, ls="--", lw=0.8)
    ax.set(xlim=(0, 32), ylim=(-0.10, 1.65), xlabel="Time $t$", ylabel="State",
           title="(c) Decoupled zombie manifesture norm")
    ax.legend(frameon=False, loc="center right", fontsize=6.5)

    # (d) Exact manifesture hysteresis S-curve F = -F_M(m)
    ax = axes[1, 1]
    # Split into contiguous stable/unstable segments
    # Regions: (-inf, -m_plus) stable, (-m_plus, -m_minus) unstable, (-m_minus, m_minus) stable,
    #          (m_minus, m_plus) unstable, (m_plus, inf) stable
    segs = [
        (m_grid <= -th["m_plus"], True),
        ((m_grid > -th["m_plus"]) & (m_grid < -th["m_minus"]), False),
        ((m_grid >= -th["m_minus"]) & (m_grid <= th["m_minus"]), True),
        ((m_grid > th["m_minus"]) & (m_grid < th["m_plus"]), False),
        (m_grid >= th["m_plus"], True),
    ]
    labeled_s, labeled_u = False, False
    for mask, is_stab in segs:
        if is_stab:
            ax.plot(F_curve[mask], m_grid[mask], color=INK, lw=1.65,
                    label="Stable branch" if not labeled_s else None)
            labeled_s = True
        else:
            ax.plot(F_curve[mask], m_grid[mask], color=ROSE, lw=1.2, ls="--",
                    label="Unstable branch" if not labeled_u else None)
            labeled_u = True
    ax.axvspan(th["F_diss"], th["F_cryst"], color=AMBERPALE, alpha=0.55, zorder=0, label="Hysteresis window")
    ax.scatter([0.0], [th["m_s"]], s=36, color=ROSE, edgecolor=INK, zorder=6)
    ax.scatter([th["F_cryst"]], [th["m_minus"]], s=30, facecolor="white", edgecolor=INK, zorder=6)
    ax.scatter([th["F_diss"]], [th["m_plus"]], s=30, facecolor="white", edgecolor=INK, zorder=6)
    ax.annotate(r"Zombie $(0, m_s)$", xy=(0.0, th["m_s"]), xytext=(0.14, 1.15),
                fontsize=6.9, color=ROSE, arrowprops={"arrowstyle": "->", "color": ROSE, "lw": 0.7})
    ax.annotate(r"$F_{\mathrm{cryst}}$", xy=(th["F_cryst"], th["m_minus"]),
                xytext=(0.45, 0.30), fontsize=7.0, color=INK,
                arrowprops={"arrowstyle": "->", "color": INK, "lw": 0.7})
    ax.annotate(r"$F_{\mathrm{diss}}$", xy=(th["F_diss"], th["m_plus"]),
                xytext=(-0.86, 0.56), fontsize=7.0, color=INK,
                arrowprops={"arrowstyle": "->", "color": INK, "lw": 0.7})
    ax.set(xlim=(-0.95, 0.95), ylim=(-1.72, 1.72),
           xlabel=r"Total upward forcing $F=\gamma_{R\to M}\widehat{\Pi}(\rho)+h_M$",
           ylabel=r"Equilibrium manifesture $m^*$",
           title="(d) Saddle-node thresholds & hysteresis")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.88,
              loc="lower left", bbox_to_anchor=(0.01, 0.14), fontsize=6.2)

    fig.savefig(figdir / "fig_separated_regimes.pdf")
    plt.close(fig)

    return {
        "thresholds": th,
        "G_crit": G_crit,
        "tacit_terminal": [float(sol_tacit.y[0, -1]), float(sol_tacit.y[1, -1])],
        "bottom_up_terminal": [r_bu_eq, m_bu_eq],
        "dead_letter_terminal": [r_dl, m_dl],
        "dead_letter_downward_forcing": g_mr_dl * m_dl,
        "capture_terminal": [r_cap, m_cap],
        "capture_downward_forcing": g_mr_cap * m_cap,
        "zombie_terminal": [float(y_z[0, -1]), float(y_z[1, -1])],
        "zombie_error_from_ms": abs(float(y_z[1, -1]) - th["m_s"]),
    }


# =====================================================================
# Suite 4: Theorem 6 — Non-Gradient Oscillatory Contestation (Hopf Cycle)
# =====================================================================
def verify_theorem6(figdir: Path) -> dict:
    # Antagonistic coupling: gamma_RM = +gamma > 0, gamma_MR = -beta < 0
    tau_r, tau_m = 1.0, 1.0
    kappa_m, c_m, b_m = 0.8, 0.0, 0.25
    b_r = 1.0
    gamma, beta = 2.0, 1.5
    mu_H = (tau_r / tau_m) * kappa_m  # 0.8
    assert beta * gamma > (tau_r / tau_m) * kappa_m**2
    omega0 = math.sqrt((beta * gamma - mu_H * kappa_m) / (tau_r * tau_m))
    ell1 = (3.0 * beta / (2.0 * omega0 * tau_r)) * ((c_m * gamma) / (tau_m**2) - (b_r * beta) / (tau_r**2))
    assert ell1 < 0.0  # strictly supercritical!

    def hopf_rhs(_t, x, mu_r_val):
        r, m = x
        return [
            (mu_r_val * r - b_r * r**3 - beta * m) / tau_r,
            (-kappa_m * m + c_m * m**3 - b_m * m**5 + gamma * r) / tau_m,
        ]

    # Subcritical damped spiral (mu_r = 0.55 < 0.8)
    t_eval = np.linspace(0.0, 45.0, 2251)
    sol_sub = solve_ivp(hopf_rhs, (0.0, 45.0), [0.45, 0.0], args=(0.55,),
                        t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL)
    assert float(np.linalg.norm(sol_sub.y[:, -1])) < 1e-2

    # Supercritical contestation limit cycle (mu_r = 1.35 > 0.8):
    # Check global Poincare-Bendixson unique-equilibrium condition!
    mu_sup = 1.35
    m_max = (2.0 * mu_sup**1.5) / (3.0 * beta * math.sqrt(3.0 * b_r))
    unique_eq_rhs = (mu_sup / beta) * (kappa_m + b_m * m_max**4)
    assert gamma > unique_eq_rhs  # Guarantees (0,0) is the UNIQUE global equilibrium!

    # Start from two very different initial conditions (inside & outside cycle) -> converge to SAME limit cycle
    sol_in = solve_ivp(hopf_rhs, (0.0, 120.0), [0.05, 0.0], args=(mu_sup,),
                       t_eval=np.linspace(0.0, 120.0, 6001), method="DOP853", rtol=RTOL, atol=ATOL)
    sol_out = solve_ivp(hopf_rhs, (0.0, 120.0), [1.8, 1.2], args=(mu_sup,),
                        t_eval=np.linspace(0.0, 120.0, 6001), method="DOP853", rtol=RTOL, atol=ATOL)
    amp_in = float(np.max(np.abs(sol_in.y[0, -1000:])))
    amp_out = float(np.max(np.abs(sol_out.y[0, -1000:])))
    assert abs(amp_in - amp_out) < 1e-4 and amp_in > 0.5

    # Estimate limit-cycle period from upward zero crossings of r
    r_tail = sol_in.y[0, -1500:]
    t_tail = sol_in.t[-1500:]
    crossings = []
    for i in range(len(r_tail) - 1):
        if r_tail[i] <= 0.0 < r_tail[i + 1]:
            frac = -r_tail[i] / (r_tail[i + 1] - r_tail[i])
            crossings.append(t_tail[i] + frac * (t_tail[i + 1] - t_tail[i]))
    period = float(np.mean(np.diff(crossings)))

    # Amplitude sweep vs mu_r around Hopf threshold mu_H = 0.8
    mu_vals = np.linspace(0.4, 1.5, 23)
    amps = []
    for mv in mu_vals:
        s = solve_ivp(hopf_rhs, (0.0, 140.0), [0.25, 0.1], args=(float(mv),),
                      t_eval=np.linspace(100.0, 140.0, 801), method="DOP853", rtol=1e-9, atol=1e-11)
        amps.append(float(np.max(np.abs(s.y[0]))))

    # --- Plot Figure 4 (Hopf Contestation Limit Cycle) ---
    fig, axes = plt.subplots(1, 2, figsize=(6.3, 2.75), constrained_layout=True)

    # Panel (a): Phase portrait showing inner & outer convergence to unique limit cycle
    ax = axes[0]
    ax.plot(sol_sub.y[0], sol_sub.y[1], color=MUTED, lw=1.0, ls=":", label=r"Damped ($\mu_r=0.55 < \mu_r^{\mathrm{H}}$)")
    ax.plot(sol_in.y[0, :1500], sol_in.y[1, :1500], color=SLATE, lw=0.95, alpha=0.8, label=r"Inner spiral ($\mu_r=1.35$)")
    ax.plot(sol_out.y[0, :800], sol_out.y[1, :800], color=AMBER, lw=0.95, alpha=0.8, label=r"Outer spiral ($\mu_r=1.35$)")
    ax.plot(sol_in.y[0, -400:], sol_in.y[1, -400:], color=ROSE, lw=2.0, label="Stable contestation cycle")
    ax.scatter([0.0], [0.0], s=32, facecolor="white", edgecolor=INK, linewidth=1.2, zorder=6)
    ax.set(xlim=(-1.35, 1.55), ylim=(-2.05, 1.65),
           xlabel="Relational mode $r$", ylabel="Manifesture state $m$",
           title="(a) Non-gradient contestation limit cycle")
    ax.legend(frameon=False, loc="lower right", fontsize=6.4)

    # Panel (b): Time series of r(t) and m(t) + inset/secondary Hopf amplitude
    ax = axes[1]
    t_show = sol_in.t[3000:4600] - sol_in.t[3000]
    ax.plot(t_show, sol_in.y[0, 3000:4600], color=LICHEN, lw=1.55, label=r"Relational mode $r(t)$")
    ax.plot(t_show, sol_in.y[1, 3000:4600], color=ROSE, lw=1.55, ls="--", label=r"Manifesture state $m(t)$")
    ax.axhline(0.0, color=MUTED, lw=0.6, ls=":")
    ax.set(xlim=(0.0, 26.0), ylim=(-1.55, 1.55),
           xlabel="Dimensionless time (offset)", ylabel="Oscillatory state",
           title=rf"(b) Phase-lagged cycling ($T\approx {period:.2f}$)")
    ax.legend(frameon=False, loc="upper right", fontsize=6.9)

    fig.savefig(figdir / "fig_hopf_contestation.pdf")
    plt.close(fig)

    return {
        "mu_H": mu_H,
        "omega0": omega0,
        "first_lyapunov_ell1": ell1,
        "global_unique_eq_lhs_gamma": gamma,
        "global_unique_eq_rhs_bound": unique_eq_rhs,
        "subcritical_terminal_norm": float(np.linalg.norm(sol_sub.y[:, -1])),
        "limit_cycle_amp_from_inside": amp_in,
        "limit_cycle_amp_from_outside": amp_out,
        "limit_cycle_period": period,
        "hopf_sweep_mu": mu_vals.tolist(),
        "hopf_sweep_amp": amps,
    }


# =====================================================================
# Suite 5: Theorems 7 & 8 — Dynamic Kernel Rotation (Horizon Shift) and
#          Interpretive Capture (Echo-Chamber Blindness vs Breakthrough)
# =====================================================================
def verify_theorems7_8(figdir: Path) -> dict:
    kappa_m, c_m, b_m = 0.60, 2.20, 1.00
    th = manifesture_thresholds(kappa_m, c_m, b_m)
    tau_m, tau_alpha = 1.0, 4.0

    # --- Theorem 7: Horizon-Shift Initial Manifesture (constant tacit rho* = (1, 0)) ---
    r_star = 1.0
    g_rm = 0.40
    lam_R = 1.0
    theta0 = math.pi / 2.0 - 0.12  # initially almost orthogonal to rho*
    assert g_rm * r_star * math.cos(theta0) < th["F_cryst"] < g_rm * r_star
    theta_cryst = math.acos(th["F_cryst"] / (g_rm * r_star))
    t_hor_exact = (tau_alpha / (lam_R * r_star**2)) * math.log(math.tan(theta0) / math.tan(theta_cryst))

    def horizon_rhs(_t, x):
        m, theta = x
        return [
            (f_man(m, kappa_m, c_m, b_m) + g_rm * r_star * math.cos(theta)) / tau_m,
            (-0.5 * lam_R * (r_star**2) * math.sin(2.0 * theta)) / tau_alpha,
        ]

    t_h = np.linspace(0.0, 25.0, 1251)
    sol_h = solve_ivp(horizon_rhs, (0.0, 25.0), [0.0, theta0],
                      t_eval=t_h, method="DOP853", rtol=RTOL, atol=ATOL)
    # Check exact closed-form tan(theta(t)) formula!
    theta_exact = np.arctan(math.tan(theta0) * np.exp(-(lam_R * r_star**2 / tau_alpha) * t_h))
    theta_formula_err = float(np.max(np.abs(sol_h.y[1] - theta_exact)))
    assert theta_formula_err < 1e-9
    assert float(sol_h.y[0, -1]) > th["m_s"]

    # --- Theorem 8: Interpretive Capture vs. Attuned Breakthrough ---
    # Legacy zombie norm m(0) = m_s > 0 anchored at theta_M = 0;
    # Emerging orthogonal counter-normative relational state rho_new = (0, -r_new)
    r_new = 1.0
    g_rm_cap = 0.75  # > |F_diss| = -F_diss (~0.464) so breakthrough dissolves zombie!
    assert g_rm_cap * r_new > -th["F_diss"]
    # Unique positive root m_eq of F_M(m) + g_rm_cap * r_new = 0
    m_eq = brentq(lambda m: f_man(m, kappa_m, c_m, b_m) + g_rm_cap * r_new, th["m_s"], 3.0)

    def capture_rhs(_t, x, lam_r_val, lam_m_val):
        m, theta = x
        return [
            (f_man(m, kappa_m, c_m, b_m) - g_rm_cap * r_new * math.sin(theta)) / tau_m,
            (0.5 * (lam_r_val * r_new**2 - lam_m_val * m**2) * math.sin(2.0 * theta)) / tau_alpha,
        ]

    t_c = np.linspace(0.0, 55.0, 2751)
    eps_pert = 0.18

    # Case A: Echo-chamber capture (closed corpus / LLM-like weak lam_R): chi_cap > 1
    lam_R_blind, lam_M_blind = 0.80, 1.00
    chi_blind = (lam_M_blind * th["m_s"]**2) / (lam_R_blind * r_new**2)
    assert chi_blind > 1.0
    sol_blind = solve_ivp(capture_rhs, (0.0, 55.0), [th["m_s"], eps_pert],
                          args=(lam_R_blind, lam_M_blind), t_eval=t_c, method="DOP853", rtol=RTOL, atol=ATOL)
    assert abs(float(sol_blind.y[0, -1]) - th["m_s"]) < 1e-6
    assert abs(float(sol_blind.y[1, -1])) < 1e-5  # re-blinded to theta -> 0!

    # Case B: Relationally attuned breakthrough: lam_R * r_new^2 > lam_M * m_eq^2
    lam_R_open, lam_M_open = 3.20, 1.00
    chi_open_ms = (lam_M_open * th["m_s"]**2) / (lam_R_open * r_new**2)
    chi_open_meq = (lam_M_open * m_eq**2) / (lam_R_open * r_new**2)
    assert chi_open_meq < 1.0 and chi_open_ms < 1.0
    sol_open = solve_ivp(capture_rhs, (0.0, 55.0), [th["m_s"], eps_pert],
                         args=(lam_R_open, lam_M_open), t_eval=t_c, method="DOP853", rtol=RTOL, atol=ATOL)
    assert abs(float(sol_open.y[0, -1]) + m_eq) < 1e-6
    assert abs(float(sol_open.y[1, -1]) - math.pi / 2.0) < 1e-4
    # Verify invariant rectangle [-m_eq, m_s] x (0, pi/2)
    assert float(np.min(sol_open.y[0])) >= -m_eq - 1e-7
    assert float(np.max(sol_open.y[0])) <= th["m_s"] + 1e-7

    # --- Plot Figure 5 (Horizon-Shift Initial Manifesture & Interpretive Capture) ---
    fig, axes = plt.subplots(1, 2, figsize=(6.35, 2.85), constrained_layout=True)

    # Panel (a): Theorem 7 — Horizon shift with constant rho*
    ax = axes[0]
    vis_h = r_star * np.cos(sol_h.y[1])
    ax.plot(t_h, np.full_like(t_h, r_star), color=LICHEN, ls=":", lw=1.3, label=r"Constant tacit norm $r^*\equiv 1$")
    ax.plot(t_h, vis_h, color=SLATE, ls="--", lw=1.45, label=r"Projection $\widehat{\Pi}(\rho^*;\theta)=r^*\cos\theta$")
    ax.plot(t_h, sol_h.y[0], color=ROSE, lw=1.75, label=r"Manifesture norm $m(t)$")
    ax.axvline(t_hor_exact, color=AMBER, ls="-.", lw=1.0, label=rf"Horizon crossing $t_{{\mathrm{{hor}}}}={t_hor_exact:.2f}$")
    ax.axhline(th["F_cryst"] / g_rm, color=AMBER, ls=":", lw=0.85, alpha=0.7)
    ax.set(xlim=(0.0, 22.0), ylim=(-0.06, 1.65),
           xlabel="Dimensionless time $t$", ylabel="State / projection",
           title="(a) Horizon-shift onset (constant $R$)")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.88,
              loc="lower right", fontsize=6.2)

    # Panel (b): Theorem 8 — Echo-chamber capture vs. zombie dissolution
    ax = axes[1]
    ax.plot(t_c, sol_blind.y[0], color=ROSE, lw=1.65, label=rf"Captured $m$ ($\chi_{{\mathrm{{cap}}}}={chi_blind:.2f}>1$)")
    ax.plot(t_c, np.cos(sol_blind.y[1]), color=ROSE, ls="--", lw=1.25, label=r"Captured kernel blindness $\cos\theta$")
    ax.plot(t_c, sol_open.y[0], color=LICHEN, lw=1.65, label=rf"Attuned $m$ ($\chi_{{\mathrm{{cap}}}}={chi_open_ms:.2f}<1$)")
    ax.plot(t_c, np.cos(sol_open.y[1]), color=SLATE, ls="--", lw=1.25, label=r"Attuned kernel blindness $\cos\theta$")
    ax.axhline(0.0, color=MUTED, lw=0.6, ls=":")
    ax.set(xlim=(0.0, 26.0), ylim=(-1.78, 1.68),
           xlabel="Dimensionless time $t$", ylabel="Manifesture $m$ / blindness",
           title="(b) Interpretive capture vs. breakthrough")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.88,
              loc="center right", bbox_to_anchor=(1.0, 0.34), fontsize=6.1)

    fig.savefig(figdir / "fig_operator_dynamics.pdf")
    plt.close(fig)

    return {
        "horizon_theta0": theta0,
        "horizon_theta_cryst": theta_cryst,
        "horizon_t_hor_exact": t_hor_exact,
        "horizon_theta_formula_max_error": theta_formula_err,
        "horizon_terminal_m": float(sol_h.y[0, -1]),
        "capture_m_eq": m_eq,
        "capture_chi_blind": chi_blind,
        "capture_blind_terminal": [float(sol_blind.y[0, -1]), float(sol_blind.y[1, -1])],
        "capture_chi_open_ms": chi_open_ms,
        "capture_chi_open_meq": chi_open_meq,
        "capture_open_terminal": [float(sol_open.y[0, -1]), float(sol_open.y[1, -1])],
    }


# =====================================================================
# Suite 6: Proposition 9 — Hidden-Mode Observational Equivalence &
#          Directional Passive-Filter Recognition Gate
# =====================================================================
def verify_proposition9(figdir: Path) -> dict:
    mu_r, b_r = 1.0, 1.0
    kappa_m, c_m, b_m = 0.60, 2.20, 1.00
    g_rm, g_mr = 0.35, 0.15
    tau_r, tau_m = 1.5, 1.0
    role_lags = np.array([0.6, 1.8, 4.0])
    theta_gate = 0.85
    dwell = 3.0
    quorum = 2

    def full_frozen_rhs(_t, x, lam_q):
        r1, r2, m, y1, y2, y3 = x
        return [
            (f_rel(r1, mu_r, b_r) + g_mr * m) / tau_r,
            (-lam_q * r2) / tau_r,
            (f_man(m, kappa_m, c_m, b_m) + g_rm * r1) / tau_m,
            (m - y1) / role_lags[0],
            (m - y2) / role_lags[1],
            (m - y3) / role_lags[2],
        ]

    t_eval = np.linspace(0.0, 28.0, 1401)
    sol_q1 = solve_ivp(full_frozen_rhs, (0.0, 28.0), [1.0, 0.90, 0.0, 0.0, 0.0, 0.0],
                       args=(0.25,), t_eval=t_eval, method="DOP853", max_step=0.05, rtol=1e-12, atol=1e-14)
    sol_q2 = solve_ivp(full_frozen_rhs, (0.0, 28.0), [1.0, -0.75, 0.0, 0.0, 0.0, 0.0],
                       args=(2.40,), t_eval=t_eval, method="DOP853", max_step=0.05, rtol=1e-12, atol=1e-14)

    max_m_diff = float(np.max(np.abs(sol_q1.y[2] - sol_q2.y[2])))
    max_y_diff = float(np.max(np.abs(sol_q1.y[3:] - sol_q2.y[3:])))
    max_hidden_diff = float(np.max(np.abs(sol_q1.y[1] - sol_q2.y[1])))
    assert max_m_diff < 1e-9 and max_y_diff < 1e-9 and max_hidden_diff > 1.5

    # Directional recognition gate on sol_q1
    m_trace = sol_q1.y[2]
    y_traces = sol_q1.y[3:].T
    count = np.sum(y_traces >= theta_gate, axis=1)
    raw = (m_trace >= theta_gate) & (count >= quorum)
    sustained = dwell_gate(t_eval, raw, dwell=dwell)
    t_direct = first_true_time(t_eval, m_trace >= theta_gate)
    t_raw = first_true_time(t_eval, raw)
    t_rec = first_true_time(t_eval, sustained)
    assert t_direct is not None and t_raw is not None and t_rec is not None
    assert t_rec >= t_direct + dwell - 1e-6

    # Transient false certification in non-retentive regime (c_m = 0, kappa_m = 0.16, large initial m=1.85)
    def transient_rhs(_t, x):
        m, y1, y2, y3 = x
        return [
            (-0.16 * m - 0.005 * m**5) / 1.0,
            (m - y1) / role_lags[0],
            (m - y2) / role_lags[1],
            (m - y3) / role_lags[2],
        ]

    sol_tr = solve_ivp(transient_rhs, (0.0, 28.0), [1.85, 1.5, 1.5, 1.5],
                       t_eval=t_eval, method="DOP853", rtol=RTOL, atol=ATOL)
    tr_raw = (sol_tr.y[0] >= theta_gate) & (np.sum(sol_tr.y[1:].T >= theta_gate, axis=1) >= quorum)
    tr_sust = dwell_gate(t_eval, tr_raw, dwell=dwell)
    t_tr_rec = first_true_time(t_eval, tr_sust)
    assert t_tr_rec is not None and float(sol_tr.y[0, -1]) < 0.05

    # --- Plot Figure 6 (Observational Equivalence & Recognition Gate) ---
    fig, axes = plt.subplots(1, 2, figsize=(6.35, 2.75), constrained_layout=True)

    # Panel (a): Identical m(t) & quorum recognition despite opposite hidden modes
    ax = axes[0]
    ax.plot(t_eval, sol_q1.y[2], color=INK, lw=1.75, label=r"Public $m(t)$ (both trajectories)")
    ax.plot(t_eval, sol_q1.y[3], color=SLATE, lw=1.1, ls="--", label=r"Role 1 ($\rho_1=0.6$)")
    ax.plot(t_eval, sol_q1.y[4], color=AMBER, lw=1.1, ls="-.", label=r"Role 2 ($\rho_2=1.8$, quorum)")
    ax.plot(t_eval, sol_q1.y[5], color=VIOLET, lw=1.1, ls=":", label=r"Role 3 ($\rho_3=4.0$)")
    ax.axhline(theta_gate, color=MUTED, lw=0.75, ls=":")
    ax.axvspan(t_rec, 28.0, color=LICHENPALE, alpha=0.85, zorder=0, label=rf"Certified ($t_+^*={t_rec:.2f}$)")
    ax.axvline(t_direct, color=ROSE, lw=0.8, ls=":")
    ax.axvline(t_rec, color=LICHEN, lw=0.9, ls="--")
    ax.set(xlim=(0.0, 22.0), ylim=(-0.05, 1.65),
           xlabel="Dimensionless time $t$", ylabel="Manifesture / filter trace",
           title="(a) Identical public traces & lagged gate")
    ax.legend(frameon=False, loc="lower right", fontsize=6.2)

    # Panel (b): Hidden kernel modes diverging dramatically + transient certification contrast
    ax = axes[1]
    ax.plot(t_eval, sol_q1.y[1], color=LICHEN, lw=1.6, label=r"Hidden $r_2(t)$: $r_2(0)=+0.90, \lambda_q=0.25$")
    ax.plot(t_eval, sol_q2.y[1], color=ROSE, lw=1.6, ls="--", label=r"Hidden $r_2(t)$: $r_2(0)=-0.75, \lambda_q=2.40$")
    ax.plot(t_eval, sol_tr.y[0], color=AMBER, lw=1.35, ls="-.", label=r"Decaying transient $m_{\mathrm{tr}}(t)\to 0$")
    ax.axhline(0.0, color=MUTED, lw=0.6, ls=":")
    ax.set(xlim=(0.0, 22.0), ylim=(-0.85, 1.92),
           xlabel="Dimensionless time $t$", ylabel=r"Hidden mode $r_2$ / transient $m$",
           title="(b) Hidden kernel divergence & transient")
    ax.legend(frameon=False, loc="upper right", fontsize=6.2)

    fig.savefig(figdir / "fig_equivalence_gate.pdf")
    plt.close(fig)

    return {
        "max_public_m_difference": max_m_diff,
        "max_filter_y_difference": max_y_diff,
        "max_hidden_r2_difference": max_hidden_diff,
        "t_direct": t_direct,
        "t_raw_quorum": t_raw,
        "t_certified": t_rec,
        "dwell_lag": t_rec - t_direct,
        "transient_certified_time": t_tr_rec,
        "transient_terminal_m": float(sol_tr.y[0, -1]),
    }


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    datadir = root / "data"
    figdir = root / "figures"
    datadir.mkdir(parents=True, exist_ok=True)
    figdir.mkdir(parents=True, exist_ok=True)

    configure_style()

    metrics = {
        "paper": "A Three-Register Operator Formalism for Initial Manifesture Norm Formation",
        "scope": "Dimensionless verification of Theorems 1, 3-8 and Propositions 2, 9, 10; no fitted empirical parameters.",
        "software": {
            "python": platform.python_version(),
            "numpy": np.__version__,
            "scipy": scipy.__version__,
            "matplotlib": matplotlib.__version__,
        },
        "theorem1_coformation": verify_theorem1(figdir),
        "algebraic_witnesses_prop2_thm3_prop10": verify_algebraic_witnesses(),
        "theorems4_5_separated_regimes": verify_theorems4_5(figdir),
        "theorem6_hopf_contestation": verify_theorem6(figdir),
        "theorems7_8_operator_dynamics": verify_theorems7_8(figdir),
        "proposition9_equivalence_gate": verify_proposition9(figdir),
        "all_checks_passed": True,
    }

    (datadir / "metrics.json").write_text(json.dumps(metrics, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({
        "all_checks_passed": metrics["all_checks_passed"],
        "thm1_seeded_err": metrics["theorem1_coformation"]["seeded_terminal_error"],
        "thm4_5_F_cryst": metrics["theorems4_5_separated_regimes"]["thresholds"]["F_cryst"],
        "thm4_5_F_diss": metrics["theorems4_5_separated_regimes"]["thresholds"]["F_diss"],
        "thm4_5_m_s": metrics["theorems4_5_separated_regimes"]["thresholds"]["m_s"],
        "thm4_5_G_crit": metrics["theorems4_5_separated_regimes"]["G_crit"],
        "thm6_hopf_ell1": metrics["theorem6_hopf_contestation"]["first_lyapunov_ell1"],
        "thm6_period": metrics["theorem6_hopf_contestation"]["limit_cycle_period"],
        "thm7_t_hor": metrics["theorems7_8_operator_dynamics"]["horizon_t_hor_exact"],
        "thm8_chi_blind": metrics["theorems7_8_operator_dynamics"]["capture_chi_blind"],
        "thm8_chi_open_meq": metrics["theorems7_8_operator_dynamics"]["capture_chi_open_meq"],
        "prop9_max_m_diff": metrics["proposition9_equivalence_gate"]["max_public_m_difference"],
        "prop9_t_certified": metrics["proposition9_equivalence_gate"]["t_certified"],
    }, indent=2))


if __name__ == "__main__":
    main()
