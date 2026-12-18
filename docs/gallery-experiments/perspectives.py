"""Observation geometry, spatial decisions and validation on withheld data."""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from matplotlib.collections import PolyCollection
from matplotlib.colors import ListedColormap, LinearSegmentedColormap
from matplotlib.patches import Patch
from matplotlib.ticker import NullLocator, PercentFormatter
from render import ROOT, INK, SOFT, TEAL, RUST, OCEAN, PURPLE, PAPER, np, plate, finish


def diffusion(t, out):
    fig, a, b = plate(81, "Spatial dynamics   /   Diffusion",
                      "What a spatial average can miss",
                      "Two sites fluctuate around a steady state. As the second diffusivity approaches 1, the difference between sites decays slowly.")
    x = t["d"]
    for key, color, label in [("contrast", RUST, "Half the difference"), ("mean", OCEAN, "Spatial mean")]:
        a.semilogy(x, t[key], color=color, label=label)
    a.set(xlabel="Second diffusivity", ylabel="Stationary variance", xlim=(.5, 1), ylim=(1, 1200),
          title="Which observation sees the change?")
    a.legend(loc="upper left")
    for key, color, label in [("known", TEAL, "Known baselines"), ("unknown", PURPLE, "Unknown baselines")]:
        b.semilogy(x[1:], t[key][1:], color=color, label=label)
    b.set(xlabel="Second diffusivity", ylabel="Expected log likelihood ratio  (nats)", xlim=(.5, 1),
          ylim=(.001, 2000), title="Evidence from six pairs of readings")
    b.legend(loc="upper left")
    finish(fig, "contrast-mode", "Simulated design   /   Compare each model with diffusivity 0.5. Separate unknown "
           "baselines remove much of the slow contrast.", out)


def bending(t, v, out):
    fig, a, b = plate(82, "Surface geometry   /   A circular torus",
                      "The same vertices can give different bending energies",
                      "A change in triangle diagonals redistributes the area assigned to each vertex. Mean curvature depends on this local area.")
    phi = v["column"]*360/32
    left = v["row"] == 0
    right = v["row"] == 1
    a.plot(phi[left], v["dual"][left], color=TEAL, label="Circumcentric", lw=2)
    a.scatter(phi[left], v["alternating"][left], color=PURPLE, label="Barycentric, row 1", s=24)
    a.scatter(phi[right], v["alternating"][right], color=RUST, label="Barycentric, row 2", s=27, marker="x")
    a.set(title="Two adjacent rows, alternating diagonals", xlabel="Angle around the tube  (degrees)",
          ylabel="Twice mean curvature  (inverse length)", xlim=(-10, 360), xticks=[0, 90, 180, 270, 360], ylim=(-2.4, 2.5))
    a.legend(loc="lower left", fontsize=9)
    n = t["n"]
    b.axhline(2*np.pi**2, color=SOFT, ls=":", lw=1.3)
    for key, label, col, marker in [("alternating", "Barycentric, alternating", RUST, "o"),
                                    ("uniform", "Barycentric, uniform", OCEAN, "s"),
                                    ("dual", "Circumcentric, either", TEAL, "+")]:
        b.plot(n, t[key], label=label, color=col, marker=marker, lw=1.8, ms=6)
    b.set(title="Integrated squared curvature", xlabel="Samples around the tube", ylabel="Willmore energy",
          xlim=(4, 66), ylim=(19.25, 22.65))
    b.legend(loc="center")
    b.text(62, 19.93, "Smooth surface  2π²", color=SOFT, ha="right", fontsize=10)
    finish(fig, "torus-bending", "Synthetic surfaces   /   Major radius √2, minor radius 1. At 8,192 vertices the "
           "two barycentric estimates still differ by about 12.5%.", out)


def frame(ax, width, title):
    ax.grid(False)
    ax.set(title=title, xlabel="East from tile edge  (km)", ylabel="North from tile edge  (km)",
           xlim=(0, width), ylim=(0, width), aspect="equal")


def coastal(fields, tile, out):
    import melbourne
    z = melbourne.tile(tile)
    reports = melbourne.run(fields/"geography/terrain/example_geography_terrain", z)
    h = reports[4]["levels"][0].reshape(z.shape)
    raster = np.zeros(z.shape, int)
    raster[z <= 2] = 1
    raster[h <= 2] = 2
    raster[h <= 0] = 3
    fig, a, b = plate(83, "Geography   /   Metropolitan Melbourne",
                      "Which low areas connect to the boundary?",
                      "The test uses 165 edge cells at or below zero as sources. A cell can connect through a shared side at the stated water level.")
    width = np.sqrt(melbourne.areas().sum())/1000
    frame(a, width, "Connected terrain at 2 m")
    colors = ["#e2e1d6", "#d77144", "#5bb8aa", "#214d7b"]
    a.imshow(raster, extent=(0, width, 0, width), interpolation="nearest", cmap=ListedColormap(colors))
    a.legend(handles=[Patch(color=c, label=l) for c, l in zip(colors[1:], ["Isolated", "New by 2 m", "Connected by 0 m"])],
             fontsize=9, loc="upper right", frameon=True, facecolor=PAPER, edgecolor="none", framealpha=.97)
    heights = np.unique(np.r_[z.ravel(), h.ravel()])
    area = melbourne.areas()
    for x, label, color in [(z, "Elevation only", RUST), (h, "Connected by sides", OCEAN)]:
        mass = np.bincount(np.searchsorted(heights, x.ravel()), area.ravel(), minlength=len(heights))
        b.step(heights, mass.cumsum()/1e6, where="post", label=label, color=color)
    b.axvline(2, color=SOFT, linewidth=1.1, ls=":", ymax=.74)
    b.set(xlim=(0, 8), ylim=(2, 11), xlabel="Water level in tile datum  (m)",
          ylabel="Area  (km²)", title="Area reached as the level rises")
    b.legend(loc="upper left")
    finish(fig, "terrain-stage", "Elevation   /   Mapzen Terrain Tiles, SRTM and GMTED. Static level experiment "
           "with a cropped boundary. The area includes existing water.", out)


def drainage(fields, tile, out):
    import freetown
    z = freetown.tile(tile)
    f = freetown.run(fields/"geography/terrain/example_geography_drainage", z)
    area, spacing = freetown.geometry(z)
    fig, a, b = plate(84, "Drainage   /   Freetown",
                      "Similar outlet totals can hide different paths",
                      "The tile edge and cells at or below zero are outlets. Darker lines carry more contributing area. White marks less than 2 ha.")
    width = z.shape[0]*spacing/1000
    cmap = LinearSegmentedColormap.from_list("stream", ["#ffffff", "#9acbbd", TEAL, OCEAN, INK])
    for ax, k, label in [(a, 0, "Steepest neighbour"), (b, 4, "Multiple receivers, split flats")]:
        frame(ax, width, label)
        panel = f[k, ..., 2]
        values = np.log10(np.maximum(2.e4, panel))
        mesh = ax.imshow(values, extent=(0, width, 0, width), interpolation="nearest", cmap=cmap,
                  vmin=np.log10(2.e4), vmax=6)
        share = np.average(f[k, ..., 3], weights=area)
        ax.text(.025, .025, f"To low cells  {share:.1%}", transform=ax.transAxes, fontsize=9.5,
                bbox=dict(fc=PAPER, ec="none", alpha=.95, pad=3))
    bar = fig.colorbar(mesh, cax=fig.add_axes([.918, .21, .011, .47]))
    bar.set_ticks(np.log10([2.e4, 1.e5, 3.e5, 1.e6]), labels=["2", "10", "30", "100"])
    bar.ax.set_title("ha", fontsize=10)
    finish(fig, "split-drainage", "Elevation   /   Mapzen, SRTM and GMTED. Color uses a log scale from 2 to 100 ha. "
           "Multiple routing uses slope power 1.1. No external inflows.", out)


def commitment(fields, files, out):
    import southwest
    counts = southwest.frequencies(files, False)
    summary = southwest.validate(fields/"policy/example_policy_southwest", counts)
    fig, a, b = plate(85, "Adaptation   /   Colorado and New Mexico",
                      "The monitored plan costs more in a later decade",
                      "The model pays for spring reports before allocating resources. Both plans use the same hypothetical costs and service limits.")
    x = np.arange(4)
    for row, color, label, offset in zip(counts, [OCEAN, RUST], ["1981–2015", "2016–2025"], [-.18, .18]):
        freq = row.reshape(4, 4).sum(axis=0)/row.sum()
        a.bar(x+offset, freq, width=.34, color=color, label=label)
    a.set(title="Which regions had hot summers?", xticks=x, xticklabels=["Neither", "New Mexico", "Colorado", "Both"],
          ylabel="Fraction of years", xlabel="Above the reference mean by more than 2°F", ylim=(0, .95))
    a.yaxis.set_major_formatter(PercentFormatter(1.))
    a.legend(loc="upper right")
    for j, color, label in [(0, SOFT, "Fixed"), (1, TEAL, "Monitored")]:
        x = np.arange(3)+.18*(2*j-1)
        score = summary[.08, .25, j, 0]
        bars = b.bar(x, score, width=.34, label=label, color=color)
        b.bar_label(bars, fmt="%.2f", padding=4, fontsize=10, color=color)
    b.set(title="Expected loss under three distributions", xticks=[0, 1, 2],
          xticklabels=["Design", "Worst in set", "Later years"], ylim=(0, 6.45),
          ylabel="Mean loss  (model units)", xlabel="Deterministic plans   /   Lower is better")
    b.legend(loc="upper left", ncol=2)
    finish(fig, "monitored-plan", "NOAA nClimDiv   /   Reference years 1951–1980. The observed change in pattern "
           "frequencies exceeds the modeled total variation limit of 0.08.", out)


def orbit(fields, path, out):
    import tropomi
    import h5py
    tropomi.prepare(path, False)
    with h5py.File(path, "r") as archive:
        polygons, original, changed, pulse, w = tropomi.compare(
            archive["PRODUCT"], fields/"air_quality/example_air_quality_tropomi")
    fig, a, b = plate(86, "Atmosphere   /   Athens, 20 June 2023",
                      "One overpass, two nitrogen dioxide columns",
                      "Replacing the air mass factor changes the retrieved tropospheric column. The two maps use the same 502 accepted footprints.")
    xy = [np.asarray(p.exterior.coords)/1000 for p in polygons]
    stack = np.concatenate(xy)
    origin = stack.min(axis=0)
    verts = [v-origin for v in xy]
    cmap = LinearSegmentedColormap.from_list("gas", ["#dbeed8", "#5bb4ae", "#186099", "#553476", "#c44324"])
    for ax, values, name in [(a, original, "Operational"), (b, changed, "With CAMS air mass factor")]:
        ax.grid(False)
        mean = w@values
        mesh = PolyCollection(verts, array=values, cmap=cmap, clim=(0, 120), edgecolors="none")
        ax.add_collection(mesh)
        ax.set(title=f"{name}   /   {mean:.1f} µmol/m²", aspect="equal", xlabel="Easting within box  (km)",
               ylabel="Northing within box  (km)", xlim=(0, 100), ylim=(0, 100))
        ax.set_facecolor("#deddd5")
    fig.colorbar(mesh, cax=fig.add_axes([.918, .21, .011, .47]), extend="both", ticks=[0, 30, 60, 90, 120])
    finish(fig, "athens-column", "Modified Copernicus Sentinel-5P data (2023), processed by KNMI. Scale in µmol/m². "
           "Gray indicates missing coverage. Labels give area-weighted means.", out)


def kepler(program, cache, tmp, out):
    from verify_kepler import read
    samples = [read(cache, i) for i in range(2)]
    records = [f"{i} {int(s)} {t} {w} {y} {dy}\n" for i, data in enumerate(samples) for s, t, w, y, dy in data]
    log = subprocess.check_output([program, "--kepler"], input=str(len(records))+"\n"+"".join(records),
                                  text=True, cwd=tmp)
    print(log.splitlines()[-1])
    t = np.genfromtxt(Path(tmp)/"transit.csv", delimiter=",", names=True)
    data = np.genfromtxt(Path(tmp)/"samples.csv", delimiter=",", names=True)
    fig, a, b = plate(87, "Exoplanets   /   Kepler, TrES-2b",
                      "A long exposure changes the shape of a transit",
                      "Four short-cadence events determine the orbit. Fourteen later events test the prediction with 29.4-minute exposures.")
    x = data["minutes"]
    a.scatter(x, 100*data["corrected"], s=18, color=SOFT, alpha=.65, label="Kepler observations")
    a.plot(t["minutes"], 100*t["instant"], color=RUST, ls="--", label="Instantaneous model", linewidth=1.8)
    a.plot(t["minutes"], 100*t["exposure"], color=TEAL, label="Exposure average")
    a.set(title="Light curve aligned on conjunction", xlabel="Time from predicted centre  (min)", xlim=(-100, 100),
          ylim=(98.25, 100.15), ylabel="Relative flux  (%)")
    a.legend(loc="lower left", fontsize=9)
    b.axhline(0, lw=.8, color=SOFT)
    for name, color, label in [("mid_residual", RUST, "Instantaneous"), ("avg_residual", TEAL, "Averaged")]:
        b.scatter(x, data[name]*1e6, color=color, s=19, alpha=.8, label=label)
    b.set(title="Residuals after fitting the baselines", xlabel="Time from predicted centre  (min)",
          xlim=(-100, 100), ylabel="Observed minus modeled flux  (ppm)")
    b.margins(y=.19)
    b.legend(loc="upper center", ncol=2)
    finish(fig, "transit-exposure", "NASA Kepler   /   MAST, KIC 11446443. Fixed circular orbit from quarter 0. "
           "Quarter 1 points use the baseline from the integrated model on the left.", out)


def forest(fields, path, out):
    from validate_harvest import observations
    _, trees, records = observations(path)
    exe = fields/"ecology/forest/allometry/check_ecology_forest_allometry"
    log = subprocess.check_output([exe, "--harvest"], input=records, text=True)
    measured = np.array([x[:, -1].sum() for x in trees])
    n = np.array([len(x) for x in trees])
    held = np.array([list(map(float, line.split()[1:])) for line in log.splitlines()
                     if line.startswith("held ")]).reshape(4, len(trees), 5)
    np.testing.assert_array_equal(held[:, :, 0], np.tile(np.arange(len(trees)), (4, 1)))
    fig, a, b = plate(88, "Forest allometry   /   58 harvest sites",
                      "How well does a biomass equation travel?",
                      "Each prediction leaves one whole site out of the fit. The observations are dry mass totals for 4,004 harvested trees.")
    for i, label, color in [(0, "Diameter", OCEAN), (2, "Wood density × diameter² × height", TEAL)]:
        ratio = held[i, :, 1]/measured
        err = np.sort(abs(ratio-1))
        a.step(np.r_[0, err], np.arange(len(err)+1)/len(err), where="post", color=color,
               label=f"{label}   {np.median(err):.1%}")
    a.axhline(.5, ls=":", color=SOFT, lw=1)
    a.set_xscale("asinh", linear_width=.18)
    a.set(title="Error in the predicted site total", xlabel="Relative error magnitude  (asinh scale)",
          ylabel="Share of sites within error", xlim=(0, 2.06), xticks=[0, .1, .25, .5, 1., 2.], ylim=(0, 1.04))
    a.legend(loc="lower right", title="Median absolute error", title_fontsize=10, fontsize=9)
    a.xaxis.set_minor_locator(NullLocator())
    a.xaxis.set_major_formatter(PercentFormatter(1.))
    a.yaxis.set_major_formatter(PercentFormatter(1.))
    ratios = np.sqrt(held[2, :, 3]/held[2, :, 4])
    b.scatter(n, ratios, color=PURPLE, alpha=.75, edgecolors=PAPER, s=42)
    b.axhline(1, color=SOFT, ls=":", lw=1.1)
    b.set_xscale("log")
    b.set(title="Effect of shared uncertainty", xlabel="Harvested trees at site  (log scale)",
          ylabel="Predictive SD / SD under independence", ylim=(.65, ratios.max()*1.12))
    finish(fig, "harvest-errors", "Chave et al. (2014)   /   The right panel uses the composite equation. "
           "Trees at one site share a site effect and coefficient uncertainty.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--fields", type=Path)
    parser.add_argument("--melbourne", type=Path)
    parser.add_argument("--freetown", type=Path)
    parser.add_argument("--southwest", type=Path, nargs=2, metavar=("PCPN", "TMAX"))
    parser.add_argument("--athens", type=Path)
    parser.add_argument("--kepler", type=Path)
    parser.add_argument("--forest", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    args = parser.parse_args()
    if not args.fields and any([args.melbourne, args.freetown, args.southwest, args.athens, args.forest]):
        parser.error("--fields required for these observations")
    for folder in ["geography/terrain/examples", "air-quality/retrieval/examples", "policy/commitment/examples",
                   "astronomy/transit_inference/tests", "ecology/forest/allometry/tests"]:
        sys.path.insert(0, str(ROOT/"domains"/folder))
    program = args.build.resolve()/"plot_perspectives"
    out = args.output
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=args.build) as tmp:
        subprocess.run([program], cwd=tmp, check=True)

        def read(name):
            return np.genfromtxt(Path(tmp)/(name+".csv"), delimiter=",", names=True)

        diffusion(read("diffusion"), out)
        bending(read("refinement"), read("vertex"), out)
        if args.kepler:
            args.kepler.mkdir(parents=True, exist_ok=True)
            kepler(program, args.kepler, tmp, out)
    if args.melbourne:
        coastal(args.fields, args.melbourne, out)
    if args.freetown:
        drainage(args.fields, args.freetown, out)
    if args.southwest:
        commitment(args.fields, args.southwest, out)
    if args.athens:
        orbit(args.fields, args.athens, out)
    if args.forest:
        forest(args.fields, args.forest, out)


if __name__ == "__main__":
    main()
