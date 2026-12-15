"""The record's figures, drawn from results/ and, for the first, from Kepler-10's own light.

    python3 figures.py            assets/gallery/planets-01 … 04
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE), str(HERE.parent / "style"), str(ROOT / "data")]

import run  # noqa: E402
from products.light_curves import decode  # noqa: E402
from search_style import HAIRLINE, INK, MUTED, ORCHID, PAPER, figure, plt, save, source, title  # noqa: E402

PLUM = "#8E3B78"
GREY = "#8A7D86"
read = lambda name: json.loads((HERE / "results" / name).read_text(encoding="utf-8"))   # noqa: E731


def fold(ax, signal: dict, name: str, hours: float | None = None) -> None:
    f = signal["folded"]
    x, y, e = np.array(f["hours"]), 1e6 * np.array(f["value"]), 1e6 * np.array(f["error"])
    ax.axhline(0, color=HAIRLINE, lw=0.8)
    ax.errorbar(x, y, e, fmt="o", ms=4.5, color=PLUM, ecolor=PLUM, elinewidth=0.9, mec=PAPER, mew=0.5)
    half = 12 * signal["duration"]
    ax.plot([x[0], -half, -half, half, half, x[-1]], [0, 0, -1e6 * signal["depth"], -1e6 * signal["depth"], 0, 0], color=INK, lw=1, alpha=0.55)
    ax.set_title(name, loc="left", fontsize=13)
    ax.text(0.98, 0.05, f"{1e6 * signal['depth']:.0f} ppm · {signal['events']:.0f} transits", transform=ax.transAxes, ha="right", fontsize=11, color=MUTED)
    ax.set_xlabel("hours from the middle")


def kepler_10() -> None:
    _, c = decode(Path(run.curve(11904151)).read_bytes())
    flat = run.ENGINE.ask("flat", timeout=3600, path=run.curve(11904151), last=60, threads=run.THREADS)
    s = read("long.json")["11904151"]
    fig = plt.figure(figsize=(16, 10), dpi=100)
    grid = fig.add_gridspec(3, 2, left=0.07, right=0.97, top=0.85, bottom=0.1, hspace=0.5, wspace=0.16, height_ratios=[1, 1, 1.35])
    ax = fig.add_subplot(grid[0, :])
    ok = c["quality"] == 0
    ax.plot(c["time"][ok], c["flux"][ok] / 1000, ",", color=INK, alpha=0.8)
    ax.set_title("What the telescope gave: the star on another detector each quarter", loc="left", fontsize=13)
    ax.set_ylabel("thousand electrons a second")
    ax = fig.add_subplot(grid[1, :])
    ax.plot(flat["time"], 1e6 * np.array(flat["value"]), ",", color=INK, alpha=0.6)
    ax.set_ylim(-750, 400)
    ax.set_title("Its slow course taken away: the larger planet's dips, one each 45 days, can be seen", loc="left", fontsize=13)
    ax.set_ylabel("parts in a million")
    ax.set_xlabel("days from 1 January 2009")
    b, d = sorted(s["signals"], key=lambda q: q["period"])
    first = fig.add_subplot(grid[2, 0])
    fold(first, b, f"Every {b['period']:.4f} days: {b['radius']:.1f} Earth radii")
    first.set_ylabel("parts in a million")
    fold(fig.add_subplot(grid[2, 1]), d, f"Every {d['period']:.3f} days: {d['radius']:.1f} Earth radii")
    title(fig, "Two Planets in the Light of Kepler-10", "Four years of one star's brightness, searched at 160,000 periods without being told where to look")
    source(fig, "NASA Kepler mission, long cadence (MAST). Bars: one standard error of white noise. Radii with the catalogue's radius for the star, 1.06 of the Sun's.")
    save(fig, "planets-01-kepler-10")


def far() -> None:
    r = read("long.json")
    names = {5.7149: "Kepler-62 b", 12.4417: "Kepler-62 c", 18.1641: "Kepler-62 d", 122.3874: "Kepler-62 e", 267.291: "Kepler-62 f", 384.843: "Kepler-452 b"}
    panels = sorted(((q, next((n for p, n in names.items() if abs(q["period"] / p - 1) < 1e-3), None)) for k in ("9002278", "8311864") for q in r[k]["signals"]), key=lambda a: a[0]["period"])
    panels = [p for p in panels if p[1]]
    fig, axes = figure(2, 3)
    fig.subplots_adjust(left=0.07, right=0.97, top=0.84, bottom=0.11, hspace=0.42, wspace=0.2)
    for ax, (q, name) in zip(axes.flat, panels):
        fold(ax, q, f"{name}: {q['period']:.2f} days")
        low = -1e6 * q["depth"]
        ax.set_ylim(1.75 * low, -0.85 * low)
    for ax in axes[:, 0]:
        ax.set_ylabel("parts in a million")
    for ax in axes.flat[len(panels):]:
        ax.axis("off")
    title(fig, "Six Planets Found Blind, Out to a Year and More", "Each dip folded on its own period; each panel on a scale of its own")
    source(fig, "NASA Kepler mission, long cadence (MAST). Kepler-62 searched to 300 days, Kepler-452 to 400. These stars were used while the method was made.")
    save(fig, "planets-02-far")


def trial() -> None:
    r = read("first.json")["stars"]
    heads = {"planets": "Stars with planets", "pairs": "Pairs of stars eclipsing each other", "beside": "A pair eclipsing beside the star", "empty": "Stars with nothing known"}
    rows = [(name, s, r[str(s["kic"])]) for name, g in run.TARGETS["classes"].items() for s in g["stars"] if str(s["kic"]) in r]
    fig, ax = figure()
    fig.subplots_adjust(left=0.24, right=0.97, top=0.85, bottom=0.11)
    y, ticks, labels, seen = 0.0, [], [], None
    for name, s, q in rows:
        if name != seen:
            y += 1.6 if seen else 0
            ax.text(-0.005, y - 1.0, heads[name], transform=ax.get_yaxis_transform(), ha="right", fontsize=13, color=INK)
            seen = name
        ticks.append(y)
        labels.append(f"KIC {s['kic']}")
        ax.plot([5, max([q["threshold"]] + [g["strength"] for g in q["signals"]])], [y, y], color=HAIRLINE, lw=0.7, zorder=1)
        ax.plot([q["threshold"]] * 2, [y - 0.36, y + 0.36], color=MUTED, lw=1.2, zorder=2)
        if not q["signals"]:
            ax.plot(q["next"]["strength"], y, marker="|", ms=7, color=MUTED, zorder=2)
        for g in q["signals"]:
            passed = g["disposition"] == "candidate"
            ax.plot(g["strength"], y, "o", ms=9 if passed else 7, mfc=PLUM if passed else PAPER, mec=PLUM if passed else GREY, mew=1.3, zorder=3)
            if passed and not g["known"]:
                ax.annotate("wrongly: the star swings", (g["strength"], y), xytext=(9, 0), textcoords="offset points", va="center", fontsize=10.5, color=INK, bbox=dict(fc=PAPER, ec="none", pad=1.5), zorder=4)
        for k in s["objects"]:
            if run.TARGETS["range_days"][0] <= k["period"] <= run.LAST and not any(g["known"] and g["known"][0] == k["name"] for g in q["signals"]):
                ax.annotate(f"{k['period']:.2f} d missed", (max([q["threshold"]] + [g["strength"] for g in q["signals"]]), y), xytext=(10, 0), textcoords="offset points", va="center", fontsize=10.5, color=INK)
        y += 1
    ax.set_yticks(ticks, labels, fontsize=10)
    ax.set_ylim(y, -2)
    ax.set_xscale("log")
    ax.set_xlim(5, None)
    ax.set_xticks([7, 10, 30, 100, 300, 1000, 3000, 10000, 30000], ["7", "10", "30", "100", "300", "1,000", "3,000", "10,000", "30,000"])
    ax.minorticks_off()
    ax.grid(axis="y", visible=False)
    ax.set_xlabel("strength of the dip, S*")
    handles = [plt.Line2D([], [], marker="o", ls="", ms=9, mfc=PLUM, mec=PLUM, label="passes as a planet's"), plt.Line2D([], [], marker="o", ls="", ms=7, mfc=PAPER, mec=GREY, mew=1.3, label="refused"),
               plt.Line2D([], [], marker="|", ls="", ms=12, color=MUTED, mew=1.2, label="the star's threshold"), plt.Line2D([], [], marker="|", ls="", ms=6, color=MUTED, label="the strongest of its noise")]
    ax.legend(handles=handles, loc="lower right", fontsize=12)
    title(fig, "Thirty-Five Stars the Search Had Not Seen", "Every dip found at periods of half a day to sixty, and whether it could be a planet's")
    source(fig, "NASA Kepler mission (MAST); classes from the NASA Exoplanet Archive. The stars were chosen by a rule, after the method was fixed.")
    save(fig, "planets-03-trial")


def missed() -> None:
    r = read("complete.json")["11904151"]
    P, R = run.PERIODS, run.RADII
    share = np.full((len(R) - 1, len(P) - 1), np.nan)
    text = {}
    for c in r["cells"]:
        i, j = R.index(c["radius"][0]), P.index(c["period"][0])
        share[i, j] = c["found"] / c["tried"]
        text[i, j] = c
    fig, ax = figure()
    fig.subplots_adjust(left=0.09, right=0.8, top=0.84, bottom=0.13)
    ax.pcolormesh(np.arange(len(P)), np.arange(len(R)), share, cmap=ORCHID, vmin=0, vmax=1, edgecolors=PAPER, linewidth=3)
    for (i, j), c in text.items():
        ink = PAPER if share[i, j] > 0.6 else INK
        ax.text(j + 0.5, i + 0.56, f"{100 * share[i, j]:.0f}%", ha="center", va="center", fontsize=17, color=ink)
        ax.text(j + 0.5, i + 0.26, f"{100 * c['found_interval'][0]:.0f} to {100 * c['found_interval'][1]:.0f}", ha="center", va="center", fontsize=11, color=ink)
    ax.set_xticks(range(len(P)), [f"{p:g}" for p in P])
    ax.set_yticks(range(len(R)), [f"{q:g}" for q in R])
    ax.grid(False)
    ax.set_xlabel("period, days")
    ax.set_ylabel("the planet's radius, in the Earth's")
    bar = fig.colorbar(plt.cm.ScalarMappable(cmap=ORCHID, norm=plt.Normalize(0, 100)), cax=fig.add_axes([0.84, 0.13, 0.018, 0.71]))
    bar.set_label("share found, per cent")
    bar.outline.set_visible(False)
    title(fig, "What the Search Would Miss on Kepler-10", f"{r['cells'][0]['tried']} artificial planets in each cell, put into the star's own light and looked for")
    source(fig, "Planets that cross the disc, at any phase and any height across it, 0 to 1. Small figures: Wilson's 95% interval. The two real planets are set aside.")
    save(fig, "planets-04-missed")


if __name__ == "__main__":
    for part in sys.argv[1:] or ("kepler_10", "far", "trial", "missed"):
        globals()[part]()
