"""Render finite runs, detector and held-out observation comparisons.

Optional inputs come from the validations listed in the gallery guide.
The three model calculations are independent of any external observations.
"""
import argparse
import csv
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from matplotlib.ticker import PercentFormatter
from matplotlib.colors import LinearSegmentedColormap
from render import ROOT, INK, SOFT, TEAL, RUST, OCEAN, PURPLE, PAPER, np, plate, finish


def survival(t, c, out):
    fig, a, b = plate(65, "Nonequilibrium dynamics   /   Survival",
                      "Which part of a surviving run do we see?",
                      "Twelve sites begin active on a ring. Activity can spread, but once every site goes dark the process cannot restart.")
    a.plot(t["time"], t["survival"], color=PURPLE, label="Survival probability")
    a.plot(t["time"], t["density"], color=TEAL, label="Active fraction among survivors")
    a.plot(t["time"], t["survival"]*t["density"], color=SOFT, ls="--", label="Active fraction over all runs")
    a.set(title="Starting from full activity", xlim=(0, 20), ylim=(0, 1.045),
          xlabel="Time in units of mean active lifetime", ylabel="Probability or fraction")
    a.legend(loc="upper right", bbox_to_anchor=(1.01, .997))
    for offset, key, label, color in [(-.2, "end", "Late snapshot", TEAL),
                                      (.2, "interior", "Interior of a long run", OCEAN)]:
        b.bar(c["count"]+offset, c[key], width=.39, color=color, label=label)
    b.set(title="Two limits conditioned on survival", xlim=(.35, 12.65), ylim=(0, .225),
          xlabel="Number of active sites", ylabel="Conditional probability", xticks=range(1, 13))
    b.yaxis.set_major_formatter(PercentFormatter(1))
    b.legend(loc="upper right")
    finish(fig, "survival", "Contact process   /   Active sites recover at rate one. Each active neighbor adds one "
           "to an inactive site’s activation rate.", out)


def theta(t, out):
    fig, a, b = plate(66, "Complex geometry   /   Genus two",
                      "Two coupled coordinates of a theta function",
                      "With independent coordinates, two lines of zeros intersect at the origin. Coupling the periods breaks that product structure.")
    fig.subplots_adjust(left=.09, bottom=.222, top=.699, wspace=.12, right=.868)
    points = np.unique(t["x"])
    palette = LinearSegmentedColormap.from_list("theta", [INK, OCEAN, TEAL, "#d2dba4", "#f6d798", RUST])
    maximum = 1.55
    for ax, title, field in [(a, "Diagonal period matrix", "product"), (b, "Off-diagonal entry  0.21 + 0.39i", "coupled")]:
        grid = t[field].reshape(len(points), -1)
        ax.grid(False)
        picture = ax.pcolormesh(points, points, grid, vmin=0, vmax=maximum, cmap=palette, shading="gouraud")
        ax.contour(points, points, grid, levels=np.arange(.2, 1.5, .2), colors=PAPER, linewidths=.65, alpha=.78)
        ax.set(title=title, xlabel="First real coordinate", ylabel="Second real coordinate",
               aspect="equal", xticks=np.linspace(-.5, .5, 5), yticks=np.linspace(-.5, .5, 5))
    scale = fig.add_axes([.878, .225, .014, .47])
    fig.colorbar(picture, cax=scale, label="Absolute value", ticks=[0, .3, .6, .9, 1.2, 1.5])
    finish(fig, "theta", "Both diagonal periods are 0.72i. Both parts of the characteristic equal (½, ½). "
           "Contours are spaced by 0.2 on a real slice.", out)


def camera(program, out):
    from reversal_reference import ring
    data, _ = ring(program)
    fig, a, b = plate(67, "Stochastic dynamics   /   Time reversal",
                      "A binary camera can hide a directional current",
                      "The ring favors clockwise steps. Every pair and triple of recorded labels is as probable as its reverse at stationarity.")
    a.set(title="Six hidden states, two observed labels", aspect="equal", xlim=(-1.48, 1.48), ylim=(-1.28, 1.28))
    a.set_axis_off()
    angles = np.pi/2 - np.arange(6) * np.pi/3
    states = np.column_stack([np.cos(angles), np.sin(angles)])
    for i, symbol in enumerate("001011"):
        x, y = states[i]
        for direction, color, width in [(1, TEAL, 2.6), (-1, RUST, 1.1)]:
            a.annotate("", xy=states[(i+direction) % 6], xytext=(x, y),
                       arrowprops=dict(color=color, lw=width, arrowstyle="-|>", mutation_scale=12,
                                       shrinkA=19, shrinkB=19, connectionstyle="arc3,rad=-.16"))
        a.scatter(x, y, s=1040, c=INK if symbol == "1" else PAPER, edgecolors=INK, lw=1.7, zorder=3)
        a.text(x, y, symbol, color=PAPER if symbol == "1" else INK, ha="center", va="center",
               fontsize=16, weight="bold", zorder=4)
    for y, value, color in [(.22, "Clockwise  75%", TEAL), (0, "Reverse  10%", RUST), (-.22, "Stay  15%", SOFT)]:
        a.text(0, y, value, color=color, weight="bold", ha="center", va="center", fontsize=10)
    k = np.arange(2, 9)
    for error, stride, color, marker, label in [
            (0, 1, TEAL, "o", "No label errors"), (.12, 1, RUST, "D", "12% label errors"),
            (0, 2, OCEAN, "s", "Every other frame")]:
        y = [data[error, stride, i][2]/(i-1) for i in k]
        b.plot(k, y, color=color, marker=marker, label=label, ms=5)
    b.set(title="Evidence from longer words", xlabel="Number of recorded frames", xticks=k,
          ylabel="Relative entropy  (nats per interval)", ylim=(-.009, .20))
    b.legend(loc="upper left")
    finish(fig, "camera", "The fully observed ring has a divergence of 1.310 nats per tick. "
           "Each curve uses the exact probabilities of all binary words.", out)


def rain(program, path, out):
    from rain_reference import verify, held_out_years, read, SUPPORT
    cases, _ = verify(program, path)
    run, fits, _, hist = cases[0]
    x = SUPPORT / 10.
    fig, a, b = plate(68, "Precipitation   /   Melbourne",
                      "A closer fit can lose its advantage in later years",
                      "Fit rain totals in 2009–2018, then score complete events in 2019–2025. Both models condition on a total of 0.2 to 10.0 mm.")
    a.axhline(0, color=SOFT, lw=.9, ls=":")
    measured = hist.cumsum()/hist.sum()
    for (alpha, rate, *_), color, label in [(fits[0], TEAL, "Power law"), (fits[2], RUST, "Tapered power law")]:
        predicted = SUPPORT**(-alpha)*np.exp(-rate*SUPPORT)
        a.step(x, (predicted.cumsum()/predicted.sum()-measured)*100, where="post", color=color, label=label, lw=1.8)
    a.set(title=f"Fit to {int(run[6]):,} events", xlabel="Event total  (mm)", xlim=(.1, 10.05),
          ylabel="Model minus observed CDF  (points)", ylim=(-3.95, 4.8))
    a.legend(loc="upper right")
    year, n, delta = np.array(held_out_years(*read(path), fits)).T
    b.bar(year, delta*1000, width=.62, color=np.where(delta > 0, RUST, TEAL))
    b.axhline(0, color=INK, lw=1)
    b.set(title=f"Test on {int(n.sum()):,} later events", xlabel="Year the event began", xticks=year,
          ylabel="Tapered minus power score  (× 10⁻³)", ylim=(-15, 10))
    b.tick_params(axis="x", labelsize=9)
    b.text(.97, .915, "Taper fits better", transform=b.transAxes, color=RUST, ha="right", fontsize=10)
    b.text(.04, .058, "Power fits better", transform=b.transAxes, color=TEAL, fontsize=10)
    finish(fig, "rain-events", "Open-Meteo and Copernicus   /   Consecutive hours with at least 0.1 mm. "
           "CDF in percentage points. Mean log score in nats per event.", out)


def alanine(program, cache, out):
    sys.path.insert(0, str(ROOT/"domains/molecular-science/kinetics/tests"))
    from alanine import calculate, load
    measured = calculate(program, load(cache))
    lag = np.array([1, 2, 5, 10, 20, 50, 100, 200])
    wait, duration = np.array([measured[i, "summary"][[2, 4]] for i in lag]).T
    error = np.array([measured[i, "error"][1] for i in lag])
    fig, a, b = plate(69, "Molecular kinetics   /   Alanine dipeptide",
                      "Waiting for a transition and making it",
                      "A six-state model of two backbone angles estimates how long it takes to reach state 5 from state 0. Sampling changes both clocks.")
    for ax in [a, b]:
        ax.set_xscale("log")
        ax.set(xlim=(.8, 253), xticks=lag, xticklabels=lag, xlabel="Model lag  (ps)")
    a.errorbar(lag, wait/1000, yerr=error/1000, fmt="o-", color=OCEAN, ecolor=SOFT,
               ms=6, capsize=4, elinewidth=1.3, lw=2)
    a.set(title="First passage from state 0", ylabel="Mean waiting time  (ns)", ylim=(0, 85))
    b.set_yscale("log")
    b.plot(lag, duration, "o-", color=TEAL, ms=6)
    b.plot(lag, lag, "--", color=SOFT, lw=1.5, label="One lag")
    b.set(title="Last departure to arrival", ylabel="Mean duration of a successful path  (ps)",
          yticks=[1, 3, 10, 30, 100, 300, 1000], yticklabels=[1, 3, 10, 30, 100, 300, 1000])
    b.legend(loc="upper left")
    finish(fig, "passage", "Freie Universität Berlin, mdshare   /   Two 250 ns simulations at 300 K. "
           "Bars give one jackknife standard error from ten 50 ns blocks.", out)


def wallaby(program, cache, out):
    sys.path.insert(0, str(ROOT/"domains/geography/trajectories/tests"))
    import validate_wallaby as site
    days, indices = site.observations(cache)
    dates = np.array([np.datetime64(site.date(d)) for d in days])
    year = dates.astype("datetime64[Y]")
    decimal = 1970 + year.astype(int) + (dates-year).astype(int)/365.25
    split = int(np.sum(year < np.datetime64("2021")))
    y = indices[:, 0]
    args = (program, days, y, split, (.8, .04, 5, 2, 1, 3))
    _, _, _, _, smooth, test = site.evaluate(*args, 6, 2, .15)
    baseline = site.evaluate(*args, 0, 2, .15)[-1]
    fig, a, b = plate(70, "Satellite observation   /   Wallaby Creek",
                      "A clear change and an uncertain recovery",
                      "Terra MODIS recorded a sharp drop in vegetation greenness in February 2009. The models below use observations through 2020.")
    a.axvline(2009.095, lw=1, color=RUST, ls="--")
    a.scatter(decimal[:split], y[:split], color=SOFT, s=9, alpha=.5, lw=0, label="NDVI")
    a.plot(decimal[:split], smooth[:, 2], lw=2.1, color=TEAL, label="Seasonal terms removed")
    a.set(title="Vegetation index and smoothed level", xlabel="Year", xlim=(2000.6, 2021.4), xticks=[2001, 2005, 2009, 2013, 2017, 2021],
          ylim=(.22, .96), ylabel="Normalized difference vegetation index")
    a.legend(loc="lower right", borderaxespad=.2)
    a.text(2008.55, .37, "2009 fire", ha="right", color=RUST, fontsize=10)
    t = decimal[split:]
    b.scatter(t, y[split:], s=16, color=SOFT, alpha=.85, lw=0, label="Held out")
    b.plot(t, test[:, 0], color=TEAL, lw=1.9, label="Multiple breaks")
    b.plot(t, baseline[:, 0], color=PURPLE, lw=1.8, ls="--", label="No breaks")
    b.set(title="Forecasts for 96 later observations", xlabel="Year", xlim=(2020.94, 2026.05),
          ylim=(.70, .97), ylabel="Vegetation index on a closer scale", xticks=range(2021, 2027))
    b.legend(loc="lower left", ncol=2, borderaxespad=.22)
    finish(fig, "wallaby", "NASA LP DAAC MOD13Q1 via ORNL DAAC   /   Wallaby Creek, Victoria. "
           "Forecast RMSE was 0.0388 with breaks and 0.0320 without.", out)


def baltimore(program, record, out):
    sys.path.insert(0, str(ROOT/"domains/policy/pathways/tests"))
    from baltimore import histories
    cases = []
    for partial in [False, True]:
        scenarios = histories(record, partial)
        text = "\n".join(" ".join(map(str, row)) for row in scenarios)
        output = subprocess.check_output([program], text=True, input=text)
        rows = {key: np.array(values, float) for key, *values in
                (line.split() for line in output.splitlines())}
        # Compare the monitored policy with the same branch actions throughout.
        np.testing.assert_array_equal(rows["nested_free_actions"], [3, 4, 2, 6, 4])
        cases.append(rows["nested_free"][[3, 1]])
        if not partial:
            levels = scenarios
    fig, a, b = plate(71, "Decision analysis   /   Baltimore",
                      "One flagged observation changes a planning choice",
                      "A hypothetical plan expands now and uses a measurement to decide on a second expansion. The model tests a 6.5% limit.")
    for values, label, color in zip(levels, [1906, 1926, 1946, 1966, 2006], [OCEAN, TEAL, PURPLE, SOFT, RUST]):
        a.plot(range(4), np.r_[0, values], color=color, marker="o", ms=5, label=f"{label}–{str(label+19)[-2:]}",
               lw=2.65 if label == 2006 else 1.6)
    a.set(title="Historical changes in relative sea level", xlabel="Year within each 20-year period",
          ylabel="Change from first five-year mean  (mm)", xticks=range(4),
          xticklabels=["1–5", "6–10", "11–15", "16–20"], ylim=(-7, 110))
    a.legend(loc="upper left", fontsize=9)
    b.axvline(6.5, color=INK, ls="--", lw=1.3, zorder=0.7)
    b.text(6.4, 1.57, "Service limit  6.5%", ha="right", va="top", fontsize=10)
    for i, (label, color) in enumerate([("Nominal", TEAL), ("Stressed", RUST)]):
        y = np.array([1, 0]) + .145*(1-2*i)
        values = np.array(cases)[:, i]*100
        b.barh(y, values, height=.24, color=color, label=label)
        for x, pos in zip(values, y):
            b.text(x-.13, pos, f"{x:.2f}%", color=PAPER, fontsize=10, weight="bold", ha="right", va="center")
    b.set(title="Same monitored policy, two sample choices", xlim=(0, 9), ylim=(-.85, 1.7),
          xlabel="Probability of any service breach  (%)", yticks=[1, 0], yticklabels=["All five\nperiods", "Omit\n2006–25"])
    b.legend(loc="lower left", ncol=2)
    finish(fig, "baltimore", "PSMSL station 148   /   The 2012 mean has incomplete coverage. "
           "The model uses equally weighted historical scenarios and illustrative costs.", out)


def california(program, panel, work, out):
    with panel.open() as stream:
        rows = list(csv.DictReader(stream, delimiter=";"))
    names = sorted({r["State"] for r in rows} - {"California"}) + ["California"]
    lookup = {(r["State"], int(r["Year"])): r["PacksPerCapita"] for r in rows}
    if len(names) != 39 or len(lookup) != len(rows) or len(rows) != 39*31:
        raise ValueError("expected the annual Proposition 99 panel")
    text = " ".join(lookup[s, y] for s in names for y in range(1970, 2001))
    subprocess.run([program, "--california"], cwd=work, input=text, text=True, check=True)
    path, bands = (np.genfromtxt(work/f"{name}.csv", names=True, delimiter=",") for name in ("packs", "donors"))
    fig, a, b = plate(72, "Policy evaluation   /   California",
                      "One fitted history, many possible comparisons",
                      "Keep the fitted date weights fixed. Vary the weights of 38 other states within a tolerance on each pre-policy year.")
    a.axvspan(1988.5, 2000.5, color="#ece8df")
    a.plot(path["year"], path["observed"], color=TEAL, label="California")
    a.plot(path["year"], path["synthetic"], color=PURPLE, label="Adjusted donor series", ls="--")
    a.text(1989.1, 127, "Post-policy", color=SOFT, fontsize=10)
    a.set(title="Proposition 99 comparison", xlabel="Year", ylabel="Annual cigarette packs per person",
          xlim=(1969.5, 2000.5), ylim=(36, 134))
    a.legend(loc="lower left")
    x = bands["tolerance"]
    b.fill_between(x, bands["lower"], bands["upper"], facecolor=OCEAN, alpha=.17, lw=0)
    for key in ("lower", "upper"):
        b.plot(x, bands[key], lw=1.7, color=OCEAN)
    b.plot(x, bands["estimate"], color=PURPLE, ls="--", label="Original estimate")
    b.text(1.43, -11.1, "Feasible range", color=OCEAN, ha="right", fontsize=11)
    b.set(title="Possible mean differences, 1989–2000", xlabel="Allowed change from the fitted path  (packs)",
          ylabel="Packs per person per year", xlim=(0, 1.5), ylim=(-26, 0), xticks=[0, .3, .6, .9, 1.2, 1.5])
    b.legend(loc="upper left")
    finish(fig, "donor-history", "synthdid California panel   /   Shading on the right shows sensitivity "
           "to alternative matches. Causal interpretation needs additional assumptions.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="directory with plot_readouts and plot_baltimore")
    parser.add_argument("--fields", type=Path, help="directory from check-field-methods.mjs")
    parser.add_argument("--rain", type=Path, help="Melbourne hourly JSON")
    parser.add_argument("--alanine", type=Path, help="directory with verified mdshare dihedrals")
    parser.add_argument("--wallaby", type=Path, help="directory of cached MODIS responses")
    parser.add_argument("--baltimore", type=Path, help="PSMSL annual file for station 148")
    parser.add_argument("--california", type=Path, help="public synthdid CSV")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    args = parser.parse_args()
    if not args.fields and (args.rain or args.alanine or args.wallaby):
        parser.error("the record comparisons need --fields")
    sys.path.insert(0, str(ROOT/"foundations/klimax/criticality/tests"))
    build = args.build.resolve()
    out = args.output
    out.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=build) as tmp:
        work = Path(tmp)
        subprocess.run([build/"plot_readouts"], check=True, cwd=tmp)

        def table(name):
            return np.genfromtxt(work/f"{name}.csv", delimiter=",", names=True)

        survival(table("survival"), table("occupation"), out)
        theta(table("theta"), out)
        if args.california:
            california(build/"plot_readouts", args.california, work, out)
    if args.fields:
        camera(args.fields/"klimax/check_klimax_reversal", out)
    if args.rain:
        rain(args.fields/"klimax/check_klimax_bursts", args.rain, out)
    if args.alanine:
        alanine(args.fields/"molecular_science/check_molecular_science_reactive", args.alanine, out)
    if args.wallaby:
        wallaby(args.fields/"geography/trajectories/check_geography_trajectories", args.wallaby, out)
    if args.baltimore:
        baltimore(build/"plot_baltimore", args.baltimore, out)


if __name__ == "__main__":
    main()
