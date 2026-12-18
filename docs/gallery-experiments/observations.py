"""Reproduce the Melbourne observation and synthetic forest and GIS plates."""
import argparse
from pathlib import Path
import subprocess
import sys

from matplotlib.colors import LinearSegmentedColormap
from matplotlib.patches import Rectangle

from render import ROOT, INK, PAPER, SOFT, TEAL, RUST, OCEAN, plate, finish, np


def scene(data, out):
    ok = data["clear"].astype(bool)
    green = data["ndvi"].reshape(128, 128)
    fig, a, b = plate(43, "Satellite observation   /   Melbourne", "What remains after the quality mask?",
                      f"Of {len(data):,} Sentinel-2 footprints, {ok.sum():,} pass the screen."
                      f" Their mean vegetation index is {np.nanmean(green):.3f}.")
    fig.subplots_adjust(left=.105, right=.872, wspace=.12)
    colors = LinearSegmentedColormap.from_list(
        "ndvi", ["#133566", "#2c7fbc", "#ede4cf", "#ccbf62", "#3c9a5c", "#004338"])
    colors.set_bad("#c1c7ce")
    # Reflectance stretch for display only. The C++ indices use unstretched calibrated bands.
    rgb = np.column_stack([data[k] for k in ("red", "green", "blue")]).reshape(128, 128, 3)
    a.imshow(np.sqrt(np.clip(rgb / .24, 0, 1)), extent=(0, 2.56, 0, 2.56), interpolation="nearest")
    field = b.imshow(green, extent=(0, 2.56, 0, 2.56), cmap=colors,
                     vmin=-.6, vmax=.95, interpolation="nearest")
    for ax, label in zip([a, b], ["Visible bands before screening", "Vegetation index after screening"]):
        ax.set(title=label, xticks=[0, 1, 2], yticks=[0, 1, 2], xlabel="East  (km)")
        ax.grid(False)
    a.set_ylabel("North  (km)")
    box = b.get_position()
    bar = fig.colorbar(field, cax=fig.add_axes([box.x1 + .025, box.y0, .014, box.height]))
    bar.set_label("NDVI", labelpad=6)
    finish(fig, "sentinel", "Contains modified Copernicus Sentinel data (2020)  /  16 March, 20 m pixels."
           " Grey indicates excluded observations. Distances start at the southwest corner.", out)


def forest_grid(samples, out):
    fig, *axes = plate(44, "Urban forest   /   Melbourne", "Changing the grid moves the cluster",
                       "Red outlines mark the strongest cluster of trees with an assessed useful life under ten years.", 3)
    fig.subplots_adjust(left=.085, right=.96, bottom=.259, top=.686, wspace=.13)
    for j, (ax, t, width, title) in enumerate(zip(axes, samples, [250, 250, 500],
                                                ["250 m cells", "Grid shifted by 125 m", "500 m cells"])):
        x = (t["easting"] - 315000) / 1000
        y = (t["northing"] - 5808000) / 1000
        selected = t["selected"].astype(bool)
        frac = np.divide(t["short"], t["known"], out=np.zeros(len(t)), where=t["known"] > 0)
        colors = LinearSegmentedColormap.from_list("marked", ["#dbe2e2", "#6c9eb0", "#203969"])
        delta = width / 1000
        for a, b, r, known in zip(x, y, frac, t["known"]):
            ax.add_patch(Rectangle((a - delta / 2, b - delta / 2), delta, delta,
                                   color=colors(min(1., r / .08)) if known else "#c6b58f", linewidth=0))
        chosen = {(a, b) for a, b in zip(x[selected], y[selected])}
        for a, b in sorted(chosen):
            for dx, dy in [(-1, 0), (0, -1), (1, 0), (0, 1)]:
                if (a + delta * dx, b + delta * dy) in chosen:
                    continue
                h = delta / 2
                ax.plot([a + h * (dx - dy), a + h * (dx + dy)],
                        [b + h * (dy + dx), b + h * (dy - dx)], color=RUST, lw=1.9)
        ax.grid(False)
        ax.set(title=title, xlim=(-.2, 8.8), ylim=(.2, 9.6), xticks=[0, 2, 4, 6, 8],
               yticks=[2, 4, 6, 8], aspect="equal")
        ax.tick_params(labelsize=9.3)
        ax.set_xlabel(f"{t['short'][selected].sum():,.0f} of {t['known'][selected].sum():,.0f} labelled trees",
                      color=RUST, weight="bold")
        if not j:
            ax.set_ylabel("North  (km)")
    fig.text(.52, .135, "Darker blue means a higher share in the shortest class (0–8% or more). Tan cells lack labels.",
             ha="center", color=SOFT, fontsize=10)
    finish(fig, "tree-grid", "City of Melbourne  /  Urban Forest, CC BY 4.0. East and north from MGA zone 55 (315,000, 5,808,000 m)."
           " Street and park totals held separately.", out)


def biomass(points, samples, out):
    fig, a, b = plate(45, "Forest inventory   /   Airborne lidar", "How much does a canopy map help?",
                      "Six pairs of field plots can be sampled on one hectare. Using the map reduces the spread between estimates.")
    a.plot([0, 190], [0, 190], color=SOFT, ls=":", lw=1.4)
    for ex, color, marker, label in [(0, OCEAN, "o", "Held-out block"), (1, RUST, "D", "External plots")]:
        r = points[points["external"] == ex]
        a.scatter(r["truth"], r["prediction"], s=43, color=color, edgecolor=PAPER, marker=marker, label=label)
    a.set(title="Predicting aboveground biomass", xlim=(-5, 196), ylim=(-5, 196),
          xlabel="Field measurement  (Mg/ha)", ylabel="Lidar prediction  (Mg/ha)")
    a.legend(loc="upper left")
    x = np.arange(len(samples))
    b.axhline(samples["known"][0], color=INK, ls=":", lw=1.6)
    b.vlines(x, samples["direct"], samples["corrected"], color="#a7b8b6", lw=2)
    for key, color, label in [("direct", OCEAN, "Plots only"), ("corrected", TEAL, "Map + residuals")]:
        b.scatter(x, samples[key], color=color, s=48, label=label, zorder=4)
    b.set(title="Total stock from each pair", xticks=x, xticklabels=[f"{int(i)}+{int(j)}" for i, j in zip(samples["i"], samples["j"])],
          xlim=(-.5, 5.5), ylim=(0, 136), xlabel="Pair of plots sampled", ylabel="Aboveground stock  (Mg)")
    b.text(3.5, 44, f"Full stock\n{samples['known'][0]:.2f} Mg", color=INK, fontsize=9.5, ha="center", va="top")
    b.legend(loc="upper center", ncol=2)
    finish(fig, "forest-stock", "Synthetic lidar and field plots  /  Each external plot covers 0.25 ha."
           " Averaged over every pair, both estimates recover the known total.", out)


def overlap(cells, series, out):
    chosen = series[series["edge"] == 400][0]
    fig, a, b = plate(46, "GIS   /   Flood exposure", "Which residents are inside both boundaries?",
                      f"The district covers half a population cell and water covers 48%. Their overlap contains"
                      f" {chosen['exact']:.0f} of the 1,000 residents.")
    wet = cells["level"] >= .5
    a.grid(False)
    for x, y, flood in zip(cells["x"], cells["y"], wet):
        a.add_patch(Rectangle((x - 100, y - 100), 200, 200, fc="#abc9e6" if flood else "#e8e5d9", ec=PAPER))
        if flood:
            y0 = np.linspace(y - 100, y + 100, 201)
            a.fill_betweenx(y0, x - 100, np.clip(400 + .2 * y0, x - 100, x + 100), color=TEAL, lw=0)
    a.plot([400, 600], [0, 1000], color=INK)
    a.text(160, 540, "District", color=INK, ha="center", weight="bold")
    a.text(809, 534, "Flooded", color=OCEAN, ha="center", weight="bold")
    a.text(367, 699, "Both", color=PAPER, ha="center", weight="bold")
    a.set(title="Western district, eastern flood", aspect="equal", xlim=(0, 1000), ylim=(0, 1000),
          xlabel="East  (m)", ylabel="North  (m)", xticks=[0, 250, 500, 750, 1000])
    for key, label, color, ls in [("product", "Multiply fractions", RUST, "--"), ("exact", "Intersect areas", TEAL, "-")]:
        b.plot(series["residents"], series[key], color=color, ls=ls, label=label)
        b.scatter(chosen["residents"], chosen[key], color=color, zorder=4)
        b.text(415 if key == "product" else 533, chosen[key] + (28 if key == "product" else -32), f"{chosen[key]:.0f}", color=color, weight="bold")
    b.legend(loc="upper left")
    b.set(title="Move the boundary to the east", xlabel="Residents in district", ylabel="Exposed residents in district",
          xlim=(0, 1000), ylim=(-10, 510))
    finish(fig, "overlay", "Synthetic square kilometre  /  Uniform population within the cell. Flooded means at least 0.5 m deep."
           " The exact result still depends on that density assumption.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--geography", type=Path, default=ROOT / "build/geography")
    parser.add_argument("--cache", type=Path, default=ROOT / "data/cache")
    parser.add_argument("--imagery-cache", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    folder = args.build.resolve() / "observations-data"
    folder.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_observations"], cwd=folder, check=True)
    domain = ROOT / "domains/geography"
    subprocess.run([sys.executable, domain / "remote_sensing/tests/validate_scene.py",
                    args.geography / "remote_sensing/check_geography_remote_sensing",
                    "--cache", args.imagery_cache or folder, "--output", folder / "sentinel.csv"], check=True)

    def table(name):
        return np.genfromtxt(folder / f"{name}.csv", delimiter=",", names=True)

    grids = []
    for name, options in [("trees", []), ("shifted", ["--shift"]), ("coarse", ["--spacing", "500"])]:
        subprocess.run([sys.executable, domain / "scan/tests/validate_trees.py",
                        args.geography / "scan/check_geography_scan", "--cache", args.cache,
                        "--output", folder / f"{name}.csv", *options], check=True)
        grids.append(table(name))
    scene(table("sentinel"), args.output)
    forest_grid(grids, args.output)
    biomass(table("biomass"), table("samples"), args.output)
    overlap(table("depth"), table("district"), args.output)
