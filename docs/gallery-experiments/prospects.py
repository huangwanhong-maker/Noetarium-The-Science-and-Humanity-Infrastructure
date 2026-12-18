"""Plates 103–110. Predicting a withheld measurement and testing a decision."""
import argparse
from pathlib import Path
from types import SimpleNamespace

from evidence import reader
from render import ROOT, INK, SOFT, OCEAN, RUST, TEAL, PURPLE, PAPER, plate, finish, np
from matplotlib.ticker import PercentFormatter


def alloy(fields, path, fetch, out):
    m = reader("domains/chemistry/alloys/tests/observations.py")
    binary = fields / "chemistry/example_chemistry_alloys"
    text = m.source(path, fetch)
    m.compare(binary, text)
    x = m.table(text, "Table 1. Molar and mass compositions", 4)[:, 0]
    onset, liquid = (m.table(text, "Table 6. Phase transitions temperatures", 2) + 273.15).T
    grid = np.linspace(.02, .98, 121)
    values = m.run_table(binary, grid)
    fig, a, b = plate(103, "Physical chemistry   /   Tin and bismuth",
                      "A missed onset of melting at 10% bismuth",
                      "External heating measurements test a model fitted at one invariant. The energy interval depends on composition.")
    fig.subplots_adjust(left=.077, right=.96, wspace=.31, bottom=.218)
    for j, label, c, ls in [(0, "Ideal", SOFT, ":"), (1, "Nominal", OCEAN, "-"), (2, "Lower solubility", RUST, "--")]:
        a.plot(grid, values[:, j, 0], c=c, ls=ls, label=label)
        if j:
            b.plot(grid, values[:, j, 2]/1000, c=c, ls=ls, label=label)
    a.scatter(x, liquid, color=INK, edgecolor=PAPER, zorder=4, s=48, label="Measured liquidus")
    a.scatter(x, onset, marker="v", color=TEAL, s=35, label="First peak")
    a.set(title="Transition temperatures", ylabel="Temperature  (K)", ylim=(335, 590))
    a.legend(loc="lower center", ncol=2, columnspacing=1.3, fontsize=9.3)
    b.set(title="Latent heat at the invariant", ylabel="Model interval  (kJ/mol)", ylim=(-.3, 9.5))
    b.legend(loc="upper right")
    b.scatter([.1], [0], color=OCEAN, s=55, zorder=5)
    b.annotate("No interval\nat 10% Bi", (.1, .1), (.025, 4.4), color=OCEAN,
               arrowprops={"arrowstyle": "->", "color": OCEAN, "connectionstyle": "arc3,rad=.13"})
    for ax in (a, b):
        ax.set(xlim=(0, 1), xlabel="Bismuth mole fraction")
        ax.xaxis.set_major_formatter(PercentFormatter(1.))
    finish(fig, "alloy-heat", "Božinović et al.   /   Lower solubility recovers the onset at 10% Bi. "
           "The mean absolute liquidus error increases from 5.61 to 6.54 K.", out)


def pulse(fields, path, fetch, out):
    m = reader("foundations/physis/quantum/examples/tomography_reference.py")
    fig, a, b = plate(104, "Open quantum dynamics   /   Two intervals",
                      "Predicting counts under unseen controls",
                      "Each dot represents one of 66 withheld pulse settings. Below the diagonal, allowing correlations improves the fit.")
    fig.subplots_adjust(left=.081, right=.954, wspace=.245, bottom=.215)
    for ax, device, title in [(a, "uq", "University of Queensland"), (b, "ibm", "IBM Perth")]:
        raw, n = m.archive(device, path, fetch)
        rows = list(m.settings(raw, n))
        matrices, report = m.physis(fields / "physis/quantum/example_physis_tomography", rows)
        m.benchmark(matrices, report, rows, False)
        design, counts = m.design(rows)
        keep = (np.arange(len(rows))//2) % 5 == 0
        counts = counts.reshape(-1, 4)[keep]
        scores = []
        for key in ("trained_product", "trained"):
            predicted = np.real(design @ matrices[key].ravel()).reshape(-1, 4)[keep]
            from scipy.special import xlogy
            scores.append(2*xlogy(counts, (counts/n)/predicted).sum(axis=1))
        x, y = scores
        np.testing.assert_allclose([x.sum(), y.sum()], [report["test_product_deviance"], report["test_deviance"]])
        scale = np.concatenate(scores)
        lo, hi = .7*scale.min(), 1.4*scale.max()
        ax.set(xscale="log", yscale="log", xlim=(lo, hi), ylim=(lo, hi),
               xlabel="Independent channels", title=title)
        ax.plot([lo, hi], [lo, hi], color=SOFT, ls="--", lw=1.2)
        ax.scatter(x, y, c=np.where(y < x, TEAL, RUST), s=41, edgecolor=PAPER, linewidth=.6, zorder=3)
        ax.text(.96, .07, f"{sum(y < x)} of {len(y)} improve", ha="right", transform=ax.transAxes,
                color=TEAL, weight="bold", bbox={"facecolor": PAPER, "edgecolor": "none", "alpha": .85})
    a.set_ylabel("Correlated process")
    finish(fig, "pulse-test", "Giarmatzi et al.   /   Axes show multinomial deviance on log scales. "
           "Better prediction within a run does not establish quantum memory.", out)


def pressure(fields, path, fetch, out):
    m = reader("foundations/klimax/warnings/examples/pressure.py")
    data = m.load(path, fetch)
    cutoffs, traces, results = m.run(fields / "klimax/example_klimax_pressure", data)
    m.verify(data, cutoffs, traces, results)
    fig, a, b = plate(105, "Critical transitions   /   Rijke tube",
                      "An alert can arrive too early",
                      "The same change test flags both pressure records. Only the second alert is within the shaded 0.10–2 second window.")
    fig.subplots_adjust(left=.082, right=.956, wspace=.16, bottom=.223)
    for ax, i, label in [(a, 6, "Slower ramp   ·   20 mV/s"), (b, 13, "Faster ramp   ·   800 mV/s")]:
        signal = data["ramp", i]
        end, _, _, first, *_ = results["ramp", i, "change", 2, 40]
        t = np.arange(1, 1+len(signal))/20
        onset, trigger = end/20, first/20
        ax.axvspan(onset-2, onset-.10, facecolor="#badbd0", alpha=.9)
        ax.plot(t, signal, lw=1.1, color=OCEAN)
        ax.axvline(onset, color=INK, lw=1.3, ls="--")
        ax.axvline(trigger, color=RUST, lw=2)
        ax.axhline(100, lw=.9, color=SOFT, ls=":")
        ax.set(title=label, xlabel="Elapsed time  (s)", yscale="log", ylim=(1, 650),
               xlim=(0, 1.16*onset), yticks=[1, 3, 10, 30, 100, 300], yticklabels=["1", "3", "10", "30", "100", "300"])
        ax.annotate(f"Alert at {trigger:g} s\n{onset-trigger:.2f} s of lead", (trigger, 18),
                    xytext=(trigger-.04*onset, 18), ha="right", va="center", color=RUST, weight="bold")
    a.set_ylabel("Pressure standard deviation  (Pa)")
    b.tick_params(labelleft=False)
    finish(fig, "pressure-onset", "Pavithran and Sujith   /   The dashed line marks the first of two 50 ms blocks above 100 Pa. "
           "Four of 13 ramps have a timely change alert.", out)


def education(fields, path, fetch, out):
    m = reader("domains/economics/cutoffs/examples/check_evaluation.py")
    binary = fields/"economics/example_economics_cutoffs"
    if not fetch and not (path/Path(m.COLOMBIA[0]).name).exists():
        raise FileNotFoundError("Provide the Colombia CSV or use --fetch.")
    path.mkdir(parents=True, exist_ok=True)
    m.aid(SimpleNamespace(cache=path, binary=binary, rdrobust=False))
    x, y, d = np.array([[float(row[j]) for j in ("X1", "Y", "D")] for row in m.records(m.COLOMBIA, path)]).T
    results = m.run(binary, "aid", (x, y, d))
    fig, a, b = plate(106, "Economics   /   Colombia’s Ser Pilo Paga",
                      "Could the effect be 35 percentage points?",
                      "The answer changes with the allowed curvature of enrollment and receipt rates on either side of the eligibility cutoff.")
    fig.subplots_adjust(left=.075, right=.953, wspace=.31, bottom=.227)
    bins = np.linspace(-8, 8, 33)
    a.axvline(0, color=SOFT, lw=1.1, ls="--")
    for response, name, c in [(y, "Enrolled", TEAL), (d, "Received aid", OCEAN)]:
        rates = np.histogram(x, bins, weights=response)[0]/np.histogram(x, bins)[0]
        for start in (0, 16):
            sl = slice(start, start+16)
            a.plot((bins[:-1]+.25)[sl], rates[sl], ".-", ms=8.5, lw=1.4, color=c, label=None if start else name)
    a.set(title="Rates by half point of score", xlabel="Centered score  (eligible at zero and above)",
          xlim=(-8, 8), ylim=(-.04, 1.06))
    a.yaxis.set_major_formatter(PercentFormatter(1))
    a.legend(loc="upper left")
    b.axvline(0, color=INK, lw=1.3, ls="--")
    for i, key in enumerate((0, 2, 10)):
        center, _, _, low, high = results[f"null_{key}"]
        c = RUST if low > 0 else TEAL
        b.plot([low, high], [i, i], color=c, lw=3, solid_capstyle="round")
        b.plot(center, i, marker="o", color=c, mec=PAPER, ms=10)
        b.text(center, i-.23, f"[{low:.3f}, {high:.3f}]", ha="center", va="center", color=c)
    b.set(title="95% intervals for the adjusted jump", xlabel="Jump in enrollment minus 0.35 × jump in receipt",
          ylabel="Curvature limit per score unit²", yticks=range(3), yticklabels=["0", "0.002", "0.010"],
          xlim=(-.083, .203), ylim=(2.4, -.68))
    finish(fig, "cutoff-width", "Londoño-Vélez et al.   /   Cattaneo, Idrobo and Titiunik replication data. "
           "Only the widest interval includes zero. Interpretation is local.", out)


def bikes(fields, path, fetch, out):
    m = reader("domains/urban-science/bikeshare/examples/check_dublin.py")
    if not fetch and not all((path/name).exists() for name in ("dublin.csv", "december.csv")):
        raise FileNotFoundError("Provide both station archives or use --fetch.")
    data = m.panel(path)
    y = m.run(fields/"urban/example_urban_dublin", data)
    m.verify(y, data)
    fig, a, b = plate(107, "Urban science   /   Dublin bikes",
                      "Where should eight bikes go at dawn?",
                      "A plan that protects the least reliable service moves bikes to three stations. Minimizing total denials sends all eight to one.")
    fig.subplots_adjust(left=.081, right=.958, wspace=.297, bottom=.216)
    for i, (key, name, c) in enumerate([("cost", "Fewest denials", OCEAN), ("floor", "Best minimum", TEAL)]):
        diff = y[key][3:9]-y["initial"][3:9]
        a.bar(np.arange(1, 7)+(i-.5)*.35, diff, color=c, width=.32, label=name)
    a.axhline(0, lw=1, color=SOFT)
    a.legend(loc="upper left")
    a.set(xlabel="Station number", ylabel="Change in starting stock", title="Transfers before the morning peak",
          yticks=range(-8, 9, 2), xticks=range(1, 7), ylim=(-9, 9))
    for key, name, c, offset in [("cost", "Fewest denials", OCEAN, (10, -5)), ("floor", "Best minimum", TEAL, (0, 13)),
                                  ("restricted", "Station 5 fixed", PURPLE, (11, -7)), ("initial", "Unchanged", RUST, (-10, 13))]:
        loss, minimum = y[key][1:3]
        b.scatter(loss, minimum, s=92, color=c)
        b.annotate(f"{name}\n{minimum:.1%}", (loss, minimum), xytext=offset, textcoords="offset points",
                   ha="right" if offset[0] < 0 else "left", color=c, weight="bold")
    b.set(title="Modeled service from 7 to 9 a.m.", xlabel="Expected denials across six stations",
          ylabel="Lowest fraction served", xlim=(53, 70), ylim=(.15, .9))
    b.yaxis.set_major_formatter(PercentFormatter(1))
    finish(fig, "bikes-peak", "Dublin City Council, Smart Dublin   /   Station status, Nov–Dec 2025. "
           "The minimum covers both directions and two arrival scenarios.", out)


def pacific(fields, path, fetch, out):
    m = reader("domains/climate/reconstruction/examples/pacific.py")
    data = m.acquire(path, fetch)
    noise, mock = m.generate(data)
    report = m.run(fields/"climate/example_climate_pacific", data, mock)
    m.verify(data, noise, mock, *report)
    plans, _, _, risk = report
    fig, a, b = plate(108, "Climate observation   /   Pacific Ocean",
                      "Planning for one sensor to fail",
                      "Two four-site designs differ by one southern location. Protecting the worst case costs a little accuracy when all sites work.")
    fig.subplots_adjust(left=.072, right=.954, wspace=.26, bottom=.225)
    sites = np.arange(12)
    lon, lat = 160+20*(sites % 6), 6-12*(sites//6)
    a.scatter(np.arange(156, 277, 8), np.zeros(16), marker="|", color=SOFT, s=85)
    a.text(215, .73, "Equatorial targets", color=SOFT, ha="center")
    a.scatter(lon, lat, color=SOFT, s=14)
    for i, (name, key, c, marker) in enumerate([("Best average", "mean", OCEAN, "o"),
                                                ("Protected", "protected", TEAL, "s")]):
        sel = list(plans[key][0])
        a.scatter(lon[sel], lat[sel], s=210 if not i else 47, marker=marker,
                  facecolor=PAPER if not i else c, linewidth=2, edgecolor=c, label=name, zorder=4+i)
        loss = [sum(risk[key][:2]), sum(risk[key+"_out"][:2]), risk[key+"_out"][2]]
        position = np.arange(3) + (i-.5)*.30
        b.barh(position, loss, color=c, height=.27)
        for j, v in zip(position, loss):
            b.text(v+.012, j, f"{v:.3f}", va="center", color=c, weight="bold", fontsize=10)
    a.set(title="Candidate and selected sites", xticks=lon[:6], xlabel="Longitude east",
          xticklabels=[f"{x}°" for x in lon[:6]], xlim=(150, 281), ylim=(-13.5, 9),
          yticks=[-6, 0, 6], yticklabels=["6° S", "0°", "6° N"])
    a.legend(loc="lower center", ncol=2, columnspacing=.85)
    b.set(title="2012–24 replay with simulated noise", xlabel="Expected squared error  (°C²)",
          xlim=(0, .82), ylim=(2.5, -.5), yticks=[0, 1, 2], yticklabels=["All online", "Average\noutage", "Worst month\nand outage"])
    finish(fig, "station-loss", "NOAA ERSSTv5   /   Fixed networks, 16 equatorial sites at two leads. "
           "The worst case takes the maximum after averaging over noise.", out)


def radar(fields, path, fetch, out):
    import h5py
    m = reader("domains/geography/deformation/examples/observations.py")
    binary = fields/"geography/deformation/example_geography_deformation"
    with h5py.File(m.checked(SimpleNamespace(cache=path, fetch=fetch), m.ETNA, m.ETNA_SHA), "r") as archive:
        data = archive["igram"][:].astype(float)
        keep = np.isfinite(data[:, 3, 8])
        j = archive["Jmat"][:][keep]
        t = archive["tims"][:]
    obs = data[keep, 3, 8]
    reference = data[keep, 17:19, 13:15].reshape(-1, 4)
    nominal = m.network(binary, j, obs, t, reference)
    src, dst = j.argmin(axis=1), j.argmax(axis=1)
    edge, = np.flatnonzero(np.diag(np.eye(len(obs))-j@np.linalg.pinv(j)) < 1e-10)
    node, = np.flatnonzero(abs(j).sum(axis=0) == 1)
    fig, a, b = plate(109, "Satellite geodesy   /   Mount Etna",
                      "One observation has no cross-check",
                      "Only one of 212 pairs connects the highlighted date to its neighbors. Shifting that pair by a fringe leaves every loop unchanged.")
    fig.subplots_adjust(left=.078, right=.96, wspace=.305, bottom=.225)
    angle = np.linspace(0, np.pi, 80)
    for i, (start, stop) in enumerate(zip(t[src], t[dst])):
        radius = abs(stop-start)/2
        pivot = (stop+start)/2
        bridge = i == edge
        a.plot(pivot+radius*np.cos(angle), radius*np.sin(angle), color=RUST if bridge else OCEAN,
               lw=2.2 if bridge else .9, alpha=1 if bridge else .34, zorder=5 if bridge else 2)
    a.scatter(t, np.zeros_like(t), c=INK, s=15)
    a.scatter(t[node], 0, s=54, c=RUST, zorder=6)
    a.set(title="Acquisitions linked by radar pairs", xlabel="Years from first acquisition", xlim=(-.1, t.max()+.1))
    a.tick_params(axis="y", left=False, labelleft=False)
    a.yaxis.grid(False)
    a.spines["left"].set_visible(False)
    a.annotate("Only link", xy=(np.mean(t[[src[edge], dst[edge]]]), abs(t[src[edge]]-t[dst[edge]])/2),
               xytext=(.12, .90), textcoords="axes fraction", color=RUST, weight="bold",
               arrowprops={"color": RUST, "arrowstyle": "->", "connectionstyle": "arc3,rad=.2"})
    for shift, c, label in [(0, INK, "As supplied"), (28, OCEAN, "+28 mm"), (-28, RUST, "−28 mm")]:
        shifted = obs + shift*(np.arange(len(obs)) == edge)
        summary, epochs, _ = m.run(binary, [("etna", len(obs), len(t)), t, *zip(src, dst, shifted, *reference.T)])
        m.compare(summary, closure_chi=nominal["closure_chi"])
        y = epochs[:, 2]
        if not shift:
            base = y
            b.plot(t, y, c=INK, lw=1.1, marker=".", ms=5)
        np.testing.assert_allclose(abs(y-base), abs(shift)*(np.arange(len(t)) == node), atol=1e-8)
        sl = slice(node-1, node+2)
        b.plot(t[sl], y[sl], color=c, ls=":" if shift else "-", lw=1.7, label=label)
        b.plot(t[node], y[node], marker="o", color=c, ms=8)
    b.set(title="Three equally consistent histories", xlabel="Years from first acquisition",
          ylabel="Relative range  (mm)", xlim=(t[node-6], t[node+7]))
    b.legend(loc="upper right", fontsize=9, handlelength=1.55)
    finish(fig, "radar-bridge", "Envisat   /   Dalaison and Jolivet, KFTS-InSAR sample. Pixel (3, 8). "
           "Both shifts apply to one pair. No correction is inferred.", out)


def orbit(fields, path, fetch, out):
    m = reader("domains/astronomy/radial_velocity/tests/observations.py")
    tables = [m.read(path, fetch, i) for i in (3, 4, 8)]
    predictions = m.compare(fields/"astronomy/radial_velocity/example_astronomy_hd3651", tables)
    t, y, sigma = tables[2][5:].T
    fig, a, b = plate(110, "Astronomy   /   HD 3651",
                      "A 62-day orbit tested on later visits",
                      "Early spectra determine the orbit. Five visits calibrate a new offset after the Keck upgrade. The next 49 test both models.")
    fig.subplots_adjust(left=.085, right=.953, wspace=.278, bottom=.22)
    orbit, offset, _ = predictions[3, "eccentric"]
    phase = ((t-2450000.)/orbit[4]) % 1
    u = np.linspace(0, 1, 450)
    a.plot(u, m.rv(2450000.+u*orbit[4], orbit)+offset, color=TEAL, label="Eccentric fit", lw=2)
    a.errorbar(phase, y, yerr=sigma, ls="none", marker="o", color=INK, ms=5.7, elinewidth=.9, mec=PAPER, mew=.5,
               label="Later visits")
    a.set(title="Predicted and measured velocities", xlabel="Phase from HJD 2,450,000", ylabel="Velocity  (m/s)", xlim=(0, 1))
    a.legend(loc="lower right")
    for key, color in [("circular", RUST), ("eccentric", TEAL)]:
        pars, zero, score = predictions[3, key]
        err = y-zero-m.rv(t, pars)
        np.testing.assert_allclose(np.sqrt(np.mean(err**2)), score)
        b.step(np.r_[0, np.sort(np.abs(err)), 19], np.r_[np.arange(len(err)+1)/len(err), 1], where="post",
               color=color, label=f"{key.title()}   ·   {score:.2f} m/s RMS", lw=2)
    b.yaxis.set_major_formatter(PercentFormatter(1))
    b.set(title="Absolute errors on the same visits", xlabel="Absolute residual  (m/s)", ylabel="Fraction within this error",
          ylim=(0, 1.04), xlim=(0, 19))
    b.legend(loc="lower right")
    finish(fig, "eccentric-test", "NASA Exoplanet Archive   /   Fischer et al., Howard and Fulton. "
           "Bars use reported errors. The fits include 3 m/s of extra noise.", out)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fields", type=Path, help="Build tree of check-field-methods.mjs")
    parser.add_argument("--fetch", action="store_true", help="Retrieve missing public data")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    figures = [alloy, pulse, pressure, education, bikes, pacific, radar, orbit]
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
