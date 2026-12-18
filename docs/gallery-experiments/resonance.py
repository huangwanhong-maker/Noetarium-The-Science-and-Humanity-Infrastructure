"""Render the water vibronic band and the Green potential on two flat tori."""
import argparse
from pathlib import Path
import subprocess

from matplotlib.cm import ScalarMappable
from matplotlib.colors import LinearSegmentedColormap, Normalize
from matplotlib.lines import Line2D
from matplotlib.patches import Patch

from render import ROOT, INK, PAPER, TEAL, OCEAN, RUST, SOFT, plate, finish, np


def vibronic(lines, profile, out):
    fig, a, b = plate(26, "Spectroscopy   /   Water ionization", "Two vibrations shape a water spectrum",
                      "Ionizing water from its vibrational ground state can leave the ion with many combinations of stretch and bend.")
    s, n, p = lines["stretch"], lines["bend"], lines["probability"]
    peak = np.argmax(p)
    visible = (s <= 4) & (n <= 18)
    groups = [(s == 0, TEAL, "0"), (s == 1, OCEAN, "1"), (s >= 2, RUST, "≥2")]
    for mask, color, _ in groups:
        take = visible & mask
        a.scatter(n[take], s[take], s=244 * p[take] / p[peak], color=color, linewidth=0)
    a.scatter(n[peak], s[peak], s=121, facecolor="none", edgecolor=PAPER, linewidth=1.15)
    a.set(xlim=(-.7, 18.7), ylim=(-.55, 5.05), xticks=np.arange(0, 19, 2), yticks=range(5),
          xlabel="Bend quanta", ylabel="Symmetric stretch quanta", title="Vibrational states of the ion")
    a.text(.5, .94, f"Strongest pair    {s[peak]:.0f} stretch + {n[peak]:.0f} bends    {p[peak]:.2%}",
           transform=a.transAxes, color=INK, ha="center", va="center", fontsize=10.5)
    # Offset in units of 1,000 cm^-1. Change density units to preserve probability.
    x = profile["offset_cm"] / 1000
    total = np.zeros_like(x)
    legend = []
    for key, (mask, color, name) in zip(("zero", "one", "many"), groups):
        layer = 1000 * profile[key]
        b.fill_between(x, total, total + layer, color=color, lw=0, alpha=.86)
        total += layer
        label = name.rjust(2, "\u2007")  # pad with a digit-width space
        legend.append(Patch(facecolor=color, label=f"{label}    {p[mask].sum():.1%}"))
    b.plot(x, total, lw=1.25, color=INK)
    b.legend(handles=legend, loc="upper right", handlelength=1, fontsize=9.5,
             title="Stretch quanta", title_fontsize=10, frameon=True, facecolor=PAPER, edgecolor="none", framealpha=1)
    b.set(title="Broadened Franck–Condon band", xlabel="Offset from the 0–0 line  (10³ cm⁻¹)",
          ylabel="Probability density  (per 10³ cm⁻¹)", xlim=(0, 36), ylim=(0, .105), xticks=np.arange(0, 37, 6))
    finish(fig, "vibronic", f"Two-mode harmonic model  /  Circle area gives the probability of each pair. "
           f"The band sums all {len(p):,} states with Gaussian width σ = {profile['sigma_cm'][0]:.0f} cm⁻¹.", out)


def green(field, points, out):
    fig, a, b = plate(27, "Geometry   /   Flat tori", "A second minimum on the hexagonal lattice",
                      "Each cell has area one and contains a single point source. Joining opposite edges gives a flat torus.")
    fig.subplots_adjust(left=.045, right=.962, wspace=.10, bottom=.245, top=.696)
    # The same nonlinear colour ramp on both cells resolves the closely spaced low contours.
    ramp = [(-.36, "#142f69"), (-.27, "#16518a"), (-.22, "#008489"), (-.13, "#82c6ae"),
            (0., "#f5edbc"), (.22, "#f7bb63"), (.5, "#dc6335"), (.9, "#9b2b38")]
    scale = Normalize(ramp[0][0], ramp[-1][0])
    cmap = LinearSegmentedColormap.from_list("potential", [(scale(x), c) for x, c in ramp])
    markers = [("o", INK, PAPER, "Point source"), ("X", PAPER, INK, "Saddle"), ("D", "#ffd561", INK, "Minimum")]
    for model, (ax, name) in enumerate(((a, "Square lattice"), (b, "Hexagonal lattice"))):
        data = field[field["model"] == model]
        n = round(np.sqrt(len(data)))
        x, y, z = (data[key].reshape(n, n) for key in ("x", "y", "potential"))
        ax.set_aspect("equal")
        ax.set_axis_off()
        xc, yc = (x.min() + x.max()) / 2, (y.min() + y.max()) / 2
        ax.set(xlim=(xc - .84, xc + .84), ylim=(yc - .51, yc + .51))
        ax.pcolormesh(x, y, z, norm=scale, cmap=cmap, shading="gouraud")
        levels = [-.31, -.26, -.24, -.21, -.16, -.09, 0., .12, .28, .5, .8]
        ax.contour(x, y, z, levels=levels, colors=INK, linewidths=.62, linestyles="solid", alpha=.51)
        corners = ([0, 0, -1, -1, 0], [0, -1, -1, 0, 0])
        ax.plot(x[corners], y[corners], c=INK, lw=.85)
        pts = points[points["model"] == model]
        nmin = int(pts["minimum"].sum())
        label = "1 minimum" if nmin == 1 else f"{nmin} minima"
        ax.set_title(f"{name}   ·   {label}, {len(pts)-nmin} saddles")
        for k, (symbol, fill, edge, _) in enumerate(markers):
            subset = pts[pts["minimum"] == k - 1]
            xx, yy = (subset["x"], subset["y"]) if k else (0., 0.)
            ax.scatter(xx, yy, marker=symbol, s=90, facecolor=fill, edgecolor=edge, lw=1.2, zorder=4)

    keys = [Line2D([], [], marker=symbol, markerfacecolor=fill, markeredgecolor=edge,
                   markersize=9, linestyle="none", label=name) for symbol, fill, edge, name in markers]
    fig.legend(handles=keys, ncol=3, loc="center", bbox_to_anchor=(.268, .174),
               handletextpad=.3, columnspacing=1.4)
    bar = fig.add_axes([.604, .179, .29, .019])
    cb = fig.colorbar(ScalarMappable(cmap=cmap, norm=scale), cax=bar, orientation="horizontal",
                      ticks=[-.3, 0., .3, .6, .9], extend="max")
    cb.outline.set_visible(False)
    cb.ax.tick_params(labelsize=9)
    cb.ax.text(-.045, .5, "G", fontstyle="italic", ha="right", va="center", transform=bar.transAxes)
    finish(fig, "green", "Periodic Green function G  /  Both potentials have zero mean and diverge at the source. "
           "The colour scale saturates above 0.9.", out)


def plots(data, out):
    def table(name):
        return np.genfromtxt(data / f"{name}.csv", names=True, delimiter=",")

    vibronic(table("water"), table("progressions"), out)
    green(table("green"), table("critical"), out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    data = args.build.resolve() / "resonance-data"
    data.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_resonance"], cwd=data, check=True)
    plots(data, args.output)
