"""Plates 127–136. Decisions and estimates under incomplete observation."""
import argparse
from hashlib import sha256
from itertools import combinations
from pathlib import Path
import re
import subprocess
import sys

from assumptions import reader, cached, output
from render import ROOT, INK, SOFT, OCEAN, RUST, TEAL, PURPLE, PAPER, plate, finish, np
from matplotlib.ticker import PercentFormatter


def jobs(fields, path, fetch, out):
    m = reader("domains/economics/principal/examples/job_corps.py")
    raw = output(fields/"economics/principal/example_economics_job_corps", m.payload(m.load(path, fetch)))
    rows = {}
    for line in raw.splitlines():
        key, index, *values = line.split()
        rows[key, int(index)] = np.array(values, dtype=float)
    fig, a, b = plate(127, "Economics   /   US Job Corps extract",
                      "Who would work under either assignment?",
                      "A small change in who works can reverse the sign of the mean gain. Even a positive mean leaves individual gains uncertain.")
    fig.subplots_adjust(left=.189, right=.96, wspace=.16, bottom=.222)
    labels = ["Pooled", "Equal weights", "Allow 1% loss", "$1,000 cap", "$250 cap", "Round to $25", "Round + switch"]
    a.axvline(0, color=SOFT, lw=1.4, ls="--")
    b.axvline(.5, color=SOFT, lw=1.4, ls="--")
    for i, row in enumerate([0, 1, 2, 5, 6, 7, 8]):
        color = RUST if i == 2 else TEAL if i == 1 else OCEAN
        for ax, measure in [(a, "mean"), (b, "positive")]:
            ax.plot(rows[measure, row][:2], [i]*2, color=color, lw=2.9, marker="|", ms=12, mew=2)
    a.set_yticks(range(7), labels)
    b.set_yticks(range(7), [""]*7)
    a.set(title="Mean weekly gain", xlabel="Dollars per week", xlim=(-8, 30), ylim=(6.7, -.7))
    b.set(title="Fraction who gain", xlabel="Share with higher earnings", xlim=(-.03, 1.03), ylim=(6.7, -.7))
    b.xaxis.set_major_formatter(PercentFormatter(1, decimals=0))
    finish(fig, "earnings-bounds", "Job Corps   /   Year four, workers under both assignments. "
           "Bounds use sample rates and a $500 cap unless indicated. No sampling adjustment.", out)


def hierarchy(fields, path, fetch, out):
    """Compare two norms on a single checked road-distance matrix."""
    m = reader("foundations/morphe/algebra/tests/matroid_reference.py")
    cached(path, ["eurodist.R"], fetch)
    data = path/"eurodist.R"
    url = ("https://raw.githubusercontent.com/wch/r-source/f4a8abb8162a1cb010b11ec1562191b14433dcd3"
           "/src/library/datasets/data/eurodist.R")
    raw = data.read_bytes() if data.is_file() else subprocess.check_output(
        ["curl", "-fsSL", "--max-time", "60", "--retry", "2", url])
    if sha256(raw).hexdigest() != "2a38fac5505a8c215ddcd05343d2f63e0d7138e11f60630d04db046914533f39":
        raise ValueError("unexpected eurodist.R digest")
    if not data.is_file():
        path.mkdir(parents=True, exist_ok=True)
        data.write_bytes(raw)
    source = raw.decode("ascii")
    values = map(int, source.split("structure(c(", 1)[1].split(")", 1)[0].split(","))
    names = re.findall(r'"([A-Za-z ]+)"', source.split("Labels = ", 1)[1].split(")", 1)[0])
    table = {frozenset(pair): x for pair, x in zip(combinations(names, 2), values, strict=True)}
    cities = ["Brussels", "Cologne", "Geneva", "Munich", "Paris"]
    pairs = list(combinations(cities, 2))
    costs = [table[frozenset(pair)] for pair in pairs]
    text = subprocess.check_output([fields/"morphe/algebra/example_morphe_matroid", "--cities"],
                                   input=" ".join(map(str, costs)), text=True)
    fig, a, b = plate(128, "Algebra   /   Ultrametric fitting",
                      "How far must the road distances move?",
                      "A hierarchy forces the two longest sides of every triangle to tie. The best correction depends on how distance errors are priced.")
    fig.subplots_adjust(left=.211, right=.963, wspace=.17, bottom=.218)
    order = np.argsort(costs)
    for ax, line, scales, name, color in zip([a, b], text.splitlines(), [[1]*10, costs],
                                            ["Kilometres", "Relative error"], [TEAL, PURPLE], strict=True):
        _, radius, count, _, _, *v = line.split()
        best, n = m.best_tree(costs, scales)
        if (m.F(radius), list(map(m.F, v)), int(count)) != best:
            raise ValueError("tree reference mismatch")
        x = np.array(costs)[order]
        y = np.array(list(map(float, best[1])))[order]
        ax.hlines(range(10), x, y, color=color, lw=1.8)
        ax.scatter(x, range(10), edgecolor=INK, facecolor=PAPER, s=41, zorder=3)
        ax.scatter(y, range(10), color=color, marker="s", s=39, zorder=4)
        dist = f"{float(best[0]):.1f} km" if ax is a else f"{float(best[0]):.1%}"
        ax.set_yticks(range(10), [" – ".join(pairs[i]) for i in order] if ax is a else [""]*10)
        ax.set(title=f"{name}   /   {n} optimal trees", ylim=(9.7, -.7), xlim=(100, 1740), xticks=[250, 500, 750, 1000, 1250, 1500],
               xlabel=f"Distance (km)   ·   maximum change {dist}")
    finish(fig, "road-hierarchies", "R datasets   /   Historical eurodist. Open circles show road distances. "
           "Squares show the greatest optimal fit among 105 binary trees.", out)


def film(fields, path, fetch, out):
    m = reader("domains/chemistry/transients/examples/check_film.py")
    cached(path, ["fluence.zip"], fetch)
    matrices = m.data(path)
    rows = m.parse(output(fields/"chemistry/example_chemistry_film", m.payload(matrices)))
    fig, a, b = plate(129, "Chemistry   /   Time-resolved spectra at 148 K",
                      "Shared decay times transfer poorly to a weaker pulse",
                      "Cut excitation fluence tenfold, then fit new amplitudes. Re-estimating the shared dynamics reduces errors at the longest delays.")
    fig.subplots_adjust(left=.09, right=.963, wspace=.255, bottom=.221)
    x, t, y = matrices[1]
    wave = np.delete(x, m.HELD)*60+750
    traces = np.delete(y, m.HELD, axis=0)
    mask = m.masks(t)[2]
    band = np.argmax(np.mean(abs(traces[:, mask]), axis=1))
    a.scatter(t[mask]/1000, traces[band, mask], s=46, color=INK, label="Measured", zorder=4)
    for j, label, color, marker in [(6, "Transfer", RUST, "s"), (4, "Refit", TEAL, "o")]:
        pred = np.array([[rows["time", j, k, delay][0] for delay in t[mask]] for k in range(len(wave))])
        rms = np.sqrt(np.mean((pred-traces[:, mask])**2, axis=1))
        a.plot(t[mask]/1000, pred[band], lw=2.35, color=color, label=label)
        b.plot(wave, rms, ls="none", marker=marker, ms=7, color=color,
               label=f"{label}   {np.sqrt(np.mean(rms**2)):.3f}")
        b.vlines(wave, 0, rms, color=color, lw=1.4, alpha=.53)
    a.set(title=f"Withheld delays near {wave[band]:.0f} nm", xlabel="Delay (ns)", ylabel="Scaled signal")
    b.set(title="Error by wavelength", xlabel="Band centre (nm)", ylabel="RMS prediction error", ylim=(0, None))
    a.legend(loc="best")
    b.legend(loc="best", title="Overall RMS")
    finish(fig, "film-transfer", "Li et al. (2026)   /   MAPbI₃ at 8.4 μJ/cm². Four decay modes, ten bands. "
           "Left panel selects the strongest mean absolute late signal.", out)



def access(fields, path, fetch, out):
    m = reader("domains/social-provision/overlap/examples/mpm.py")
    data = m.load(path, fetch)
    r = m.run(fields/"social_provision/overlap/example_social_provision_mpm", data)
    guess, lo, hi = np.stack([r["held", i][:3] for i in range(len(data))]).T
    reported = np.array([row[-1] for row in data])
    idx = np.argsort(reported)
    error = (guess-reported)*100
    fig, a, b = plate(130, "Public services   /   Multidimensional poverty",
                      "Six separate rates leave the overlap uncertain",
                      f"All {len(data)} published headcounts fit the bounds. Assuming independent deprivations misses "
                      f"{(abs(error) > 5).sum()} by more than five percentage points.")
    fig.subplots_adjust(left=.092, right=.966, wspace=.26, bottom=.216)
    ranks = np.arange(len(data))+1
    a.vlines(ranks, lo[idx], hi[idx], color=OCEAN, lw=2.25, alpha=.75, label="Feasible")
    a.scatter(ranks, reported[idx], color=RUST, s=17, zorder=3, label="Published")
    a.set(title="Withholding the headcount", xlabel="Rank by published headcount", ylabel="Share of population",
          xlim=(0, 68), ylim=(-.035, 1.02))
    a.yaxis.set_major_formatter(PercentFormatter(1, decimals=0))
    a.legend(loc="upper left")
    b.axhspan(-5, 5, color=TEAL, alpha=.09)
    b.axhline(0, ls="--", color=SOFT)
    b.scatter(100*(hi-lo), error, color=np.where(abs(error) > 5, RUST, OCEAN), s=29, alpha=.85, zorder=3)
    for i in [error.argmin(), error.argmax(), (hi-lo).argmax()]:
        b.annotate(data[i][0], (100*(hi-lo)[i], error[i]), xytext=(1, -14) if i == (hi-lo).argmax() else (7, -3),
                   textcoords="offset points", ha="right" if i == (hi-lo).argmax() else "left", color=INK, weight="bold")
    b.set(title="Independence assumption", xlabel="Width of bounds (percentage points)",
          ylabel="Estimate minus report (points)", xlim=(-2, 74), ylim=(-10, 12))
    finish(fig, "service-overlap", "World Bank   /   MPM, September 2026. Complete rows only, one per economy. "
           "Bounds vary overlap at fixed marginal rates.", out)


def berlin(fields, path, fetch, out):
    m = reader("domains/civil-engineering/overflow/examples/berlin.py")
    rows = m.launch(fields/"civil_engineering/overflow/example_civil_engineering_berlin", m.load(path, fetch))
    fig, a, b = plate(131, "Urban water   /   Berlin combined sewer overflow",
                      "A gate fitted to early storms loses its advantage",
                      "The fitted gate captures more chemical oxygen demand over 12 events. Passive storage wins on the following ten.")
    fig.subplots_adjust(left=.084, right=.97, wspace=.47, bottom=.22)
    totals = []
    for s in range(8):
        ids = np.arange(1, 13) if not s else np.arange(13, 23)
        gain = np.array([rows["event", s, i][10]-rows["event", s, i][3] for i in ids])
        totals.append(gain.sum())
        if s < 2:
            a.bar(ids, gain, width=.72, color=OCEAN if not s else RUST,
                  label=("Early" if not s else "Later")+f"   {totals[-1]:+.1f} kg")
    a.axhline(0, color=SOFT, lw=.85)
    a.axvline(12.5, color=SOFT, ls="--")
    a.set(title="Gate minus passive storage", xlabel="Event in time order", ylabel="Change in COD admitted (kg)",
          xticks=[1, 4, 8, 12, 16, 20, 22])
    a.legend(loc="best")
    b.axvline(0, color=SOFT, ls="--")
    for i, s in enumerate([1, 3, 4, 5, 6, 7]):
        low, high = rows["bounds", s][2:4]
        color = TEAL if s == 7 else RUST if s == 1 else OCEAN
        b.plot([low, high], [i]*2, lw=2.25, color=color)
        b.plot(totals[s], i, marker="o", color=color, ms=7)
    b.set_yticks(range(6), ["Later", "5 min lag", "Pump off", "Low reading", "Half full", "Cautious fit"])
    b.set(title="Later events under stress", xlabel="Total change and assay bounds (kg)", ylim=(5.7, -.7))
    finish(fig, "capture-gates", "Caradot et al. (2023)   /   MIA-CSO, Berlin. Bounds vary concentrations by ±20% "
           "with gate decisions fixed. Each event starts afresh.", out)


def reef(fields, path, fetch, out):
    m = reader("domains/oceanography/reef_heat/examples/palau.py")
    inputs = m.load(path, fetch)
    r = m.run(fields/"oceanography/reef_heat/example_oceanography_palau", inputs)
    sst, _, groups = inputs
    fig, a, b = plate(132, "Oceanography   /   Palau",
                      "What a satellite heat record can recover",
                      "Daily reports identify missing readings above the threshold. Heat exposure at depth can still exceed satellite estimates.")
    fig.subplots_adjust(left=.084, right=.969, wspace=.277, bottom=.22)
    base = np.array([r["pixel", i][0] for i in range(22)])
    hot = sst[m.SPLIT+247:m.SPLIT+254].T >= base[:, None]+100
    for stride, color, period in [(1, OCEAN, "Daily"), (7, RUST, "Weekly")]:
        lo, hi = np.stack([r["missing", i, stride].reshape(7, 2) for i in range(22)]).transpose(2, 0, 1)
        width = (hi-lo)/100
        for mask, style, label in [(hot, "-", "hot"), (~hot, "--", "cool")]:
            x = np.sort(width[mask])
            a.step(np.r_[x[0], x], np.arange(len(x)+1)/len(x), where="post", color=color, ls=style, lw=2.15,
                   label=f"{period}, {label}")
    a.yaxis.set_major_formatter(PercentFormatter(1, decimals=0))
    a.set(title="Seven missing days at 22 pixels", xlabel="Width of feasible interval (°C)",
          ylabel="Cumulative fraction", ylim=(-.03, 1.06))
    a.legend(loc="upper left", bbox_to_anchor=(.14, 1))
    later = groups[3][groups[3][:, 0] >= m.SPLIT, 0].astype(int)
    dates = m.DATES[later[83:]]

    def dose(i):
        return r["doses", 3, i][3:]

    b.fill_between(dates, dose(4), dose(3), color=TEAL, alpha=.17, lw=0)
    for i, label, color in [(0, "Satellite", OCEAN), (1, "Calibrated", RUST), (2, "Logger", TEAL)]:
        b.plot(dates, dose(i), color=color, label=label, lw=2.2, ls="--" if i == 1 else "-")
    ticks = dates[::60]
    b.set_xticks(ticks, [d.strftime("%d %b") for d in ticks])
    b.set(title="Southern and western Palau", xlabel="End of 84-day window in 2020", ylabel="Exposure (°C-weeks)")
    b.legend(loc="upper left")
    finish(fig, "reef-records", "Lippert et al. (2026)   /   Rolling heat sums at two reporting intervals. "
           "Shading varies the underwater reference by 1.96 standard errors.", out)


def arctic(fields, path, fetch, out):
    m = reader("domains/climate/moisture/examples/check_arctic.py")
    cached(path, [Path(m.URL).name], fetch)
    flights = m.data(m.obtain(path))
    rows = m.parse(output(fields/"climate/example_climate_arctic", m.payload(flights)))
    day = 16
    kept = [p for p in flights[day] if m.support(p)[-1] == 1]
    n = len(kept)
    np.testing.assert_equal(n, 22)
    order = np.argsort([p.launch[2] for p in kept], kind="stable")
    lat, lon, time = np.array([kept[i].launch for i in order]).T
    hour = time / 3600
    group = np.arange(n)*4//n
    angle, _, distance = m.EARTH.inv(np.full(n, m.LONGITUDE[day]), np.full(n, 74.), lon, lat)
    x, y = distance*np.sin(np.deg2rad(angle))/1000, distance*np.cos(np.deg2rad(angle))/1000
    error = np.array([[np.hypot(*rows[key, day, i][1:3]) for i in order]
                      for key in ("delete", "prediction")])
    rms = np.sqrt(np.mean(error**2, axis=1))
    np.testing.assert_allclose(rms, [rows["budget", day, 0][-1], rows["blocks", day][2]])
    last = group == 3
    np.testing.assert_equal((last.sum(), error[1].argmax()), (5, n-1))
    near = np.argmin(np.hypot(x[:-1]-x[-1], y[:-1]-y[-1]))
    _, _, meters = m.EARTH.inv(lon[near], lat[near], lon[-1], lat[-1])
    np.testing.assert_allclose(hour[-1]-hour[near], 5.5, atol=.01)
    fig, a, b = plate(133, "Atmospheric moisture   /   Arctic, 16 March 2022",
                      "Withholding a flight segment raises the error",
                      f"The space–time fit makes its largest error on HALO’s return, {meters/1000:.1f} km "
                      "from a site sampled 5½ hours earlier.")
    a.set_position([.084, .222, .343, .485])
    b.set_position([.537, .222, .425, .485])
    a.set_aspect("equal", adjustable="box")
    a.grid(axis="x", color="#dfe3de", lw=.8)
    a.plot(x, y, color="#9daeb4", lw=1.25, ls="--", zorder=2)
    for mask, color, marker, label in [(~last, OCEAN, "o", "First 17"), (last, RUST, "D", "Last five")]:
        a.scatter(x[mask], y[mask], s=53, color=color, edgecolor=PAPER,
                  marker=marker, linewidth=.8, zorder=4, label=label)
    a.set(title="Dropsonde releases in time order", xlabel="East of 74°N, 14°E  (km)", ylabel="North  (km)",
          xlim=(-785, 785), ylim=(-410, 810), xticks=[-400, 0, 400], yticks=[-300, 0, 300, 600])
    a.legend(loc="upper left", handletextpad=.35)
    for j, end in [(-2, (88, 655)), (-1, (228, -217)), (near, (-425, -121))]:
        h, minute = divmod(round(time[j]/60), 60)
        color = OCEAN if j == near else RUST
        a.annotate(f"{h:02}:{minute:02} UTC", (x[j], y[j]), xytext=end, color=color,
                   ha="right" if j == near else "left", fontsize=10, weight="bold", va="center",
                   arrowprops=dict(arrowstyle="-", color=color, lw=1))
    b.axvspan((hour[~last][-1]+hour[last][0])/2, 17.85, color=RUST, alpha=.052, lw=0)
    b.vlines(hour, *error, color="#adb9bc", lw=1.8, zorder=2)
    for idx, (label, color, marker) in enumerate([("One profile", TEAL, "o"), ("Time group", RUST, "D")]):
        b.scatter(hour, error[idx], s=58 if idx == 0 else 24, color=color, edgecolor=PAPER, linewidth=.6, zorder=3,
                  marker=marker, label=label)
        y0 = 533-77*idx
        b.scatter(10.90, y0, s=48, marker=marker, color=color)
        b.text(11.09, y0, label, color=color, va="center")
        b.text(13.57, y0, f"{rms[idx]:.1f}", weight="bold", color=color, ha="right", va="center")
    b.text(10.77, 661, "RMS across 22 launches", color=INK, fontsize=10.5, weight="bold")
    b.text(14.18, 662, "Last five withheld", color=RUST, fontsize=10, weight="bold")
    for j in [-2, -1]:
        b.annotate(f"{error[1, j]:.0f}", (hour[j], error[1, j]), xytext=(-8, -3) if j == -1 else (0, 8),
                   textcoords="offset points", color=RUST, fontsize=10.5, weight="bold",
                   ha="right" if j == -1 else "center")
    b.set(title="Water vapor transport error per launch", ylabel="Vector error  (kg m⁻¹ s⁻¹)",
          xlabel="Launch time  (UTC)", xlim=(10.45, 17.85), ylim=(-28, 885),
          xticks=[11, 13, 15, 17], xticklabels=["11:00", "13:00", "15:00", "17:00"], yticks=[0, 200, 400, 600, 800])
    finish(fig, "arctic-flux", "George et al. (2024)   /   PANGAEA 968900, CC BY 4.0. 950–300 hPa transport. "
           "Each of four consecutive groups is withheld in turn.", out)


def dunes(fields, path, fetch, out):
    m = reader("domains/ecology/survey/examples/dune.py")
    rows = m.launch(fields/"ecology/survey/example_ecology_dune", *m.load(path, fetch))
    fig, a, b = plate(134, "Field ecology   /   Dutch dune meadows",
                      "Counting more taxa can still miss the rarest",
                      "Repeat visits improve detection. Protecting each rare record separately gives limited assurance of finding all three together.")
    fig.subplots_adjust(left=.086, right=.968, wspace=.24, bottom=.22)
    for case, visits, label, color, style in [(0, 1, "Recorded", INK, ":"),
                                              (2, 1, "One visit", RUST, "-"), (2, 2, "Two visits", TEAL, "-")]:
        x = np.arange(1, 21)
        a.plot(x, [rows["curve", case, visits, i][0] for i in x], color=color, ls=style,
               lw=2.4, marker="o", ms=3.5, label=label)
    a.set(title="Expected number of taxa", xlabel="Random plots without replacement", ylabel="Taxa recorded",
          xticks=[1, 5, 10, 15, 20], ylim=(3, 31))
    a.legend(loc="lower right")
    for policy, label, color, marker in [(1, "Flexible", OCEAN, "s"), (2, "Protected", TEAL, "o")]:
        data = [(j, rows["plan", policy, j][16]) for j in range(12, 81, 4) if rows["plan", policy, j][1]]
        cost, chance = np.array(data).T
        b.plot(cost, chance, color=color, lw=2.2, label=label, marker=marker, ms=5)
    b.axvline(40, color=SOFT, lw=1.35, ls="--")
    y = rows["plan", 2, 40][16]
    b.annotate(f"{y:.1%}", xy=(40, y), xytext=(28, .067), color=INK, weight="bold",
               arrowprops=dict(arrowstyle="->", color=SOFT))
    b.yaxis.set_major_formatter(PercentFormatter(1, decimals=0))
    b.set(title="Chance of finding all three", xlabel="Survey budget (cost units)", ylabel="Joint detection probability",
          xticks=[12, 24, 40, 52, 64, 80])
    b.legend(loc="upper left")
    finish(fig, "meadow-design", "Vegan   /   20 plots, 30 taxa. Simulated detection varies by cover class. "
           "Protected designs require at least 35% for each single-plot taxon.", out)


def frames(fields, out):
    m = reader("foundations/physis/geometry/tests/reference_cartan.py")
    binary = fields/"physis/geometry/example_physis_cartan"
    runs = np.stack(m.run(binary)["sphere"])
    orbit = m.run(binary, "3.986004e14", "7020100")["orbit"][0]
    fig, a, b = plate(135, "Geometry   /   Parallel transport",
                      "Accurate transport still needs a physical model",
                      "Refining the path stabilizes a transported frame. A spherical orbit calculation retains a visible offset from the mission prediction.")
    fig.subplots_adjust(left=.098, right=.96, wspace=.485, bottom=.22)
    for f, label, color, marker in [(slice(1, 10), "Frame", OCEAN, "o"), (slice(10, 13), "Displacement", TEAL, "s")]:
        changes = np.abs(np.diff(runs[:, f], axis=0)).max(axis=1)
        a.semilogy(runs[1:, 0], changes, color=color, lw=2.2, label=label, marker=marker, ms=6)
    a.set_xscale("log", base=2)
    a.set_xticks(runs[1:, 0], [str(int(n)) for n in runs[1:, 0]])
    a.set(title="Path on the unit 3-sphere", xlabel="Steps after doubling", ylabel="Largest component change")
    a.legend(loc="upper right")
    b.set_yticks(range(4), ["Transport", "Circular law", "Mission", "Observed"])
    b.set(title="Gravity Probe B comparison", xlabel="Drift magnitude (mas per year)", xlim=(6578, 6635), ylim=(3.72, -.72))
    for i, (v, color) in enumerate([(orbit[3], TEAL), (orbit[4], OCEAN), (6606.1, PURPLE), (6601.8, RUST)]):
        b.errorbar(v, i, xerr=18.3 if i == 3 else 0, lw=2, capsize=5, marker="o", color=color, ms=7)
        digits = f"{v:.4f}" if i < 2 else f"{v:.1f}" if i == 2 else f"{v:.1f} ± 18.3"
        b.annotate(digits, (v, i), xytext=(-11, -3) if i < 3 else (0, 13), textcoords="offset points",
                   ha="right" if i < 3 else "center", color=INK, weight="bold")
    finish(fig, "frame-drift", "Everitt et al. (2011)   /   Geodetic drift. The two circular calculations use a 642 km "
           "orbit around a spherical, nonrotating Earth.", out)


def mobility(fields, path, fetch, out):
    # The standalone replay imports its sibling workbook reader.
    folder = ROOT/"domains/social-provision/overlap/examples"
    sys.path.insert(0, str(folder))
    try:
        m = reader("domains/social-provision/overlap/examples/mobility.py")
    finally:
        sys.path.pop(0)
    cases = m.scenarios(path, fetch)
    command = fields/"social_provision/overlap/example_social_provision_mobility"
    payload = "".join(" ".join(map(str, [i, rho, *x, *y]))+"\n" for i, (_, rho, x, y) in enumerate(cases))
    values = {}
    for row in output(command, payload).splitlines():
        measure, i, lo, hi = row.split()
        values[measure, int(i)] = float(lo), float(hi)
    # A lower-dimensional LP maximizes the mass shared at both dates.
    pairs = cases[::2]
    payload = "".join(" ".join(map(str, [i, 2, *x, *y]))+"\n" for i, (_, _, x, y) in enumerate(pairs))
    text = subprocess.check_output([command, "--stable"], text=True, input=payload)
    for i, line in zip(range(len(pairs)), text.splitlines(), strict=True):
        tag, index, shared = line.split()
        if tag != "stable" or int(index) != i:
            raise ValueError("unexpected shared profile result")
        np.testing.assert_allclose(float(shared)+values["move", 2*i][0], 1, atol=2e-8, rtol=0)
    fig, a, b = plate(136, "Household surveys   /   West Africa, 2018 and 2021",
                      "Who crossed the poverty threshold?",
                      "Allow 10% turnover and no threshold exits are required. In five economies some residents must still change at least one indicator.")
    fig.subplots_adjust(left=.173, right=.962, wspace=.16, bottom=.223)
    names = ["Benin", "Burkina Faso", "Côte d’Ivoire", "Guinea-Bissau", "Mali", "Niger", "Senegal", "Togo"]
    for i in range(8):
        for j, (name, color, marker) in enumerate([("All retained", OCEAN, "s"), ("90% retained", RUST, "o")]):
            index = 2*i+j
            y = i+(-.15 if not j else .15)
            a.plot(values["exit", index], [y]*2, color=color, lw=2.35, marker="|", ms=7, mew=1.6)
            x = values["move", index][0]
            b.hlines(y, 0, x, color=color, lw=1.8)
            b.plot(x, y, marker=marker, color=color, ms=6, label=name if not i else None)
    a.set_yticks(range(8), names)
    b.set_yticks(range(8), [""]*8)
    for ax in a, b:
        ax.xaxis.set_major_formatter(PercentFormatter(1, decimals=0))
        ax.set_ylim(7.67, -1.28)
    a.set(title="Crossed below the threshold", xlabel="Feasible share of retained people", xlim=(-.015, .61))
    b.set(title="At least one indicator changed", xlabel="Minimum share of retained people", xlim=(-.009, .22),
          xticks=[0, .05, .10, .15, .20])
    b.legend(loc="upper center", bbox_to_anchor=(.5, 1.045), ncol=2)
    finish(fig, "survey-turnover", "World Bank   /   EHCVM summaries in MPM. Retention describes the population in both years. "
           "Individual histories are unknown.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fields", type=Path, help="Build tree of check-field-methods.mjs")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    parser.add_argument("--fetch", action="store_true", help="Allow downloads for missing observations")
    for fn in [jobs, hierarchy, film, access, berlin, reef, arctic, dunes, mobility]:
        parser.add_argument("--"+fn.__name__, type=Path)
    for fn in [frames]:
        parser.add_argument("--"+fn.__name__, action="store_true")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    chosen = False
    for fn in [jobs, hierarchy, film, access, berlin, reef, arctic, dunes, frames, mobility]:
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
