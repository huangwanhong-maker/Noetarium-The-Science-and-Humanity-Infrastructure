"""Plates 137–139. Time sampling, dependence and delayed responses."""
import argparse
from pathlib import Path

from assumptions import reader, cached, output
from render import ROOT, SOFT, OCEAN, RUST, TEAL, PURPLE, plate, finish, np
from matplotlib.ticker import PercentFormatter


def ghent(fields, path, fetch, out):
    m = reader("domains/climate/humid_heat/examples/check_ghent.py")
    cached(path, list(m.SHA256), fetch)
    rows = m.parse(output(fields/"climate/example_climate_ghent", m.payload(m.data(path))))
    fig, a, b = plate(137, "Urban climate   /   Ghent, Belgium",
                      "Does humidity stay together through the day?",
                      "Two ways to rearrange seven days of measurements give the same mean count and very different spreads.")
    fig.subplots_adjust(left=.09, bottom=.224, wspace=.32)
    for site, label, color in [(1, "Canopy", TEAL), (2, "Pavement", RUST)]:
        values = rows["station", 1, site][:, :, 3]
        a.plot(np.asarray(m.SLOTS)/4, values.mean(axis=0), lw=2.3, color=color, label=label)
    a.axhline(18, lw=1.2, color=SOFT, ls="--")
    a.set(title="Mean thermodynamic wet bulb", xlabel="Local hour   /   CEST", ylabel="Temperature  (°C)")
    a.legend(loc="lower right")
    for tag, name, color in [("blocks", "Intact days", OCEAN), ("clock", "Separate times", PURPLE)]:
        observed, _, _, first, *counts = rows[tag, 1, 2, 1]
        mass = np.array(counts)/sum(counts)
        b.plot(first+np.arange(len(mass)), mass, color=color, lw=2, label=name)
    b.axvline(observed, lw=1.6, ls="--", color=RUST, label=f"Observed  {observed:g}")
    b.set(xlim=(18, 136), title="Pavement exposure under rearrangement",
          xlabel="Quarter hours at or above 18 °C", ylabel="Probability")
    b.yaxis.set_major_formatter(PercentFormatter(1, 0))
    b.legend(loc="upper right")
    finish(fig, "ghent-days", "Hellebosch et al.  /  9–15 June 2023  ·  252 daytime intervals per site. The rearrangements describe dependence assumptions.", out)


def echoes(fields, path, fetch, out):
    m = reader("domains/astronomy/reverberation/examples/ngc5548.py")
    seasons = m.load(path, fetch)
    rows = m.run(fields/"astronomy/reverberation/example_astronomy_ngc5548", seasons)
    fig, a, b = plate(138, "Astronomy   /   NGC 5548",
                      "When the missing line fluxes return",
                      "The final quarter of each season can move the estimated delay in either direction. Season 12 is the largest revision.")
    fig.subplots_adjust(left=.089, bottom=.22, wspace=.28)
    x = np.arange(1, 14)
    for tag, name, color in [("before", "Withheld", OCEAN), ("after", "Restored", RUST)]:
        lag = [rows[tag, k, 2] @ m.LAGS for k in x]
        if tag == "before":
            old = lag
        else:
            a.vlines(x, old, lag, colors=SOFT, lw=1.6)
        a.scatter(x, lag, s=42, color=color, label=name, zorder=3)
        b.bar(m.LAGS + (-.4 if tag == "before" else .4), rows[tag, 12, 2], width=.8, color=color, label=name)
    a.set(xticks=x, ylim=(0, 46), xlabel="Observing season", ylabel="Delay  (days)", title="Posterior mean delay of Hβ")
    a.legend(loc="upper left", ncol=2)
    b.set(xlabel="Delay  (days)", title="Season 12   /   probability by delay", ylim=(0, 1.05))
    b.yaxis.set_major_formatter(PercentFormatter(1, 0))
    b.legend(loc="upper center")
    finish(fig, "line-echoes", "AGN Watch  /  13 seasons  ·  Six-day response width. Fits use all continuum observations and a fixed driver model.", out)


def pacific(fields, path, fetch, out):
    m = reader("foundations/klimax/passages/examples/pacific.py")
    rows = m.run(fields/"klimax/example_klimax_pacific", m.load(path, fetch))
    fig, a, b = plate(139, "Climate   /   Equatorial Pacific",
                      "Crossings lost between observations",
                      "The monthly record contains six cold-to-warm crossings. A seasonal model recovers some of the passages hidden by gaps.")
    fig.subplots_adjust(left=.086, bottom=.22, wspace=.3)
    x = np.arange(4)
    gaps = [1, 3, 6, 12]
    for col, name, color, shift in [(0, "Observed", RUST, -.18), (2, "Reconstructed", OCEAN, .18)]:
        avg = [np.mean([rows["passages", 1, k*100+j][col] for j in range(k)]) for k in gaps]
        a.bar(x+shift, avg, width=.36, label=name, color=color)
    a.set(xticks=x, xticklabels=gaps, ylim=(0, 7.7), xlabel="Months between visits",
          ylabel="Crossings", title="Mean across starting months")
    a.legend(ncol=2, loc="upper center")
    for gap, color, label in [(3, TEAL, "Quarterly"), (12, PURPLE, "Annual")]:
        matrix = np.array([rows["law", 1, gap*100+j] for j in range(gap)])
        b.plot(np.arange(13), matrix.mean(axis=0)[:13], "o-", lw=2, ms=5, color=color, label=label)
    b.axvline(6, color=SOFT, ls="--", lw=1.4)
    b.set(title="Reconstructed count distribution", xlabel="Completed crossings", ylabel="Probability")
    b.yaxis.set_major_formatter(PercentFormatter(1, 0))
    b.legend(loc="upper right")
    finish(fig, "pacific-crossings", "NOAA PSL  /  Niño 3.4, 2000–2025  ·  Thresholds at ±0.80 °C. Both endpoints retained. The dashed line marks the complete record.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fields", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    parser.add_argument("--fetch", action="store_true")
    plots = [ghent, echoes, pacific]
    for fn in plots:
        parser.add_argument("--"+fn.__name__, type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if not any(getattr(args, fn.__name__) for fn in plots):
        parser.error("Select one or more studies")
    for fn in plots:
        path = getattr(args, fn.__name__)
        if path:
            fn(args.fields, path, args.fetch, args.output)
