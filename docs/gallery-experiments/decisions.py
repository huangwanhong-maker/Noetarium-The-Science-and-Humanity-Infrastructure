"""Render measured air temperatures and the synthetic decision experiments."""
import argparse
import io
from pathlib import Path
import subprocess
import sys

from render import ROOT, INK, SOFT, PAPER, TEAL, RUST, OCEAN, plate, finish, np
from matplotlib.collections import LineCollection
from matplotlib.colors import ListedColormap
from matplotlib.patches import Patch


def hot_air(build, data, cache, out):
    script = ROOT / "domains/urban-science/thermal/tests/validate_melbourne.py"
    segments = data / "air.csv"
    result = subprocess.check_output([sys.executable, script, build / "check_urban_thermal", "--cache", cache,
                                     "--output", segments], text=True)
    print(result.splitlines()[0])
    values = np.genfromtxt(io.StringIO(result), skip_header=1, delimiter=",", names=True)
    t = np.genfromtxt(segments, delimiter=",", names=True)
    fig, a, b = plate(47, "Urban air   /   Melbourne", "Two days above and below 30 °C",
                      "Both park sensors cover all 24 daytime hours across 20 and 21 January 2025. The other two have gaps.")
    fig.subplots_adjust(left=.076, right=.96, wspace=.41)
    names = ["Birrarung Marr", "Collins St", "Batman Park", "Swanston St"]
    for site, color, name in [(1, RUST, names[0]), (4, OCEAN, names[2])]:
        rows = t[(t["site"] == site) & (t["valid"] == 1)]
        x = (np.c_[rows["start_utc_seconds"], rows["end_utc_seconds"]] - t["start_utc_seconds"].min()) / 3600
        y = np.c_[rows["start_c"], rows["end_c"]]
        a.add_collection(LineCollection(np.stack([x, y], axis=-1), colors=color, lw=2, label=name))
    for begin in [7, 31]:
        a.axvspan(begin, begin + 12, color="#ebe8d8", zorder=-1)
    a.axhline(30, color=INK, ls=":", lw=1.3)
    a.set(title="Air temperature at two parks", xlabel="Local time  (AEDT)", ylabel="Temperature  (°C)",
          xlim=(0, 48), xticks=np.arange(0, 49, 8), xticklabels=["00", "08", "16", "00", "08", "16", "00"],
          ylim=(14, 41))
    a.legend(loc="upper right", ncol=2, columnspacing=1.1)
    day = values[values["day"] == 1]
    excess = day["degree_hours_above_30"]
    b.barh(range(4), excess, height=.57, color=[RUST, SOFT, OCEAN, SOFT])
    for i, (value, hours) in enumerate(zip(excess, day["valid_h"])):
        b.text(1, i, f"{value:.1f}", color="white", va="center", weight="bold")
        b.text(value + .5, i, f"{hours:.1f} h", color=SOFT, va="center", fontsize=10)
    b.set(title="Excess heat from 07:00 to 19:00", xlabel="Degree-hours above 30 °C",
          xlim=(0, 31), yticks=range(4), yticklabels=names, ylim=(3.6, -.6))
    b.grid(False)
    finish(fig, "urban-air", "City of Melbourne, modified (CC BY 4.0)   /   Shading shows daytime. "
           "Hours beside each bar give valid daytime coverage.", out)


def repairs(t, out):
    fig, a, b = plate(48, "Water service   /   Repair order", "Which branch should the crew restore first?",
                      "One branch requests twice as much water. The other serves four times as many people. Each repair takes 15 minutes.")
    for i, color, name in [(0, OCEAN, "Higher flow first"), (1, RUST, "More users first")]:
        x = t[t["people_first"] == i]
        time = np.r_[x["start"], x["end"][-1]]
        for ax, field, total, unit in [(a, "litres_per_second", "volume", " m³"), (b, "users", "person_h", " person-hours")]:
            values = np.r_[x[field], x[field][-1]]
            ax.step(time, values, where="post", color=color, ls="--" if i else "-", lw=2.5,
                    label=f"{name}   {x[total][0]:g}{unit}")
            ax.fill_between(time, values, step="post", color=color, alpha=.085)
    for ax in (a, b):
        ax.set(xlabel="Minutes after both pipes close", xticks=[0, 15, 30, 45, 60], xlim=(0, 60))
        ax.legend(loc="upper right", fontsize=9.6)
    a.set(title="Demand left unmet", ylabel="Litres per second", ylim=(-.15, 4.35), yticks=[0, 1, 2, 3])
    b.set(title="People without water", ylabel="Residents", ylim=(-25, 730), yticks=[0, 100, 200, 300, 400, 500])
    finish(fig, "water-repairs", "Synthetic network   /   The areas under the curves give total unmet volume and lost service. "
           "Both branches recover after 30 minutes.", out)


def rules(rows, score, out):
    fig, a, b = plate(49, "Water storage   /   Scenario discovery", "A simple rule misses part of the risk",
                      "The outlined region predicts an annual supply shortfall above 5%. Its boundaries stay fixed on the second grid.")
    fig.subplots_adjust(wspace=.2, left=.083, right=.955, bottom=.26, top=.675)
    colors = ["#d4e5e1", "#753251", "#edc078", "#bd5f45"]
    for i, ax in enumerate((a, b)):
        t = rows[rows["test"] == i]
        state = t["failure"] + 2 * t["selected"]
        x, y = np.unique(t["demand"]), np.unique(t["inflow"])
        ax.grid(False)
        ax.pcolormesh(x, y, state.reshape(len(x), len(y)).T, cmap=ListedColormap(colors),
                      vmin=-.5, vmax=3.5, shading="nearest")
        l, h = score[i]["demand_floor"], score[i]["flow_ceiling"]
        ax.plot([l, l, x.max() + .2], [y.min() - 2, h, h], color=INK, lw=2.2)
        ax.set(xlabel="Monthly demand  (thousand m³)", xticks=[14, 16, 18, 20, 22, 24], xlim=(14, 24), ylim=(50, 150))
        ax.set_title(("Training" if i == 0 else "Held out") +
                     f"   /   {score[i]['coverage']:.1%} coverage, {score[i]['density']:.1%} precision", fontsize=11.2)
    a.set_ylabel("Jun–Dec inflow  (% of base)")
    fig.legend(handles=[Patch(color=c, label=label) for c, label in zip(
        colors, ["Correctly excluded", "Missed failure", "False alarm", "Correctly flagged"])],
        loc="center", bbox_to_anchor=(.5, .142), ncol=4)
    finish(fig, "failure-rule", "Synthetic reservoir   /   The test grid shifts both inputs by half a step. "
           "Each combination has equal weight within its grid.", out)


def stress(t, out):
    fig, a, b = plate(50, "Policy   /   Scenario probabilities", "Cost and regret rank the plans differently",
                      "At radius 0.20, plan B has the lowest worst expected cost. Plan C has the lowest worst expected regret.")
    for ax, field, title in ((a, "cost", "Worst expected cost"), (b, "regret", "Worst expected regret")):
        ax.axvline(.20, color=INK, lw=1.3, ls=":")
        for i, color in enumerate((RUST, OCEAN, TEAL)):
            x = t[t["plan"] == i]
            ok = x["feasible"] == 1
            ax.plot(x["radius"], x[field], color=color, lw=1.6, ls="--", alpha=.65)
            ax.plot(x["radius"][ok], x[field][ok], color=color, label="ABC"[i], lw=2.7)
            p = x[x["radius"] == .20][0]
            if p["feasible"]:
                ax.scatter(.2, p[field], c=color, s=62, edgecolor=PAPER, zorder=5)
        ax.set(title=title, xlabel="Total variation radius", ylabel="Cost units", xlim=(0, .4),
               xticks=[0, .1, .2, .3, .4])
        ax.legend(loc="center right", ncol=3, columnspacing=.95, handlelength=1.5)
    b.set_ylim(1.55, 6.45)
    a.set_ylim(4.4, 10.8)
    finish(fig, "policy-regret", "Three synthetic plans   /   Dashed portions exceed the 30% failure limit under at least "
           "one allowed probability distribution.", out)


def household(risk, t, out):
    fig, a, b = plate(51, "Economics   /   Distribution", "Who crosses the poverty line?",
                      "Averaging welfare first hides some households that fall below the poverty line in adverse scenarios.")
    a.bar(np.arange(8), 100 * risk["probability"], width=.67, color=[RUST if v < 6 else TEAL for v in risk["welfare"]])
    for x, y in enumerate(100 * risk["probability"]):
        a.text(x, y + 2, f"{y:.0f}%", va="bottom", ha="center", color=SOFT, fontsize=10)
    a.set(title="Risk at a line of 6 units", xlabel="Current real welfare per equivalent person", ylabel="Probability  (%)",
          xticks=range(8), xticklabels=risk["welfare"].astype(int), ylim=(0, 100))
    a.axvline(2.5, color=INK, ls=":", lw=1.2)
    for field, label, color in (("expected", "Average over scenarios", TEAL), ("by_mean", "At mean welfare", RUST)):
        b.step(t["line"], t[field] * 100, where="pre", color=color, label=label)
        row = t[t["line"] == 6][0]
        b.scatter(6, row[field] * 100, color=color, edgecolor=PAPER, s=48, zorder=4)
    b.axvline(6, color=INK, ls=":", lw=1.2)
    b.set(title="Share of people below each line", xlabel="Poverty line  (real units)",
          ylabel="Weighted share  (%)", ylim=(-4, 104), xlim=(0, 26))
    b.legend(loc="lower right")
    finish(fig, "household-risk", "Eight synthetic households represent 26 people. "
           "The three scenarios have fixed probabilities. The chart omits survey sampling uncertainty.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--urban", type=Path, default=ROOT / "build/urban-science")
    parser.add_argument("--air-cache", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    folder = args.build.resolve() / "decisions-data"
    folder.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_decisions"], cwd=folder, check=True)

    def table(name):
        return np.genfromtxt(folder / f"{name}.csv", delimiter=",", names=True)

    hot_air(args.urban, folder, args.air_cache or folder, args.output)
    repairs(table("repairs"), args.output)
    rules(table("conditions"), table("quality"), args.output)
    stress(table("policies"), args.output)
    household(table("risk"), table("incidence"), args.output)
