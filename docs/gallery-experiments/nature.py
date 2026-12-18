"""Render the synthetic occupancy and conservation experiments."""
import argparse
from pathlib import Path
import subprocess

from render import ROOT, INK, PAPER, SOFT, TEAL, RUST, plate, finish, np


def occupancy(data, out):
    fig, a, b = plate(38, "Ecology   /   Wildlife monitoring", "When fewer sightings reflect fewer visits",
                      "At 320 simulated sites, each visit has a 32% chance of detecting the species when it is present.")
    seasons = data["season"]
    for ax in (a, b):
        ax.set(xlim=(.4, 14.6), xticks=seasons, xlabel="Season")
        ax.tick_params(axis="x", labelsize=9.5)
    a.set(title="Sites with a recorded sighting", ylim=(0, 66), ylabel="Sites detected  (%)")
    a.plot(seasons, 100 * data["expected"], color=INK, lw=1.6, ls="--", label="Fitted expectation")
    a.plot(seasons, 100 * data["naive"], color=RUST, marker="o", ms=5.2, mec=PAPER, mew=.7, label="Observed")
    a.text(1, 10.2, "Visits per site", color=SOFT, fontsize=9.5, weight="bold", va="center")
    for x, visits in zip(seasons, data["effort"]):
        a.text(x, 4.7, str(int(visits)), color=INK, va="center", ha="center", fontsize=9.5,
               bbox=dict(boxstyle="round,pad=.23", facecolor=TEAL, edgecolor="none", alpha=.06 * visits))
    a.legend(loc="upper center", ncol=2, columnspacing=1.4, handlelength=2.1)
    b.set(title="Sites occupied by the species", ylim=(46, 72), ylabel="Sites occupied  (%)")
    b.fill_between(seasons, 100 * data["lower"], 100 * data["upper"], color=TEAL, alpha=.17, lw=0)
    b.plot(seasons, 100 * data["smoothed"], color=TEAL, marker="o", ms=4.8, label="Smoothed estimate")
    b.plot(seasons, 100 * data["truth"], color=INK, marker="D", mfc=PAPER, mew=1.1, ms=4.4, lw=1.4,
           ls="--", label="Simulated truth")
    b.legend(loc="upper center", ncol=2, columnspacing=1.4, handlelength=2.1)
    b.text(.5, .073, f"Fitted detection probability per visit    {data['p'][0]:.1%}",
           transform=b.transAxes, color=TEAL, weight="bold", fontsize=10, ha="center")
    finish(fig, "occupancy", "Synthetic monitoring  /  Shading spans the central 95% of possible occupied fractions, conditional on the fitted parameters. Panel scales differ.", out)


def conservation(data, out):
    fig, a, b = plate(39, "Ecology   /   Conservation planning", "Which habitats hold up across futures?",
                      "Eight sites contribute to three targets. Plans can favor average performance or protect against the worst scenario.")
    a.set(title="Two plans at a budget of 8", ylabel="Weighted target achievement  (%)", ylim=(0, 105),
          xticks=np.arange(4), xticklabels=["Scenario A", "Scenario B", "Scenario C", "Mean"])
    a.tick_params(axis="x", labelsize=9.7)
    a.axvline(2.5, ymax=.87, ls=":", lw=1.1, color=SOFT)
    b.set(title="Performance in the worst scenario", xlabel="Available budget  (cost units)",
          ylabel="Lowest target achievement  (%)", xlim=(3.6, 16.4), ylim=(0, 105), xticks=np.arange(4, 17, 2))
    b.axvline(8, color=SOFT, lw=1.15, ls=":")
    for criterion, label, color, marker in [(0, "Best mean", RUST, "s"), (1, "Best minimum", TEAL, "o")]:
        curve = data[data["criterion"] == criterion]
        values = curve[curve["budget"] == 8][0]
        scores = [100 * values[k] for k in ("first", "second", "third", "mean")]
        bars = a.bar(np.arange(4) + (.18 if criterion else -.18), scores, width=.33, color=color, label=label)
        a.bar_label(bars, fmt="%.1f", padding=3, color=color, fontsize=9.3, weight="bold")
        b.plot(curve["budget"], 100 * curve["worst"], color=color, marker=marker, lw=2.1, ms=5.8,
               ls="-" if criterion else "--", mec=color if criterion else PAPER, mew=1.2,
               mfc=PAPER if criterion else color)
        b.text(7.75 if criterion else 8.3, 100 * values["worst"] + (5 if criterion else -3.5),
               f"{values['worst']:.1%}", color=color, weight="bold", ha="right" if criterion else "left")
    a.legend(ncol=2, loc="upper center", handlelength=1.4)
    finish(fig, "conservation", "Synthetic portfolios  /  Scenario weights are 60%, 25% and 15%. Each budget permits a fresh selection. Surplus on one target cannot offset a shortfall.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    data = args.build.resolve() / "nature-data"
    data.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_nature"], cwd=data, check=True)
    occupancy(np.genfromtxt(data / "occupancy.csv", delimiter=",", names=True), args.output)
    conservation(np.genfromtxt(data / "conservation.csv", delimiter=",", names=True), args.output)
