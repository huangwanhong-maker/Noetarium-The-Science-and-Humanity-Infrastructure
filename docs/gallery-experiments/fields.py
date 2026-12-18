"""Render section 66 from the four deterministic C++ experiments."""
import argparse
from pathlib import Path
import subprocess

from render import ROOT, INK, TEAL, OCEAN, RUST, SOFT, plate, finish, np


def plots(data, out):
    def table(name):
        return np.genfromtxt(data / f"{name}.csv", delimiter=",", names=True)

    fig, a, b = plate(10, "Arithmetic tensor geometry", "When the cut ranks agree",
                      "A shared diagonal and the little Coppersmith–Winograd tensor have equal matrix ranks across every cut.")
    t = table("labels")
    x = t["bits"]
    a.plot(x, t["diagonal"], color=TEAL, marker="o", ms=3.7, label="Diagonal cost")
    a.plot(x, t["wires"], color=RUST, ls="--", label="Three-wire upper bound")
    a.set(title="A 3–4–5 triangle", ylabel="Weighted length", ylim=(0, 126))
    a.legend(loc="upper left")
    positive = t["gap"] > 0
    b.bar(x, t["gap"], color=np.where(positive, TEAL, "#a3b2bc"), width=.73)
    b.axhline(0, color=INK, lw=1)
    b.set(title="Diagonal cost minus upper bound", ylabel="Certified gap  (weighted length)", ylim=(-7, 12))
    b.annotate("First positive gap\nat d = 1,024", xy=(10, t["gap"][9]), xytext=(3, 5),
               color=INK, arrowprops=dict(arrowstyle="->", color=SOFT))
    for ax in (a, b):
        ax.set(xlim=(.4, 20.7), xticks=[1, 5, 10, 15, 20], xlabel="Bits per shared index  (log₂ d)")
    finish(fig, "labels", "OpenAI preprint, December 2026  /  A positive gap rules out the proposed restriction under Theorem 1.1. Other cases are inconclusive.", out)

    fig, a, b = plate(11, "Open quantum dynamics", "Light from a single emitter",
                      "An incoherently pumped two-level system must be excited again before it can emit a second photon.")
    t = table("counts")
    a.semilogx(t["time"], t["g2"], color=OCEAN)
    a.axhline(1, lw=1.3, ls=":", color=INK)
    a.set(xlabel="Delay  (time units)", ylabel="Normalized intensity correlation  g⁽²⁾", title="Recovery after emission", ylim=(-.03, 1.09))
    b.semilogx(t["time"], t["ideal"], color=TEAL, label="100% efficiency")
    b.semilogx(t["time"], t["partial"], color=RUST, ls="--", label="35% efficiency")
    b.axhline(1, color=INK, ls=":", lw=1.3, label="Poisson limit")
    b.set(xlabel="Counting interval  (time units)", ylabel="Count variance / mean", title="Missed photons weaken the effect", ylim=(.5, 1.04))
    b.legend(loc="lower left")
    for ax in (a, b):
        ax.set_xlim(.01, 100)
    finish(fig, "counts", "Steady state  /  Emission rate 1.3 and pump rate 0.6 per time unit. Only the emission channel is monitored.", out)

    fig, a, b = plate(12, "Molecular polarization", "How two induced dipoles interact",
                      "Two sites carry opposite charges. Their induced dipoles respond to the charges and to one another.")
    t = table("dipoles")
    a.plot(t["r"], t["direct"], color=RUST, ls="--", label="Direct response")
    a.plot(t["r"], t["mutual"], color=TEAL, label="Mutual response")
    a.set(title="Energy from induction", ylabel="Induction energy  (kJ/mol)")
    b.plot(t["r"], t["parallel"], color=OCEAN, label="Along the pair axis")
    b.plot(t["r"], t["perpendicular"], color=RUST, ls="--", label="Across the pair axis")
    b.axhline(1., color=SOFT, ls=":", lw=1.2)
    b.set(title="Response to a uniform field", ylabel="Polarizability / isolated sum")
    for ax in (a, b):
        ax.set(xlim=(.12, .48), xlabel="Separation  (nm)")
        ax.legend(loc="lower right")
    finish(fig, "dipoles", "Illustrative sites in vacuum  /  Charges ±0.5 e, polarizabilities 0.0013 nm³ each, Thole damping parameter 0.39. No repulsive potential.", out)

    fig, a, b = plate(13, "Spin-2 fields on the sky", "A sky mask can mix E and B power",
                      "A pure E signal passes through a common beam and two weighted polar caps. The calculation uses ensemble means.")
    t = table("mask")
    a.plot(t["ell"], t["ee"], color=OCEAN, label="Masked E")
    a.plot(t["ell"], t["bb"], color=RUST, label="Masked B")
    a.set(title="Power measured on part of the sky", ylabel="Pseudo power", ylim=(-.01, .48))
    b.plot(t["ell"], t["bb"], ls="--", color=RUST, label="Masked B")
    for j, (left, right) in enumerate(zip([2, 6, 13, 24], [6, 13, 24, 36])):
        y = t["corrected_b"][left - 2]
        b.plot([left, right - .5], [y, y], color=TEAL, lw=4, solid_capstyle="butt", label=None if j else "Corrected B band")
        b.axvline(left, color=SOFT, ls=":", lw=.7)
    b.set(title="After correcting the coupling", ylabel="B power", ylim=(-.01, .10))
    for ax in (a, b):
        ax.set(xlim=(1.5, 36), xlabel="Multipole  ℓ", xticks=[2, 6, 13, 24, 35])
        ax.legend(loc="upper right")
    finish(fig, "mask", "Synthetic input  /  E power equals one from ℓ = 2 through 35. Correction recovers zero mean B power. Individual skies still fluctuate.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    data = args.build.resolve() / "fields-data"
    data.mkdir(parents=True, exist_ok=True)
    args.output.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_fields"], cwd=data, check=True)
    plots(data, args.output)
