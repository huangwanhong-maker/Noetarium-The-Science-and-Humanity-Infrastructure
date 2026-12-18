"""Draw six numerical plates for the gallery from plot_forms."""
import argparse
from pathlib import Path
import subprocess

from matplotlib.patches import Circle, Polygon
from matplotlib.colors import LinearSegmentedColormap, PowerNorm

from render import ROOT, INK, PAPER, TEAL, OCEAN, RUST, PURPLE, SOFT, plate, finish, np


def plots(data_dir, out):
    def table(name):
        return np.genfromtxt(data_dir / f"{name}.csv", delimiter=",", names=True)

    fig, a, b = plate(14, "Exact algebraic geometry", "When two intersections become four",
                      "A vertical shift of the parabola changes how many distinct real points it shares with the unit circle.")
    t = table("intersections")
    roots = table("solutions")
    a.add_patch(Circle((0, 0), 1, facecolor="#e7eeed", edgecolor=INK, linewidth=1.6))
    x = np.linspace(-1.28, 1.28, 400)
    for p, color, style in [(-1.25, RUST, "--"), (-1.125, TEAL, "-")]:
        a.plot(x, x*x+p, color=color, ls=style, label=f"p = {p:g}")
        q = roots[roots["p"] == p]
        a.scatter(q["x"], q["y"], s=46, color=color, edgecolor=PAPER, lw=1.2, zorder=5)
    a.set(aspect="equal", xlim=(-1.34, 1.34), ylim=(-1.36, 1.25), xlabel="x", ylabel="y",
          title="Circle and parabola  y = x² + p", xticks=[-1, 0, 1], yticks=[-1, 0, 1])
    a.legend(loc="upper center", ncol=2, bbox_to_anchor=(.5, 1.035), fontsize=9)
    for p in (-1.25, -1., 1.):
        b.axvline(p, color="#9faea8", ls=":", lw=1)
    singular = t["points"] != t["length"]
    for flag, c, label in [(False, TEAL, "Simple roots"), (True, RUST, "Multiple root present")]:
        subset = t[singular == flag]
        b.scatter(subset["p"], subset["real"], c=c, s=9 if not flag else 54, label=label, zorder=3)
    b.set(xlim=(-1.6, 1.35), ylim=(-.24, 4.38), yticks=range(5), xticks=[-1.5, -1, -.5, 0, .5, 1],
          title="Real solutions from the trace form", xlabel="Vertical shift  p", ylabel="Distinct real points")
    b.legend(loc="upper right")
    finish(fig, "intersections", "Exact rational inputs  /  The quotient has dimension four throughout. The count includes each real point once, even at tangency.", out)

    fig, a, b = plate(15, "Chemical equilibrium", "Why a reacting gas absorbs more heat",
                      "Near 880 K the composition shifts rapidly. At constant pressure, part of the added heat goes into reaction enthalpy.")
    t = table("capacity")
    x = t["temperature"]
    for spec, name, color, style in [("co", "CO", INK, "-"), ("h2o", "H₂O", OCEAN, "-"), ("co2", "CO₂", RUST, "-"),
                                      ("h2", "H₂", TEAL, "--"), ("ch4", "CH₄", PURPLE, "-.")]:
        a.plot(x, t[spec], color=color, ls=style, label=name)
    a.set(title="Amounts at equilibrium", ylabel="Amount  (mol)", ylim=(0, .97))
    a.legend(loc="upper center", ncol=3)
    b.fill_between(x, t["frozen"], t["equilibrium"], color=TEAL, alpha=.12)
    b.plot(x, t["equilibrium"], color=TEAL, label="Equilibrating")
    b.plot(x, t["frozen"], color=RUST, ls="--", label="Frozen composition")
    b.set(title="Heat capacity of the whole sample", ylabel="Heat capacity  (J/K)", ylim=(0, 390))
    b.legend(loc="upper right")
    for ax in (a, b):
        ax.axvline(880, lw=1, color=SOFT, ls=":")
        ax.set(xlabel="Temperature  (K)", xlim=(475, 1475), xticks=[500, 700, 900, 1100, 1300])
    finish(fig, "capacity", "Ideal gas at 240 kPa  /  Feed of 1 mol CO and 1 mol water vapour. Five gaseous species with GRI-Mech 3.0 thermal functions.", out)

    fig, a, b = plate(16, "Tissue mechanics", "Four cells exchange neighbours",
                      "The short edge turns through a right angle. Two cells lose contact, and another pair gains a shared interface.")
    t = table("cells")
    for step, ax, title in [(0, a, "Before   ·   A touches B"), (1, b, "After   ·   C touches D")]:
        block = t[t["step"] == step]
        for j, (color, x, y) in enumerate([("#9fcaca", 0, .67), ("#bed8ed", 0, -.67),
                                           ("#f1c79e", -.68, 0), ("#e7b5b1", .68, 0)]):
            q = block[block["cell"] == j]
            ax.add_patch(Polygon(np.c_[q["x"], q["y"]], closed=True, facecolor=color, edgecolor=INK, lw=1.65))
            ax.text(x, y+.06, "ABCD"[j], ha="center", va="center", color=INK, fontsize=14, weight="bold")
            ax.text(x, y-.096, f"{q['area'][0]:.2f}", ha="center", va="center", color=INK, fontsize=10.5)
        points = [block[block["vertex"] == j][0] for j in (0, 1)]
        ax.plot([p["x"] for p in points], [p["y"] for p in points], color=RUST, marker="o",
                ms=7.5, mec=PAPER, mew=1.1, lw=4.5, zorder=4)
        ax.set(aspect="equal", xlim=(-1.03, 1.03), ylim=(-1.03, 1.03), title=title)
        ax.axis("off")
    finish(fig, "cells", "Synthetic vertex model  /  Numbers give cell areas. Total area stays at four square units. The T1 move is prescribed explicitly.", out)

    fig, a, b = plate(17, "Open spin chain", "A single flipped spin spreads",
                      "One excitation starts in the middle of an XX chain. A distant cut gains entanglement as probability reaches it.")
    t = table("transport")
    u = table("entropy")
    colors = LinearSegmentedColormap.from_list("transport", [PAPER, "#a4d8d2", TEAL, INK])
    grid = t["probability"].reshape(len(u), -1).T
    a.grid(False)
    im = a.imshow(grid, origin="lower", extent=(-.025, 9.025, -15.5, 15.5), norm=PowerNorm(.42, 0, 1),
                  aspect="auto", cmap=colors, interpolation="nearest")
    a.set(title="Probability at each site", xlabel="Time", ylabel="Sites from the centre", yticks=[-15, -10, -5, 0, 5, 10, 15])
    cbar = fig.colorbar(im, ax=a, ticks=[0, .01, .1, .5, 1], fraction=.042, pad=.025)
    cbar.ax.tick_params(labelsize=8.5)
    for key, label, color in [("centre", "15 sites", TEAL), ("outer", "9 sites", OCEAN), ("tail", "4 sites", RUST)]:
        b.plot(u["time"], u[key], color=color, label=label)
    b.axhline(np.log(2), color=SOFT, ls=":", lw=1.2)
    b.text(8.85, .705, "ln 2", color=SOFT, ha="right", fontsize=10)
    b.set(xlim=(0, 9), ylim=(-.018, .753), title="Entropy of a left block", ylabel="Entropy  (nats)", xlabel="Time")
    b.legend(loc="center right", bbox_to_anchor=(1, .195))
    finish(fig, "transport", "31 spins with open boundaries  /  Coupling 0.5 in the Pauli convention. Time step 0.01. The single excitation limits entropy to ln 2.", out)

    fig, a, b = plate(18, "Hyperbolic geometry", "The angle sum shrinks as the triangle grows",
                      "In the Poincaré disk the sides bend towards the centre. The angles are preserved by the chart.")
    t = table("edges")
    a.add_patch(Circle((0, 0), 1, facecolor="#ecf0ed", edgecolor=SOFT, lw=1.4))
    data = table("hyperbolic")
    for r, color in zip(np.unique(t["radius"]), [RUST, OCEAN, TEAL]):
        q = t[t["radius"] == r]
        a.plot(q["x"], q["y"], color=color, lw=2.1)
        pts = q[::101]
        a.scatter(pts["x"], pts["y"], color=color, zorder=3, s=22)
        p = data[np.isclose(data["radius"], r)][0]
        b.scatter([p["length"]], [p["area"]], color=color, s=65, ec=PAPER, lw=1.3, zorder=5)
    a.set(aspect="equal", xlim=(-1.04, 1.04), ylim=(-1.04, 1.04), title="Three equilateral triangles")
    a.axis("off")
    b.plot(data["length"], data["area"], color=INK, label="Area")
    b.plot(data["length"], 3*data["angle"], color=PURPLE, ls="--", label="Angle sum")
    b.axhline(np.pi, color=SOFT, lw=1, ls=":")
    b.set(xlim=(0, 10.4), ylim=(-.08, 3.3), xlabel="Hyperbolic side length", ylabel="Area or angle sum",
          yticks=[0, np.pi/4, np.pi/2, 3*np.pi/4, np.pi], yticklabels=["0", "π/4", "π/2", "3π/4", "π"],
          title="The two quantities sum to π")
    b.legend(loc="center right")
    finish(fig, "triangles", "Curvature −1  /  Coloured dots identify the triangles on the left. Area approaches π as the vertices approach the boundary.", out)

    fig, a, b = plate(19, "Comparative biology", "What can the tips tell us about the past?",
                      "The same three observations give different estimates along a tree when traits tend to return to a common value.")
    data = table("branches")
    for model, ax, title in [(0, a, "Brownian motion"), (1, b, "Return towards zero")]:
        for j, color in enumerate([INK, OCEAN, TEAL, RUST], 1):
            t = data[(data["model"] == model) & (data["branch"] == j)]
            x, mean, sd = t["time"], t["mean"], t["sd"]
            ax.fill_between(x, mean-sd, mean+sd, color=color, alpha=.12)
            ax.plot(x, mean, color=color)
            if j == 1:
                ax.scatter(x[-1], mean[-1], s=35, color=INK, zorder=5)
            else:
                ax.scatter(2, [1., .45, -.85][j-2], s=48, facecolor=PAPER, edgecolor=color, linewidth=1.8, zorder=5)
        ax.axhline(0, color=SOFT, ls=":", lw=.9)
        ax.set(xlim=(0, 2.08), ylim=(-1.25, 1.4), xlabel="Time from the root", title=title,
               xticks=[0, .5, 1.1, 1.5, 2], ylabel="Trait value")
    finish(fig, "branches", "Gaussian trait model  /  Open circles are observations. Shading gives one posterior standard deviation at each time on each branch.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    data = args.build.resolve() / "forms-data"
    data.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_forms"], cwd=data, check=True)
    plots(data, args.output)
