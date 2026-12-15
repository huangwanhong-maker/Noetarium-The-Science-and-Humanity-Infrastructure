"""Draws the figures of the study from results/ into figures/ (PDF for the paper, PNG for the README).

    python figures.py

The colours are the first slots of a categorical palette validated for colour vision deficiencies (blue, orange, aqua, yellow, in that
fixed order); every series is also told by its marker or line and labelled at the line, and text is in ink, never in a series colour.
"""
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402

HERE = Path(__file__).resolve().parent
R = HERE / "results"
OUT = HERE / "figures"
OUT.mkdir(exist_ok=True)

INK, SOFT, GRID, SURFACE = "#191919", "#666666", "#e6e6e6", "#ffffff"
BLUE, ORANGE, AQUA, YELLOW = "#257de0", "#f47230", "#00b894", "#f2a600"
GREY = "#b8b8b8"
plt.rcParams.update({
    "font.family": "serif", "font.size": 9, "axes.edgecolor": SOFT, "axes.labelcolor": INK, "xtick.color": SOFT, "ytick.color": SOFT,
    "axes.spines.top": False, "axes.spines.right": False, "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.6,
    "axes.axisbelow": True, "figure.facecolor": SURFACE, "axes.facecolor": SURFACE, "legend.frameon": False, "lines.linewidth": 2,
    "lines.markersize": 6, "pdf.fonttype": 42,
})
CORPORA = [("qm9", "QM9", BLUE, "o"), ("zinc250k", "ZINC250k", ORANGE, "s"), ("moses", "MOSES", AQUA, "^")]
RUNGS = [("face", "face\n(context-free)"), ("parent", "+ parent\n(refined)"), ("span", "+ span"), ("span+room, fits", "+ room"),
         ("span+room+size, fits", "+ size")]


def load(name):
    try:
        return json.load(open(R / name))
    except (OSError, ValueError):
        return None


def save(fig, name):
    fig.savefig(OUT / f"{name}.pdf", bbox_inches="tight")
    fig.savefig(OUT / f"{name}.png", bbox_inches="tight", dpi=200)
    plt.close(fig)


def ladder():
    fig, ax = plt.subplots(figsize=(6.4, 3.4))
    for key, name, colour, marker in CORPORA:
        d = load(f"ladder-{key}.json")
        if not d:
            continue
        g = d["tests"][key]["grammars"]
        y = [g[r]["bits_per_atom"] for r, _ in RUNGS]
        ax.plot(range(len(RUNGS)), y, color=colour, marker=marker, markeredgecolor=SURFACE, markeredgewidth=1)
        ax.annotate(f"{name}  {y[-1]:.2f}", (len(RUNGS) - 1, y[-1]), xytext=(8, 0), textcoords="offset points", va="center", color=INK)
    ax.set_xticks(range(len(RUNGS)), [label for _, label in RUNGS])
    ax.set_xlim(-0.3, len(RUNGS) - 0.2 + 0.9)
    ax.set_ylabel("bits per atom, held-out molecules")
    ax.set_ylim(bottom=1.5)
    ax.grid(axis="x", visible=False)
    save(fig, "ladder")


def curve():
    sizes, rows = [], {}
    names = [("face", "face", BLUE, "o"), ("parent", "+ parent", ORANGE, "s"), ("span+room, fits", "+ span and room", AQUA, "^"),
             ("span+room+size, fits", "+ size", YELLOW, "D")]
    for n, file in ((1000, "ladder-moses-1000.json"), (10000, "ladder-moses-10000.json"), (100000, "ladder-moses-100000.json"), (None, "ladder-moses.json")):
        d = load(file)
        if not d:
            return
        sizes.append(d["words"])
        for key, *_ in names:
            rows.setdefault(key, []).append(d["tests"]["moses"]["grammars"][key]["bits_per_molecule"])
    fig, ax = plt.subplots(figsize=(6.4, 3.4))
    for key, label, colour, marker in names:
        ax.plot(sizes, rows[key], color=colour, marker=marker, markeredgecolor=SURFACE, markeredgewidth=1)
        ax.annotate(f"{label}  {rows[key][-1]:.1f}", (sizes[-1], rows[key][-1]), xytext=(8, 0), textcoords="offset points", va="center", color=INK)
    ax.axhline(25.6, color=SOFT, linewidth=1, linestyle=(0, (4, 3)))
    ax.annotate("a language model of 32 M parameters, 25.6 (Balaji et al. 2025)", (sizes[0], 25.6), xytext=(0, 4), textcoords="offset points", color=SOFT, fontsize=8)
    ax.set_xscale("log")
    ax.set_xlim(sizes[0] * 0.8, sizes[-1] * 9)
    ax.set_ylim(20, None)
    ax.set_xlabel("training molecules (MOSES)")
    ax.set_ylabel("bits per held-out molecule")
    save(fig, "curve")


def sizes():
    d = load("judged-distributions.json")
    if not d:
        return
    fig, axes = plt.subplots(1, 3, figsize=(7.4, 2.6), sharey=False)
    tops = {"qm9": 30, "zinc250k": 60, "moses": 60}
    for ax, (key, name, _, _) in zip(axes, CORPORA):
        if key not in d:
            continue
        top = tops[key]
        x = np.arange(top + 1)
        held = np.array(d[key]["held out"]["atoms"][: top + 1])
        ax.fill_between(x, held, step="mid", color=GREY, linewidth=0, label="held out")
        for rung, label, colour, style in (("span+room, fits", "span and room", BLUE, "-"), ("span+room+size, fits", "span, room and size", ORANGE, (0, (5, 2)))):
            if rung in d[key]:
                ax.plot(x, np.array(d[key][rung]["atoms"][: top + 1]), color=colour, linestyle=style, linewidth=1.6, label=label)
        ax.set_title(name, fontsize=9, color=INK)
        ax.set_xlabel("atoms other than hydrogen")
        ax.set_yticks([])
        ax.grid(False)
        ax.spines["left"].set_visible(False)
    axes[0].set_ylabel("share of molecules")
    axes[0].legend(loc="upper right", fontsize=8, handlelength=2.2)
    save(fig, "sizes")


SHORT = {"atomisation energy at 0 K": "atomisation energy", "zero-point energy": "zero-point energy", "heat capacity": "heat capacity",
         "polarisability": "polarisability", "dipole moment": "dipole moment", "HOMO": "HOMO", "LUMO": "LUMO", "gap": "HOMO–LUMO gap"}


def told():
    d = load("semantics.json")
    if not d:
        return
    props = sorted(d["properties"], key=lambda p: d["properties"][p]["within_groups"]["told_by_parent"])
    fig, ax = plt.subplots(figsize=(6.2, 3.0))
    for i, p in enumerate(props):
        w = d["properties"][p]["within_groups"]
        a, b = w["told_by_productions"], w["told_by_parent"]
        ax.plot([a, b], [i, i], color=GREY, linewidth=2, zorder=1)
        ax.scatter([a], [i], color=BLUE, marker="o", s=42, edgecolor=SURFACE, linewidth=1, zorder=2, label="productions" if i == 0 else None)
        ax.scatter([b], [i], color=ORANGE, marker="s", s=42, edgecolor=SURFACE, linewidth=1, zorder=2, label="productions with parents" if i == 0 else None)
        ax.annotate(f"{b:.2f}", (b, i), xytext=(7, 0), textcoords="offset points", va="center", color=INK, fontsize=8)
    ax.set_yticks(range(len(props)), [SHORT[p] for p in props])
    ax.tick_params(axis="y", colors=INK)
    ax.set_xlim(0, 1.0)
    ax.set_xlabel("explained share of within-group differences at fixed atoms and bonds (held out)")
    ax.grid(axis="y", visible=False)
    ax.legend(loc="lower right", fontsize=8)
    save(fig, "told")


def classes():
    d = load("classes.json") or (load("semantics.json") or {})
    if not d or "classes" not in d:
        return
    levels = ["formula", "bonds", "productions", "parent"]
    labels = ["formula", "atoms and bonds", "productions", "productions\nwith parents"]
    chosen = [("atomisation energy at 0 K", BLUE, "o"), ("heat capacity", ORANGE, "s"), ("gap", AQUA, "^"), ("dipole moment", YELLOW, "D")]
    sem = load("semantics.json")
    fig, ax = plt.subplots(figsize=(6.4, 3.4))
    for p, colour, marker in chosen:
        total = sem["properties"][p]["sd"] if sem else 1.0
        y = [d["classes"][l]["properties"][p]["sd_within"] / total for l in levels]
        ax.plot(range(len(levels)), y, color=colour, marker=marker, markeredgecolor=SURFACE, markeredgewidth=1)
        ax.annotate(f"{SHORT[p]}  {y[-1]:.2f}" if y[-1] >= 0.1 else f"{SHORT[p]}  {y[-1]:.3f}", (len(levels) - 1, y[-1]), xytext=(8, 0),
                    textcoords="offset points", va="center", color=INK)
    ax.set_yscale("log")
    ax.set_xticks(range(len(levels)), labels)
    ax.set_xlim(-0.3, len(levels) - 1 + 1.25)
    ax.set_ylabel("within-class standard deviation /\nstandard deviation over QM9")
    ax.grid(axis="x", visible=False)
    save(fig, "classes")


def strain():
    d = load("semantics.json")
    if not d or "surprise_and_strain" not in d:
        return
    rows = d["surprise_and_strain"]["by_tenth_of_price"]
    fig, ax = plt.subplots(figsize=(5.2, 3.0))
    x = [r["bits_per_atom"] for r in rows]
    y = [r["strain_kj_mol_per_atom"] for r in rows]
    ax.axhline(0, color=SOFT, linewidth=0.8)
    ax.plot(x, y, color=BLUE, marker="o", markeredgecolor=SURFACE, markeredgewidth=1)
    ax.set_xlabel("bits per atom under the ZINC250k grammar (deciles of QM9 held-out molecules)")
    ax.set_ylabel("strain: atomisation energy less\nbond sum, kJ/mol per atom")
    save(fig, "strain")


if __name__ == "__main__":
    for draw in (ladder, curve, sizes, told, classes, strain):
        draw()
    print("figures in", OUT)
