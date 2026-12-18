"""Compare two stellar periods, coexistence measurements, radar, rail and trade scenarios."""
import argparse
import csv
from pathlib import Path
import subprocess
import sys

from render import ROOT, INK, SOFT, TEAL, RUST, OCEAN, PURPLE, PAPER, plate, finish, np
from matplotlib.colors import ListedColormap


def star(dots, waves, out):
    fig, a, b = plate(52, "Stellar variability   /   Stripe 82", "Which period lines up the observations?",
                      "The same 269 measurements of RR Lyrae star 1019544 are folded at two candidate periods. Brighter points are higher.")
    fig.subplots_adjust(left=.10, right=.955, wspace=.13)
    for j, ax in enumerate((a, b)):
        for k, color in enumerate((PURPLE, OCEAN, TEAL, RUST, INK)):
            d = dots[(dots["candidate"] == j) & (dots["band"] == k)]
            w = waves[(waves["candidate"] == j) & (waves["band"] == k)]
            def shifted(x):
                return x - np.mean(d["mag"]) + 1.2*k
            ax.scatter(d["phase"], shifted(d["mag"]), color=color, s=11, alpha=.7)
            ax.plot(w["phase"], shifted(w["mag"]), lw=1.4, color=color)
        title = ["Strongest peak", "Daily alias"][j]
        ax.set(title=f"{title}   /   {w['period'][0]:.7f} days", xlim=(0, 1), ylim=(5.3, -.73),
               xlabel="Phase  (cycles)", yticks=1.2*np.arange(5), yticklabels=list("ugriz"))
    a.set_ylabel("Filter")
    finish(fig, "stellar-alias", "Sesar et al. (2010), SDSS via astroML   /   Six harmonics, centered within each filter "
           "and spaced by 1.2 magnitudes for display.", out)


def mixtures(scenarios, out):
    fig, a, b = plate(53, "Liquid equilibrium   /   Water and 2-methyltetrahydrofuran",
                      "Testing a phase boundary at higher temperatures",
                      "The fit uses six spectroscopy pairs. The chromatography data were withheld, including three higher temperatures.")
    fig.subplots_adjust(left=.10, right=.965, wspace=.29)
    for ax, key, title in [(a, "lean", "Water-rich liquid"), (b, "rich", "Solvent-rich liquid")]:
        ax.axvspan(343.15, 430, color="#ece7d9")
        for i, t in enumerate(scenarios):
            x, ix = np.unique(t["T"], return_index=True)
            ax.plot(x, t[key+"_model"][ix], color=[SOFT, TEAL][i], lw=[1.6, 2.3][i],
                    ls=["--", "-"][i], label="Model, α = " + ["0.15", "0.30"][i])
        for i, color, marker in [(0, OCEAN, "o"), (1, RUST, "D")]:
            rows = t[t["held"] == i]
            ax.scatter(rows["T"], rows[key], color=color, edgecolor=PAPER, lw=.75, s=42, marker=marker,
                       label=["Spectroscopy", "Chromatography"][i], zorder=3)
        ax.set(title=title, xlabel="Temperature  (K)", xlim=(286, 430), xticks=[300, 330, 360, 390, 420])
        ax.set_ylabel("Solvent mole fraction")
    a.legend(loc="upper right", facecolor=PAPER, edgecolor="none", frameon=True)
    finish(fig, "liquid-branches", "Glass et al. (2017), NIST ThermoML   /   Shading marks extrapolation. "
           "Lines connect NRTL predictions at the measurement temperatures.", out)


def radar(t, out):
    fig, *axes = plate(54, "Radar   /   Búzi, Mozambique", "The detection count depends on the noise model",
                       "Each panel compares the same two Sentinel-1 acquisitions. Only the assumed effective number of looks changes.", 3)
    fig.subplots_adjust(left=.082, right=.96, bottom=.26, top=.688, wspace=.12)
    # Each row covers 4 by 4 source pixels. Use the actual center spacing.
    x = np.unique(t["longitude"])
    y = np.unique(t["latitude"])
    dx, dy = np.diff(x).mean(), np.diff(y).mean()
    extent = x[0]-dx/2, x[-1]+dx/2, y[0]-dy/2, y[-1]+dy/2
    aspect = 1/np.cos(np.deg2rad(np.mean(y)))
    for i, (ax, looks) in enumerate(zip(axes, [8, 16, 32])):
        hits = t["by"+str(looks)] <= .05
        before = t["before_db"].reshape(len(y), len(x))
        ax.imshow(before, vmin=-20, vmax=-5, extent=extent, aspect=aspect,
                  cmap="Greys_r", origin="upper", interpolation="nearest")
        colored = np.ma.masked_where(~hits, np.ones(hits.shape)).reshape(before.shape)
        ax.imshow(colored, extent=extent, aspect=aspect, cmap=ListedColormap(["#ff5733"]),
                  origin="upper", interpolation="nearest")
        ax.set_title(f"{looks} looks   /   {hits.sum():,} flagged", fontsize=12)
        ax.set(xticks=[34.42, 34.46, 34.50], yticks=[-19.91, -19.87, -19.83])
        ax.ticklabel_format(useOffset=False)
        if i:
            ax.tick_params(labelleft=False)
        ax.grid(False)
    axes[0].set_ylabel("Latitude  (°)")
    axes[1].set_xlabel("Longitude  (°)")
    fig.text(.52, .133, "Gray shows the 13 March return. Orange marks candidate darkening by 19 March after multiplicity adjustment.",
             fontsize=10, color=SOFT, ha="center")
    finish(fig, "radar-looks", "Contains modified Copernicus Sentinel data (2019), processed by Digital Earth Africa. "
           "A change in backscatter alone cannot confirm flooding.", out)


def access(stations, origin, rides, out):
    fig, a, b = plate(55, "Rail access   /   Melbourne", "How far can a passenger go in an hour?",
                      "From Box Hill at 07:45 on 2 December 2026. A transfer takes at least three minutes. The origin counts as reachable.")
    fig.subplots_adjust(wspace=.29)
    lon, lat = [np.array([float(row[k]) for row in stations]) for k in ("longitude", "latitude")]
    x = (lon - lon[origin]) * (111.32 * np.cos(np.deg2rad(lat[origin])))
    y = (lat - lat[origin]) * 111.1
    arrivals = np.vstack([rides["minutes"][rides["boardings"] == i] for i in [1, 2, 3]])
    arrivals = np.where(arrivals < 0, np.inf, arrivals)
    a.grid(False)
    a.scatter(x, y, s=17, color="#c6cdca")
    for i, color in reversed(list(enumerate([RUST, OCEAN, TEAL]))):
        times = arrivals[i]
        ok = times <= 60
        a.scatter(x[ok], y[ok], s=17, color=color)
        elapsed = np.sort(times[times <= 120])
        b.step(np.r_[elapsed, 120], np.r_[1+np.arange(len(elapsed)), len(elapsed)], color=color, where="post",
               label=("One train" if i == 0 else f"≤ {i+1} trains") + f"   ·   {ok.sum()} in one hour", lw=2.)
        b.scatter(60, ok.sum(), s=50, color=color, zorder=5, edgecolor=PAPER)
    a.scatter([0], [0], marker="*", s=140, color=INK, edgecolor=PAPER, zorder=5)
    a.annotate("Box Hill", xy=(0, 0), xytext=(14, 17), weight="bold", fontsize=10, color=INK,
               arrowprops={"arrowstyle": "-", "lw": 1, "color": INK})
    a.set_aspect("equal", adjustable="datalim")
    a.set(title="Fewest trains within 60 minutes", xlabel="East of Box Hill  (km)", ylabel="North  (km)")
    b.axvline(60, color=INK, ls=":", lw=1.3)
    b.set(title="Reachable stations by time allowed", ylabel="Stations", xlabel="Minutes", xlim=(0, 120),
          ylim=(0, 235), xticks=np.arange(0, 121, 30))
    b.legend(loc="upper left", fontsize=9, frameon=True, framealpha=.94, edgecolor="none", facecolor=PAPER)
    finish(fig, "rail-access", "Victoria Department of Transport and Planning, modified (CC BY 4.0)   /   "
           "Scheduled trains only. Gray stations take over an hour or are unreachable.", out)


def trade(t, out):
    fig, a, b = plate(56, "Economics   /   Bilateral trade", "One cost shock, thirty different responses",
                      "International trade cost factors rise by 10% in a closed sample. Each point represents one economy in the model.")
    share = 100*t["domestic"]
    loss = 100*(1-t["consumption"])
    marginal = -100*np.expm1(t["local_log"])
    for ax in [a, b]:
        ax.set_ylim(0, 7.8)
    a.scatter(share, loss, color=TEAL, s=50, edgecolor=PAPER, alpha=.92)
    for code in ("HKG", "CAN", "USA", "BRA"):
        j = np.flatnonzero(t["code"] == code)[0]
        a.annotate(code, (share[j], loss[j]), xytext=(8, 30) if code == "USA" else (5, 6),
                   textcoords="offset points", color=INK, fontsize=9,
                   arrowprops={"arrowstyle": "-", "lw": .8, "color": SOFT} if code == "USA" else None)
    a.set(title="Exposure and real consumption", xlabel="Domestic share of purchases  (%)", xlim=(10, 98),
          ylabel="Consumption loss  (%)")
    b.plot([0, 8], [0, 8], color=INK, ls=":", lw=1.35)
    b.scatter(marginal, loss, color=OCEAN, edgecolor=PAPER, s=48, alpha=.92)
    b.text(.5, 6.6, "Dotted line shows agreement", fontsize=10, color=SOFT)
    b.set(title="Local approximation and full solution", xlabel="Loss from first-order log change  (%)",
          ylabel="Loss at new equilibrium  (%)", xlim=(0, 7.8))
    finish(fig, "trade-cost", "Herman, gegravity sample (2006)   /   One sector, fixed transfers and trade elasticity 4. "
           "The shock is hypothetical. Other trade partners are excluded.", out)


def main(args):
    data = args.build.resolve() / "measurements-data"
    data.mkdir(exist_ok=True, parents=True)
    args.output.mkdir(exist_ok=True, parents=True)
    binary = args.build.resolve() / "plot_measurements"
    domains = ROOT / "domains"

    def table(name):
        return np.genfromtxt(data / f"{name}.csv", delimiter=",", names=True, dtype=None, encoding="utf8")

    if args.star:
        subprocess.run([binary, "period", args.star.resolve()], cwd=data, check=True)
        star(table("phases"), table("waves"), args.output)
    if args.liquid:
        for alpha in (".15", ".3"):
            subprocess.run([sys.executable, domains / "chemistry/phases/tests/thermoml.py", args.liquid / "check_chemistry_miscibility",
                            "--alpha", alpha, "--cache", args.liquid_cache or args.liquid,
                            "--output", data / f"model{alpha}.csv"], check=True)
        mixtures([table("model.15"), table("model.3")], args.output)
    if args.radar:
        subprocess.run([sys.executable, domains / "geography/remote_sensing/tests/validate_radar.py",
                        args.radar / "remote_sensing/check_geography_sar", "--cache", args.radar_cache or data,
                        "--output", data / "radar.csv"], check=True)
        radar(table("radar"), args.output)
    if args.rail:
        with (args.rail / "stations.tsv").open(encoding="utf-8") as src:
            stations = list(csv.DictReader(src, delimiter="\t"))
        if [int(s["index"]) for s in stations] != list(range(225)):
            raise ValueError("unexpected station order")
        origin, = [int(s["index"]) for s in stations if s["gtfs_id"] == "vic:rail:BOX"]
        subprocess.run([binary, "rail", args.rail.resolve() / "melbourne.tsv", str(origin)], cwd=data, check=True)
        access(stations, origin, table("rides"), args.output)
    if args.trade:
        subprocess.run([sys.executable, domains / "economics/equilibrium/tests/reference.py", "--sample", args.trade,
                        "--binary", args.build / "plot_trade", "--output", data / "trade.csv"], check=True)
        trade(table("trade"), args.output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    parser.add_argument("--star", type=Path, help="prepared Stripe 82 file")
    parser.add_argument("--liquid", type=Path, help="chemistry build directory")
    parser.add_argument("--liquid-cache", type=Path, help="directory containing liquid.json")
    parser.add_argument("--radar", type=Path, help="geography build directory")
    parser.add_argument("--radar-cache", type=Path, help="existing paired Sentinel-1 window cache")
    parser.add_argument("--rail", type=Path, help="directory with stations.tsv and melbourne.tsv")
    parser.add_argument("--trade", type=Path, help="pinned sample_gravity_data.csv")
    options = parser.parse_args()
    if not any((options.star, options.liquid, options.radar, options.rail, options.trade)):
        parser.error("request at least one experiment")
    main(options)
