"""Render the paired acoustic spectra and their initial-field correlations."""
import argparse
from pathlib import Path
import subprocess

from render import ROOT, INK, PAPER, TEAL, RUST, SOFT, plate, finish, np


def plots(data, out):
    table = np.genfromtxt(data / "acoustic.csv", names=True, delimiter=",")
    k = table["k"]
    fig, a, b = plate(30, "Cosmology   /   Baryon acoustic oscillations",
                      "Recovering the acoustic pattern in matter",
                      "Large-scale flows weaken the oscillations in a simulated matter spectrum. Reconstruction restores their contrast.")
    for ax in (a, b):
        ax.set(xlim=(.03, .12), xticks=[.03, .05, .07, .09, .11], xlabel="Wave number  (Mpc⁻¹)")

    a.axhline(0, color=SOFT, lw=.9)
    a.plot(k, 100*table["initial"], color=INK, lw=1.75, label="Initial")
    a.plot(k, 100*table["evolved"], color=RUST, lw=2, marker="s", markersize=4.4,
           markerfacecolor=RUST, markeredgecolor=PAPER, markeredgewidth=.6, label="Evolved")
    a.plot(k, 100*table["reconstructed"], color=TEAL, marker="o", markersize=6.8, lw=0,
           markerfacecolor=PAPER, markeredgewidth=1.8, label="Reconstructed")
    a.set(title="Oscillations in the power spectrum", ylabel="Power difference from smooth run  (%)",
          ylim=(-11.5, 14.5), yticks=[-10, -5, 0, 5, 10])
    a.legend(loc="upper center", ncol=3, columnspacing=1.4, handlelength=1.6, handletextpad=.45)

    before, after = table["r_evolved"], table["r_reconstructed"]
    b.fill_between(k, before, after, color=TEAL, alpha=.09, linewidth=0)
    b.plot(k, before, color=RUST, lw=2, marker="s", markersize=4.4, markeredgecolor=PAPER, markeredgewidth=.6)
    b.plot(k, after, color=TEAL, lw=2, marker="o", markersize=5.8, markeredgewidth=1.6, markerfacecolor=PAPER)
    b.set(title="Agreement with the initial field", ylabel="Cross-correlation coefficient",
          ylim=(.49, 1.035), yticks=np.arange(.5, 1.01, .1))
    b.text(.111, .912, "Reconstructed", color=TEAL, ha="right", weight="bold", fontsize=10.5)
    b.text(.097, .565, "Evolved", color=RUST, ha="right", weight="bold", fontsize=10.5)
    b.text(.039, .674, f"Mean across {len(k)} bands", fontsize=10.5, color=SOFT)
    b.text(.039, .620, f"{before.mean():.3f}  →  {after.mean():.3f}", fontsize=15, weight="bold", color=INK)
    finish(fig, "reconstruction",
           "Paired simulations  /  64³ particles in a 512 Mpc cube with 14 Mpc smoothing. The smooth run has the same phases and no acoustic oscillations.",
           out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    data = args.build.resolve() / "reconstruction-data"
    data.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_reconstruction"], cwd=data, check=True)
    plots(data, args.output)
