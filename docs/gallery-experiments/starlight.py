"""Render mixed modes and the two orbit solutions of a synthetic short arc."""
import argparse
from pathlib import Path
import subprocess

from render import ROOT, INK, PAPER, TEAL, OCEAN, RUST, SOFT, plate, finish, np


def mixed_modes(peaks, gaps, pressure, out):
    fig, a, b = plate(28, "Asteroseismology   /   Red giant", "Mixed modes reveal how a red giant rotates",
                      "Near each acoustic resonance, dipole modes crowd together and their splittings reveal the envelope’s rotation.")
    for ax in (a, b):
        for freq in pressure["frequency_uhz"]:
            ax.axvline(freq, ymin=.13, ymax=.87, ls=(0, (3, 3)), lw=1.1, color=SOFT, alpha=.48, zorder=1)
        ax.set(xlim=(77.5, 124.5), xticks=range(80, 125, 10))
    style = dict(marker="o", markersize=4.9, markeredgecolor=PAPER, markeredgewidth=.7, lw=1.65)
    x = gaps["midpoint_uhz"]
    spacing = gaps["stretched_s"].mean()
    a.plot(x, gaps["ordinary_s"], color=OCEAN, **style)
    a.plot(x, gaps["stretched_s"], color=TEAL, lw=2)
    a.text(101, 81.1, f"Stretched spacing    {spacing:.2f} s", ha="center", color=TEAL, weight="bold")
    a.text(101, 51.6, f"Ordinary spacing    {gaps['ordinary_s'].min():.2f}–{gaps['ordinary_s'].max():.2f} s",
           ha="center", color=OCEAN, weight="bold")
    a.set(title="Spacing between adjacent modes", xlabel="Midpoint frequency  (µHz)",
          ylabel="Period spacing  (s)", ylim=(50, 85), yticks=range(50, 85, 5))

    x = peaks["frequency_uhz"]
    b.plot(x, peaks["uniform_nhz"], color=RUST, **style)
    b.plot(x, peaks["differential_nhz"], color=OCEAN, **style)
    b.text(81, 82.2, "120 nHz envelope", color=RUST, weight="bold")
    b.text(81, 43.4, "20 nHz envelope", color=OCEAN, weight="bold")
    b.set(title="Two envelopes, one 120 nHz core", xlabel="Mode frequency  (µHz)",
          ylabel="Rotational splitting  (nHz)", ylim=(40, 87), yticks=range(40, 90, 10))
    finish(fig, "mixed-modes", f"Two coupled cavities  /  {len(peaks)} synthetic modes. Dashed lines mark pure acoustic resonances. "
           "Splittings use first-order rotation.", out)


def orbit_branches(data, out):
    fig, a, b = plate(29, "Astrometry   /   Orbit determination", "Three sightings, two possible orbits",
                      "Both orbits reproduce the same three directions from a moving observer. A fourth night could distinguish them.")
    near, far = (data[data["branch"] == i] for i in (0, 1))
    observed = near["observed"] > 0
    branches = ((near, OCEAN), (far, RUST))

    # Project the observer at reception and each fitted body at emission into
    # the observer's orbital plane. The labelled ranges are three-dimensional.
    a.set_aspect("equal")
    a.set(title="Three sight lines in projection", xlabel="Heliocentric x  (au)",
          ylabel="Heliocentric y  (au)", xlim=(-.52, 2.13), ylim=(-.88, 1.14),
          xticks=[0, .5, 1., 1.5, 2.], yticks=[-.8, -.4, 0, .4, .8])
    a.scatter(0, 0, s=105, color="#da9623", marker="o", zorder=4)
    a.text(0, -.15, "Sun", color=SOFT, ha="center", fontsize=10)
    a.plot(near["observer_x"], near["observer_y"], color=INK, lw=1.9)
    a.text(.68, .86, "Observer", fontsize=10.5, color=INK, weight="bold")
    for row in far[observed]:
        a.plot([row["observer_x"], row["x"]], [row["observer_y"], row["y"]],
               lw=1.05, color=SOFT, ls=(0, (3, 2)), zorder=1)
    dots = dict(edgecolor=PAPER, linewidth=.95, s=53, zorder=5)
    a.scatter(near["observer_x"][observed], near["observer_y"][observed], color=INK, **dots)
    for t, color in branches:
        a.plot(t["x"], t["y"], color=color)
        a.scatter(t["x"][observed], t["y"][observed], color=color, **dots)
    for (t, color), x, y, name in zip(branches, [.36, 1.83], [-.30, -.30], ["Near", "Far"]):
        row = t[observed][1]
        a.annotate(f"{name}\n{row['range_au']:.3f} au", xy=(row["x"], row["y"]), xytext=(x, y),
                   fontsize=10, color=color, weight="bold", ha="center", va="center",
                   arrowprops=dict(arrowstyle="-", color=color, shrinkA=4, shrinkB=6, lw=1.05))

    for t, color in branches:
        b.plot(t["ra_deg"], t["dec_deg"], color=color, ls="--" if t is far else "-", lw=2.2)
        b.scatter(t["ra_deg"][-1], t["dec_deg"][-1], color=color, **dots)
    b.scatter(near["ra_deg"][observed], near["dec_deg"][observed], color=INK, **dots)
    for row, name in zip(near[observed], ["−15.7 d", "Day 0", "+15.7 d"]):
        b.annotate(name, (row["ra_deg"], row["dec_deg"]), xytext=(7, 6),
                   textcoords="offset points", fontsize=10.2, color=INK)
    b.plot([near["ra_deg"][-1], far["ra_deg"][-1]], [near["dec_deg"][-1], far["dec_deg"][-1]],
           color=SOFT, ls=":", lw=1.3)
    b.text(310, 6.2, f"Day 67\n{near['separation_deg'][-1]:.2f}° apart",
           ha="center", va="center", color=INK, weight="bold")
    b.set(title="Predicted paths on the sky", xlabel="Right ascension  (degrees)", ylabel="Declination  (degrees)",
          xlim=(335, 277), ylim=(-37, 12), xticks=range(280, 335, 10), yticks=range(-30, 15, 10))
    finish(fig, "orbit-branches", "Synthetic astrometry  /  Ranges are full observer distances on day 0. "
           "Both Kepler trajectories include the travel time of light.", out)


def plots(data, out):
    def table(name):
        return np.genfromtxt(data / f"{name}.csv", names=True, delimiter=",")

    mixed_modes(table("mixed"), table("gaps"), table("pressure"), out)
    orbit_branches(table("branches"), out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    data = args.build.resolve() / "starlight-data"
    data.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_starlight"], cwd=data, check=True)
    plots(data, args.output)
