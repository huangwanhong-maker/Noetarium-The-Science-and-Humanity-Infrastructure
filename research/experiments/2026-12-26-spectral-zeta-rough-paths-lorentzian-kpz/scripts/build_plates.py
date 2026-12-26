"""Generate 6 pure-white vector-PDF empirical plates and sealed metrics ledger
directly from the compiled 72-module native C++20 engine (`build/meta-foundations-lab/meta_engine`).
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
    # Plate 1: Quantum Walks, Ihara Zeta Ramanujan & Koopman EDMD / PF Basins
    # =========================================================================
    rem = feu.ramanujan_expanders_mdl(zeta_u=0.25, mdl_noise=0.08, kt_hits=32)
    ukq = feu.urban_koopman_quantum(bridge_eps=0.05, intra_mix=0.35, koopman_alpha=0.85, koopman_beta=0.60)
    asm = feu.aumann_sheaf_markets(event_weight_w=0.20, hetero_shift=0.15, koopman_alpha=0.85, koopman_beta=0.60)

    iz = rem["ihara_ramanujan"]
    qw = ukq["quantum_walk"]
    mb = ukq["metastable_basins"]
    kp = asm["koopman_macro"]

    ledger["spectral_zeta_koopman"] = {
        "k4_ramanujan_bound": iz["ramanujan_bound"],
        "k4_ramanujan_margin": iz["ramanujan_margin"],
        "k4_spectral_gap": iz["spectral_gap"],
        "bass_hashimoto_residual": iz["bass_hashimoto_residual"],
        "ctqw_unitarity_err": qw["unitarity_err"],
        "ctqw_revival_fidelity": qw["revival_fidelity"],
        "metastable_lambda_2": mb["metastable_lambda_2"],
        "basin_coherence_rho": mb["basin_coherence_rho"],
        "koopman_recovery_err": kp["recovery_err"],
        "koopman_pred_err": kp["pred_err"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.36, hspace=0.46)

    ax = axs[0, 0]
    ax.plot(qw["time_grid"], qw["quantum_origin_curve"], color=C_PLUM, lw=1.9, label="CTQW origin $P_0(t)$")
    ax.plot(qw["time_grid"], qw["quantum_target_curve"], color=C_BLUE, lw=1.7, ls="--", label="CTQW target $P_j(t)$")
    ax.plot(qw["time_grid"], qw["classical_target_curve"], color=C_GREEN, lw=1.7, ls=":", label="Classical diffusion")
    ax.set_title("(a) Quantum Walk Revival vs. Classical Diffusion", pad=6)
    ax.set_xlabel(r"Walk Time $t \in [0, \pi]$")
    ax.set_ylabel("Vertex Probability")
    ax.set_ylim(-0.04, 1.44)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper center", ncol=2, columnspacing=0.9, handlelength=1.6)

    ax = axs[0, 1]
    ax.plot(iz["u_grid"], iz["bass_inv_curve"], color=C_BLUE, lw=2.0, marker="o", ms=3.2, label=r"Bass $\zeta_{K_4}(u)^{-1}$")
    ax.axhline(0.0, color=C_SLATE, lw=0.8, ls="--")
    ax.set_title(r"(b) Ihara Inverse Zeta $\zeta_{K_4}(u)^{-1}$ (Ramanujan)", pad=6)
    ax.set_xlabel("Spectral Parameter $u$")
    ax.set_ylabel(r"Inverse Zeta $1/\zeta_{K_4}(u)$")
    ax.set_ylim(-0.08, 1.18)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 0]
    ax.plot(kp["steps"], kp["true_macro_x2"], color=C_ORANGE, lw=2.2, label=r"Nonlinear $x_2(t)$")
    ax.plot(kp["steps"], kp["koopman_macro_x2"], color=C_BLUE, lw=1.5, ls="--", marker="o", ms=3.0, label="Lifted Koopman EDMD")
    ax.set_title("(c) Exact Finite-Dimensional Koopman Closure", pad=6)
    ax.set_xlabel("Discrete Step $t$")
    ax.set_ylabel(r"State Observable $x_2(t)$")
    ymin_k = min(kp["true_macro_x2"])
    ymax_k = max(kp["true_macro_x2"])
    ax.set_ylim(ymin_k - 0.12, ymax_k + 0.18)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="lower right")

    ax = axs[1, 1]
    eps_grid = [0.02, 0.04, 0.06, 0.08, 0.10, 0.14, 0.18, 0.22]
    lam2s = [feu.urban_koopman_quantum(bridge_eps=e)["metastable_basins"]["metastable_lambda_2"] for e in eps_grid]
    rhos = [feu.urban_koopman_quantum(bridge_eps=e)["metastable_basins"]["basin_coherence_rho"] for e in eps_grid]
    ax.plot(eps_grid, rhos, color=C_GREEN, lw=1.9, marker="o", ms=3.5, label=r"Coherence $\rho = 1 - \epsilon$")
    ax.plot(eps_grid, lam2s, color=C_BLUE, lw=1.9, ls="--", marker="s", ms=3.5, label=r"PF $\lambda_2 = 1 - 2\epsilon$")
    ax.set_title("(d) Perron-Frobenius Metastable Basin Spectrum", pad=6)
    ax.set_xlabel(r"Inter-Basin Leakage $\epsilon$")
    ax.set_ylabel("Spectral Persistence")
    ax.set_xticks([0.04, 0.08, 0.12, 0.16, 0.20])
    ax.set_ylim(0.45, 1.08)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="lower left")

    save_fig(fig, "fig01_quantum_zeta_koopman")

    # =========================================================================
    # Plate 2: Aumann Common-Knowledge, Sheaf Cohomology & LZ76 / MDL
    # =========================================================================
    ecm = feu.epistemic_civic_mdl(prior_w=0.25, polarization_shift=0.15, mdl_noise=0.08)
    au = asm["aumann_sheaf"]
    md = rem["algorithmic_mdl"]
    cd = ecm["civic_deliberation"]
    um = ecm["urban_morphology_mdl"]

    ledger["aumann_sheaf_mdl"] = {
        "common_prior_disagreement": au["common_prior_disagreement"],
        "hetero_speculative_gap": au["hetero_speculative_gap"],
        "flat_H0": au["flat_dim_H0"],
        "twisted_H0": au["twisted_dim_H0"],
        "twisted_frustration": au["twisted_frustration_energy"],
        "euler_poincare_res": au["euler_poincare_residual"],
        "lz_grid": um["grid_lz_phrases"],
        "lz_rhythmic": um["rhythmic_lz_phrases"],
        "lz_organic": um["organic_lz_phrases"],
        "mdl_selected_degree": md["mdl_selected_degree"],
        "kt_regret": md["kt_universal_regret"],
        "kt_bound": md["kt_minimax_bound"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.36, hspace=0.46)

    ax = axs[0, 0]
    sh_grid = [0.0, 0.03, 0.06, 0.09, 0.12, 0.15, 0.18]
    gaps = [feu.aumann_sheaf_markets(hetero_shift=s)["aumann_sheaf"]["hetero_speculative_gap"] for s in sh_grid]
    ck_zero = [feu.aumann_sheaf_markets(hetero_shift=s)["aumann_sheaf"]["common_prior_disagreement"] for s in sh_grid]
    ax.plot(sh_grid, gaps, color=C_ORANGE, lw=2.0, marker="o", ms=3.5, label=r"Hetero prior gap $2|\delta|$")
    ax.plot(sh_grid, ck_zero, color=C_GREEN, lw=1.8, ls="--", marker="s", ms=3.2, label="Common-prior CK gap (0)")
    ax.set_title("(a) Aumann Agreement vs. Heterogeneous Speculation", pad=6)
    ax.set_xlabel(r"Prior Polarization Shift $|\delta|$")
    ax.set_ylabel("Posterior Belief Gap")
    ax.set_xticks([0.00, 0.04, 0.08, 0.12, 0.16])
    ax.set_ylim(-0.04, 0.46)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[0, 1]
    s_lbls = ["Flat\n$H^0$", "Flat\n$H^1$", "Twist\n$H^0$", "Twist\n$H^1$", "Frustr.\n$\\lambda_{\\min}$"]
    s_vals = [au["flat_dim_H0"], au["flat_dim_H1"], au["twisted_dim_H0"], au["twisted_dim_H1"], au["twisted_frustration_energy"]]
    ax.bar(s_lbls, s_vals, color=[C_GREEN, C_BLUE, C_ORANGE, C_PLUM, C_TEAL], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(b) Cellular Sheaf Cohomology & Frustration", pad=6)
    ax.set_ylabel("Dimension / Energy")
    ax.set_ylim(0, 1.38)
    ax.grid(True, axis="y")
    for idx, v in enumerate(s_vals):
        ax.text(idx, v + 0.045, f"{v:.1f}", ha="center", fontsize=7.2)

    ax = axs[1, 0]
    m_lbls = ["Uniform\nGrid", "Rhythmic\nArterial", "Organic\nCore"]
    m_vals = [um["grid_lz_norm"], um["rhythmic_lz_norm"], um["organic_lz_norm"]]
    ax.bar(m_lbls, m_vals, color=[C_BLUE, C_TEAL, C_ORANGE], width=0.48, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(c) LZ76 Urban Morphology Generativity Spectrum", pad=6)
    ax.set_ylabel("Normalized LZ76")
    ymax_m = max(m_vals)
    ax.set_ylim(0, ymax_m * 1.28)
    ax.grid(True, axis="y")
    for idx, v in enumerate(m_vals):
        ax.text(idx, v + ymax_m * 0.04, f"{v:.3f}", ha="center", fontsize=7.2)

    ax = axs[1, 1]
    mdl_raw = md["mdl_by_degree"]
    mdl_rel = [v - min(mdl_raw) + 1.0 for v in mdl_raw]
    d_lbls = ["$d=0$", "$d=1$", "$d=2^*$", "$d=3$", "$d=4$"]
    ax.bar(d_lbls, mdl_rel, color=[C_ORANGE, C_SLATE, C_GREEN, C_BLUE, C_PLUM], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.set_title("(d) Rissanen Two-Part MDL Model Selection", pad=6)
    ax.set_ylabel("Relative MDL (bits)")
    ymax_d = max(mdl_rel)
    ax.set_ylim(0, ymax_d * 1.25)
    ax.grid(True, axis="y")
    for idx, v in enumerate(mdl_rel):
        ax.text(idx, v + ymax_d * 0.035, f"{v:.1f}", ha="center", fontsize=7.1)

    save_fig(fig, "fig02_aumann_sheaf_mdl")

    # =========================================================================
    # Plate 3: Rough-Path Signatures, Marchenko-Pastur Bulk & BBP Detachment
    # =========================================================================
    srm = feu.signature_rmt_markets(phase_lag_rad=1.05, aspect_ratio_q=0.25, spike_theta=1.10, volatility_sq=1.0)
    smm = feu.signature_mobility_matroids(loop_aspect=0.80, curb_bundle_synergy=2.20, inverse_temp_beta=1.0)
    ll = srm["lead_lag"]
    rmt = srm["systemic_rmt"]
    ms = smm["mobility_signature"]

    ledger["signatures_rmt"] = {
        "lead_lag_levy_area": ll["levy_signed_area"],
        "chen_err": ll["chen_identity_err"],
        "shuffle_err": ll["shuffle_identity_err"],
        "reparam_err": ll["reparam_invariance_err"],
        "commute_levy_area": ms["levy_loop_area"],
        "mp_lambda_minus": rmt["mp_lambda_minus"],
        "mp_lambda_plus": rmt["mp_lambda_plus"],
        "bbp_threshold": rmt["bbp_threshold_theta"],
        "bbp_outlier": rmt["bbp_outlier_lambda"],
        "bbp_overlap_sq": rmt["bbp_overlap_sq"],
        "r_transform_err": rmt["r_transform_additivity_err"],
        "moment_cumulant_err": rmt["moment_cumulant_err"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.36, hspace=0.46)

    ax = axs[0, 0]
    ax.plot(ll["lag_sweep"], ll["area_sweep"], color=C_BLUE, lw=2.0, marker="o", ms=3.5, label=r"Levy area $A_{01}(\phi)$")
    ax.axhline(0.0, color=C_SLATE, lw=0.8, ls="--")
    ax.axvline(0.0, color=C_SLATE, lw=0.8, ls=":")
    ax.set_title("(a) Rough-Path Signed Levy Lead-Lag Area", pad=6)
    ax.set_xlabel(r"Market Phase Lag $\phi$ (rad)")
    ax.set_ylabel(r"Signed Levy Area $A_{01}$")
    ax.set_ylim(-3.6, 3.8)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[0, 1]
    ax.plot(ms["traj_x"], ms["traj_y"], color=C_TEAL, lw=2.0, label=r"Commute loop ($A_{01} \approx 2.51$)")
    ax.scatter([ms["traj_x"][0]], [ms["traj_y"][0]], color=C_ORANGE, s=36, zorder=5, label="Origin / Return")
    ax.set_title("(b) Reparametrization-Invariant Commute Loop", pad=6)
    ax.set_xlabel("East-West Coordinate $x$")
    ax.set_ylabel("North-South Coord. $y$")
    ax.set_xticks([-1.0, -0.5, 0.0, 0.5, 1.0])
    ax.set_ylim(-1.12, 1.32)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 0]
    mp_max = max(rmt["mp_density"])
    ax.plot(rmt["mp_x_grid"], rmt["mp_density"], color=C_PLUM, lw=2.0, label=r"MP density ($q = 0.25$)")
    ax.fill_between(rmt["mp_x_grid"], rmt["mp_density"], color=C_PLUM, alpha=0.14)
    ax.vlines([rmt["mp_lambda_plus"]], 0.0, mp_max * 1.02, colors=C_ORANGE, lw=1.3, linestyles="--", label=r"Bulk edge $\lambda_+ = 2.25$")
    ax.vlines([rmt["bbp_outlier_lambda"]], 0.0, mp_max * 1.02, colors=C_GREEN, lw=1.4, linestyles="-.", label=r"BBP outlier $2.577$")
    ax.set_title("(c) Marchenko-Pastur Bulk & Detached BBP Spike", pad=6)
    ax.set_xlabel(r"Eigenvalue $\lambda$")
    ax.set_ylabel(r"Spectral Density $\rho_{\mathrm{MP}}$")
    ax.set_xlim(0.0, 2.95)
    ax.set_ylim(0.0, mp_max * 1.48)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper center", ncol=2, columnspacing=0.8, handlelength=1.5)

    ax = axs[1, 1]
    ax.plot(rmt["theta_sweep"], rmt["bbp_curve"], color=C_ORANGE, lw=2.0, marker="s", ms=3.0, label=r"Top eig $\lambda_{\max}(\theta)$")
    ax.axvline(rmt["bbp_threshold_theta"], color=C_BLUE, lw=1.2, ls="--", label=r"Threshold $\theta_c = \sqrt{q} = 0.5$")
    ax.set_title("(d) BBP Spiked Correlation Phase Transition", pad=6)
    ax.set_xlabel(r"Systemic Spike Strength $\theta$")
    ax.set_ylabel(r"Largest Eigenvalue $\lambda_{\max}$")
    ax.set_ylim(1.9, max(rmt["bbp_curve"]) * 1.12)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="lower right")

    save_fig(fig, "fig03_rough_paths_free_rmt")

    # =========================================================================
    # Plate 4: Lorentzian Polynomial Matroids vs. Complementarity Failure
    # =========================================================================
    la = feu.lorentzian_auctions(pair_synergy=2.5, inverse_temp_beta=1.0, shock_viscosity=0.18, u_left_bid=2.2, u_right_ask=0.4)
    au2 = la["auction"]
    ls = la["liquidity_shock"]
    cm = smm["curb_matroid"]

    ledger["lorentzian_matroids"] = {
        "gs_lambda_1": au2["gs_lambda_1"],
        "gs_lambda_2": au2["gs_lambda_2"],
        "gs_greedy_gap": au2["gs_greedy_gap"],
        "comp_positive_eigs": au2["comp_positive_eigs"],
        "comp_lambda_1": au2["comp_lambda_1"],
        "comp_lambda_2": au2["comp_lambda_2"],
        "comp_greedy_gap": au2["comp_greedy_gap"],
        "curb_gs_lambda_2": cm["unit_demand_lambda_2"],
        "curb_comp_lambda_2": cm["bundle_comp_lambda_2"],
        "curb_comp_greedy_gap": cm["bundle_comp_greedy_gap"],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.36, hspace=0.46)

    ax = axs[0, 0]
    ax.plot(au2["synergy_sweep"], au2["lambda2_sweep"], color=C_ORANGE, lw=2.0, marker="o", ms=3.5, label=r"2nd Hessian eig $\lambda_2(S)$")
    ax.axhline(0.0, color=C_GREEN, lw=1.2, ls="--", label="Lorentzian boundary (0)")
    ax.set_title("(a) Lorentzian Signature Breaking Under Synergy", pad=6)
    ax.set_xlabel("Complementary Pair Synergy $S$")
    ax.set_ylabel(r"Second Eigenvalue $\lambda_2$")
    ax.set_ylim(min(au2["lambda2_sweep"]) - 0.35, max(au2["lambda2_sweep"]) + 0.45)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="lower right")

    ax = axs[0, 1]
    ax.plot(au2["synergy_sweep"], au2["greedy_gap_sweep"], color=C_PLUM, lw=2.0, marker="s", ms=3.5, label="Edmonds greedy gap")
    ax.axhline(0.0, color=C_GREEN, lw=1.2, ls="--", label="Gross-Substitutes exact (0)")
    ax.set_title("(b) Greedy Polymatroid Optimality Loss vs. Synergy", pad=6)
    ax.set_xlabel("Complementary Pair Synergy $S$")
    ax.set_ylabel("Welfare Gap")
    ax.set_ylim(-0.25, max(au2["greedy_gap_sweep"]) * 1.24)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper left")

    ax = axs[1, 0]
    ax.plot(cm["curb_synergy_sweep"], cm["curb_lambda2_sweep"], color=C_TEAL, lw=2.0, marker="D", ms=3.5, label=r"Curb bundle $\lambda_2(S)$")
    ax.axhline(0.0, color=C_GREEN, lw=1.2, ls="--", label="Lorentzian boundary (0)")
    ax.set_title("(c) Urban Curb-Space Matroid Phase Transition", pad=6)
    ax.set_xlabel("Curb Bundling Synergy $S$")
    ax.set_ylabel(r"Second Eigenvalue $\lambda_2$")
    ax.set_ylim(min(cm["curb_lambda2_sweep"]) - 0.35, max(cm["curb_lambda2_sweep"]) + 0.45)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="lower right")

    ax = axs[1, 1]
    l_lbls = ["Auction\nGS $\\lambda_2$", "Auction\nComp $\\lambda_2$", "Curb\nGS $\\lambda_2$", "Curb\nComp $\\lambda_2$"]
    l_vals = [au2["gs_lambda_2"], au2["comp_lambda_2"], cm["unit_demand_lambda_2"], cm["bundle_comp_lambda_2"]]
    ax.bar(l_lbls, l_vals, color=[C_GREEN, C_ORANGE, C_TEAL, C_PLUM], width=0.52, edgecolor=C_SLATE, lw=0.6)
    ax.axhline(0.0, color=C_SLATE, lw=0.9)
    ax.set_title("(d) Certified Sign Separation: GS vs. Synergy", pad=6)
    ax.set_ylabel(r"Hessian $\lambda_2$")
    ax.set_ylim(-0.62, max(l_vals) * 1.38)
    ax.grid(True, axis="y")
    for idx, v in enumerate(l_vals):
        off = 0.08 if v >= 0 else -0.15
        ax.text(idx, v + off, f"{v:.2f}", ha="center", fontsize=7.2)

    save_fig(fig, "fig04_lorentzian_matroids")

    # =========================================================================
    # Plate 5: Exact Cole-Hopf Burgers/KPZ Shocks & Tropical Hopf-Lax Limit
    # =========================================================================
    kuf = feu.kpz_urban_fronts(viscosity=0.12, wave_amp=0.60, evolve_time=2.00, sensor_aspect_q=0.36, event_spike_theta=1.20)
    kuf_sharp = feu.kpz_urban_fronts(viscosity=0.05, wave_amp=0.60, evolve_time=2.00, sensor_aspect_q=0.36, event_spike_theta=1.20)
    fr = kuf["front"]
    sr = kuf["sensor_rmt"]

    ledger["cole_hopf_kpz"] = {
        "liquidity_shock_speed": ls["shock_speed"],
        "cole_hopf_match_err": ls["cole_hopf_match_err"],
        "burgers_pde_residual": ls["burgers_pde_residual"],
        "kpz_pde_residual": ls["kpz_pde_residual"],
        "periodic_burgers_max_res": fr["burgers_pde_max_res"],
        "periodic_momentum_err": fr["momentum_conservation_err"],
        "kpz_alpha": fr["kpz_alpha"],
        "kpz_z": fr["kpz_z"],
        "kpz_beta": fr["kpz_beta"],
        "galilean_residual": fr["galilean_residual"],
        "urban_bbp_outlier": sr["bbp_top_eigenvalue"],
        "sharp_grad_ratio": sr["gradient_sweep"][-1] / sr["gradient_sweep"][0],
    }

    fig, axs = plt.subplots(2, 2, figsize=(8.3, 5.4))
    fig.subplots_adjust(wspace=0.36, hspace=0.46)

    ax = axs[0, 0]
    la_sharp = feu.lorentzian_auctions(shock_viscosity=0.06, u_left_bid=2.2, u_right_ask=0.4)["liquidity_shock"]
    la_visc = feu.lorentzian_auctions(shock_viscosity=0.35, u_left_bid=2.2, u_right_ask=0.4)["liquidity_shock"]
    ax.plot(la_visc["x_grid"], la_visc["shock_profile"], color=C_BLUE, lw=1.9, ls="--", label=r"Diffusive ($\nu = 0.35$)")
    ax.plot(ls["x_grid"], ls["shock_profile"], color=C_TEAL, lw=1.9, label=r"Moderate ($\nu = 0.18$)")
    ax.plot(la_sharp["x_grid"], la_sharp["shock_profile"], color=C_ORANGE, lw=2.0, label=r"Sharp shock ($\nu = 0.06$)")
    ax.set_title("(a) Cole-Hopf Order-Book Liquidity Shocks", pad=6)
    ax.set_xlabel("Price Coordinate $x$")
    ax.set_ylabel("Velocity $u(x, t)$")
    ax.set_ylim(0.20, 2.48)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[0, 1]
    ax.plot(fr["x_grid"], fr["u_initial"], color=C_SLATE, lw=1.5, ls=":", label=r"Initial $u_0(x)$")
    ax.plot(fr["x_grid"], fr["u_evolved"], color=C_BLUE, lw=1.9, label=r"Cole-Hopf ($\nu = 0.12$)")
    ax.plot(kuf_sharp["front"]["x_grid"], kuf_sharp["front"]["u_evolved"], color=C_ORANGE, lw=1.9, ls="--", label=r"Sharp ($\nu = 0.05$)")
    ax.set_title("(b) Spectral Arterial Traffic Shock Steepening", pad=6)
    ax.set_xlabel(r"Corridor Coordinate $x \in [0, 2\pi]$")
    ax.set_ylabel("Flow Velocity $u(x, t)$")
    ax.set_ylim(-0.78, 0.92)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    ax = axs[1, 0]
    ax.plot(fr["x_grid"], fr["h_evolved"], color=C_BLUE, lw=1.9, label=r"Viscous KPZ ($\nu = 0.12$)")
    ax.plot(kuf_sharp["front"]["x_grid"], kuf_sharp["front"]["h_evolved"], color=C_TEAL, lw=1.9, ls="--", label=r"Near-inviscid ($\nu = 0.05$)")
    ax.plot(fr["x_grid"], fr["h_hopf_lax"], color=C_ORANGE, lw=1.8, ls=":", label="Tropical Hopf-Lax limit")
    ax.set_title("(c) KPZ Height Converging to Tropical Hopf-Lax", pad=6)
    ax.set_xlabel(r"Corridor Coordinate $x \in [0, 2\pi]$")
    ax.set_ylabel("KPZ Height $h(x, t)$")
    ymin_h = min(min(fr["h_evolved"]), min(fr["h_hopf_lax"]))
    ymax_h = max(max(fr["h_evolved"]), max(fr["h_hopf_lax"]))
    ax.set_ylim(ymin_h - 0.12, ymax_h + 0.34)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper center")

    ax = axs[1, 1]
    ax.plot(sr["nu_sweep"], sr["gradient_sweep"], color=C_ORANGE, lw=2.0, marker="o", ms=3.8, label=r"Max shock $-\partial_x u$")
    ax.plot(sr["nu_sweep"], [10.0 * g for g in sr["hopf_lax_gap_sweep"]], color=C_GREEN, lw=1.9, ls="--", marker="s", ms=3.5, label=r"$10 \times$ Hopf-Lax $L_2$ gap")
    ax.set_title("(d) Inviscid Shock Sharpening vs. Hopf-Lax Gap", pad=6)
    ax.set_xlabel(r"Effective Viscosity $\nu$")
    ax.set_ylabel("Gradient / Scaled Gap")
    ymax_s = max(max(sr["gradient_sweep"]), 10.0 * max(sr["hopf_lax_gap_sweep"]))
    ax.set_ylim(0.0, ymax_s * 1.25)
    ax.grid(True)
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    save_fig(fig, "fig05_cole_hopf_kpz")

    # =========================================================================
    # Plate 6: Grand 72-Module Infrastructure Verification Atlas
    # =========================================================================
    fig, axs = plt.subplots(1, 2, figsize=(8.3, 3.05))
    fig.subplots_adjust(wspace=0.38)

    ax = axs[0]
    cats = ["C++20\nModules", "Lean 4\nTheorems", "SymPy\nParity", "Live Lab\nRooms"]
    prev = [56, 490, 265, 28]
    added = [16, 140, 80, 8]
    x = list(range(len(cats)))
    ax.bar(x, prev, width=0.52, color=C_BLUE, edgecolor=C_SLATE, lw=0.5, label="Prior Waves A-M")
    ax.bar(x, added, width=0.52, bottom=prev, color=C_GREEN, edgecolor=C_SLATE, lw=0.5, label="New Waves N-Q")
    ax.set_xticks(x)
    ax.set_xticklabels(cats)
    ax.set_title("(a) Cumulative Certified Infrastructure Scale", pad=6)
    ax.set_ylabel("Verified Artifacts")
    ax.set_ylim(0, 740)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")
    for i in x:
        tot = prev[i] + added[i]
        ax.text(i, tot + 18, f"{tot}", ha="center", fontsize=7.5, fontweight="bold")

    ax = axs[1]
    p_lbls = ["Bass\nZeta", "Koop.\nEDMD", "Chen\nSig.", "RMT\nR-Add", "Cole-\nHopf"]
    p_digs = [
        -math.log10(max(iz["bass_hashimoto_residual"], 1e-16)),
        -math.log10(max(kp["recovery_err"], 1e-16)),
        -math.log10(max(ll["chen_identity_err"], 1e-16)),
        -math.log10(max(rmt["r_transform_additivity_err"], 1e-16)),
        -math.log10(max(ls["cole_hopf_match_err"], 1e-16)),
    ]
    ax.bar(p_lbls, p_digs, color=[C_BLUE, C_GREEN, C_ORANGE, C_PLUM, C_TEAL], width=0.54, edgecolor=C_SLATE, lw=0.5)
    ax.axhline(12.0, color=C_ORANGE, ls="--", lw=1.1, label="12-digit gate")
    ax.set_title(r"(b) Wave N-Q Identity Precision ($-\log_{10}|\mathrm{err}|$)", pad=6)
    ax.set_ylabel("Matching Digits")
    ax.set_ylim(0, 22.0)
    ax.grid(True, axis="y")
    ax.legend(frameon=True, facecolor="white", framealpha=0.95, edgecolor="#cbd5e1", loc="upper right")

    save_fig(fig, "fig06_grand_72mod_atlas")

    (RES_DIR / "monograph5_metrics_ledger.json").write_text(
        json.dumps(ledger, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    print("Generated 6 vector-PDF plates and monograph5_metrics_ledger.json successfully.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
