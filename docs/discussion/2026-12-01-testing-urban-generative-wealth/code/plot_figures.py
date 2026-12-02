"""Generate all 8 publication-grade 300-DPI vector PDF figures for Paper 1B.

Reads the structured metrics dict (from ``analyze_cities.py`` or directly from
``data/city_metrics.json``) and renders 8 multi-panel vector PDFs using the warm
Noetarium academic palette, TrueType font embedding (pdf.fonttype = 42), minimum
8.5 pt typography, generous vertical breathing room, and zero em dashes.
"""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.colors import LinearSegmentedColormap, TwoSlopeNorm
from matplotlib.ticker import FormatStrFormatter

# Warm Noetarium Palette
INK = "#24292E"
ROSE = "#9E3B4D"
ROSEPALE = "#F7ECEE"
LICHEN = "#2F6D59"
LICHENPALE = "#ECF4F1"
AMBER = "#B5651D"
AMBERPALE = "#F9F1E7"
SLATE = "#2C5E8A"
SLATEPALE = "#EAF1F7"
PLUM = "#6B5B95"
PLUMPALE = "#F2EFF7"
SAND = "#C8B89A"
SANDPALE = "#F7F4EE"
MUTED = "#5A626A"
RULE = "#D6CEC2"


def configure_style() -> None:
    mpl.rcParams.update({
        "font.family": "serif",
        "font.serif": ["DejaVu Serif", "TeX Gyre Pagella", "Georgia"],
        "mathtext.fontset": "dejavuserif",
        "pdf.fonttype": 42,
        "ps.fonttype": 42,
        "font.size": 9.0,
        "axes.titlesize": 10.2,
        "axes.titleweight": "bold",
        "axes.titlepad": 7.5,
        "axes.labelsize": 9.2,
        "xtick.labelsize": 8.5,
        "ytick.labelsize": 8.5,
        "legend.fontsize": 8.5,
        "axes.edgecolor": INK,
        "axes.linewidth": 0.8,
        "axes.spines.top": False,
        "axes.spines.right": False,
        "grid.color": RULE,
        "grid.linewidth": 0.55,
        "grid.alpha": 0.65,
        "figure.dpi": 300,
        "savefig.dpi": 300,
        "savefig.bbox": "tight",
        "savefig.pad_inches": 0.10,
    })


def style_ax(ax: plt.Axes, grid_axis: str = "y") -> None:
    if grid_axis in ("x", "y", "both"):
        ax.grid(True, axis=grid_axis, linestyle=":", zorder=0)
        ax.set_axisbelow(True)


# =====================================================================
# Figure 1: Pacing-Layer Decoupling, COVID Break, KM Survival & Sensitivity
# =====================================================================
def make_fig1_pacing(m: dict[str, Any], figdir: Path) -> Path:
    s1 = m["suite1_pacing_layers"]
    s5 = m["suite5_calibrated_counterfactuals"]
    mel_h = s1["melbourne_common_2014_2018"]
    nyc_h = s1["nyc_common_2013_2024_excl_film"]
    nyc_m = s1["nyc_matched_2014_2018_excl_film"]
    mel_23 = s1["melbourne_strict_2002_2024"]
    cov = s1["covid19_structural_break"]
    km = s1["melbourne_kaplan_meier"]
    grid = s1["phi_eff_sensitivity_grid"]

    fig, axes = plt.subplots(2, 2, figsize=(11.0, 7.3), constrained_layout=True)

    # Panel (a): Window-harmonized pacing-layer shares with 95% bootstrap CIs
    ax = axes[0, 0]
    style_ax(ax, "y")
    cats = ["Slow\n(Shell)", "Medium\n(Alteration)", "Fast\n(Permit)"]
    x = np.arange(3)
    w = 0.25

    def get_shares_err(d: dict[str, Any]) -> tuple[np.ndarray, np.ndarray]:
        vals = np.array([d["share_slow_pct"], d["share_medium_pct"], d["share_fast_pct"]])
        cis = [d["share_slow_ci95"], d["share_medium_ci95"], d["share_fast_ci95"]]
        lo = np.maximum(0.0, vals - np.array([c[0] for c in cis]))
        hi = np.maximum(0.0, np.array([c[1] for c in cis]) - vals)
        return vals, np.vstack([lo, hi])

    v_mel, e_mel = get_shares_err(mel_h)
    v_nyc, e_nyc = get_shares_err(nyc_h)
    v_nym, e_nym = get_shares_err(nyc_m)

    ax.bar(x - w, v_mel, width=w, color=LICHEN, edgecolor=INK, lw=0.6, label="Melbourne (2014-2018)", yerr=e_mel, capsize=2.5, error_kw={"lw": 0.9, "ecolor": INK})
    ax.bar(x, v_nyc, width=w, color=SLATE, edgecolor=INK, lw=0.6, label="NYC FiDi (2013-2024)", yerr=e_nyc, capsize=2.5, error_kw={"lw": 0.9, "ecolor": INK})
    ax.bar(x + w, v_nym, width=w, color=SAND, edgecolor=INK, lw=0.6, label="NYC FiDi (2014-2018)", yerr=e_nym, capsize=2.5, error_kw={"lw": 0.9, "ecolor": INK})

    for i in range(3):
        if i == 2:
            # Stagger high Fast-layer annotations vertically and horizontally so 93.1% and 92.2% never touch
            ax.text(x[i] - w - 0.04, v_mel[i] + e_mel[1, i] + 7.2, f"{v_mel[i]:.1f}%", ha="center", va="bottom", fontsize=8.5, color=LICHEN, fontweight="bold")
            ax.text(x[i] + 0.04, v_nyc[i] + e_nyc[1, i] + 1.8, f"{v_nyc[i]:.1f}%", ha="center", va="bottom", fontsize=8.5, color=SLATE, fontweight="bold")
        else:
            ax.text(x[i] - w - 0.03, v_mel[i] + e_mel[1, i] + 2.2, f"{v_mel[i]:.1f}%", ha="center", va="bottom", fontsize=8.5, color=LICHEN, fontweight="bold")
            ax.text(x[i] + 0.03, v_nyc[i] + e_nyc[1, i] + 2.2, f"{v_nyc[i]:.1f}%", ha="center", va="bottom", fontsize=8.5, color=SLATE, fontweight="bold")
    ax.set_xticks(x)
    ax.set_xticklabels(cats)
    ax.set(ylim=(0, 122), ylabel="Share of harmonized events (%)", title="(a) Window-harmonized pacing shares (95% CI)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper left")

    # Panel (b): Melbourne fixed shells vs establishments + COVID-19 break (integer year ticks)
    ax = axes[0, 1]
    style_ax(ax, "y")
    yrs_m = np.array(mel_23["years_series"])
    est_idx = 100.0 * np.array(mel_23["establishments_series"]) / float(mel_23["establishments_series"][mel_23["years_series"].index(2019)])
    bld_idx = 100.0 * np.array(mel_23["building_shells_series"]) / float(mel_23["building_shells_series"][mel_23["years_series"].index(2019)])
    yrs_n = np.array(sorted(int(y) for y in cov["nyc_permitted_events_by_year"].keys()))
    nyc_perm = np.array([cov["nyc_permitted_events_by_year"][str(y)] for y in yrs_n], dtype=float)
    nyc_idx = 100.0 * nyc_perm / float(cov["nyc_permitted_events_2019"])

    ax.axvspan(2019.6, 2021.8, color=ROSEPALE, alpha=0.85, zorder=0)
    ax.plot(yrs_m, bld_idx, color=ROSE, lw=1.7, ls="--", label="Melbourne shells (2019=100)")
    ax.plot(yrs_m, est_idx, color=LICHEN, lw=2.0, label="Melbourne establishments")
    ax.plot(yrs_n, nyc_idx, color=SLATE, lw=2.0, marker="o", ms=4.0, label="NYC permitted events")
    ax.axhline(100.0, color=MUTED, lw=0.8, ls=":")
    ax.annotate(
        f"COVID 2020\n({cov['nyc_2019_to_2020_pct_change']:.1f}%)",
        xy=(2020, nyc_idx[yrs_n == 2020][0]),
        xytext=(2014.0, 28.0),
        arrowprops={"arrowstyle": "->", "color": SLATE, "lw": 1.0},
        fontsize=8.5,
        color=SLATE,
        fontweight="bold",
        bbox={"boxstyle": "round,pad=0.25", "facecolor": "white", "edgecolor": SLATE, "alpha": 0.94},
    )
    ax.set_xticks([2002, 2006, 2010, 2014, 2018, 2022, 2024])
    ax.set(xlim=(2001.7, 2024.6), ylim=(5, 138), xlabel="Year", ylabel="Index (2019 = 100)", title="(b) Shell stability vs. fast-layer COVID shock")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower left")

    # Panel (c): Kaplan-Meier tenant survival (legend in open upper-right; callout box cleanly below it)
    ax = axes[1, 0]
    style_ax(ax, "both")
    ov = km["overall"]
    t_ov = np.array([0] + ov["t"])
    s_ov = np.array([1.0] + ov["survival"])
    ax.step(t_ov, s_ov, where="post", color=INK, lw=2.2, label=f"All entrants (med {ov['median_survival_years']:.0f} yr)")

    div_styles = [
        ("H", "Hospitality (H)", ROSE, "-"),
        ("G", "Retail Trade (G)", AMBER, "--"),
        ("M", "Prof./Sci./Tech (M)", SLATE, "-."),
        ("K", "Finance/Insur. (K)", LICHEN, ":"),
    ]
    for code, lab, col, ls in div_styles:
        kd = km["by_major_anzsic_division"][code]
        t_d = np.array([0] + kd["t"])
        s_d = np.array([1.0] + kd["survival"])
        lo_d = np.array([1.0] + kd["ci95_lo"])
        hi_d = np.array([1.0] + kd["ci95_hi"])
        ax.step(t_d, s_d, where="post", color=col, lw=1.7, ls=ls, label=f"{lab} (med {kd['median_survival_years']:.0f} yr)")
        ax.fill_between(t_d, lo_d, hi_d, step="post", color=col, alpha=0.10)

    ax.axhline(0.50, color=MUTED, lw=0.8, ls="--")
    lr_p = km["logrank_hospitality_H_vs_finance_K"]["p"]
    p_txt = "p < 0.001" if lr_p < 0.001 else f"p = {lr_p:.3f}"
    ax.text(
        11.2, 0.34,
        f"Log-rank H vs. K: {p_txt}\nN = {ov['n_spells']:,} entrant spells",
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": SANDPALE, "edgecolor": RULE},
    )
    ax.set(xlim=(0, 20), ylim=(0.0, 1.04), xlabel="Spell duration since entry (years)", ylabel="Kaplan-Meier survival S(t)", title="(c) Melbourne tenant survival by ANZSIC sector")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper right")

    # Panel (d): Sensitivity contour of phi_eff over (phi_s, phi_f) vs exact calibrated phi_crit
    ax = axes[1, 1]
    ps_vals = np.array(grid["phi_s_values"])
    pf_vals = np.array(grid["phi_f_values"])
    Z = np.array(grid["melbourne_2014_2018_by_phi_m"]["0.25"])
    cmap_warm = LinearSegmentedColormap.from_list("noet_warm", [LICHENPALE, LICHEN, AMBER, ROSE])
    im = ax.contourf(pf_vals, ps_vals, Z, levels=14, cmap=cmap_warm, alpha=0.90)
    cs = ax.contour(pf_vals, ps_vals, Z, levels=[0.06, 0.10, 0.14, 0.18, 0.22], colors=INK, linewidths=0.85)
    ax.clabel(cs, inline=True, fontsize=8.5, fmt="%.2f")
    ax.scatter([0.04], [0.90], s=85, marker="*", color="white", edgecolor=INK, lw=1.1, zorder=5, label=f"Baseline ({mel_h['phi_eff']:.3f})")
    cb = fig.colorbar(im, ax=ax, pad=0.02, fraction=0.05)
    cb.set_label(r"Effective $\phi_{\mathrm{eff}}$ (Melbourne 2014-2018)", fontsize=8.8)
    cb.ax.tick_params(labelsize=8.5)
    phi_c = s5["exact_phi_crit"]["district1_core"]["phi_crit"]
    ax.text(
        0.02, 0.768,
        f"Grid max = {grid['melbourne_grid_min_max'][1]:.3f}\nExact fold $\\phi_{{crit}}$ = {phi_c:.2f}\n(Safe across full grid)",
        fontsize=8.5,
        color=INK,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": "white", "edgecolor": INK, "alpha": 0.93},
    )
    ax.set(xlabel=r"Fast permit ossification $\phi_f$", ylabel=r"Slow shell ossification $\phi_s$", title=r"(d) $\phi_{\mathrm{eff}}$ sensitivity ($\phi_m=0.25$) vs. $\phi_{\mathrm{crit}}$")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper left")

    out = figdir / "fig_city_pacing_layers.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


# =====================================================================
# Figure 2: Warsaw 2023 PB 6-Mechanism Benchmark, Budget Sweep & Lorenz
# =====================================================================
def make_fig2_warsaw(m: dict[str, Any], figdir: Path) -> Path:
    s2 = m["suite2_warsaw_pb"]
    rules = s2["rules"]
    order = ["greedy_votes", "greedy_per_pln", "seq_phragmen", "mes_core", "mes_greedy_completion", "mes_phragmen_completion"]
    short_labels = ["Greedy\n(votes)", "Greedy /\nPLN", "Seq.\nPhragmen", "MES\nCore", "MES +\nGreedy", "MES +\nPhragmen"]
    colors = [ROSE, AMBER, SLATE, PLUM, SAND, LICHEN]

    fig, axes = plt.subplots(2, 2, figsize=(11.2, 7.3), constrained_layout=True)

    # Panel (a): 6-rule unrepresented voters & worst-district exclusion (clean top headroom for legend & JR badges)
    ax = axes[0, 0]
    style_ax(ax, "y")
    x = np.arange(len(order))
    w = 0.36
    u_city = np.array([rules[r]["pct_voters_with_zero_funded"] for r in order])
    u_city_err = np.vstack([
        np.maximum(0.0, u_city - np.array([rules[r]["bootstrap_ci95"]["pct_voters_with_zero_funded"][0] for r in order])),
        np.maximum(0.0, np.array([rules[r]["bootstrap_ci95"]["pct_voters_with_zero_funded"][1] for r in order]) - u_city),
    ])
    u_worst = np.array([rules[r]["district_zero_pct_max"] for r in order])
    u_worst_err = np.vstack([
        np.maximum(0.0, u_worst - np.array([rules[r]["bootstrap_ci95"]["district_zero_pct_max"][0] for r in order])),
        np.maximum(0.0, np.array([rules[r]["bootstrap_ci95"]["district_zero_pct_max"][1] for r in order]) - u_worst),
    ])

    ax.bar(x - w / 2, u_city, width=w, color=SLATE, edgecolor=INK, lw=0.6, yerr=u_city_err, capsize=2.5, error_kw={"lw": 0.9, "ecolor": INK}, label="Citywide zero-funded (%)")
    ax.bar(x + w / 2, u_worst, width=w, color=ROSE, edgecolor=INK, lw=0.6, yerr=u_worst_err, capsize=2.5, error_kw={"lw": 0.9, "ecolor": INK}, label="Worst district zero-funded (%)")
    for i, rn in enumerate(order):
        jrv = rules[rn]["jr_violations_count"]
        top_y = max(u_city[i] + u_city_err[1, i], u_worst[i] + u_worst_err[1, i])
        badge_col = ROSE if jrv > 0 else LICHEN
        ax.text(x[i], top_y + 1.0, f"JR:{jrv}", ha="center", va="bottom", fontsize=8.5, color=badge_col, fontweight="bold")
    ax.set_xticks(x)
    ax.set_xticklabels(short_labels)
    ax.set(ylim=(0, 26.8), ylabel="Unrepresented voters (%)", title="(a) 6-mechanism exclusion & JR violations (95% CI)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper center", ncol=2, fontsize=8.5)

    # Panel (b): Budget-cap sweep (tighter y-axis, Actual budget cleanly above legend)
    ax = axes[0, 1]
    style_ax(ax, "both")
    mults = s2["budget_sweep_multipliers"]
    markers = ["s", "^", "o", "D", "v", "P"]
    lss = ["--", "-.", "-", ":", "-.", "-"]
    line_labels = ["Greedy (votes)", "Greedy/PLN", "Seq. Phragmen", "MES Core", "MES + Greedy", "MES + Phragmen"]
    for rn, lab, col, mk, ls in zip(order, line_labels, colors, markers, lss):
        ys = [pt["pct_voters_represented"] for pt in s2["budget_sweep"][rn]]
        lw = 2.3 if rn in ("greedy_votes", "mes_phragmen_completion") else 1.5
        ax.plot(mults, ys, color=col, marker=mk, ms=5.0, lw=lw, ls=ls, label=lab)
    ax.axvline(1.0, color=MUTED, lw=0.95, ls="--")
    ax.text(1.02, 83.2, "Actual\nbudget", fontsize=8.5, color=MUTED, fontweight="bold")
    budget_mln = s2["budget_pln"] / 1e6
    ax.set(xlim=(0.20, 1.55), ylim=(68, 99.5), xlabel=f"Budget multiplier (x actual {budget_mln:.2f}M PLN)", ylabel="Voters with >= 1 funded project (%)", title="(b) Representation across budget caps")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right", ncol=2, fontsize=8.5)

    # Panel (c): Voter satisfaction Lorenz curves
    ax = axes[1, 0]
    style_ax(ax, "both")
    ax.plot([0, 1], [0, 1], color=MUTED, lw=1.0, ls=":", label="Perfect equality")
    for rn, lab, col, ls in [
        ("greedy_votes", f"Greedy (Gini={rules['greedy_votes']['voter_hits_gini']:.3f})", ROSE, "--"),
        ("seq_phragmen", f"Seq. Phragmen (Gini={rules['seq_phragmen']['voter_hits_gini']:.3f})", SLATE, "-."),
        ("mes_phragmen_completion", f"MES+Phragmen (Gini={rules['mes_phragmen_completion']['voter_hits_gini']:.3f})", LICHEN, "-"),
    ]:
        lc = rules[rn]["voter_lorenz_hits"]
        ax.plot(lc["pop_share"], lc["val_share"], color=col, lw=2.0, ls=ls, label=lab)
    ax.set(xlim=(0, 1), ylim=(0, 1), xlabel="Cumulative share of voters (N = 78,904)", ylabel="Cumulative share of funded approvals", title="(c) Voter satisfaction Lorenz curves")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper left")

    # Panel (d): Project cost vs approvals scatter (N = 138)
    ax = axes[1, 1]
    style_ax(ax, "both")
    sc = s2["project_scatter"]
    cm = np.array(sc["costs_mln_pln"])
    vk = np.array(sc["votes_k"])
    ig = np.array(sc["in_greedy"])
    im = np.array(sc["in_mes_phragmen"])
    m_neith = (~ig) & (~im)
    m_both = ig & im
    m_gonly = ig & (~im)
    m_monly = (~ig) & im
    ax.scatter(cm[m_neith], vk[m_neith], s=22, color=RULE, edgecolor=MUTED, lw=0.4, alpha=0.8, label=f"Unselected ({m_neith.sum()})")
    ax.scatter(cm[m_both], vk[m_both], s=42, color=SLATE, edgecolor=INK, lw=0.55, label=f"Both ({m_both.sum()})")
    ax.scatter(cm[m_gonly], vk[m_gonly], s=55, marker="s", color=ROSE, edgecolor=INK, lw=0.65, label=f"Greedy only ({m_gonly.sum()})")
    ax.scatter(cm[m_monly], vk[m_monly], s=52, marker="^", color=LICHEN, edgecolor=INK, lw=0.65, label=f"MES+Phrag. only ({m_monly.sum()})")
    ax.set(ylim=(-1.5, 30.8), xlabel="Project cost (million PLN)", ylabel="Voter approvals (thousands)", title="(d) Project cost vs. support (N = 138)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right")

    out = figdir / "fig_warsaw_pb_allocation.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


# =====================================================================
# Figure 3: Spatial Deprivation (England IoD 2025) & Melbourne SA1 Care Needs
# =====================================================================
def make_fig3_spatial_barriers(m: dict[str, Any], figdir: Path) -> Path:
    s3 = m["suite3_spatial_time_barriers"]
    eng = s3["england_iod2025"]
    mel = s3["melbourne_sa1_needs"]
    s6 = m["suite6_cpp20_verification"]

    fig, axes = plt.subplots(2, 2, figsize=(11.4, 7.6), constrained_layout=True)

    # Panel (a): England IoD 2025 7-domain + 2 Barriers sub-domain Spearman heatmap (N=33,755 LSOAs)
    ax = axes[0, 0]
    d_keys = ["Income", "Employment", "Education", "Health", "Crime", "Living_Env", "Geo_Barriers", "Wider_Barriers"]
    d_labs = ["Income", "Employ.", "Educ.", "Health", "Crime", "Living Env.", "Geo Barr.", "Wider Barr."]
    mat = np.array([[eng["domain_spearman_matrix"][r][c]["rho"] for c in d_keys] for r in d_keys])
    cmap_div = LinearSegmentedColormap.from_list("noet_div", [ROSE, "white", SLATE])
    im = ax.imshow(mat, cmap=cmap_div, vmin=-0.6, vmax=1.0, aspect="auto")
    for i in range(len(d_keys)):
        for j in range(len(d_keys)):
            val = mat[i, j]
            txt_col = "white" if abs(val) > 0.55 else INK
            ax.text(j, i, f"{val:.2f}", ha="center", va="center", fontsize=8.5, color=txt_col, fontweight="bold" if i != j and abs(val) > 0.35 else "normal")
    ax.set_xticks(range(len(d_labs)))
    ax.set_xticklabels(d_labs, rotation=38, ha="right")
    ax.set_yticks(range(len(d_labs)))
    ax.set_yticklabels(d_labs)
    ax.set_title("(a) England IoD 2025 domains (N = 33,755 LSOAs)")
    cb = fig.colorbar(im, ax=ax, pad=0.02, fraction=0.048)
    cb.set_label(r"Spearman $\rho$", fontsize=8.8)
    cb.ax.tick_params(labelsize=8.5)

    # Panel (b): Within- vs Between-LAD Theil T decomposition across 4 LAD governance tiers
    ax = axes[0, 1]
    style_ax(ax, "y")
    tiers = ["London borough", "metropolitan district", "unitary authority", "shire district"]
    t_labs = ["London\nborough\n(n=33)", "Metro.\ndistrict\n(n=36)", "Unitary\nauth.\n(n=63)", "Shire\ndistrict\n(n=164)"]
    bt = eng["by_lad_governance_type"]
    w_sh = np.array([bt[t]["theil_within_share_pct"] for t in tiers])
    b_sh = np.array([bt[t]["theil_between_share_pct"] for t in tiers])
    x = np.arange(4)
    ax.bar(x, w_sh, width=0.52, color=SLATE, edgecolor=INK, lw=0.6, label="Within-LAD Theil (%)")
    ax.bar(x, b_sh, bottom=w_sh, width=0.52, color=SAND, edgecolor=INK, lw=0.6, label="Between-LAD Theil (%)")
    for i in range(4):
        ax.text(x[i], w_sh[i] * 0.56, f"{w_sh[i]:.1f}%", ha="center", va="center", fontsize=8.8, color="white", fontweight="bold")
        ax.text(x[i], 102.5, f"IMD {bt[tiers[i]]['imd_mean']:.1f}", ha="center", va="bottom", fontsize=8.5, color=INK, fontweight="bold")
    kl_lad = s6["klimax_coarse_graining_loss"]["england_lsoa_to_lad_to_type_to_national"]["info_loss_curve"][1]
    nat_within = eng["within_between_lad_imd_popweighted"]["theil_within_share_pct"]
    ax.text(
        0.50, 0.04,
        f"England overall: {nat_within:.1f}% within-LAD | klimax KL loss: {kl_lad:.3f} nats",
        transform=ax.transAxes,
        ha="center",
        va="bottom",
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.28", "facecolor": "white", "edgecolor": INK, "alpha": 0.94},
    )
    ax.set_xticks(x)
    ax.set_xticklabels(t_labs)
    ax.set(ylim=(0, 134), ylabel="Share of IMD Theil T inequality (%)", title="(b) Within- vs. between-LAD Theil by tier")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper center", ncol=2, fontsize=8.5)

    # Panel (c): Melbourne SA1 lat/lon geodesic LISA / Gi* hotspot map (clean decimal longitude ticks)
    ax = axes[1, 0]
    style_ax(ax, "both")
    mgis = s6["ploke_spatial_gis"]["melbourne_sa1_care_needs"]
    pts = mgis["sa1_lisa_map"]
    lons = np.array([p["lon"] for p in pts])
    lats = np.array([p["lat"] for p in pts])
    giz = np.array([p["gi_star_z"] for p in pts])
    need = np.array([p["need_pct"] for p in pts])

    m_hot = giz >= 1.96
    m_cold = giz <= -1.96
    m_ns = (~m_hot) & (~m_cold)
    ax.scatter(lons[m_ns], lats[m_ns], s=18 + 2.2 * need[m_ns], color=SAND, edgecolor=MUTED, lw=0.4, alpha=0.75, label=f"Not sig. ({m_ns.sum()})")
    if m_cold.sum() > 0:
        ax.scatter(lons[m_cold], lats[m_cold], s=24 + 2.2 * need[m_cold], color=SLATE, edgecolor=INK, lw=0.5, alpha=0.90, label=f"Coldspot Gi*<-1.96 ({m_cold.sum()})")
    ax.scatter(lons[m_hot], lats[m_hot], s=32 + 2.5 * need[m_hot], color=ROSE, edgecolor=INK, lw=0.6, alpha=0.95, label=f"Hotspot Gi*>+1.96 ({m_hot.sum()})")
    ax.set_xticks([144.91, 144.93, 144.95, 144.97, 144.99])
    ax.xaxis.set_major_formatter(FormatStrFormatter("%.2f"))
    ax.text(
        0.03, 0.04,
        f"ploke Moran's I = {mgis['morans_i']:.3f}\nz = {mgis['morans_i_z']:.2f}, p < 0.001",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": "white", "edgecolor": INK, "alpha": 0.93},
    )
    ax.set(xlabel="Longitude (deg E)", ylabel="Latitude (deg S)", title="(c) Melbourne SA1 care-need hotspots (ploke GIS)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper right")

    # Panel (d): Melbourne SA1 standardized OLS coefficients + raw Spearman income paradox diamond
    ax = axes[1, 1]
    style_ax(ax, "x")
    m1 = mel["models_standardized"]["M1_bivariate_income"]["coefs"]
    m2 = mel["models_standardized"]["M2_housing_care_no_age"]["coefs"]
    m4 = mel["models_standardized"]["M4_plus_age_and_sa2_fe"]["coefs"]
    rho_raw = mel["raw_spearman"]["need_vs_hh_income"]["rho"]

    vars_plot = [
        ("age_65_plus_pct", "Age 65+ share"),
        ("social_housing_pct", "Social housing"),
        ("care_m2_k", "Care floorspace near"),
        ("age_15_24_pct", "Youth/student 15-24"),
        ("carer_pct", "Informal carer share"),
        ("household_income_k", "Household income"),
    ]
    y_pos = np.arange(len(vars_plot))[::-1]
    ax.axvline(0.0, color=INK, lw=0.9, ls="--")

    for idx, (vkey, vlab) in enumerate(vars_plot):
        yp = y_pos[idx]
        if vkey in m4:
            b4 = m4[vkey]["beta"]
            se4 = m4[vkey]["se_cluster"]
            ax.errorbar(b4, yp - 0.14, xerr=1.96 * se4, fmt="o", color=LICHEN, ecolor=LICHEN, ms=6.0, lw=1.6, capsize=3, label="M4: Age + SA2 FE (13 cl.)" if idx == 0 else None)
        if vkey == "household_income_k":
            ax.scatter([rho_raw], [yp + 0.18], marker="D", s=56, color=PLUM, edgecolor=INK, lw=0.7, zorder=5, label=f"Raw Spearman (rho=+{rho_raw:.2f})")
            b1 = m1[vkey]["beta"]
            se1 = m1[vkey]["se_cluster"]
            ax.errorbar(b1, yp + 0.02, xerr=1.96 * se1, fmt="s", color=ROSE, ecolor=ROSE, ms=5.5, lw=1.4, capsize=2.8, label="M1: Raw bivariate OLS")
        elif vkey in m2:
            b2 = m2[vkey]["beta"]
            se2 = m2[vkey]["se_cluster"]
            ax.errorbar(b2, yp + 0.16, xerr=1.96 * se2, fmt="^", color=AMBER, ecolor=AMBER, ms=5.8, lw=1.4, capsize=2.8, label="M2: Housing only (no age)" if idx == 1 else None)

    ax.set_yticks(y_pos)
    ax.set_yticklabels([v[1] for v in vars_plot])
    ax.set(xlim=(-0.62, 1.54), xlabel="Standardized OLS beta (SA2-clustered 95% CI)", title="(d) Melbourne SA1: resolving income paradox")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right", fontsize=8.5)

    out = figdir / "fig_spatial_time_barriers.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


# =====================================================================
# Figure 4: Eurostat HETUS Gendered Time Budget, Lifecycle & 2000->2010 Shift
# =====================================================================
def make_fig4_hetus(m: dict[str, Any], figdir: Path) -> Path:
    het = m["suite3_spatial_time_barriers"]["eurostat_hetus_time_use"]
    h22 = het["harmonized_22_economies_TOTAL"]["metrics"]
    lc = het["lifecycle_wave_2010_18_economies"]
    lc65 = het["lifecycle_wave_2000_Y65_74_14_economies"]
    dec = het["decadal_shift_2000_to_2010_10_economies"]["TOTAL"]

    fig, axes = plt.subplots(1, 3, figsize=(12.0, 4.4), constrained_layout=True)

    # Panel (a): Full 22-economy gendered time budget with 95% bootstrap CIs
    ax = axes[0]
    style_ax(ax, "y")
    keys = ["work", "care", "oblig", "social", "civic"]
    labs = ["Paid\nwork", "Unpaid\ncare", "Total\noblig.", "Social\nlife", "Civic /\nvol."]
    x = np.arange(5)
    w = 0.36
    f_m = np.array([h22[k]["women_mean"] for k in keys])
    m_m = np.array([h22[k]["men_mean"] for k in keys])
    f_err = np.vstack([f_m - np.array([h22[k]["women_ci95"][0] for k in keys]), np.array([h22[k]["women_ci95"][1] for k in keys]) - f_m])
    m_err = np.vstack([m_m - np.array([h22[k]["men_ci95"][0] for k in keys]), np.array([h22[k]["men_ci95"][1] for k in keys]) - m_m])

    ax.bar(x - w / 2, f_m, width=w, color=ROSE, edgecolor=INK, lw=0.6, yerr=f_err, capsize=2.5, error_kw={"lw": 0.9, "ecolor": INK}, label="Women")
    ax.bar(x + w / 2, m_m, width=w, color=SLATE, edgecolor=INK, lw=0.6, yerr=m_err, capsize=2.5, error_kw={"lw": 0.9, "ecolor": INK}, label="Men")
    for i, k in enumerate(keys):
        gap = h22[k]["gap_F_minus_M"]
        top = max(f_m[i] + f_err[1, i], m_m[i] + m_err[1, i])
        sig = "***" if h22[k]["paired_permutation_p"] < 0.001 else ("**" if h22[k]["paired_permutation_p"] < 0.01 else "")
        ax.text(x[i], top + 10, f"{gap:+.0f}{sig}", ha="center", va="bottom", fontsize=8.5, color=INK, fontweight="bold")
    ax.set_xticks(x)
    ax.set_xticklabels(labs)
    ax.set(ylim=(0, 525), ylabel="Mean minutes / day (95% CI)", title="(a) Gendered time budget (22 economies)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper right")

    # Panel (b): Lifecycle care-squeeze curves
    ax = axes[1]
    style_ax(ax, "both")
    age_codes = ["Y15-20", "Y20-24", "Y25-44", "Y45-64", "Y_GE65"]
    age_labs = ["15-20", "20-24", "25-44", "45-64", "65+"]
    xa = np.arange(len(age_codes))
    fc = np.array([lc[a]["women_care_mean"] for a in age_codes])
    mc = np.array([lc[a]["men_care_mean"] for a in age_codes])
    fc_lo = np.array([lc[a]["women_care_ci95"][0] for a in age_codes])
    fc_hi = np.array([lc[a]["women_care_ci95"][1] for a in age_codes])
    mc_lo = np.array([lc[a]["men_care_ci95"][0] for a in age_codes])
    mc_hi = np.array([lc[a]["men_care_ci95"][1] for a in age_codes])

    ax.plot(xa, fc, color=ROSE, marker="o", ms=5.5, lw=2.1, label="Women care (2010, N=18)")
    ax.fill_between(xa, fc_lo, fc_hi, color=ROSE, alpha=0.16)
    ax.plot(xa, mc, color=SLATE, marker="s", ms=5.5, lw=2.1, label="Men care (2010, N=18)")
    ax.fill_between(xa, mc_lo, mc_hi, color=SLATE, alpha=0.16)
    ax.scatter([4.0], [lc65["women_care_mean"]], marker="D", s=46, color=AMBER, edgecolor=INK, zorder=5, label="Y65-74 (2000, N=14)")
    ax.scatter([4.0], [lc65["men_care_mean"]], marker="D", s=46, color=AMBER, edgecolor=INK, zorder=5)
    ax.annotate(
        f"Peak gap\n+{lc['Y25-44']['care_gap_F_minus_M']:.0f} min/d",
        xy=(2.0, fc[2]),
        xytext=(0.15, 275),
        arrowprops={"arrowstyle": "->", "color": ROSE, "lw": 1.0},
        fontsize=8.5,
        color=ROSE,
        fontweight="bold",
        bbox={"boxstyle": "round,pad=0.25", "facecolor": "white", "edgecolor": ROSE},
    )
    ax.set_xticks(xa)
    ax.set_xticklabels(age_labs)
    ax.set(ylim=(35, 330), xlabel="Age bracket (years)", ylabel="Unpaid household & care (min/day)", title="(b) Lifecycle care squeeze")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right", fontsize=8.5)

    # Panel (c): 10-economy 2000->2010 decadal shift (Mean shift box cleanly in upper-left open whitespace)
    ax = axes[2]
    style_ax(ax, "x")
    rows_10 = sorted(dec["by_economy"], key=lambda r: r["care_gap_2010"])
    yp = np.arange(len(rows_10))
    g00 = [r["care_gap_2000"] for r in rows_10]
    g10 = [r["care_gap_2010"] for r in rows_10]
    for i in range(len(rows_10)):
        col_seg = LICHEN if g10[i] < g00[i] else ROSE
        ax.plot([g00[i], g10[i]], [yp[i], yp[i]], color=col_seg, lw=2.0, zorder=2)
    ax.scatter(g00, yp, s=44, color=SAND, edgecolor=INK, lw=0.7, zorder=3, label="Wave 2000")
    ax.scatter(g10, yp, s=48, color=ROSE, edgecolor=INK, lw=0.7, zorder=4, label="Wave 2010")
    ax.set_yticks(yp)
    ax.set_yticklabels([r["country"] for r in rows_10])
    ax.text(
        0.04, 0.80,
        f"Mean shift: {dec['mean_delta_care_gap']:+.1f} min/d\n(perm. p = {dec['delta_care_gap_perm_p']:.3f})",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.28", "facecolor": "white", "edgecolor": INK, "alpha": 0.94},
    )
    ax.set(xlim=(42, 238), xlabel="F - M unpaid care gap (min/day)", title="(c) 2000 to 2010 care-gap shift (N = 10)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right")

    out = figdir / "fig_hetus_lifecycle.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


# =====================================================================
# Figure 5: Platform Enclosure (Prague 53 Districts) & EU-6 Seasonality
# =====================================================================
def make_fig5_enclosure(m: dict[str, Any], figdir: Path) -> Path:
    s4 = m["suite4_enclosure_capitalization"]
    prg = s4["prague_airbnb"]
    eu = s4["european_cities_visitors_2024"]
    s6 = m["suite6_cpp20_verification"]
    tail_p = s6["ploke_tail_models"]["prague_host_portfolios"]

    fig, axes = plt.subplots(2, 2, figsize=(11.0, 7.3), constrained_layout=True)

    # Panel (a): Prague host Lorenz curve + ploke CSN tail summary
    ax = axes[0, 0]
    style_ax(ax, "both")
    lc = prg["host_lorenz"]
    ax.plot([0, 1], [0, 1], color=MUTED, lw=1.0, ls=":", label="Equal host share")
    ax.plot(lc["pop_share"], lc["val_share"], color=ROSE, lw=2.3, label=f"Prague hosts (Gini = {prg['host_gini']:.3f})")
    ax.fill_between(lc["pop_share"], lc["val_share"], lc["pop_share"], color=ROSEPALE, alpha=0.85)
    ax.scatter([0.95], [1.0 - prg["top5pct_hosts_share_pct"] / 100.0], s=55, color=INK, zorder=5)
    ax.annotate(
        f"Top 5% hosts hold\n{prg['top5pct_hosts_share_pct']:.1f}% of listings",
        xy=(0.95, 1.0 - prg["top5pct_hosts_share_pct"] / 100.0),
        xytext=(0.35, 0.34),
        arrowprops={"arrowstyle": "->", "color": INK, "lw": 1.0},
        fontsize=8.5,
        fontweight="bold",
        bbox={"boxstyle": "round,pad=0.28", "facecolor": "white", "edgecolor": INK},
    )
    p_tpl_ln = tail_p["vuong_tpl_vs_ln"]["p_value"]
    p_tpl_pl = tail_p["tpl_vs_pl_p"]
    ax.text(
        0.03, 0.54,
        f"ploke CSN tail (n = {tail_p['n_tail']}):\n"
        f"alpha = {tail_p['alpha']:.2f} +/- {tail_p['alpha_se']:.2f}, xmin = {tail_p['xmin']:.0f}\n"
        f"Trunc. PL > Log-norm (p={p_tpl_ln:.3f})\n"
        f"Trunc. PL > Pure PL (p={p_tpl_pl:.3f})",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.28", "facecolor": SANDPALE, "edgecolor": RULE},
    )
    ax.set(xlim=(0, 1), ylim=(0, 1), xlabel=f"Cumulative share of hosts (N = {prg['n_unique_hosts']:,})", ylabel="Cumulative share of STR listings", title="(a) Prague STR host Lorenz & CSN tail")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper left")

    # Panel (b): Prague 53-district core-to-periphery enclosure gradient (clean non-overlapping labels)
    ax = axes[0, 1]
    style_ax(ax, "both")
    dg = prg["district_gradient"]
    dist_km = np.array([d["dist_center_km"] for d in dg])
    n_lst = np.array([d["n_listings"] for d in dg], dtype=float)
    comm5 = np.array([d["commercial_ge5_pct"] for d in dg])
    cmap_c = LinearSegmentedColormap.from_list("noet_c", [SLATEPALE, SLATE, AMBER, ROSE])
    sc = ax.scatter(dist_km, n_lst, s=30 + 0.045 * n_lst, c=comm5, cmap=cmap_c, vmin=0, vmax=80, edgecolor=INK, lw=0.55, zorder=3)
    label_offsets = {
        "Praha 1": (0.85, 1.05),
        "Praha 2": (0.65, 1.10),
        "Praha 3": (0.60, 1.25),
        "Praha 5": (0.65, 0.82),
        "Praha 8": (0.60, 0.72),
    }
    for d in dg[:5]:
        ox, oy = label_offsets.get(d["area"], (0.5, 1.0))
        ax.text(d["dist_center_km"] + ox, d["n_listings"] * oy, d["area"], fontsize=8.5, color=INK, fontweight="bold")
    ax.set_yscale("log")
    cb = fig.colorbar(sc, ax=ax, pad=0.02, fraction=0.05)
    cb.set_label("Commercial >=5 share (%)", fontsize=8.8)
    cb.ax.tick_params(labelsize=8.5)
    rho_dn = prg["core_periphery_spearman_dist_vs_listings"]["rho"]
    ax.text(
        0.52, 0.80,
        f"53 districts\nSpearman rho = {rho_dn:.3f}\n(p < 0.001)",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": "white", "edgecolor": INK, "alpha": 0.93},
    )
    ax.set(xlim=(-0.4, max(dist_km) + 1.2), ylim=(0.7, 9800), xlabel="Distance from Old Town Square (km)", ylabel="STR listings (log scale)", title="(b) Prague 53-district enclosure gradient")

    # Panel (c): EU-6 platform STR vs registered hotel pressure + foreign share
    ax = axes[1, 0]
    style_ax(ax, "x")
    eu_rev = list(reversed(eu))
    yp = np.arange(len(eu_rev))
    e_plt = [r["platform_nights_per_resident"] for r in eu_rev]
    e_reg = [r["registered_nights_per_resident"] for r in eu_rev]
    ax.barh(yp, e_plt, height=0.60, color=ROSE, edgecolor=INK, lw=0.6, label="Platform STR")
    ax.barh(yp, e_reg, left=e_plt, height=0.60, color=SLATEPALE, edgecolor=SLATE, lw=0.6, label="Registered hotel")
    for idx_y, r in enumerate(eu_rev):
        tot_v = r["platform_nights_per_resident"] + r["registered_nights_per_resident"]
        ax.text(tot_v + 0.7, idx_y, f"{r['platform_nights_per_resident']:.1f}p | {r['platform_foreign_share_pct']:.0f}% FOR", va="center", fontsize=8.5, color=INK, fontweight="bold")
    ax.set_yticks(yp)
    ax.set_yticklabels([r["name"] for r in eu_rev])
    ax.set(xlim=(0, max(a + b for a, b in zip(e_plt, e_reg)) * 1.44), xlabel="Guest-nights per resident (2024)", title="(c) EU-6 visitor pressure & foreign STR share")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right")

    # Panel (d): EU-6 12-month platform STR seasonality (1-col legend cleanly in open upper-left Jan-Apr space)
    ax = axes[1, 1]
    style_ax(ax, "both")
    months = np.arange(1, 13)
    m_labs = ["J", "F", "M", "A", "M", "J", "J", "A", "S", "O", "N", "D"]
    eu_cols = {"venice": ROSE, "lisbon": AMBER, "prague": PLUM, "vienna": SLATE, "brussels": SAND, "berlin": LICHEN}
    for r in eu:
        col = eu_cols.get(r["id"], INK)
        lw = 2.3 if r["id"] in ("venice", "lisbon", "berlin") else 1.5
        ax.plot(months, r["platform_monthly_per_res"], color=col, lw=lw, marker="o", ms=3.8, label=f"{r['name']} ({r['platform_peak_to_trough_ratio']:.1f}x)")
    ax.set_xticks(months)
    ax.set_xticklabels(m_labs)
    ax.set(xlim=(0.7, 12.3), ylim=(0.0, 2.32), xlabel="Month (2024)", ylabel="Platform nights / resident / month", title="(d) EU-6 platform STR seasonality (peak/trough)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper left", ncol=1, fontsize=8.5)

    out = figdir / "fig_enclosure_capitalization.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


# =====================================================================
# Figure 6: Brooklyn Multi-Scale Hedonic Specification, Rings, Quantiles & Moran's I
# =====================================================================
def make_fig6_brooklyn(m: dict[str, Any], figdir: Path) -> Path:
    bk = m["suite4_enclosure_capitalization"]["brooklyn_hedonic_2025"]
    lad = bk["specification_ladder"]
    rings = bk["distance_decay_rings"]
    qreg = bk["quantile_regressions"]["M2_cubic_xy"]
    s6 = m["suite6_cpp20_verification"]["ploke_spatial_gis"]

    fig, axes = plt.subplots(2, 2, figsize=(11.2, 7.5), constrained_layout=True)

    # Panel (a): 5-model spatial specification curve (full M1 bike-lane CI cap visible!)
    ax = axes[0, 0]
    style_ax(ax, "both")
    m_keys = ["M1_baseline", "M2_cubic_xy", "M3_grid_2km_fe", "M4_grid_1km_fe", "M5_grid_500m_fe"]
    m_labs = ["M1\nBaseline", "M2\nCubic xy", "M3\n2km FE", "M4\n1km FE", "M5\n500m FE"]
    xm = np.arange(5)
    ax.axhline(0.0, color=INK, lw=0.9, ls="--")

    for offset, key_pct, key_ci, lab, col, mk in [
        (-0.14, "bike_lane_300m_pct", "bike_lane_ci95_cluster", "Bike lane (<=300 m)", AMBER, "s"),
        (0.00, "halve_park_dist_pct", "halve_park_ci95_cluster", "Halve dist. to park", LICHEN, "o"),
        (+0.14, "halve_subway_dist_pct", "halve_subway_ci95_cluster", "Halve dist. to subway", SLATE, "^"),
    ]:
        vals = np.array([lad[k]["capitalization_pct"][key_pct] for k in m_keys])
        lo = np.array([lad[k]["capitalization_pct"][key_ci][0] for k in m_keys])
        hi = np.array([lad[k]["capitalization_pct"][key_ci][1] for k in m_keys])
        ax.errorbar(xm + offset, vals, yerr=[vals - lo, hi - vals], color=col, marker=mk, ms=5.8, lw=1.7, capsize=3, label=lab)
    ax.set_xticks(xm)
    ax.set_xticklabels(m_labs)
    ax.set(ylim=(-8.5, 36.5), ylabel="Home price premium (% ; 1 km cl. 95% CI)", title="(a) 5-model spatial specification ladder")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper right")

    # Panel (b): Non-parametric distance-decay rings (headroom above 27% M1 dotted curve for legend)
    ax = axes[0, 1]
    style_ax(ax, "y")
    r_order = ["0_200m", "200_400m", "400_800m"]
    r_labs = ["0-200 m", "200-400 m", "400-800 m", "800 m+\n(ref)"]
    xr = np.arange(4)
    ax.axhline(0.0, color=INK, lw=0.9, ls="--")

    for pref, off, lab, col, mk in [
        ("park", -0.10, "Park rings (M2 cubic)", LICHEN, "o"),
        ("subway", +0.10, "Subway rings (M2 cubic)", SLATE, "^"),
    ]:
        pv = [rings["M2_cubic_xy"][f"{pref}_{r}"]["pct"] for r in r_order] + [0.0]
        plo = [rings["M2_cubic_xy"][f"{pref}_{r}"]["ci95_cluster"][0] for r in r_order] + [0.0]
        phi = [rings["M2_cubic_xy"][f"{pref}_{r}"]["ci95_cluster"][1] for r in r_order] + [0.0]
        ax.errorbar(xr + off, pv, yerr=[np.array(pv) - np.array(plo), np.array(phi) - np.array(pv)], color=col, marker=mk, ms=6.0, lw=1.8, capsize=3, label=lab)
    pv_m1 = [rings["M1_baseline"][f"subway_{r}"]["pct"] for r in r_order] + [0.0]
    ax.plot(xr + 0.10, pv_m1, color=ROSE, ls=":", lw=1.6, marker="x", ms=5.5, label="Subway rings (M1 unadj.)")
    ax.set_xticks(xr)
    ax.set_xticklabels(r_labs)
    ax.set(ylim=(-3.5, 39.0), ylabel="Price premium vs. 800 m+ (%)", title="(b) Non-parametric distance-decay rings")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper right")

    # Panel (c): Quantile regression profile (tau = 0.10..0.90 under M2 cubic surface)
    ax = axes[1, 0]
    style_ax(ax, "both")
    taus = [0.10, 0.25, 0.50, 0.75, 0.90]
    ax.axhline(0.0, color=INK, lw=0.9, ls="--")
    for k_pct, k_ci, lab, col, mk in [
        ("halve_park_pct", "halve_park_ci95", "Halve park dist.", LICHEN, "o"),
        ("halve_subway_pct", "halve_subway_ci95", "Halve subway dist.", SLATE, "^"),
        ("bike_lane_pct", "bike_lane_ci95", "Bike lane <=300 m", AMBER, "s"),
    ]:
        qv = np.array([qreg[f"{t:.2f}"][k_pct] for t in taus])
        qlo = np.array([qreg[f"{t:.2f}"][k_ci][0] for t in taus])
        qhi = np.array([qreg[f"{t:.2f}"][k_ci][1] for t in taus])
        ax.plot(taus, qv, color=col, marker=mk, ms=5.5, lw=1.9, label=lab)
        ax.fill_between(taus, qlo, qhi, color=col, alpha=0.14)
    ax.set_xticks(taus)
    ax.set_xticklabels([f"{int(t*100)}th" for t in taus])
    ax.set(ylim=(-10.8, 13.5), xlabel="Sale price quantile (M2 cubic spatial controls)", ylabel="Price premium (% ; 95% block CI)", title="(c) Quantile capitalization profile")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper left")

    # Panel (d): Brooklyn 500 m cell residual spatial autocorrelation map (ploke Gi*)
    ax = axes[1, 1]
    style_ax(ax, "both")
    gis_m1 = s6["brooklyn_500m_cells_M1_baseline"]
    gis_m5 = s6["brooklyn_500m_cells_M5_grid500m_fe"]
    cells = gis_m1["cells_for_map"]
    lons = np.array([c["lon"] for c in cells])
    lats = np.array([c["lat"] for c in cells])
    giz = np.array([c["gi_star_z"] for c in cells])
    cmap_g = LinearSegmentedColormap.from_list("noet_gi", [SLATE, "#F2F0EC", ROSE])
    norm_g = TwoSlopeNorm(vmin=-4.5, vcenter=0.0, vmax=4.5)
    sc = ax.scatter(lons, lats, c=giz, cmap=cmap_g, norm=norm_g, s=22, edgecolor=INK, lw=0.25, alpha=0.92)
    cb = fig.colorbar(sc, ax=ax, pad=0.02, fraction=0.048)
    cb.set_label(r"M1 residual Getis-Ord $G_i^*$ z", fontsize=8.8)
    cb.ax.tick_params(labelsize=8.5)
    ax.set_xticks([-74.02, -73.98, -73.94, -73.90, -73.86])
    ax.xaxis.set_major_formatter(FormatStrFormatter("%.2f"))
    ax.text(
        0.03, 0.04,
        f"ploke 500 m cells (N={gis_m1['n_units']}):\n"
        f"M1 Moran's I = {gis_m1['morans_i']:.3f} (z={gis_m1['morans_i_z']:.1f})\n"
        f"M5 Moran's I = {gis_m5['morans_i']:.3f} (z={gis_m5['morans_i_z']:.1f})",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": "white", "edgecolor": INK, "alpha": 0.94},
    )
    ax.set(xlabel="Longitude (deg W)", ylabel="Latitude (deg N)", title="(d) Brooklyn M1 residual clustering (ploke GIS)")

    out = figdir / "fig_brooklyn_multiscale_hedonic.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


# =====================================================================
# Figure 7: Quasi-Experimental Longitudinal Street-Activation Event Studies
# =====================================================================
def make_fig7_street_changes(m: dict[str, Any], figdir: Path) -> Path:
    st = m["suite4_enclosure_capitalization"]["street_changes_panels"]
    ny = st["nyc_protected_bike_lanes"]
    mel = st["melbourne_major_developments"]

    fig, axes = plt.subplots(1, 2, figsize=(11.2, 4.5), constrained_layout=True)

    # Panel (a): NYC Protected Bike Lanes 600 m dynamic event study (box cleanly above pre-period CIs)
    ax = axes[0]
    style_ax(ax, "both")
    pts_ny = ny["event_study_600m"]["points"]
    xs = np.array([p["mid_month"] for p in pts_ny])
    bs = np.array([p["beta"] for p in pts_ny])
    lo = np.array([p["ci95_lo"] for p in pts_ny])
    hi = np.array([p["ci95_hi"] for p in pts_ny])

    ax.axhline(0.0, color=INK, lw=0.9, ls="--")
    ax.axvline(0.0, color=ROSE, lw=1.1, ls=":")
    ax.axvspan(0.0, 30.5, color=LICHENPALE, alpha=0.55, zorder=0)
    ax.errorbar(xs, bs, yerr=[bs - lo, hi - bs], color=LICHEN, marker="o", ms=6.0, lw=1.8, capsize=3, zorder=4, label="600 m catchment (95% cl. CI)")
    ny600 = ny["twfe_by_radius"]["600m"]["binary_twfe"]["coefs"]["post_protected_lane"]
    ny100 = ny["twfe_by_radius"]["100m"]["binary_twfe"]["coefs"]["post_protected_lane"]
    ny_sa6 = ny["sun_abraham_iw_600m"]
    ny_sa6_peak_p = ny_sa6["dynamic_iw_bins"]["p6_p11"]["p_cluster"]
    ny_sa6_peak_txt = "p<0.001" if ny_sa6_peak_p < 0.001 else f"p={ny_sa6_peak_p:.3f}"
    ax.text(
        0.03, 0.75,
        f"TWFE ({ny['n_sensors']} sensors, {ny['n_observations']:,} obs):\n"
        f"600 m: {ny600['pct_effect']:+.1f}% (p_cl={ny600['p_cluster']:.3f}, WCR={ny600['p_wcr']:.3f})\n"
        f"100 m: {ny100['pct_effect']:+.1f}% (p_cl={ny100['p_cluster']:.3f}, WCR={ny100['p_wcr']:.3f})\n"
        f"SA-IW 600 m: {ny_sa6['pct_effect']:+.1f}% (p={ny_sa6['p_cluster']:.3f}; 6-11m {ny_sa6_peak_txt})",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.28", "facecolor": "white", "edgecolor": LICHEN, "alpha": 0.94},
    )
    ax.set(xlim=(-24.5, 30.5), ylim=(-0.56, 0.68), xlabel="Months relative to protected bike lane opening", ylabel="Log daily cyclist count (TWFE beta)", title="(a) NYC protected bike lanes: cyclist event study")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right")

    # Panel (b): Melbourne Major Building Completions 200 m & 600 m event study
    ax = axes[1]
    style_ax(ax, "both")
    pts_m200 = mel["event_study_200m"]["points"]
    pts_m600 = mel["event_study_600m"]["points"]
    ax.axhline(0.0, color=INK, lw=0.9, ls="--")
    ax.axvline(-0.5, color=ROSE, lw=1.1, ls=":")
    ax.axvspan(-0.5, 3.6, color=SANDPALE, alpha=0.65, zorder=0)

    x2 = np.array([p["rel_year"] for p in pts_m200], dtype=float) - 0.08
    b2 = np.array([p["beta"] for p in pts_m200])
    lo2 = np.array([p["ci95_lo"] for p in pts_m200])
    hi2 = np.array([p["ci95_hi"] for p in pts_m200])

    x6 = np.array([p["rel_year"] for p in pts_m600], dtype=float) + 0.08
    b6 = np.array([p["beta"] for p in pts_m600])
    lo6 = np.array([p["ci95_lo"] for p in pts_m600])
    hi6 = np.array([p["ci95_hi"] for p in pts_m600])

    ax.errorbar(x2, b2, yerr=[b2 - lo2, hi2 - b2], color=ROSE, marker="s", ms=5.8, lw=1.8, capsize=3, zorder=4, label="Within 200 m (95% cl. CI)")
    ax.errorbar(x6, b6, yerr=[b6 - lo6, hi6 - b6], color=SLATE, marker="^", ms=5.8, lw=1.6, ls="--", capsize=3, zorder=3, label="Within 600 m (95% cl. CI)")
    m200 = mel["twfe_by_radius"]["200m"]["binary_twfe"]["coefs"]["post_major_development"]
    m600 = mel["twfe_by_radius"]["600m"]["binary_twfe"]["coefs"]["post_major_development"]
    mel_sa2 = mel["sun_abraham_iw_200m"]
    ax.text(
        0.03, 0.04,
        f"TWFE ({mel['n_sensors']} sensors, {mel['n_observations']} obs):\n"
        f"200 m: {m200['pct_effect']:+.1f}% (p_cl={m200['p_cluster']:.3f}, WCR={m200['p_wcr']:.3f})\n"
        f"600 m: {m600['pct_effect']:+.1f}% (p_cl={m600['p_cluster']:.3f}, WCR={m600['p_wcr']:.3f})\n"
        f"SA-IW 200 m: {mel_sa2['pct_effect']:+.1f}% (p={mel_sa2['p_cluster']:.3f}, flat pre-trend)",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.28", "facecolor": "white", "edgecolor": ROSE, "alpha": 0.94},
    )
    ax.set_xticks([-3, -2, -1, 0, 1, 2, 3])
    ax.set_xticklabels(["<= -3", "-2", "-1\n(ref)", "0", "+1", "+2", ">= +3"])
    ax.set(xlim=(-3.45, 3.45), ylim=(-0.68, 0.85), xlabel="Years relative to major building completion", ylabel="Log daily pedestrian count (TWFE beta)", title="(b) Melbourne major developments: walker event study")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper right")

    out = figdir / "fig_street_changes_panels.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


# =====================================================================
# Figure 8: Bounded [0,1] Counterfactuals, MC Fan Charts, Sobol & 2D Phase
# =====================================================================
def make_fig8_counterfactuals(m: dict[str, Any], figdir: Path) -> Path:
    s5 = m["suite5_calibrated_counterfactuals"]
    mc = s5["monte_carlo_lhs_1000"]
    sob = s5["sobol_sensitivity"]["target_r2_C_terminal"]
    ph = s5["phase_diagram_2d"]

    fig, axes = plt.subplots(2, 2, figsize=(11.2, 7.5), constrained_layout=True)

    # Panel (a): 1,000-draw LHS Monte Carlo fan charts (legend cleanly above Regime C ribbon!)
    ax = axes[0, 0]
    style_ax(ax, "both")
    t = np.array(s5["t_grid"])
    ax.axvspan(0, 10, color=LICHENPALE, alpha=0.60, zorder=0)
    ax.text(5.0, 5.65, "Scaffolding\nwindow", ha="center", va="top", fontsize=8.5, color=LICHEN, fontweight="bold")

    for fan_k, col, ls, lab in [
        ("fan_r2_A", ROSE, "--", "A: Monolithic + unshielded"),
        ("fan_r2_B", AMBER, "-.", "B: Open space only"),
        ("fan_r2_C", LICHEN, "-", "C: Layered + scaf. + CLT"),
    ]:
        fn = mc[fan_k]
        ax.fill_between(t, fn["p05"], fn["p95"], color=col, alpha=0.14)
        ax.fill_between(t, fn["p25"], fn["p75"], color=col, alpha=0.28)
        ax.plot(t, fn["p50"], color=col, lw=2.1, ls=ls, label=lab)

    g_lo, g_hi = s5["observed_g_bounds_across_all_mc_and_det"]
    ax.text(
        0.44, 0.21,
        f"1,000 LHS draws\nStrict invariant: g in [{g_lo:.2f}, {g_hi:.2f}]\nP(r2_C > 1) = {100*mc['prob_r2_C_self_sustaining_gt1']:.1f}%",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": "white", "edgecolor": INK, "alpha": 0.94},
    )
    ax.set(xlim=(0, 35), ylim=(-0.12, 6.05), xlabel="Time (dimensionless years)", ylabel=r"Deprived district $R_W$ ($r_2$)", title="(a) Strictly bounded MC fan charts (50% / 90% CI)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="upper right")

    # Panel (b): Terminal aggregate RW & deprived-district equity distributions (labels cleanly above violin tips)
    ax = axes[0, 1]
    style_ax(ax, "y")
    samp_rw = [mc["terminal_rw_samples_A"], mc["terminal_rw_samples_B"], mc["terminal_rw_samples_C"]]
    samp_eq = [100.0 * np.array(mc["terminal_eq_samples_A"]), 100.0 * np.array(mc["terminal_eq_samples_B"]), 100.0 * np.array(mc["terminal_eq_samples_C"])]
    pos = np.array([1, 2, 3])
    parts = ax.violinplot(samp_rw, positions=pos, widths=0.58, showmedians=True, showextrema=False)
    for body, col in zip(parts["bodies"], [ROSE, AMBER, LICHEN]):
        body.set_facecolor(col)
        body.set_edgecolor(INK)
        body.set_alpha(0.72)
    parts["cmedians"].set_color(INK)
    parts["cmedians"].set_linewidth(2.0)

    for idx_r, (rw_s, eq_s) in enumerate(zip(samp_rw, samp_eq)):
        med_rw = float(np.median(rw_s))
        med_eq = float(np.median(eq_s))
        ax.text(pos[idx_r], float(np.max(rw_s)) + 0.28, f"Med {med_rw:.2f}\n(D2: {med_eq:.0f}%)", ha="center", va="bottom", fontsize=8.5, fontweight="bold", color=INK)
    ax.text(
        0.04, 0.80,
        f"P(C > B) = {100*mc['prob_C_dominates_B']:.1f}%\nP(C > A) = {100*mc['prob_C_dominates_A']:.1f}%",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": LICHENPALE, "edgecolor": LICHEN},
    )
    ax.set_xticks(pos)
    ax.set_xticklabels(["A: Monolithic\n& unshielded", "B: Open space\nonly", "C: Layered +\nscaf. + CLT"])
    ax.set(ylim=(0, max(mc["terminal_rw_samples_C"]) * 1.24), ylabel=r"Terminal citywide $R_W$ ($r_1^* + r_2^*$)", title="(b) Terminal wealth & D2 equity share (1,000 draws)")

    # Panel (c): Sobol first-order (S1) and total-order (ST) sensitivity indices
    ax = axes[1, 0]
    style_ax(ax, "x")
    sob_sorted = sorted(sob, key=lambda r: r["ST"])
    pretty_p = {
        "phi_layered": r"Layered $\phi_{\mathrm{eff}}$",
        "barrier_mult": r"Barrier ratio $K_2/K_1$",
        "lambda_cap": r"Rent leakage $\lambda_{\mathrm{cap}}$",
        "eta": r"Production $\eta$",
        "delta_r": r"Attrition $\delta_r$",
        "mu": r"Reinvestment $\mu$",
        "delta_g": r"Space decay $\delta_g$",
    }
    yp = np.arange(len(sob_sorted))
    h = 0.36
    s1_v = [r["S1"] for r in sob_sorted]
    st_v = [r["ST"] for r in sob_sorted]
    ax.barh(yp - h / 2, s1_v, height=h, color=SLATE, edgecolor=INK, lw=0.55, label=r"First-order $S_i$")
    ax.barh(yp + h / 2, st_v, height=h, color=AMBER, edgecolor=INK, lw=0.55, label=r"Total-order $S_{Ti}$")
    for i, (a, b) in enumerate(zip(s1_v, st_v)):
        ax.text(max(a, b) + 0.015, yp[i], f"{b:.2f}", va="center", fontsize=8.5, color=INK)
    ax.set_yticks(yp)
    ax.set_yticklabels([pretty_p.get(r["parameter"], r["parameter"]) for r in sob_sorted])
    ax.set(xlim=(0, max(st_v) * 1.24), xlabel="Sobol variance share on terminal $r_2^*(C)$", title="(c) Global Sobol sensitivity (4,608 runs)")
    ax.legend(frameon=True, facecolor="white", edgecolor=RULE, loc="lower right")

    # Panel (d): 2D (scaffolding rate, CLT shield) phase diagram (phainein box cleanly in bottom-right away from cliff!)
    ax = axes[1, 1]
    sc_g = np.array(ph["scaffolding_rate_grid"])
    cl_g = np.array(ph["clt_shield_grid"])
    Z_r2 = np.array(ph["terminal_r2_matrix"])
    cmap_ph = LinearSegmentedColormap.from_list("noet_ph", [ROSEPALE, SAND, LICHEN, SLATE])
    im = ax.contourf(sc_g, cl_g, Z_r2, levels=16, cmap=cmap_ph)
    ax.contour(sc_g, cl_g, Z_r2, levels=[1.0], colors=["white"], linewidths=2.2, linestyles=["-"])
    ax.contour(sc_g, cl_g, Z_r2, levels=[1.0], colors=[INK], linewidths=1.0, linestyles=["--"])
    ax.scatter([0.01], [0.025], s=70, marker="s", color=AMBER, edgecolor=INK, lw=1.0, zorder=5)
    ax.text(0.028, 0.08, "Regime B\n(trapped)", fontsize=8.5, color=INK, fontweight="bold", bbox={"boxstyle": "round,pad=0.22", "facecolor": "white", "alpha": 0.90, "edgecolor": AMBER})
    ax.scatter([0.26], [0.90], s=110, marker="*", color="white", edgecolor=INK, lw=1.0, zorder=5)
    ax.text(0.278, 0.80, "Regime C\n(self-sustaining)", fontsize=8.5, color=INK, fontweight="bold", bbox={"boxstyle": "round,pad=0.22", "facecolor": "white", "alpha": 0.92, "edgecolor": LICHEN})

    ax.text(
        0.43, 0.06,
        "C++20 phainein audit:\nTop bridging: Regime C\nSec. 3.6 refused:\nRegime D (algo. zoning)",
        transform=ax.transAxes,
        fontsize=8.5,
        bbox={"boxstyle": "round,pad=0.3", "facecolor": "white", "edgecolor": PLUM, "alpha": 0.95},
    )
    cb = fig.colorbar(im, ax=ax, pad=0.02, fraction=0.048)
    cb.set_label(r"Terminal deprived $r_2^*$", fontsize=8.8)
    cb.ax.tick_params(labelsize=8.5)
    ax.set(xlabel="Temporary scaffolding rate $s_2$ (t <= 10)", ylabel=r"CLT anti-displacement shield $\theta_{\mathrm{CLT}}$", title="(d) 2D phase diagram & phainein governance")

    out = figdir / "fig_calibrated_counterfactuals.pdf"
    fig.savefig(out)
    plt.close(fig)
    return out


def plot_all_figures(metrics: dict[str, Any], figdir: Path) -> list[Path]:
    configure_style()
    figdir.mkdir(parents=True, exist_ok=True)
    paths = [
        make_fig1_pacing(metrics, figdir),
        make_fig2_warsaw(metrics, figdir),
        make_fig3_spatial_barriers(metrics, figdir),
        make_fig4_hetus(metrics, figdir),
        make_fig5_enclosure(metrics, figdir),
        make_fig6_brooklyn(metrics, figdir),
        make_fig7_street_changes(metrics, figdir),
        make_fig8_counterfactuals(metrics, figdir),
    ]
    return paths


if __name__ == "__main__":
    here = Path(__file__).resolve().parent.parent
    metrics_data = json.loads((here / "data" / "city_metrics.json").read_text(encoding="utf-8"))
    out_paths = plot_all_figures(metrics_data, here / "figures")
    for p in out_paths:
        print("Rendered:", p.name)
