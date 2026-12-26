"""Generate 3 pure-white vector-PDF empirical plates and sealed metrics ledger
directly from the compiled 136-module Frontier C++20 engine (`build/meta-foundations-lab/meta_engine`).
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

EXP_DIR = Path(__file__).resolve().parents[1]
REPO_ROOT = EXP_DIR.parents[2]
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science import foundational_econ_urban as feu  # noqa: E402

FIG_DIR = EXP_DIR / "figures"
RES_DIR = EXP_DIR / "results"
FIG_DIR.mkdir(parents=True, exist_ok=True)
RES_DIR.mkdir(parents=True, exist_ok=True)

plt.rcParams.update({
    "figure.facecolor": "white",
    "axes.facecolor": "white",
    "axes.edgecolor": "#334155",
    "axes.linewidth": 0.8,
    "grid.color": "#e2e8f0",
    "grid.linewidth": 0.6,
    "axes.titlesize": 8.4,
    "axes.titleweight": "bold",
    "axes.labelsize": 7.8,
    "xtick.labelsize": 6.8,
    "ytick.labelsize": 7.0,
    "legend.fontsize": 6.4,
    "font.family": "DejaVu Serif",
    "pdf.fonttype": 42,
})

C_BLUE = "#1d4ed8"
C_ORANGE = "#c2410c"
C_GREEN = "#15803d"
C_PLUM = "#7e22ce"
C_TEAL = "#0f766e"
C_SLATE = "#475569"


def save_fig(fig: plt.Figure, stem: str) -> None:
    fig.savefig(FIG_DIR / f"{stem}.pdf", bbox_inches="tight")
    plt.close(fig)


def main() -> int:
    ledger: dict = {}

    # =========================================================================
    # Plate 1: Financial Second Law & Hyperbolic Intercity Geometry (H^2 vs R^2)
    # =========================================================================
    fi = feu.financial_second_law_impact(decay_rho=0.60, risk_aversion_lam=4.0, volatility_sigma=0.50)
    hy = feu.hyperbolic_intercity_hierarchy(shell_step_r=2.40, mobius_shift=0.35)
    sl = fi["second_law"]
    lq = fi["liquidation"]
    gm = hy["geometry"]

    ledger["impact_hyperbolic"] = {
        "exp_round_trip_work": sl["round_trip_exp_work"],
        "perm_round_trip_work": sl["round_trip_perm_work"],
        "bochner_min_eig": sl["bochner_min_eigenvalue"],
        "non_pd_min_eig": sl["non_pd_kernel_min_eig"],
        "bad_round_trip_work": sl["manipulation_round_trip_work"],
        "ac_kappa": lq["urgency_kappa"],
        "ac_opt_cost": lq["optimal_cost"],
        "ac_twap_cost": lq["twap_cost"],
        "ac_savings": lq["optimal_savings"],
        "ac_el_err": lq["euler_lagrange_err"],
        "polar_poincare_err": gm["polar_vs_poincare_err"],
        "mobius_err": gm["mobius_isometry_err"],
        "triangle_angle_sum": gm["triangle_angle_sum"],
        "gauss_bonnet_area": gm["gauss_bonnet_area"],
        "h2_distortion": gm["tree_embedding_distortion_h2"],
        "e2_distortion": gm["tree_embedding_distortion_e2"],
        "distortion_ratio": gm["distortion_improvement_ratio"],
        "distortion_saved_pct": hy["distortion_reduction_pct"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.38, hspace=0.48)

    ax = axs[0, 0]
    ax.plot(lq["t_grid"], lq["optimal_inventory"], color=C_GREEN, lw=2.0, marker="o", ms=3.2, label=r"Almgren–Chriss $\sinh$ Optimal")
    ax.plot(lq["t_grid"], lq["twap_inventory"], color=C_ORANGE, lw=2.0, ls="--", marker="s", ms=3.0, label="Linear TWAP Schedule")
    ax.set_title("(a) Optimal Execution vs. Linear TWAP", pad=6)
    ax.set_xlabel(r"Execution Time $t \in [0, 1]$")
    ax.set_ylabel("Remaining Inventory $x(t)$")
    ax.set_ylim(-0.4, 13.8)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[0, 1]
    ax.plot(sl["rho_sweep"], sl["dissipated_work_sweep"], color=C_BLUE, lw=2.0, marker="o", ms=3.2, label=r"Bochner Exp. Work $W_{\mathrm{diss}}(\rho)$")
    ax.axhline(0.0, color=C_SLATE, lw=1.0, ls=":")
    ax.axhline(sl["manipulation_round_trip_work"], color=C_ORANGE, lw=1.6, ls="--", label=r"Non-PD Arbitrage ($W = -1.25$)")
    ax.set_title("(b) Financial Second Law vs. Manipulation", pad=6)
    ax.set_xlabel(r"Propagator Decay Rate $\rho$")
    ax.set_ylabel("Round-Trip Execution Work")
    ax.set_ylim(-1.65, 3.65)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[1, 0]
    ax.plot(gm["radius_sweep"], gm["h2_distortion_sweep"], color=C_GREEN, lw=2.0, marker="o", ms=3.2, label=r"Sarkar $\mathbb{H}^2$ Tree Distortion")
    ax.axhline(1.0, color=C_SLATE, lw=1.1, ls=":", label="Ideal Isometry Limit ($1.0$)")
    ax.set_title(r"(c) Hyperbolic $\mathbb{H}^2$ Urban Tree Distortion", pad=6)
    ax.set_xlabel(r"Hyperbolic Shell Scale $r$")
    ax.set_ylabel("Metric Distortion Ratio")
    ax.set_ylim(0.88, max(gm["h2_distortion_sweep"]) * 1.24)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 1]
    g_lbls = [r"$\mathbb{H}^2$" + "\nDist.", r"$\mathbb{R}^2$" + "\nDist.", "Gain\nRatio", "Tri.\nSum", "GB\nArea"]
    g_vals = [gm["tree_embedding_distortion_h2"], gm["tree_embedding_distortion_e2"], gm["distortion_improvement_ratio"], gm["triangle_angle_sum"], gm["gauss_bonnet_area"]]
    ax.bar(g_lbls, g_vals, color=[C_GREEN, C_ORANGE, C_BLUE, C_SLATE, C_PLUM], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title(r"(d) $\mathbb{H}^2$ vs. $\mathbb{R}^2$ Crowding & Curvature", pad=6)
    ax.set_ylabel("Geometric Value")
    ax.set_ylim(0.0, 4.35)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(g_vals):
        ax.text(i, v + 0.12, f"{v:.2f}", ha="center", fontsize=6.7)

    save_fig(fig, "fig01_impact_hyperbolic")

    # =========================================================================
    # Plate 2: BoP Spectral Stability, Hypergraph Laplacian & Rochet Zoning
    # =========================================================================
    bh = feu.bop_hypergraph_systemic_risk(bop_coupling=0.75, bridge_weight=0.40)
    mz = feu.multidimensional_zoning_mechanisms(twist_alpha=0.75)
    bo = bh["bop_imbalances"]
    hg = bh["syndicate_hypergraph"]
    rz = mz["rochet_zoning"]

    ledger["hypergraph_rochet"] = {
        "bop_rho": bo["spectral_radius"],
        "bop_margin": bo["stability_margin"],
        "bop_siri": bo["neumann_amplification"],
        "bop_inv_err": bo["neumann_series_err"],
        "bop_consol_rho": bo["consolidated_radius"],
        "hg_lam0": hg["lambda_0"],
        "hg_lam2": hg["fiedler_lambda2"],
        "hg_conductance": hg["cheeger_conductance"],
        "rochet_eff_cyc": rz["eff_min_cycle"],
        "rochet_eff_regret": rz["eff_max_ic_regret"],
        "rochet_twist_cyc": rz["twist_min_cycle"],
        "rochet_twist_regret": rz["twist_max_ic_regret"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.38, hspace=0.48)

    ax = axs[0, 0]
    ax.plot(bo["alpha_sweep"], bo["siri_sweep"], color=C_ORANGE, lw=2.0, marker="o", ms=3.2, label=r"Neumann SIRI $(1 - \rho)^{-1}$")
    ax.vlines(0.75, 0.0, 4.0, color=C_BLUE, lw=1.2, ls=":", label=r"Canonical $\rho=0.75$ ($\mathrm{SIRI}=4$)")
    ax.set_title("(a) BoP Critical Slowing Down Across $\\rho$", pad=6)
    ax.set_xlabel(r"Spectral Radius $\rho(A)$")
    ax.set_ylabel("Systemic Amplification SIRI")
    ax.set_ylim(0.0, max(bo["siri_sweep"]) * 1.24)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[0, 1]
    ax.plot(hg["w_bridge_sweep"], hg["fiedler_sweep"], color=C_GREEN, lw=2.0, marker="s", ms=3.2, label=r"Hypergraph Fiedler $\lambda_2(L_{\mathcal{H}})$")
    ax.vlines(0.40, 0.0, hg["fiedler_lambda2"], color=C_BLUE, lw=1.2, ls=":", label=r"Canonical $w_{\mathrm{br}}=0.40$ ($\lambda_2=0.095$)")
    ax.set_title("(b) Syndication Hypergraph Fiedler Gap", pad=6)
    ax.set_xlabel(r"Cross-Bloc Bridge Weight $w_{\mathrm{br}}$")
    ax.set_ylabel(r"Algebraic Connectivity $\lambda_2$")
    ax.set_ylim(0.0, max(hg["fiedler_sweep"]) * 1.38)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[1, 0]
    ax.plot(rz["twist_sweep"], rz["min_cycle_sweep"], color=C_ORANGE, lw=2.0, marker="o", ms=3.2, label=r"Min Simple Cycle Weight $C_{\min}(\alpha)$")
    ax.axhline(0.0, color=C_SLATE, lw=1.0, ls=":")
    ax.vlines(0.50, -9.8, 3.8, color=C_BLUE, lw=1.2, ls="--", label=r"Rochet Transition $\alpha = 0.50$")
    ax.set_title(r"(c) Rochet Implementability Transition", pad=6)
    ax.set_xlabel(r"Zoning Twist Parameter $\alpha$")
    ax.set_ylabel("Min Directed Cycle Weight")
    ax.set_ylim(-9.8, 10.5)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 1]
    r_lbls = ["Eff.\nCycle", "Pay\n$p_1$", "Util\n$u_1$", "Util\n$u_2$", "$|C_{\\mathrm{tw}}|$"]
    r_vals = [rz["eff_min_cycle"], rz["eff_payments"][1], rz["eff_utilities"][1], rz["eff_utilities"][2], abs(rz["twist_min_cycle"])]
    ax.bar(r_lbls, r_vals, color=[C_GREEN, C_BLUE, C_TEAL, C_PLUM, C_ORANGE], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(d) Tropical DSIC Payments & Utilities", pad=6)
    ax.set_ylabel("Mechanism Value")
    ax.set_ylim(0.0, 9.8)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(r_vals):
        ax.text(i, v + 0.28, f"{v:.1f}", ha="center", fontsize=6.7)

    save_fig(fig, "fig02_hypergraph_rochet")

    # =========================================================================
    # Plate 3: 136-Module / 1,210-Theorem / 665-SymPy / 68-Room Frontier Atlas
    # =========================================================================
    fig, axs = plt.subplots(1, 2, figsize=(8.3, 3.10))
    fig.subplots_adjust(wspace=0.38)

    ax = axs[0]
    cats = ["C++20\nModules", "Lean 4\nTheorems", "SymPy\nParity", "Live Lab\nRooms"]
    prev = [128, 1140, 625, 64]
    added = [8, 70, 40, 4]
    x = list(range(len(cats)))
    ax.bar(x, prev, width=0.52, color=C_BLUE, edgecolor=C_SLATE, lw=0.5, label="Prior Waves A–AE")
    ax.bar(x, added, width=0.52, bottom=prev, color=C_GREEN, edgecolor=C_SLATE, lw=0.5, label="New Waves AF–AG")
    ax.set_xticks(x)
    ax.set_xticklabels(cats)
    ax.set_title("(a) 136-Module & 1,210-Theorem Scale", pad=6)
    ax.set_ylabel("Verified Artifacts")
    ax.set_ylim(0, 1460)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")
    for i in x:
        tot = prev[i] + added[i]
        ax.text(i, tot + 35, f"{tot:,}", ha="center", fontsize=7.5, fontweight="bold")

    ax = axs[1]
    p_lbls = ["Perm\nLoop", "E-L\nODE", "Mobius\nIso.", "Neum.\nInv.", "Hyper\nLam0", "Rochet\nIC"]
    p_digs = [
        -math.log10(max(abs(sl["round_trip_perm_work"]), 1e-16)),
        -math.log10(max(abs(lq["euler_lagrange_err"]), 1e-16)),
        -math.log10(max(abs(gm["mobius_isometry_err"]), 1e-16)),
        -math.log10(max(abs(bo["neumann_series_err"]), 1e-16)),
        -math.log10(max(abs(hg["lambda_0"]), 1e-16)),
        -math.log10(max(abs(rz["eff_max_ic_regret"]), 1e-16)),
    ]
    ax.bar(p_lbls, p_digs, color=[C_BLUE, C_GREEN, C_TEAL, C_ORANGE, C_PLUM, C_SLATE], width=0.52, edgecolor=C_SLATE, lw=0.5)
    ax.tick_params(axis="x", labelsize=6.6)
    ax.axhline(13.0, color=C_ORANGE, ls="--", lw=1.1, label="13-digit gate")
    ax.set_title(r"(b) Wave AF–AG Precision ($-\log_{10}|\mathrm{err}|$)", pad=6)
    ax.set_ylabel("Matching Digits")
    ax.set_ylim(0, 22.5)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    save_fig(fig, "fig03_frontier136_atlas")

    (RES_DIR / "monograph12_metrics_ledger.json").write_text(
        json.dumps(ledger, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    print("Generated 3 vector-PDF plates and monograph12_metrics_ledger.json successfully.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
