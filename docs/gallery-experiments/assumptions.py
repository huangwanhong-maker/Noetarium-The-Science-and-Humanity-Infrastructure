"""Plates 119–126. Which assumptions change the result?"""
import argparse
from pathlib import Path
import subprocess

from evidence import reader
from transfer import cached
from render import ROOT, INK, SOFT, OCEAN, RUST, TEAL, PURPLE, PAPER, plate, finish, np
from matplotlib.ticker import PercentFormatter


def output(binary, stream=""):
    return subprocess.check_output([binary.resolve()], text=True, input=stream)


def quake(fields, path, fetch, out):
    m = reader("foundations/klimax/triggering/examples/ridgecrest.py")
    catalogues = m.selections(path, fetch)
    raw = output(fields/"klimax/example_klimax_triggering", m.payload(catalogues, 0))
    fig, a, b = plate(119, "Criticality   /   Ridgecrest, California",
                      "A change in background alters the inferred triggering",
                      "Model the underlying decline and the fitted branching ratio falls. The later record gives only a weak upper bound.")
    fig.subplots_adjust(left=.185, right=.965, bottom=.218, wspace=.18)
    labels = ["Primary", "Omit one event", "Magnitude ≥ 3", "Add first day", "Empty history"]
    a.set_yticks(range(5), labels)
    b.set_yticks(range(5), [""]*5)
    for ax in a, b:
        ax.axvline(1., ymax=.84, color=RUST, ls="--", lw=1.6)
        ax.set_ylim(4.65, -1.12)
    for i in range(5):
        for model, name, color in [(0, "Constant", OCEAN), (1, "Omori", TEAL)]:
            prefix = f"{i} {model} "
            train = [v for v in raw.splitlines() if v.startswith("train "+prefix)]
            v = np.array(train[0].split()[3:], dtype=float)
            y = i+(.14 if model else -.14)
            a.plot(v[5:7], [y]*2, color=color, lw=2.2)
            a.plot(v[2], y, marker="o" if model else "s", color=color, ms=6)
            intervals = sorted([list(map(float, s.split()[4:])) for s in raw.splitlines()
                                if s.startswith("band "+prefix)])
            lo, hi = intervals[0]
            for start, end in intervals[1:]:
                if start > hi:
                    raise ValueError("disconnected mass set")
                hi = max(end, hi)
            b.plot([lo, hi], [y]*2, lw=2.2, color=color, marker="|", ms=8, label=name if not i else None)
    a.set(title="Days 2–30", xlabel="Fitted ratio and profile support", xlim=(0, 1.14))
    b.set(title="Days 30–90", xlabel="95% set for the branching ratio", xlim=(-.06, 2.25))
    b.legend(loc="upper center", bbox_to_anchor=(.5, 1.01), ncol=2)
    finish(fig, "aftershock-ratio", "CaltechDATA   /   AWR v2. The second row omits one event from a pair 1 ms apart. "
           "Dashed lines mark a branching ratio of one.", out)


def rail(fields, path, fetch, out):
    m = reader("domains/urban-science/reliability/examples/check_utrecht.py")
    cached(path, m.DIGESTS, fetch)
    path.mkdir(parents=True, exist_ok=True)
    days, payload = m.slots(path)
    raw = output(fields/"urban/example_urban_utrecht", payload)
    rows = [line.split() for line in raw.splitlines()]
    regrets = {int(row[1]): int(row[2])/60 for row in rows if row[0] == "regret"}
    cap = min(regrets, key=regrets.get)
    costs = {(date, int(limit)): (float(values[2])+100*float(values[8]))/60
             for tag, date, seats, walk, limit, *values in (r for r in rows if r[0] == "replay")
             if (seats, walk) == ("60", "240")}
    delta = np.array([costs[date, cap]-costs[date, 0] for date in list(days)[31:]])
    np.testing.assert_allclose([cap, len(delta), delta[13]], [60, 28, -3771])
    fig, a, b = plate(120, "Urban transport   /   Utrecht Centraal",
                      "One day accounts for nearly all of the modeled gain",
                      "A one-minute limit minimizes worst-case regret in January. In February it changes the modeled cost on six days.")
    fig.subplots_adjust(left=.085, right=.955, bottom=.217, wspace=.33)
    a.bar(m.CAPS, [regrets[t] for t in m.CAPS], width=37, color=[TEAL if t == cap else OCEAN for t in m.CAPS])
    a.set(title="January schedule", ylabel="Maximum regret  (passenger-min)", xlabel="Maximum hold  (s)",
          xticks=m.CAPS, ylim=(0, 7000))
    b.axhline(0, lw=1.2, color=SOFT)
    x = np.arange(1, 29)
    b.vlines(x, 0, delta, lw=2.5, color=TEAL)
    b.scatter(x, delta, c=np.where(delta == 0, SOFT, np.where(delta < 0, TEAL, RUST)), s=30)
    b.set(title="February replay at 60 seconds", ylabel="Change in passenger-minutes", xlabel="Day of February 2025",
          xticks=[1, 7, 14, 21, 28], ylim=(-4180, 480))
    b.text(15.1, -3730, "−3,771", color=TEAL, weight="bold")
    b.text(2, -1090, "Mean without 14 Feb", color=SOFT)
    b.text(2, -1490, f"{np.delete(delta, 13).mean():.1f} per day", color=INK, weight="bold")
    finish(fig, "holding-cost", "Rijden de Treinen   /   CC BY 4.0. Simulated riders, 60 seats, four minutes to walk, "
           "100 through riders. Negative changes save time.", out)


def sheaf(fields, out):
    from fractions import Fraction

    binary = fields/"morphe/topology/example_morphe_sheaf"
    raw = subprocess.check_output([binary, "--all"], text=True)
    fig, a, b = plate(121, "Algebraic topology   /   Persistent sheaf Laplacians",
                      "Can two sensor readings extend without conflict?",
                      "At first all equal readings agree. Two more constraints leave the origin as the only pair with zero cost.")
    fig.subplots_adjust(left=.082, right=.935, bottom=.229, wspace=.14)
    s = np.linspace(-1.5, 1.5, 321)
    x, y = np.meshgrid(s, s)
    for j, ax in enumerate([a, b], 1):
        row, = [line for line in raw.splitlines() if line.startswith(f"pair sensors 0 0 {j} ")]
        values = list(map(Fraction, row.split()[5:]))
        if values[:2] != [2-j, 2] or sum(values[6:10]) != [0, Fraction(20, 29)][j-1]:
            raise ValueError("sensor metric or nullity")
        q = np.array(values[6:10], float).reshape(2, 2)
        z = q[0, 0]*x*x+2*q[1, 0]*x*y+q[1, 1]*y*y
        ax.grid(False)
        art = ax.imshow(np.maximum(z, 0.), origin="lower", extent=(-1.5, 1.5, -1.5, 1.5),
                        cmap="YlGnBu", vmin=0, vmax=12)
        ax.contour(x, y, z, [.1, .5, 1, 2, 4, 8], colors=OCEAN, linewidths=.75)
        if j == 1:
            ax.plot(s, s, color=RUST, lw=2)
        else:
            ax.scatter([0], [0], c=RUST, s=54)
        ax.scatter(1, 1, marker="D", s=48, color=INK)
        ax.set(xlabel="Reading a", ylabel="Reading b", title=f"Stage {j}    /    Cost at (1,1) = "+["0", "20/29"][j-1])
    bar = fig.colorbar(art, ax=[a, b], pad=.022, fraction=.034, extend="max")
    bar.set_label("Minimum weighted energy")
    finish(fig, "sensor-lifts", "Exact rational extension forms on a synthetic network. Red marks zero energy. "
           "The diamond fixes both observed values at one.", out)


def harvest(fields, path, fetch, out):
    m = reader("domains/climate-risk/examples/harvest.py")
    inputs = m.load(path, fetch)
    results = m.run(fields/"climate_risk/example_climate_risk_harvest", *inputs)
    labels = ["Rain", "Weather", "Vegetation", "Combined", "Tail risk", "Outage risk"]
    fig, a, b = plate(122, "Agricultural risk   /   Burkina Faso",
                      "Does targeting help at the same cost?",
                      "The calibration budget is 8% of the regional limit. On later maize harvests, both spending and the value of targeting vary.")
    fig.subplots_adjust(left=.16, right=.963, bottom=.22, wspace=.17)
    a.set_yticks(range(6), labels)
    b.set_yticks(range(6), [""]*6)
    a.axvline(8, color=SOFT, ls="--")
    b.axvline(0, color=SOFT, lw=1.2)
    for i, model in enumerate(["rain", "weather", "vegetation", "all", "tail", "robust"]):
        outcome = results[8, model, 0]
        low, high = 100*outcome[13:15]
        color = TEAL if low > 0 else RUST
        a.barh(i, 100*outcome[1], height=.48, color=OCEAN)
        b.plot([low, high], [i, i], color=color, marker="|", ms=12, lw=3)
    a.set(title="Mean delivered, 2010–2014", xlabel="Percent of unit limit", xlim=(0, 12), ylim=(5.65, -.65))
    b.set(title="Gain over equal allocation", xlabel="Reduction in unmet need  (percentage points)",
          xlim=(-.3, .2), ylim=(5.65, -.65))
    finish(fig, "maize-support", "CY-Bench v1.10   /   Illustrative transfers. Bounds allow two missing yields. "
           "The comparison matches actual annual spending.", out)


def particles(fields, path, fetch, out):
    m = reader("domains/air-quality/receptor/examples/baltimore.py")
    data = m.load(path, fetch)
    raw = output(fields/"air_quality/example_air_quality_baltimore", m.payload(data))
    preds = np.loadtxt([row[8:] for row in raw.splitlines() if row.startswith("predict ")])
    obs = data[-1]
    np.testing.assert_equal(preds.shape, (9*len(obs), 8))
    fig, a, b = plate(123, "Air quality   /   Baltimore",
                      "How much does one missing measurement matter?",
                      "Omitting sulfate raises mass prediction error under all three fits. The fitted range also misses most of the 144 later samples.")
    fig.subplots_adjust(left=.091, right=.97, wspace=.298, bottom=.229)
    a.plot([0, 48], [0, 48], color=SOFT, ls="--")
    for e, name, color, marker in [(0, "Three factors", OCEAN, "o"), (1, "Robust three", TEAL, "s"),
                                    (2, "Four factors", RUST, "D")]:
        scores = []
        for j in range(3):
            rows = preds[(preds[:, 0] == e) & (preds[:, 1] == j)]
            np.testing.assert_equal(rows[:, 2], np.arange(len(obs)))
            y, low, high = rows[:, 5:].T
            scores.append(m.metrics(y, obs)[0])
            if (e, j) == (2, 0):
                a.vlines(obs, low, high, color=SOFT, lw=.85, alpha=.66)
                a.scatter(obs, y, s=12, color=RUST)
        b.plot(range(3), scores, marker=marker, color=color, label=name, ms=7, lw=2.2)
    a.set(title="Four factors with sulfate", xlabel="Measured mass  (µg/m³)", ylabel="Predicted mass  (µg/m³)")
    b.set(title="Sulfate observation at test", xlabel="Assumed uncertainty", ylabel="Prediction RMSE  (µg/m³)",
          xticks=range(3), xticklabels=["Reported", "Tripled", "Missing"], xlim=(-.13, 2.13), ylim=(2.77, 3.83))
    b.legend(loc="upper left", ncol=2, columnspacing=1.1)
    finish(fig, "sulfate-test", "EPA Baltimore example via ESAT   /   Mass units assumed. Lines at left allow four extra "
           "units of weighted squared error at fixed profiles.", out)


def burns(fields, path, fetch, out):
    from matplotlib.colors import ListedColormap

    m = reader("domains/geography/burn_scar/examples/check_burns.py")
    cached(path, m.HASHES, fetch)
    path.mkdir(parents=True, exist_ok=True)
    sites = {year: m.load(path, year) for year in m.SITES}
    stream = "".join(m.inputs(*site) for site in sites.values())
    rows = m.records(output(fields/"geography/burn_scar/example_geography_burns", stream))
    blocks, truth = sites[2020]
    alarm = np.array([rows["cell", 2020, i][6] >= rows["cut",][0] for i in range(m.CELLS)])
    np.testing.assert_equal(np.unique(truth), [0, 1])
    inside = blocks["mapped"]
    negative = (truth == 0)
    fig, a, b = plate(124, "Fire observation   /   California, 2020",
                      "Background cells make a fire alarm look more selective",
                      "A rule trained in New Mexico flags 36 of 41 cells with moderate or high severity. Specificity depends on the comparison area.")
    fig.subplots_adjust(left=.062, right=.966, bottom=.228, wspace=.24)
    a.grid(False)
    a.imshow((truth+2*alarm).reshape(17, 17), cmap=ListedColormap(["#e6e4da", PURPLE, RUST, TEAL]),
             vmin=0, vmax=3, interpolation="nearest")
    # Each cell is included as a whole, including cells along the grid edge.
    mask = inside.reshape(17, 17)
    for y, x in np.argwhere(np.diff(mask, axis=1, prepend=False, append=False)):
        a.plot([x-.5]*2, [y-.5, y+.5], lw=1.2, color=INK)
    for y, x in np.argwhere(np.diff(mask, axis=0, prepend=False, append=False)):
        a.plot([x-.5, x+.5], [y-.5]*2, lw=1.2, color=INK)
    a.set(title="17 × 17 MODIS cells", xticks=[], yticks=[], xlabel="One cell spans about 463 m")
    for i, (name, color) in enumerate([("Missed", PURPLE), ("False alarm", RUST), ("Hit", TEAL)]):
        a.text(.105+.39*i, 1.018, name, color=color, weight="bold", ha="center",
               transform=a.transAxes, fontsize=9, va="bottom")
    a.set_title("")
    cases = [negative & covered for covered in [True, inside, ~inside]]
    counts = np.array([[np.sum(c & ~alarm), np.sum(c)] for c in cases])
    np.testing.assert_equal(counts[:2], [[210, 248], [9, 30]])
    for j, (correct, n) in enumerate(counts):
        b.bar(j, correct/n, color=[OCEAN, RUST, SOFT][j], width=.59)
        b.text(j, correct/n+.03, f"{correct}/{n}", ha="center", color=INK)
    b.yaxis.set_major_formatter(PercentFormatter(1))
    b.set(title="Specificity on negative cells", xticks=[0, 1, 2], xticklabels=["All", "Inside", "Outside"],
          ylabel="Fraction correctly left unflagged", ylim=(0, 1.12), xlabel="Coverage by mapped fire")
    finish(fig, "severity-window", "MODIS and MTBS   /   The outline encloses cells with at least 50% non-background map coverage. "
           "Gray cells are true negatives.", out)


def quantum(fields, out):
    raw = output(fields/"physis/quantum/example_physis_divisibility")
    d = np.full((4, 4), np.nan)
    for row in raw.splitlines():
        tag, *values = row.split()
        if tag == "window":
            i, j, lo, hi, ok = map(float, values)
            if not ok or not 0 <= hi-lo < 1e-6:
                raise ValueError("channel bound")
            d[int(i), int(j)-1] = .5*(lo+hi)
        elif tag == "fitted":
            point, _, lo, hi = map(float, values)
        elif tag == "heldout":
            lower = float(values[-1])
    fig, a, b = plate(125, "Open quantum systems   /   Simulated qubit channels",
                      "How well can an earlier channel reproduce a later one?",
                      "A channel sampled at 1.5 loses information that is available again at 3.08. A separate binary measurement confirms a gap.")
    fig.subplots_adjust(left=.073, right=.957, wspace=.36, bottom=.229)
    a.grid(False)
    a.imshow(d, vmin=0, vmax=.6, cmap="YlGnBu")
    for i, j in np.argwhere(np.isfinite(d)):
        a.text(j, i, f"{d[i,j]:.3f}", color=PAPER if d[i,j] > .31 else INK, ha="center", va="center", weight="bold")
    times = ["0", "0.77", "1.5", "2.35", "3.08"]
    a.set(xticks=range(4), yticks=range(4), xticklabels=times[1:], yticklabels=times[:-1],
          xlabel="Later time", ylabel="Earlier time", title="Minimum half-diamond distance")
    b.axvline(d[2, 3], color=SOFT, ls="--")
    b.plot(d[2, 3], 2, marker="D", color=OCEAN, ms=8)
    b.errorbar(point, 1, xerr=[[point-lo], [hi-point]], color=TEAL, marker="o", ms=8, lw=2, capsize=5)
    b.annotate("", xy=(1, 0), xytext=(lower, 0), arrowprops={"arrowstyle": "->", "color": RUST, "lw": 2.2})
    b.plot(lower, 0, color=RUST, marker="|", ms=15)
    b.set(yticks=[0, 1, 2], yticklabels=["New trials", "Fit", "Model"], xlabel="Half-diamond distance",
          ylim=(-.65, 2.65), xlim=(0, 1.025), title="Pair 1.5 to 3.08")
    b.text(.03, -.37, f"Lower bound {lower:.3f}", color=RUST)
    b.text(.03, 1.28, f"Interval [{lo:.3f}, {hi:.3f}]", color=TEAL)
    b.text(.03, 2.28, f"Exact model ≈ {d[2,3]:.3f}", color=OCEAN)
    finish(fig, "channel-relay", "Driven two-qubit model   /   Dimensionless times. Intervals include sampling uncertainty. "
           "The independent probe provides a one-sided bound.", out)


def crab(fields, path, fetch, out):
    m = reader("domains/astronomy/high_energy/examples/crab.py")
    results = m.run(fields/"astronomy/high_energy/example_astronomy_crab", m.load(path, fetch))
    fig, a, b = plate(126, "Gamma-ray astronomy   /   Crab Nebula",
                      "Predicting one instrument from four others",
                      "Curvature improves the log score for every instrument. Only the MAGIC multiplier range includes one with fixed calibration.")
    fig.subplots_adjust(left=.152, right=.957, bottom=.222, wspace=.2)
    names = ["Fermi-LAT", "FACT", "H.E.S.S.", "MAGIC", "VERITAS"]
    a.set_yticks(range(5), names)
    b.set_yticks(range(5), [""]*5)
    b.axvline(1., color=SOFT, ls="--")
    for i in range(5):
        gain = results["test", i, 1][1]-results["test", i, 0][1]
        a.barh(i, gain, color=OCEAN, height=.49)
        a.text(gain+1, i, f"{gain:.1f}", va="center", color=INK)
        for k, lab, color in [(1, "Fixed", TEAL), (2, "Shifts in training", RUST)]:
            s, l, u = results["test", i, k][2:5]
            b.errorbar(s, i+(.14 if k == 2 else -.14), xerr=[[s-l], [u-s]], color=color, lw=2, marker="o" if k == 1 else "s",
                       ms=6, label=lab if i == 0 else None)
    a.set(title="Gain over a power law", xlabel="Change in conditional log score", ylim=(4.65, -1.1), xlim=(0, 58))
    b.set(title="Curved spectrum", xlabel="Source count multiplier", ylim=(4.65, -1.1), xlim=(.59, 1.46))
    b.legend(loc="upper center", bbox_to_anchor=(.5, 1.02), ncol=2, frameon=True, edgecolor=PAPER, facecolor=PAPER, framealpha=1)
    finish(fig, "crab-counts", "Joint Crab, Nigro et al.   /   0.03–30 TeV. Intervals show a one-unit rise in deviance "
           "with the fitted spectral shape fixed.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fields", type=Path, help="Build tree of check-field-methods.mjs")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    parser.add_argument("--fetch", action="store_true", help="Allow downloads for missing observations")
    for fn in [quake, rail, harvest, particles, burns, crab]:
        parser.add_argument("--"+fn.__name__, type=Path)
    for fn in [quantum, sheaf]:
        parser.add_argument("--"+fn.__name__, action="store_true")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    chosen = False
    for fn in [quake, rail, sheaf, harvest, particles, burns, quantum, crab]:
        path = getattr(args, fn.__name__)
        if path:
            chosen = True
            if path is True:
                fn(args.fields, args.output)
            else:
                fn(args.fields, path, args.fetch, args.output)
    if not chosen:
        parser.error("Select at least one figure.")


if __name__ == "__main__":
    main()
