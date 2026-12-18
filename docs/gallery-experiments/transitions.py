"""Render equilibrium, percolation, sensor, detector and landscape experiments."""
import argparse
from pathlib import Path
import io
from tempfile import TemporaryDirectory
import subprocess
import sys

from render import ROOT, INK, SOFT, TEAL, RUST, OCEAN, PURPLE, PAPER, plate, finish, np
from matplotlib.colors import ListedColormap

palette = [SOFT, PURPLE, TEAL, OCEAN, RUST]


def equilibrium(t, roots, out):
    fig, a, b = plate(57, "Statistical physics   /   Ising model",
                      "A crossing that shifts with system size",
                      "Each curve uses an exact count of spin configurations on a periodic square. No sampling enters these calculations.")
    for l, color in zip(range(3, 8), palette):
        d = t[t["L"] == l]
        a.plot(d["beta"], d["U"], color=color, label=f"{l} × {l}")
    a.set(title="Binder ratio", xlim=(.31, .55), xlabel="Inverse temperature  β", ylabel="1 − ⟨M⁴⟩ / (3 ⟨M²⟩²)")
    a.legend(ncol=1, loc="lower right")
    exact = np.log(1+np.sqrt(2)) / 2
    b.axhline(exact, color=SOFT, ls="--", lw=1.25)
    b.text(.97, .038, "Infinite square lattice", color=SOFT, transform=b.transAxes, ha="right", fontsize=10)
    b.plot(roots["L"], roots["beta"], color=INK, lw=1.45)
    b.scatter(roots["L"], roots["beta"], color=palette, s=80, edgecolor=PAPER, zorder=3)
    b.set(title="Intersection for successive sizes", xlabel="Pair of side lengths", ylabel="Inverse temperature at intersection",
          xticks=roots["L"], xticklabels=[f"{i} + {i+1}" for i in range(2, 7)], xlim=(2.6, 7.4), ylim=(.433, .499))
    finish(fig, "binder", "Nearest-neighbor coupling and Boltzmann constant set to one   /   M is total magnetization. "
           "The infinite-lattice reference is β ≈ 0.44069.", out)


def winding(t, roots, out):
    fig, a, b = plate(58, "Percolation   /   Random site occupation",
                      "When connections wrap around a grid",
                      "Open a random sequence of sites on a periodic square. Track the first cycle to wind around it, then a second independent winding.")
    fig.subplots_adjust(left=.09, right=.962, wspace=.32)
    a.axhline(0, color=SOFT, lw=1.1)
    for l, color in zip(roots["L"], palette):
        d = t[t["L"] == l]
        a.plot(d["p"], d["score"], color=color, label=f"{int(l)} × {int(l)}")
    a.set(xlim=(.50, .68), ylim=(-1.09, 1.09), title="Two windings or none?", xlabel="Site occupation probability",
          ylabel="P(two independent windings) − P(none)", xticks=[.50, .54, .58, .62, .66])
    a.legend(loc="upper left", ncol=1)
    b.axhline(.59274605, color=SOFT, ls="--", lw=1.2)
    b.text(.955, .125, "Infinite-lattice estimate   0.592746", color=SOFT, transform=b.transAxes, ha="right", fontsize=10)
    for i, color in enumerate(palette):
        b.errorbar(i, roots["p"][i], yerr=1.96*roots["se"][i], color=color, fmt="o", capsize=4, markersize=7)
    b.set(title="Where the probabilities balance", xlabel="Grid side length", ylabel="Estimated occupation probability",
          xlim=(-.42, 4.42), ylim=(.582, .596), xticks=range(5), xticklabels=roots["L"].astype(int))
    finish(fig, "winding", "4,096 random orders per size   /   Bars span ±1.96 Monte Carlo standard errors. "
           "They exclude finite-size bias. Reference from Jacobsen (2015).", out)


def relax(program, out):
    sys.path.insert(0, str(ROOT / "foundations/klimax/criticality/tests"))
    from relaxation_reference import generate
    data = generate()
    buf = io.StringIO()
    print(*data.shape, 12, 1, file=buf)
    np.savetxt(buf, data, fmt="%d")
    result = subprocess.check_output([program, "--reference"], input=buf.getvalue(), text=True)
    estimates = np.loadtxt(io.StringIO(result))
    fig, a, b = plate(59, "Dynamics   /   Partial observation",
                      "A shared signal can mimic slow recovery",
                      "All 32 simulations have the same underlying persistence of 0.91. A periodic input drives the event counts in every trial.")
    x = np.arange(data.shape[1])
    mean = np.mean(data, axis=0)
    a.fill_between(x, *np.percentile(data, [10, 90], axis=0), color=TEAL, alpha=.20, lw=0, label="10th to 90th percentile")
    a.plot(x, mean, color=TEAL, lw=1.5, label="Mean over trials")
    a.set(title="A sensor records 12% of events on average", xlim=(0, 511), ylim=(0, 34),
          xlabel="Time step", ylabel="Detected events")
    a.legend(loc="upper right")
    for j, label, color in [(0, "Global mean", RUST), (2, "Mean at each time", OCEAN)]:
        m, amp = estimates[j, :2]
        x = np.linspace(1, 12, 100)
        b.plot(x, amp*m**(x-1), color=color, lw=2.1, label=f"{label}   /   {m:.3f}")
        b.scatter(np.arange(1, 13), estimates[j, 4:], color=color, s=36, edgecolor=PAPER, zorder=4)
    b.set(xlim=(.5,12.5), ylim=(0,.86), title="Inferred persistence after centering", xlabel="Lag  (steps)",
          ylabel="Regression slope", xticks=[1, 3, 6, 9, 12])
    b.legend(loc="lower left")
    finish(fig, "relaxation", "Synthetic branching process   /   Each fit estimates amplitude and decay from positive lags. "
           "Time-specific centering needs replicate observations.", out)


def echo(t, out):
    fig, a, b = plate(60, "Quantum dynamics   /   Dephasing",
                      "The same qubit, with two different histories",
                      "A pulse at time 2 flips the spin. The two pulse experiments start the next step with identical qubit states but different bath memories.")
    e = t[t["depth"] == 16]
    a.axvline(2, color=SOFT, lw=1.2, ls=":")
    for key, label, color in [("echo","Retain memory",TEAL), ("reset","Reset bath",RUST), ("free","No pulse",SOFT)]:
        sub = e if key == "echo" else e[e["t"] >= 2]
        a.plot(sub["t"], sub[key], color=color, lw=2.45 if key != "free" else 1.7, label=label)
    a.set(title="Partial return of coherence", xlim=(0,6), ylim=(-.025,1.05), ylabel="Spin contrast  ⟨X⟩", xlabel="Time")
    a.legend(loc="upper right")
    depths = np.unique(t["depth"])
    errors = [np.max(np.abs((t["echo"] - t["exact"])[t["depth"] == d])) for d in depths]
    b.semilogy(range(len(depths)), errors, marker="o", color=OCEAN, lw=2)
    b.set(title="Agreement with the analytic echo", xticks=range(5), xticklabels=depths.astype(int),
          ylabel="Maximum absolute contrast error", xlabel="Hierarchy depth", ylim=(1e-13,1))
    finish(fig, "echo", "Gaussian dephasing with exponential memory   /   The hierarchy retains more auxiliary states at greater depth. "
           "Each curve uses the same time step.", out)


def detector(d, out):
    fig, a, b = plate(61, "Quantum trajectories   /   Rare measurements",
                      "Making high counts easier to sample",
                      "A detector records 0, 1 or at least 2 counts per exposure. The biased experiment gives more weight to records with a high total score.")
    fig.subplots_adjust(left=.09, right=.96, wspace=.33)
    x = np.arange(11)
    for key, delta, color, label in [("natural",-.19,OCEAN,"Original"),("tilted",.19,RUST,"Biased")]:
        p = np.bincount(d["score"].astype(int), weights=d[key])
        a.bar(x+delta, p, width=.365, color=color, label=f"{label}   /   mean {x @ p:.2f}")
    a.set(title="Total score across five exposures", xlabel="Sum of capped counts", ylabel="Probability", xticks=x)
    a.legend(loc="upper right")
    b.plot([1e-10,1], [1e-10,1], color=SOFT, ls="--", lw=1.15)
    b.scatter(d["natural"], d["tilted"], color=RUST, s=14, alpha=.68, label="Biased")
    b.scatter(d["natural"], d["recovered"], color=OCEAN, s=12, alpha=.65, label="Reweighted")
    b.set(xscale="log", yscale="log", xlim=(6e-11,1), ylim=(6e-11,1), title="Each of the 243 possible records",
          xlabel="Original probability", ylabel="Probability under each calculation")
    b.legend(loc="lower right")
    finish(fig, "photon-records", "Finite-time Doob transform   /   The adjusted likelihood recovers the original probability "
           "of each record, including its detector feedback.", out)


def seasons(d, t, out):
    fig, a, b = plate(62, "Ecology   /   Seasonal interactions",
                      "Two stable seasons can amplify a disturbance",
                      "In this constructed example each season damps a disturbance in the long run. Switching between them repeatedly can make it grow.")
    x, y = d["duration"], d["seasonal"]
    a.fill_between(x, 1, y, where=y>1, color=RUST, alpha=.13)
    a.axhline(1, color=SOFT, ls=":", lw=1.15)
    a.plot(x, y, color=RUST, label="Alternating")
    a.plot(x, d["averaged"], color=OCEAN, label="Average interactions")
    a.set(title="Growth across one full cycle", xlim=(0,3), ylim=(0,2.15), xlabel="Duration of each season",
          ylabel="Cycle multiplier")
    a.legend(loc="upper right")
    for j in range(4):
        b.axvspan(j*2, j*2+1, color=SOFT, alpha=.075)
    b.semilogy(t["t"], np.hypot(t["x"], t["y"]), color=RUST)
    b.semilogy(t["t"], t["mean"], color=OCEAN)
    b.set(title="Alternating every unit of time", xlim=(0,8), ylim=(2e-4,30), xticks=range(9),
          xlabel="Time", ylabel="Size of disturbance")
    finish(fig, "seasonal", "Two-component linear model   /   Shading at right marks the first season in each cycle. "
           "The initial disturbance acts on the second component.", out)


def landscape(program, scene, out):
    sys.path.insert(0, str(ROOT / "domains/geography/landscape/tests"))
    from melbourne import measure
    field, curves, effects, _, _ = measure(program, scene)
    fig, a, b = plate(63, "Landscape   /   Melbourne, 16 March 2020",
                      "How large could the connected patch be?",
                      "At NDVI 0.50, 5,903 cells meet the threshold. The missing 3,053 cells leave open several possible connections across the image.")
    fig.subplots_adjust(left=.072, right=.96, wspace=.32)
    a.grid(False)
    a.imshow(np.where(np.isnan(field), 2, (field >= .5).astype(int)),
             extent=(0,2.56,0,2.56), cmap=ListedColormap(["#eee9dc", TEAL, "#a9bacb"]), interpolation="none")
    best = max((i for i in effects[4] if field.flat[i] >= .5), key=lambda i:effects[4][i][0])
    y, x = divmod(best, 128)
    a.scatter([(x+.5)*.02], [(127.5-y)*.02], edgecolor=RUST, facecolor="none", s=150, lw=2)
    a.set(title="Green cells meet the cutoff", xlabel="East  (km)", ylabel="North  (km)")
    levels = np.arange(3,17)/20
    for degree, color in [(4, TEAL), (8, OCEAN)]:
        largest = np.array([[curves[degree, t][j]*.04 for j in [6, 10]] for t in levels])
        b.fill_between(levels, *largest.T, color=color, alpha=.1, lw=0)
        b.plot(levels, largest[:, 0], color=color, label=f"{degree} neighbors")
        b.plot(levels, largest[:, 1], color=color, ls="--", lw=1.7)
    b.axvline(.50, color=SOFT, lw=1.1, ls=":")
    b.set(title="Bounds on the largest patch", xlim=(.15,.8), ylim=(0,660),
          ylabel="Area  (ha)", xlabel="NDVI cutoff")
    b.legend(loc="upper right")
    finish(fig, "landscape", "Modified Copernicus Sentinel data (2020)   /   Gray cells count only in dashed curves. "
           "Ring marks the four-neighbor deletion separating the most pairs.", out)


def kepler(path, out):
    t = np.genfromtxt(path, delimiter=",", names=True)
    fig, a, b = plate(64, "Photometry   /   Kepler-8",
                      "Two ways to measure the same transit",
                      "Fluxes come from a profile fitted to the pixels and from the archive’s aperture sum. Each event has its own local baseline.")
    events = []
    for epoch in np.unique(t["epoch"]):
        e = t[t["epoch"] == epoch]
        dist = np.abs(e["phase_days"])
        center, sides = dist<.025, (.12<dist)&(dist<.30)
        if center.sum()<2 or sides.sum()<10:
            continue
        depths = []
        for key in ("flux", "sap_flux"):
            relative = 100*(1-e[key]/np.median(e[key][sides]))
            depths.append(np.median(relative[center]))
            if key=="flux":
                keep = dist<.30
                a.scatter(e["phase_days"][keep]*24, relative[keep], s=8, lw=0, color=OCEAN, alpha=.44)
        events.append([epoch, *depths])
    epoch, template, aperture = np.array(events).T
    if len(epoch) != 24:
        raise ValueError("unexpected number of measured transits")
    a.axhline(0, lw=.85, color=SOFT, ls=":")
    a.set(title="Fitted flux across 24 events", xlim=(-7.2,7.2), ylim=(1.25,-.33), xlabel="Hours from predicted mid-transit",
          ylabel="Drop from local baseline  (%)")
    for i, (color, label, points) in enumerate([(OCEAN, "Profile fit", template), (RUST, "Aperture", aperture)]):
        b.scatter(epoch, points, color=color, edgecolor=PAPER, marker="oD"[i], s=35, lw=.85,
                  label=f"{label}   /   {np.median(points):.4f}%")
        b.axhline(np.median(points), color=color, lw=1.2, ls="--")
    b.set(title="Central depth by event", xlim=(51,78),
          xlabel="Transit number", ylabel="Central drop  (%)")
    b.margins(y=.3)
    b.legend(loc="upper left", bbox_to_anchor=(0, 1.02), borderaxespad=.12)
    finish(fig, "kepler-pixels", "NASA Kepler, quarter 4 via MAST   /   Center within 0.6 hours. "
           "Each baseline uses observations 2.88 to 7.2 hours from mid-transit.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--relaxation", type=Path, help="check_klimax_relaxation executable")
    parser.add_argument("--kepler", type=Path, help="held-out CSV from validate_kepler.py")
    parser.add_argument("--landscape", nargs=2, type=Path, metavar=("PROGRAM", "SCENE"))
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    out = args.output
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=args.build) as work:
        subprocess.run([(args.build/"plot_transitions").resolve()], cwd=work, check=True)

        def read(name):
            return np.genfromtxt(Path(work)/(name+".csv"), delimiter=",", names=True)

        equilibrium(read("temperature"), read("crossings"), out)
        winding(read("winding"), read("thresholds"), out)
        echo(read("echo"), out)
        detector(read("detector"), out)
        seasons(read("duration"), read("seasonal"), out)
    if args.relaxation:
        relax(args.relaxation, out)
    if args.landscape:
        landscape(*args.landscape, out)
    if args.kepler:
        kepler(args.kepler, out)


if __name__ == "__main__":
    main()
