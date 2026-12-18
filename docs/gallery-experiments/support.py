"""Plates 95–102. Changes in observational coverage, timing and spatial scale."""
import argparse
from pathlib import Path
from types import SimpleNamespace

from evidence import reader
from render import ROOT, INK, SOFT, OCEAN, RUST, TEAL, PURPLE, plate, finish, np
from matplotlib.collections import PolyCollection
from matplotlib.colors import LinearSegmentedColormap, ListedColormap, Normalize
from matplotlib.patches import Patch
from matplotlib.ticker import PercentFormatter


def ocean(fields, path, fetch, out):
    sea = reader("domains/geography/remap/examples/ocean.py")
    s, err = sea.read(path, fetch)
    values, cells = sea.evaluate(fields/"geography/remap/example_geography_ocean", s, err)
    sea.audit(s, err, values, cells)
    fig, a, b = plate(95, "Geographic grids   /   Sea surface temperature",
                      "A warm cell can still contain cooler water",
                      "Both maps use the same 5° grid and ocean mask on 4 July 2024. The right panel applies the cutoff before averaging.")
    fig.subplots_adjust(left=.076, right=.958, wspace=.12, bottom=.31, top=.69)
    color = LinearSegmentedColormap.from_list("ocean", ["#393c72", OCEAN, "#6eacc0", "#f0dda9", "#dc8855", "#a02925"])
    frac = LinearSegmentedColormap.from_list("warm", ["#dce8ee", "#ecd2a1", RUST, "#791827"])
    for ax, data, cmap, limits, title, ticks in [
            (a, cells[2], color, (-2, 32), "Area-weighted mean  (°C)", [-2, 5, 10, 15, 20, 25, 32]),
            (b, 100*cells[4], frac, (0, 100), "Ocean area at or above 28 °C  (%)", [0, 25, 50, 75, 100])]:
        grid = data/np.ma.masked_equal(cells[1], 0)
        ax.grid(False)
        im = ax.imshow(grid, origin="lower", extent=(-179.9, 180.1, -90, 90), aspect="auto",
                       interpolation="nearest", cmap=cmap, vmin=limits[0], vmax=limits[1])
        ax.set(title=title, xticks=[-150, -75, 0, 75, 150], xticklabels=["150°W", "75°W", "0°", "75°E", "150°E"],
               yticks=[-60, -30, 0, 30, 60], yticklabels=["60°S", "30°S", "0°", "30°N", "60°N"])
        ax.set_facecolor("#aaa99f")
        bar = fig.colorbar(im, cax=ax.inset_axes([.04, -.32, .92, .069]), orientation="horizontal", ticks=ticks)
        bar.ax.tick_params(labelsize=10)
    b.tick_params(labelleft=False)
    lost = (values["warm_km2"]-values["warm_coarse"])/1000
    finish(fig, "warm-support", f"NOAA OISST v2.1   /   Gray marks empty cells. Applying the cutoff to the coarse means instead "
           f"reduces the estimated area by {lost:.0f},000 km².", out)


def swaths(fields, folder, fetch, out):
    sw = reader("domains/geography/remap/examples/swaths.py")
    rows = np.vstack([sw.observations(sw.prepare(folder, f, fetch), i)
                      for i, f in enumerate(sw.FILES, 1)])
    stats, areas = sw.calculate(fields/"geography/remap/example_geography_swaths", rows)
    faces = []
    expected = sw.arrangement(rows, retain=faces)
    if max(abs(areas.get(k, 0.)-expected.get(k, 0.)) for k in areas.keys() | expected.keys()) > 1e-14:
        raise RuntimeError("coverage mismatch")
    ref = sw.average(rows, expected)
    for key, value in ref.items():
        np.testing.assert_allclose(stats[key], value, rtol=3e-9, atol=1e-8)
    fig, a, b = plate(96, "Satellite coverage   /   Sentinel-5P over Athens",
                      "A day-to-day comparison on the same ground",
                      "The passes overlap on 8,588 km². The tropospheric NO₂ column changes much more in some places than in the mean.")
    fig.subplots_adjust(left=.033, right=.867, wspace=.016, bottom=.225, top=.69)
    paths, visit, delta = [], [], []
    for ids, face in faces:
        if face.interiors:
            raise ValueError("Window contains an unhandled hole")
        sample = rows[np.asarray(ids, int)]
        x = sample[sample[:, 0] == 1, 1]
        y = sample[sample[:, 0] == 2, 1]
        paths.append(np.array(face.exterior.coords))
        visit.append(bool(len(x))+2*bool(len(y)))
        delta.append(y.mean()-x.mean() if len(y) and len(x) else np.nan)
    colors = ["#a4a6a1", OCEAN, RUST, TEAL]
    diverge = LinearSegmentedColormap.from_list("change", ["#163d7b", "#6ea7cf", "#fff7e6", "#dc8855", "#98233e"])
    diverge.set_bad("#a4a6a1")
    for ax, data, cmap, norm, title in [
            (a, visit, ListedColormap(colors), Normalize(0, 3), "Accepted footprints"),
            (b, delta, diverge, Normalize(-55, 55), "21 June minus 20 June")]:
        ax.grid(False)
        pc = PolyCollection(paths, array=np.array(data), cmap=cmap, norm=norm,
                            linewidths=0, antialiaseds=False)
        ax.add_collection(pc)
        ax.set(xlim=(-45, 45), ylim=(-56, 56), aspect="equal", title=title, xlabel="East  (km)")
    a.set_ylabel("North  (km)")
    a.legend(handles=[Patch(fc=c, label=n) for c, n in zip(colors, ["Neither", "20 June", "21 June", "Both"])],
             loc="center left", bbox_to_anchor=(1.015, .5), fontsize=9)
    fig.colorbar(pc, cax=b.inset_axes([1.11, .03, .072, .92]), extend="both", label="Column difference  (µmol/m²)")
    finish(fig, "swath-change", "Copernicus Sentinel-5P  /  KNMI   ·   Kilometres from 23.72° E, 37.98° N. "
           "Mean difference +2.19 µmol/m². Gray on the right lacks a matched pair.", out)


def street(fields, folder, fetch, out):
    response = reader("domains/hydrology/examples/response.py")
    cases, routed, kernel = response.run(folder, fields/"hydrology/example_hydrology_response", .1, False)
    fig, a, b = plate(97, "Urban water   /   Laboratory street drainage",
                      "Travel time explains only part of the outlet error",
                      "The delay distribution was fitted at 50 mm/h. The tests use other rainfall rates on the same street without refitting.")
    for axis, i in [(a, 0), (b, 2)]:
        t = np.arange(1, response.N+1)*response.DT
        direct = routed[0, i, 2:]
        delayed = routed[3, i, 2:]
        measured = cases[i, :, 1]
        axis.plot(t, direct, color=RUST, lw=1.8, label="Surface outflow")
        axis.plot(t, delayed, color=TEAL, label="With travel time")
        axis.plot(t, measured, color=INK, lw=1.2, label="Measured outlet")
        axis.set(xlabel="Time  (s)", ylabel="Discharge  (L/s)", xlim=(0, 600),
                 title=f"Rainfall of {response.STORMS[i]} mm/h")
    a.legend(loc="upper right", fontsize=9)
    mean = kernel @ np.arange(len(kernel))*response.DT
    finish(fig, "outlet-time", f"WASHTREET   /   10 cm simulation grid, five-second intervals. The inferred mean delay is "
           f"{mean:.0f} s. The delay model conserves total outflow.", out)


def urban(fields, folder, fetch, out):
    ri = reader("domains/urban-science/segregation/examples/rhode_island.py")
    rows, _, _ = ri.experiment(SimpleNamespace(folder=folder, fetch=fetch,
                                              exe=fields/"urban/example_urban_rhode_island"))
    fig, a, b = plate(98, "Urban science   /   Rhode Island primary jobs",
                      "Which places separate earnings groups more?",
                      "Homes and workplaces rank differently by tract and by county. Changing the neighborhood radius also reverses the ranking.")
    labels = ["Tract", "2 km", "5 km", "10 km", "20 km", "County"]
    x = np.arange(len(labels))
    for i, axis in enumerate([a, b]):
        for name, title, color, offset in [("home", "Home", OCEAN, -.18), ("work", "Work", RUST, .18)]:
            stem = f"tract_{i}_{name}"
            estimates = [rows[stem][0]]+[rows[stem+"_"+str(r)][0] for r in (2000, 5000, 10000, 20000)]
            estimates.append(rows[f"county_{i}_{name}"][0])
            axis.bar(x+offset, np.array(estimates)*1000, width=.34, color=color, label=title)
        axis.set(title=str([2019, 2023][i]), xticks=x, xticklabels=labels, ylim=(0, 40),
                 xlabel="Area or radius", ylabel="Mean divergence  (10⁻³ nats)")
        axis.tick_params(axis="x", labelsize=9)
        axis.legend(loc="upper right")
    finish(fig, "jobs-scale", "US Census Bureau, LODES   /   In-state pairs only. Areas use mutual information. "
           "Radii use local mixtures weighted by distance from tract points.", out)


def risk(fields, folder, fetch, out):
    rain = reader("domains/policy/liquidity/examples/check_rainfall.py")
    data, lines = rain.series(SimpleNamespace(cache=folder, binary=fields/"policy/example_policy_rainfall", fetch=fetch))
    plans = []
    for k in range(4):
        for mode in range(4):
            design, annual = rain.verify(lines, data, k, mode)
            if mode == 2:
                worst = np.sort(annual[rain.N:, -1])[::-1][:4]
                plans.append((design[5], worst @ np.array([1, 1, 1, .75])/3.75))
    if next(lines, None) is not None:
        raise ValueError("Extra funding designs")
    fig, a, b = plate(99, "Disaster funding   /   Southeast Florida rainfall",
                      "The lowest-cost contract changes in later years",
                      "Rainfall sets hypothetical bills and payouts. Each plan keeps the reserve and credit capacity chosen on the earlier 29 seasons.")
    fig.subplots_adjust(left=.105, wspace=.245)
    names = ["No index cover", "Single limit", "Restored limit", "Faster payout"]
    numbers = np.array(plans)
    for i, ax in enumerate([a, b]):
        costs = numbers[:, i]
        for j, cost in enumerate(costs):
            col = TEAL if cost == costs.min() else SOFT
            ax.plot([84, cost], [3-j]*2, color=col, alpha=.65, lw=2)
            ax.scatter(cost, 3-j, s=55, color=col, zorder=4)
            ax.text(cost+.6, 3-j, f"{cost:.1f}", va="center", color=col, weight="bold", fontsize=10)
            ax.text(84, 3-j+.19, names[j], color=col)
        ax.set(title=["1980–2008 with adverse shifts", "2010–2024 as observed"][i],
               xlabel="Upper-quarter mean cost  (illustrative units)", xlim=(83.5, 107), ylim=(-.43, 3.61), yticks=[])
    finish(fig, "funding-seasons", "NOAA GHCN-Daily   /   Miami and Palm Beach area. Weather is observed. "
           "Costs are modeled. Stress on timing and probability is used only for fitting.", out)


def forest(fields, folder, fetch, out):
    nlcd = reader("domains/geography/map_audit/examples/check_nlcd.py")
    args = SimpleNamespace(cache=folder, binary=fields/"geography/map_audit/example_geography_nlcd", fetch=fetch)
    lines, groups, pop, mapped, ref, alt, audits = nlcd.load(args)
    nlcd.joint(lines, groups, pop, mapped == ref)
    r = nlcd.accounts(lines, groups, pop, mapped, ref, alt, audits)
    fig, a, b = plate(100, "Land cover   /   USGS assessment of the contiguous United States",
                      "The forest estimate depends on the reference label",
                      "A sample of 4,629 pixels tracks upland forest between 2011 and 2016. Some pixels represent very large areas.")
    fig.subplots_adjust(left=.112, wspace=.53)
    for i, (source, label, color) in enumerate([("Primary", "Primary", TEAL), ("75/25", "75% primary", OCEAN),
                                                ("Simulated audit", "Simulated audit", PURPLE)]):
        for j, name in enumerate(["gain", "loss"]):
            v = r[source, name]/1e3
            a.errorbar(j+.19*(i-1), v[0], yerr=v[-1], fmt="o", ms=6, capsize=4, color=color,
                       label=label if not j else None)
        net = r[source, "net"]/1e3
        b.errorbar(net[0], 3-i, xerr=net[-1], fmt="o", ms=6, capsize=4, color=color)
    a.set(title="Gross changes", xticks=[0, 1], xticklabels=["Gain", "Loss"], ylabel="Area  (thousand km²)",
          xlim=(-.5, 1.5), ylim=(0, 107))
    a.legend(loc="upper left", fontsize=9)
    low, high = r["Primary", "sensitivity"]/1000
    b.plot([low, high], [0, 0], "|-", ms=14, color=RUST)
    b.axvline(0, ls=":", lw=1.4, color=SOFT)
    b.set(title="Net change and label sensitivity", xlabel="Change  (thousand km²)",
          yticks=[3, 2, 1, 0], yticklabels=["Primary", "75% primary", "Simulated audit", "All choices"],
          xlim=(-90, 52), ylim=(-.5, 3.5))
    b.tick_params(axis="y", labelsize=9)
    finish(fig, "forest-labels", "NLCD 2016   /   Points show estimates with one standard error. "
           "The last line spans possible labels for the same sample and has no assigned probability.", out)


def carbon(fields, folder, fetch, out):
    flux = reader("domains/ecology/flux/examples/check_harvard.py")
    _, lines = flux.load(SimpleNamespace(cache=folder, binary=fields/"ecology/example_ecology_harvard", fetch=fetch))
    years, tests = [], []
    for line in lines:
        tag, _, fields_text = line.partition(" ")
        row = np.fromstring(fields_text, sep=" ")
        if tag == "threshold":
            threshold = row[0]
        elif tag == "year" and threshold == .2:
            years.append(row)
        elif tag == "test" and row[0] == 2:
            tests.append(row)
    t = np.array(years)
    np.testing.assert_allclose(t[:, 1:4].sum(axis=1), 8760+24*(t[:, 0] % 4 == 0))
    np.testing.assert_allclose(t[:, 5]+t[:, 6], t[:, 7])
    scores = np.array(tests).reshape(3, 2, -1)
    np.testing.assert_allclose(scores[0, :, -1], [3.1032, 4.3038], atol=.0001)
    fig, a, b = plate(101, "Ecosystem exchange   /   Harvard Forest",
                      "A week without readings tests only part of the gap",
                      "One 2023 gap in accepted readings lasts 2,965 hours. The longer test removes 120 days across spring and summer.")
    stack = np.zeros(len(t))
    for i, label, color in [(1, "Observed", TEAL), (2, "Weather matches", OCEAN), (3, "Seasonal model", "#e0ae71")]:
        a.bar(t[:, 0], t[:, i]/1000, bottom=stack, color=color, label=label)
        stack += t[:, i]/1000
    a.set(title="Annual coverage at 0.20 m/s", ylabel="Hours  (thousands)", xlabel="Year",
          xticks=t[::2, 0], xlim=(2011.35, 2023.65), ylim=(0, 11.55))
    a.legend(ncol=2, columnspacing=1.1, fontsize=9, loc="upper center")
    for i, color, label in [(0, TEAL, "7 days"), (1, RUST, "120 days")]:
        b.plot([.2, .35, .5], scores[:, i, -1], "o-", ms=6, color=color, label=label)
    b.set(title="Error on later test gaps", ylabel="RMSE  (µmol CO₂ m⁻² s⁻¹)", xticks=[.2, .35, .5],
          xlabel="Minimum friction velocity  (m/s)", xlim=(.17, .53), ylim=(2.75, 4.55))
    b.legend(loc="center")
    finish(fig, "carbon-outages", "Harvard Forest HF004   /   Errors use withheld readings in 2018–2023. "
           "Only five long gaps qualified for calibration at 0.20 m/s.", out)


def gaia(fields, folder, fetch, out):
    stars = reader("domains/astronomy/moving_groups/examples/gaia.py")
    ids, data = stars.selection(folder, fetch)
    result = stars.run(fields/"astronomy/moving_groups/example_astronomy_pleiades", "sky", 320, ids, data)
    predictions = result[-1][:, 6]
    ok = data[:, -1] > 0
    error = abs(data[:, -2]-predictions)
    np.testing.assert_allclose(np.median(error[ok]), 1.945126, atol=1e-6)
    fig, a, b = plate(102, "Astrometry   /   The Pleiades",
                      "Predicting radial velocities without the spectra",
                      "A single velocity projects differently across the cluster. Sky motions predict a radial velocity for each candidate.")
    fig.subplots_adjust(left=.048, wspace=.36, right=.953)
    joints = a.scatter(*data[:, :2].T, c=predictions, cmap="viridis", s=9, lw=0)
    a.set(xlabel="Right ascension  (degrees)", ylabel="Declination  (degrees)",
          title="Predictions for 1,127 candidates", aspect=1/np.cos(np.deg2rad(24.12)))
    a.invert_xaxis()
    fig.colorbar(joints, ax=a, fraction=.047, pad=.036, label="Radial velocity  (km/s)")
    for select, label, color in [(ok, "All 424 velocities", OCEAN),
                                 (ok & (data[:, -1] <= 2.), "187 with error ≤ 2 km/s", TEAL)]:
        residual = np.sort(error[select])
        b.step(residual, np.arange(1, len(residual)+1)/len(residual), where="post",
               label=label, color=color, lw=1.85)
    b.set(xscale="log", xlim=(.05, 700), ylim=(0, 1.025), xlabel="Absolute residual  (km/s)",
          ylabel="Fraction within this distance", title="Test against withheld spectra")
    b.yaxis.set_major_formatter(PercentFormatter(1))
    b.legend(loc="lower right")
    finish(fig, "cluster-radial", "ESA Gaia DR3 and Li et al.   /   Median absolute residual 1.95 km/s, RMS 39.17 km/s. "
           "Selection by reported precision changes the comparison.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fields", type=Path, help="Build tree of check-field-methods.mjs")
    parser.add_argument("--fetch", action="store_true", help="Retrieve missing public data except the precomputed street inputs")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    figures = [ocean, swaths, street, urban, risk, forest, carbon, gaia]
    for fn in figures:
        parser.add_argument("--"+fn.__name__, type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    chosen = [fn for fn in figures if getattr(args, fn.__name__) is not None]
    if not chosen:
        parser.error("Supply at least one observation cache or input file.")
    for fn in chosen:
        fn(args.fields, getattr(args, fn.__name__), args.fetch, args.output)


if __name__ == "__main__":
    main()
