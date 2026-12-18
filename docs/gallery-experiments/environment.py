"""Render air monitoring design, simulated Freetown flood losses and a staged adaptation example."""
import argparse
from pathlib import Path
import subprocess

from render import ROOT, INK, PAPER, SOFT, TEAL, RUST, OCEAN, plate, finish, np
from matplotlib.colors import LinearSegmentedColormap


def stations(data, points, average, out):
    best = data[data["gain"].argmax()]
    fig, *axes = plate(40, "Air quality   /   Monitoring networks", "Where would one more monitor help?",
                       f"A station at the star would cut the variance of the population mean by {100 * best['gain']:.0f}%"
                       ". Dots mark existing sites.", 3)
    fig.subplots_adjust(wspace=.16, left=.084, right=.956, top=.698, bottom=.302)
    colors = LinearSegmentedColormap.from_list("field", [INK, "#216898", "#22977e", "#d3dc8c", "#ffeab1"])
    for ax, key, scale, title, label in zip(
            axes, ["concentration", "sd", "gain"], [1, 1, 100],
            ["Estimated fine particles", "Local uncertainty", "Value of a new site"],
            ["PM₂.₅  (μg/m³)", "Standard deviation  (μg/m³)", "Reduction in variance  (%)"]):
        ax.grid(False)
        ax.set_aspect("equal")
        z = scale * data[key].reshape(41, 61)
        field = ax.pcolormesh(data["x"].reshape(41, 61), data["y"].reshape(41, 61),
                              z, shading="nearest", cmap=colors, rasterized=True)
        ax.scatter(points["x"], points["y"], s=30, c=PAPER, edgecolor=INK, linewidth=.9)
        ax.set(xlim=(0, 6), ylim=(0, 4), xticks=[0, 2, 4, 6], yticks=[0, 2, 4], title=title)
        box = ax.get_position()
        colorbar = fig.colorbar(field, cax=fig.add_axes([box.x0 + .013, .238, box.width - .026, .018]),
                                orientation="horizontal")
        colorbar.set_label(label, fontsize=10, labelpad=4)
        colorbar.ax.tick_params(labelsize=9)
    axes[0].set_ylabel("North  (km)")
    axes[-1].scatter(best["x"], best["y"], marker="*", s=215, c=RUST, edgecolor=PAPER, linewidth=.9)
    finish(fig, "monitoring",
           f"Synthetic city  /  East and north in kilometres. Population mean {float(average['concentration']):.2f} μg/m³."
           " The new site targets uncertainty where many people live.", out)


def losses(data, out):
    n = len(data)
    tail = data[n // 100 - 1]
    share = tail["share"] * 100
    fig, a, b = plate(41, "Climate risk   /   Freetown, Sierra Leone", "A few years account for half the damage",
                      f"In a catalogue of {n:,} simulated years, the worst 1% contribute {share:.1f}% of total flood loss.")
    a.set_xscale("log")
    a.plot(data["period"], data["total"] / 1e6, color=OCEAN)
    a.set(title="Annual aggregate loss", ylabel="Loss  (million US dollars)",
          xlabel="Return period  (years, log scale)", xlim=(5, 10000), ylim=(0, 145))
    a.set_xticks([10, 100, 1000, 10000], ["10", "100", "1,000", "10,000"])
    a.scatter(100, tail["total"] / 1e6, color=RUST, zorder=4)
    a.annotate(f"At 100 years\nAll events   {tail['total']/1e6:.2f} M\nLargest       {tail['largest']/1e6:.2f} M",
               (100, tail["total"] / 1e6), xytext=(9, 76), color=INK,
               arrowprops=dict(arrowstyle="-", color=SOFT, shrinkA=6, shrinkB=5), fontsize=10.5)
    x = np.r_[0, data["rank"] * 100 / n]
    y = np.r_[0, data["share"] * 100]
    b.fill_between(x, y, where=x <= 1, color=RUST, alpha=.13)
    b.plot(x, y, color=TEAL)
    b.plot([0, 1, 1], [share, share, 0], color=RUST, ls=":", lw=1.4)
    b.scatter(1, share, color=RUST, zorder=4)
    b.text(1.5, share - 4, f"{share:.1f}%", color=RUST, weight="bold")
    b.text(6.5, 32, f"Average annual loss\nUS$ {data['total'].mean():,.0f}", color=SOFT)
    b.set(title="Cumulative share of all losses", xlabel="Worst years included  (%)",
          ylabel="Share of loss  (%)", xlim=(0, 18), ylim=(0, 105), xticks=[0, 3, 6, 9, 12, 15, 18])
    finish(fig, "freetown", "World Bank and JBA Risk Management  /  Freetown Flood Risk Assessment  /  CC BY 4.0"
           "     •     Annual losses recomputed from the area table.", out)


def pathways(times, costs, out):
    fig, a, b = plate(42, "Adaptation   /   Decisions under uncertainty", "Build now or wait for a signal?",
                      "A staged plan starts with 25 cm of protection. Two consecutive years of at least 1 °C warming trigger 30 cm more.")
    colors = [RUST, OCEAN, TEAL]
    labels = ["Maintain", "Build in full", "Stage"]
    severe = times[times["scenario"] == 2]
    staged = severe[severe["plan"] == 2]
    start = staged[staged["commit"] == 1]["year"][-1]
    delivery = staged[staged["level"] == 2]["year"][0]
    a.axvspan(start, delivery, color="#ebe5d4")
    a.axhline(staged["target"][0], color=SOFT, ls=":", lw=1.1)
    a.text(27.8, 2.12, "Target", ha="right", color=SOFT, fontsize=10)
    for i, (color, label) in enumerate(zip(colors, labels)):
        series = severe[severe["plan"] == i]
        a.step(series["year"], series["days"], where="post", color=color,
               ls="--" if i == 2 else "-", label=label, lw=2.5 if i == 1 else 2)
        future = costs[costs["plan"] == i]
        b.bar(future["scenario"] + .24 * (i - 1), future["total"] / 1e6, width=.22, color=color, label=label)
    a.annotate(f"Construction\nYears {start:.0f}–{delivery-1:.0f}", (start + 1, 1.55), xytext=(12, 1.35),
               arrowprops=dict(arrowstyle="-", color=SOFT), color=SOFT, fontsize=10)
    a.set(title="Interruption under high forcing", xlabel="Year", ylabel="Worst group  (expected days per year)",
          xlim=(1, 30), ylim=(0, 4.15), xticks=[1, 5, 10, 15, 20, 25, 30])
    b.set(title="Investment, operations and residual loss", xlabel="Step in radiative forcing  (W/m²)",
          ylabel="Present value  (million dollars)", xticks=[0, 1, 2], xticklabels=["0", "1.85", "3.70"], ylim=(0, 14))
    b.legend(loc="upper left", fontsize=9.5)
    finish(fig, "pathways", "Synthetic futures  /  Annual observations, three years to build the second stage and 3% real discounting."
           " Service days are counted separately.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--cache", type=Path, default=ROOT / "data/cache")
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    folder = args.build.resolve() / "environment-data"
    folder.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_environment", args.cache.resolve()], cwd=folder, check=True)

    def table(name):
        return np.genfromtxt(folder / f"{name}.csv", delimiter=",", names=True)

    stations(table("surface"), table("instruments"), table("average"), args.output)
    losses(table("freetown"), args.output)
    pathways(table("interruptions"), table("costs"), args.output)
