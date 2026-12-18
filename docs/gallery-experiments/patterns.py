"""Render six experiments on periods, packing, charge, velocities and growth."""
import argparse
from pathlib import Path
import subprocess

from matplotlib.collections import LineCollection, PolyCollection
from matplotlib.colors import LinearSegmentedColormap, TwoSlopeNorm
from matplotlib.ticker import ScalarFormatter

from render import ROOT, INK, PAPER, TEAL, OCEAN, RUST, PURPLE, SOFT, plate, finish, np


def plots(data, out):
    def table(name):
        return np.genfromtxt(data / f"{name}.csv", names=True, delimiter=",")

    fig, a, b = plate(20, "Botany   /   Phyllotaxis", "A small change in angle breaks the spokes",
                      "Place 377 sites in equal-area bands on a spherical cap. Only the turn between successive sites changes.")
    sites = table("flower")
    colors = LinearSegmentedColormap.from_list("ripening", [INK, TEAL, "#dfb339", RUST])
    for i, ax in enumerate((a, b)):
        t = sites[sites["model"] == i]
        angle = np.degrees(t["angle"][0])
        name = "Five turns in 13 steps" if not i else "Golden angle"
        ax.set_title(f"{name}   ·   {angle:.2f}°")
        ax.set_aspect("equal")
        ax.set_axis_off()
        ax.set(xlim=(-1., 1.), ylim=(-1., 1.))
        u = np.linspace(0, 2*np.pi, 500)
        ax.plot(np.cos(u)*np.sin(1.15), np.sin(u)*np.sin(1.15), lw=.6, c="#aabdc4")
        ax.scatter(t["x"], t["y"], s=33, c=t["index"], cmap=colors, edgecolors=PAPER, lw=.4)
        ax.text(.5, -.062, f"Closest pair   {min(t['spacing']):.4f} radii", color=SOFT, ha="center", transform=ax.transAxes)
    finish(fig, "spirals", "Top view  /  Colour follows placement from centre to rim. Distances use all three coordinates on the cap.", out)

    fig, a, b = plate(21, "Geometry   /   Harmonic forms", "Two loops open a torus into a chart",
                      "Each triangle keeps its colour across the cut. The fraction of total area it occupies changes under the map.")
    t = table("ring")
    xyz = np.column_stack((t["x"],t["y"],t["z"])).reshape(-1,3,3)
    uv = np.column_stack((t["u"],t["v"])).reshape(-1,3,2)
    ratio = t["ratio"][::3]
    colors = LinearSegmentedColormap.from_list("area", [OCEAN, "#70bcbc", "#fbebbb", "#e2934d", "#a32925"])
    color = colors(TwoSlopeNorm(1, vmin=ratio.min(), vmax=ratio.max())(ratio))
    angle = np.radians(43)
    xy = np.stack((xyz[:,:,0], np.sin(angle)*xyz[:,:,1]+np.cos(angle)*xyz[:,:,2]), axis=-1)
    depth = np.cos(angle)*xyz[:,:,1]-np.sin(angle)*xyz[:,:,2]
    order = np.argsort(-depth.mean(1))
    a.add_collection(PolyCollection(xy[order], facecolors=color[order], edgecolors="#24394280", linewidth=.24))
    a.autoscale_view()
    a.set_aspect("equal")
    a.set_axis_off()
    b.set(xlim=(0, 1), ylim=(0, 1), xlabel="First period", ylabel="Second period", xticks=[0,.25,.5,.75,1])
    b.grid(False)
    for du in (-1,0,1):
        for dv in (-1,0,1):
            shifted = uv + [du,dv]
            show = ((shifted.max(1)>=0) & (shifted.min(1)<=1)).all(1)
            b.add_collection(PolyCollection(shifted[show], facecolors=color[show], edgecolors="#24394277", linewidth=.25))
    a.set_title("Closed surface")
    b.set_title("Periodic coordinates")
    fig.text(.27, .18, "Smaller area share", color=OCEAN, ha="right", fontsize=10)
    fig.text(.31, .18, "Larger area share", color=RUST, ha="left", fontsize=10)
    fig.text(.29, .18, "→", color=SOFT, ha="center", fontsize=11)
    finish(fig, "periods", "Harmonic coordinates  /  Join opposite sides of the chart. The two period axes are shown at different plotting scales.", out)

    fig, a, b = plate(22, "Chemistry   /   Overlapping double layers", "Changing one wall reverses the force",
                      "Two planar walls face a 10 mM monovalent electrolyte. The right wall is held at either +40 or −40 mV.")
    t, f = table("slit"), table("force")
    for key, name, force, color in [("equal", "Equal potentials", "Repulsion", TEAL),
                                     ("opposite", "Opposite potentials", "Attraction", RUST)]:
        a.plot(t["x"], t[key], label=name, c=color)
        b.semilogy(f["width"], np.abs(f[key]), label=force, c=color)
    a.axhline(0, color=INK, lw=.85)
    a.set(xlim=(0, 8), ylim=(-47, 49), xlabel="Distance from left wall  (nm)", ylabel="Potential  (mV)", title="Inside an 8 nm gap")
    a.legend(loc="lower left")
    b.set(xlim=(2,16), yticks=[1, 3, 10, 30, 100, 300], xlabel="Gap width  (nm)", ylabel="Pressure magnitude  (kPa)",
          title="Force per unit area")
    b.yaxis.set_major_formatter(ScalarFormatter())
    b.legend(loc="upper right")
    b.axvline(8, lw=1, ls="--", c=SOFT)
    finish(fig, "walls", "Poisson–Boltzmann equilibrium  /  The dashed line marks the gap on the left. Pressure magnitudes use a logarithmic scale.", out)

    fig, a, b = plate(23, "Stellar dynamics   /   Phase space", "Which orbits can support a galaxy?",
                      "Three populations share a Plummer density. A strong preference for radial orbits makes one model impossible.")
    t = table("velocities")
    for key, name, color in [("isotropic", "Isotropic", OCEAN), ("radial", "Radial bias", TEAL), ("invalid", "Excessive bias", RUST)]:
        a.plot(t["q"], t[key], c=color, label=name)
    a.axhline(0, c=INK, lw=.9)
    a.fill_between(t["q"], t["invalid"], 0, where=t["invalid"]<0, color=RUST, alpha=.3)
    a.set(xlim=(0,1), ylim=(-.06,.17), xlabel="Effective binding energy  Q", ylabel="Phase-space density", title="Distribution of orbits")
    a.legend(loc="upper left")
    a.annotate("Negative density", (.975, -.031), (.42, -.042), fontsize=10, color=RUST,
               arrowprops=dict(arrowstyle="->", lw=1, color=RUST))
    for key, name, color, style in [("los","Sightline", TEAL,"-"), ("r","Sky radial", OCEAN,"--"), ("t","Sky tangential", PURPLE,":")]:
        b.plot(t["v"], t[key], color=color, label=name, ls=style)
    b.set(xlim=(-1.3,1.3), ylim=(0,1.48), xlabel="Velocity component", ylabel="Probability density", title="Moderate radial bias")
    b.legend(loc="upper right", fontsize=9)
    finish(fig, "orbits", "GM = a = 1  /  Anisotropy radii are ∞, 1.3 and 0.65. The three velocity profiles at projected radius 0.8 each integrate to one.", out)

    fig, a, b = plate(24, "Quantum dynamics   /   Open oscillators", "More photons can mean less entanglement",
                      "Two coupled oscillators start in vacuum. Each exchanges energy with a squeezed reservoir at the same phase.")
    t = table("squeezing")
    for r, color in zip(np.unique(t["r"]), [OCEAN, TEAL, RUST]):
        part = t[t["r"] == r]
        for ax, key in [(a, "excitation"), (b, "entanglement")]:
            ax.plot(part["t"],part[key], color=color, label=f"r = {r:.2f}")
    a.set(xlim=(0,12), ylim=(0,.12), xlabel="Time", ylabel="Mean photon number", title="Occupation of either mode")
    b.set(xlim=(0,12), ylim=(0,None), xlabel="Time", ylabel="Logarithmic negativity  (bits)", title="Entanglement of the pair")
    a.legend(loc="center right")
    finish(fig, "oscillators", "Gaussian Lindblad model  /  The squeezing parameter r varies. The coupling rate is 0.7 and the loss rate is 0.5 in inverse time units.", out)

    fig, a, b = plate(25, "Algebra   /   Word growth", "How many points are twelve steps away?",
                      "Use two generators and their inverses. Allowing the moves to commute identifies words with the same endpoint.")
    t = table("lattice")
    edges = []
    points = set(zip(t["x"],t["y"]))
    for x, y in points:
        for right in [(x+1,y), (x,y+1)]:
            if right in points:
                edges.append([(x,y),right])
    a.set_aspect("equal")
    a.set_axis_off()
    a.add_collection(LineCollection(sorted(edges), color="#acbabf", linewidth=1))
    a.scatter(t["x"], t["y"], c=t["length"], cmap=colors, s=76, edgecolors=INK, lw=.7, zorder=3)
    a.set(xlim=(-5.5,5.5), ylim=(-5.5,5.5), title="First five shells of the square lattice")
    a.annotate("20 at distance 5", (3,2), (1.6,4.25), fontsize=10, color=RUST, ha="left",
               arrowprops=dict(arrowstyle="->",color=RUST,shrinkB=6))
    t = table("words")
    for key, name, c in [("free","Free group", RUST),("lattice","Square lattice", OCEAN)]:
        b.semilogy(t["length"], t[key], marker="o", ms=4, c=c, label=name)
        b.text(12.25, t[key][-1], f"{t[key][-1]:,.0f}", va="center", color=c, weight="bold", fontsize=10)
    b.set(xlim=(0,14.7), ylim=(.8,2e6), xticks=np.arange(0,13,2), xlabel="Shortest word length", ylabel="Elements at this length",
          title="Growth with and without commutation")
    b.legend(loc="upper left")
    finish(fig, "growth", "Exact counts  /  Each colour on the left is a distance from the centre. The right panel counts elements at exactly each length.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    data = args.build.resolve() / "patterns-data"
    data.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_patterns"], cwd=data, check=True)
    plots(data, args.output)
