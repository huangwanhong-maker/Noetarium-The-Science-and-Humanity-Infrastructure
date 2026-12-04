"""Figures of the scrutiny of an invented act (scrutiny.json, written by run.py), in the house style of the gallery.

    python research/experiments/2026-12-04-scrutiny-of-a-law/figures.py

writes assets/gallery/scrutiny-01-standings.jpg, scrutiny-02-orders.jpg, scrutiny-03-spaces.jpg and scrutiny-04-enforcement.jpg, and
prints how far the engine's sweep agrees with an independent integration of the closed variant's two unlawful conducts.

THE ACT IS INVENTED: nothing drawn here describes a real law or its effects.
"""

from __future__ import annotations

import json
import math
import pathlib
import sys

import numpy as np

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[0] / "style"))
from search_style import CYCLE, HAIRLINE, INK, MUTED, PANEL, PAPER, figure, save, source, title  # noqa: E402

STANDING = {"clear": "#7FA37A", "arguable": "#D49A3A", "untenable": "#D9738B", "": "#B9AEB5"}
WORD = {"clear": "clear", "arguable": "arguable", "untenable": "untenable", "": "no threshold"}
FRONTIER = "#8E3B78"
NOTICE = "THE ACT IS INVENTED: stylised after public debate, no jurisdiction's statute, every number declared."


def load() -> dict:
    return json.loads((HERE / "scrutiny.json").read_text(encoding="utf-8"))


def variant_colours(variants: list[str]) -> dict:
    palette = ["#9A9097", "#6C8EBF", "#4E8F8B", "#C98B6B", "#D49A3A", "#8E3B78", "#7FA37A"]
    return {v: palette[i % len(palette)] for i, v in enumerate(variants)}


# 1. The standings: every variant under every criterion, its envelope in its own space's notation, its standing, pivots and history.
SHORT = {"tipped": "T", "restaurants": "R", "others": "O"}


def short(text: str) -> str:
    """Kinds by their initials (T tipped staff, R restaurants, O other employers), and no negative zero."""
    import re
    for k, v in SHORT.items():
        text = re.sub(rf"\b{k}\b", v, text)
    return re.sub(r"-0(?=[;)])", "0", text)


def standings_figure(data: dict) -> pathlib.Path:
    rep = data["example"]["report"]
    variants = [v["id"] for v in rep["variants"]]
    criteria = rep["criteria"]
    by = {(s["variant"], s["criterion"]): s for s in rep["summaries"]}
    fig, ax = figure()
    fig.subplots_adjust(left=0.04, right=0.985, top=0.83, bottom=0.085)
    ax.set_axis_off()
    ncol, nrow = len(variants), len(criteria)
    x0, w = 0.16, (1 - 0.16) / ncol
    h = 0.87 / nrow
    for j, v in enumerate(variants):
        on = v in rep["frontier"]
        ax.text(x0 + (j + 0.5) * w, 0.995, v, ha="center", va="top", fontsize=13, color=FRONTIER if on else INK, transform=ax.transAxes,
                weight="bold" if on else "normal")
        if on:
            ax.text(x0 + (j + 0.5) * w, 0.955, "on the frontier", ha="center", va="top", fontsize=9.5, color=FRONTIER, transform=ax.transAxes)
    for i, c in enumerate(criteria):
        y = 0.915 - (i + 1) * h
        ax.text(0.0, y + h * 0.74, c["id"], fontsize=13.5, color=INK, transform=ax.transAxes, va="center")
        space = short(c["space"])
        space = space if len(space) < 40 else space[:38] + "…"
        ax.text(0.0, y + h * 0.50, space, fontsize=8.6, color=MUTED, transform=ax.transAxes, va="center")
        better = ("greater" if c["better"] == "greater" else "lesser") + " is better" + ("" if c["compared"] else "; not compared")
        ax.text(0.0, y + h * 0.28, better, fontsize=8.6, color=MUTED, transform=ax.transAxes, va="center")
        for j, v in enumerate(variants):
            s = by[(v, c["id"])]
            xl = x0 + j * w
            ax.add_patch(matplotlib_rect(xl + 0.004, y + 0.006, w - 0.008, h - 0.012, PANEL, ax))
            ax.add_patch(matplotlib_rect(xl + 0.004, y + 0.006, 0.006, h - 0.012, STANDING[s["standing"]], ax))
            env = s["envelope"]
            vals = [short(x["text"]) for x in env["values"]]
            if env["kind"] == "interval" and len(vals) > 1 and env.get("meet") and env.get("join"):
                shown = [f"{short(env['meet']['text'])} to {short(env['join']['text'])}", f"{len(vals)} values, in order"]
            else:
                shown = vals if len(vals) <= 2 else vals[:1] + [f"and {len(vals) - 1} more"]
            for k, t in enumerate(shown):
                t = t if len(t) <= 24 else t[:22] + "…"
                ax.text(xl + 0.016, y + h - 0.018 - k * 0.0205, t, fontsize=8.6, color=INK if not (t.startswith("and ") or t.endswith("in order")) else MUTED,
                        transform=ax.transAxes, va="top", family="monospace")
            tone = STANDING[s["standing"]] if s["standing"] else MUTED
            ax.text(xl + 0.016, y + 0.035, WORD[s["standing"]], fontsize=9, color=tone, transform=ax.transAxes, va="bottom")
            turns = list(s["pivots"]) + (["history"] if s["turns_on_history"] else [])
            if turns:
                ax.text(xl + 0.016, y + 0.013, "turns on " + ", ".join(turns), fontsize=7.6, color=MUTED, transform=ax.transAxes, va="bottom")
    title(fig, "Seven variants of an invented act under seven criteria, each in the space its declarer chose",
          "Each cell is the envelope of the values over every admissible reading and every regime conduct settles to, in its space's own notation\n"
          "(T tipped staff, R restaurants, O other employers); the bar and the word give the standing against the declared threshold, and what it turns on.")
    source(fig, "legislation::scrutiny (ADR 0211, proposed) on hermeneia::evaluation and nomos::games::populations; readings declared, conduct by logit revision "
                "from two histories and 64 draws.\n" + NOTICE + "  research/experiments/2026-12-04-scrutiny-of-a-law")
    return save(fig, "scrutiny-01-standings")


def matplotlib_rect(x, y, w, h, colour, ax):
    from matplotlib.patches import Rectangle
    return Rectangle((x, y), w, h, transform=ax.transAxes, facecolor=colour, edgecolor="none")


# 2. The orders: the covering relation among the variants, under the declared set orders and with the equity criterion judged by its worst.
def levels(nodes: list[str], covers: list[list[str]]) -> dict:
    up = {n: [] for n in nodes}
    for a, b in covers:
        up[a].append(b)
    lvl = {n: 0 for n in nodes}
    for _ in nodes:
        for a in nodes:
            for b in up[a]:
                lvl[b] = max(lvl[b], lvl[a] + 1)
    return lvl


def hasse(ax, nodes, covers, frontier, heading, words, colours):
    lvl = levels(nodes, covers)
    rows = {}
    for n in nodes:
        rows.setdefault(lvl[n], []).append(n)
    pos = {}
    for l, ns in rows.items():
        for k, n in enumerate(ns):
            pos[n] = ((k + 1) / (len(ns) + 1), 0.12 + 0.72 * l / max(1, max(rows)))
    for a, b in covers:
        (xa, ya), (xb, yb) = pos[a], pos[b]
        ax.annotate("", xy=(xb, yb - 0.035), xytext=(xa, ya + 0.035), arrowprops=dict(arrowstyle="-|>", color=MUTED, lw=1.1, shrinkA=0, shrinkB=0))
    for n, (x, y) in pos.items():
        on = n in frontier
        ax.scatter([x], [y], s=520 if on else 300, color=FRONTIER if on else colours[n], zorder=3, edgecolor=PAPER, linewidth=2)
        ax.text(x, y - 0.065, n, ha="center", va="top", fontsize=12.5, color=FRONTIER if on else INK)
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.set_axis_off()
    ax.set_title(heading, fontsize=15, color=INK, loc="left")
    ax.text(0.0, 0.985, words, transform=ax.transAxes, fontsize=10.5, color=MUTED, va="top")


def orders_figure(data: dict) -> pathlib.Path:
    rep = data["example"]["report"]
    variants = [v["id"] for v in rep["variants"]]
    colours = variant_colours(variants)
    worst = next(v for v in data["variations"] if v["name"] == "alike by its worst")
    fig, axes = figure(1, 2)
    fig.subplots_adjust(left=0.05, right=0.97, top=0.78, bottom=0.2, wspace=0.12)
    hasse(axes[0], variants, rep["covers"], rep["frontier"], "Sets of outcomes judged at both ends (Egli–Milner)",
          f"frontier: {len(rep['frontier'])} variants; {len(rep['covers'])} covers", colours)
    hasse(axes[1], variants, worst["covers"], worst["frontier"], "Like treatment judged by its worst outcome (Smyth)",
          f"frontier: {len(worst['frontier'])} variants; {len(worst['covers'])} covers", colours)
    pair = next(p for p in rep["pairs"] if {p["a"], p["b"]} == {"closed, heavier", "credit"})
    a, b = pair["a"], pair["b"]
    fig.text(0.05, 0.12, f"Never summed: \u201c{a}\u201d and \u201c{b}\u201d are incomparable, the first better by {' and '.join(pair['a_better'])}, "
                         f"the second by {' and '.join(pair['b_better'])}.", fontsize=12.5, color=INK)
    fig.text(0.05, 0.085, "An arrow runs from a variant to one that is at least as good under every compared criterion and better under one, "
                          "by the order each criterion's space licenses; the frontier is what nothing beats.", fontsize=11, color=MUTED)
    title(fig, "Which variant improves on which: a preorder, not a ranking",
          "The same seven variants and the same values; only the order by which a set of outcomes is compared, declared for one criterion, differs.")
    source(fig, "hermeneia::evaluation: compare_sets under the order each criterion declares (best, worst, both, every); the relation is the conjunction over "
                "the compared criteria of the top tier.\n" + NOTICE + "  research/experiments/2026-12-04-scrutiny-of-a-law")
    return save(fig, "scrutiny-02-orders")


# 3. Spaces that are not metric: the partition lattice of like treatment, the subsets reached, the ladder of breach.
def lattice_panel(ax, heading, words, nodes, pos, edges, reached, colours, variants, threshold=None, better_up=True):
    for a, b in edges:
        (xa, ya), (xb, yb) = pos[a], pos[b]
        ax.plot([xa, xb], [ya, yb], color=HAIRLINE, lw=1.6, zorder=1)
    for n in nodes:
        x, y = pos[n]
        ring = n == threshold
        ax.scatter([x], [y], s=1500, color=PANEL, edgecolor=FRONTIER if ring else HAIRLINE, linewidth=2.2 if ring else 1.0, zorder=2)
        ax.text(x, y + 0.075, n, ha="center", va="bottom", fontsize=12, color=INK, family="monospace")
        hits = [v for v in variants if n in reached[v]]
        for k, v in enumerate(hits):
            dx = (k - (len(hits) - 1) / 2) * 0.028
            ax.scatter([x + dx], [y], s=70, color=colours[v], zorder=3, edgecolor=PAPER, linewidth=0.8)
    ax.set_xlim(-0.05, 1.05)
    ax.set_ylim(-0.08, 1.36)
    ax.set_axis_off()
    ax.set_title(heading, fontsize=14.5, color=INK, loc="left")
    ax.text(0.0, 0.995, words, transform=ax.transAxes, fontsize=10.5, color=MUTED, va="top")


def spaces_figure(data: dict) -> pathlib.Path:
    rep = data["example"]["report"]
    variants = [v["id"] for v in rep["variants"]]
    colours = variant_colours(variants)
    by = {(s["variant"], s["criterion"]): s for s in rep["summaries"]}

    def reached(crit):
        return {v: {x["text"] for x in by[(v, crit)]["envelope"]["values"]} for v in variants}

    fig, axes = figure(1, 3)
    fig.subplots_adjust(left=0.03, right=0.985, top=0.78, bottom=0.2, wspace=0.08)
    # The partition lattice Π3 under refinement: the finest at the bottom, the coarsest (all treated alike) at the top.
    P = ["{tipped | restaurants | others}", "{tipped restaurants | others}", "{tipped others | restaurants}", "{tipped | restaurants others}",
         "{tipped restaurants others}"]
    shortened = lambda reached_: {v: {short(x) for x in xs} for v, xs in reached_.items()}
    pos = {P[0]: (0.5, 0.0), P[1]: (0.12, 0.45), P[2]: (0.5, 0.45), P[3]: (0.88, 0.45), P[4]: (0.5, 0.9)}
    edges = [(P[0], P[1]), (P[0], P[2]), (P[0], P[3]), (P[1], P[4]), (P[2], P[4]), (P[3], P[4])]
    lattice_panel(axes[0], "Like treatment: partitions", "kinds treated alike, met with kinds alike (L ∧ T);\ncoarser is better; no distance, sum or mean;\n"
                  "the ring is the analyst's threshold", [short(x) for x in P], {short(k): v for k, v in pos.items()},
                  [(short(a), short(b)) for a, b in edges], shortened(reached("alike")), colours, variants, short(P[4]))
    # The subsets of the kinds the act does not intend, under inclusion.
    S = ["{}", "{restaurants}", "{others}", "{restaurants, others}"]
    pos = {S[3]: (0.5, 0.0), S[1]: (0.15, 0.45), S[2]: (0.85, 0.45), S[0]: (0.5, 0.9)}
    edges = [(S[0], S[1]), (S[0], S[2]), (S[1], S[3]), (S[2], S[3])]
    lattice_panel(axes[1], "Kinds reached but not intended: subsets", "relief reaching kinds the act does not intend;\nfewer is better, drawn above; {R} and {O}\n"
                  "incomparable; the ring is the sponsors' threshold", [short(x) for x in S], {short(k): v for k, v in pos.items()},
                  [(short(a), short(b)) for a, b in edges], shortened(reached("unintended")), colours, variants, short(S[0]))
    # The ladder of breach.
    B = ["widespread", "some", "none"]
    pos = {B[0]: (0.5, 0.0), B[1]: (0.5, 0.45), B[2]: (0.5, 0.9)}
    lattice_panel(axes[2], "Breach: a ladder of levels", "the share of conduct the act forbids, cut at\n0.05 and 0.3; an order and nothing more;\n"
                  "the ring is the agency's threshold", B, pos, [(B[0], B[1]), (B[1], B[2])],
                  reached("breach"), colours, variants, B[1])
    handles = [axes[0].scatter([], [], s=70, color=colours[v], label=v) for v in variants]
    fig.legend(handles=handles, loc="lower center", ncol=7, bbox_to_anchor=(0.5, 0.1), fontsize=11.5, handletextpad=0.3, columnspacing=1.4)
    title(fig, "Results that live in spaces without distance",
          "Each dot is a value a variant reaches under some admissible reading and regime (T tipped staff, R restaurants, O other employers);\n"
          "a variant's outcomes are a set, compared as its criterion declares.")
    source(fig, "hermeneia::evaluation's spaces, each with the theories it establishes on its own elements (a lattice of partitions, a Boolean algebra of subsets, "
                "a chain); nothing is projected into the reals.\n" + NOTICE + "  research/experiments/2026-12-04-scrutiny-of-a-law")
    return save(fig, "scrutiny-03-spaces")


# 4. The enforcement sweep against an independent integration of the two unlawful conducts.
ETA, FLOOR = 0.05, 0.05


def integrate(c, s, x0, horizon=300.0, dt=0.05):
    """The closed variant's restaurants (service charge) and others (pay as tips) under logit revision, rates 1, η = 0.05, written
    afresh from the example's declarations: Δ_r = 0.2 + 0.5 x_r − s d, Δ_o = 0.6 − s d, d = min(1, max(floor, c / (0.5 x_r + 2 x_o)))."""
    c = np.asarray(c, dtype=float)
    s = np.asarray(s, dtype=float)
    xr = np.full(np.broadcast(c, s).shape, x0[0])
    xo = np.full_like(xr, x0[1])
    for _ in range(int(horizon / dt)):
        m = 0.5 * xr + 2.0 * xo
        d = np.minimum(1.0, np.maximum(FLOOR, np.where(m > 0, c / np.maximum(m, 1e-12), 1.0)))
        dr = 0.2 + 0.5 * xr - s * d
        do = 0.6 - s * d
        xr = xr + dt * (1 / (1 + np.exp(-dr / ETA)) - xr)
        xo = xo + dt * (1 / (1 + np.exp(-do / ETA)) - xo)
    return 0.5 * xr + 2.0 * xo


def enforcement_figure(data: dict) -> tuple[pathlib.Path, str]:
    sw = data["sweep"]
    cells = sw["cells"]
    fig, ax = figure()
    fig.subplots_adjust(left=0.08, right=0.8, top=0.8, bottom=0.14)
    for cell in cells:
        c, s = cell["capacity"], cell["sanction"]
        colour = STANDING[cell["breach"]]
        ax.add_patch(rect_data(c - 0.05, s - 0.5, 0.1, 1.0, colour))
        if cell["breach_turns_on_history"]:
            ax.text(c, s + 0.12, f"{cell['mass_relabelled']:.2f}", ha="center", va="center", fontsize=10, color=INK)
            ax.text(c, s - 0.2, "two regimes", ha="center", va="center", fontsize=7.6, color=INK)
        else:
            ax.text(c, s, "one", ha="center", va="center", fontsize=8.5, color=PAPER)
    cs = np.linspace(0.05, 1.05, 161)
    ss = np.linspace(0.5, 6.5, 161)
    C, S = np.meshgrid(cs, ss)
    exists = integrate(C, S, (1.0, 1.0))
    from_history = integrate(C, S, (0.8, 0.8))
    ax.contour(C, S, exists, levels=[1.0], colors=[FRONTIER], linewidths=2.0)
    ax.contour(C, S, from_history, levels=[1.0], colors=[INK], linewidths=1.4, linestyles="--")
    hyper = np.linspace(0.22, 1.05, 100)
    ax.plot(hyper, 1.5 / hyper, color=MUTED, lw=1.2, ls=":")
    # Agreement between the engine's cells and the independent integration from the history of relabelling.
    agree = 0
    for cell in cells:
        m = float(integrate(cell["capacity"], cell["sanction"], (0.8, 0.8)))
        e = float(integrate(cell["capacity"], cell["sanction"], (1.0, 1.0)))
        engine_two = cell["breach_turns_on_history"]
        engine_history = (cell["mass_relabelled"] or 0) > 1.0
        agree += int(engine_two == (m > 1.0 or e > 1.0) and engine_history == (m > 1.0))
    for c, s, words in ((0.4, 2, "closed"), (0.4, 4, "closed, heavier")):
        ax.scatter([c], [s], s=180, facecolor="none", edgecolor=FRONTIER, linewidth=2.2, zorder=4)
        ax.annotate(words, (c, s), xytext=(c + 0.13, s + 0.32), fontsize=11.5, color=FRONTIER,
                    arrowprops=dict(arrowstyle="-", color=FRONTIER, lw=1))
    ax.set_xlim(0.05, 1.05)
    ax.set_ylim(0.5, 6.5)
    ax.set_xlabel("capacity of enforcement (unlawful mass the authority can examine)")
    ax.set_ylabel("penalty for relief not due")
    ax.grid(False)
    kx = 0.815
    for k, (colour, words) in enumerate(((STANDING["clear"], "breach clear: one regime,\nconduct lawful"),
                                         (STANDING["arguable"], "breach arguable, turning on\nhistory: a lax first year's\nrelabelling persists"))):
        fig.patches.append(matplotlib_fig_rect(kx, 0.72 - k * 0.09, 0.018, 0.03, colour, fig))
        fig.text(kx + 0.026, 0.735 - k * 0.09, words, fontsize=10.5, color=INK, va="center")
    fig.text(kx, 0.53, "Lines from an independent integration\nof the two unlawful conducts:", fontsize=10.5, color=INK, va="top")
    fig.lines.append(matplotlib_fig_line(kx, 0.455, FRONTIER, "-", fig))
    fig.text(kx + 0.03, 0.455, "a swamped regime exists", fontsize=10.5, color=INK, va="center")
    fig.lines.append(matplotlib_fig_line(kx, 0.415, INK, "--", fig))
    fig.text(kx + 0.03, 0.415, "the relabelling history reaches it", fontsize=10.5, color=INK, va="center")
    fig.lines.append(matplotlib_fig_line(kx, 0.375, MUTED, ":", fig))
    fig.text(kx + 0.03, 0.375, "s·c = 1.5: the bound without\nnoise (everyone breaching)", fontsize=10.5, color=INK, va="center")
    fig.text(kx, 0.29, f"The engine's cells agree with the\nintegration in {agree} of {len(cells)}: where the\nhistory goes, and how many regimes.", fontsize=11, color=FRONTIER, va="top")
    fig.text(kx, 0.185, "Numbers in a cell: the unlawful mass\nthe history of relabelling settles to\n(out of 2.5).", fontsize=9.8, color=MUTED, va="top")
    title(fig, "Where a closed text still leaves breach to history: enforcement swamped",
          "The variant with both open terms fixed and a taper, under each capacity of enforcement and each penalty: once relabelling is widespread, detection,\n"
          "spread over all unlawful claims, is too thin to deter it; the same law is obeyed after a careful first year and broken after a lax one.")
    source(fig, "legislation::scrutiny (ADR 0211, proposed): detection d = min(1, max(floor, capacity / unlawful mass)) after Sah (1991) and Kleiman (2009); "
                "logit revision, η = 0.05; histories 'in place' and 'relabelled', 64 draws.\n" + NOTICE + "  research/experiments/2026-12-04-scrutiny-of-a-law")
    return save(fig, "scrutiny-04-enforcement"), f"{agree} of {len(cells)}"


def rect_data(x, y, w, h, colour):
    from matplotlib.patches import Rectangle
    return Rectangle((x, y), w, h, facecolor=colour, edgecolor=PAPER, linewidth=1.5)


def matplotlib_fig_rect(x, y, w, h, colour, fig):
    from matplotlib.patches import Rectangle
    return Rectangle((x, y), w, h, transform=fig.transFigure, facecolor=colour, edgecolor="none")


def matplotlib_fig_line(x, y, colour, ls, fig):
    from matplotlib.lines import Line2D
    return Line2D([x, x + 0.024], [y, y], transform=fig.transFigure, color=colour, ls=ls, lw=1.8)


def main() -> None:
    data = load()
    print(standings_figure(data))
    print(orders_figure(data))
    print(spaces_figure(data))
    path, agreement = enforcement_figure(data)
    print(path)
    print("the engine's sweep agrees with the independent integration in", agreement, "cells")


if __name__ == "__main__":
    main()
