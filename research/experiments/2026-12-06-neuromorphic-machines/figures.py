"""The experiment's figures, from results/ into figures/ (1600 x 1000 JPEG, the house style of research/experiments/style).

    python figures.py

1. steps.jpg: each step's duration at L2 under the quiescent barrier, packed and spread, with the spikes of the step.
2. energy.jpg: the energy by action and power state, as fast as the barrier allows and in biological real time, with the
   intervals of reference-1's table.
3. cores.jpg: the mesh, each core's energy and neurons, packed and spread.
4. width.jpg: which coefficients make the real-time energy's interval wide.
5. square.jpg: rates and coefficients of variation over realisations, the network's meaning (snn) against the machine (L1).
"""

import csv
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "style"))
from search_style import CYCLE, HAIRLINE, INK, MUTED, ORCHID, PAPER, figure, plt, source, title  # noqa: E402

RESULTS = HERE / "results"
FIGURES = HERE / "figures"
PACKED, SPREAD = CYCLE[0], CYCLE[1]
SOURCE = "Brunel's network (2,500 neurons, 625,000 synapses, J = 0.5 mV) on reference-1 (8 × 8 cores, 28 nm, every coefficient of grade C); research/experiments/2026-12-06-neuromorphic-machines"


def table(name):
    with open(RESULTS / name, newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def summary():
    out = {}
    for r in table("summary.tsv"):
        out[(r["case"], r["quantity"])] = float(r["value"])
    return out


def save(fig, name):
    FIGURES.mkdir(exist_ok=True)
    fig.savefig(FIGURES / f"{name}.jpg", dpi=100, pil_kwargs={"quality": 90, "optimize": True})
    plt.close(fig)


def steps(s):
    fig, axes = figure(2, 1, sharex=True)
    for ax, case, colour in zip(axes, ("packed", "spread"), (PACKED, SPREAD)):
        rows = table(f"steps-{case}.tsv")
        t = [int(r["step"]) for r in rows]
        d = [float(r["duration_ns"]) for r in rows]
        k = [int(r["spikes"]) for r in rows]
        ax.plot(t, d, color=colour, lw=0.9)
        ax.set_ylabel("step (ns)")
        ax2 = ax.twinx()
        ax2.fill_between(t, k, step="mid", color=MUTED, alpha=0.18, lw=0)
        ax2.set_ylabel("spikes in the step", color=MUTED)
        ax2.grid(False)
        ax2.spines["right"].set_visible(True)
        ax2.spines["right"].set_color(HAIRLINE)
        ax.set_zorder(ax2.get_zorder() + 1)
        ax.patch.set_visible(False)
        cores = int(s[(case, "cores holding neurons")])
        ax.set_title(f"{case}: {cores} cores hold neurons; mean step {s[(case, 'step time, mean')]:.0f} ns, longest {s[(case, 'step time, longest')]:.0f} ns; "
                     f"{s[(case, 'speed against biological real time')]:.0f} × real time", loc="left", color=INK)
    axes[-1].set_xlabel("step (0.1 ms of the network each)")
    title(fig, "How long each step takes on the machine", "the quiescent barrier: a step ends when every delivery of its spikes has been accumulated")
    fig.subplots_adjust(top=0.84, bottom=0.1, left=0.07, right=0.93, hspace=0.3)
    source(fig, SOURCE)
    save(fig, "steps")


def energy(s):
    rows = {c: table(f"actions-{c}.tsv") for c in ("packed", "spread")}
    names = [r["action"] for r in rows["packed"]]
    value = {c: {r["action"]: float(r["joules"]) for r in rows[c]} for c in rows}
    low = {c: {r["action"]: float(r["low"]) for r in rows[c]} for c in rows}
    high = {c: {r["action"]: float(r["high"]) for r in rows[c]} for c in rows}
    keep = sorted([n for n in names if max(value["packed"][n], value["spread"][n]) > 0], key=lambda n: -value["packed"][n])
    fig, ax = figure()
    y = range(len(keep))
    for off, case, colour in ((-0.2, "packed", PACKED), (0.2, "spread", SPREAD)):
        v = [value[case][n] * 1e6 for n in keep]
        lo = [max(0.0, (value[case][n] - low[case][n]) * 1e6) for n in keep]
        hi = [(high[case][n] - value[case][n]) * 1e6 for n in keep]
        ax.barh([i + off for i in y], v, height=0.38, color=colour, label=f"{case}: {s[(case, 'energy')]:.0f} µJ in [{s[(case, 'energy, low')]:.0f}, {s[(case, 'energy, high')]:.0f}]")
        ax.errorbar(v, [i + off for i in y], xerr=[lo, hi], fmt="none", ecolor=INK, elinewidth=0.7, capsize=2)
    ax.set_yticks(list(y))
    ax.set_yticklabels([n.replace(" (residence, s)", " (power)") for n in keep])
    ax.invert_yaxis()
    ax.set_xscale("log")
    ax.set_xlabel("energy over 200 ms of the network, as fast as the barrier allows (µJ, log scale; bars: the table's intervals)")
    ax.legend(loc="lower right")
    rt_p, rt_s = s[("packed-rt", "energy")], s[("spread-rt", "energy")]
    title(fig, "Where the energy goes", f"in biological real time the machine idles, powered, between steps: {rt_p:.0f} µJ packed and {rt_s:.0f} µJ spread, "
          f"{rt_p and s[('packed-rt', 'energy with cores holding no neuron gated off')]:.0f} and {s[('spread-rt', 'energy with cores holding no neuron gated off')]:.0f} µJ with empty cores gated off")
    fig.subplots_adjust(top=0.86, bottom=0.1, left=0.2, right=0.97)
    source(fig, SOURCE)
    save(fig, "energy")


def cores(s):
    fig, axes = figure(1, 2)
    vmax = 0
    grids = {}
    for case in ("packed", "spread"):
        rows = table(f"cores-{case}.tsv")
        g = [[0.0] * 8 for _ in range(8)]
        n = [[0] * 8 for _ in range(8)]
        for r in rows:
            x, yy = int(r["x"]), int(r["y"])
            g[yy][x] = (float(r["core_joules"]) + float(r["router_joules"])) * 1e6
            n[yy][x] = int(r["neurons"])
        grids[case] = (g, n)
        vmax = max(vmax, max(max(row) for row in g))
    for ax, case in zip(axes, ("packed", "spread")):
        g, n = grids[case]
        im = ax.imshow(g, cmap=ORCHID, vmin=0, vmax=vmax, origin="lower")
        for yy in range(8):
            for x in range(8):
                ax.text(x, yy, str(n[yy][x]) if n[yy][x] else "·", ha="center", va="center", fontsize=10, color=INK if g[yy][x] < 0.6 * vmax else PAPER)
        ax.set_xticks(range(8))
        ax.set_yticks(range(8))
        ax.grid(False)
        ax.set_title(f"{case}: Σ(λ − 1) = {s[(case, 'connectivity sum (lambda - 1)')]:.0f}; tree links {s[(case, 'XY tree links per spike of every neuron')]:.0f}", loc="left")
    for ax in axes:
        ax.set_xlabel("column")
        ax.set_ylabel("row")
    title(fig, "The mesh: each core's energy, and the neurons it holds", f"packing minimises traffic and leaves {64 - int(s[('packed', 'cores holding neurons')])} cores empty; spreading fills {int(s[('spread', 'cores holding neurons')])} cores with at most {int(s[('spread', 'most neurons on a core')])} neurons each")
    fig.subplots_adjust(top=0.84, bottom=0.1, left=0.06, right=0.86, wspace=0.18)
    cax = fig.add_axes([0.89, 0.18, 0.014, 0.58])
    cb = fig.colorbar(im, cax=cax)
    cb.set_label("energy of a core and its router (µJ)")
    source(fig, SOURCE)
    save(fig, "cores")


def width(s):
    rows = table("width.tsv")[:10]
    fig, ax = figure()
    names = [r["coefficient"] for r in rows]
    shares = [float(r["share"]) for r in rows]
    ax.barh(range(len(rows)), shares, color=PACKED)
    ax.set_yticks(range(len(rows)))
    ax.set_yticklabels(names)
    ax.invert_yaxis()
    ax.set_xlabel("share of the energy's interval (high − low) owed to the coefficient")
    for i, v in enumerate(shares):
        ax.text(v + 0.005, i, f"{v:.1%}", va="center", color=MUTED, fontsize=11)
    title(fig, "What to calibrate first", "packed, in biological real time: the interval of the energy, coefficient by coefficient (every coefficient of grade C)")
    fig.subplots_adjust(top=0.86, bottom=0.1, left=0.2, right=0.95)
    source(fig, SOURCE)
    save(fig, "width")


def square(s):
    rows = table("statistics.tsv")
    fig, axes = figure(1, 2)
    for ax, quantity, label in zip(axes, ("rate_hz", "cv"), ("rate (Hz)", "mean coefficient of variation")):
        for j, pop in enumerate(("E", "I")):
            for k, (level, colour) in enumerate((("snn", MUTED), ("machine", PACKED))):
                v = [float(r[quantity]) for r in rows if r["population"] == pop and r["level"] == level]
                x = [j * 2 + k * 0.6 + (i - 2.5) * 0.04 for i in range(len(v))]
                ax.scatter(x, v, color=colour, s=50, label=level if j == 0 else None, zorder=3)
                ax.hlines(sum(v) / len(v), j * 2 + k * 0.6 - 0.2, j * 2 + k * 0.6 + 0.2, color=colour, lw=2)
        ax.set_xticks([0.3, 2.3])
        ax.set_xticklabels(["excitatory", "inhibitory"])
        ax.set_ylabel(label)
        tE = s[("square", f"E: Welch t of the {'rate' if quantity == 'rate_hz' else 'CV'}")]
        tI = s[("square", f"I: Welch t of the {'rate' if quantity == 'rate_hz' else 'CV'}")]
        ax.set_title(f"Welch's t: {tE:+.2f} (E), {tI:+.2f} (I)", loc="left")
        ax.legend(loc="best")
    title(fig, "The machine against the network's meaning", "six realisations each, one second: snn in double precision with its own Poisson streams, the machine with membrane potentials in s8.12 and its own generator")
    fig.subplots_adjust(top=0.84, bottom=0.1, left=0.07, right=0.97, wspace=0.25)
    source(fig, SOURCE)
    save(fig, "square")


if __name__ == "__main__":
    s = summary()
    steps(s)
    energy(s)
    cores(s)
    width(s)
    square(s)
    print("figures written to", FIGURES)
