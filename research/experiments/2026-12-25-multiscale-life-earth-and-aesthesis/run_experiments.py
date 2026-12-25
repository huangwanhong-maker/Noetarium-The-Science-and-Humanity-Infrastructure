"""Cross-Domain Quantitative Experiments & Publication-Grade Visual Plates.

Calls the compiled native C++20 engines (`multiscale_engine` and `aesthesis_engine`)
through the official Python APIs, saves exact numerical summary JSON, and generates
5 publication-grade scientific plates for visual inspection and documentation.
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

REPO_ROOT = Path(__file__).resolve().parents[3]
OUT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science import multiscale_life_earth as mle  # noqa: E402
from science import aesthesis as aes  # noqa: E402

# Crisp academic white paper canvas with high-contrast scholarly ink palette
PAPER = "#FFFFFF"
PANEL = "#FFFFFF"
CALLOUT_BG = "#F8FAFC"
INK = "#1E293B"
MUTED = "#526071"
GRID = "#E2DCD0"
COBALT = "#1D4ED8"
VERMILION = "#C2410C"
FOREST = "#15803D"
PLUM = "#6D28D9"
OCHRE = "#B45309"
TEAL = "#0F766E"


def apply_style() -> None:
    plt.rcParams.update({
        "figure.facecolor": PAPER,
        "axes.facecolor": PANEL,
        "axes.edgecolor": "#CBD5E1",
        "axes.labelcolor": INK,
        "axes.titlecolor": INK,
        "axes.titlesize": 11.5,
        "axes.titleweight": "bold",
        "axes.labelsize": 9.5,
        "xtick.color": MUTED,
        "ytick.color": MUTED,
        "xtick.labelsize": 8.5,
        "ytick.labelsize": 8.5,
        "grid.color": GRID,
        "grid.linewidth": 0.7,
        "legend.frameon": True,
        "legend.facecolor": PANEL,
        "legend.edgecolor": "#D6CFC2",
        "legend.fontsize": 8.2,
        "font.family": "DejaVu Sans",
    })


def style_ax(ax: plt.Axes) -> None:
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.grid(True, alpha=0.75)


def make_fig1_cell_biology(cell: dict, cell_arr: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.2, 8.6), dpi=220)
    fig.suptitle(
        "Cellular Signalling Amplification, Membrane Excitability, and Mitotic Homeostasis",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) MAPK 3-Tier Cascade Ultrasensitivity
    ax = axes[0, 0]
    m = cell["mapk"]
    ax.semilogx(m["stimulus"], m["tier1"], color=OCHRE, lw=2.0, ls="--",
                label=f"Tier 1 MAPKKK ($n_H = {m['hill_tier1']:.2f}$)")
    ax.semilogx(m["stimulus"], m["tier2"], color=COBALT, lw=2.2,
                label=f"Tier 2 MAPKK-PP ($n_H = {m['hill_tier2']:.2f}$)")
    ax.semilogx(m["stimulus"], m["tier3"], color=VERMILION, lw=2.6,
                label=f"Tier 3 MAPK-PP ($n_H = {m['hill_tier3']:.2f}$)")
    ax.set_title("A. Huang-Ferrell 3-Tier MAPK Ultrasensitivity")
    ax.set_xlabel("Input Stimulus (log scale)")
    ax.set_ylabel("Active Phosphorylated Fraction")
    ax.set_ylim(-0.04, 1.08)
    ax.legend(loc="upper left")
    style_ax(ax)

    # (B) Hodgkin-Huxley Action Potential Train
    ax = axes[0, 1]
    hh = cell["hodgkin_huxley"]
    ax.plot(hh["t_ms"], hh["V_mV"], color=COBALT, lw=2.0, label=f"HH $V(t)$ ({int(hh['spike_count'])} spikes)")
    ax.axhline(hh["E_Na_mV"], color=VERMILION, lw=1.1, ls=":", label=f"$E_{{Na}} = {hh['E_Na_mV']:+.1f}$ mV")
    ax.axhline(hh["E_K_mV"], color=FOREST, lw=1.1, ls=":", label=f"$E_K = {hh['E_K_mV']:+.1f}$ mV")
    ax.axhline(hh["V_GHK_mV"], color=PLUM, lw=1.1, ls="--", label=f"$V_{{GHK}} = {hh['V_GHK_mV']:+.1f}$ mV")
    ax.set_title("B. Hodgkin-Huxley (1952) Action Potential and Nernst/GHK")
    ax.set_xlabel("Time (ms)")
    ax.set_ylabel("Membrane Potential $V_m$ (mV)")
    ax.set_ylim(-102, 120)
    ax.legend(loc="upper right", ncol=2, fontsize=7.6)
    style_ax(ax)

    # (C) Tyson-Novak Cell Cycle vs DNA-Damage Checkpoint Arrest
    ax = axes[1, 0]
    cy = cell["cell_cycle"]
    ca = cell_arr["cell_cycle"]
    ax.plot(cy["t_min"], cy["cdk1"], color=COBALT, lw=2.0,
            label=f"Healthy CDK1 (T = {cy['mean_cycle_period_min']:.1f} min)")
    ax.plot(cy["t_min"], cy["mass"], color=FOREST, lw=1.7, ls="--",
            label=f"Healthy Mass $M$ ({int(cy['division_count'])} divisions)")
    ax.plot(ca["t_min"], ca["cdk1"], color=VERMILION, lw=2.0, ls=":",
            label="DNA-Damage Arrested CDK1 ($k_{chk}=2.0$)")
    ax.set_title("C. Tyson-Novák (2001) Mitotic Cycle and Arrest")
    ax.set_xlabel("Time (min)")
    ax.set_ylabel("Dimensionless Concentration / Mass")
    ax.set_ylim(-0.04, 1.24)
    ax.legend(loc="upper right", fontsize=7.8)
    style_ax(ax)

    # (D) Live Cross-Domain Bridge: cell-biology::metabolism -> genomics::regulation
    ax = axes[1, 1]
    br = cell["pyrimidine_5prime_bridge"]
    ax.plot(br["dhodh_grid"], br["pesc_no_uri"], color=VERMILION, lw=2.4,
            label="Promoter Escape $P_{esc}$ (no uridine)")
    ax.plot(br["dhodh_grid"], br["pesc_with_uri"], color=FOREST, lw=2.4, ls="--",
            label="Promoter Escape $P_{esc}$ (+0.35 mM/min uridine salvage)")
    ax2 = ax.twinx()
    ax2.plot(br["dhodh_grid"], br["mean_m_no_uri"], color=PLUM, lw=1.8, ls=":",
             label="Mean 5' Expansion $E[M]$ (nt)")
    ax2.set_ylabel("Mean 5' Expansion $E[M]$ (nt)", color=PLUM)
    ax2.tick_params(axis="y", colors=PLUM)
    ax2.spines["top"].set_visible(False)
    ax.set_title("D. DHODH Blockade and 5' Escape Rescue")
    ax.set_xlabel("Relative DHODH Activity (1.0 = untreated, 0.05 = inhibited)")
    ax.set_ylabel("Promoter Escape Probability $P_{esc}$")
    lines1, labels1 = ax.get_legend_handles_labels()
    lines2, labels2 = ax2.get_legend_handles_labels()
    ax.legend(lines1 + lines2, labels1 + labels2, loc="lower right", fontsize=7.6)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=2.4)
    fig.savefig(OUT_DIR / "fig1_cell_biology_and_5prime_bridge.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig2_microbiology(mic: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.2, 8.6), dpi=220)
    fig.suptitle(
        "Microbial Proteome Allocation, Luria-Delbrück Fluctuations, and Resistance Selection",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) Scott-Hwa Dual Linear Proteome Allocation Laws
    ax = axes[0, 0]
    sh = mic["scott_hwa"]
    ax.plot(sh["nutr_lambda"], sh["nutr_phiR"], color=COBALT, lw=2.5, marker="o", ms=3.5,
            label="Nutrient sweep ($d\\phi_R/d\\lambda = +1/\\kappa_t$)")
    ax.plot(sh["cm_lambda"], sh["cm_phiR"], color=VERMILION, lw=2.5, marker="s", ms=3.5,
            label="Chloramphenicol sweep ($d\\phi_R/d\\lambda = -1/\\kappa_n$)")
    ax.scatter([sh["growth_rate_per_hr"]], [sh["phi_R"]], color=FOREST, s=70, zorder=5,
               label=f"Baseline ($\\lambda={sh['growth_rate_per_hr']:.2f}\\,\\mathrm{{h}}^{{-1}}$)")
    ax.set_title("A. Scott-Hwa (2010) Dual Linear Proteome Laws")
    ax.set_xlabel("Growth Rate $\\lambda$ ($\\mathrm{h}^{-1}$)")
    ax.set_ylabel("Ribosomal Proteome Fraction $\\phi_R$")
    ax.set_ylim(0.02, 0.49)
    ax.legend(loc="lower right", fontsize=7.6)
    style_ax(ax)

    # (B) Luria-Delbruck vs Poisson Fluctuation Distribution
    ax = axes[0, 1]
    ld = mic["luria_delbruck"]
    ks = np.arange(len(ld["prob"]))[:18]
    ax.bar(ks - 0.18, ld["prob"][:18], width=0.36, color=VERMILION, alpha=0.88,
           label=f"Luria-Delbrück ($m={ld['m']:.1f}$, Fano = {ld['fano_factor']:.1f})")
    ax.bar(ks + 0.18, ld["poisson_prob"][:18], width=0.36, color=COBALT, alpha=0.75,
           label="Poisson null ($m=1.5$, Fano = 1.0)")
    ax.set_title("B. Exact Ma-Sandri-Sarkar Luria-Delbrück Jackpot Tail")
    ax.set_xlabel("Resistant Mutants per Culture $k$")
    ax.set_ylabel("Probability $P(K = k)$")
    ax.legend(loc="upper right")
    style_ax(ax)

    # (C) Balaban Biphasic Persistence Curve
    ax = axes[1, 0]
    ps = mic["persistence"]
    ax.semilogy(ps["t_hr"], ps["total_survival"], color=INK, lw=2.6, label="Total Survival $N(t) + P(t)$")
    ax.semilogy(ps["t_hr"], np.maximum(ps["normal_frac"], 1e-12), color=COBALT, lw=1.8, ls="--",
                label="Normal Growing Cells $N(t)$")
    ax.semilogy(ps["t_hr"], np.maximum(ps["persister_frac"], 1e-12), color=VERMILION, lw=1.8, ls=":",
                label="Dormant Persisters $P(t)$")
    ax.set_ylim(1e-6, 1.5)
    ax.set_title("C. Balaban (2004) Exact Biphasic Persistence Killing")
    ax.set_xlabel("Antibiotic Exposure Time (h)")
    ax.set_ylabel("Surviving Fraction (log scale)")
    ax.legend(loc="lower left")
    style_ax(ax)

    # (D) Regoes Hill Pharmacodynamics & Mutant Selection Window [MSC, MPC]
    ax = axes[1, 1]
    msw = mic["antibiotic_msw"]
    ax.semilogx(msw["conc"], msw["psi_wt"], color=COBALT, lw=2.4, label="Wild-Type ($\\mathrm{MIC}=1.0$)")
    ax.semilogx(msw["conc"], msw["psi_res"], color=VERMILION, lw=2.4, label="Resistant Mutant ($\\mathrm{MPC}=8.0$)")
    ax.axhline(0.0, color=MUTED, lw=1.0, ls="--")
    ax.axvspan(msw["msc_ug_mL"], msw["mpc_ug_mL"], color="#FDE68A", alpha=0.45,
               label=f"Selection Window [MSC={msw['msc_ug_mL']:.2f}, MPC={msw['mpc_ug_mL']:.1f}]")
    ax.axvline(msw["msc_ug_mL"], color=OCHRE, lw=1.3, ls=":")
    ax.axvline(msw["mpc_ug_mL"], color=VERMILION, lw=1.3, ls=":")
    ax.set_title("D. Regoes Pharmacodynamics & Mutant Selection Window")
    ax.set_xlabel("Antibiotic Concentration ($\\mu\\mathrm{g/mL}$, log scale)")
    ax.set_ylabel("Net Growth Rate $\\psi(a)$ ($\\mathrm{h}^{-1}$)")
    ax.legend(loc="lower left", fontsize=7.6)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=2.4)
    fig.savefig(OUT_DIR / "fig2_microbiology_laws_and_msw.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig3_physiology(phy: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.2, 8.6), dpi=220)
    fig.suptitle(
        "Organismal Vascular Hemodynamics, Murray Optimality, and Respiratory Transport",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) Vascular Tree Geometry colored by pressure
    ax = axes[0, 0]
    vt = phy["vascular_tree"]
    cmap = plt.get_cmap("plasma")
    for seg in vt["segments"]:
        p_mid = 0.5 * (seg["p_start_mmHg"] + seg["p_end_mmHg"])
        norm_p = np.clip((p_mid - 20.0) / 80.0, 0.0, 1.0)
        ax.plot([seg["x0"], seg["x1"]], [seg["y0"], seg["y1"]],
                color=cmap(norm_p), lw=max(1.2, seg["radius_mm"] * 1.45), solid_capstyle="round")
    sm = plt.cm.ScalarMappable(cmap=cmap, norm=plt.Normalize(vmin=20, vmax=100))
    sm.set_array([])
    cb = fig.colorbar(sm, ax=ax, fraction=0.046, pad=0.04)
    cb.set_label("Luminal Pressure (mmHg)", fontsize=8.5)
    ax.set_title(f"A. Poiseuille-Kirchhoff Flow on a 4-Generation Tree ($\\gamma={vt['gamma']:.1f}$)")
    ax.set_xlabel("Axial Position $x$ (mm)")
    ax.set_ylabel("Lateral Span $y$ (mm)")
    ax.text(0.03, 0.05, f"Kirchhoff res = {vt['max_kirchhoff_residual']:.1e}\nShear CV = {vt['shear_stress_cv']:.2e}",
            transform=ax.transAxes, fontsize=8.0, bbox=dict(boxstyle="round,pad=0.35", fc=CALLOUT_BG, ec="#CBD5E1"))
    style_ax(ax)

    # (B) Murray's Law Optimality Curve (Shear Stress CV vs gamma)
    ax = axes[0, 1]
    ax.plot(vt["gamma_sweep"], vt["cv_sweep"], color=COBALT, lw=2.6, marker="o", ms=4.0,
            label="Wall Shear Stress CV across all generations")
    ax.axvline(3.0, color=VERMILION, lw=1.6, ls="--", label="Exact Murray Cube Law ($\\gamma = 3.000$)")
    ax.scatter([3.0], [0.0], color=VERMILION, s=75, zorder=5)
    ax.set_title("B. Murray's Law Constant-Shear Optimality Minimum")
    ax.set_xlabel("Bifurcation Exponent $\\gamma$ ($r_p^\\gamma = r_1^\\gamma + r_2^\\gamma$)")
    ax.set_ylabel("Wall Shear Stress Coefficient of Variation (CV)")
    ax.legend(loc="upper right")
    style_ax(ax)

    # (C) 3-Element Arterial Windkessel Waveform
    ax = axes[1, 0]
    wk = phy["windkessel"]
    t_rel = np.array(wk["t_s"]) - wk["t_s"][0]
    ax.plot(t_rel, wk["pressure_mmHg"], color=VERMILION, lw=2.5,
            label=f"Aortic $P(t)$ ({wk['systolic_mmHg']:.0f}/{wk['diastolic_mmHg']:.0f} mmHg)")
    ax.axhline(wk["theoretical_mean_mmHg"], color=COBALT, lw=1.5, ls="--",
               label=f"Exact MAP = $\\mathrm{{CO}}(Z_0+R_p)$ = {wk['theoretical_mean_mmHg']:.1f} mmHg")
    ax.set_title("C. 3-Element Arterial Windkessel Pulse Waveform")
    ax.set_xlabel("Time Within Steady Cardiac Cycle (s)")
    ax.set_ylabel("Aortic Pressure (mmHg)")
    ax.set_ylim(68.0, 142.0)
    ax.legend(loc="upper right")
    style_ax(ax)

    # (D) Hb-O2 Bohr Shift + Bergman IVGTT inset / twin
    ax = axes[1, 1]
    resp = phy["respiration"]
    ax.plot(resp["po2_mmHg"], np.array(resp["sat_pH76"]) * 100, color=TEAL, lw=2.0, ls="--",
            label="Alkalosis pH 7.60 (left shift)")
    ax.plot(resp["po2_mmHg"], np.array(resp["sat_pH74"]) * 100, color=COBALT, lw=2.5,
            label=f"Normal pH 7.40 ($P_{{50}}={resp['p50_pH74']:.1f}$ mmHg)")
    ax.plot(resp["po2_mmHg"], np.array(resp["sat_pH72"]) * 100, color=VERMILION, lw=2.2, ls="-.",
            label=f"Exercise Acidosis pH 7.20 ($P_{{50}}={resp['p50_pH72']:.1f}$ mmHg)")
    ax.axhline(50.0, color=MUTED, lw=0.9, ls=":")
    ax.set_title("D. Cooperative Hb-$\\mathrm{O}_2$ Dissociation & Bohr Effect")
    ax.set_xlabel("Partial Pressure $P_{\\mathrm{O}_2}$ (mmHg)")
    ax.set_ylabel("Hemoglobin Saturation $S_{\\mathrm{O}_2}$ (%)")
    ax.legend(loc="lower right", fontsize=7.8)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=2.8)
    fig.savefig(OUT_DIR / "fig3_physiology_vascular_murray_and_windkessel.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig4_air_sea_and_biosphere(sea: dict, be0: dict, be4: dict, phy: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.6, 8.6), dpi=220)
    fig.suptitle(
        "Air-Sea Turbulent Exchange, Surface Wave Spectra, and Coupled Carbon Sinks",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) COARE 3.5 Wind Stress & Heat Fluxes vs U10
    ax = axes[0, 0]
    ws = sea["wind_sweep"]
    ax.plot(ws["u10"], ws["latent_heat"], color=COBALT, lw=2.4, label="Latent Heat $Q_E$ ($\\mathrm{W/m^2}$)")
    ax.plot(ws["u10"], ws["sensible_heat"], color=TEAL, lw=2.0, ls="--", label="Sensible Heat $Q_H$ ($\\mathrm{W/m^2}$)")
    ax2 = ax.twinx()
    ax2.plot(ws["u10"], ws["tau"], color=VERMILION, lw=2.4, label="Wind Stress $\\tau$ ($\\mathrm{N/m^2}$)")
    ax2.set_ylabel("Surface Wind Stress $\\tau$ ($\\mathrm{N/m^2}$)", color=VERMILION)
    ax2.tick_params(axis="y", colors=VERMILION)
    ax2.spines["top"].set_visible(False)
    ax.set_title("A. COARE 3.5 Bulk Turbulent Fluxes & Charnock Stress")
    ax.set_xlabel("10-m Wind Speed $U_{10}$ (m/s)")
    ax.set_ylabel("Turbulent Heat Flux ($\\mathrm{W/m^2}$)")
    l1, lb1 = ax.get_legend_handles_labels()
    l2, lb2 = ax2.get_legend_handles_labels()
    ax.legend(l1 + l2, lb1 + lb2, loc="upper left", fontsize=7.8)
    style_ax(ax)

    # (B) JONSWAP vs Pierson-Moskowitz Spectrum
    ax = axes[0, 1]
    wv = sea["waves_spectrum"]
    ax.plot(wv["freq_Hz"], wv["S_jonswap"], color=COBALT, lw=2.4,
            label=f"JONSWAP (150 km fetch, $H_s={wv['Hs_jonswap_m']:.2f}$ m)")
    ax.fill_between(wv["freq_Hz"], 0, wv["S_jonswap"], color=COBALT, alpha=0.14)
    ax.plot(wv["pm_freq_Hz"], wv["S_pm"], color=VERMILION, lw=2.2, ls="--",
            label=f"Pierson-Moskowitz ($H_s={wv['Hs_pm_m']:.2f}$ m)")
    ax.set_title("B. JONSWAP Fetch-Limited vs. Pierson-Moskowitz Waves")
    ax.set_xlabel("Wave Frequency $f$ (Hz)")
    ax.set_ylabel("Spectral Variance Density $S(f)$ ($\\mathrm{m^2/Hz}$)")
    ax.set_xlim(0.0, 0.55)
    ax.text(0.50, 0.55, f"Stokes drift = {wv['stokes_drift_m_s']:.3f} m/s\nLangmuir $La_t$ = {wv['langmuir_number']:.2f}",
            transform=ax.transAxes, fontsize=8.0, bbox=dict(boxstyle="round,pad=0.35", fc=CALLOUT_BG, ec="#CBD5E1"))
    ax.legend(loc="upper right", fontsize=7.8)
    style_ax(ax)

    # (C) Coupled Ocean vs Terrestrial C3 Leaf Carbon Uptake under Warming
    ax = axes[1, 0]
    c0 = be0["co2_sweep"]
    c4 = be4["co2_sweep"]
    ax.plot(c0["ca_ppm"], c0["leaf_A_net"], color=FOREST, lw=2.4, label="$C_3$ Leaf $A_{net}$ (+0 °C)")
    ax.plot(c4["ca_ppm"], c4["leaf_A_net"], color="#65A30D", lw=2.0, ls="--", label="$C_3$ Leaf $A_{net}$ (+4 °C)")
    ax2 = ax.twinx()
    ax2.plot(c0["ca_ppm"], c0["ocean_uptake_umol_m2_s"], color=COBALT, lw=2.4, label="Ocean Uptake (+0 °C)")
    ax2.plot(c4["ca_ppm"], c4["ocean_uptake_umol_m2_s"], color=VERMILION, lw=2.0, ls="--",
             label="Ocean Uptake (+4 °C thermal $p\\mathrm{CO}_2$)")
    ax2.axhline(0.0, color=MUTED, lw=0.8, ls=":")
    ax2.set_ylabel("Ocean $\\mathrm{CO}_2$ Uptake ($\\mu\\mathrm{mol\\,m^{-2}\\,s^{-1}}$)", color=COBALT)
    ax2.tick_params(axis="y", colors=COBALT)
    ax2.spines["top"].set_visible(False)
    ax.set_title("C. Coupled Ocean vs. $C_3$ Leaf Carbon Sink Under Warming")
    ax.set_xlabel("Atmospheric $p\\mathrm{CO}_2$ (ppm)")
    ax.set_ylabel("$C_3$ Leaf Assimilation $A_{net}$ ($\\mu\\mathrm{mol\\,m^{-2}\\,s^{-1}}$)", color=FOREST)
    l1, lb1 = ax.get_legend_handles_labels()
    l2, lb2 = ax2.get_legend_handles_labels()
    ax.legend(l1 + l2, lb1 + lb2, loc="upper left", fontsize=7.4)
    style_ax(ax)

    # (D) Kleiber M^(3/4) Metabolic Scaling & M^0 Lifetime Heartbeat Invariant
    ax = axes[1, 1]
    kl = phy["kleiber_allometry"]
    masses = np.array([x["mass_kg"] for x in kl])
    bmr = np.array([x["bmr_watts"] for x in kl])
    beats = np.array([x["lifetime_heartbeats"] for x in kl]) / 1e9
    ax.loglog(masses, bmr, color=COBALT, lw=2.4, marker="o", ms=5.5, label="Basal Metabolic Rate $\\propto M^{3/4}$ (W)")
    ax2 = ax.twinx()
    ax2.semilogx(masses, beats, color=VERMILION, lw=2.2, ls="--", marker="s", ms=5.0,
                 label="Lifetime Heartbeats $\\propto M^0$ (billions)")
    ax2.set_ylim(0.5, 2.5)
    ax2.set_ylabel("Lifetime Heartbeats ($\\times 10^9$)", color=VERMILION)
    ax2.tick_params(axis="y", colors=VERMILION)
    ax2.spines["top"].set_visible(False)
    ax.set_title("D. Kleiber-WBE Allometry: Mouse (20 g) to Blue Whale (100 t)")
    ax.set_xlabel("Mammalian Body Mass $M$ (kg, log scale)")
    ax.set_ylabel("Basal Metabolic Rate (W, log scale)", color=COBALT)
    l1, lb1 = ax.get_legend_handles_labels()
    l2, lb2 = ax2.get_legend_handles_labels()
    ax.legend(l1 + l2, lb1 + lb2, loc="upper left", fontsize=7.8)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=4.2, h_pad=2.2)
    fig.savefig(OUT_DIR / "fig4_air_sea_and_coupled_planetary_carbon.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig5_rosetta_atlas(be0: dict, aes_cat: dict) -> None:
    fig, axes = plt.subplots(1, 2, figsize=(13.6, 5.8), dpi=220, gridspec_kw={"width_ratios": [1.42, 1.0]})
    fig.suptitle(
        "Cross-Domain Ten-Fiber Structural Signatures and Multi-Language Compiler Fidelity",
        fontsize=13.2, fontweight="bold", color=INK, y=0.975,
    )

    # (A) Heatmap of 10 Life-Earth systems + 6 Humanities systems across 10 Rosetta fibers
    ax = axes[0]
    life_rows = be0["rosetta_life_earth"]
    hum_rows = aes_cat["rosetta_systems"][:6]
    rows = life_rows + hum_rows
    mat = np.array([r["fibers"] for r in rows])
    fiber_labels = ["Gradient", "Holonomy", "Order", "Syntax", "Metric", "Degeneracy", "Fisher", "Large Dev.", "Memory", "Modular"]
    row_labels = [
        "Toggle Switch (Cell)", "MAPK Cascade (Cell)", "Bioenergetics FBA (Cell)", "Mitotic Cycle (Cell)",
        "Scott-Hwa Laws (Microbe)", "Aitchison Simplex (Microbe)", "Murray Vessels (Physiol.)",
        "C3 Leaf Flux (Physiol.)", "COARE 3.5 Flux (Air-Sea)", "JONSWAP Waves (Air-Sea)",
        "Coltrane Cycle (PL)^3 (Music)", "Syntonic Pump (LR)^4 PL (Music)",
        "Palestrina Braid D3 (Counterpoint)", "Meantone Wolf Fifth (Tuning)",
        "Bembe Rhythm E(7,12) (Rhythm)", "Aesthetic Quotient Tower (Aesth.)",
    ]
    im = ax.imshow(mat, cmap="YlGnBu", aspect="auto", vmin=0.0, vmax=1.0)
    ax.set_xticks(range(len(fiber_labels)))
    ax.set_xticklabels(fiber_labels, rotation=32, ha="right", fontsize=8.4)
    ax.set_yticks(range(len(rows)))
    ax.set_yticklabels(row_labels, fontsize=8.0)
    ax.axhline(len(life_rows) - 0.5, color=VERMILION, lw=1.8, ls="--")
    cb = fig.colorbar(im, ax=ax, fraction=0.035, pad=0.025)
    cb.set_label("Normalized Fiber Energy", fontsize=8.5)
    ax.set_title("A. Ten-Fiber Signature (Natural Sciences vs. Humanities)")

    # (B) Compilation Architecture Benchmark across 34-System Corpus
    ax = axes[1]
    archs = be0["rosetta_architectures_34"]
    pretty_arch = {
        "Direct_O_C42": "Direct\nPairwise",
        "Hub_IR1_Field": "Hub:\nField IR",
        "Hub_IR2_Lang": "Hub:\nLang IR",
        "Hub_IR3_Info": "Hub:\nInfo IR",
        "Hub_IR4_Spec": "Hub:\nSpec IR",
        "Hybrid_MCF_IR": "Hybrid\nMCF-IR",
    }
    names = [pretty_arch.get(a["arch_name"], a["arch_name"]) for a in archs]
    fids = [a["mean_pairwise_fidelity"] for a in archs]
    cocs = [a["mean_triangle_cocycle"] for a in archs]
    x = np.arange(len(archs))
    bars = ax.bar(x - 0.18, fids, width=0.35, color=COBALT, label="Mean Pairwise Fidelity")
    ax.bar(x + 0.18, cocs, width=0.35, color=VERMILION, label="Mean Triangle Cocycle Loss")
    bars[-1].set_color(FOREST)
    for idx, val in enumerate(fids):
        ax.text(idx - 0.18, val + 0.02, f"{val:.2f}", ha="center", va="bottom", fontsize=7.6, color=INK)
    ax.text(len(archs) - 1 + 0.09, 0.02, "0.00", ha="left", va="bottom", fontsize=7.2, color=VERMILION, fontweight="bold")
    ax.set_xlim(-0.55, len(archs) - 0.35)
    ax.set_xticks(x)
    ax.set_xticklabels(names, fontsize=8.0)
    ax.set_ylim(0.0, 1.15)
    ax.set_ylabel("Normalized Metric (0 to 1)")
    ax.set_title("B. Four-Language Compiler Fidelity")
    ax.legend(loc="upper left", fontsize=8.0)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.935], w_pad=4.4)
    fig.savefig(OUT_DIR / "fig5_unified_rosetta_34_systems_and_aesthesis.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig6_planetary_climate(pc: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.2, 8.6), dpi=220)
    fig.suptitle(
        "Coupled Carbon-Climate Feedback, ENSO Recharge Cycles, and Moist Convection",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) Coupled Ocean-Atmosphere Carbon Pulse
    ax = axes[0, 0]
    cc = pc["coupled_carbon"]
    ax.plot(cc["year"], cc["pco2_coupled"], color=VERMILION, lw=2.5,
            label=f"Coupled + Takahashi thermal ($200\\,\\mathrm{{y}}$: {cc['final_pco2_coupled']:.0f} ppm)")
    ax.plot(cc["year"], cc["pco2_fixedT"], color=COBALT, lw=2.2, ls="--",
            label=f"Fixed-T ocean ($200\\,\\mathrm{{y}}$: {cc['final_pco2_fixedT']:.0f} ppm)")
    ax.axvline(100.0, color=MUTED, lw=1.2, ls=":")
    ax.text(103, 320, "Zero Emissions\n(ZEC phase)", fontsize=8.0, color=MUTED)
    ax.set_title("A. Coupled Three-Box Ocean-Atmosphere Carbon Pulse")
    ax.set_xlabel("Simulation Year (10 PgC/yr Pulse for 100 yr)")
    ax.set_ylabel("Atmospheric $p\\mathrm{CO}_2$ (ppm)")
    ax.set_ylim(260, 715)
    ax.legend(loc="upper left", fontsize=7.8)
    style_ax(ax)

    # (B) Jin (1997) ENSO Recharge-Discharge Oscillator
    ax = axes[0, 1]
    en = pc["enso"]
    ax.plot(en["t_yr"], en["T_E_K"], color=VERMILION, lw=2.4,
            label=f"Eastern Pacific SST $T_E$ (period = {en['estimated_period_yr']:.2f} yr)")
    ax.plot(en["t_yr"], np.array(en["h_W_m"]) / 10.0, color=COBALT, lw=2.0, ls="--",
            label=f"Thermocline $h_W / 10$ (leads {en['hw_lead_months']:.0f} mo, $r={en['quadrature_corr']:.2f}$)")
    ax.axhline(0.0, color=MUTED, lw=0.9, ls=":")
    ax.set_ylim(-3.1, 3.6)
    ax.set_title(f"B. Jin (1997) ENSO Recharge-Discharge ($\\mu_B={en['mu_bjerknes']:.2f} > \\mu_c={en['critical_mu_c']:.2f}$)")
    ax.set_xlabel("Time (years)")
    ax.set_ylabel("Anomaly ($^\\circ\\mathrm{C}$ or $10\\,\\mathrm{m}$)")
    ax.legend(loc="upper right", fontsize=7.8)
    style_ax(ax)

    # (C) 400-kyr Milankovitch 65N Summer Solstice Insolation
    ax = axes[1, 0]
    ml = pc["milankovitch"]
    ax.plot(ml["t_kyr"], ml["insolation_65N"], color=OCHRE, lw=2.1, label="65°N Summer Solstice $Q_{65N}$")
    ax.axvline(-127.0, color=VERMILION, lw=1.3, ls="--", label=f"Eemian (-127 ka: {ml['q65_eemian']:.0f} W/m$^2$)")
    ax.axvline(-21.0, color=COBALT, lw=1.3, ls=":", label=f"LGM (-21 ka: {ml['q65_lgm']:.0f} W/m$^2$)")
    ax.axvline(-10.5, color=FOREST, lw=1.3, ls="-.", label=f"Mid-Holocene (-10.5 ka: {ml['q65_holocene']:.0f} W/m$^2$)")
    ax.set_ylim(425, 612)
    ax.set_title("C. Berger (1978) / Milankovitch 400-kyr 65°N Insolation")
    ax.set_xlabel("Time Before Present (kyr)")
    ax.set_ylabel("65°N June Solstice Insolation ($\\mathrm{W/m^2}$)")
    ax.legend(loc="upper left", ncol=2, fontsize=7.2)
    style_ax(ax)

    # (D) Moist Atmospheric Sounding (CAPE) & Ekman Boundary Layer Hodograph Inset
    ax = axes[1, 1]
    ms = pc["moist_sounding"]
    ek = pc["ekman_spiral"]
    env_c = np.array(ms["env_Tv_K"]) - 273.15
    par_c = np.array(ms["parcel_Tv_K"]) - 273.15
    pres = np.array(ms["pressure_hPa"])
    ax.plot(env_c, pres, color=COBALT, lw=2.3, label="Environment $T_{v,e}$")
    ax.plot(par_c, pres, color=VERMILION, lw=2.3, ls="--", label=f"Lifted Parcel $T_{{v,p}}$ (CAPE={ms['cape_J_kg']:.0f} J/kg)")
    ax.fill_betweenx(pres, env_c, par_c, where=(par_c > env_c), color="#FDBA74", alpha=0.40, label="Positive Buoyancy (CAPE)")
    ax.invert_yaxis()
    ax.set_xlim(-80, 66)
    ax.set_title("D. Moist Parcel Ascent (CAPE) and Ekman 45° Spiral")
    ax.set_xlabel("Virtual Temperature $T_v$ ($^\\circ\\mathrm{C}$)")
    ax.set_ylabel("Pressure (hPa, inverted)")
    ax.legend(loc="lower left", fontsize=7.6)
    style_ax(ax)

    # Clean inset showing Ekman boundary layer spiral hodograph (u vs v) with wide curve clearance
    ins = ax.inset_axes([0.64, 0.62, 0.33, 0.31])
    ins.set_facecolor("white")
    ins.plot(ek["u_m_s"], ek["v_m_s"], color=TEAL, lw=2.2)
    ins.scatter([0], [0], color=VERMILION, s=22, zorder=5)
    ins.axhline(0, color=MUTED, lw=0.6, ls=":")
    ins.set_title(f"Ekman 45° ($D_E$={ek['ekman_depth_m']:.0f} m)", fontsize=7.3, pad=3)
    ins.set_xlabel("$u$ (m/s)", fontsize=6.8)
    ins.set_ylabel("$v$ (m/s)", fontsize=6.8)
    ins.tick_params(labelsize=6.6)
    ins.grid(True, alpha=0.5)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=2.8)
    fig.savefig(OUT_DIR / "fig6_planetary_climate_enso_milankovitch_cape.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig7_emergence_earth(em: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.6, 8.6), dpi=220)
    fig.suptitle(
        "Morphogenetic Patterning, Marine Acidification, Crustal Isostasy, and Chaos",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) Turing Gierer-Meinhardt 1D Stripes vs Equal-Diffusivity Flat Control
    ax = axes[0, 0]
    tu = em["turing"]
    ax.plot(tu["x"], tu["u_turing"], color=VERMILION, lw=2.5,
            label=f"Turing unstable ($D_v=50 D_u$, {int(tu['peak_count'])} stripes, $\\lambda_T={tu['wavelength_L']:.2f}$)")
    ax.plot(tu["x"], tu["u_equal_diff"], color=COBALT, lw=2.1, ls="--",
            label="Equal diffusivity ($D_v = D_u$, homogeneous decay)")
    ax.set_title("A. Turing (1952) / Gierer-Meinhardt Morphogen Patterning")
    ax.set_xlabel("Spatial Coordinate $x$ (dimensionless)")
    ax.set_ylabel("Activator Concentration $u(x)$")
    ax.set_ylim(0, max(tu["u_turing"]) * 1.25)
    ax.legend(loc="upper right", fontsize=7.8)
    style_ax(ax)

    # (B) Marine Carbonate Ocean Acidification (pH, Omega_arag, Revelle factor)
    ax = axes[0, 1]
    oa = em["ocean_acidification"]
    ax.plot(oa["dic_umol_kg"], oa["pH_total"], color=COBALT, lw=2.5, label="Seawater $\\mathrm{pH}_T$ (total scale)")
    ax.set_ylabel("Seawater $\\mathrm{pH}_T$", color=COBALT)
    ax.tick_params(axis="y", colors=COBALT)
    ax2 = ax.twinx()
    ax2.plot(oa["dic_umol_kg"], oa["omega_aragonite"], color=VERMILION, lw=2.3, ls="--",
             label="Aragonite Saturation $\\Omega_{\\mathrm{arag}}$")
    ax2.axhline(1.0, color=MUTED, lw=1.0, ls=":")
    ax2.set_ylabel("Aragonite Saturation $\\Omega_{\\mathrm{arag}}$", color=VERMILION)
    ax2.tick_params(axis="y", colors=VERMILION)
    ax2.spines["top"].set_visible(False)
    ax.set_title("B. Marine Carbonate Ocean Acidification (TA = 2300 $\\mu$mol/kg)")
    ax.set_xlabel("Dissolved Inorganic Carbon DIC ($\\mu$mol/kg)")
    l1, lb1 = ax.get_legend_handles_labels()
    l2, lb2 = ax2.get_legend_handles_labels()
    ax.legend(l1 + l2, lb1 + lb2, loc="upper right", fontsize=7.8)
    style_ax(ax)

    # (C) SOFAR Deep Sound Channel Profile & Airy Isostasy Callout
    ax = axes[1, 0]
    sf = em["sofar_and_isostasy"]
    ax.plot(sf["sound_speed_m_s"], sf["depth_m"], color=TEAL, lw=2.6, label="Mackenzie (1981) Sound Speed $c(z)$")
    idx_min = int(np.argmin(sf["sound_speed_m_s"]))
    ax.scatter([sf["sound_speed_m_s"][idx_min]], [sf["depth_m"][idx_min]], color=VERMILION, s=65, zorder=5,
               label=f"SOFAR Axis: {sf['sound_speed_m_s'][idx_min]:.1f} m/s at {sf['depth_m'][idx_min]:.0f} m")
    ax.invert_yaxis()
    ax.set_xlim(1473, 1564)
    ax.set_title("C. Ocean SOFAR Acoustic Waveguide and Airy Crustal Isostasy")
    ax.set_xlabel("Seawater Sound Speed $c(z)$ (m/s)")
    ax.set_ylabel("Ocean Depth $z$ (m, inverted)")
    ax.text(0.03, 0.06,
            f"Airy 5 km Himalaya root: {sf['himalaya_root_m']/1000:.1f} km\n"
            f"Airy 4 km abyss anti-root: {sf['abyss_antiroot_m']/1000:.2f} km\n"
            f"WGS84 $g_{{\\mathrm{{pole}}}} - g_{{\\mathrm{{eq}}}}$: {(sf['wgs84_g_pole']-sf['wgs84_g_eq'])*1e5:.0f} mGal",
            transform=ax.transAxes, fontsize=7.6, bbox=dict(boxstyle="round,pad=0.35", fc=CALLOUT_BG, ec="#CBD5E1"))
    ax.legend(loc="center right", fontsize=7.4, framealpha=1.0, facecolor="white")
    style_ax(ax)

    # (D) Ricker Period-Doubling Route to Chaos + Lyapunov Exponent
    ax = axes[1, 1]
    ec = em["ecology_emergence"]
    ax.scatter(ec["ricker_r"], ec["ricker_s"], s=1.8, color=INK, alpha=0.55, label="Ricker Attractor $S_t / K$")
    ax2 = ax.twinx()
    ax2.plot(ec["ricker_lyap_r"], ec["ricker_lyap"], color=VERMILION, lw=1.8, ls="--", label="Lyapunov Exponent $\\lambda$")
    ax2.axhline(0.0, color=MUTED, lw=0.9, ls=":")
    ax2.set_ylabel("Lyapunov Exponent $\\lambda$", color=VERMILION)
    ax2.tick_params(axis="y", colors=VERMILION)
    ax2.spines["top"].set_visible(False)
    ax.set_title("D. Ricker Stock-Recruitment Period Doubling and Chaos")
    ax.set_xlabel("Intrinsic Growth Rate $r$")
    ax.set_ylabel("Normalized Spawner Biomass $S_t / K$")
    l1, lb1 = ax.get_legend_handles_labels()
    l2, lb2 = ax2.get_legend_handles_labels()
    ax.legend(l1 + l2, lb1 + lb2, loc="upper left", fontsize=7.8)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=3.6, h_pad=2.2)
    fig.savefig(OUT_DIR / "fig7_emergence_turing_acidification_isostasy_ecology.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig8_demography_and_worlds(dw: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.6, 8.6), dpi=220)
    fig.suptitle(
        "Demographic Laws, Migration Schedules, and Comparative Planetary Worlds",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) Gompertz-Makeham Survival & Death Density with exact modal age
    ax = axes[0, 0]
    mo = dw["mortality"]
    ax.plot(mo["ages"], mo["survival"], color=COBALT, lw=2.5,
            label=f"Survival $S(x)$ ($e_0 = {mo['e0_yr']:.1f}$ yr, $H = {mo['keyfitz_H']:.3f}$)")
    ax.plot(mo["ages"], np.array(mo["density"]) * 15.0, color=VERMILION, lw=2.2, ls="--",
            label=f"Scaled Death Density $15\\,f(x)$")
    ax.axvline(mo["pure_gompertz_modal_age"], color=FOREST, lw=1.4, ls=":",
               label=f"Exact Modal Age $x_{{\\mathrm{{mode}}}} = {mo['pure_gompertz_modal_age']:.1f}$ yr")
    ax.set_title("A. Gompertz-Makeham Survival and Modal Senescence")
    ax.set_xlabel("Age $x$ (years)")
    ax.set_ylabel("Probability / Scaled Density")
    ax.set_ylim(-0.03, 1.18)
    ax.legend(loc="center left", fontsize=7.5)
    style_ax(ax)

    # (B) Rogers-Castro 9-Parameter Migration Schedule & Kitagawa Simpson's-Paradox Callout
    ax = axes[0, 1]
    km = dw["kitagawa_migration"]
    ax.plot(km["mig_ages"], km["mig_rates"], color=TEAL, lw=2.5,
            label=f"Rogers-Castro 9-param (GMR = {km['gmr']:.2f})")
    ax.fill_between(km["mig_ages"], 0, km["mig_rates"], color=TEAL, alpha=0.12)
    ax.axvline(km["labor_peak_exact"], color=VERMILION, lw=1.4, ls="--",
               label=f"Exact Labor Peak = {km['labor_peak_exact']:.1f} yr")
    ax.set_title("B. Rogers-Castro Migration and Kitagawa Decomposition")
    ax.set_xlabel("Age $x$ (years)")
    ax.set_ylabel("Annual Migration Rate $m(x)$")
    ax.set_ylim(0.0, 0.048)
    ax.text(0.46, 0.44,
            f"Kitagawa Simpson's Paradox:\n"
            f"Crude $\\Delta R = {km['total_difference']*1000:+.2f}$ /1k\n"
            f"Rate effect $= {km['rate_effect']*1000:+.2f}$ /1k\n"
            f"Comp. effect $= {km['composition_effect']*1000:+.2f}$ /1k\n"
            f"Residual $= {km['identity_residual']:.1e}$",
            transform=ax.transAxes, fontsize=7.6, bbox=dict(boxstyle="round,pad=0.35", fc=CALLOUT_BG, ec="#CBD5E1"))
    ax.legend(loc="upper right", fontsize=7.5)
    style_ax(ax)

    # (C) Two-Layer Planetary MoIF & Central Hydrostatic Pressure vs Core Fraction f
    ax = axes[1, 0]
    pi = dw["planetary_interiors"]
    ax.plot(pi["f_grid"], pi["moif_grid"], color=COBALT, lw=2.6, label="Differentiated $\\mathrm{MoIF} = I/(MR^2)$")
    ax.axhline(0.400, color=MUTED, lw=1.2, ls=":", label="Homogeneous Sphere ($2/5 = 0.400$)")
    ax.scatter([pi["core_fraction_f"]], [pi["moif"]], color=VERMILION, s=65, zorder=5,
               label=f"Earth ($f={pi['core_fraction_f']:.2f}$, $\\mathrm{{MoIF}}={pi['moif']:.3f}$)")
    ax.set_ylabel("Moment-of-Inertia Factor $I/(MR^2)$", color=COBALT)
    ax.tick_params(axis="y", colors=COBALT)
    ax.set_ylim(0.320, 0.462)
    ax2 = ax.twinx()
    ax2.plot(pi["f_grid"], pi["pc_gpa_grid"], color=OCHRE, lw=2.0, ls="--", label="Central Pressure $P_c$ (GPa)")
    ax2.set_ylim(100.0, 740.0)
    ax2.set_ylabel("Central Hydrostatic Pressure $P_c$ (GPa)", color=OCHRE)
    ax2.tick_params(axis="y", colors=OCHRE)
    ax2.spines["top"].set_visible(False)
    ax.set_title("C. Differentiated Planetary MoIF and Hydrostatic Core")
    ax.set_xlabel("Core Radius Fraction $f = R_c / R$")
    l1, lb1 = ax.get_legend_handles_labels()
    l2, lb2 = ax2.get_legend_handles_labels()
    ax2.legend(l1 + l2, lb1 + lb2, loc="upper left", fontsize=7.2, framealpha=1.0, facecolor="white")
    style_ax(ax)

    # (D) Comparative Planetary Eddington Gray Greenhouse & Jeans Thermal Escape
    ax = axes[1, 1]
    pa = dw["planetary_atmospheres"]
    worlds = ["Mars", "Earth", "Venus", "Titan"]
    x = np.arange(len(worlds))
    b1 = ax.bar(x - 0.18, pa["worlds_Teq"], width=0.35, color=COBALT, label="Radiative Equilibrium $T_{\\mathrm{eq}}$")
    b2 = ax.bar(x + 0.18, pa["worlds_Tsfc"], width=0.35, color=VERMILION, label="Eddington Greenhouse $T_{\\mathrm{sfc}}$")
    for idx in range(len(worlds)):
        ax.text(idx - 0.18, pa["worlds_Teq"][idx] + 12, f"{pa['worlds_Teq'][idx]:.0f}", ha="center", va="bottom", fontsize=7.4, color=COBALT)
        ax.text(idx + 0.18, pa["worlds_Tsfc"][idx] + 12, f"{pa['worlds_Tsfc'][idx]:.0f}", ha="center", va="bottom", fontsize=7.4, color=VERMILION)
    ax.set_xticks(x)
    ax.set_xticklabels(worlds, fontsize=9.0)
    ax.set_ylim(0, 860)
    ax.set_ylabel("Temperature (K)")
    ax.set_title("D. Comparative Eddington Greenhouse and Jeans Escape")
    ax.text(0.03, 0.50,
            f"Jeans Escape $\\lambda_J$ (Earth 1000 K):\n"
            f"$\\mathrm{{H}}_2$: {pa['jeans_lambda_H2']:.1f} (escapes)\n"
            f"$\\mathrm{{N}}_2$: {pa['jeans_lambda_N2']:.0f} (retained)\n"
            f"Titan $\\mathrm{{N}}_2$ (150 K): {pa['titan_jeans_lambda_N2']:.0f} (retained)\n"
            f"Io tidal flux: {pi['io_tidal_flux_W_m2']:.2f} $\\mathrm{{W/m^2}}$",
            transform=ax.transAxes, fontsize=7.4, bbox=dict(boxstyle="round,pad=0.35", fc=CALLOUT_BG, ec="#CBD5E1"))
    ax.legend(loc="upper left", fontsize=7.5)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=3.8, h_pad=2.2)
    fig.savefig(OUT_DIR / "fig8_demography_and_planetary_worlds.png", dpi=220, facecolor="white")
    plt.close(fig)


def make_fig9_mechanics_and_precision(mp: dict) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(12.6, 8.6), dpi=220)
    fig.suptitle(
        "Molecular Motors, Second-Law Exergy, Accelerating Failure, and Radiative Precision",
        fontsize=13.5, fontweight="bold", color=INK, y=0.975,
    )

    # (A) Kinesin-1 Brownian-Ratchet Load-Velocity & Mechanical Power (zW)
    ax = axes[0, 0]
    bm = mp["biomechanics"]
    ax.plot(bm["force_pN"], bm["velocity_nm_s"], color=COBALT, lw=2.5, label="Motor Velocity $v(F)$ (nm/s)")
    ax.plot(bm["force_pN"], np.array(bm["power_aW"]) * 1000.0, color=FOREST, lw=2.2, ls="--",
            label=f"Mechanical Power (peak {bm['peak_power_aW']*1000:.0f} zW)")
    ax.axhline(0.0, color=MUTED, lw=0.9, ls=":")
    ax.axvline(bm["stall_force_pN"], color=VERMILION, lw=1.4, ls="--",
               label=f"Exact Stall $F_{{\\mathrm{{stall}}}} = {bm['stall_force_pN']:.2f}$ pN")
    ax.set_title("A. Kinesin-1 Brownian-Ratchet Load-Velocity Curve")
    ax.set_xlabel("Opposing Load Force $F$ (pN)")
    ax.set_ylabel("Velocity (nm/s) / Power (zW)")
    ax.set_ylim(-110, 930)
    ax.legend(loc="upper center", bbox_to_anchor=(0.48, 0.98), fontsize=7.4, framealpha=1.0, facecolor="white")
    style_ax(ax)

    # (B) Second-Law Exergy Comparison & Closed-Loop Recycling Retention Multiplier
    ax = axes[0, 1]
    ex = mp["exergy_circularity"]
    ax.plot(ex["r_grid"], ex["mult_grid"], color=TEAL, lw=2.6, label="Closed-Loop Multiplier $1/(1-r)$")
    ax.scatter([ex["recycling_yield_r"]], [ex["cycle_multiplier"]], color=VERMILION, s=65, zorder=5,
               label=f"$r = {ex['recycling_yield_r']:.2f} \\Rightarrow {ex['cycle_multiplier']:.1f}\\times$ lives")
    ax.set_title("B. Geometric Material Circularity and Second-Law Exergy")
    ax.set_xlabel("Closed-Loop Recycling Retention Yield $r$")
    ax.set_ylabel("Expected Service Lives per Extraction")
    ax.set_ylim(0.5, 11.2)
    ax.text(0.04, 0.36,
            f"Winter Space Heating ($22^\\circ$C vs. $0^\\circ$C):\n"
            f"95% Gas Furnace $\\psi = {ex['furnace_psi']*100:.1f}\\%$\n"
            f"Heat Pump (COP=4) $\\psi = {ex['heat_pump_psi']*100:.1f}\\%$\n"
            f"Carnot $\\mathrm{{COP}}_{{\\max}} = {ex['carnot_cop']:.1f}$",
            transform=ax.transAxes, fontsize=7.5, bbox=dict(boxstyle="round,pad=0.35", fc=CALLOUT_BG, ec="#CBD5E1"))
    ax.legend(loc="upper left", fontsize=7.5)
    style_ax(ax)

    # (C) Fukuzono-Voight Inverse-Velocity Failure Early Warning
    ax = axes[1, 0]
    wn = mp["warning"]
    ax.plot(wn["t"], wn["inv_v"], color=PLUM, lw=2.5, label="Inverse Velocity $1/v(t) = A(t_f - t)$")
    ax.plot([wn["t"][-1], wn["predicted_tf"]], [wn["inv_v"][-1], 0.0], color=VERMILION, lw=1.8, ls="--",
            label=f"OLS Zero-Crossing $t_f = {wn['predicted_tf']:.1f}$ ($R^2 = {wn['r_squared']:.4f}$)")
    ax.scatter([wn["predicted_tf"]], [0.0], color=VERMILION, s=60, zorder=5)
    ax.set_title("C. Fukuzono-Voight Inverse-Velocity Failure Forecast")
    ax.set_xlabel("Monitoring Time $t$ (days)")
    ax.set_ylabel("Inverse Creep Velocity $1 / v(t)$")
    ax.set_xlim(0.0, wn["predicted_tf"] * 1.08)
    ax.set_ylim(-0.35, max(wn["inv_v"]) * 1.18)
    ax.legend(loc="upper right", fontsize=7.5)
    style_ax(ax)

    # (D) N-Layer Gray Greenhouse Stack & Structural/Geodetic Verification Summary
    ax = axes[1, 1]
    sp = mp["structures_and_precision"]
    ax.plot(sp["rad_N"], sp["rad_Tsfc_grid"], color=VERMILION, lw=2.5, marker="o", ms=5.0,
            label="Exact $N$-Layer $T_{\\mathrm{sfc}} = (N+1)^{1/4} T_{\\mathrm{eq}}$")
    ax.axhline(255.0, color=MUTED, lw=1.0, ls=":", label="Bare Radiative $T_{\\mathrm{eq}} = 255$ K")
    ax.set_title("D. N-Layer Radiative Stack and Precision Verification")
    ax.set_xlabel("Opaque Infrared Atmospheric Layer Count $N$")
    ax.set_ylabel("Surface Equilibrium Temperature $T_{\\mathrm{sfc}}$ (K)")
    ax.set_ylim(235, 485)
    ax.text(0.36, 0.17,
            f"2D Truss Clapeyron res: {sp['clapeyron_residual_J']:.1e} J\n"
            f"Tokyo-SF GC saves: {sp['gc_savings_km']:.0f} km vs. Rhumb\n"
            f"Myhre $2\\times\\mathrm{{CO}}_2$: {sp['myhre_2xco2_W_m2']:.2f} $\\mathrm{{W/m^2}}$\n"
            f"WGS84 $b = {sp['wgs84_b_m']/1000:.3f}$ km",
            transform=ax.transAxes, fontsize=7.4, bbox=dict(boxstyle="round,pad=0.35", fc=CALLOUT_BG, ec="#CBD5E1"))
    ax.legend(loc="upper left", fontsize=7.5)
    style_ax(ax)

    fig.tight_layout(rect=[0, 0.01, 1, 0.945], w_pad=3.2, h_pad=2.2)
    fig.savefig(OUT_DIR / "fig9_mechanics_exergy_trusses_and_precision.png", dpi=220, facecolor="white")
    plt.close(fig)


def main() -> int:
    apply_style()
    cell = mle.cell_lab(o2_cap=6.0, dhodh_activity=0.10, uridine_salvage=0.0)
    cell_arr = mle.cell_lab(checkpoint_inhibition=2.0)
    mic = mle.microbe_lab()
    phy = mle.physiology_lab(murray_gamma=3.0, generations=4, use_fahraeus=0)
    sea = mle.air_sea_lab(u10_m_s=12.0, sst_C=20.0, air_temp_C=18.0, fetch_km=150.0, wave_period_s=10.0)
    be0 = mle.biosphere_earth(warming_dT_C=0.0)
    be4 = mle.biosphere_earth(warming_dT_C=4.0)
    pc = mle.planetary_climate(emission_PgC_yr=10.0, mu_bjerknes=0.72, sfc_temp_C=27.0, dewpoint_dep_C=6.5, ekman_lat_deg=45.0)
    em = mle.emergence_earth()
    dw = mle.demography_worlds()
    mp = mle.mechanics_precision()
    eng = aes.AesthesisEngine()
    try:
        aes_cat = eng.catalog()
    finally:
        eng.close()

    make_fig1_cell_biology(cell, cell_arr)
    make_fig2_microbiology(mic)
    make_fig3_physiology(phy)
    make_fig4_air_sea_and_biosphere(sea, be0, be4, phy)
    make_fig5_rosetta_atlas(be0, aes_cat)
    make_fig6_planetary_climate(pc)
    make_fig7_emergence_earth(em)
    make_fig8_demography_and_worlds(dw)
    make_fig9_mechanics_and_precision(mp)

    summary = {
        "cell_biology": {
            "mapk_hill_tiers": [cell["mapk"]["hill_tier1"], cell["mapk"]["hill_tier2"], cell["mapk"]["hill_tier3"]],
            "hh_spikes": int(cell["hodgkin_huxley"]["spike_count"]),
            "cell_cycle_period_min": cell["cell_cycle"]["mean_cycle_period_min"],
            "fba_atp_aerobic": cell["metabolism_fba"]["atp_yield"],
            "dhodh_utp_mM": cell["pyrimidine_5prime_bridge"]["steady_utp_mM"],
            "dhodh_p_escape": cell["pyrimidine_5prime_bridge"]["p_escape"],
        },
        "microbiology": {
            "chemostat_D_opt": mic["chemostat"]["D_optimal"],
            "scott_hwa_lambda": mic["scott_hwa"]["growth_rate_per_hr"],
            "luria_delbruck_fano": mic["luria_delbruck"]["fano_factor"],
            "msw_range_ug_mL": [mic["antibiotic_msw"]["msc_ug_mL"], mic["antibiotic_msw"]["mpc_ug_mL"]],
        },
        "physiology": {
            "murray_gamma_fit": phy["vascular_tree"]["fitted_murray_exponent"],
            "murray_shear_cv": phy["vascular_tree"]["shear_stress_cv"],
            "windkessel_sys_dia_map": [
                phy["windkessel"]["systolic_mmHg"],
                phy["windkessel"]["diastolic_mmHg"],
                phy["windkessel"]["mean_arterial_mmHg"],
            ],
            "kleiber_lifetime_heartbeats": phy["kleiber_allometry"][3]["lifetime_heartbeats"],
        },
        "air_sea_and_biosphere": {
            "coare_tau_N_m2": sea["coare35_point"]["wind_stress_N_m2"],
            "coare_evap_mm_day": sea["coare35_point"]["evaporation_mm_day"],
            "weiss_K0_20C": sea["coare35_point"]["co2_K0_mol_L_atm"],
            "jonswap_Hs_m": sea["waves_spectrum"]["Hs_jonswap_m"],
            "leaf_A_420ppm_0C": be0["at_420ppm"]["leaf_A_net_umol_m2_s"],
            "ocean_uptake_420ppm_0C": be0["at_420ppm"]["ocean_uptake_umol_m2_s"],
            "ocean_uptake_420ppm_4C": be4["at_420ppm"]["ocean_uptake_umol_m2_s"],
        },
        "planetary_climate": {
            "coupled_200y_pco2_ppm": pc["coupled_carbon"]["final_pco2_coupled"],
            "coupled_200y_dT_K": pc["coupled_carbon"]["final_dT_K"],
            "carbon_mass_error_PgC": pc["coupled_carbon"]["max_carbon_mass_error_PgC"],
            "enso_period_yr": pc["enso"]["estimated_period_yr"],
            "enso_hw_lead_months": pc["enso"]["hw_lead_months"],
            "milankovitch_65N_now_hol_lgm_eem": [
                pc["milankovitch"]["q65_now"],
                pc["milankovitch"]["q65_holocene"],
                pc["milankovitch"]["q65_lgm"],
                pc["milankovitch"]["q65_eemian"],
            ],
            "moist_cape_J_kg": pc["moist_sounding"]["cape_J_kg"],
            "ekman_depth_m": pc["ekman_spiral"]["ekman_depth_m"],
        },
        "emergence_earth": {
            "turing_peaks": int(em["turing"]["peak_count"]),
            "seg_clock_period_min": em["turing"]["seg_clock_period_min"],
            "ocean_pH_preind_to_acid": [em["ocean_acidification"]["pH_total"][5], em["ocean_acidification"]["pH_total"][23]],
            "ocean_revelle_preind_to_acid": [em["ocean_acidification"]["revelle_factor"][5], em["ocean_acidification"]["revelle_factor"][23]],
            "himalaya_airy_root_m": em["sofar_and_isostasy"]["himalaya_root_m"],
            "schaefer_msy": em["ecology_emergence"]["schaefer_msy"],
            "hawk_dove_ess_p": em["ecology_emergence"]["hawk_dove_ess_p"],
        },
        "demography_and_planetary_worlds": {
            "gompertz_e0_yr": dw["mortality"]["e0_yr"],
            "gompertz_modal_age": dw["mortality"]["pure_gompertz_modal_age"],
            "keyfitz_H": dw["mortality"]["keyfitz_H"],
            "kitagawa_simpsons_paradox": dw["kitagawa_migration"]["simpsons_paradox"],
            "rogers_castro_labor_peak": dw["kitagawa_migration"]["labor_peak_exact"],
            "earth_two_layer_moif": dw["planetary_interiors"]["moif"],
            "io_tidal_flux_W_m2": dw["planetary_interiors"]["io_tidal_flux_W_m2"],
            "earth_eddington_Tsfc_K": dw["planetary_atmospheres"]["T_sfc_K"],
            "earth_jeans_H2_vs_N2": [dw["planetary_atmospheres"]["jeans_lambda_H2"], dw["planetary_atmospheres"]["jeans_lambda_N2"]],
        },
        "mechanics_and_precision": {
            "kinesin_stall_pN": mp["biomechanics"]["stall_force_pN"],
            "furnace_vs_hp_psi": [mp["exergy_circularity"]["furnace_psi"], mp["exergy_circularity"]["heat_pump_psi"]],
            "circularity_80_multiplier": mp["exergy_circularity"]["cycle_multiplier"],
            "fukuzono_predicted_tf": mp["warning"]["predicted_tf"],
            "truss_clapeyron_residual_J": mp["structures_and_precision"]["clapeyron_residual_J"],
            "tokyo_sf_gc_savings_km": mp["structures_and_precision"]["gc_savings_km"],
            "myhre_2xco2_W_m2": mp["structures_and_precision"]["myhre_2xco2_W_m2"],
        },
    }
    (OUT_DIR / "experiment_summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("GENERATED_9_PUBLICATION_PLATES_AND_SUMMARY")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
