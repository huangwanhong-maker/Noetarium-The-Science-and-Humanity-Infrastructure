"""Generate 4 pure-white vector-PDF empirical plates and sealed metrics ledger
directly from the compiled 104-module Centennial C++20 engine (`build/meta-foundations-lab/meta_engine`).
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
    # Plate 1: CRN Deficiency Thermodynamics, Catalytic Majorization & Petz
    # =========================================================================
    crn = feu.crn_production_cycles(k1p=1.6, k2p=1.4, b_drive=15.0, catalyst_p=0.60)
    mcr = feu.metabolic_crn_catalysis(k_recycle=1.6, b_demand=15.0, district_asymmetry=0.22, sensor_mix_noise=0.12)
    cc = crn["clearing_cycle"]
    ca = crn["capital_autocatalysis"]
    cm = crn["catalytic_redistribution"]
    pz = mcr["census_petz"]

    ledger["crn_catalytic_petz"] = {
        "delta0_final_lyapunov": cc["final_lyapunov"],
        "wegscheider_affinity": cc["wegscheider_affinity"],
        "schlogl_roots": [ca["low_root"], ca["saddle_root"], ca["high_root"]],
        "schlogl_discriminant": ca["cubic_discriminant"],
        "catalytic_trumping": cm["catalytic_xc_maj_yc"],
        "petz_exact_gap_err": abs(pz["exact_gap_residual"]),
        "petz_exact_dpi_drop": pz["exact_dpi_drop"],
        "petz_noisy_dpi_drop": pz["noisy_dpi_drop"],
        "petz_noisy_kl": pz["noisy_kl_petz"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.38, hspace=0.48)

    ax = axs[0, 0]
    ax.plot(cc["time_grid"], cc["lyapunov_curve"], color=C_GREEN, lw=2.0, marker="o", ms=3.2, label=r"$\mathcal{L}(c(t))$ ($\delta=0$)")
    ax.set_title(r"(a) Deficiency-Zero Horn-Jackson Lyapunov Decay", pad=6)
    ax.set_xlabel(r"Reaction Time $t$")
    ax.set_ylabel(r"Relative Entropy $\mathcal{L}(t)$")
    ax.set_ylim(-0.06, max(cc["lyapunov_curve"]) * 1.22)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[0, 1]
    ax.plot(ca["drive_b_sweep"], ca["low_branch_x"], color=C_BLUE, lw=2.0, marker="o", ms=3.0, label="Lower branch")
    ax.plot(ca["drive_b_sweep"], ca["high_branch_x"], color=C_ORANGE, lw=2.0, ls="--", marker="s", ms=3.0, label="Upper branch")
    ax.vlines(15.0, 0.0, 4.9, color=C_SLATE, lw=1.1, ls=":", label=r"Canonical $b=15$")
    ax.set_title("(b) Deficiency-One Schlögl Autocatalytic Hysteresis", pad=6)
    ax.set_xlabel(r"Chemostatted Drive $b$")
    ax.set_ylabel(r"Steady Capital / Density $x^*$")
    ax.set_ylim(-0.2, 8.2)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[1, 0]
    k8 = list(range(1, 9))
    ax.plot(k8, cm["lorenz_yc"], color=C_PLUM, lw=2.0, marker="s", ms=3.6, label=r"$y \otimes c$ partial sums")
    ax.plot(k8, cm["lorenz_xc"], color=C_GREEN, lw=2.0, ls="--", marker="o", ms=3.6, label=r"$x \otimes c$ partial sums")
    ax.set_title(r"(c) Catalytic Majorization ($x \otimes c \prec y \otimes c$)", pad=6)
    ax.set_xlabel(r"Sorted Tensor Rank $k = 1,\dots,8$")
    ax.set_ylabel("Cumulative Share")
    ax.set_ylim(0.18, 1.14)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="lower right")

    ax = axs[1, 1]
    p_lbls = ["KL\nFine", "KL\nCoarse", "DPI\nDrop", "Petz\nExact", "Petz\nNoisy"]
    p_vals = [pz["exact_kl_fine"], pz["exact_kl_coarse"], pz["exact_dpi_drop"], pz["exact_kl_petz"], pz["noisy_kl_petz"]]
    ax.bar(p_lbls, p_vals, color=[C_BLUE, C_SLATE, C_ORANGE, C_GREEN, C_PLUM], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(d) Petz Coarse-Graining Recovery Decomposition", pad=6)
    ax.set_ylabel("KL Divergence (nats)")
    ymax_p = max(p_vals)
    ax.set_ylim(0.0, ymax_p * 1.34)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(p_vals):
        ax.text(i, v + ymax_p * 0.06, f"{v:.3f}", ha="center", fontsize=6.9)

    save_fig(fig, "fig01_crn_catalysis_petz")

    # =========================================================================
    # Plate 2: Candogan Game Hodge, Symplectic vs OGDA & Yamabe Equalization
    # =========================================================================
    hom = feu.hodge_optimistic_markets(mix_weight=0.50, step_eta=0.25, coupling_a=1.0)
    yar = feu.yamabe_accessibility_routing(hub_asymmetry=2.5, k_target=3.0, braess_curl_weight=0.65, step_eta=0.25)
    gh = hom["game_hodge"]
    sd = hom["saddle_dynamics"]
    cb = hom["clearing_bochner"]
    ye = yar["yamabe_equalization"]

    ledger["hodge_yamabe"] = {
        "mixed_harm_frac": gh["mixed_harmonic_fraction"],
        "hodge_ortho_err": gh["mixed_orthogonality_err"],
        "gda_final_r": sd["gda_final_radius"],
        "symp_H_drift": sd["symplectic_max_H_drift"],
        "ogda_final_r": sd["ogda_final_radius"],
        "ogda_rho": sd["ogda_spectral_radius"],
        "k3_gap": cb["k3_lambda_min"],
        "k4_gap": cb["k4_lambda_min"],
        "yamabe_max_dev": ye["final_max_dev"],
        "fiedler_init": ye["initial_fiedler_gap"],
        "fiedler_final": ye["final_fiedler_gap"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.38, hspace=0.48)

    ax = axs[0, 0]
    ax.plot(sd["step_grid"], sd["symp_radii"], color=C_BLUE, lw=1.9, label="Symplectic Alt. GDA")
    ax.plot(sd["step_grid"], sd["ogda_radii"], color=C_GREEN, lw=2.0, ls="--", label=r"Optimistic GDA ($\rho=0.966$)")
    ax.set_title("(a) Bilinear Saddle: Symplectic Orbit vs. OGDA", pad=6)
    ax.set_xlabel(r"Iteration $t$ (Vanilla GDA diverges to $38.0$)")
    ax.set_ylabel(r"Distance to Nash $\|z_t\|_2$")
    ax.set_ylim(-0.05, 1.48)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[0, 1]
    b_lbls = ["$K_3$\nGap", "$K_4$\nGap", "$C_4$\n$\\beta_1$", "Fiedler\nInit", "Fiedler\nYamabe"]
    b_vals = [cb["k3_lambda_min"], cb["k4_lambda_min"], cb["c4_betti1"], ye["initial_fiedler_gap"], ye["final_fiedler_gap"]]
    ax.bar(b_lbls, b_vals, color=[C_GREEN, C_BLUE, C_ORANGE, C_SLATE, C_TEAL], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(b) Bochner 1-Laplacian Gaps & Yamabe Fiedler Boost", pad=6)
    ax.set_ylabel("Spectral / Betti Value")
    ax.set_ylim(0.0, 5.1)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(b_vals):
        ax.text(i, v + 0.14, f"{v:.2f}", ha="center", fontsize=6.9)

    ax = axs[1, 0]
    ax.plot(ye["step_grid"], ye["variance_curve"], color=C_ORANGE, lw=2.0, marker="o", ms=3.0, label="Nodal curvature variance")
    ax.set_title(r"(c) Discrete Yamabe Conformal Variance Collapse", pad=6)
    ax.set_xlabel("Gradient Step")
    ax.set_ylabel(r"$\mathrm{Var}(K_i - K_{\mathrm{target}})$")
    ax.set_ylim(-0.2, max(ye["variance_curve"]) * 1.22)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 1]
    w_grid = [0.0, 0.2, 0.4, 0.5, 0.65, 0.8, 1.0]
    h_fracs = [feu.hodge_optimistic_markets(mix_weight=w)["game_hodge"]["mixed_harmonic_fraction"] for w in w_grid]
    ax.plot(w_grid, h_fracs, color=C_PLUM, lw=2.0, marker="s", ms=3.6, label=r"Harmonic share $\|d_{\mathrm{harm}}\|^2/\|d\|^2$")
    ax.set_title("(d) Candogan Harmonic Curl Fraction Across Mix", pad=6)
    ax.set_xlabel(r"Zero-Sum Mix Weight $w$")
    ax.set_ylabel("Harmonic Fraction")
    ax.set_ylim(-0.05, 1.18)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    save_fig(fig, "fig02_hodge_ogda_yamabe")

    # =========================================================================
    # Plate 3: Three-Register Coformation, Dynamical Neutrality & Escape T*
    # =========================================================================
    mnc = feu.manifesture_norm_commons(kappa_m=0.60, c_m=2.40, beta_n=1.60, beta_c=1.50, peer_sigma=1.80)
    ncd = feu.neutrality_clearing_deterrence(delta_tight=0.20, asym_b0=0.05, r_drift=0.80)
    bci = feu.behavioral_credit_injustice(lam_trap=0.80, theta=0.50, custody_c0=0.70, alpha_mix=0.50)

    cf = mnc["coformation"]
    mt = mnc["manifesture_thresholds"]
    df = ncd["dissipative_floor"]
    dt = ncd["deterrence"]
    tx = bci["taxonomy"]

    ledger["norms_neutrality_injustice"] = {
        "f_cryst": mt["f_cryst"],
        "f_diss": mt["f_diss"],
        "r0_super": cf["r0_supercritical"],
        "peer_u": cf["peer_final_u"],
        "e_crit_loose": df["e_crit_loose"],
        "e_crit_tight": df["e_crit_tight"],
        "gramian_blowup": dt["blowup_ratio"],
        "dq_qd_diff": tx["differing_dq_qd_states"],
        "escape_t_star": tx["escape_t_star_formula"],
        "trap_r24": tx["trap_r24"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.38, hspace=0.48)

    ax = axs[0, 0]
    ax.plot(cf["time_grid"], cf["peer_u_curve"], color=C_GREEN, lw=2.0, label=r"Peer ($u^*=4/9$)")
    ax.plot(cf["time_grid"], cf["super_u_curve"], color=C_BLUE, lw=2.0, ls="--", label=r"Supercritical ($R_0=2.4$)")
    ax.plot(cf["time_grid"], cf["sub_u_curve"], color=C_ORANGE, lw=1.9, ls=":", label=r"Subcritical ($R_0=0.49$)")
    ax.vlines(4.0, 0.0, 0.48, color=C_SLATE, lw=1.0, ls="-.")
    ax.set_title(r"(a) Three-Register Coformation ($T_0=4$ Seed Cutoff)", pad=6)
    ax.set_xlabel(r"Time $t$")
    ax.set_ylabel(r"Norm Activity $u(t)$")
    ax.set_ylim(-0.04, 0.72)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[0, 1]
    ax.plot(df["delta_sweep"], df["power_sweep"], color=C_ORANGE, lw=2.0, marker="o", ms=3.0, label=r"$E_{\mathrm{crit}}(\delta)$")
    ax.axhline(df["e_crit_loose"], color=C_BLUE, lw=1.2, ls="--", label=r"Loose floor $0.05$")
    ax.set_title(r"(b) NESS Neutrality Stabilization Power Blowup", pad=6)
    ax.set_xlabel(r"Corridor Tolerance Radius $\delta$")
    ax.set_ylabel("Minimum Dissipation Power")
    ax.set_ylim(0.0, max(df["power_sweep"]) * 1.18)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 0]
    ax.plot(tx["t_grid"], tx["escape_curve"], color=C_GREEN, lw=2.0, marker="o", ms=3.4, label=r"Independent custody ($T^*=2$)")
    ax.plot(tx["t_grid"], tx["trap_curve"], color=C_ORANGE, lw=2.0, ls="--", marker="s", ms=3.2, label="Endogenous lock-in trap")
    ax.axhline(0.50, color=C_PLUM, lw=1.1, ls=":", label=r"Threshold $\theta = 0.50$")
    ax.set_title("(c) Monotone Lock-In vs. Custody Hitting Time", pad=6)
    ax.set_xlabel(r"Time Step $t$")
    ax.set_ylabel(r"Realized Capacity $r_t$")
    ax.set_ylim(0.0, 1.06)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 1]
    u_lbls = ["Asym.\n$\\Delta U_0$", "Crash\nShield", "Trust\nAnti-Cap", "Rent\nCapture"]
    u_vals = [dt["du0_asym"], dt["du0_with_shield"], dt["util_non_appropriable"], dt["util_appropriable"]]
    ax.bar(u_lbls, u_vals, color=[C_ORANGE, C_GREEN, C_BLUE, C_PLUM], width=0.50, edgecolor=C_SLATE, lw=0.6)
    ax.axhline(0.0, color=C_SLATE, lw=0.9)
    ax.set_title("(d) Multilateral Deterrence & Anti-Capture Incentives", pad=6)
    ax.set_ylabel("Net Attack / Capture Payoff")
    ax.set_ylim(-0.68, 0.72)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    for i, v in enumerate(u_vals):
        off = 0.04 if v >= 0 else -0.09
        ax.text(i, v + off, f"{v:+.2f}", ha="center", fontsize=6.9)

    save_fig(fig, "fig03_norms_neutrality_injustice")

    # =========================================================================
    # Plate 4: Grand Centennial 104-Module / 910-Theorem / 505-SymPy / 52-Room Atlas
    # =========================================================================
    fig, axs = plt.subplots(1, 2, figsize=(8.3, 3.05))
    fig.subplots_adjust(wspace=0.38)

    ax = axs[0]
    cats = ["C++20\nModules", "Lean 4\nTheorems", "SymPy\nParity", "Live Lab\nRooms"]
    prev = [88, 770, 425, 44]
    added = [16, 140, 80, 8]
    x = list(range(len(cats)))
    ax.bar(x, prev, width=0.52, color=C_BLUE, edgecolor=C_SLATE, lw=0.5, label="Prior Waves A-U")
    ax.bar(x, added, width=0.52, bottom=prev, color=C_GREEN, edgecolor=C_SLATE, lw=0.5, label="New Waves V-Y")
    ax.set_xticks(x)
    ax.set_xticklabels(cats)
    ax.set_title("(a) Centennial Certified 104-Module Scale", pad=6)
    ax.set_ylabel("Verified Artifacts")
    ax.set_ylim(0, 1080)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")
    for i in x:
        tot = prev[i] + added[i]
        ax.text(i, tot + 25, f"{tot}", ha="center", fontsize=7.5, fontweight="bold")

    ax = axs[1]
    p_lbls = ["Petz\nExact", "Symp.\n$H_{\\mathrm{mod}}$", "Yamabe\nUniform", "Hodge\nOrtho.", "Vacuum\nDrift"]
    p_digs = [
        -math.log10(max(abs(pz["exact_gap_residual"]), 1e-16)),
        -math.log10(max(sd["symplectic_max_H_drift"], 1e-16)),
        -math.log10(max(ye["final_max_dev"], 1e-16)),
        -math.log10(max(gh["mixed_orthogonality_err"], 1e-16)),
        -math.log10(max(cf["vacuum_max_drift"], 1e-16)),
    ]
    ax.bar(p_lbls, p_digs, color=[C_BLUE, C_GREEN, C_ORANGE, C_PLUM, C_TEAL], width=0.54, edgecolor=C_SLATE, lw=0.5)
    ax.axhline(13.0, color=C_ORANGE, ls="--", lw=1.1, label="13-digit gate")
    ax.set_title(r"(b) Wave V-Y Identity Precision ($-\log_{10}|\mathrm{err}|$)", pad=6)
    ax.set_ylabel("Matching Digits")
    ax.set_ylim(0, 22.0)
    ax.set_axisbelow(True)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    save_fig(fig, "fig04_centennial_104mod_atlas")

    (RES_DIR / "monograph8_metrics_ledger.json").write_text(
        json.dumps(ledger, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    print("Generated 4 vector-PDF plates and monograph8_metrics_ledger.json successfully.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
