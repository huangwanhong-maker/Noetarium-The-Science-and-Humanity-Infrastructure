"""Figures of the regimes of norm formation (regimes.json, written by regimes.cpp), in the house style of the gallery.

    python research/experiments/2026-12-04-norms-as-constraints/figures.py

writes assets/gallery/norms-01-regimes.jpg and norms-02-stochastic-stability.jpg.
"""

from __future__ import annotations

import json
import math
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[0] / "style"))
from search_style import HAIRLINE, INK, MUTED, PANEL, figure, save, source, title  # noqa: E402

ACT0 = "#8E3B78"      # the first act's share of the memory
CARRIER = {0: "#CA8DBE", 1: "#7FA37A"}  # the carrier in force: the first act (orchid), the second (sage)
ENFORCED = "#E7B9A1"  # enforcement on


SHORT = {
    "custom": "tacit equilibrium, unanswered",
    "tacit norm": "tacit equilibrium, answered",
    "written and followed": "bottom-up crystallisation",
    "dead letter": "dead-letter directive",
    "captured": "top-down directive capture",
    "zombie": "retentive (zombie) norm",
    "internalised": "back-action, the carrier held",
    "interpretive capture": "a corpus-anchored interpreter",
    "attuned rewriting": "an interpreter attuned to conduct",
    "contested": "antagonistic coupling",
}


def regimes_figure(data: dict) -> pathlib.Path:
    regimes = data["regimes"]
    fig, axes = figure(2, 5, sharey=True)
    fig.subplots_adjust(left=0.055, right=0.985, top=0.775, bottom=0.12, wspace=0.12, hspace=0.72)
    for ax, r in zip(axes.flat, regimes):
        tr = r["trace"]
        t = [p[0] for p in tr]
        share = [p[1] for p in tr]
        for i in range(len(tr) - 1):  # enforcement as a wash beneath
            if tr[i][3]:
                ax.axvspan(tr[i][0], tr[i + 1][0], color=ENFORCED, alpha=0.35, lw=0)
        for i in range(len(tr) - 1):  # the carrier in force as a strip above the curve
            c = tr[i][2]
            if c >= 0:
                ax.axvspan(tr[i][0], tr[i + 1][0], ymin=1.03, ymax=1.10, color=CARRIER[c], lw=0, clip_on=False)
        ax.plot(t, share, color=ACT0, lw=1.3)
        ax.set_ylim(-0.03, 1.03)
        ax.set_xlim(0, t[-1])
        ax.set_title(r["name"], fontsize=15, color=INK, pad=46)
        marks = ", ".join(r["profiles"][0]["marks"]) if r["profiles"] else ""
        ax.text(0.5, 1.125, "marked: " + marks, transform=ax.transAxes, fontsize=9.5 if len(marks) < 36 else 8.4, color=MUTED, ha="center")
        ax.set_xlabel(SHORT.get(r["name"], ""), fontsize=10.5, color=INK, labelpad=6)
        ax.tick_params(labelsize=9)
    for ax in axes[:, 0]:
        ax.set_ylabel("share of the first act in the memory", fontsize=11)
    title(fig, "Ten regimes of a norm, each produced by the model and named by the record alone",
          "The curve is what agents do; the strip, the carrier in force (orchid the first act, sage the second); the wash, enforcement.\n"
          "Beneath each panel, the regime of the three-register formalism it stands for.")
    source(fig, "nomos::norms::formation (decision 0021): 20 agents reading 3 of the last 10 acts; marks by the profile (levels.hpp) of each run's record.\n"
                "The custom and the tacit norm do the same: only the answers to a breach tell them apart. research/experiments/2026-12-04-norms-as-constraints/regimes.cpp")
    return save(fig, "norms-01-regimes")


def exact_figure(data: dict) -> pathlib.Path:
    pts = data["exact"]["points"]
    res = data["exact"]["resistances"]
    fig, ax = figure()
    fig.subplots_adjust(left=0.08, right=0.95, top=0.82, bottom=0.12)
    eps = [p[0] for p in pts]
    plain = [math.log10(p[1] / p[2]) for p in pts]
    valued = [math.log10(p[3] / p[4]) for p in pts]
    ax.plot(eps, plain, marker="o", color="#4E8F8B", label="no carrier: hare is stochastically stable")
    ax.plot(eps, valued, marker="o", color="#8E3B78", label="a carrier of stag valued at 2: stag is")
    # the slopes the resistances predict, through the smallest ε
    e0 = eps[-1]
    for ys, slope, col in ((plain, res["hare to stag"] - res["stag to hare"], "#4E8F8B"),
                           (valued, res["hare to stag, carrier valued"] - res["stag to hare, carrier valued"], "#8E3B78")):
        y0 = ys[-1]
        xs = [e0, eps[0]]
        ax.plot(xs, [y0 + slope * (math.log10(x) - math.log10(e0)) for x in xs], ls=":", color=col, lw=1.2)
    ax.set_xscale("log")
    ax.axhline(0, color=HAIRLINE, lw=1)
    ax.set_xlabel("error rate ε")
    ax.set_ylabel("log₁₀ π(all stag) / π(all hare)")
    ax.invert_xaxis()
    ax.legend(loc="center left")
    ax.text(0.98, 0.42, f"resistances: stag→hare {res['stag to hare']}, hare→stag {res['hare to stag']}; "
                        f"with the carrier valued, {res['stag to hare, carrier valued']} and {res['hare to stag, carrier valued']}. "
                        "Dotted: the slope their difference predicts.",
            transform=ax.transAxes, ha="right", fontsize=11, color=MUTED)
    ax.set_facecolor(PANEL)
    title(fig, "Which convention a population keeps, and how a valued carrier moves it",
          "The stag hunt read three at a time from a memory of eight: the exact stationary law of the chain (GTH), as the error falls.")
    source(fig, "nomos::norms::formation::chain and resistance (decision 0021); Young (1993), Kandori, Mailath and Rob (1993). "
                "research/experiments/2026-12-04-norms-as-constraints/regimes.cpp")
    return save(fig, "norms-02-stochastic-stability")


def main() -> None:
    path = HERE / "regimes.json"
    data = json.loads(path.read_text(encoding="utf-8"))
    for p in (regimes_figure(data), exact_figure(data)):
        print(p)


if __name__ == "__main__":
    main()
