"""Render the astronomy gallery using the C++ example programs. See README.md."""
import argparse
import io
from pathlib import Path
import subprocess

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

PAPER, INK, SUB, RULE = "#faf8f2", "#112e39", "#4d656c", "#d3d9d5"
TEAL, RUST, BLUE, GOLD = "#00756a", "#bc492e", "#475990", "#edab4a"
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
    fig.text(.055, .927, "NOETARIUM    /    ASTRONOMY", color=TEAL, weight="bold", size=11)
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


def resonance(d):
    fig = page("01   /   CELESTIAL MECHANICS", "Three ways to share an orbit",
               "In a frame that turns with the planet, the same 1:1 resonance produces three distinct paths.",
               "Circular restricted three-body model     •     Planet mass fraction 0.0001     •     96 planetary periods     •     Distances in binary separations")
    for i, (name, color) in enumerate(zip(("Tadpole", "Horseshoe", "Quasi-satellite"), (TEAL, RUST, BLUE))):
        a = fig.add_axes((.052 + .307*i, .187, .282, .472), aspect="equal")
        a.set_title(name, loc="left", weight="bold", color=color, size=15, pad=10)
        a.add_patch(plt.Circle((0, 0), 1, fill=False, ls=(0, (3, 4)), color=SUB, lw=1, alpha=.55))
        p = d[d["family"] == i]
        a.plot(p["x"], p["y"], lw=1.05, color=color)
        a.scatter([0], [0], color=GOLD, s=105, zorder=3, edgecolor=INK, lw=.7)
        a.scatter([1], [0], color=INK, s=38, zorder=4)
        a.annotate("Star", (0, 0), (0, -21), textcoords="offset points", ha="center", color=SUB, size=10)
        a.annotate("Planet", (1, 0), (-38 if i == 2 else -10, 10), textcoords="offset points", ha="right", color=INK, size=10)
        a.set(xlim=(-1.22, 1.32), ylim=(-1.15, 1.17), xticks=[-1, 0, 1], yticks=[-1, 0, 1])
    return fig


def imaging(d):
    fig = page("02   /   IMAGE REDUCTION", "Finding stars in an unlabelled field",
               "A simulated exposure contains twelve stars. Eleven determine the plate solution and one tests it.",
               "120 × 96 pixels     •     Pixel-integrated Gaussian, σ = 1.13 pixels     •     One saturated pixel, one sharp hit and two masked pixels")
    a = fig.add_axes((.067, .205, .408, .48))
    a.set_title("Corrected exposure", loc="left", weight="bold", size=14, pad=13)
    m = d["electrons"][d["kind"] == 0].reshape(96, 120)
    a.imshow(np.arcsinh((m-51)/14), origin="lower", cmap="magma", interpolation="nearest", vmin=-1.1, vmax=4.7)
    b = axes(fig, .584, .344, "Centroid minus plate prediction", "Horizontal detector offset  (pixels)", "Vertical offset  (pixels)")
    b.axhline(0, color=SUB, lw=.9)
    b.axvline(0, color=SUB, lw=.9)
    for code, marker, c, name in ((1, "o", TEAL, "Reference"), (2, "D", RUST, "Held out")):
        p = d[d["kind"] == code]
        a.scatter(p["x"], p["y"], s=190, facecolor="none", edgecolor="#83fff1" if code == 1 else "#ffca68",
                  lw=1.45, marker=marker)
        b.scatter(p["dx"], p["dy"], label=name, s=65, color=c, marker=marker, edgecolor=PAPER, lw=.7, zorder=4)
    v = d["kind"] > 0
    lim = max(abs(d["dx"][v]).max(), abs(d["dy"][v]).max()) * 1.4
    b.set(xlim=(-lim, lim), ylim=(-lim, lim))
    b.legend(loc="best", borderpad=.15)
    a.set(xlabel="Detector column", ylabel="Detector row")
    return fig


def constrained(d):
    fig = page("03   /   CISLUNAR FLIGHT", "One missed correction near the Moon",
               "Replanning recovers the reference orbit after a missed first burn, at a cost in total velocity change.",
               "Earth–Moon L₁ Lyapunov orbit     •     24 opportunities to correct     •     3 mm/s per burn, 12 mm/s total     •     Exact state feedback")
    a = axes(fig, .098, .364, "Distance from the reference", "Time  (days)", "Position error  (m)")
    b = axes(fig, .581, .364, "Cumulative velocity change", "Time  (days)", "Total Δv  (mm/s)")
    for key, name, color, marker in (("nominal", "All corrections", TEAL, "o"), ("missed", "First burn missed", RUST, "s")):
        a.semilogy(d["time_days"], d[key+"_m"], color=color, marker=marker, ms=4, label=name)
        b.step(d["time_days"], d[key+"_dv_mps"]*1000, where="pre", color=color)
    b.axhline(12, color=SUB, ls="--", lw=1.2)
    b.text(11.65, 12.22, "Budget", color=SUB, ha="right", size=10)
    a.legend(loc="upper right")
    b.set_ylim(-.3, 13.4)
    a.set_xlim(0, 12)
    b.set_xlim(0, 12)
    return fig


def populations(d):
    fig = page("04   /   STELLAR DYNAMICS", "One gravitational field, three stellar populations",
               "Changing the weight of angular momentum in the distribution changes both density and orbital shape.",
               "Spherical isochrone model     •     GM = 1, scale radius 0.5     •     Unit populations with f ∝ exp[−(Jᵣ + ηL)/0.6]     •     One tangential component")
    a = axes(fig, .095, .37, "Number density", "Radius  (model units)", "Stars per unit volume")
    b = axes(fig, .576, .37, "Velocity anisotropy", "Radius  (model units)", r"$\beta = 1-\sigma_t^2/\sigma_r^2$")
    for eta, color, style in ((.5, BLUE, "--"), (1, TEAL, "-"), (2, RUST, "-.")):
        p = d[d["eta"] == eta]
        a.loglog(p["r"], p["density"], color=color, label=f"η = {eta:g}", ls=style)
        b.semilogx(p["r"], p["beta"], color=color, ls=style)
    a.legend(loc="lower left")
    b.axhline(0, lw=.9, color=SUB, zorder=0)
    b.text(.037, .65, "Radial preference", color=RUST, size=11)
    b.text(.037, -1.15, "Tangential preference", color=BLUE, size=11)
    return fig


def lensing(d):
    fig = page("05   /   COSMIC SHEAR", "How intrinsic alignments affect weak lensing",
               "Correlated galaxy shapes change the predicted spectra even when the underlying matter field stays fixed.",
               "Flat ΛCDM     •     Ωₘ = 0.30, h = 0.70, σ₈ = 0.80     •     Nonlinear alignment amplitude 1.2 at z = 0.62     •     Model spectra")
    a = axes(fig, .103, .358, "Cosmic shear power", "Angular multipole  ℓ", r"$\ell(\ell+1) C_\ell / (2\pi)$")
    b = axes(fig, .571, .367, "Change from intrinsic alignments", "Angular multipole  ℓ", "Relative change  (%)")
    ell = d["ell"]
    for key, label, color, ls in (("GG", "Lensing only", TEAL, "-"), ("EE", "With alignments", RUST, "--")):
        a.plot(ell, ell*(ell+1)*d[key]/(2*np.pi), color=color, ls=ls, label=label)
    for key, baseline, label, color, ls in (("EE", "GG", "Shear × shear", RUST, "--"), ("gE", "gG", "Galaxies × shear", BLUE, "-")):
        b.plot(ell, 100*(d[key]/d[baseline]-1), label=label, color=color, ls=ls)
    b.set_ylim(-6.4, 0)
    a.legend(loc="lower right")
    b.legend(loc="upper right")
    return fig


def coherent(d):
    fig = page("06   /   GRAVITATIONAL WAVES", "Two arrivals from one merger",
               "For GW150914, Livingston peaks first. The joint fit favours a delay of about seven milliseconds.",
               "GWOSC     •     H1 and L1, 4,096 Hz     •     20–600 Hz filter     •     Fixed nonspinning template     •     30.5 solar masses in detector-frame chirp mass")
    a = axes(fig, .087, .37, "Individual matched filters", "Time from GPS 1126259462.300  (ms)", "Signal-to-noise ratio")
    b = axes(fig, .575, .365, "Coherent response", "Hanford minus Livingston delay  (ms)", "Network signal-to-noise ratio")
    t = (d["time"] - 15.3) * 1000
    for k, label, col, style in (("h1", "Hanford", TEAL, "-"), ("l1", "Livingston", RUST, "--")):
        a.plot(t, d[k], label=label, color=col, ls=style)
        j = d[k].argmax()
        a.scatter(t[j], d[k][j], s=55, color=col, zorder=3, edgecolor=PAPER)
    a.legend(loc="upper left", fontsize=10)
    a.set_ylim(0, 22)
    a.set_xlim(t.min(), t.max())
    j = d["network"].argmax()
    x, y = d["delay"][j], d["network"][j]
    b.plot(d["delay"], d["network"], color=BLUE)
    b.vlines(x, 0, y, ls=":", lw=1.6, color=BLUE)
    b.scatter(x, y, s=55, color=BLUE, zorder=3, edgecolor=PAPER)
    b.annotate(f"{x:.2f} ms   /   SNR {y:.2f}", (x, y), (-17, -1), ha="right", va="center",
               textcoords="offset points", color=BLUE, weight="bold", fontsize=11)
    b.set_ylim(0, 27)
    b.set_xlim(-10.05, 10.05)
    return fig



if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("names", nargs="*")
    args = parser.parse_args()
    examples = [resonance, imaging, constrained, populations, lensing, coherent]
    if set(args.names) - {example.__name__ for example in examples}:
        parser.error("Unknown figure name")
    for example in examples:
        name = example.__name__
        if args.names and name not in args.names:
            continue
        program = args.build.resolve() / ("figure_" + name)
        raw = subprocess.check_output([program], text=True)
        data = np.genfromtxt(io.StringIO(raw), names=True, delimiter=",")
        fig = example(data)
        path = OUTPUT / f"astronomy-{name}.png"
        fig.savefig(path, dpi=140)
        plt.close(fig)
        print(path)
