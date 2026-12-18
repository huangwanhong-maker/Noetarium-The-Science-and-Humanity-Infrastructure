"""Render the chemistry gallery using the C++ example programs. See README.md."""
import argparse
import io
from pathlib import Path
import subprocess

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

PAPER, INK, SUB, RULE = "#faf8f2", "#112e39", "#4d656c", "#d3d9d5"
TEAL, RUST, BLUE, GOLD = "#08746e", "#bc492e", "#445397", "#edab4a"
OUTPUT = Path(__file__).resolve().parents[3] / "assets/gallery"
plt.rcParams.update({
    "font.family": "DejaVu Sans", "font.size": 12, "text.color": INK, "axes.labelcolor": INK,
    "axes.facecolor": PAPER, "figure.facecolor": PAPER, "axes.edgecolor": RULE, "axes.axisbelow": True,
    "axes.spines.top": False, "axes.spines.right": False, "xtick.color": SUB, "ytick.color": SUB,
    "xtick.labelsize": 11, "ytick.labelsize": 11, "axes.labelpad": 8, "lines.linewidth": 2.4,
    "legend.frameon": False, "legend.fontsize": 11, "grid.color": RULE, "grid.linewidth": 0.7,
    "mathtext.fontset": "dejavusans",
})


def page(tag, title, subtitle, footer):
    fig = plt.figure(figsize=(13.5, 7.6))
    fig.text(.055, .927, "NOETARIUM    /    CHEMISTRY", color=TEAL, weight="bold", size=11)
    fig.text(.945, .927, tag.upper(), color=SUB, ha="right", size=11)
    fig.text(.055, .828, title, family="DejaVu Serif", size=27)
    fig.text(.055, .766, subtitle, size=13, color=SUB)
    fig.add_artist(plt.Line2D([.055, .945], [.107, .107], color=RULE, lw=1, transform=fig.transFigure))
    fig.text(.055, .052, footer, size=10.5, color=SUB)
    return fig


def axes(fig, left, width, title, x, y):
    a = fig.add_axes((left, .235, width, .415))
    a.set_title(title, color=INK, loc="left", size=14, weight="bold", pad=15)
    a.set(xlabel=x, ylabel=y)
    a.grid(axis="y")
    return a



def bond(d):
    fig = page("01   /   ELECTRONIC STRUCTURE", "Pulling the hydrogen molecule apart",
               "Near equilibrium, three estimates agree closely. At long range even the sign of the MP2 error changes.",
               "H₂     •     STO-3G     •     Totals include nuclear repulsion     •     CI is exact within this two-electron basis     •     1 hartree ≈ 2,625.5 kJ/mol")
    a = axes(fig, .104, .37, "Potential energy", "H–H distance (Å)", "Total energy (hartree)")
    b = axes(fig, .586, .36, "Departure from full CI", "H–H distance (Å)", "Energy difference (kJ/mol)")
    b.axhline(0, color=SUB, lw=1)
    for name, label, color, style in [("rhf", "Restricted HF", RUST, "-"),
                                      ("mp2", "MP2", BLUE, "--"), ("ci", "Full CI", TEAL, "-")]:
        a.plot(d["r"], d[name], ls=style, color=color, label=label)
        if name != "ci":
            b.plot(d["r"], (d[name]-d["ci"])*2625.49963948, ls=style, color=color, label=label)
    a.legend(loc="lower right")
    b.legend()
    b.fill_between(d["r"], (d["mp2"]-d["ci"])*2625.49963948, 0, where=d["mp2"]<d["ci"], color=BLUE, alpha=.16)
    for p in (a, b):
        p.set_xlim(.36, 4.25)
    return fig


def fluid(d):
    fig = page("02   /   MOLECULAR DYNAMICS", "Energy and structure in a model liquid",
               "After thermal equilibration, an isolated periodic cell evolves for 12 ps. Its nearest neighbours form a distinct shell.",
               "108 Lennard-Jones atoms     •     σ = 0.3405 nm     •     ε = 0.997 kJ/mol     •     1.82 nm cell     •     Velocity Verlet at 2 fs     •     601 frames for g(r)")
    a = axes(fig, .093, .38, "Total energy relative to the first frame", "Time (ps)", "Change per atom (J/mol)")
    b = axes(fig, .575, .37, "Radial distribution", "Pair separation (nm)", "g(r)")
    track, g = d[d["series"]==0], d[d["series"]==1]
    a.axhline(0, color=SUB, lw=1)
    a.plot(track["t"], 1000*track["change"], color=BLUE, lw=1.1)
    a.set_xlim(0, 12)
    b.axhline(1, color=RUST, lw=1.3, ls="--", label="Ideal gas")
    b.plot(g["t"], g["kinetic"], color=TEAL)
    j = g["kinetic"].argmax()
    b.scatter(g["t"][j], g["kinetic"][j], color=TEAL)
    b.annotate(f'{g["t"][j]:.3f} nm', (g["t"][j], g["kinetic"][j]), (14, -4),
               textcoords="offset points", weight="bold", color=TEAL)
    b.legend(loc="upper right")
    b.set(xlim=(.18, .9), ylim=(0, 2.7))
    return fig


def umbrella(d):
    fig = page("03   /   FREE ENERGIES", "Reconstructing a barrier from local samples",
               "Each restraint favours a narrow range of the coordinate. Combining overlapping windows recovers both wells.",
               "Discrete double well     •     11 harmonic windows     •     1,200 independent samples per window     •     MBAR probabilities shown for sampled bins")
    a = axes(fig, .094, .375, "Where each window samples", "Reduced coordinate", "Observations per bin")
    b = axes(fig, .578, .367, "Free energy without restraints", "Reduced coordinate", "Free energy / RT")
    for j in range(11):
        p = d[d["window"]==j]
        color = plt.cm.viridis(.08+.076*j)
        a.plot(p["x"], p["count"], color=color, lw=1.55)
        a.fill_between(p["x"], p["count"], color=color, alpha=.09)
    p = d[d["window"]==0]
    ok = np.isfinite(p["estimate"])
    theory = p["exact"]-p["exact"].min()
    estimated = p["estimate"][ok]-p["estimate"][ok].min()
    b.plot(p["x"], theory, color=INK, label="Analytical")
    b.scatter(p["x"][ok], estimated, s=23, facecolor=GOLD, edgecolor=INK, lw=.5, zorder=3, label="MBAR")
    b.legend(loc="upper center", bbox_to_anchor=(.5, 1.05), ncol=2)
    b.set_ylim(-.3, 8)
    for p in (a, b):
        p.set_xlim(-1.45, 1.45)
    return fig


def cells(d):
    fig = page("04   /   SOLUTIONS AND ELECTRODES", "Two ways to probe a solution",
               "The acid model follows ionic activities during neutralization. The electrode model follows diffusion during a voltage sweep.",
               "Left     •     0.10 mol/kg acid, pKa = 4.76 at fixed solvent mass          Right     •     298.15 K, 0.10 V/s, 1 mol/m³, D = 10⁻⁹ m²/s, one electron")
    a = axes(fig, .085, .38, "Neutralizing a weak acid", "Base added (equivalents)", "pH")
    b = axes(fig, .577, .368, "Reversible cyclic voltammetry", "Potential relative to formal potential (V)", "Current density (A/m²)")
    a.plot(d["ratio"], d["ideal"], color=INK, label="Ideal")
    a.plot(d["ratio"], d["davies"], color=RUST, ls="--", label="Davies")
    a.axvline(1, color=SUB, ls=":", lw=1)
    a.legend(loc="upper left")
    a.set(xlim=(0, 1.6), ylim=(2, 14))
    b.axhline(0, color=SUB, lw=1)
    n = len(d)//2
    for p, label, color in ((d[:n+1], "Forward", TEAL), (d[n:], "Reverse", BLUE)):
        b.plot(p["v"], p["j"], color=color, label=label)
        i = np.abs(p["j"]).argmax()
        b.scatter(p["v"][i], p["j"][i], color=color)
    b.legend(loc="upper right")
    b.set(xlim=(-.4, .4), ylim=(-3.1, 2.55))
    return fig


def phases(d):
    fig = page("05   /   THERMODYNAMIC EQUILIBRIUM", "Pressure, temperature and composition",
               "The first mixture separates into liquid and vapour. In the second, a gas reaction redistributes atoms among four species.",
               "Left     •     Equimolar methane and ethane at 220 K, Peng–Robinson, kᵢⱼ = 0          Right     •     CO + H₂O ⇌ CO₂ + H₂ at 1 bar, ideal gases, NASA7")
    a = axes(fig, .095, .37, "Methane and ethane", "Pressure (MPa)", "Mole fraction")
    b = axes(fig, .577, .368, "Water–gas shift", "Temperature (K)", "Initial CO converted (%)")
    a.plot(d["p"], d["fraction"], color=INK, label="Fraction of feed in vapour")
    a.plot(d["p"], d["liquid"], color=TEAL, ls="--", label="CH₄ in liquid")
    a.plot(d["p"], d["vapor"], color=RUST, ls=":", label="CH₄ in vapour")
    a.set(xlim=(.4, 5), ylim=(-.05, 1.38), yticks=[0,.25,.5,.75,1])
    a.legend(loc="upper right", fontsize=10, ncol=2, columnspacing=.9)
    b.plot(d["T"], 100*d["conversion"], color=TEAL)
    for t in (500, 1000, 2000):
        j = np.argmin(abs(d["T"]-t))
        value = 100*d["conversion"][j]
        b.scatter(t, value, s=45, color=TEAL)
        b.annotate(f"{value:.1f}%", (t, value), (12, 4), textcoords="offset points", weight="bold", color=TEAL)
    b.set(xlim=(440, 2520), ylim=(20, 102))
    return fig


if __name__ == "__main__":
    plots = {fn.__name__: fn for fn in (bond, fluid, umbrella, cells, phases)}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program", type=Path)
    parser.add_argument("names", nargs="*")
    args = parser.parse_args()
    if set(args.names) - plots.keys():
        parser.error("Unknown experiment")
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for key in args.names or plots:
        raw = subprocess.check_output([args.program.resolve(), key], text=True)
        data = np.genfromtxt(io.StringIO(raw), names=True, delimiter=",")
        fig = plots[key](data)
        path = OUTPUT / f"chemistry-{key}.png"
        fig.savefig(path, dpi=140)
        plt.close(fig)
        print(path)
