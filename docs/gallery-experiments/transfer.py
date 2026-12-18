"""Plates 111–118. When does an estimate hold up in a new setting?"""
import argparse
from pathlib import Path
import subprocess

from evidence import reader
from render import ROOT, INK, SOFT, OCEAN, RUST, TEAL, PURPLE, PAPER, plate, finish, np
from matplotlib.ticker import PercentFormatter


def vanillin(fields, path, fetch, out):
    m = reader("domains/chemistry/thermonet/examples/vanillin.py")
    records = m.read_records(path, fetch)
    stream = "".join(" ".join(map(str, r)) + "\n" for r in records)
    raw = subprocess.check_output([fields/"chemistry/example_chemistry_thermonet"], text=True, input=stream)
    data = np.loadtxt(raw.splitlines())
    np.testing.assert_allclose(data, [m.reference(records, *s) for s in m.SCENARIOS], rtol=3e-6, atol=1e-8)
    fig, a, b = plate(111, "Thermochemistry   /   Vanillin",
                      "A melting point inferred from vapor pressures",
                      "More flexible heat capacities bring the temperature closer to the measurement. The enthalpy becomes less certain.")
    fig.subplots_adjust(left=.173, right=.961, bottom=.222, wspace=.21)
    labels = ["Constant ΔCₚ", "Pressure only", "Shared errors", "Linear ΔCₚ", "Quadratic ΔCₚ"]
    a.set_yticks(range(5), labels)
    b.set_yticks(range(5), [""]*5)
    for ax, j, k, scale, title, unit in [(a, 7, 17, 1, "Melting temperature", "K"),
                                        (b, 9, 18, .001, "Enthalpy of fusion", "kJ/mol")]:
        ax.axvline(data[0, k]*scale, color=RUST, ls="--", lw=1.7)
        for row, (center, sd) in enumerate(data[:, j:j+2]*scale):
            ax.errorbar(center, row, xerr=sd, color=OCEAN if row < 3 else TEAL, marker="o", ms=7, capsize=4)
        ax.set(title=title, xlabel=f"Estimate ± one standard error  ({unit})", ylim=(4.65, -.65))
    finish(fig, "melting-fit", "Almeida et al.   /   NIST ThermoML. Dashed lines mark withheld measurements from the same study. "
           "Shared errors use ρ = 0.25.", out)


def cached(path, files, fetch):
    if not fetch:
        for name in files:
            if not (path/name).is_file():
                raise FileNotFoundError(f"Supply {path/name} or use --fetch")


def lakes(fields, path, fetch, out):
    m = reader("domains/geography/altimetry/examples/check_swot.py")
    cached(path, m.FILES, fetch)
    m.fetch(path)
    data = m.panel(path)
    records = m.outputs(fields/"geography/altimetry/example_geography_swot", data)

    def take(*key):
        return records[tuple(map(str, key))]

    scores = []
    for (tag, *id_), values in records.items():
        if tag == "score" and id_[0] != m.CALAMUS:
            scores.append(values[[4, 8]])
    delta = np.sort(np.diff(np.array(scores), axis=1).ravel())*1000
    np.testing.assert_equal([len(scores), sum(delta < 0)], [97, take("comparison", 0)[4]])
    frame = data[data.site == m.CALAMUS]
    ok = frame[take("screen", m.CALAMUS) == 0].sort_values(["time", "pass_id"])
    train = ok[(ok.time < m.START) & (ok.gauge < m.START)]
    test = ok[(ok.time >= m.START) & (ok.gauge >= m.START)]
    m.reservoir(take, train, test, m.calibration(train, test, .05), path)
    obs = m.series(path, "storage.json", 214, .00123348183754752).loc[test.gauge].to_numpy()
    values = np.stack([take("storage", t) for t in test.time[1:]])
    error = values[:, 1]-(obs[1:]-obs[0])
    bands = 1.96*values[:, 4]
    fig, a, b = plate(112, "Satellite hydrology   /   SWOT",
                      "A small average gain hides mixed results by lake",
                      "Offsets by repeat pass lower height error on 41 of 97 lakes. At Calamus Reservoir, reported precision misses much of the error.")
    fig.subplots_adjust(left=.085, right=.96, bottom=.219, wspace=.28)
    a.axhline(0, color=INK, lw=1)
    a.bar(np.arange(1, len(delta)+1), delta, width=.9, color=np.where(delta < 0, TEAL, RUST))
    a.set(title="2025 stage error by lake", ylabel="Change in RMSE  (mm)", xlabel="Lake rank by change in error")
    for label, x, y, color in [("Improved", .05, .84, TEAL), ("Worse", .96, .10, RUST)]:
        a.text(x, y, label, color=color, ha="left" if x < .5 else "right", transform=a.transAxes, weight="bold")
    b.axhline(0, lw=1.2, color=SOFT)
    b.errorbar(np.arange(1, len(error)+1), error, yerr=bands, ms=6, marker="o", color=OCEAN, ls="none",
               capsize=3, elinewidth=1.3)
    b.set(title="Calamus storage change", ylabel="SWOT minus gauge  (million m³)", xlabel="Visit after first 2025 observation",
          xticks=[1, 5, 10, 15, 19])
    finish(fig, "lake-passes", "USGS and Bureau of Reclamation   /   Bars at right propagate satellite errors alone (±1.96 SD). "
           "Only one of 19 spans zero.", out)


def rings(fields, path, fetch, out):
    m = reader("domains/ecology/tree_rings/examples/check_arizona.py")
    cached(path, m.SOURCES, fetch)
    m.fetch(path)
    names, widths = m.rings(path)
    drivers = m.climate(path)
    result = m.outputs(fields/"ecology/example_ecology_arizona", names, widths, drivers)
    keep = np.isfinite(widths[m.TRAIN]).sum(0) >= 70
    t = 2002-m.YEARS[0]
    x = widths[t-3:t+6, keep]
    x = x[:, np.isfinite(x[:4]).all(0)]
    ratios = x[3:]/x[:3].mean(0)
    means = np.array([result["mean", "2002", str(i)][0] for i in range(6)])
    m.compare(means, ratios.mean(1))
    event = result["event", "2002"]
    radius = event[6]
    once = (ratios[1:] >= 1).cumsum(0).astype(bool).sum(1)
    twice = np.array([result["recovery", "2002", str(j)][1] for j in range(1, 6)])
    m.compare(twice, np.sum([m.runs(v)[0] for v in ratios[1:].T], 0))
    m.compare([once[-1], twice[-1]], [event[8], 2])
    fig, a, b = plate(113, "Forest resilience   /   Crazy Jug Canyon, Arizona",
                      "A single good year changes the recovery count",
                      "After 2002, eleven of twelve ponderosa pines regained their earlier growth at least once. Only two sustained it for two years.")
    fig.subplots_adjust(left=.093, right=.96, bottom=.22, wspace=.24)
    years = np.arange(2002, 2008)
    a.axhline(1, color=SOFT, lw=1.3, ls="--")
    a.fill_between(years, means-radius, means+radius, color=OCEAN, alpha=.14)
    a.plot(years, ratios, lw=.9, alpha=.31, color=SOFT)
    a.plot(years, means, color=OCEAN, marker="o", lw=2.5)
    a.set(title="Annual ring widths", xlabel="Year", ylabel="Share of 1999–2001 baseline", xticks=years)
    a.yaxis.set_major_formatter(PercentFormatter(1))
    for count, label, col in [(once, "At least once", TEAL), (twice, "Two years in a row", RUST)]:
        b.step(years, np.r_[0, count], where="post", marker="o", color=col, label=label)
    b.set(title="Trees reaching baseline", xlabel="By end of year", xticks=years,
          ylabel="Cumulative count", ylim=(-.4, 12.5))
    b.legend(loc="upper left")
    finish(fig, "pine-recovery", "NOAA archive AZ618   /   Blue shows the mean and a simultaneous bootstrap band. "
           "Drought and insect effects can overlap.", out)


def tides(fields, path, fetch, out):
    m = reader("domains/tides/examples/charleston.py")
    inputs = m.read(path, fetch)
    result = m.run(fields/"tides/example_tides_charleston", *inputs)
    m.verify(*inputs, *result)
    coarse, fine = m.six_minutes(path, fetch, inputs[1][2], result[1][2])
    gain = np.rint(1000*(fine-coarse)).astype(int)
    fig, a, b = plate(114, "Coastal water   /   Charleston, South Carolina",
                      "How much of the high tide falls between visits?",
                      "Across 694 cycles, the median increase is 9 mm at six-minute spacing. One additional peak clears the 570 mm threshold.")
    fig.subplots_adjust(left=.083, right=.958, bottom=.225, wspace=.255)
    bins = np.arange(0, 68, 4)
    a.hist(gain, bins=bins, color=OCEAN, rwidth=.92)
    a.axvline(np.median(gain), ls="--", color=RUST, label="Median increase")
    a.set(title="Increase over the hourly maximum", xlabel="Additional height  (mm)", ylabel="Tidal cycles")
    a.legend()
    b.axvline(570, color=INK, ls=":", lw=1.5)
    for values, label, c in [(fine, "Every six minutes", TEAL), (coarse, "Hourly", RUST)]:
        level = np.arange(370, 671)
        count = len(values)-np.searchsorted(np.sort(np.rint(1000*values)), level, side="right")
        b.step(level, count, where="post", label=label, color=c, lw=1.8)
        b.scatter([570], [count[200]], color=c, s=40, zorder=5)
    b.set(title="2024 cycles above each level", xlabel="Height over mean higher high water  (mm)",
          ylabel="Exceedances", xlim=(370, 670))
    b.legend(loc="upper right")
    b.annotate("7 to 8 cycles", (570, 8), (577, 21), color=INK,
               arrowprops={"arrowstyle": "->", "color": INK})
    finish(fig, "tide-sampling", "NOAA CO-OPS 8665530   /   Cycle limits stay fixed. Both samples need complete, verified measurements. "
           "Only the spacing changes.", out)


def counterpart(fields, path, fetch, out):
    from matplotlib.colors import LinearSegmentedColormap
    m = reader("domains/astronomy/localization/examples/gw170817.py")
    maps = m.load(path, fetch)
    masks = m.pointings(maps[1])
    results = m.run(fields/"astronomy/localization/example_astronomy_gw170817", maps, masks)
    m.verify(maps, masks, results)
    fig, a, b = plate(115, "Gravitational waves   /   GW170817",
                      "Similar sky areas lead to different pointings",
                      "The maps share 61% of their angular probability. Only the revised three-visit plan covers the counterpart, marked by a star.")
    fig.subplots_adjust(left=.079, right=.95, bottom=.209, wspace=.18)
    ra, dec = np.linspace(204, 186, 740), np.linspace(-26.8, -13.2, 576)
    x, y = np.meshgrid(ra, dec)
    lon, lat = x*m.u.deg, y*m.u.deg
    pixels = m.hp.lonlat_to_healpix(lon, lat, 128, order="nested")
    cmap = LinearSegmentedColormap.from_list("sky", [PAPER, "#b4e1da", TEAL, INK])
    for k, ax, name in [(1, a, "Initial BAYESTAR"), (2, b, "Publication fit")]:
        # Lookup by leaf intervals on the finest NESTED grid. The
        # display grid is never used to integrate probabilities.
        rows = maps[k]
        level, pixel = m.hp.uniq_to_level_ipix(rows[:, 0].astype(np.int64))
        start = pixel << (2*(level.max()-level))
        order = start.argsort()
        fine = m.hp.lonlat_to_healpix(lon, lat, 2**int(level.max()), order="nested")
        density = rows[order[np.searchsorted(start[order], fine, side="right")-1], 1]
        ax.grid(False)
        ax.pcolormesh(ra, dec, density*(np.pi/180)**2, shading="nearest",
                      cmap=cmap, vmin=0., vmax=.08)
        bits = int(results["best", k, 1][0])
        schedule = [(bits >> (6*j) & 63).bit_length()-1 for j in range(3)]
        for j, index in enumerate(schedule):
            mask = np.isin(pixels, masks[index])
            ax.contour(ra, dec, mask, levels=[.5], colors=[RUST], linewidths=1.5)
            ax.text(np.mean(x[mask])+.54, np.mean(y[mask])+.62, str(j+1), color=RUST, weight="bold",
                    va="center", ha="center", fontsize=9,
                    bbox={"boxstyle": "circle,pad=.16", "facecolor": PAPER, "edgecolor": RUST, "lw": .6})
        ax.scatter([m.HOST[0].value], [m.HOST[1].value], marker="*", color="#f9ca54",
                   edgecolor=INK, s=165, zorder=6)
        ax.set(xlim=(204, 186), ylim=(-26.8, -13.2), xlabel="Right ascension  (degrees)",
               title=f"{name}   ·   {results['map', k][15]:.1f} deg²", xticks=[188, 192, 196, 200, 204])
    a.set_ylabel("Declination  (degrees)")
    finish(fig, "host-fields", "LIGO / Virgo   ·   TNS   /   Areas enclose 90%. Darker means denser on a shared scale. "
           "Numbers give visit order in a hypothetical search.", out)


def training(fields, path, fetch, out):
    m = reader("domains/economics/targeting/examples/jobs.py")
    cached(path, [arm+".txt" for arm in m.DIGESTS], fetch)
    data = m.panel(path)
    stream = "".join(" ".join(f"{v:.17g}" for v in row) + "\n" for row in data)
    binary = fields/"economics/targeting/example_economics_targeting"
    text = subprocess.check_output([binary], text=True, input=stream)
    result = {}
    for line in text.splitlines():
        name, *values = line.split()
        result[name] = np.array(values, dtype=float)
    m.check(data, result)
    fig, a, b = plate(116, "Economics   /   National Supported Work",
                      "How certain is the gain over an equal lottery?",
                      "Two objectives select the same offer rates for 71 places. The estimated gain on 178 held-out records remains uncertain.")
    fig.subplots_adjust(left=.084, right=.962, bottom=.235, wspace=.27)
    x = np.arange(3)
    gain, bench = result["robust_gains"], result["benchmarks"]
    a.vlines(x, gain, bench, color=RUST, lw=3, zorder=1)
    a.scatter(x, bench, s=90, color=PAPER, edgecolor=INK, lw=1.7, label="Best for this scenario")
    a.scatter(x, gain, s=45, color=TEAL, zorder=3, label="Selected rule")
    a.set(title="Development gain over no offer", ylabel="Capped earnings gain per person",
          xticks=x, xticklabels=["Original", "Prior pay\nweighted", "No prior pay\nweighted"],
          ylim=(950, 1870), xlim=(-.5, 2.5))
    a.legend(loc="lower center", fontsize=9.6)
    effect, se = result["estimates"][3], result["se"][3]
    intervals = [effect+se*np.array([-1.96, 1.96]), result["confidence"], result["identification"]]
    b.axvline(0, color=SOFT, ls="--", lw=1.3)
    for i, (label, (lo, hi), color) in enumerate(zip(
            ["Normal approximation", "Simultaneous bound", "Outcome limits only"], intervals, [TEAL, OCEAN, PURPLE])):
        b.plot([lo, hi], [i, i], marker="|", ms=13, color=color)
        b.text(.042, .885-.34*i, label, ha="left", transform=b.transAxes, color=color)
    b.scatter([effect], [0], s=48, color=TEAL)
    b.set(title="Held-out gain over the lottery", xlabel="Capped earnings gain per person",
          yticks=[], ylim=(2.35, -.65), xticks=[-4000, -2000, 0, 2000, 4000, 6000])
    finish(fig, "training-rule", "NSW experimental sample   /   1982 dollars. The first two ranges use 95% levels. "
           "The last uses the $20,000 cap and observed outcomes.", out)


def thermal(fields, out):
    m = reader("foundations/physis/quantum/tests/thermal_reference.py")
    binary = fields/"physis/quantum/example_physis_thermal"
    results = {}
    for row in subprocess.check_output([binary], text=True).splitlines():
        if row.startswith("#"):
            continue
        name, value, *items = row.split()
        y = np.array(items, dtype=float)
        ref = m.coordinate(int(value)) if name == "coordinate" else m.vee(float(value), name == "resolved")
        np.testing.assert_allclose(y[:-1], ref[:-1], rtol=2e-10, atol=1e-12)
        np.testing.assert_allclose(y[-1], ref[-1], rtol=1e-8, atol=1e-9)
        results[name, float(value)] = y
    fig, a, b = plate(117, "Open quantum dynamics   /   Thermal reservoirs",
                      "Resolving nearby transitions changes heat flow",
                      "Two descriptions of a three-level system agree at exact degeneracy. A small splitting separates their predicted heat currents.")
    fig.subplots_adjust(left=.077, right=.955, bottom=.218, wspace=.295)
    gaps = [0., .003, .03, .3]
    for ax, col, factor, label, title in [(a, 0, 1e6, "Heat per unit time  (×10⁻⁶)", "Hot reservoir current"),
                                         (b, -1, 1e3, "Variance per unit time  (×10⁻³)", "Heat fluctuations")]:
        for kind, color, shift in [("clustered", TEAL, -.18), ("resolved", OCEAN, .18)]:
            values = [results[kind, d][col]*factor for d in gaps]
            ax.bar(np.arange(4)+shift, values, width=.33, color=color, label=kind.title())
        ax.set(title=title, ylabel=label, xlabel="Excited-state splitting", xticks=np.arange(4),
               xticklabels=["0", "0.003", "0.03", "0.3"])
    a.legend(loc="upper left", fontsize=9.4, handlelength=1.2)
    finish(fig, "heat-contact", "Gerry and Segal model   /   Natural units. Clustering assigns one energy to both lines. "
           "The largest splitting stress-tests that assumption.", out)


def trees(fields, path, fetch, out):
    m = reader("domains/ecology/distributions/examples/forest.py")
    inputs = m.load(path, fetch)
    results = m.run(fields/"ecology/example_ecology_forest_points", *inputs)
    m.verify(*inputs, results)
    grid, positions, _ = inputs
    fig, a, b = plate(118, "Forest ecology   /   Barro Colorado Island, Panama",
                      "How far does a tree density model transfer?",
                      "A model with smooth spatial predictors does well between nearby trees. With a 50 m gap it predicts twice the observed count.")
    fig.subplots_adjust(left=.076, right=.96, bottom=.223, wspace=.31)
    surfaces = np.exp(m.features(grid, 3) @ results["model", 3, 0][1:15])
    np.testing.assert_allclose(.0025*surfaces.sum(), len(positions))
    a.grid(False)
    image = a.imshow(surfaces.reshape(100, 200), extent=(0, 1000, 0, 500), origin="lower",
                     vmin=0., vmax=300., cmap="YlGnBu", interpolation="nearest")
    a.scatter(*positions[:, :2].T, s=.65, c=INK, alpha=.49, lw=0)
    a.set(title="3,604 trees and full fit", xlabel="Plot x  (m)", ylabel="Plot y  (m)")
    bar = fig.colorbar(image, ax=a, orientation="horizontal", pad=.22, aspect=35, fraction=.05, extend="max")
    bar.set_label("Fitted trees per hectare")
    for k, label, c, marker in [(0, "Area only", SOFT, "s"), (1, "Linear", OCEAN, "o"),
                                (2, "Quadratic", PURPLE, "^"), (3, "Spatial", RUST, "D")]:
        dev = [sum(results["score", k, j, h][4] for h in range(5)) for j in range(3)]
        b.plot(np.arange(3), np.array(dev)/1000, marker=marker, ms=6.5, color=c, label=label, lw=2)
    b.set(title="Error on withheld cells", ylabel="Poisson deviance  (thousands)", ylim=(11.25, 20.6),
          xticks=[0, 1, 2], xticklabels=["Interleaved", "Strips", "Strips with\n50 m gap"], xlim=(-.14, 2.14))
    b.legend(loc="lower left", ncol=2, columnspacing=1.3)
    finish(fig, "terrain-transfer", "BCI forest dynamics plot   /   Beilschmiedia pendula. Each test uses five folds. "
           "Lower deviance indicates better prediction.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fields", type=Path, help="Build tree of check-field-methods.mjs")
    parser.add_argument("--fetch", action="store_true", help="Retrieve missing public data")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    parser.add_argument("--thermal", action="store_true", help="Include thermal benchmarks")
    figures = [vanillin, lakes, rings, tides, counterpart, training, trees]
    for fn in figures:
        parser.add_argument("--"+fn.__name__, type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    chosen = [fn for fn in figures if getattr(args, fn.__name__) is not None]
    if not chosen and not args.thermal:
        parser.error("Supply an observation cache, input file or --thermal.")
    for fn in chosen:
        fn(args.fields, getattr(args, fn.__name__), args.fetch, args.output)
    if args.thermal:
        thermal(args.fields, args.output)


if __name__ == "__main__":
    main()
