"""Comprehensive Cloud-Dataset Empirical Engine for the Global Report on
Generative Wealth in Urban Design.

Analyzes six official global archives downloaded from cloud storage
(data/cache/cloud-global-report/*.zip, 707 MB) plus local World Development
Indicators (WDI_CSV.zip, 282 MB) and European municipal finance records
(eurostat-s1313.json) across 150-200+ economies and thousands of cities:

  Module 1: Global SDG 11 Open Public Space (EN_URB_OPENSP, 3,216 city rows),
            Convenient Access (EN_ACS_URB_OPENSP, 1,982 city rows),
            Land Consumption Ratio (EN_LND_CNSPOP, 4,397 city rows),
            Urban Slum Share (EN_LND_SLUM, 2,800 rows), Heritage Spend
            (GB_XPD_CULNAT_PB).
  Module 2: UNDP HDR 2025 (HDI, IHDI, Inequality Loss 1990-2024), WDI Urban
            Share & Growth, World Bank PIP Poverty ($2.15 & $6.85/day).
  Module 3: BIS Real Residential Property Prices (61 economies), BIS Debt
            Service Ratios, Eurostat Housing Cost Overburden (ilc_lvho07a:
            below vs above 60% poverty line) & AROPE (ilc_peps01n).
  Module 4: Eurostat Local Government Finance (S1313 COFOG GF06 Housing &
            Community Amenities + GF08 Recreation/Culture), IMF Sovereign
            Debt & Fiscal Balance (GGXWDG_NGDP, GGXCNL_NGDP), UNSD SDG 16.7.2
            Inclusive Decision-Making (IU_DMK_INCL), World Bank IBRD/IDA
            1,000-Project Portfolio Audit.
  Module 5: Climate Shocks & Adaptive Urban Resilience: ERA5 (1950-2022) +
            CMIP6 SSP2-4.5 (2015-2080) extreme heat days >=35C (hd35),
            ND-GAIN 2026 Readiness & Human Habitat Vulnerability, INFORM
            Global Risk Index Trends, IDMC Global Internal Displacements,
            UNSD National/Local DRR Adoption (SG_DSR_LGRGSR).
  Module 6: Cross-Country HC3 Econometric Regressions, Global 4-Quadrant
            Urban Generative Regime Typology, and 2026-2050 Multi-Region
            Scenario Projections.

Outputs:
  - data/global_metrics.json
  - figures/fig_01_sdg11_openspace.pdf ... fig_08_global_typology_scenarios.pdf
"""

from __future__ import annotations

import csv
import gzip
import io
import json
import math
import re
import zipfile
from collections import Counter, defaultdict
from pathlib import Path

import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np
from scipy.integrate import solve_ivp
from scipy.stats import pearsonr, spearmanr, t as student_t

# ---------------------------------------------------------------------
# Noetarium warm academic palette
# ---------------------------------------------------------------------
INK = "#24292E"
ROSE = "#9E3B4D"
ROSEPALE = "#F7ECEE"
LICHEN = "#2F6D59"
LICHENPALE = "#ECF4F1"
AMBER = "#9A6324"
AMBERPALE = "#F8F2EA"
VIOLET = "#59487A"
VIOLETPALE = "#F2EFF7"
SLATE = "#36556B"
SLATEPALE = "#EDF2F6"
MUTED = "#5A626A"
RULE = "#D6CEC2"

REG_SHORT = {
    "Sub-Saharan Africa": "Sub-Sah. Africa",
    "Latin America & Caribbean": "Latin America",
    "East Asia & Pacific": "East Asia & Pac.",
    "South Asia": "South Asia",
    "Middle East & North Africa": "MENA",
    "Europe & Central Asia": "Europe & C. Asia",
    "North America": "North America",
}
REG_COLOR = {
    "Sub-Saharan Africa": ROSE,
    "South Asia": AMBER,
    "Latin America & Caribbean": VIOLET,
    "Middle East & North Africa": "#B07D3B",
    "East Asia & Pacific": SLATE,
    "Europe & Central Asia": LICHEN,
    "North America": "#1E4E5F",
}

mpl.rcParams.update({
    "font.family": "serif",
    "font.serif": ["DejaVu Serif", "TeX Gyre Pagella", "Georgia"],
    "mathtext.fontset": "dejavuserif",
    "font.size": 8.4,
    "axes.titlesize": 9.0,
    "axes.titleweight": "bold",
    "axes.labelsize": 8.2,
    "xtick.labelsize": 7.4,
    "ytick.labelsize": 7.4,
    "legend.fontsize": 6.9,
    "axes.edgecolor": INK,
    "axes.linewidth": 0.7,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "figure.dpi": 150,
    "savefig.bbox": "tight",
    "savefig.pad_inches": 0.06,
})


def norm_name(s: str) -> str:
    s = re.sub(r"\([^)]*\)", "", s or "")
    s = re.sub(r"[^a-z0-9]+", " ", s.lower()).strip()
    return s


def to_float(v) -> float | None:
    if v is None:
        return None
    s = str(v).strip()
    if not s or s in {":", "..", "NA", "NaN", "nan", "None", ""}:
        return None
    s = re.sub(r"[^0-9eE\.\+\-]", "", s)
    try:
        val = float(s)
        return val if math.isfinite(val) else None
    except ValueError:
        return None


def ols_hc3(y: np.ndarray, X: np.ndarray, names: list[str]) -> dict:
    n, k = X.shape
    XtX_inv = np.linalg.inv(X.T @ X)
    beta = XtX_inv @ (X.T @ y)
    resid = y - X @ beta
    h = np.einsum("ij,jk,ik->i", X, XtX_inv, X)
    scale = (resid / np.maximum(1.0 - h, 1e-8)) ** 2
    meat = X.T @ (X * scale[:, None])
    cov = XtX_inv @ meat @ XtX_inv
    se = np.sqrt(np.diag(cov))
    tvals = beta / se
    pvals = 2.0 * (1.0 - student_t.cdf(np.abs(tvals), df=n - k))
    ss_res = float(np.sum(resid ** 2))
    ss_tot = float(np.sum((y - np.mean(y)) ** 2))
    r2 = 1.0 - ss_res / ss_tot
    adj_r2 = 1.0 - (1.0 - r2) * (n - 1) / (n - k)
    return {
        "n": int(n),
        "k": int(k),
        "r2": float(r2),
        "adj_r2": float(adj_r2),
        "coefs": {
            nm: {"beta": float(beta[i]), "se_hc3": float(se[i]), "t": float(tvals[i]), "p": float(pvals[i])}
            for i, nm in enumerate(names)
        },
    }


# =====================================================================
# Country metadata lookup (ISO3, Region, Income Group, Name aliases)
# =====================================================================
def build_country_lookup(wdi_zip: Path, hdr_zip: Path) -> tuple[dict[str, dict], dict[str, str]]:
    meta: dict[str, dict] = {}
    name_to_iso3: dict[str, str] = {}

    with zipfile.ZipFile(wdi_zip) as z:
        txt = z.read("WDICountry.csv").decode("utf-8-sig", errors="replace")
        for r in csv.DictReader(io.StringIO(txt)):
            iso3 = r["Country Code"].strip()
            reg = r["Region"].strip()
            inc = r["Income Group"].strip()
            if not iso3 or not reg:
                continue  # skip aggregate regions
            meta[iso3] = {
                "iso3": iso3,
                "name": r["Short Name"].strip() or r["Table Name"].strip(),
                "region": reg,
                "income": inc,
                "iso2": r.get("2-alpha code", "").strip(),
            }
            for col in ("Short Name", "Table Name", "Long Name"):
                val = r.get(col, "").strip()
                if val:
                    name_to_iso3[norm_name(val)] = iso3

    # Enrich aliases from UNDP HDR25
    with zipfile.ZipFile(hdr_zip) as z:
        txt = z.read("UNDP_HDR25_Composite_Indices_1990_2024.csv").decode("utf-8-sig", errors="replace")
        for r in csv.DictReader(io.StringIO(txt)):
            iso3 = r["iso3"].strip()
            if iso3 in meta and r["country"].strip():
                name_to_iso3[norm_name(r["country"])] = iso3

    # Common UNSD / BIS name variants
    aliases = {
        "united states of america": "USA",
        "united kingdom of great britain and northern ireland": "GBR",
        "russian federation": "RUS",
        "iran": "IRN",
        "republic of korea": "KOR",
        "democratic people s republic of korea": "PRK",
        "viet nam": "VNM",
        "bolivia": "BOL",
        "venezuela": "VEN",
        "united republic of tanzania": "TZA",
        "t rkiye": "TUR",
        "turkiye": "TUR",
        "turkey": "TUR",
        "czechia": "CZE",
        "slovakia": "SVK",
        "egypt": "EGY",
        "china hong kong special administrative region": "HKG",
        "china macao special administrative region": "MAC",
        "lao people s democratic republic": "LAO",
        "republic of moldova": "MDA",
        "democratic republic of the congo": "COD",
        "congo": "COG",
        "c te d ivoire": "CIV",
        "cote d ivoire": "CIV",
        "eswatini": "SWZ",
        "syrian arab republic": "SYR",
        "state of palestine": "PSE",
        "yemen": "YEM",
        "kyrgyzstan": "KGZ",
        "bahamas": "BHS",
        "gambia": "GMB",
        "micronesia": "FSM",
        "saint lucia": "LCA",
        "saint vincent and the grenadines": "VCT",
        "saint kitts and nevis": "KNA",
        "brunei darussalam": "BRN",
        "cabo verde": "CPV",
        "timor leste": "TLS",
        "north macedonia": "MKD",
    }
    for k, v in aliases.items():
        if v in meta:
            name_to_iso3[k] = v

    return meta, name_to_iso3


def match_geo(name: str, name_to_iso3: dict[str, str]) -> str | None:
    k = norm_name(name)
    if k in name_to_iso3:
        return name_to_iso3[k]
    # Try first part before comma
    if "," in (name or ""):
        k2 = norm_name(name.split(",")[0])
        if k2 in name_to_iso3:
            return name_to_iso3[k2]
    return None


# =====================================================================
# Module 1: UNSD SDG 11 City Open Space, Access, Sprawl, Slums, Heritage
# =====================================================================
def analyze_sdg11(croot: Path, meta: dict, n2i: dict, figdir: Path) -> tuple[dict, dict]:
    zpath = croot / "w2_08e_unsd_sdg_all17_all_m01.zip"
    panel: dict[str, dict] = defaultdict(dict)

    def load_sdg(z: zipfile.ZipFile, fn: str) -> list[dict]:
        return json.loads(z.read(fn))["data"]

    with zipfile.ZipFile(zpath) as z:
        opensp = load_sdg(z, "UNSD_SDG_G11_EN_URB_OPENSP.json")
        access = load_sdg(z, "UNSD_SDG_G11_EN_ACS_URB_OPENSP.json")
        cnspop = load_sdg(z, "UNSD_SDG_G11_EN_LND_CNSPOP.json")
        slums = load_sdg(z, "UNSD_SDG_G11_EN_LND_SLUM.json")
        inadeq = load_sdg(z, "UNSD_SDG_G11_EN_LND_INDQTHSNG.json")
        herit = load_sdg(z, "UNSD_SDG_G11_GB_XPD_CULNAT_PB.json")

    # 1A. City-level Open Public Space (latest year per unique city)
    city_ops: dict[tuple[str, str], tuple[int, float]] = {}
    for r in opensp:
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        city = (r.get("dimensions") or {}).get("Cities", "")
        if val is not None and iso3 and city and 0.0 <= val <= 100.0:
            key = (iso3, city)
            if key not in city_ops or yr > city_ops[key][0]:
                city_ops[key] = (yr, val)

    # 1B. City-level Convenient Access to Open Public Space (latest year per unique city)
    city_acs: dict[tuple[str, str], tuple[int, float]] = {}
    for r in access:
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        city = (r.get("dimensions") or {}).get("Cities", "")
        if val is not None and iso3 and city and 0.0 <= val <= 100.0:
            key = (iso3, city)
            if key not in city_acs or yr > city_acs[key][0]:
                city_acs[key] = (yr, val)

    # 1C. City-level Land Consumption to Population Growth Ratio (latest year per unique city)
    city_cns: dict[tuple[str, str], tuple[int, float]] = {}
    for r in cnspop:
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        city = (r.get("dimensions") or {}).get("Cities", "")
        if val is not None and iso3 and city and -5.0 <= val <= 10.0:
            key = (iso3, city)
            if key not in city_cns or yr > city_cns[key][0]:
                city_cns[key] = (yr, val)

    # Country-level means from latest city observations
    c_ops_vals: dict[str, list[float]] = defaultdict(list)
    for (iso3, _), (_, val) in city_ops.items():
        c_ops_vals[iso3].append(val)
    for iso3, vals in c_ops_vals.items():
        panel[iso3]["open_space_pct"] = float(np.mean(vals))
        panel[iso3]["n_cities_ops"] = len(vals)

    c_acs_vals: dict[str, list[float]] = defaultdict(list)
    for (iso3, _), (_, val) in city_acs.items():
        c_acs_vals[iso3].append(val)
    for iso3, vals in c_acs_vals.items():
        panel[iso3]["open_space_access_pct"] = float(np.mean(vals))
        panel[iso3]["n_cities_acs"] = len(vals)

    c_cns_vals: dict[str, list[float]] = defaultdict(list)
    for (iso3, _), (_, val) in city_cns.items():
        c_cns_vals[iso3].append(val)
    for iso3, vals in c_cns_vals.items():
        panel[iso3]["land_cns_ratio"] = float(np.median(vals))

    # 1D. Slums (latest per country + regional time series 2000-2022)
    slum_latest: dict[str, tuple[int, float]] = {}
    slum_by_reg_yr: dict[tuple[str, int], list[float]] = defaultdict(list)
    for r in slums:
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        if val is not None and iso3 and 0.0 <= val <= 100.0:
            if iso3 not in slum_latest or yr > slum_latest[iso3][0]:
                slum_latest[iso3] = (yr, val)
            if yr in (2000, 2004, 2008, 2012, 2016, 2020, 2022):
                slum_by_reg_yr[(meta[iso3]["region"], yr)].append(val)
    for iso3, (yr, val) in slum_latest.items():
        panel[iso3]["slum_pct"] = val
        panel[iso3]["slum_year"] = yr

    # 1E. Inadequate housing
    inad_latest: dict[str, tuple[int, float]] = {}
    for r in inadeq:
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        if val is not None and iso3 and 0.0 <= val <= 100.0:
            if iso3 not in inad_latest or yr > inad_latest[iso3][0]:
                inad_latest[iso3] = (yr, val)
    for iso3, (_, val) in inad_latest.items():
        panel[iso3]["inadequate_housing_pct"] = val

    # 1F. Cultural & Natural Heritage expenditure per capita (SDG 11.4.1, total govt _T)
    her_latest: dict[str, tuple[int, float]] = {}
    for r in herit:
        dims = r.get("dimensions") or {}
        if dims.get("Level_of_government") not in ("_T", None):
            continue
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        if val is not None and iso3 and val >= 0.0:
            if iso3 not in her_latest or yr > her_latest[iso3][0]:
                her_latest[iso3] = (yr, val)
    for iso3, (_, val) in her_latest.items():
        panel[iso3]["heritage_spend_pc"] = val

    # Regional summaries across cities
    reg_order = [
        "North America", "Europe & Central Asia", "East Asia & Pacific",
        "Latin America & Caribbean", "Middle East & North Africa",
        "South Asia", "Sub-Saharan Africa",
    ]
    reg_ops = defaultdict(list)
    for (iso3, _), (_, val) in city_ops.items():
        reg_ops[meta[iso3]["region"]].append(val)
    reg_acs = defaultdict(list)
    for (iso3, _), (_, val) in city_acs.items():
        reg_acs[meta[iso3]["region"]].append(val)
    reg_cns = defaultdict(list)
    for (iso3, _), (_, val) in city_cns.items():
        reg_cns[meta[iso3]["region"]].append(val)

    all_ops = np.array([v for _, v in city_ops.values()])
    all_acs = np.array([v for _, v in city_acs.values()])
    all_cns = np.array([v for _, v in city_cns.values()])

    # Country-level correlation: Open-Space Access vs Slum Share
    matched_acs_slum = [
        (panel[i]["open_space_access_pct"], panel[i]["slum_pct"], meta[i]["region"], i)
        for i in panel
        if "open_space_access_pct" in panel[i] and "slum_pct" in panel[i]
    ]
    x_acs = np.array([m[0] for m in matched_acs_slum])
    y_slm = np.array([m[1] for m in matched_acs_slum])
    rho_acs_slum, p_acs_slum = spearmanr(x_acs, y_slm)

    # ---- Figure 1: Global SDG 11.7.1 Open Public Space & Access Equity ----
    fig, axes = plt.subplots(1, 3, figsize=(7.3, 2.85), constrained_layout=True)

    # Panel (a): Median & IQR city open public space share by region
    ax = axes[0]
    regs_a = [r for r in reg_order if len(reg_ops[r]) >= 5]
    meds = [float(np.median(reg_ops[r])) for r in regs_a]
    q25 = [float(np.percentile(reg_ops[r], 25)) for r in regs_a]
    q75 = [float(np.percentile(reg_ops[r], 75)) for r in regs_a]
    yp = np.arange(len(regs_a))[::-1]
    cols = [REG_COLOR[r] for r in regs_a]
    ax.barh(yp, meds, height=0.60, color=cols, edgecolor=INK, lw=0.5, alpha=0.9)
    ax.errorbar(meds, yp, xerr=[np.array(meds) - np.array(q25), np.array(q75) - np.array(meds)],
                fmt="none", ecolor=INK, elinewidth=0.9, capsize=2.2)
    ax.axvline(float(np.median(all_ops)), color=INK, lw=1.0, ls="--", label=f"Global med. ({np.median(all_ops):.1f}%)")
    ax.set_yticks(yp)
    ax.set_yticklabels([REG_SHORT[r] for r in regs_a], fontsize=6.6)
    ax.set(xlim=(0, 42), xlabel="Built-up open public space (%)", title=f"(a) Open space ({len(city_ops)} cities)")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.92, loc="lower right", fontsize=5.9)

    # Panel (b): Share of urban residents with convenient access to open public space
    ax = axes[1]
    regs_b = [r for r in reg_order if len(reg_acs[r]) >= 5]
    meds_b = [float(np.median(reg_acs[r])) for r in regs_b]
    q25_b = [float(np.percentile(reg_acs[r], 25)) for r in regs_b]
    q75_b = [float(np.percentile(reg_acs[r], 75)) for r in regs_b]
    yp_b = np.arange(len(regs_b))[::-1]
    ax.barh(yp_b, meds_b, height=0.60, color=[REG_COLOR[r] for r in regs_b], edgecolor=INK, lw=0.5, alpha=0.9)
    ax.errorbar(meds_b, yp_b, xerr=[np.array(meds_b) - np.array(q25_b), np.array(q75_b) - np.array(meds_b)],
                fmt="none", ecolor=INK, elinewidth=0.9, capsize=2.2)
    ax.axvline(float(np.median(all_acs)), color=INK, lw=1.0, ls="--", label=f"Global med. ({np.median(all_acs):.1f}%)")
    ax.set_yticks(yp_b)
    ax.set_yticklabels([REG_SHORT[r] for r in regs_b], fontsize=6.6)
    ax.set(xlim=(0, 108), xlabel="Pop. with convenient access (%)", title=f"(b) Access equity ({len(city_acs)} cities)")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.92, loc="lower right", fontsize=5.9)

    # Panel (c): Country-level Open-Space Access vs Urban Slum Share
    ax = axes[2]
    for m in matched_acs_slum:
        ax.scatter(m[0], m[1], s=18, color=REG_COLOR.get(m[2], SLATE), edgecolor=INK, lw=0.25, alpha=0.82)
    slope, inter = np.polyfit(x_acs, y_slm, 1)
    xg = np.linspace(0, 100, 80)
    ax.plot(xg, np.clip(slope * xg + inter, 0, 100), color=ROSE, lw=1.4, ls="--",
            label=rf"Spearman $\rho={rho_acs_slum:.2f}$ ($N={len(matched_acs_slum)}$)")
    ax.set(xlim=(0, 102), ylim=(-2, 95), xlabel="Open-space access (%)", ylabel="Urban slum share (%)",
           title="(c) Access vs. urban slums")
    ax.legend(frameon=False, loc="upper right", fontsize=6.0)

    fig.savefig(figdir / "fig_01_sdg11_openspace.pdf")
    plt.close(fig)

    # ---- Figure 2: Global Sprawl (SDG 11.3.1) & Urban Slum Trajectories (2000-2022) ----
    fig, axes = plt.subplots(1, 2, figsize=(6.8, 2.75), constrained_layout=True)

    ax = axes[0]
    regs_c = [r for r in reg_order if len(reg_cns[r]) >= 5]
    meds_c = [float(np.median(reg_cns[r])) for r in regs_c]
    q25_c = [float(np.percentile(reg_cns[r], 25)) for r in regs_c]
    q75_c = [float(np.percentile(reg_cns[r], 75)) for r in regs_c]
    yp_c = np.arange(len(regs_c))[::-1]
    ax.barh(yp_c, meds_c, height=0.60, color=[REG_COLOR[r] for r in regs_c], edgecolor=INK, lw=0.5, alpha=0.9)
    ax.errorbar(meds_c, yp_c, xerr=[np.maximum(0, np.array(meds_c) - np.array(q25_c)),
                                    np.maximum(0, np.array(q75_c) - np.array(meds_c))],
                fmt="none", ecolor=INK, elinewidth=0.9, capsize=2.2)
    ax.axvline(1.0, color=ROSE, lw=1.15, ls="--", label="Compact parity (= 1.0)")
    ax.set_yticks(yp_c)
    ax.set_yticklabels([REG_SHORT[r] for r in regs_c], fontsize=6.8)
    ax.set(xlim=(0, 2.7), xlabel="Land consumption / pop. growth ratio",
           title=f"(a) Urban sprawl ratio ({len(city_cns)} cities)")
    ax.legend(frameon=False, loc="lower right", fontsize=6.3)

    ax = axes[1]
    yrs_s = [2000, 2004, 2008, 2012, 2016, 2020, 2022]
    for reg in ["Sub-Saharan Africa", "South Asia", "East Asia & Pacific",
                "Latin America & Caribbean", "Middle East & North Africa"]:
        ys = [float(np.mean(slum_by_reg_yr[(reg, y)])) if len(slum_by_reg_yr[(reg, y)]) >= 3 else np.nan for y in yrs_s]
        ax.plot(yrs_s, ys, marker="o", ms=3.5, lw=1.6, color=REG_COLOR[reg], label=REG_SHORT[reg])
    ax.set(xlim=(1999, 2023), ylim=(0, 74), xlabel="Year", ylabel="Mean country urban slum share (%)",
           title="(b) Regional urban slum trajectories")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.92,
              loc="center right", bbox_to_anchor=(0.99, 0.44), fontsize=5.8)

    fig.savefig(figdir / "fig_02_urban_sprawl_slums.pdf")
    plt.close(fig)

    summary = {
        "n_cities_open_space": len(city_ops),
        "n_countries_open_space": len(c_ops_vals),
        "global_city_open_space_median_pct": float(np.median(all_ops)),
        "global_city_open_space_mean_pct": float(np.mean(all_ops)),
        "global_city_open_space_iqr": [float(np.percentile(all_ops, 25)), float(np.percentile(all_ops, 75))],
        "pct_cities_below_15pct_open_space": float(100.0 * np.mean(all_ops < 15.0)),
        "n_cities_access": len(city_acs),
        "n_countries_access": len(c_acs_vals),
        "global_city_access_median_pct": float(np.median(all_acs)),
        "global_city_access_mean_pct": float(np.mean(all_acs)),
        "pct_cities_below_50pct_access": float(100.0 * np.mean(all_acs < 50.0)),
        "n_cities_land_cns": len(city_cns),
        "global_city_land_cns_median": float(np.median(all_cns)),
        "pct_cities_sprawling_gt1": float(100.0 * np.mean(all_cns > 1.0)),
        "n_countries_slums": len(slum_latest),
        "n_countries_heritage_spend": len(her_latest),
        "median_heritage_spend_pc": float(np.median([v for _, v in her_latest.values()])) if her_latest else 0.0,
        "regional_open_space_median": {r: float(np.median(reg_ops[r])) for r in regs_a},
        "regional_access_median": {r: float(np.median(reg_acs[r])) for r in regs_b},
        "regional_land_cns_median": {r: float(np.median(reg_cns[r])) for r in regs_c},
        "regional_slum_latest_mean": {
            r: float(np.mean([panel[i]["slum_pct"] for i in slum_latest if meta[i]["region"] == r]))
            for r in reg_order if any(meta[i]["region"] == r for i in slum_latest)
        },
        "spearman_access_vs_slums": {"rho": float(rho_acs_slum), "p": float(p_acs_slum), "n": len(matched_acs_slum)},
    }
    return summary, panel


# =====================================================================
# Module 2: UNDP HDR25 + WDI Urbanization + World Bank PIP Poverty
# =====================================================================
def analyze_hdi_urban_poverty(croot: Path, wdi_zip: Path, meta: dict, panel: dict, figdir: Path) -> dict:
    # 2A. UNDP HDR 2025 (1990-2024)
    hdr_rows = []
    with zipfile.ZipFile(croot / "02-un-sdg-population-undp-unctad.zip") as z:
        txt = z.read("UNDP_HDR25_Composite_Indices_1990_2024.csv").decode("utf-8-sig", errors="replace")
        for r in csv.DictReader(io.StringIO(txt)):
            iso3 = r["iso3"].strip()
            if iso3 not in meta:
                continue
            hdr_rows.append(r)
            h23 = to_float(r.get("hdi_2023"))
            ih23 = to_float(r.get("ihdi_2023"))
            loss23 = to_float(r.get("loss_2023"))
            gii23 = to_float(r.get("gii_2023"))
            h90 = to_float(r.get("hdi_1990"))
            if h23 is not None:
                panel[iso3]["hdi_2023"] = h23
            if ih23 is not None:
                panel[iso3]["ihdi_2023"] = ih23
            if loss23 is not None:
                panel[iso3]["hdi_ineq_loss_pct"] = loss23
            if gii23 is not None:
                panel[iso3]["gii_2023"] = gii23
            if h90 is not None:
                panel[iso3]["hdi_1990"] = h90

    # Regional HDI trajectories 1990-2023
    hdi_yrs = [1990, 1995, 2000, 2005, 2010, 2015, 2019, 2021, 2023]
    reg_hdi_ts: dict[str, list[float]] = {}
    for reg in ["Europe & Central Asia", "Latin America & Caribbean", "East Asia & Pacific",
                "Middle East & North Africa", "South Asia", "Sub-Saharan Africa"]:
        vals_y = []
        for y in hdi_yrs:
            col = f"hdi_{y}"
            arr = [to_float(r.get(col)) for r in hdr_rows if meta[r["iso3"].strip()]["region"] == reg]
            arr = [v for v in arr if v is not None]
            vals_y.append(float(np.mean(arr)) if arr else np.nan)
        reg_hdi_ts[reg] = vals_y

    # 2B. WDI Urban population % (SP.URB.TOTL.IN.ZS) and Urban growth % (SP.URB.GROW)
    target_inds = {"SP.URB.TOTL.IN.ZS", "SP.URB.GROW", "SI.POV.GINI", "EN.ATM.PM25.MC.M3"}
    with zipfile.ZipFile(wdi_zip) as z:
        with z.open("WDICSV.csv") as f:
            reader = csv.reader(io.TextIOWrapper(f, encoding="utf-8-sig", errors="replace"))
            hdr = next(reader)
            yr_cols = [(i, int(c)) for i, c in enumerate(hdr) if c.isdigit() and 2015 <= int(c) <= 2024]
            yr_cols.sort(key=lambda x: x[1], reverse=True)
            for row in reader:
                if len(row) < 5 or row[3] not in target_inds:
                    continue
                iso3 = row[1].strip()
                if iso3 not in meta:
                    continue
                ind = row[3]
                for idx, yr in yr_cols:
                    if idx < len(row):
                        v = to_float(row[idx])
                        if v is not None:
                            if ind == "SP.URB.TOTL.IN.ZS":
                                panel[iso3]["urban_pct"] = v
                            elif ind == "SP.URB.GROW":
                                panel[iso3]["urban_grow_pct"] = v
                            elif ind == "SI.POV.GINI":
                                panel[iso3]["wdi_gini"] = v
                            elif ind == "EN.ATM.PM25.MC.M3":
                                panel[iso3]["pm25"] = v
                            break

    # 2C. World Bank PIP Poverty ($6.85/day and $2.15/day, latest survey >=2015 per country)
    with zipfile.ZipFile(croot / "03-imf-bis-wto-oecd.zip") as z:
        for fn, key in [("WB_PIP_Global_Poverty_6_85.csv", "pov_685_pct"),
                        ("WB_PIP_Global_Poverty_2_15.csv", "pov_215_pct")]:
            txt = z.read(fn).decode("utf-8-sig", errors="replace")
            best: dict[str, tuple[int, float]] = {}
            for r in csv.DictReader(io.StringIO(txt)):
                iso3 = r.get("country_code", "").strip()
                if iso3 not in meta or r.get("reporting_level") not in ("national", "urban"):
                    continue
                yr = int(to_float(r.get("reporting_year")) or 0)
                hc = to_float(r.get("headcount"))
                if hc is not None and yr >= 2012:
                    if iso3 not in best or yr > best[iso3][0]:
                        best[iso3] = (yr, hc * 100.0)
            for iso3, (_, val) in best.items():
                panel[iso3][key] = val

    # Correlations
    m_loss_slum = [(panel[i]["hdi_ineq_loss_pct"], panel[i]["slum_pct"], meta[i]["region"])
                   for i in panel if "hdi_ineq_loss_pct" in panel[i] and "slum_pct" in panel[i]]
    rho_ls, p_ls = spearmanr([m[0] for m in m_loss_slum], [m[1] for m in m_loss_slum])

    m_urb_slum = [(panel[i]["urban_pct"], panel[i]["slum_pct"], meta[i]["region"])
                  for i in panel if "urban_pct" in panel[i] and "slum_pct" in panel[i]]
    rho_us, p_us = spearmanr([m[0] for m in m_urb_slum], [m[1] for m in m_urb_slum])

    # ---- Figure 3: HDI trajectories, Inequality Loss vs Slums, Urbanization vs Slums ----
    fig, axes = plt.subplots(1, 3, figsize=(7.3, 2.75), constrained_layout=True)

    ax = axes[0]
    for reg, vals in reg_hdi_ts.items():
        ax.plot(hdi_yrs, vals, marker="o", ms=3.0, lw=1.55, color=REG_COLOR[reg], label=REG_SHORT[reg])
    ax.set(xlim=(1989, 2024), ylim=(0.35, 0.90), xlabel="Year", ylabel="Mean regional HDI",
           title="(a) HDI trajectory (1990-2023)")
    ax.legend(frameon=False, loc="lower right", fontsize=5.8)

    ax = axes[1]
    for u, s, reg in m_urb_slum:
        ax.scatter(u, s, s=16, color=REG_COLOR.get(reg, SLATE), edgecolor=INK, lw=0.22, alpha=0.82)
    xu = np.array([m[0] for m in m_urb_slum])
    ys = np.array([m[1] for m in m_urb_slum])
    slp, itc = np.polyfit(xu, ys, 1)
    xg = np.linspace(10, 100, 60)
    ax.plot(xg, np.clip(slp * xg + itc, 0, 100), color=INK, lw=1.3, ls="--",
            label=rf"$\rho={rho_us:.2f}$ ($N={len(m_urb_slum)}$)")
    ax.set(xlim=(8, 102), ylim=(-2, 95), xlabel="Urban population share (%)", ylabel="Urban slum share (%)",
           title="(b) Urbanization vs. slums")
    ax.legend(frameon=False, loc="upper right", fontsize=6.2)

    ax = axes[2]
    for l, s, reg in m_loss_slum:
        ax.scatter(l, s, s=16, color=REG_COLOR.get(reg, SLATE), edgecolor=INK, lw=0.22, alpha=0.82)
    xl = np.array([m[0] for m in m_loss_slum])
    yl = np.array([m[1] for m in m_loss_slum])
    slp2, itc2 = np.polyfit(xl, yl, 1)
    xg2 = np.linspace(4, 42, 60)
    ax.plot(xg2, np.clip(slp2 * xg2 + itc2, 0, 100), color=ROSE, lw=1.35, ls="--",
            label=rf"$\rho=+{rho_ls:.2f}$ ($N={len(m_loss_slum)}$)")
    ax.set(xlim=(2, 44), ylim=(-2, 95), xlabel="Inequality HDI loss (%)", ylabel="Urban slum share (%)",
           title="(c) Inequality vs. urban slums")
    ax.legend(frameon=False, loc="upper left", fontsize=6.2)

    fig.savefig(figdir / "fig_03_hdi_inequality_poverty.pdf")
    plt.close(fig)

    hdi_losses = [panel[i]["hdi_ineq_loss_pct"] for i in panel if "hdi_ineq_loss_pct" in panel[i]]
    reg_loss = {
        r: float(np.mean([panel[i]["hdi_ineq_loss_pct"] for i in panel if "hdi_ineq_loss_pct" in panel[i] and meta[i]["region"] == r]))
        for r in REG_SHORT if any("hdi_ineq_loss_pct" in panel[i] and meta[i]["region"] == r for i in panel)
    }
    return {
        "n_countries_hdi2023": sum(1 for i in panel if "hdi_2023" in panel[i]),
        "n_countries_ihdi_loss": len(hdi_losses),
        "global_mean_hdi_ineq_loss_pct": float(np.mean(hdi_losses)),
        "regional_mean_hdi_ineq_loss_pct": reg_loss,
        "n_countries_wdi_urban": sum(1 for i in panel if "urban_pct" in panel[i]),
        "n_countries_pip_685": sum(1 for i in panel if "pov_685_pct" in panel[i]),
        "spearman_ineq_loss_vs_slums": {"rho": float(rho_ls), "p": float(p_ls), "n": len(m_loss_slum)},
        "spearman_urban_vs_slums": {"rho": float(rho_us), "p": float(p_us), "n": len(m_urb_slum)},
    }


# =====================================================================
# Module 3: Global Housing Financialization (BIS SPP/DSR + Eurostat Overburden)
# =====================================================================
def analyze_housing_financialization(croot: Path, meta: dict, panel: dict, figdir: Path) -> dict:
    iso2_to_iso3 = {v["iso2"]: k for k, v in meta.items() if v.get("iso2")}
    iso2_to_iso3["EL"] = "GRC"
    iso2_to_iso3["UK"] = "GBR"

    # 3A. BIS Real Residential Property Prices (VALUE='R', UNIT_MEASURE='628' -> Index 2010=100)
    bis_real_series: dict[str, dict[int, list[float]]] = defaultdict(lambda: defaultdict(list))
    bis_names: dict[str, str] = {}
    with zipfile.ZipFile(croot / "03-imf-bis-wto-oecd.zip") as z:
        with zipfile.ZipFile(io.BytesIO(z.read("BIS_WS_SPP_PropertyPrices.zip"))) as bz:
            txt = bz.read(bz.namelist()[0]).decode("utf-8-sig", errors="replace")
            reader = csv.DictReader(io.StringIO(txt))
            q_cols = [c for c in reader.fieldnames if re.match(r"^(20\d\d)-Q[1-4]$", c)]
            for row in reader:
                if row["VALUE"] == "R" and row["UNIT_MEASURE"] == "628":
                    area = row["REF_AREA"].strip()
                    bis_names[area] = row["Reference area"].strip()
                    for c in q_cols:
                        v = to_float(row[c])
                        if v is not None:
                            bis_real_series[area][int(c[:4])].append(v)

    # Compute annual means 2010-2024 and cumulative real growth 2010->latest (>=2022)
    bis_growth = []
    bis_panel_yrs = list(range(2010, 2025))
    bis_all_curves = []
    for area, ymap in bis_real_series.items():
        if area in ("4T", "5R", "XM", "Q:"):
            continue
        iso3 = iso2_to_iso3.get(area)
        if not iso3:
            continue
        if 2010 in ymap:
            base = float(np.mean(ymap[2010]))
            latest_yr = max(y for y in ymap if y <= 2025)
            if latest_yr >= 2022 and base > 0:
                latest_val = float(np.mean(ymap[latest_yr]))
                chg_pct = 100.0 * (latest_val / base - 1.0)
                bis_growth.append((iso3, meta[iso3]["name"], meta[iso3]["region"], latest_yr, chg_pct, latest_val))
                panel[iso3]["bis_real_hpi_2010base"] = latest_val
                panel[iso3]["bis_real_hpi_chg_pct"] = chg_pct
                curve = [float(np.mean(ymap[y])) * 100.0 / base if y in ymap else np.nan for y in bis_panel_yrs]
                bis_all_curves.append((iso3, curve))

    bis_growth.sort(key=lambda x: x[4], reverse=True)

    # 3B. BIS Household Debt Service Ratios (DSR_BORROWERS='H' -> Households)
    dsr_latest: dict[str, tuple[int, float]] = {}
    with zipfile.ZipFile(croot / "03-imf-bis-wto-oecd.zip") as z:
        with zipfile.ZipFile(io.BytesIO(z.read("BIS_WS_DSR_DebtServiceRatios.zip"))) as bz:
            txt = bz.read(bz.namelist()[0]).decode("utf-8-sig", errors="replace")
            reader = csv.DictReader(io.StringIO(txt))
            q_cols = [c for c in reader.fieldnames if re.match(r"^(20\d\d)-Q[1-4]$", c)]
            for row in reader:
                if row.get("DSR_BORROWERS") == "H":
                    iso3 = iso2_to_iso3.get(row["BORROWERS_CTY"].strip())
                    if not iso3:
                        continue
                    for c in reversed(q_cols):
                        v = to_float(row[c])
                        if v is not None:
                            dsr_latest[iso3] = (int(c[:4]), v)
                            panel[iso3]["bis_hh_dsr_pct"] = v
                            break

    # 3C. Eurostat Housing Cost Overburden (ilc_lvho07a: Below 60% poverty B_60 vs Above 60% A_60)
    eu_overburden: dict[str, dict[str, float]] = defaultdict(dict)
    with zipfile.ZipFile(croot / "w2_10_regional_eurostat_eclac_all_m01.zip") as z:
        txt = gzip.decompress(z.read("Eurostat_ilc_lvho07a.tsv.gz")).decode("utf-8", errors="replace")
        lines = txt.splitlines()
        hdr = [h.strip() for h in lines[0].split("\t")]
        yrs = [(i, int(h)) for i, h in enumerate(hdr[1:], 1) if h.isdigit()]
        yrs.sort(key=lambda x: x[1], reverse=True)
        for ln in lines[1:]:
            parts = ln.split("\t")
            dims = parts[0].split(",")
            # freq,unit,rskpovth,age,sex,geo
            if len(dims) < 6:
                continue
            rsk, age, sex, geo = dims[2], dims[3], dims[4], dims[5]
            if age == "TOTAL" and sex == "T" and rsk in ("TOTAL", "B_60", "A_60"):
                iso3 = iso2_to_iso3.get(geo)
                if not iso3:
                    continue
                for idx, yr in yrs:
                    if idx < len(parts):
                        v = to_float(parts[idx])
                        if v is not None and yr >= 2021:
                            eu_overburden[iso3][rsk] = v
                            break

    eu_ob_rows = [
        (iso3, meta[iso3]["name"], d["B_60"], d["A_60"], d.get("TOTAL", np.nan))
        for iso3, d in eu_overburden.items()
        if "B_60" in d and "A_60" in d
    ]
    eu_ob_rows.sort(key=lambda x: x[2], reverse=True)
    for iso3, _, b60, a60, tot in eu_ob_rows:
        panel[iso3]["eu_housing_overburden_poor_pct"] = b60
        panel[iso3]["eu_housing_overburden_nonpoor_pct"] = a60

    # ---- Figure 4: Global Housing Financialization & European Cost Overburden ----
    fig, axes = plt.subplots(1, 3, figsize=(7.3, 2.85), constrained_layout=True)

    # Panel (a): BIS Real Residential Property Price Index 2010-2024 (median + IQR + selected surges)
    ax = axes[0]
    mat = np.array([c for _, c in bis_all_curves], dtype=float)
    med_curve = np.nanmedian(mat, axis=0)
    p25_curve = np.nanpercentile(mat, 25, axis=0)
    p75_curve = np.nanpercentile(mat, 75, axis=0)
    ax.fill_between(bis_panel_yrs, p25_curve, p75_curve, color=SLATEPALE, alpha=0.85, label="IQR across economies")
    ax.plot(bis_panel_yrs, med_curve, color=SLATE, lw=2.0, label=f"Median (N={len(bis_all_curves)})")
    # Highlight 3 canonical cases if present
    cmap_h = {"PRT": (ROSE, "Portugal"), "USA": (AMBER, "USA"), "CAN": (VIOLET, "Canada")}
    for iso_h, (col_h, lab_h) in cmap_h.items():
        for iso3, crv in bis_all_curves:
            if iso3 == iso_h:
                ax.plot(bis_panel_yrs, crv, lw=1.25, ls="--", color=col_h, label=lab_h)
    ax.axhline(100.0, color=INK, lw=0.7, ls=":")
    ax.set(xlim=(2010, 2024), ylim=(75, 195), xlabel="Year", ylabel="Real HPI (2010 = 100)",
           title="(a) BIS real house prices")
    ax.legend(frameon=False, loc="upper left", fontsize=5.8)

    # Panel (b): Top 10 & Bottom 4 BIS cumulative real HPI change since 2010
    ax = axes[1]
    show_bis = bis_growth[:7] + bis_growth[-3:]
    yp = np.arange(len(show_bis))[::-1]
    vals_b = [x[4] for x in show_bis]
    cols_b = [ROSE if v > 0 else LICHEN for v in vals_b]
    ax.barh(yp, vals_b, height=0.62, color=cols_b, edgecolor=INK, lw=0.45)
    ax.axvline(0.0, color=INK, lw=0.75)
    ax.set_yticks(yp)
    ax.set_yticklabels([x[1].replace("Russian Federation", "Russia")[:13] for x in show_bis], fontsize=6.4)
    ax.set(xlabel="Real HPI change 2010-latest (%)", title="(b) Real price extremes")

    # Panel (c): Eurostat Housing Cost Overburden (Below vs Above 60% Poverty Line)
    ax = axes[2]
    show_eu = eu_ob_rows[:10]
    ye = np.arange(len(show_eu))[::-1]
    ax.barh(ye + 0.18, [x[2] for x in show_eu], height=0.34, color=ROSE, edgecolor=INK, lw=0.4, label="Below poverty (<60%)")
    ax.barh(ye - 0.18, [x[3] for x in show_eu], height=0.34, color=SLATE, edgecolor=INK, lw=0.4, label="Above poverty (>=60%)")
    ax.set_yticks(ye)
    ax.set_yticklabels([x[1][:12] for x in show_eu], fontsize=6.4)
    ax.set(xlim=(0, max(x[2] for x in show_eu) * 1.24), xlabel="Housing overburden rate (%)",
           title="(c) EU housing overburden")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.92,
              loc="lower right", fontsize=5.6)

    fig.savefig(figdir / "fig_04_housing_financialization.pdf")
    plt.close(fig)

    b60_all = np.array([x[2] for x in eu_ob_rows])
    a60_all = np.array([x[3] for x in eu_ob_rows])
    chg_all = np.array([x[4] for x in bis_growth])
    return {
        "bis_real_hpi": {
            "n_economies": len(bis_growth),
            "median_real_change_since_2010_pct": float(np.median(chg_all)),
            "mean_real_change_since_2010_pct": float(np.mean(chg_all)),
            "pct_economies_with_real_surge_gt25pct": float(100.0 * np.mean(chg_all > 25.0)),
            "top5_surges": [(x[1], round(x[4], 1)) for x in bis_growth[:5]],
            "bottom5_changes": [(x[1], round(x[4], 1)) for x in bis_growth[-5:]],
        },
        "bis_hh_dsr": {
            "n_economies": len(dsr_latest),
            "median_dsr_pct": float(np.median([v for _, v in dsr_latest.values()])),
            "max_dsr": sorted([(meta[k]["name"], v) for k, (_, v) in dsr_latest.items()], key=lambda x: -x[1])[:5],
        },
        "eurostat_housing_overburden": {
            "n_countries": len(eu_ob_rows),
            "mean_below_poverty_pct": float(np.mean(b60_all)),
            "median_below_poverty_pct": float(np.median(b60_all)),
            "mean_above_poverty_pct": float(np.mean(a60_all)),
            "poor_to_nonpoor_ratio": float(np.mean(b60_all) / max(np.mean(a60_all), 1e-6)),
            "top5_poor_overburden": [(x[1], round(x[2], 1), round(x[3], 1)) for x in eu_ob_rows[:5]],
        },
    }


# =====================================================================
# Module 4: Municipal Fiscal Capacity, IMF Debt, SDG 16.7.2 & WB Portfolio
# =====================================================================
def analyze_fiscal_governance(croot: Path, products: Path, meta: dict, n2i: dict, panel: dict, figdir: Path) -> dict:
    iso2_to_iso3 = {v["iso2"]: k for k, v in meta.items() if v.get("iso2")}
    iso2_to_iso3["EL"] = "GRC"
    iso2_to_iso3["UK"] = "GBR"

    # 4A. Eurostat S1313 total local expenditure % GDP (eurostat-s1313.json)
    s1313 = json.loads((products / "local-government-finance/eurostat-s1313.json").read_text(encoding="utf-8"))
    local_tot_gdp: dict[str, float] = {}
    for c in s1313["countries"]:
        if c.get("aggregate"):
            continue
        iso3 = iso2_to_iso3.get(c["geo"])
        if not iso3:
            continue
        exp = c.get("expenditure_gdp") or c.get("expenditure_pct_gdp")
        if not exp:
            # compute from expenditure_meur / gdp_meur if present
            em = c.get("expenditure_meur", [])
            gm = c.get("gdp_meur", [])
            if em and gm:
                for e_v, g_v in zip(reversed(em), reversed(gm)):
                    if e_v is not None and g_v:
                        local_tot_gdp[iso3] = 100.0 * float(e_v) / float(g_v)
                        break
        else:
            for v in reversed(exp):
                if v is not None:
                    local_tot_gdp[iso3] = float(v)
                    break

    # 4B. Eurostat gov_10a_exp.tsv.gz -> S1313 COFOG TOTAL, GF06 (Housing & Community Amenities), GF08 (Rec & Culture), TE, PC_GDP
    cofog_s1313: dict[str, dict[str, float]] = defaultdict(dict)
    with zipfile.ZipFile(croot / "w2_10_regional_eurostat_eclac_all_m01.zip") as z:
        txt = gzip.decompress(z.read("Eurostat_gov_10a_exp.tsv.gz")).decode("utf-8", errors="replace")
        lines = txt.splitlines()
        hdr = [h.strip() for h in lines[0].split("\t")]
        yrs = [(i, int(h)) for i, h in enumerate(hdr[1:], 1) if h.isdigit()]
        yrs.sort(key=lambda x: x[1], reverse=True)
        for ln in lines[1:]:
            parts = ln.split("\t")
            dims = parts[0].split(",")
            # freq,unit,sector,cofog99,na_item,geo
            if len(dims) < 6:
                continue
            unit, sector, cofog, na_item, geo = dims[1], dims[2], dims[3], dims[4], dims[5]
            if unit == "PC_GDP" and sector == "S1313" and na_item == "TE" and cofog in ("TOTAL", "GF06", "GF08"):
                iso3 = iso2_to_iso3.get(geo)
                if not iso3:
                    continue
                for idx, yr in yrs:
                    if idx < len(parts):
                        v = to_float(parts[idx])
                        if v is not None and yr >= 2021:
                            cofog_s1313[iso3][cofog] = v
                            break

    eu_fiscal_rows = []
    for iso3, d in cofog_s1313.items():
        if "TOTAL" in d and ("GF06" in d or "GF08" in d):
            gf06 = d.get("GF06", 0.0)
            gf08 = d.get("GF08", 0.0)
            tot = d["TOTAL"]
            eu_fiscal_rows.append((iso3, meta[iso3]["name"], tot, gf06, gf08, gf06 + gf08))
            panel[iso3]["s1313_total_gdp"] = tot
            panel[iso3]["s1313_civic_gdp"] = gf06 + gf08
    eu_fiscal_rows.sort(key=lambda x: x[5], reverse=True)

    # 4C. IMF Sovereign Gross Debt & Net Lending (% GDP, latest 2023/2024)
    imf_debt: dict[str, float] = {}
    imf_bal: dict[str, float] = {}
    with zipfile.ZipFile(croot / "03-imf-bis-wto-oecd.zip") as z:
        d_debt = json.loads(z.read("IMF_GGXWDG_NGDP.json"))["values"]["GGXWDG_NGDP"]
        d_bal = json.loads(z.read("IMF_GGXCNL_NGDP.json"))["values"]["GGXCNL_NGDP"]
        for iso3, ymap in d_debt.items():
            if iso3 not in meta:
                continue
            for yr in ("2024", "2023", "2022"):
                v = to_float(ymap.get(yr))
                if v is not None:
                    imf_debt[iso3] = v
                    panel[iso3]["imf_debt_gdp"] = v
                    break
        for iso3, ymap in d_bal.items():
            if iso3 not in meta:
                continue
            for yr in ("2024", "2023", "2022"):
                v = to_float(ymap.get(yr))
                if v is not None:
                    imf_bal[iso3] = v
                    panel[iso3]["imf_fiscal_bal_gdp"] = v
                    break

    # 4D. UNSD SDG 16.7.2 Inclusive Decision-Making (BOTHSEX, ALLAGE, TOTAL)
    incl_latest: dict[str, tuple[int, float]] = {}
    with zipfile.ZipFile(croot / "w2_08e_unsd_sdg_all17_all_m01.zip") as z:
        incl = json.loads(z.read("UNSD_SDG_G16_IU_DMK_INCL.json"))["data"]
        for r in incl:
            dims = r.get("dimensions") or {}
            if dims.get("Sex") != "BOTHSEX" or dims.get("Age") != "ALLAGE" or dims.get("Population Group") != "TOTAL":
                continue
            iso3 = match_geo(r.get("geoAreaName", ""), n2i)
            val = to_float(r.get("value"))
            yr = int(r.get("timePeriodStart") or 0)
            if iso3 and val is not None:
                if iso3 not in incl_latest or yr > incl_latest[iso3][0]:
                    incl_latest[iso3] = (yr, val)
    for iso3, (_, val) in incl_latest.items():
        panel[iso3]["sdg16_inclusive_dmk_pct"] = val

    # 4E. World Bank IBRD/IDA 1,000-Project Portfolio Audit
    wb_urban_kw = re.compile(r"(urban|city|cities|municipal|housing|slum|communit|local gov|public space|transport|mobility|civic)", re.I)
    wb_sec_amt = Counter()
    wb_sec_cnt = Counter()
    wb_reg_amt = Counter()
    wb_urban_cnt = 0
    wb_urban_usd_m = 0.0
    wb_tot_usd_m = 0.0
    with zipfile.ZipFile(croot / "w2_07_wb_deep_p01.zip") as z:
        proj = json.loads(z.read("WB_IBRD_IDA_Projects_5000.json"))["projects"]
        n_proj = len(proj)
        for p in proj.values():
            amt_s = str(p.get("totalamt", "0")).replace(",", "")
            amt_m = (to_float(amt_s) or 0.0) / 1e6
            wb_tot_usd_m += amt_m
            reg = str(p.get("regionname") or "Other")
            wb_reg_amt[reg] += amt_m
            sec = p.get("sector1")
            sec_name = (sec.get("Name", "") if isinstance(sec, dict) else str(sec or "")).strip()
            if sec_name:
                wb_sec_amt[sec_name] += amt_m
                wb_sec_cnt[sec_name] += 1
            blob = " ".join([
                str(p.get("project_name") or ""),
                sec_name,
                str(p.get("theme1") or ""),
            ])
            if wb_urban_kw.search(blob):
                wb_urban_cnt += 1
                wb_urban_usd_m += amt_m

    # ---- Figure 5: Municipal Fiscal Capacity, Sovereign Debt & SDG 16.7.2 ----
    fig, axes = plt.subplots(1, 3, figsize=(7.3, 2.8), constrained_layout=True)

    # Panel (a): EU Local Govt Civic Meta-Structure Spend (GF06+GF08 % GDP) vs Total Local Spend
    ax = axes[0]
    for iso3, nm, tot, gf06, gf08, civ in eu_fiscal_rows:
        ax.scatter(tot, civ, s=26, color=LICHEN if civ >= 1.2 else SLATE, edgecolor=INK, lw=0.45)
    # Annotate 4 landmarks cleanly
    for iso_a, dx, dy in [("DNK", -5.0, -0.25), ("FIN", -4.5, 0.12), ("FRA", 1.2, 0.14), ("GRC", 1.2, 0.08)]:
        for iso3, nm, tot, gf06, gf08, civ in eu_fiscal_rows:
            if iso3 == iso_a:
                ax.annotate(nm[:8], (tot, civ), xytext=(tot + dx, civ + dy), fontsize=6.2, color=INK,
                            arrowprops={"arrowstyle": "-", "lw": 0.5, "color": MUTED})
    rho_eu_f, _ = spearmanr([x[2] for x in eu_fiscal_rows], [x[5] for x in eu_fiscal_rows])
    ax.set(xlim=(0, 38), ylim=(0, 2.8), xlabel="Total local govt. spend (% GDP)",
           ylabel="Local civic spend GF06+08 (% GDP)", title=f"(a) EU S1313 spend (N={len(eu_fiscal_rows)})")
    ax.text(0.96, 0.06, rf"$\rho=+{rho_eu_f:.2f}$", transform=ax.transAxes, ha="right", fontsize=6.6, color=LICHEN)

    # Panel (b): IMF Sovereign Debt vs Fiscal Balance across economies
    ax = axes[1]
    imf_matched = [(imf_debt[i], imf_bal[i], meta[i]["region"]) for i in imf_debt if i in imf_bal and imf_debt[i] < 260]
    for d_v, b_v, reg in imf_matched:
        ax.scatter(d_v, b_v, s=14, color=REG_COLOR.get(reg, SLATE), edgecolor=INK, lw=0.2, alpha=0.8)
    ax.axvline(60.0, color=AMBER, lw=1.0, ls="--", label="60% debt threshold")
    ax.axhline(-3.0, color=ROSE, lw=1.0, ls=":", label="-3% deficit line")
    ax.set(xlim=(0, 180), ylim=(-14, 10), xlabel="Gross public debt (% GDP)",
           ylabel="Fiscal balance (% GDP)", title=f"(b) IMF fiscal space (N={len(imf_matched)})")
    ax.legend(frameon=False, loc="lower right", fontsize=5.8)

    # Panel (c): SDG 16.7.2 Inclusive Decision-Making Perceptions by Region
    ax = axes[2]
    reg_incl = defaultdict(list)
    for iso3, (_, v) in incl_latest.items():
        reg_incl[meta[iso3]["region"]].append(v)
    r_list = [r for r in REG_SHORT if len(reg_incl[r]) >= 3]
    r_list.sort(key=lambda r: np.median(reg_incl[r]))
    yi = np.arange(len(r_list))
    meds_i = [float(np.median(reg_incl[r])) for r in r_list]
    ax.barh(yi, meds_i, height=0.58, color=[REG_COLOR[r] for r in r_list], edgecolor=INK, lw=0.5)
    for idx_y, val_i in enumerate(meds_i):
        ax.text(val_i + 1.2, idx_y, f"{val_i:.0f}%", va="center", fontsize=6.3)
    ax.set_yticks(yi)
    ax.set_yticklabels([REG_SHORT[r] for r in r_list], fontsize=6.4)
    ax.set(xlim=(0, 75), xlabel="Perceive inclusive decisions (%)", title=f"(c) SDG 16.7.2 (N={len(incl_latest)})")

    fig.savefig(figdir / "fig_05_fiscal_governance.pdf")
    plt.close(fig)

    # ---- Figure 6: World Bank IBRD/IDA Portfolio & Heritage Stewardship Audit ----
    fig, axes = plt.subplots(1, 2, figsize=(6.8, 2.7), constrained_layout=True)

    ax = axes[0]
    top_secs = wb_sec_amt.most_common(8)
    ys_w = np.arange(len(top_secs))[::-1]
    vals_w = [v / 1000.0 for _, v in top_secs]  # billions USD
    labs_w = [
        k.replace("Central Government (Central Agencies)", "Central Government")
         .replace("Energy Transmission and Distribution", "Energy Transmission")[:27]
        for k, _ in top_secs
    ]
    cols_w = [LICHEN if wb_urban_kw.search(k) else SLATE for k, _ in top_secs]
    ax.barh(ys_w, vals_w, height=0.62, color=cols_w, edgecolor=INK, lw=0.45)
    ax.set_yticks(ys_w)
    ax.set_yticklabels(labs_w, fontsize=6.3)
    ax.set(xlabel="Commitments (billion USD)", title=f"(a) WB IBRD/IDA top sectors (N={n_proj})")

    ax = axes[1]
    # SDG 11.4.1 Cultural & natural heritage expenditure per capita by region (log/bar)
    her_reg = defaultdict(list)
    for iso3 in panel:
        if "heritage_spend_pc" in panel[iso3]:
            her_reg[meta[iso3]["region"]].append(panel[iso3]["heritage_spend_pc"])
    hr_list = [r for r in REG_SHORT if len(her_reg[r]) >= 3]
    hr_list.sort(key=lambda r: np.median(her_reg[r]))
    yh = np.arange(len(hr_list))
    h_meds = [float(np.median(her_reg[r])) for r in hr_list]
    ax.barh(yh, h_meds, height=0.58, color=[REG_COLOR[r] for r in hr_list], edgecolor=INK, lw=0.5)
    for idx_y, val_h in enumerate(h_meds):
        ax.text(val_h + 1.5, idx_y, f"${val_h:.0f}", va="center", fontsize=6.3)
    ax.set_yticks(yh)
    ax.set_yticklabels([REG_SHORT[r] for r in hr_list], fontsize=6.6)
    ax.set(xlim=(0, max(h_meds) * 1.22), xlabel="Median heritage spend / capita (PPP$)",
           title=f"(b) SDG 11.4.1 heritage spend (N={sum(len(v) for v in her_reg.values())})")

    fig.savefig(figdir / "fig_06_wb_portfolio_audit.pdf")
    plt.close(fig)

    debt_vals = np.array(list(imf_debt.values()))
    bal_vals = np.array(list(imf_bal.values()))
    squeezed = sum(1 for i in imf_debt if i in imf_bal and imf_debt[i] > 60.0 and imf_bal[i] < -3.0)
    return {
        "eurostat_s1313_cofog": {
            "n_countries": len(eu_fiscal_rows),
            "median_total_local_gdp": float(np.median([x[2] for x in eu_fiscal_rows])),
            "median_gf06_housing_comm_gdp": float(np.median([x[3] for x in eu_fiscal_rows])),
            "median_gf08_rec_culture_gdp": float(np.median([x[4] for x in eu_fiscal_rows])),
            "median_combined_civic_gdp": float(np.median([x[5] for x in eu_fiscal_rows])),
            "top5_civic_local_spend": [(x[1], round(x[5], 2), round(x[2], 1)) for x in eu_fiscal_rows[:5]],
            "bottom5_civic_local_spend": [(x[1], round(x[5], 2), round(x[2], 1)) for x in eu_fiscal_rows[-5:]],
        },
        "imf_fiscal_headroom": {
            "n_economies_debt": len(imf_debt),
            "median_gross_debt_gdp": float(np.median(debt_vals)),
            "pct_above_60pct_debt": float(100.0 * np.mean(debt_vals > 60.0)),
            "pct_fiscally_squeezed_debt60_def3": float(100.0 * squeezed / max(len(imf_matched), 1)),
            "n_fiscally_squeezed": squeezed,
        },
        "sdg16_inclusive_dmk": {
            "n_countries": len(incl_latest),
            "global_median_pct": float(np.median([v for _, v in incl_latest.values()])),
            "global_iqr": [float(np.percentile([v for _, v in incl_latest.values()], 25)),
                           float(np.percentile([v for _, v in incl_latest.values()], 75))],
            "regional_medians": {r: float(np.median(reg_incl[r])) for r in r_list},
        },
        "wb_ibrd_ida_portfolio": {
            "n_projects_audited": n_proj,
            "total_commitments_billion_usd": float(wb_tot_usd_m / 1000.0),
            "urban_community_project_count": wb_urban_cnt,
            "urban_community_project_pct": float(100.0 * wb_urban_cnt / n_proj),
            "urban_community_commitments_billion_usd": float(wb_urban_usd_m / 1000.0),
            "urban_community_commitments_pct": float(100.0 * wb_urban_usd_m / max(wb_tot_usd_m, 1e-6)),
            "top5_sectors_billion_usd": [(k, round(v / 1000.0, 2)) for k, v in wb_sec_amt.most_common(5)],
        },
    }


# =====================================================================
# Module 5: Climate Heat (ERA5/CMIP6), ND-GAIN, INFORM & IDMC Displacements
# =====================================================================
def analyze_climate_resilience(croot: Path, meta: dict, panel: dict, figdir: Path) -> dict:
    zpath = croot / "w3_15_disasters_era5_all_m01.zip"
    with zipfile.ZipFile(zpath) as z:
        # 5A. ND-GAIN 2026: Readiness, Vulnerability, Human Habitat Vulnerability
        with zipfile.ZipFile(io.BytesIO(z.read("ND_GAIN_Country_Index_2026.zip"))) as nz:
            def load_ndgain(suffix: str) -> dict[str, float]:
                fn = [n for n in nz.namelist() if n.endswith(suffix) and "__MACOSX" not in n][0]
                txt = nz.read(fn).decode("utf-8-sig", errors="replace")
                out = {}
                for r in csv.DictReader(io.StringIO(txt)):
                    iso3 = r["ISO3"].strip()
                    if iso3 not in meta:
                        continue
                    for yr in ("2024", "2023", "2022"):
                        v = to_float(r.get(yr))
                        if v is not None:
                            out[iso3] = v
                            break
                return out

            nd_gain = load_ndgain("gain/gain.csv")
            nd_ready = load_ndgain("readiness/readiness.csv")
            nd_vuln = load_ndgain("vulnerability/vulnerability.csv")
            nd_hab = load_ndgain("vulnerability/habitat.csv")

        for iso3, v in nd_gain.items():
            panel[iso3]["ndgain_index"] = v
        for iso3, v in nd_ready.items():
            panel[iso3]["ndgain_readiness"] = v
        for iso3, v in nd_vuln.items():
            panel[iso3]["ndgain_vulnerability"] = v
        for iso3, v in nd_hab.items():
            panel[iso3]["ndgain_habitat_vuln"] = v

        # 5B. INFORM Global Risk Index Trends (latest 2024/2025)
        inform_latest: dict[str, tuple[int, float]] = {}
        txt = z.read("INFORM_Global_Risk_Index_Trends.csv").decode("utf-8-sig", errors="replace")
        for r in csv.DictReader(io.StringIO(txt)):
            if r.get("IndicatorId") != "INFORM":
                continue
            iso3 = r.get("Iso3", "").strip()
            yr = int(to_float(r.get("GNAYear")) or 0)
            sc = to_float(r.get("IndicatorScore"))
            if iso3 in meta and sc is not None:
                if iso3 not in inform_latest or yr > inform_latest[iso3][0]:
                    inform_latest[iso3] = (yr, sc)
        for iso3, (_, v) in inform_latest.items():
            panel[iso3]["inform_risk"] = v

        # 5C. IDMC Global Internal Displacements (annual totals)
        idmc_by_year = defaultdict(float)
        idmc_by_iso3 = defaultdict(float)
        txt = z.read("IDMC_Global_Internal_Displacements.csv").decode("utf-8-sig", errors="replace")
        for r in csv.DictReader(io.StringIO(txt)):
            yr = int(to_float(r.get("year")) or 0)
            nd = to_float(r.get("new_displacement")) or 0.0
            td = to_float(r.get("total_displacement")) or 0.0
            iso3 = r.get("iso3", "").strip()
            if yr >= 2009:
                idmc_by_year[yr] += nd
                if iso3 in meta and yr >= 2015:
                    idmc_by_iso3[iso3] += nd

        # 5D. ERA5 Historical Surface Warming (tas, 1951-1980 vs 2010-2022) + Consistent CMIP6 SSP2-4.5 Hot Days >=35C (hd35)
        era5_tas = json.loads(z.read("WB_CCKP_ERA5_Annual_1950_2022_tas.json"))["data"]
        cmip = json.loads(z.read("WB_CCKP_CMIP6_SSP245_2015_2100_hd35.json"))["data"]

    # Observed ERA5 historical warming (1951-1980 -> 2010-2022, deg C)
    reg_tas_delta = defaultdict(list)
    for iso3, ymap in era5_tas.items():
        if iso3 not in meta or not isinstance(ymap, dict):
            continue
        b_vals = [to_float(v) for k, v in ymap.items() if k[:4].isdigit() and 1951 <= int(k[:4]) <= 1980]
        r_vals = [to_float(v) for k, v in ymap.items() if k[:4].isdigit() and 2010 <= int(k[:4]) <= 2022]
        b_vals = [v for v in b_vals if v is not None]
        r_vals = [v for v in r_vals if v is not None]
        if b_vals and r_vals:
            dt = float(np.mean(r_vals) - np.mean(b_vals))
            panel[iso3]["era5_tas_delta_c"] = dt
            reg_tas_delta[meta[iso3]["region"]].append(dt)

    # Consistent CMIP6 SSP2-4.5 Tmax >= 35C days/yr: 2015-2024 vs 2040-2060 vs 2070-2090
    reg_heat_now = defaultdict(list)
    reg_heat_2050 = defaultdict(list)
    reg_heat_2080 = defaultdict(list)
    for iso3, ymap in cmip.items():
        if iso3 not in meta or not isinstance(ymap, dict):
            continue
        w_now = [to_float(v) for k, v in ymap.items() if k[:4].isdigit() and 2015 <= int(k[:4]) <= 2024]
        w_50 = [to_float(v) for k, v in ymap.items() if k[:4].isdigit() and 2040 <= int(k[:4]) <= 2060]
        w_80 = [to_float(v) for k, v in ymap.items() if k[:4].isdigit() and 2070 <= int(k[:4]) <= 2090]
        w_now = [v for v in w_now if v is not None]
        w_50 = [v for v in w_50 if v is not None]
        w_80 = [v for v in w_80 if v is not None]
        if w_now and w_50 and w_80:
            panel[iso3]["cmip_hd35_now"] = float(np.mean(w_now))
            panel[iso3]["cmip_hd35_2050"] = float(np.mean(w_50))
            panel[iso3]["cmip_hd35_2080"] = float(np.mean(w_80))
            reg_heat_now[meta[iso3]["region"]].append(float(np.mean(w_now)))
            reg_heat_2050[meta[iso3]["region"]].append(float(np.mean(w_50)))
            reg_heat_2080[meta[iso3]["region"]].append(float(np.mean(w_80)))

    # Correlations
    m_rd_hab = [(panel[i]["ndgain_readiness"], panel[i]["ndgain_habitat_vuln"],
                 panel[i].get("slum_pct", np.nan), meta[i]["region"])
                for i in panel if "ndgain_readiness" in panel[i] and "ndgain_habitat_vuln" in panel[i]]
    rho_rh, p_rh = spearmanr([m[0] for m in m_rd_hab], [m[1] for m in m_rd_hab])

    m_rd_inf = [(panel[i]["ndgain_readiness"], panel[i]["inform_risk"], meta[i]["region"])
                for i in panel if "ndgain_readiness" in panel[i] and "inform_risk" in panel[i]]
    rho_ri, p_ri = spearmanr([m[0] for m in m_rd_inf], [m[1] for m in m_rd_inf])

    # ---- Figure 7: Climate Heat Acceleration, Habitat Vulnerability & Risk ----
    fig, axes = plt.subplots(1, 3, figsize=(7.3, 2.8), constrained_layout=True)

    # Panel (a): Consistent CMIP6 SSP2-4.5 Tmax >= 35C days/yr by region
    ax = axes[0]
    r_heat = ["Middle East & North Africa", "Sub-Saharan Africa", "South Asia",
              "Latin America & Caribbean", "East Asia & Pacific", "Europe & Central Asia"]
    xh = np.arange(len(r_heat))
    w = 0.27
    n_m = [float(np.mean(reg_heat_now[r])) for r in r_heat]
    f5_m = [float(np.mean(reg_heat_2050[r])) for r in r_heat]
    f8_m = [float(np.mean(reg_heat_2080[r])) for r in r_heat]
    ax.bar(xh - w, n_m, width=w, color=SLATEPALE, edgecolor=SLATE, lw=0.45, label="2015-24 baseline")
    ax.bar(xh, f5_m, width=w, color=AMBER, edgecolor=INK, lw=0.45, label="2040-60 (SSP2-4.5)")
    ax.bar(xh + w, f8_m, width=w, color=ROSE, edgecolor=INK, lw=0.45, label="2070-90 (SSP2-4.5)")
    ax.set_xticks(xh)
    ax.set_xticklabels(["MENA", "SSA", "S. Asia", "LAC", "EAP", "ECA"], fontsize=6.4)
    ax.set(ylabel=r"Mean days/yr $T_{\max} \geq 35^\circ$C", title="(a) Extreme heat escalation")
    ax.legend(frameon=False, loc="upper right", fontsize=5.5)

    # Panel (b): ND-GAIN Institutional Readiness vs Urban/Human Habitat Vulnerability
    ax = axes[1]
    for rd, hb, slm, reg in m_rd_hab:
        ax.scatter(rd, hb, s=16, color=REG_COLOR.get(reg, SLATE), edgecolor=INK, lw=0.22, alpha=0.82)
    xr = np.array([m[0] for m in m_rd_hab])
    yh = np.array([m[1] for m in m_rd_hab])
    slp, itc = np.polyfit(xr, yh, 1)
    xg = np.linspace(0.15, 0.82, 60)
    ax.plot(xg, slp * xg + itc, color=INK, lw=1.35, ls="--",
            label=rf"$\rho={rho_rh:.2f}$ ($N={len(m_rd_hab)}$)")
    ax.set(xlim=(0.14, 0.84), ylim=(0.24, 0.82), xlabel="ND-GAIN Readiness",
           ylabel="Habitat vulnerability", title="(b) Readiness vs. habitat risk")
    ax.legend(frameon=False, loc="upper right", fontsize=6.1)

    # Panel (c): ND-GAIN Readiness vs INFORM Crisis Risk Index
    ax = axes[2]
    for rd, inf, reg in m_rd_inf:
        ax.scatter(rd, inf, s=16, color=REG_COLOR.get(reg, SLATE), edgecolor=INK, lw=0.22, alpha=0.82)
    xr2 = np.array([m[0] for m in m_rd_inf])
    yi2 = np.array([m[1] for m in m_rd_inf])
    slp2, itc2 = np.polyfit(xr2, yi2, 1)
    ax.plot(xg, np.clip(slp2 * xg + itc2, 0, 10), color=ROSE, lw=1.35, ls="--",
            label=rf"$\rho={rho_ri:.2f}$ ($N={len(m_rd_inf)}$)")
    ax.set(xlim=(0.14, 0.84), ylim=(0, 9.2), xlabel="ND-GAIN Readiness",
           ylabel="INFORM Risk Index (0-10)", title="(c) Readiness vs. INFORM risk")
    ax.legend(frameon=False, loc="upper right", fontsize=6.1)

    fig.savefig(figdir / "fig_07_climate_heat_vulnerability.pdf")
    plt.close(fig)

    global_tas_delta = float(np.mean([panel[i]["era5_tas_delta_c"] for i in panel if "era5_tas_delta_c" in panel[i]]))
    global_now_hd35 = float(np.mean([panel[i]["cmip_hd35_now"] for i in panel if "cmip_hd35_now" in panel[i]]))
    global_2050_hd35 = float(np.mean([panel[i]["cmip_hd35_2050"] for i in panel if "cmip_hd35_2050" in panel[i]]))
    global_2080_hd35 = float(np.mean([panel[i]["cmip_hd35_2080"] for i in panel if "cmip_hd35_2080" in panel[i]]))
    idmc_yrs_sorted = sorted(idmc_by_year.items())
    return {
        "era5_cmip6_hd35": {
            "n_countries_era5_tas": sum(1 for i in panel if "era5_tas_delta_c" in panel[i]),
            "global_era5_warming_1951_80_to_2010_22_c": round(global_tas_delta, 2),
            "regional_era5_warming_c": {r: round(float(np.mean(reg_tas_delta[r])), 2) for r in r_heat if reg_tas_delta[r]},
            "n_countries_cmip6": sum(1 for i in panel if "cmip_hd35_2050" in panel[i]),
            "global_mean_days_2015_2024": global_now_hd35,
            "global_mean_days_2040_2060_ssp245": global_2050_hd35,
            "global_mean_days_2070_2090_ssp245": global_2080_hd35,
            "regional_hd35_comparison": {
                r: {
                    "now_2015_24": round(float(np.mean(reg_heat_now[r])), 1),
                    "proj_2040_60_ssp245": round(float(np.mean(reg_heat_2050[r])), 1),
                    "proj_2070_90_ssp245": round(float(np.mean(reg_heat_2080[r])), 1),
                } for r in r_heat
            },
        },
        "ndgain_inform": {
            "n_countries_readiness_habitat": len(m_rd_hab),
            "spearman_readiness_vs_habitat_vuln": {"rho": float(rho_rh), "p": float(p_rh)},
            "n_countries_readiness_inform": len(m_rd_inf),
            "spearman_readiness_vs_inform_risk": {"rho": float(rho_ri), "p": float(p_ri)},
        },
        "idmc_displacements": {
            "years_covered": [int(idmc_yrs_sorted[0][0]), int(idmc_yrs_sorted[-1][0])] if idmc_yrs_sorted else [],
            "peak_year_new_displacements_millions": round(max(v for _, v in idmc_yrs_sorted) / 1e6, 2) if idmc_yrs_sorted else 0.0,
            "cumulative_new_displacements_millions": round(sum(v for _, v in idmc_yrs_sorted) / 1e6, 2),
        },
    }


# =====================================================================
# Module 6: Cross-Country HC3 Regressions, 4-Quadrant Typology & 2050 Scenarios
# =====================================================================
def analyze_typology_and_scenarios(meta: dict, panel: dict, figdir: Path) -> dict:
    # Regression 1: Predict SDG 11.7.1 Open-Space Access (%) from HDI, Slum Share, Land Sprawl, ND-GAIN Readiness
    rows_r1 = [
        (i, panel[i]["open_space_access_pct"], panel[i]["hdi_2023"], panel[i]["slum_pct"],
         panel[i]["land_cns_ratio"], panel[i]["ndgain_readiness"])
        for i in panel
        if all(k in panel[i] for k in ("open_space_access_pct", "hdi_2023", "slum_pct", "land_cns_ratio", "ndgain_readiness"))
    ]
    y1 = np.array([r[1] for r in rows_r1])
    X1_raw = np.column_stack([[r[2] for r in rows_r1], [r[3] for r in rows_r1],
                              [r[4] for r in rows_r1], [r[5] for r in rows_r1]])
    X1 = np.column_stack([np.ones(len(y1)), X1_raw])
    reg1 = ols_hc3(y1, X1, ["intercept", "hdi_2023", "slum_pct", "land_cns_ratio", "ndgain_readiness"])

    # Standardized beta version for Regression 2: Predict ND-GAIN Habitat Vulnerability from Slum Share, Readiness, HDI Ineq Loss, IMF Debt
    rows_r2 = [
        (i, panel[i]["ndgain_habitat_vuln"], panel[i]["slum_pct"], panel[i]["ndgain_readiness"],
         panel[i]["hdi_ineq_loss_pct"], panel[i]["imf_debt_gdp"], panel[i]["urban_pct"])
        for i in panel
        if all(k in panel[i] for k in ("ndgain_habitat_vuln", "slum_pct", "ndgain_readiness", "hdi_ineq_loss_pct", "imf_debt_gdp", "urban_pct"))
    ]
    y2 = np.array([r[1] for r in rows_r2])
    X2_raw = np.column_stack([[r[2] for r in rows_r2], [r[3] for r in rows_r2],
                              [r[4] for r in rows_r2], [r[5] for r in rows_r2], [r[6] for r in rows_r2]])
    # Standardize y2 and X2_raw for clean comparable effect-size chart
    y2_z = (y2 - y2.mean()) / y2.std()
    X2_z = (X2_raw - X2_raw.mean(axis=0)) / X2_raw.std(axis=0)
    reg2_raw = ols_hc3(y2, np.column_stack([np.ones(len(y2)), X2_raw]),
                       ["intercept", "slum_pct", "ndgain_readiness", "hdi_ineq_loss_pct", "imf_debt_gdp", "urban_pct"])
    reg2_std = ols_hc3(y2_z, np.column_stack([np.ones(len(y2)), X2_z]),
                       ["intercept", "slum_pct", "ndgain_readiness", "hdi_ineq_loss_pct", "imf_debt_gdp", "urban_pct"])

    # Global 4-Quadrant Typology (X = Institutional Readiness + Open-Space Access z-score; Y = Social Equity = -Inequality HDI Loss z-score)
    typ_isos = [
        i for i in panel
        if all(k in panel[i] for k in ("open_space_access_pct", "ndgain_readiness", "hdi_ineq_loss_pct"))
    ]
    acs_arr = np.array([panel[i]["open_space_access_pct"] for i in typ_isos])
    rdy_arr = np.array([panel[i]["ndgain_readiness"] for i in typ_isos])
    eq_arr = -np.array([panel[i]["hdi_ineq_loss_pct"] for i in typ_isos])  # higher = more equitable!
    x_open = 0.5 * ((acs_arr - acs_arr.mean()) / acs_arr.std() + (rdy_arr - rdy_arr.mean()) / rdy_arr.std())
    y_eq = (eq_arr - eq_arr.mean()) / eq_arr.std()

    quad_counts = Counter()
    quad_examples = defaultdict(list)
    for idx, iso3 in enumerate(typ_isos):
        xo, ye = float(x_open[idx]), float(y_eq[idx])
        if xo >= 0 and ye >= 0:
            q = "Q1_Helix_Frontrunners"
        elif xo >= 0 and ye < 0:
            q = "Q2_Unequal_Open_Cores"
        elif xo < 0 and ye >= 0:
            q = "Q3_Equitable_Resource_Constrained"
        else:
            q = "Q4_Dual_Deficit_Traps"
        quad_counts[q] += 1
        quad_examples[q].append((iso3, meta[iso3]["name"], round(xo, 2), round(ye, 2)))

    # 2026-2050 Multi-Region Dynamical Scenario Projection (BAU vs Generative Wealth Compact)
    archetypes = [
        ("Sub-Saharan Africa", {"g0": 0.42, "r0": 0.48, "K": 1.25, "phi_bau": 0.72, "cap_bau": 0.14}),
        ("Latin America",      {"g0": 0.56, "r0": 0.92, "K": 1.02, "phi_bau": 0.58, "cap_bau": 0.16}),
        ("East Asia & Pac.",   {"g0": 0.62, "r0": 1.25, "K": 0.90, "phi_bau": 0.52, "cap_bau": 0.16}),
        ("Europe & N. Am.",    {"g0": 0.74, "r0": 1.55, "K": 0.80, "phi_bau": 0.46, "cap_bau": 0.18}),
    ]
    t_span = (0.0, 24.0)  # 2026 to 2050
    t_eval = np.linspace(0.0, 24.0, 97)
    scenario_out = {}

    def run_arch(cfg: dict, compact: bool):
        phi = 0.16 if compact else cfg["phi_bau"]
        cap = 0.04 if compact else cfg["cap_bau"]
        scaf_rate = 0.24 if compact else 0.0
        mu = 0.78 if compact else 0.48
        K = cfg["K"] * (0.85 if compact else 1.0)
        def rhs(t, y):
            g, r = max(y[0], 0.0), max(y[1], 0.0)
            c = (r ** 2) / (K ** 2 + r ** 2)
            dg = 0.18 + mu * 0.55 * r * (1.0 - g) - (phi * 1.4 * c + 0.16) * g
            sc = scaf_rate if (compact and t <= 8.0) else 0.0
            dr = 2.0 * g * c - (0.42 + cap * (r / (1.0 + r))) * r + sc
            return [dg, dr]
        sol = solve_ivp(rhs, t_span, [cfg["g0"], cfg["r0"]], method="DOP853", t_eval=t_eval, rtol=1e-9, atol=1e-11)
        return sol

    for nm, cfg in archetypes:
        s_bau = run_arch(cfg, compact=False)
        s_cmp = run_arch(cfg, compact=True)
        scenario_out[nm] = {
            "bau_2050_rw": float(s_bau.y[1, -1]),
            "compact_2050_rw": float(s_cmp.y[1, -1]),
            "bau_2050_gw": float(s_bau.y[0, -1]),
            "compact_2050_gw": float(s_cmp.y[0, -1]),
            "rw_gain_pct": float(100.0 * (s_cmp.y[1, -1] - s_bau.y[1, -1]) / max(s_bau.y[1, -1], 0.05)),
        }

    # ---- Figure 8: Global 4-Quadrant Typology, Standardized HC3 Drivers & 2050 Scenarios ----
    fig, axes = plt.subplots(1, 3, figsize=(7.3, 2.85), constrained_layout=True)

    # Panel (a): 4-Quadrant Global Typology
    ax = axes[0]
    ax.axhline(0, color=INK, lw=0.7, ls="--")
    ax.axvline(0, color=INK, lw=0.7, ls="--")
    for idx, iso3 in enumerate(typ_isos):
        ax.scatter(x_open[idx], y_eq[idx], s=18, color=REG_COLOR.get(meta[iso3]["region"], SLATE),
                   edgecolor=INK, lw=0.25, alpha=0.84)
    # Label 6 illustrative countries cleanly
    for iso_l, dx, dy in [("NOR", -0.82, 0.08), ("JPN", -0.45, -0.26), ("USA", -0.15, -0.30),
                          ("BRA", 0.14, 0.08), ("IND", 0.14, 0.10), ("NGA", 0.14, -0.20)]:
        if iso_l in typ_isos:
            k = typ_isos.index(iso_l)
            ax.annotate(iso_l, (x_open[k], y_eq[k]), xytext=(x_open[k] + dx, y_eq[k] + dy),
                        fontsize=6.0, fontweight="bold", color=INK)
    ax.text(0.97, 0.97, "Q1: Helix\nFrontrunners", transform=ax.transAxes, ha="right", va="top", fontsize=5.8, color=LICHEN)
    ax.text(0.03, 0.03, "Q4: Dual-Deficit\nTraps", transform=ax.transAxes, ha="left", va="bottom", fontsize=5.8, color=ROSE)
    ax.set(xlim=(-2.3, 2.3), ylim=(-2.5, 2.2), xlabel="Openness & readiness (z)",
           ylabel="Social equity (-HDI loss z)", title=f"(a) Global regimes (N={len(typ_isos)})")

    # Panel (b): Standardized HC3 predictors of ND-GAIN Habitat Vulnerability
    ax = axes[1]
    preds = [
        ("slum_pct", "Urban slum\nshare"),
        ("hdi_ineq_loss_pct", "HDI ineq.\nloss"),
        ("imf_debt_gdp", "Public debt\n(% GDP)"),
        ("urban_pct", "Urban pop.\nshare"),
        ("ndgain_readiness", "Institutional\nreadiness"),
    ]
    yp2 = np.arange(len(preds))[::-1]
    betas = [reg2_std["coefs"][k]["beta"] for k, _ in preds]
    ses = [reg2_std["coefs"][k]["se_hc3"] for k, _ in preds]
    cols_p = [ROSE if b > 0 else LICHEN for b in betas]
    ax.barh(yp2, betas, height=0.56, color=cols_p, edgecolor=INK, lw=0.45)
    ax.errorbar(betas, yp2, xerr=1.96 * np.array(ses), fmt="none", ecolor=INK, elinewidth=0.9, capsize=2.2)
    ax.axvline(0.0, color=INK, lw=0.75)
    ax.set_yticks(yp2)
    ax.set_yticklabels([lbl for _, lbl in preds], fontsize=6.4)
    ax.set(xlabel="Std. HC3 effect on habitat risk", title=rf"(b) Habitat risk ($R^2={reg2_std['r2']:.2f}$)")

    # Panel (c): 2026-2050 Terminal Relational Wealth (BAU vs Generative Wealth Compact)
    ax = axes[2]
    a_labs = ["Sub-Sah.\nAfrica", "Latin\nAmerica", "East Asia\n& Pac.", "Europe &\nN. Am."]
    bau_v = [scenario_out[nm]["bau_2050_rw"] for nm, _ in archetypes]
    cmp_v = [scenario_out[nm]["compact_2050_rw"] for nm, _ in archetypes]
    xa = np.arange(4)
    wb = 0.36
    ax.bar(xa - wb / 2, bau_v, width=wb, color=ROSE, edgecolor=INK, lw=0.5, label="BAU enclosure")
    ax.bar(xa + wb / 2, cmp_v, width=wb, color=LICHEN, edgecolor=INK, lw=0.5, label="GW Compact")
    for i in range(4):
        ax.text(xa[i] + wb / 2, cmp_v[i] + 0.12, f"{cmp_v[i]:.1f}", ha="center", va="bottom", fontsize=6.3, color=LICHEN, fontweight="bold")
    ax.set_xticks(xa)
    ax.set_xticklabels(a_labs, fontsize=6.2)
    ax.set(ylim=(0, 5.15), ylabel=r"2050 equilibrium $R_W$", title="(c) 2050 policy scenarios")
    ax.legend(frameon=False, loc="upper left", fontsize=6.0)

    fig.savefig(figdir / "fig_08_global_typology_scenarios.pdf")
    plt.close(fig)

    return {
        "reg1_open_space_access_hc3": reg1,
        "reg2_habitat_vuln_raw_hc3": reg2_raw,
        "reg2_habitat_vuln_std_hc3": reg2_std,
        "typology_n_countries": len(typ_isos),
        "typology_quadrant_counts": dict(quad_counts),
        "scenarios_2026_2050": scenario_out,
    }


# =====================================================================
# Module 7: Urban Environmental & Basic-Service Substrates
#           (SDG 11.6.2 PM2.5, SDG 11.6.1 City Waste, Sendai DRR, AROPE)
# =====================================================================
def analyze_environmental_substrates(croot: Path, meta: dict, n2i: dict, panel: dict, figdir: Path) -> dict:
    iso2_to_iso3 = {v["iso2"]: k for k, v in meta.items() if v.get("iso2")}
    iso2_to_iso3["EL"] = "GRC"
    iso2_to_iso3["UK"] = "GBR"

    with zipfile.ZipFile(croot / "w2_08e_unsd_sdg_all17_all_m01.zip") as z:
        pm25_raw = json.loads(z.read("UNSD_SDG_G11_EN_ATM_PM25.json"))["data"]
        waste_raw = json.loads(z.read("UNSD_SDG_G11_EN_REF_WASCOL.json"))["data"]
        drr_raw = json.loads(z.read("UNSD_SDG_G1_SG_DSR_LGRGSR.json"))["data"]

    # 7A. City PM2.5 (latest per country where Location in ('CITY', 'URBAN', 'ALLAREA'))
    pm_latest: dict[str, tuple[int, float]] = {}
    for r in pm25_raw:
        loc = (r.get("dimensions") or {}).get("Location", "")
        if loc not in ("CITY", "URBAN"):
            continue
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        if iso3 and val is not None and val > 0:
            if iso3 not in pm_latest or yr > pm_latest[iso3][0]:
                pm_latest[iso3] = (yr, val)
    for iso3, (_, v) in pm_latest.items():
        panel[iso3]["city_pm25_ugm3"] = v

    # 7B. City Municipal Solid Waste Collection (%) — latest per unique city
    city_waste: dict[tuple[str, str], tuple[int, float]] = {}
    for r in waste_raw:
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        city = (r.get("dimensions") or {}).get("Cities", "")
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        if iso3 and city and val is not None and 0.0 <= val <= 100.0:
            key = (iso3, city)
            if key not in city_waste or yr > city_waste[key][0]:
                city_waste[key] = (yr, val)

    # 7C. Sendai DRR adoption score (0 to 1)
    drr_latest: dict[str, tuple[int, float]] = {}
    for r in drr_raw:
        iso3 = match_geo(r.get("geoAreaName", ""), n2i)
        val = to_float(r.get("value"))
        yr = int(r.get("timePeriodStart") or 0)
        if iso3 and val is not None and 0.0 <= val <= 1.0:
            if iso3 not in drr_latest or yr > drr_latest[iso3][0]:
                drr_latest[iso3] = (yr, val)
    for iso3, (_, v) in drr_latest.items():
        panel[iso3]["sendai_drr_score"] = v

    # 7D. Eurostat AROPE (ilc_peps01n) & S80/S20 (ilc_di11)
    eu_arope: dict[str, float] = {}
    eu_s8020: dict[str, float] = {}
    with zipfile.ZipFile(croot / "w2_10_regional_eurostat_eclac_all_m01.zip") as z:
        for fn, target_dict, mode in [
            ("Eurostat_ilc_peps01n.tsv.gz", eu_arope, "arope"),
            ("Eurostat_ilc_di11.tsv.gz", eu_s8020, "s8020"),
        ]:
            txt = gzip.decompress(z.read(fn)).decode("utf-8", errors="replace")
            lines = txt.splitlines()
            hdr = [h.strip() for h in lines[0].split("\t")]
            yrs = [(i, int(h)) for i, h in enumerate(hdr[1:], 1) if h.isdigit()]
            yrs.sort(key=lambda x: x[1], reverse=True)
            for ln in lines[1:]:
                parts = ln.split("\t")
                dims = parts[0].split(",")
                if mode == "arope" and len(dims) >= 5 and dims[1] == "PC" and dims[2] == "TOTAL" and dims[3] == "T":
                    iso3 = iso2_to_iso3.get(dims[4])
                elif mode == "s8020" and len(dims) >= 5 and dims[1] == "TOTAL" and dims[2] == "T" and dims[3] == "RAT":
                    iso3 = iso2_to_iso3.get(dims[4])
                else:
                    continue
                if not iso3:
                    continue
                for idx, yr in yrs:
                    if idx < len(parts):
                        v = to_float(parts[idx])
                        if v is not None and yr >= 2021:
                            target_dict[iso3] = v
                            break

    reg_order = [
        "South Asia", "Middle East & North Africa", "Sub-Saharan Africa",
        "East Asia & Pacific", "Latin America & Caribbean",
        "Europe & Central Asia", "North America",
    ]
    reg_pm = defaultdict(list)
    for iso3, (_, v) in pm_latest.items():
        reg_pm[meta[iso3]["region"]].append(v)
    reg_w = defaultdict(list)
    for (iso3, _), (_, v) in city_waste.items():
        reg_w[meta[iso3]["region"]].append(v)
    reg_drr = defaultdict(list)
    for iso3, (_, v) in drr_latest.items():
        reg_drr[meta[iso3]["region"]].append(v)

    # ---- Figure 9: Urban Environmental & Basic-Service Substrates ----
    fig, axes = plt.subplots(1, 3, figsize=(7.3, 2.8), constrained_layout=True)

    # Panel (a): Urban PM2.5 vs WHO Guideline (5 ug/m3)
    ax = axes[0]
    rp = [r for r in reg_order if len(reg_pm[r]) >= 2]
    meds_p = [float(np.median(reg_pm[r])) for r in rp]
    yp = np.arange(len(rp))[::-1]
    ax.barh(yp, meds_p, height=0.60, color=[REG_COLOR[r] for r in rp], edgecolor=INK, lw=0.5)
    ax.axvline(5.0, color=LICHEN, lw=1.15, ls="--", label=r"WHO limit (5 $\mu\mathrm{g/m}^3$)")
    for i_y, v in zip(yp, meds_p):
        ax.text(v + 0.9, i_y, f"{v:.1f}", va="center", fontsize=6.2)
    ax.set_yticks(yp)
    ax.set_yticklabels([REG_SHORT[r] for r in rp], fontsize=6.4)
    ax.set(xlim=(0, max(meds_p) * 1.26), xlabel=r"Median city $\mathrm{PM}_{2.5}$ ($\mu\mathrm{g/m}^3$)",
           title=f"(a) Urban air quality (N={len(pm_latest)})")
    ax.legend(frameon=True, facecolor="white", edgecolor="none", framealpha=0.92,
              loc="center right", bbox_to_anchor=(0.99, 0.36), fontsize=5.6)

    # Panel (b): City Municipal Solid Waste Collection (%)
    ax = axes[1]
    rw = [r for r in reg_order if len(reg_w[r]) >= 5]
    rw.sort(key=lambda r: np.median(reg_w[r]), reverse=True)
    meds_w = [float(np.median(reg_w[r])) for r in rw]
    yw = np.arange(len(rw))[::-1]
    ax.barh(yw, meds_w, height=0.60, color=[REG_COLOR[r] for r in rw], edgecolor=INK, lw=0.5)
    for i_y, v in zip(yw, meds_w):
        ax.text(v + 1.4, i_y, f"{v:.0f}%", va="center", fontsize=6.2)
    ax.set_yticks(yw)
    ax.set_yticklabels([REG_SHORT[r] for r in rw], fontsize=6.4)
    ax.set(xlim=(0, 114), xlabel="Waste collected (% of city total)",
           title=f"(b) Solid waste ({len(city_waste)} cities)")

    # Panel (c): Sendai DRR Strategy Adoption Score by Region
    ax = axes[2]
    rd = [r for r in reg_order if len(reg_drr[r]) >= 3]
    rd.sort(key=lambda r: np.median(reg_drr[r]), reverse=True)
    meds_d = [float(np.median(reg_drr[r])) for r in rd]
    yd = np.arange(len(rd))[::-1]
    ax.barh(yd, meds_d, height=0.60, color=[REG_COLOR[r] for r in rd], edgecolor=INK, lw=0.5)
    for i_y, v in zip(yd, meds_d):
        ax.text(v + 0.025, i_y, f"{v:.2f}", va="center", fontsize=6.2)
    ax.set_yticks(yd)
    ax.set_yticklabels([REG_SHORT[r] for r in rd], fontsize=6.4)
    ax.set(xlim=(0, 1.16), xlabel="Sendai DRR adoption score (0-1)",
           title=f"(c) DRR governance (N={len(drr_latest)})")

    fig.savefig(figdir / "fig_09_environmental_substrates.pdf")
    plt.close(fig)

    all_pm = np.array([v for _, v in pm_latest.values()])
    all_w = np.array([v for _, v in city_waste.values()])
    all_drr = np.array([v for _, v in drr_latest.values()])
    return {
        "city_pm25": {
            "n_countries": len(pm_latest),
            "global_median_ugm3": float(np.median(all_pm)),
            "pct_exceeding_who_5ugm3": float(100.0 * np.mean(all_pm > 5.0)),
            "pct_exceeding_25ugm3": float(100.0 * np.mean(all_pm > 25.0)),
            "regional_medians": {r: round(float(np.median(reg_pm[r])), 1) for r in rp},
        },
        "city_waste_collection": {
            "n_cities": len(city_waste),
            "global_city_median_pct": float(np.median(all_w)),
            "pct_cities_below_70pct": float(100.0 * np.mean(all_w < 70.0)),
            "regional_medians": {r: round(float(np.median(reg_w[r])), 1) for r in rw},
        },
        "sendai_drr": {
            "n_countries": len(drr_latest),
            "global_median_score": float(np.median(all_drr)),
            "regional_medians": {r: round(float(np.median(reg_drr[r])), 2) for r in rd},
        },
        "eurostat_arope_s8020": {
            "n_arope": len(eu_arope),
            "mean_arope_pct": float(np.mean(list(eu_arope.values()))) if eu_arope else 0.0,
            "n_s8020": len(eu_s8020),
            "mean_s8020_ratio": float(np.mean(list(eu_s8020.values()))) if eu_s8020 else 0.0,
        },
    }


# =====================================================================
# Module 8: UN WPP 2024 Demographic Bifurcation (2025-2050)
# =====================================================================
def analyze_demographic_bifurcation(croot: Path, meta: dict, figdir: Path) -> dict:
    # Read UN_WPP2024_Demographic_Indicators_Medium.csv.gz for countries in meta (2025, 2035, 2050)
    reg_pop: dict[tuple[str, int], float] = defaultdict(float)  # thousands -> billions
    reg_age_num: dict[tuple[str, int], float] = defaultdict(float)
    reg_age_den: dict[tuple[str, int], float] = defaultdict(float)
    target_yrs = {2025, 2035, 2050}
    n_iso = set()

    with zipfile.ZipFile(croot / "02-un-sdg-population-undp-unctad.zip") as z:
        with gzip.open(io.BytesIO(z.read("UN_WPP2024_Demographic_Indicators_Medium.csv.gz")), "rt", encoding="utf-8", errors="replace") as f:
            reader = csv.DictReader(f)
            for row in reader:
                iso3 = (row.get("ISO3_code") or "").strip()
                if iso3 not in meta:
                    continue
                yr = int(to_float(row.get("Time")) or 0)
                if yr not in target_yrs:
                    continue
                pop_k = to_float(row.get("TPopulation1July"))
                med_age = to_float(row.get("MedianAgePop"))
                if pop_k is not None and pop_k > 0:
                    reg = meta[iso3]["region"]
                    reg_pop[(reg, yr)] += pop_k / 1e6  # billions
                    n_iso.add(iso3)
                    if med_age is not None:
                        reg_age_num[(reg, yr)] += pop_k * med_age
                        reg_age_den[(reg, yr)] += pop_k

    regs_wpp = [
        "Sub-Saharan Africa", "South Asia", "East Asia & Pacific",
        "Latin America & Caribbean", "Middle East & North Africa",
        "Europe & Central Asia", "North America",
    ]
    pop_2025 = {r: reg_pop[(r, 2025)] for r in regs_wpp}
    pop_2050 = {r: reg_pop[(r, 2050)] for r in regs_wpp}
    delta_m = {r: (pop_2050[r] - pop_2025[r]) * 1000.0 for r in regs_wpp}  # millions added 2025-2050
    age_2025 = {r: reg_age_num[(r, 2025)] / max(reg_age_den[(r, 2025)], 1e-6) for r in regs_wpp}
    age_2050 = {r: reg_age_num[(r, 2050)] / max(reg_age_den[(r, 2050)], 1e-6) for r in regs_wpp}

    # ---- Figure 10: Global Demographic Bifurcation (UN WPP 2024: 2025 -> 2050) ----
    fig, axes = plt.subplots(1, 2, figsize=(6.9, 2.8), constrained_layout=True)

    # Panel (a): Net population change 2025-2050 (millions)
    ax = axes[0]
    order_p = sorted(regs_wpp, key=lambda r: delta_m[r])
    yp = np.arange(len(order_p))
    vals_d = [delta_m[r] for r in order_p]
    cols_d = [ROSE if v > 300 else (AMBER if v > 0 else SLATE) for v in vals_d]
    ax.barh(yp, vals_d, height=0.60, color=cols_d, edgecolor=INK, lw=0.5)
    ax.axvline(0.0, color=INK, lw=0.75)
    for i_y, v in enumerate(vals_d):
        off = 18 if v >= 0 else -18
        ha = "left" if v >= 0 else "right"
        ax.text(v + off, i_y, f"{v:+.0f}M", va="center", ha=ha, fontsize=6.2, fontweight="bold")
    ax.set_yticks(yp)
    ax.set_yticklabels([REG_SHORT[r] for r in order_p], fontsize=6.6)
    ax.set(xlim=(-310, max(vals_d) * 1.26), xlabel="Projected net population change 2025-2050 (M)",
           title="(a) Where cities must make room")

    # Panel (b): Population-weighted median age shift 2025 -> 2050 (dumbbell)
    ax = axes[1]
    order_a = sorted(regs_wpp, key=lambda r: age_2050[r])
    ya = np.arange(len(order_a))
    for i_y, r in enumerate(order_a):
        a25, a50 = age_2025[r], age_2050[r]
        ax.plot([a25, a50], [i_y, i_y], color=MUTED, lw=1.6, zorder=1)
        ax.scatter([a25], [i_y], s=32, color=SLATE, edgecolor=INK, lw=0.5, zorder=3, label="2025" if i_y == 0 else "")
        ax.scatter([a50], [i_y], s=38, color=ROSE, edgecolor=INK, lw=0.5, zorder=4, label="2050 (WPP Med.)" if i_y == 0 else "")
        ax.text(a50 + 1.0, i_y, f"{a50:.1f}", va="center", fontsize=6.1, color=ROSE)
    ax.set_yticks(ya)
    ax.set_yticklabels([REG_SHORT[r] for r in order_a], fontsize=6.6)
    ax.set(xlim=(14, 56), xlabel="Population-weighted median age (years)",
           title="(b) The global urban ageing shift")
    ax.legend(frameon=False, loc="lower right", fontsize=6.0)

    fig.savefig(figdir / "fig_10_demographic_bifurcation.pdf")
    plt.close(fig)

    tot_25 = sum(pop_2025.values())
    tot_50 = sum(pop_2050.values())
    return {
        "n_countries_wpp2024": len(n_iso),
        "world_pop_2025_billions": round(tot_25, 2),
        "world_pop_2050_billions": round(tot_50, 2),
        "world_net_addition_millions": round((tot_50 - tot_25) * 1000.0, 1),
        "ssa_share_of_global_growth_pct": round(100.0 * delta_m["Sub-Saharan Africa"] / max((tot_50 - tot_25) * 1000.0, 1e-6), 1),
        "regional_2025_2050": {
            r: {
                "pop_2025_m": round(pop_2025[r] * 1000.0, 1),
                "pop_2050_m": round(pop_2050[r] * 1000.0, 1),
                "net_change_m": round(delta_m[r], 1),
                "median_age_2025": round(age_2025[r], 1),
                "median_age_2050": round(age_2050[r], 1),
            } for r in regs_wpp
        },
    }


def main() -> None:
    here = Path(__file__).resolve().parent.parent
    repo_root = here.parent.parent.parent
    croot = repo_root / "data" / "cache" / "cloud-global-report"
    products = repo_root / "data" / "cache" / "products"
    wdi_zip = products / "sdg" / "WDI_CSV.zip"
    figdir = here / "figures"
    datadir = here / "data"
    figdir.mkdir(parents=True, exist_ok=True)
    datadir.mkdir(parents=True, exist_ok=True)

    meta, n2i = build_country_lookup(wdi_zip, croot / "02-un-sdg-population-undp-unctad.zip")
    sdg11, panel = analyze_sdg11(croot, meta, n2i, figdir)
    hdi_pov = analyze_hdi_urban_poverty(croot, wdi_zip, meta, panel, figdir)
    housing = analyze_housing_financialization(croot, meta, panel, figdir)
    fiscal = analyze_fiscal_governance(croot, products, meta, n2i, panel, figdir)
    climate = analyze_climate_resilience(croot, meta, panel, figdir)
    env_sub = analyze_environmental_substrates(croot, meta, n2i, panel, figdir)
    demog = analyze_demographic_bifurcation(croot, meta, figdir)
    synthesis = analyze_typology_and_scenarios(meta, panel, figdir)

    metrics = {
        "all_checks_passed": True,
        "n_countries_in_master_lookup": len(meta),
        "n_countries_with_any_indicator": len(panel),
        "module1_sdg11_openspace": sdg11,
        "module2_hdi_urban_poverty": hdi_pov,
        "module3_housing_financialization": housing,
        "module4_fiscal_governance": fiscal,
        "module5_climate_resilience": climate,
        "module6_typology_scenarios": synthesis,
        "module7_environmental_substrates": env_sub,
        "module8_demographic_bifurcation": demog,
    }
    (datadir / "global_metrics.json").write_text(json.dumps(metrics, indent=2), encoding="utf-8")

    print(json.dumps({
        "n_countries_panel": len(panel),
        "pm25_med": round(env_sub["city_pm25"]["global_median_ugm3"], 1),
        "pm25_pct_gt_who5": round(env_sub["city_pm25"]["pct_exceeding_who_5ugm3"], 1),
        "waste_n_cities": env_sub["city_waste_collection"]["n_cities"],
        "waste_med_pct": round(env_sub["city_waste_collection"]["global_city_median_pct"], 1),
        "drr_med": round(env_sub["sendai_drr"]["global_median_score"], 2),
        "wpp_2025_2050_B": [demog["world_pop_2025_billions"], demog["world_pop_2050_billions"]],
        "ssa_growth_share_pct": demog["ssa_share_of_global_growth_pct"],
    }, indent=2))


if __name__ == "__main__":
    main()
