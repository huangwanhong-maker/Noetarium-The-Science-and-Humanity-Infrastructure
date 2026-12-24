"""Draws the note's figures from the study's results (research/experiments/2026-12-11-from-the-primitive-to-the-wall-plug/
results) into figures/*.pdf. Nothing is computed here but positions of what the engines answered. The inks are the
visualization layer's ten (visualization/js/dynamics/charts.js), held apart in every colour vision there, and the stages
wear the inks the workbench gives them (visualization/js/energy/account.js), so a reader of the workbench reads the same
colours here; every series is also named, so that no identity rests on colour alone.

    python3 figures.py
"""
from __future__ import annotations

import json
import math
import os
from datetime import datetime, timezone
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("pdf")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib import font_manager  # noqa: E402
from matplotlib.patches import Patch, Rectangle  # noqa: E402

HERE = Path(__file__).resolve().parent
RESULTS = HERE.parents[2] / "research" / "experiments" / "2026-12-11-from-the-primitive-to-the-wall-plug" / "results"
OUT = HERE / "figures"
OUT.mkdir(exist_ok=True)

for f in ("regular", "bold", "italic"):
    try:
        font_manager.fontManager.addfont(f"/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyrepagella-{f}.otf")
    except Exception:  # noqa: BLE001 - another serif serves
        pass
plt.rcParams.update({
    "font.family": "serif", "font.serif": ["TeX Gyre Pagella", "DejaVu Serif"], "mathtext.fontset": "dejavuserif",
    "font.size": 8.5, "axes.titlesize": 9, "axes.labelsize": 8.5, "xtick.labelsize": 7.5, "ytick.labelsize": 7.5,
    "legend.fontsize": 7.5, "axes.edgecolor": "#8c8c8c", "axes.linewidth": 0.6, "xtick.color": "#555555",
    "ytick.color": "#555555", "axes.labelcolor": "#222222", "text.color": "#222222", "axes.grid": False,
    "xtick.major.width": 0.5, "ytick.major.width": 0.5, "xtick.minor.width": 0.4, "ytick.minor.width": 0.4,
    "pdf.fonttype": 3, "axes.spines.top": False, "axes.spines.right": False,
})

INKS = ["#b8577a", "#1f99c7", "#617209", "#c18434", "#5469b4", "#6e9a65", "#8c654f", "#917ca2", "#1c8580", "#7f5f96"]
STAGE_INKS = {"core": INKS[0], "readout": INKS[1], "encoding": INKS[9], "memory_io": INKS[4], "drive": INKS[3],
              "control": INKS[7], "cooling": INKS[8], "consumables": INKS[2], "idle": INKS[6], "embodied": INKS[5],
              "verification": "#9a9196"}
STAGES = ["encoding", "core", "readout", "memory_io", "drive", "control", "cooling", "consumables", "idle", "verification",
          "embodied"]
STAGE_WORDS = {"encoding": "encoding", "core": "core", "readout": "readout", "memory_io": "memory and I/O", "drive": "drive",
               "control": "control", "cooling": "cooling", "consumables": "consumables", "idle": "idle",
               "verification": "verification", "embodied": "embodied"}
GRID = "#e6e1de"
TEXT2 = "#555555"
VERDICT = {"superior": (INKS[1], "^", "superior"), "inferior": (INKS[0], "v", "inferior"), "undecided": (INKS[3], "D", "undecided")}

A = json.loads((RESULTS / "accounts.json").read_text(encoding="utf-8"))
S = json.loads((RESULTS / "systems.json").read_text(encoding="utf-8"))
costed = [r for r in A if r["account"].get("total") and r["account"]["total"][1] > 0]


def mid(iv):
    return (iv[0] + iv[1]) / 2


def grid(ax, axis="x"):
    ax.grid(True, axis=axis, which="major", color=GRID, linewidth=0.5)
    ax.set_axisbelow(True)


def save(fig, name):
    stamp = datetime.fromtimestamp(int(os.environ.get("SOURCE_DATE_EPOCH", "1797033600")), tz=timezone.utc)
    fig.savefig(OUT / name, bbox_inches="tight", pad_inches=0.02,
                metadata={"CreationDate": stamp, "ModDate": stamp})
    plt.close(fig)


# ---------------------------------------------------------------------------------------- 1. the primitive's share
def fig_shares():
    rows = [r for r in costed if r["account"].get("core") and r["account"]["core"][1] > 0]
    rows.sort(key=lambda r: mid(r["account"]["core_share"]))
    fig, ax = plt.subplots(figsize=(6.3, 3.1))
    xs = list(range(len(rows)))
    for i, r in enumerate(rows):
        lo, hi = r["account"]["core_share"]
        ax.plot([i, i], [max(lo, 1e-24), hi], color=INKS[4], lw=0.9, alpha=0.55, solid_capstyle="round")
    ax.scatter(xs, [mid(r["account"]["core_share"]) for r in rows], s=9, color=INKS[4], zorder=3, linewidths=0)
    ax.set_yscale("log")
    ax.set_ylim(1e-23, 3)
    # the three lines' names: a half and a hundredth above their lines, a thousandth below its own, so that none crowds
    for y, lab, above in ((1e-2, "a hundredth", True), (1e-3, "a thousandth", False), (0.5, "a half", True)):
        ax.axhline(y, color="#8c8c8c", lw=0.5, ls=(0, (3, 2)))
        ax.text(0, y * 1.35 if above else y / 1.35, lab, ha="left", va="bottom" if above else "top", fontsize=7,
                color=TEXT2)
    label = {"living.repressilator": ("a genetic clock", (14, -2), "left"),
             "quantum.vqe": ("a noisy quantum processor", (12, -4), "left"),
             "living.physarum": ("Physarum", (-10, 6), "right"),
             "photonics.pre-adc": ("pre-ADC optics", (10, -8), "left"),
             "photonics.mesh": ("interferometer mesh", (-12, 8), "right"),
             "spintronics.oscillator-reservoir": ("spin-torque oscillator", (6, -16), "left"),
             "fluids.wax-pixel": ("wax pixel", (-6, -20), "right")}
    for i, r in enumerate(rows):
        if r["experiment"] in label:
            y = mid(r["account"]["core_share"])
            text, off, ha = label[r["experiment"]]
            ax.annotate(text, (i, y), xytext=off, textcoords="offset points", ha=ha, va="center", fontsize=6.8,
                        color="#222222", arrowprops=dict(arrowstyle="-", color="#8c8c8c", lw=0.4, shrinkA=1, shrinkB=2))
    ax.set_xlim(-1, len(rows))
    ax.set_xticks([])
    ax.set_xlabel(f"accounts booking a core ({len(rows)}), ordered by the midpoint of the primitive's share")
    ax.set_ylabel("share of the primitive in a verified result")
    grid(ax, "y")
    save(fig, "shares.pdf")


# ------------------------------------------------------------------------------------ 2. the stages of every account
def fig_stages():
    """Readable stage-account panels; every row comes from the unchanged result record."""
    rows = sorted(costed, key=lambda r: (r["family"], r["experiment"]))
    short = ["encode", "core", "readout", "memory/I/O", "drive", "control", "cooling", "consumables", "idle", "verify", "embodied"]
    cmap = plt.get_cmap("Greys")
    for panel, offset in enumerate(range(0, len(rows), 32), 1):
        part = rows[offset:offset + 32]
        fig, ax = plt.subplots(figsize=(6.5, 3.8))
        fig.subplots_adjust(left=0.34, right=0.98, top=0.80, bottom=0.16)
        for i, r in enumerate(part):
            total = r["account"]["total_mid"] or mid(r["account"]["total"])
            stages = {d["stage"]: d for d in r["account"]["stages"]}
            for j, name in enumerate(STAGES):
                data = stages.get(name)
                if not data or not data["present"]:
                    ax.add_patch(Rectangle((j, i), 1, 1, facecolor="white", edgecolor="#888888", hatch="////", lw=0.2))
                elif (data["mid"] or 0) <= 0:
                    ax.add_patch(Rectangle((j, i), 1, 1, facecolor="white", edgecolor="#dddddd", lw=0.4))
                    ax.plot([j + .3, j + .7], [i + .5, i + .5], color="#666666", lw=.6)
                else:
                    share = data["mid"] / total
                    tone = min(max((math.log10(share) + 8) / 8, 0), 1)
                    ax.add_patch(Rectangle((j, i), 1, 1, facecolor=cmap(.1 + .8 * tone), edgecolor="white", lw=.4))
            dominant = r["account"].get("dominant")
            if dominant:
                ax.plot(STAGES.index(dominant) + .5, i + .5, marker="o", ms=2.4, color="white", mec="black", mew=.4)
        ax.set_xlim(0, len(STAGES)); ax.set_ylim(len(part), 0)
        ax.set_xticks([j + .5 for j in range(len(STAGES))]); ax.set_xticklabels(short, rotation=40, ha="left", fontsize=7)
        ax.xaxis.tick_top()
        ax.set_yticks([j + .5 for j in range(len(part))]); ax.set_yticklabels([r["experiment"] for r in part], fontsize=6.5, family="monospace")
        ax.tick_params(length=0, pad=2)
        for spine in ax.spines.values(): spine.set_visible(False)
        fig.text(.34, .075, "Darker: larger share; hatch: missing; dash: declared zero; circle: largest stage", fontsize=6.5)
        save(fig, f"stages-{panel}.pdf")


# ------------------------------------------------------------------------------- 3. verdicts at the core and the plug
def fig_verdicts():
    rows = [r for r in costed if (r["comparison"] or {}).get("core_ratio") and r["comparison"]["core_ratio"][1] > 0
            and (r["comparison"] or {}).get("verdict") in VERDICT]
    fig, ax = plt.subplots(figsize=(4.6, 4.2))
    lo_lim, hi_lim = 1e-24, 1e14
    ax.add_patch(Rectangle((1, 1), hi_lim, hi_lim, facecolor="#eaf3f8", edgecolor="none", zorder=0))
    ax.plot([lo_lim, hi_lim], [lo_lim, hi_lim], color="#8c8c8c", lw=0.6, ls=(0, (3, 2)), zorder=1)
    ax.axhline(1, color="#8c8c8c", lw=0.5)
    ax.axvline(1, color="#8c8c8c", lw=0.5)
    for r in rows:
        c = r["comparison"]
        cx, cy = c["core_ratio"], c["ratio"]
        ink, mk, _ = VERDICT[c["verdict"]]
        x, y = math.sqrt(max(cx[0], 1e-30) * cx[1]), math.sqrt(max(cy[0], 1e-30) * cy[1])
        ax.plot([max(cx[0], lo_lim), cx[1]], [y, y], color=ink, lw=0.6, alpha=0.6)
        ax.plot([x, x], [max(cy[0], lo_lim), cy[1]], color=ink, lw=0.6, alpha=0.6)
        ax.plot(x, y, marker=mk, ms=4.2, color=ink, mec="white", mew=0.5, ls="", zorder=3)
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlim(1e-12, 1e13)
    ax.set_ylim(1e-18, 1e9)
    ax.set_xlabel("ratio $R$ of baseline to substrate, core only")
    ax.set_ylabel("ratio $R$ of baseline to substrate, wall plug")
    ax.text(3e12, 2e8, "superior at both\nboundaries", ha="right", va="top", fontsize=7, color=TEXT2)
    ax.annotate("diagonal: equal ratios", (3e7, 3e7), xytext=(3e12, 3e4), ha="right", va="center", fontsize=7, color=TEXT2,
                arrowprops=dict(arrowstyle="-", color="#8c8c8c", lw=0.4))
    ax.text(3e12, 4e-18, "superior at the core,\ninferior at the wall plug", ha="right", va="bottom", fontsize=7, color=TEXT2)
    handles = [plt.Line2D([], [], marker=m, ls="", color=k, mec="white", ms=5, label=f"wall plug: {w}")
               for k, m, w in VERDICT.values()]
    ax.legend(handles=handles, loc="upper left", frameon=False, bbox_to_anchor=(0.0, 1.0))
    save(fig, "verdicts.pdf")


# ------------------------------------------------------------------------------------------------- 4. reservoirs
RES = [("photonics.delay-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
       ("chemical.bz-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
       ("analogue.reservoir", "NARMA10", "nrmse", ["twin", "delay"]),
       ("thermal.waste-heat-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
       ("mechanical.elastic-reservoir", "NARMA10", "nrmse", ["twin", "line"]),
       ("infrastructure.district-heating", "NARMA10", "nrmse", ["line", "line5"]),
       ("living.microcosm", "NARMA10", "narma10", ["narma10_best"]),
       ("living.microcosm", "NARMA2", "narma2", ["narma2_best"]),
       ("living.microcosm", "the input's square", "square", ["square_best"]),
       ("spintronics.oscillator-reservoir", "NARMA2", "nrmse", ["twin", "line"]),
       ("quantum.ising-reservoir", "NARMA2", "nrmse", ["twin", "line"]),
       ("fluids.channel-reservoir", "EC2's target", "nrmse", ["twin_best", "line"]),
       ("fluids.wave-tank", "XOR, read through a threshold", "nrmse", ["twin", "line"]),
       ("geophysical.seismic-coda", "a deep stratum's change", "coda_nrmse", ["direct_nrmse", "delay_nrmse"])]


def fig_reservoirs():
    by = {r["experiment"]: {v["id"]: v["value"] for v in r["values"]} for r in A}
    rows = []
    for exp, task, k, bks in RES:
        v = by[exp]
        rows.append((exp, task, min(v[b] for b in bks) / v[k]))
    rows.sort(key=lambda t: t[2])
    fig, ax = plt.subplots(figsize=(6.3, 3.2))
    for i, (exp, task, g) in enumerate(rows):
        ink = INKS[1] if g > 1 else INKS[0]
        ax.plot([1, g], [i, i], color=ink, lw=1.6, solid_capstyle="round")
        ax.plot(g, i, marker="o", ms=4.5, color=ink, mec="white", mew=0.6)
        ax.text(g * (1.06 if g > 1 else 0.94), i, f"{g:.2f}", va="center", ha="left" if g > 1 else "right", fontsize=6.8,
                color="#222222")
    ax.axvline(1, color="#555555", lw=0.6)
    ax.set_xscale("log")
    ax.set_xlim(0.3, 4)
    ax.set_yticks(range(len(rows)))
    ax.set_yticklabels([f"{e}  ·  {t}" for e, t, _ in rows], fontsize=6.6)
    ax.set_xticks([0.3, 0.5, 1, 2, 3])
    ax.set_xticklabels(["0.3", "0.5", "1", "2", "3"])
    ax.set_xlabel("gain $g$: held-out error of the better baseline relative to that of the substrate")
    ax.text(0.97, len(rows) - 1, "← baseline at least as accurate", ha="right", va="center", fontsize=7, color=TEXT2)
    ax.text(1.04, 0, "substrate more accurate than twin and delay line →", ha="left", va="center", fontsize=7, color=TEXT2)
    ax.set_ylim(-0.7, len(rows) - 0.3)
    grid(ax, "x")
    save(fig, "reservoirs.pdf")


# ------------------------------------------------------------------------------------------ 5. utilisation
def fig_utilisation():
    pick = [("photonics.mesh", "interferometer mesh"), ("photonics.delay-reservoir", "photonic delay reservoir"),
            ("probabilistic.pbits", "p-bit annealer"), ("memristive.crossbar", "memristor crossbar"),
            ("living.physarum", "Physarum plate"), ("chemical.bz-reservoir", "BZ reservoir")]
    by = {r["experiment"]: r for r in A}
    fig, ax = plt.subplots(figsize=(6.3, 2.9))
    ends = []
    for k, (exp, name) in enumerate(pick):
        pts = by[exp]["utilisation"]
        u = [p[0] for p in pts]
        e = [p[1] / pts[-1][1] for p in pts]
        ax.plot(u, e, color=INKS[[4, 1, 3, 9, 6, 2][k]], lw=1.4)
        ends.append((e[0], name, INKS[[4, 1, 3, 9, 6, 2][k]]))
    ends.sort()
    ys = []
    for y, name, ink in ends:  # labels at the left end, pushed apart in log space
        ly = math.log10(y)
        if ys and ly - ys[-1] < 0.16:
            ly = ys[-1] + 0.16
        ys.append(ly)
        ax.text(0.00093, 10 ** ly, name, ha="right", va="center", fontsize=6.8, color="#222222")
        ax.plot([0.00095, 0.001], [10 ** ly, y], color=ink, lw=0.5)
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlim(0.00025, 1.05)
    ax.set_xlabel("utilisation $u$: share of time spent computing")
    ax.set_ylabel("energy per result relative to $u = 1$")
    grid(ax, "y")
    save(fig, "utilisation.pdf")


# ------------------------------------------------------------------------------------- 6. a stage beside its floor
def fig_floors():
    r = next(x for x in A if x["experiment"] == "photonics.mesh")
    st = r["account"]["stages"]
    fig, ax = plt.subplots(figsize=(6.3, 2.9))
    rows = [s for s in st if s["present"] and s["energy"][1] > 0]
    rows.sort(key=lambda s: -mid(s["energy"]))
    for i, s in enumerate(rows):
        ink = STAGE_INKS[s["stage"]]
        lo, hi = s["energy"]
        ax.plot([max(lo, 1e-25), hi], [i, i], color=ink, lw=5, solid_capstyle="butt", alpha=0.9)
        f = s.get("floor")
        if f and f[0] > 0:
            mk = "|" if s.get("floor_physical") else "x"
            ax.plot(f[0], i, marker=mk, ms=9, color="#222222", mew=1.1)
            ax.plot([f[0], max(lo, 1e-25)], [i, i], color="#b5aaa6", lw=0.6, ls=(0, (1, 2)))
    ax.set_yticks(range(len(rows)))
    ax.set_yticklabels([STAGE_WORDS[s["stage"]] for s in rows])
    ax.invert_yaxis()
    ax.set_xscale("log")
    ax.set_xlim(1e-20, 1e-8)
    ax.set_xlabel("energy per result (J); bars: model ranges, ticks: physical floors")
    grid(ax, "x")
    save(fig, "floors.pdf")


# ---------------------------------------------------------------------------------------------- 7. the three systems
def si(x):
    for f, pfx in ((1e9, "G"), (1e6, "M"), (1e3, "k"), (1, ""), (1e-3, "m"), (1e-6, "µ"), (1e-9, "n"), (1e-12, "p"),
                   (1e-15, "f")):
        if abs(x) >= f * 0.9995:
            return f"{x / f:.3g} {pfx}J"
    return f"{x:.3g} J"


def fig_systems():
    order = [("photonics.bench", "Photonic interferometer bench"),
             ("quantum.dilution", "Superconducting processor with refrigeration"),
             ("chemical.incubator", "Chemical reservoir with incubation")]
    for panel, (sid, title) in enumerate(order, 1):
        fig, ax = plt.subplots(figsize=(6.3, 2.65))
        h = S["examples"][sid]["hardware"]["account"]
        devs = [d for d in h["devices"] if d["present"] and d["total"][1] > 0]
        devs.sort(key=lambda d: -(d["mid"] or 0))
        positive = [d["total"][0] for d in devs if d["total"][0] > 0]
        left = min(positive) / 4
        for i, d in enumerate(devs):
            lo, hi = d["total"]
            ink = STAGE_INKS.get(d["stage"], "#9a9196")
            ax.plot([lo if lo > 0 else left, hi], [i, i], color=ink, lw=4.2, solid_capstyle="butt")
            if lo == 0:
                ax.text(left * 1.15, i, "from 0", va="center", ha="left", fontsize=6, color="white")
            ax.plot(d["mid"], i, marker="|", ms=7, color="#222222", mew=0.8)
        ax.set_xlim(left, h["total"][1] * 2.5)
        ax.set_yticks(range(len(devs)))
        ax.set_yticklabels([f"{d['id']}  ({STAGE_WORDS.get(d['stage'], d['stage'])})" for d in devs], fontsize=6.8)
        ax.invert_yaxis()
        ax.set_xscale("log")
        lo, hi = h["total"]
        ax.axvspan(lo, hi, color="#efe9e6", zorder=0)
        ax.set_title(f"{title}: total {si(lo)} to {si(hi)} (shaded)", loc="left", fontsize=8.2)
        ax.set_xlabel("energy per verified result (J): interval and midpoint of each device", fontsize=7.5)
        grid(ax, "x")
        save(fig, f"systems-{panel}.pdf")


# ---------------------------------------------------------------------------------------------- 8. the ambient swept
def fig_ambient():
    fig, axes = plt.subplots(1, 2, figsize=(6.3, 2.7), gridspec_kw={"wspace": 0.5})
    for ax, (sid, title, unit, scale) in zip(axes, (("photonics.bench", "the mesh on its bench", "nJ", 1e9),
                                                    ("chemical.incubator", "the BZ reservoir in its incubator", "J", 1))):
        sw = S["sweeps"][sid]["answer"]["points"]
        T = [p["value"] - 273.15 for p in sw]
        lo = [p["total"][0] * scale for p in sw]
        hi = [p["total"][1] * scale for p in sw]
        md = [p["mid"] * scale for p in sw]
        ax.fill_between(T, lo, hi, color=INKS[4], alpha=0.16, lw=0)
        ax.plot(T, md, color=INKS[4], lw=1.5)
        env = S["examples"][sid]["system"]["environment"]["ambient_temperature"]["value"]
        ax.axvspan(env[0] - 273.15, env[1] - 273.15, color="#f2ebe7", zorder=0)
        ax.text((env[0] + env[1]) / 2 - 273.15, 0.97, "declared\nroom", transform=ax.get_xaxis_transform(), ha="center",
                va="top", fontsize=6.5, color=TEXT2)
        big = sorted(sw[len(sw) // 2]["stages"].items(), key=lambda kv: -kv[1])[:3]
        for k, (stage, _) in enumerate(big):
            ys = [p["stages"][stage] * scale for p in sw]
            ax.plot(T, ys, color=STAGE_INKS[stage], lw=1.0, ls=(0, (4, 1.5)))
            ax.text(T[-1] + 0.6, ys[-1], STAGE_WORDS[stage], fontsize=6.5, va="center", color="#222222")
        ax.text(T[-1] + 0.6, md[-1], "total", fontsize=6.5, va="center", color="#222222")
        bad = [f["value"] - 273.15 for f in S["sweeps"][sid]["faults"] if f["faults"] or f["device_faults"]]
        if bad:
            step = T[1] - T[0]
            ax.axvspan(min(bad) - step / 2, T[-1], facecolor="none", edgecolor="#d3c2b8", hatch="///", lw=0, zorder=0.5)
            ax.text(min(bad) - step / 2 - 0.4, 0.30, "zone below ambient,\nno refrigeration: a fault", transform=ax.get_xaxis_transform(),
                    ha="right", va="bottom", fontsize=6.2, color="#8c654f")
        ax.set_yscale("log")
        ax.set_xlim(T[0], T[-1])
        ax.set_xlabel("ambient temperature (°C)")
        ax.set_ylabel(f"{unit} per verified result")
        ax.set_title(title, loc="left", fontsize=8.2)
        grid(ax, "y")
    save(fig, "ambient.pdf")


# ------------------------------------------------------------------------------- 9. what moves the verdicts (further)
F = json.loads((RESULTS / "further.json").read_text(encoding="utf-8"))
TABLES = HERE / "tables"


def fig_scenarios():
    """The 112 verdicts under each scenario as a bar of three parts: superior, undecided, inferior, in that order from the
    left, each part named on the bar where it has room and the scenario named beside it."""
    sc = json.loads((TABLES / "scenarios.json").read_text(encoding="utf-8"))
    n = sc[0]["superior"] + sc[0]["undecided"] + sc[0]["inferior"]
    fig, ax = plt.subplots(figsize=(6.3, 3.5))
    order = ("superior", "undecided", "inferior")
    for i, s in enumerate(sc):
        y = len(sc) - 1 - i
        x = 0
        for k in order:
            w = s[k]
            if w:
                ax.barh(y, w, left=x, height=0.62, color=VERDICT[k][0], edgecolor="white", linewidth=1.0)
                if w >= 4:
                    ax.text(x + w / 2, y, str(w), ha="center", va="center", fontsize=6.8, color="white" if k != "undecided" else "#222222")
            x += w
        if i == 0:
            ax.axhline(y - 0.5, color="#8c8c8c", lw=0.5)
    ax.set_yticks(range(len(sc)))
    ax.set_yticklabels([s["label"] for s in reversed(sc)], fontsize=7)
    ax.set_xlim(0, n)
    ax.set_ylim(-0.6, len(sc) - 0.4)
    ax.set_xlabel(f"comparisons with a verdict at the wall plug ({n})")
    ax.spines["left"].set_visible(False)
    ax.tick_params(axis="y", length=0)
    handles = [Patch(facecolor=VERDICT[k][0], edgecolor="white", label=k) for k in order]
    ax.legend(handles=handles, loc="lower center", bbox_to_anchor=(0.5, 1.0), ncol=3, frameon=False)
    save(fig, "scenarios.pdf")


SIZE_TITLES = {"photonics.mesh": ("interferometer mesh", "modes"), "memristive.crossbar": ("memristive crossbar", "tile side"),
               "photonics.conversion-wall": ("photonic product, lossy", "width"),
               "photonics.pre-adc": ("pre-ADC optics", "frame side"),
               "photonics.diffractive-network": ("diffractive network", "pixels"),
               "probabilistic.pbits": ("p-bits", "spins"), "analogue.oscillator-ising": ("oscillator Ising machine", "vertices"),
               "photonics.coherent-ising": ("coherent Ising machine", "spins"),
               "quantum.ising-reservoir": ("quantum reservoir", "qubits"),
               "photonics.delay-reservoir": ("photonic delay reservoir", "virtual nodes")}


TICKS = {"photonics.conversion-wall": [4, 64, 1024], "photonics.diffractive-network": [4, 8, 16, 24],
         "photonics.delay-reservoir": [5, 25, 100], "probabilistic.pbits": [6, 10, 14, 20]}


def fig_sizes():
    """The ratio of baseline to substrate at the wall plug as each problem grows: the band from its low to its high end,
    the verdict marked at each size, and the line of parity."""
    exps = list(F["sizes"])
    fig, axes = plt.subplots(2, 5, figsize=(6.6, 3.6), sharey=False)
    for ax, e in zip(axes.flat, exps):
        rows = F["sizes"][e]["rows"]
        xs = [r["size"] for r in rows]
        lo = [r["ratio"][0] for r in rows]
        hi = [r["ratio"][1] for r in rows]
        ax.fill_between(xs, lo, hi, color="#d9d2e6", lw=0, zorder=1)
        ax.plot(xs, lo, color=INKS[4], lw=0.8, zorder=2)
        ax.plot(xs, hi, color=INKS[4], lw=0.8, zorder=2)
        for r in rows:
            ink, mk, _ = VERDICT[r["verdict"]]
            g = math.sqrt(r["ratio"][0] * r["ratio"][1])
            ax.plot(r["size"], g, marker=mk, ms=3.8, color=ink, mec="white", mew=0.4, ls="", zorder=3)
        ax.axhline(1, color="#555555", lw=0.5, zorder=1.5)
        ax.set_xscale("log", base=2)
        ax.set_yscale("log")
        title, word = SIZE_TITLES[e]
        ax.set_title(title, loc="left", fontsize=7.2)
        ax.set_xlabel(word, fontsize=7, labelpad=1)
        ticks = TICKS.get(e, xs if len(xs) <= 6 else xs[::2])
        ax.set_xticks(ticks)
        ax.set_xticklabels([str(x) for x in ticks], fontsize=6)
        ax.tick_params(axis="y", labelsize=6)
        ax.minorticks_off()
        if e == "photonics.conversion-wall":
            ax.set_ylim(1e-6, 1e7)
            ax.text(0.97, 0.97, "at 4096:\nbelow $10^{-30}$", transform=ax.transAxes, ha="right", va="top", fontsize=5.8,
                    color=TEXT2)
        grid(ax, "y")
    axes[0, 0].set_ylabel("ratio $R$ (baseline / substrate)", fontsize=7)
    axes[1, 0].set_ylabel("ratio $R$ (baseline / substrate)", fontsize=7)
    handles = [plt.Line2D([], [], marker=m, ls="", color=k, mec="white", ms=5, label=w) for k, m, w in VERDICT.values()]
    handles.append(Patch(facecolor="#d9d2e6", label="the ratio's interval"))
    fig.legend(handles=handles, loc="lower center", ncol=4, frameon=False, bbox_to_anchor=(0.5, -0.03))
    fig.tight_layout(rect=(0, 0.05, 1, 1), w_pad=0.6, h_pad=0.9)
    save(fig, "sizes.pdf")


OT_NAMES = {"photonics.mesh": "interferometer mesh", "memristive.crossbar": "memristive crossbar",
            "photonics.conversion-wall": "lossy product (ch. 33)"}
OT_INKS = {"photonics.mesh": INKS[4], "memristive.crossbar": INKS[2], "photonics.conversion-wall": INKS[3]}


def fig_onetask():
    """One N × N product on three substrates: each one's energy per product beside the processor's, as intervals; and each
    pair's ratio, with the figures both declare alike taken as one (dark) and apart (light)."""
    O = F["one_task"]
    run = {(r["experiment"], r["size"]): r for r in O["runs"]}
    ns = O["sizes"]
    fig, axes = plt.subplots(1, 4, figsize=(6.7, 2.25), gridspec_kw={"width_ratios": [1.35, 1, 1, 1]})
    ax = axes[0]
    series = [("digital.int8-45nm", "processor, int8", "#8c8c8c")] + [(e, OT_NAMES[e], OT_INKS[e]) for e in OT_NAMES]
    for j, (e, label, ink) in enumerate(series):
        off = 2 ** ((j - 1.5) * 0.11)
        for n in ns:
            r = run[(e if e in OT_NAMES else "photonics.mesh", n)]
            iv = r["against_baseline"]["baseline_total"] if e not in OT_NAMES else r["total"]
            ax.plot([n * off] * 2, iv, color=ink, lw=1.6, solid_capstyle="butt")
            ax.plot(n * off, math.sqrt(iv[0] * iv[1]), marker="o", ms=2.6, color=ink, mec="white", mew=0.3)
        ax.plot([], [], color=ink, lw=1.6, label=label)
    ax.set_xscale("log", base=2)
    ax.set_yscale("log")
    ax.set_xticks(ns)
    ax.set_xticklabels([str(n) for n in ns])
    ax.minorticks_off()
    ax.set_xlabel("N", labelpad=1)
    ax.set_ylabel("J per product", labelpad=1)
    ax.set_title("energy per product", loc="left", fontsize=7.6)
    grid(ax, "y")
    pairs = [("photonics.mesh", "memristive.crossbar", "mesh / crossbar"),
             ("photonics.mesh", "photonics.conversion-wall", "mesh / lossy product"),
             ("memristive.crossbar", "photonics.conversion-wall", "crossbar / lossy product")]
    for ax, (ea, eb, title) in zip(axes[1:], pairs):
        ps = sorted((p for p in O["pairs"] if p["a"] == ea and p["b"] == eb), key=lambda p: p["size"])
        xs = [p["size"] for p in ps]
        ax.fill_between(xs, [p["enclosure"][0] for p in ps], [p["enclosure"][1] for p in ps], color="#eee9f3", lw=0, zorder=1)
        ax.fill_between(xs, [p["ratio"][0] for p in ps], [p["ratio"][1] for p in ps], color="#cfc6e0", lw=0, zorder=2)
        ax.axhline(1, color="#555555", lw=0.6, zorder=3)
        ax.set_xscale("log", base=2)
        ax.set_yscale("log")
        ax.set_xticks(xs)
        ax.set_xticklabels([str(x) for x in xs])
        ax.minorticks_off()
        ax.set_ylim(0.02, 300)
        ax.set_xlabel("N", labelpad=1)
        ax.set_title(title, loc="left", fontsize=7.6)
        ax.tick_params(axis="y", labelsize=6.5)
    axes[1].set_ylabel("ratio of totals", labelpad=1)
    handles, labels = axes[0].get_legend_handles_labels()
    handles += [Patch(color="#cfc6e0", lw=0), Patch(color="#eee9f3", lw=0)]
    labels += ["ratio, figures declared alike as one", "ratio, every figure apart"]
    fig.legend(handles, labels, loc="lower center", ncol=3, frameon=False, fontsize=6.8, bbox_to_anchor=(0.5, -0.15),
               handlelength=1.6, columnspacing=1.2)
    fig.tight_layout(w_pad=0.6)
    save(fig, "onetask.pdf")


def fig_seeds():
    """Each reservoir's gain over its better baseline on twenty seeds (dots), its default seed ringed, and the line at 1."""
    rows = []
    for exp, task, k, bks in F["reservoirs"]:
        gs = []
        for x in F["seed_runs"][exp]:
            if "error" in x:
                continue
            v = x["values"]
            gs.append(min(v[b] for b in bks) / v[k])
        d = {v["id"]: v["value"] for v in next(r for r in A if r["experiment"] == exp)["values"]}
        rows.append((exp, task, gs, min(d[b] for b in bks) / d[k]))
    rows.sort(key=lambda t: sorted(t[2])[len(t[2]) // 2])
    fig, ax = plt.subplots(figsize=(6.3, 3.3))
    for i, (exp, task, gs, g0) in enumerate(rows):
        wins = sum(1 for g in gs if g > 1)
        ink = INKS[1] if wins > len(gs) / 2 else INKS[0]
        jit = [((j * 7919) % 11 - 5) * 0.035 for j in range(len(gs))]
        ax.scatter(gs, [i + d for d in jit], s=7, color=ink, alpha=0.75, linewidths=0, zorder=3)
        ax.plot(g0, i, marker="o", ms=6.5, mfc="none", mec="#222222", mew=0.7, ls="", zorder=4)
        ax.text(4.9, i, f"{wins} of {len(gs)}", ha="left", va="center", fontsize=6.6, color="#222222")
    ax.axvline(1, color="#555555", lw=0.6)
    ax.set_xscale("log")
    ax.set_xlim(0.28, 4.9)
    ax.set_yticks(range(len(rows)))
    ax.set_yticklabels([f"{e}  ·  {t}" for e, t, _, _ in rows], fontsize=6.4)
    ax.set_xticks([0.3, 0.5, 1, 2, 4])
    ax.set_xticklabels(["0.3", "0.5", "1", "2", "4"])
    ax.set_xlabel("gain $g$ on each seed (default seed ringed)")
    ax.text(4.9, len(rows) - 0.35, "seeds with $g > 1$", ha="left", va="bottom", fontsize=6.6, color=TEXT2)
    ax.set_ylim(-0.7, len(rows) - 0.1)
    grid(ax, "x")
    save(fig, "seeds.pdf")


# ---------------------------------------------------------------------------------------- the families' dynamics
FAMILY_WORDS = {"fluids": "fluids", "chemical": "chemical", "molecular": "molecular", "thermal": "thermal",
                "mechanical": "mechanical", "soft_matter": "soft matter", "photonics": "photonics",
                "spintronics": "spintronics", "memristive": "memristive", "probabilistic": "probabilistic",
                "analogue": "analogue electronics", "quantum": "quantum", "living": "living",
                "learning": "learning networks", "geophysical": "geophysical", "plasma": "plasma",
                "infrastructure": "infrastructure", "language": "language (provisional)"}


def _axis_words(label, unit):
    label, unit = (label or "").strip(), (unit or "").strip()
    return f"{label} ({unit})" if label and unit else (label or unit)


def fig_gallery():
    """Model trajectories split into readable panels with identical source data."""
    gallery = F["trajectories"]["gallery"]
    for panel, offset in enumerate(range(0, len(gallery), 6), 1):
        fig, axes = plt.subplots(2, 3, figsize=(6.6, 3.35), gridspec_kw={"hspace": .9, "wspace": .5})
        for ax, g in zip(axes.flat, gallery[offset:offset + 6]):
            s = g["series"]
            xs = s["x"]
            for k, (name, ys) in enumerate(zip(s["names"], s["ys"])):
                name = name.translate(str.maketrans({"₀": "$_0$", "₁": "$_1$", "₂": "$_2$", "₃": "$_3$"}))
                ink = INKS[(1, 0, 4)[k % 3]]
                if s["kind"] == "steps":
                    ax.step(xs, ys, where="post", color=ink, lw=0.6, label=name)
                else:
                    ax.plot(xs, ys, color=ink, lw=0.6 if s["kind"] != "points" else 0.45, label=name)
            if s.get("log_x"):
                ax.set_xscale("log")
            if s.get("log_y"):
                ax.set_yscale("log")
            ax.set_title(f"{FAMILY_WORDS[g['family']]}: {g['experiment'].split('.', 1)[1]}", loc="left", fontsize=6.8, pad=3)
            ax.set_xlabel(_axis_words(s["x_label"], s["x_unit"]), fontsize=5.8, labelpad=1)
            ax.set_ylabel(_axis_words(s["y_label"], s["y_unit"]), fontsize=5.8, labelpad=1)
            if g["family"] == "memristive":
                ax.xaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda value, _: f"{value * 1e4:g}"))
                ax.set_xlabel("current ($10^{-4}$ A)", fontsize=5.8, labelpad=1)
            ax.tick_params(labelsize=5.2, length=2, pad=1)
            if len(s["names"]) > 1:
                ax.legend(fontsize=4.9, frameon=False, loc="best", handlelength=1.2, borderaxespad=0.2, labelspacing=0.2)
        save(fig, f"gallery-{panel}.pdf")


def fig_claims():
    """The claims each family's simulators tested, by their verdict."""
    tally = defaultdict(lambda: defaultdict(int))
    for r in A:
        for c in r.get("claims") or []:
            tally[r["family"]][c["verdict"]] += 1
    fams = sorted(tally, key=lambda f: -sum(tally[f].values()))
    kinds = [("holds", INKS[1], "holding"), ("fails", INKS[0], "failing"), ("undecided", INKS[3], "undecided")]
    other = sorted({k for f in tally for k in tally[f]} - {k for k, *_ in kinds})
    assert not other, other
    fig, ax = plt.subplots(figsize=(6.3, 3.3))
    for i, f in enumerate(fams):
        left = 0
        for k, ink, word in kinds:
            w = tally[f][k]
            if w:
                ax.barh(i, w, left=left, color=ink, height=0.66, edgecolor="white", linewidth=0.8)
                if w >= 3:
                    ax.text(left + w / 2, i, str(w), ha="center", va="center", fontsize=6, color="white")
            left += w
    ax.set_yticks(range(len(fams)))
    ax.set_yticklabels([FAMILY_WORDS[f] for f in fams], fontsize=6.8)
    ax.invert_yaxis()
    ax.set_xlabel("claims tested")
    ax.legend(handles=[Patch(facecolor=ink, label=word) for _, ink, word in kinds], frameon=False, loc="lower right",
              fontsize=7)
    grid(ax, "x")
    save(fig, "claims.pdf")


def fig_dominant():
    """How often each stage is the largest of an account at its midpoints, family by family."""
    tally = defaultdict(lambda: defaultdict(int))
    for r in costed:
        d = r["account"].get("dominant")
        if d:
            tally[r["family"]][d] += 1
    fams = sorted(tally, key=lambda f: -sum(tally[f].values()))
    used = [st for st in STAGES if any(tally[f][st] for f in fams)]
    fig, ax = plt.subplots(figsize=(6.3, 3.9))
    peak = max(tally[f][st] for f in fams for st in used)
    for i, f in enumerate(fams):
        for j, st in enumerate(used):
            n = tally[f][st]
            if n:
                ax.add_patch(Rectangle((j - 0.42, i - 0.42), 0.84, 0.84, color=STAGE_INKS[st], alpha=0.25 + 0.75 * n / peak,
                                       lw=0))
                ax.text(j, i, str(n), ha="center", va="center", fontsize=6.4,
                        color="white" if n / peak > 0.45 else "#222222")
    ax.set_xlim(-0.6, len(used) - 0.4)
    ax.set_ylim(len(fams) - 0.5, -0.5)
    ax.set_xticks(range(len(used)))
    ax.set_xticklabels([STAGE_WORDS[st] for st in used], fontsize=6.8, rotation=30, ha="right")
    ax.set_yticks(range(len(fams)))
    ax.set_yticklabels([FAMILY_WORDS[f] for f in fams], fontsize=6.8)
    ax.tick_params(length=0)
    for sp in ax.spines.values():
        sp.set_visible(False)
    ax.set_xlabel("largest stage of the account at its midpoints")
    save(fig, "dominant.pdf")


def fig_pins():
    """Each undecided verdict's interval of the ratio, and what remains of it when the single figure that narrows it most is
    measured at its geometric midpoint; a ring marks the verdicts that some single measurement could decide."""
    rows = []
    for m in F["measurement"]:
        if m["verdict"] != "undecided":
            continue
        best = min(m["keys"], key=lambda k: math.log10(k["at_mid"]["ratio"][1] / k["at_mid"]["ratio"][0]))
        decidable = any(k["at_lo"]["verdict"] != "undecided" or k["at_hi"]["verdict"] != "undecided" for k in m["keys"])
        rows.append((m["experiment"], m["ratio"], best, decidable))
    rows.sort(key=lambda t: math.log10(t[1][1] / t[1][0]))
    all_rows = rows
    for panel, offset in enumerate(range(0, len(all_rows), 9), 1):
        rows = all_rows[offset:offset + 9]
        fig, ax = plt.subplots(figsize=(6.3, 3.0))
        for i, (e, r, best, dec) in enumerate(rows):
            ax.plot(r, [i, i], color="#d9d2e6", lw=6.5, solid_capstyle="butt", zorder=1)
            b = best["at_mid"]["ratio"]
            ax.plot(b, [i, i], color=INKS[4], lw=2.6, solid_capstyle="butt", zorder=2)
            ax.text(r[1] * 1.6, i, best["key"].replace("_", " ") + (" (baseline)" if best["side"] == "baseline" else ""),
                    va="center", ha="left", fontsize=5.8, color=TEXT2)
            if dec:
                ax.plot(math.sqrt(r[0] * r[1]), i, marker="o", ms=5, mfc="none", mec="#222222", mew=0.7, zorder=3)
        ax.axvline(1, color="#555555", lw=0.6)
        ax.set_xscale("log")
        ax.set_yticks(range(len(rows)))
        ax.set_yticklabels([e for e, *_ in rows], fontsize=6.2)
        lo = min(t[1][0] for t in rows)
        hi = max(t[1][1] for t in rows)
        ax.set_xlim(lo / 3, hi * 3e3)
        ax.set_xlabel("ratio of the baseline's energy to the substrate's at the wall plug")
        handles = [Patch(facecolor="#d9d2e6", label="as declared"),
                   Patch(facecolor=INKS[4], label="the most narrowing figure measured at its midpoint"),
                   plt.Line2D([], [], marker="o", ls="", mfc="none", mec="#222222", label="decidable by one measurement")]
        ax.legend(handles=handles, frameon=False, loc="upper center", bbox_to_anchor=(0.45, -0.75 / (0.26 * len(rows) + 0.9) - 0.04),
                  ncol=3, fontsize=6.4)
        grid(ax, "x")
        save(fig, f"pins-{panel}.pdf")

def fig_orders():
    """Each side's energy per verified result at the wall plug as the problem grows: the substrate's band and the
    baseline's, on logarithmic axes."""
    exps = list(F["sizes"])
    fig, axes = plt.subplots(2, 5, figsize=(6.6, 3.7), sharey=False)
    for ax, e in zip(axes.flat, exps):
        rows = F["sizes"][e]["rows"]
        xs = [r["size"] for r in rows]
        for key, ink, word in (("total", INKS[4], "substrate"), ("baseline_total", INKS[3], "baseline")):
            ax.fill_between(xs, [r[key][0] for r in rows], [r[key][1] for r in rows], color=ink, alpha=0.28, lw=0)
            ax.plot(xs, [math.sqrt(r[key][0] * r[key][1]) for r in rows], color=ink, lw=0.8)
        ax.set_xscale("log", base=2)
        ax.set_yscale("log")
        title, word = SIZE_TITLES[e]
        ax.set_title(title, loc="left", fontsize=7.2)
        ax.set_xlabel(word, fontsize=7, labelpad=1)
        ticks = TICKS.get(e, xs if len(xs) <= 6 else xs[::2])
        ax.set_xticks(ticks)
        ax.set_xticklabels([str(x) for x in ticks], fontsize=6)
        ax.tick_params(axis="y", labelsize=6)
        ax.minorticks_off()
        if e == "photonics.conversion-wall":
            ax.set_ylim(1e-14, 1e-6)
            ax.text(0.97, 0.97, "substrate at 4096:\nabove $10^{30}$ J", transform=ax.transAxes, ha="right", va="top",
                    fontsize=5.6, color=TEXT2)
        grid(ax, "y")
    axes[0, 0].set_ylabel("J per verified result", fontsize=7)
    axes[1, 0].set_ylabel("J per verified result", fontsize=7)
    handles = [Patch(facecolor=INKS[4], alpha=0.5, label="substrate, wall plug"),
               Patch(facecolor=INKS[3], alpha=0.5, label="matched baseline, wall plug")]
    fig.legend(handles=handles, loc="lower center", ncol=2, frameon=False, bbox_to_anchor=(0.5, -0.03))
    fig.tight_layout(rect=(0, 0.05, 1, 1), w_pad=0.6, h_pad=0.9)
    save(fig, "orders.pdf")


def _quantiles(vals):
    v = sorted(vals)
    return v[0], v[len(v) // 2] if len(v) % 2 else 0.5 * (v[len(v) // 2 - 1] + v[len(v) // 2]), v[-1]


def fig_errors():
    """The error of the realised product with each substrate's own errors switched on, over size (the median of ten seeds
    and their range), and the crossbar's ratio to the common digital product at each width of its converter, the least
    width that holds its error within 2^-6 ringed."""
    E = F["errors_on"]
    M = F["matched_accuracy"]["rows"]
    tol = 2 ** -6
    fig, axes = plt.subplots(2, 2, figsize=(6.5, 4.15), gridspec_kw={"wspace": 0.32, "hspace": 0.55})
    # (a) the mesh: sigma > 0, with the law c sigma sqrt(N)
    ax = axes[0, 0]
    sizes = E["mesh_sizes"]
    for k, lev in enumerate([x for x in E["mesh_sigmas"] if x > 0]):
        qs = [_quantiles([r["error"] for r in E["mesh"] if r["size"] == n and r["sigma"] == lev]) for n in sizes]
        ink = INKS[(4, 1, 2, 3, 0)[k]]
        ax.fill_between(sizes, [q[0] for q in qs], [q[2] for q in qs], color=ink, alpha=0.18, lw=0)
        ax.plot(sizes, [q[1] for q in qs], color=ink, lw=0.9, marker="o", ms=2.4, label=f"{lev:g}")
        ax.plot(sizes, [2.4 * lev * math.sqrt(n) for n in sizes], color=ink, lw=0.6, ls=":")
    ax.set_title("(a) mesh: phase and splitter error $\\sigma$ (rad)", loc="left", fontsize=7.2)
    ax.set_xlabel("modes $N$", fontsize=7, labelpad=1)
    ax.set_ylim(3e-3, 1.2)
    # (b) the crossbar: spread
    ax = axes[0, 1]
    xs = E["xb_sizes"]
    for k, lev in enumerate(E["xb_spreads"]):
        qs = [_quantiles([r["error"] for r in E["crossbar"] if r["size"] == n and r["spread"] == lev]) for n in xs]
        ink = INKS[(6, 4, 1, 2, 0)[k]]
        ax.fill_between(xs, [q[0] for q in qs], [q[2] for q in qs], color=ink, alpha=0.15, lw=0)
        ax.plot(xs, [q[1] for q in qs], color=ink, lw=0.9, marker="o", ms=2.4, label=f"{lev:g}")
    ax.set_title("(b) crossbar: spread $\\sigma$ of $\\ln G$, 8-bit converter", loc="left", fontsize=7.2)
    ax.set_xlabel("tile side $N$", fontsize=7, labelpad=1)
    # (c) the crossbar: converter bits, no spread
    ax = axes[1, 0]
    for k, b in enumerate(E["xb_bits"]):
        ax.plot(xs, [next(r["error"] for r in E["crossbar_bits"] if r["size"] == n and r["bits"] == b) for n in xs],
                color=INKS[(4, 1, 2, 3)[k]], lw=0.9, marker="o", ms=2.4, label=f"{b}")
    ax.set_title("(c) crossbar: converter bits, no spread", loc="left", fontsize=7.2)
    ax.set_xlabel("tile side $N$", fontsize=7, labelpad=1)
    for ax, title in ((axes[0, 0], "$\\sigma$"), (axes[0, 1], "$\\sigma$"), (axes[1, 0], "bits")):
        ax.axhline(tol, color="#555555", lw=0.5, ls="--")
        ax.text(ax.get_xlim()[0] * 1.05 if ax.get_xscale() == "log" else 4.2, tol * 1.12, "$2^{-6}$", fontsize=6, color=TEXT2)
        ax.set_xscale("log", base=2)
        ax.set_yscale("log")
        ticks = sizes if ax is axes[0, 0] else xs
        ax.set_xticks(ticks)
        ax.set_xticklabels([str(n) for n in ticks], fontsize=6.2)
        ax.minorticks_off()
        ax.tick_params(axis="y", labelsize=6.2)
        ax.set_ylabel("relative error of the product", fontsize=6.8)
        ax.legend(fontsize=5.8, frameon=False, loc="lower right", handlelength=1.3, labelspacing=0.2, title=title,
                  title_fontsize=6, ncol=2)
        grid(ax, "y")
    # (d) the ratio's interval at each width, the least width within the tolerance ringed
    ax = axes[1, 1]
    for k, b in enumerate(E["xb_bits"]):
        rows = sorted((r for r in M if r["bits"] == b), key=lambda r: r["size"])
        off = 1 + 0.06 * (k - 1.5)
        ax.vlines([r["size"] * off for r in rows], [r["ratio"][0] for r in rows], [r["ratio"][1] for r in rows],
                  color=INKS[(4, 1, 2, 3)[k]], lw=1.6, label=f"{b}")
        for r in rows:
            least = min((q["bits"] for q in M if q["size"] == r["size"] and q["error"] <= tol), default=None)
            if least == b:
                ax.plot(r["size"] * off, r["ratio"][0], marker="o", ms=5, mfc="none", mec="#222222", mew=0.8)
    ax.axhline(1, color="#555555", lw=0.6)
    ax.set_xscale("log", base=2)
    ax.set_yscale("log")
    ax.set_xticks(xs)
    ax.set_xticklabels([str(n) for n in xs], fontsize=6.2)
    ax.minorticks_off()
    ax.tick_params(axis="y", labelsize=6.2)
    ax.set_title("(d) crossbar against the digital product, wall plug", loc="left", fontsize=7.2)
    ax.set_xlabel("tile side $N$", fontsize=7, labelpad=1)
    ax.set_ylabel("ratio $R$ (baseline / substrate)", fontsize=6.8)
    ax.legend(fontsize=5.8, frameon=False, loc="lower right", handlelength=1.0, labelspacing=0.2, title="bits",
              title_fontsize=6, ncol=2)
    grid(ax, "y")
    save(fig, "errors.pdf")


def _gains(exp, runs):
    specs = [(task, k, bks) for e, task, k, bks in F["reservoirs"] if e == exp]
    out = {}
    for task, k, bks in specs:
        pts = defaultdict(list)
        for x in runs:
            if "error" in x:
                continue
            v = x["values"]
            if k in v and all(b in v for b in bks) and v[k] > 0:
                pts[x["level"]].append(min(v[b] for b in bks) / v[k])
        out[task] = pts
    return out


def _reservoir_panels(key, name, levels_word, categorical=False):
    D = F[key]
    exps = list(D)
    ncol = 4
    nrow = math.ceil(len(exps) / ncol)
    fig, axes = plt.subplots(nrow, ncol, figsize=(6.7, 1.85 * nrow + 0.4), gridspec_kw={"hspace": 0.8, "wspace": 0.45},
                             squeeze=False)
    for ax, e in zip(axes.flat, exps):
        levels = D[e]["levels"]
        pos = {lev: (i if categorical else lev) for i, lev in enumerate(levels)}
        for k, (task, pts) in enumerate(_gains(e, D[e]["runs"]).items()):
            ink = INKS[(1, 0, 4)[k % 3]]
            xs = [pos[lev] for lev in levels if pts.get(lev)]
            qs = [_quantiles(pts[lev]) for lev in levels if pts.get(lev)]
            if not xs:
                continue
            ax.fill_between(xs, [q[0] for q in qs], [q[2] for q in qs], color=ink, alpha=0.18, lw=0)
            ax.plot(xs, [q[1] for q in qs], color=ink, lw=0.9, marker="o", ms=2.2, label=task)
        ax.axhline(1, color="#555555", lw=0.6)
        ax.set_yscale("log")
        if categorical:
            ax.set_xticks(range(len(levels)))
            rot = 40 if levels_word == "noise" else 0
            ax.set_xticklabels(["exact" if (D[e]["key"] == "shots" and lev == 0) else f"{lev:g}" for lev in levels],
                               fontsize=5.4 if rot else 5.8, rotation=rot, ha="right" if rot else "center")
        else:
            ax.set_xscale("log")
            ax.set_xticks(levels)
            ax.set_xticklabels([f"{lev:g}" for lev in levels], fontsize=5.8)
            ax.minorticks_off()
        ax.tick_params(axis="y", labelsize=5.8)
        lo, hi = ax.get_ylim()
        lo, hi = min(lo, 0.9), max(hi, 1.1)
        ax.set_ylim(lo, hi)
        ticks = [t for t in (0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 1, 1.2, 1.5, 2) if lo <= t <= hi]
        if len(ticks) > 5:
            ticks = [t for t in ticks if t in (0.2, 0.3, 0.5, 0.7, 1, 1.5, 2)]
        ax.yaxis.set_major_locator(matplotlib.ticker.FixedLocator(ticks))
        ax.yaxis.set_minor_locator(matplotlib.ticker.NullLocator())
        ax.yaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:g}"))
        ax.set_title(e, loc="left", fontsize=6.4)
        ax.set_xlabel(D[e]["key"], fontsize=6.4, labelpad=1)
        ax.legend(fontsize=5.2, frameon=False, loc="best", handlelength=1.0, labelspacing=0.15)
        grid(ax, "y")
    for ax in list(axes.flat)[len(exps):]:
        ax.axis("off")
    for row in axes:
        row[0].set_ylabel("gain", fontsize=6.8)
    save(fig, name)


def fig_reservoir_sizes():
    """Each reservoir's gain over its better baseline as the reservoir grows (its declared sizes, evenly spaced): the median of
    five seeds and their range."""
    _reservoir_panels("reservoir_sizes", "reservoir-sizes.pdf", "size", categorical=True)


def fig_reservoir_noise():
    """Each reservoir's gain over its better baseline under its declared noise of observation (the quantum reservoir's
    finite shots, exact expectations at the left): the median of five seeds and their range."""
    _reservoir_panels("reservoir_noise", "reservoir-noise.pdf", "noise", categorical=True)


if __name__ == "__main__":
    fig_shares()
    fig_stages()
    fig_verdicts()
    fig_reservoirs()
    fig_utilisation()
    fig_floors()
    fig_systems()
    fig_ambient()
    fig_scenarios()
    fig_sizes()
    fig_seeds()
    fig_onetask()
    fig_gallery()
    fig_claims()
    fig_dominant()
    fig_pins()
    fig_orders()
    fig_errors()
    fig_reservoir_sizes()
    fig_reservoir_noise()
    print("figures:", ", ".join(sorted(p.name for p in OUT.glob("*.pdf"))))
