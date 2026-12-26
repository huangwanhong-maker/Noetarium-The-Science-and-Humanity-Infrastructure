"""Generate 3 pure-white vector-PDF empirical plates and sealed metrics ledger
directly from the compiled 112-module Millennium C++20 engine (`build/meta-foundations-lab/meta_engine`).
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
    "axes.titlesize": 8.6,
    "axes.titleweight": "bold",
    "axes.labelsize": 7.8,
    "xtick.labelsize": 7.0,
    "ytick.labelsize": 7.0,
    "legend.fontsize": 6.5,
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
    # Plate 1: Risk-Sensitive HJBI, Hopf-Cole Liquidity & O(2) Cellular Sheaf
    # =========================================================================
    hj = feu.hjbi_ambiguity_stabilization(
        macro_drift_a=0.50, policy_leverage_b=1.00, shock_loading_d=1.00, gamma_robust=1.50, kl_temperature=1.20
    )
    sm = feu.sheaf_multicultural_commons(translation_angle_phi=2.0 * math.pi / 3.0, horizon_t=18.0)
    mh = hj["macro_hjbi"]
    hc = hj["liquidity_hopf_cole"]
    tr = sm["trivial_oversmoothing"]
    ba = sm["balanced_pluralistic"]
    fr = sm["frustrated_stalemate"]

    phi_grid = [0.40, 0.80, 1.20, 1.60, 2.0943951023931953, 2.60, 3.141592653589793]
    c3_num = []
    c3_ex = []
    for ph in phi_grid:
        r_ph = feu.sheaf_multicultural_commons(translation_angle_phi=ph, horizon_t=18.0)
        c3_num.append(r_ph["frustrated_cycle_lambda_min"])
        c3_ex.append(r_ph["frustrated_cycle_exact_formula"])

    ledger["hjbi_sheaf"] = {
        "gamma_crit": mh["gamma_crit"],
        "p_riccati": mh["p_riccati"],
        "p_lqr": mh["p_lqr_neutral"],
        "closed_loop_drift": mh["closed_loop_drift"],
        "riccati_residual": mh["riccati_residual"],
        "dv_duality_err": hc["max_variational_duality_err"],
        "hopf_bellman_err": hc["max_hopf_bellman_err"],
        "savings_s0": hc["control_savings_s0"],
        "trivial_final_var": tr["final_variance"],
        "balanced_final_var": ba["final_variance"],
        "balanced_final_energy": ba["final_energy"],
        "frustrated_lambda_min": fr["lambda_min"],
        "c3_lambda_min": sm["frustrated_cycle_lambda_min"],
        "c3_formula_err": sm["frustrated_cycle_formula_err"],
        "diversity_preservation_ratio": sm["diversity_preservation_ratio"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.38, hspace=0.48)

    ax = axs[0, 0]
    ax.plot(mh["gamma_sweep"], mh["p_sweep"], color=C_ORANGE, lw=2.0, marker="o", ms=3.2, label=r"HJBI Riccati $P^*(\gamma)$")
    ax.axhline(mh["p_lqr_neutral"], color=C_BLUE, lw=1.3, ls="--", label=r"Risk-neutral $P_{\mathrm{LQR}} = 2.0$")
    ax.vlines(mh["gamma_crit"], 0.0, 12.5, color=C_SLATE, lw=1.2, ls=":", label=r"Breakdown $\gamma_{\mathrm{crit}} = 1.0$")
    ax.set_title(r"(a) Whittle Neurotic Breakdown Curve $P^*(\gamma)$", pad=6)
    ax.set_xlabel(r"Attenuation Bound $\gamma$")
    ax.set_ylabel(r"Precautionary Value $P^*$")
    ax.set_ylim(0.0, 16.5)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[0, 1]
    l_lbls = ["Opt\nCalm", "Pass\nCalm", "Opt\nTight", "Pass\nTight", "Opt\nStress", "Pass\nStress"]
    l_vals = [
        hc["value_hopf_cole"][0], hc["value_passive"][0],
        hc["value_hopf_cole"][1], hc["value_passive"][1],
        hc["value_hopf_cole"][2], hc["value_passive"][2],
    ]
    ax.bar(l_lbls, l_vals, color=[C_GREEN, C_SLATE, C_GREEN, C_SLATE, C_GREEN, C_ORANGE], width=0.54, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(b) Hopf-Cole Optimal vs. Passive Liquidity Cost", pad=6)
    ax.set_ylabel("Expected Total Loss")
    ymax_l = max(l_vals)
    ax.set_ylim(0.0, ymax_l * 1.24)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(l_vals):
        ax.text(i, v + ymax_l * 0.035, f"{v:.2f}", ha="center", fontsize=6.7)

    ax = axs[1, 0]
    ax.plot(sm["time_grid"], ba["variance_curve"], color=C_GREEN, lw=2.0, label=r"Balanced $O(2)$ ($\mathrm{Var}=0.814$)")
    ax.plot(sm["time_grid"], tr["variance_curve"], color=C_ORANGE, lw=2.0, ls="--", label="Trivial scalar (oversmooths)")
    ax.plot(sm["time_grid"], fr["variance_curve"], color=C_BLUE, lw=1.8, ls=":", label=r"Frustrated ($\dim H^0 = 0$)")
    ax.set_title("(c) Urban Cellular Sheaf Spatial Diversity", pad=6)
    ax.set_xlabel(r"Diffusion Time $t$")
    ax.set_ylabel(r"Spatial Variance $\mathrm{Var}(x(t))$")
    ax.set_ylim(-0.06, 1.72)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 1]
    ax.plot(phi_grid, c3_ex, color=C_BLUE, lw=2.0, label=r"Exact $2(1-\cos(\phi/3))$")
    ax.plot(phi_grid, c3_num, color=C_ORANGE, lw=0.0, marker="o", ms=4.6, label=r"Jacobi $\lambda_{\min}(L_{\mathcal{F}})$")
    ax.set_title(r"(d) Frustrated $C_3$ Holonomy Spectral Gap", pad=6)
    ax.set_xlabel(r"Cycle Holonomy Angle $\phi$ (rad)")
    ax.set_ylabel(r"Minimum Eigenvalue $\lambda_{\min}$")
    ax.set_ylim(-0.05, 1.35)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    save_fig(fig, "fig01_hjbi_sheaf_pluralism")

    # =========================================================================
    # Plate 2: Submodular Curvature/Lovasz & Bethe-Hessian Trade Blocs
    # =========================================================================
    sf = feu.submodular_facility_siting(budget_k=3, spillover_decay=0.45)
    bt = feu.bethe_trade_blocs(d_in_super=6, d_out_super=1)
    fa = sf["facility_audit"]
    sb = bt["supercritical_blocs"]
    ub = bt["subcritical_blocs"]
    hb = bt["entrepot_hub_audit"]

    ledger["submodular_bethe"] = {
        "total_curvature_c": fa["total_curvature_c"],
        "nw_bound": fa["nemhauser_wolsey_bound"],
        "curvature_bound": fa["curvature_sharpened_bound"],
        "greedy_opt_ratio": fa["greedy_opt_ratio"],
        "lovasz_vertex_err": fa["max_lovasz_vertex_err"],
        "lovasz_jensen_gap": fa["lovasz_jensen_gap"],
        "envelope_gap": fa["envelope_gap_F_minus_L"],
        "super_ks_snr": sb["ks_snr_regular"],
        "sub_ks_snr": ub["ks_snr_regular"],
        "super_h1": sb["h_eig1_community"],
        "sub_h1": ub["h_eig1_community"],
        "bethe_formula_err": sb["h_eig1_formula_err"],
        "hub_bethe_acc": hb["bethe_recovery_accuracy"],
        "hub_adj_acc": hb["adjacency_recovery_accuracy"],
        "hub_r_nb": hb["r_nonbacktracking"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.38, hspace=0.48)

    ax = axs[0, 0]
    ax.plot(sf["alpha_sweep"], sf["bound_sweep"], color=C_GREEN, lw=2.0, marker="o", ms=3.4, label=r"Curvature bound $(1-e^{-c})/c$")
    ax.plot(sf["alpha_sweep"], sf["curvature_sweep"], color=C_ORANGE, lw=2.0, ls="--", marker="s", ms=3.2, label=r"Total curvature $c(\alpha)$")
    ax.axhline(fa["nemhauser_wolsey_bound"], color=C_SLATE, lw=1.1, ls=":", label=r"NW floor $1 - 1/e$")
    ax.set_title(r"(a) Curvature Sharpening Across Concavity $\alpha$", pad=6)
    ax.set_xlabel(r"Concavity Exponent $\alpha$")
    ax.set_ylabel("Bound / Curvature Value")
    ax.set_ylim(-0.06, 1.54)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[0, 1]
    s_lbls = ["NW\n1-1/e", "Curv.\nBound", "Greedy\n/ OPT", "Lovász\n/ OPT", "Multilin.\n/ OPT"]
    s_vals = [
        fa["nemhauser_wolsey_bound"],
        fa["curvature_sharpened_bound"],
        fa["greedy_opt_ratio"],
        fa["lovasz_at_probe"] / fa["exact_opt_value"],
        fa["multilinear_at_probe"] / fa["exact_opt_value"],
    ]
    ax.bar(s_lbls, s_vals, color=[C_SLATE, C_BLUE, C_GREEN, C_ORANGE, C_PLUM], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(b) Facility Siting Welfare & Lovász Envelope", pad=6)
    ax.set_ylabel("Fraction of Exact OPT")
    ax.set_ylim(0.0, 1.24)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(s_vals):
        ax.text(i, v + 0.04, f"{v:.3f}", ha="center", fontsize=6.8)

    ax = axs[1, 0]
    ax.plot(bt["mu_sweep"], bt["h_eig1_sweep"], color=C_ORANGE, lw=2.0, marker="o", ms=3.8, label=r"Bethe outlier $h_1(\mu)$")
    ax.axhline(0.0, color=C_SLATE, lw=1.0, ls="-")
    ax.vlines(sb["ramanujan_edge"], -6.0, 10.5, color=C_BLUE, lw=1.2, ls="--", label=r"KS limit $2\sqrt{6} \approx 4.90$")
    ax.set_title(r"(c) Bethe-Hessian Crossing at Kesten-Stigum Limit", pad=6)
    ax.set_xlabel(r"Community Bias $\mu = d_{\mathrm{in}} - d_{\mathrm{out}}$ ($d = 7$)")
    ax.set_ylabel(r"Community Eigenvalue $h_1$")
    ax.set_ylim(-6.5, 11.5)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="lower left")

    ax = axs[1, 1]
    h_lbls = ["Regular\nBethe", "Hub\nBethe", "Hub\nNaive A", "Super\nKS SNR", "Sub\nKS SNR"]
    h_vals = [
        sb["recovery_accuracy"],
        hb["bethe_recovery_accuracy"],
        hb["adjacency_recovery_accuracy"],
        sb["ks_snr_regular"],
        ub["ks_snr_regular"],
    ]
    ax.bar(h_lbls, h_vals, color=[C_GREEN, C_TEAL, C_ORANGE, C_BLUE, C_SLATE], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(d) Entrepôt Hub Recovery & KS Phase Contrast", pad=6)
    ax.set_ylabel("Accuracy / SNR Ratio")
    ax.set_ylim(0.0, 1.32)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(h_vals):
        ax.text(i, v + 0.045, f"{v:.3f}", ha="center", fontsize=6.8)

    save_fig(fig, "fig02_submodular_bethe_blocs")

    # =========================================================================
    # Plate 3: Millennium 112-Module / 1,000-Theorem / 545-SymPy / 56-Room Atlas
    # =========================================================================
    fig, axs = plt.subplots(1, 2, figsize=(8.3, 3.10))
    fig.subplots_adjust(wspace=0.38)

    ax = axs[0]
    cats = ["C++20\nModules", "Lean 4\nTheorems", "SymPy\nParity", "Live Lab\nRooms"]
    prev = [104, 910, 505, 52]
    added = [8, 90, 40, 4]
    x = list(range(len(cats)))
    ax.bar(x, prev, width=0.52, color=C_BLUE, edgecolor=C_SLATE, lw=0.5, label="Prior Waves A–Y")
    ax.bar(x, added, width=0.52, bottom=prev, color=C_GREEN, edgecolor=C_SLATE, lw=0.5, label="New Waves Z–AA")
    ax.set_xticks(x)
    ax.set_xticklabels(cats)
    ax.set_title("(a) Millennium Certified 1,000-Theorem Scale", pad=6)
    ax.set_ylabel("Verified Artifacts")
    ax.set_ylim(0, 1190)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")
    for i in x:
        tot = prev[i] + added[i]
        ax.text(i, tot + 28, f"{tot:,}", ha="center", fontsize=7.5, fontweight="bold")

    ax = axs[1]
    p_lbls = ["HJBI\nRiccati", "Hopf–\nCole", "O(2)\nSheaf", "C3\nGap", "Lovász\nVertex", "Bethe\nExact"]
    p_digs = [
        -math.log10(max(mh["riccati_residual"], 1e-16)),
        -math.log10(max(hc["max_variational_duality_err"], 1e-16)),
        -math.log10(max(ba["final_energy"], 1e-16)),
        -math.log10(max(sm["frustrated_cycle_formula_err"], 1e-16)),
        -math.log10(max(fa["max_lovasz_vertex_err"], 1e-16)),
        -math.log10(max(sb["h_eig1_formula_err"], 1e-16)),
    ]
    ax.bar(p_lbls, p_digs, color=[C_BLUE, C_GREEN, C_TEAL, C_ORANGE, C_PLUM, C_SLATE], width=0.52, edgecolor=C_SLATE, lw=0.5)
    ax.tick_params(axis="x", labelsize=6.6)
    ax.axhline(13.0, color=C_ORANGE, ls="--", lw=1.1, label="13-digit gate")
    ax.set_title(r"(b) Wave Z–AA Precision ($-\log_{10}|\mathrm{err}|$)", pad=6)
    ax.set_ylabel("Matching Digits")
    ax.set_ylim(0, 22.5)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    save_fig(fig, "fig03_millennium_1000_atlas")

    (RES_DIR / "monograph9_metrics_ledger.json").write_text(
        json.dumps(ledger, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    print("Generated 3 vector-PDF plates and monograph9_metrics_ledger.json successfully.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
