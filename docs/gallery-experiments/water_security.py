"""Generate a stormwater budget and a monthly reservoir service comparison."""
import argparse
from pathlib import Path
import subprocess

from render import ROOT, INK, PAPER, TEAL, OCEAN, RUST, SOFT, plate, finish, np


def storm(series, balance, out):
    fig, a, b = plate(36, "Urban water   /   Stormwater", "Where does the stormwater go?",
                      "A retention cell receives runoff from pavement. Less water reaches the drain above capacity, and less tracer leaves the site.")
    limit = series["limit_lps"][0]
    a.axhline(limit, color=INK, lw=1.2, ls="--")
    a.text(3.89, limit + 5, f"Capacity   {limit:.0f} L/s", ha="right", color=INK, fontsize=10)
    names = ["Direct drainage", "With retention"]
    for i, color in enumerate((RUST, TEAL)):
        data = series[series["design"] == i]
        x, y = data["end_h"], data["outlet_lps"]
        a.plot(x, y, color=color, label=names[i], zorder=4)
        a.fill_between(x, limit, np.maximum(limit, y), color=color, alpha=.25, lw=0)
        a.text(3.91, 148 - 15 * i, f"{names[i]}    {balance['excess_m3'][i]:.1f} m³", color=color,
               fontsize=10.1, weight="bold", ha="right")
        export = balance["export_g"][i]
        b.bar(i, export, color=color, width=.64)
        b.text(i, export/2, f"Exported\n{export:,.0f} g", color=PAPER, ha="center", va="center",
               weight="bold", fontsize=11, linespacing=1.5)
    a.text(3.91, 163, "Volume above capacity", ha="right", fontsize=10, color=SOFT)
    a.set(xlim=(0, 4), xticks=range(5), ylim=(0, 180), yticks=np.arange(0, 176, 25),
          xlabel="Time since rain began  (h)", ylabel="Flow arriving at drain  (L/s)",
          title="First four hours at the outlet")
    level = balance["export_g"][1]
    for name, key, color, text in [("To soil", "infiltrated_g", OCEAN, PAPER),
                                   ("Treated", "removed_g", "#f0c264", INK)]:
        amount = balance[key][1]
        b.bar(1, amount, bottom=level, width=.64, color=color)
        b.text(1, level+amount/2, f"{name}   {amount:.0f} g", ha="center", va="center",
               color=text, weight="bold", fontsize=10)
        level += amount
    b.set(xlim=(-.6, 1.6), xticks=[0, 1], xticklabels=names, ylim=(0, 1400),
          ylabel="Tracer washed from the surface  (g)", title="Fate of the mobilized tracer")
    finish(fig, "stormwater", "Synthetic storm  /  63.25 mm on one hectare. The 500 m² cell treats part of the mass. Tracer entering the soil is tracked separately.", out)


def drought(monthly, out):
    fig, a, b = plate(37, "Water security   /   Drought", "Early rationing cuts the worst monthly deficit",
                      "Both policies meet the downstream target. Early rationing preserves storage but extends the observed shortage by two months.")
    reserve = monthly["reserve_m3"][0] / 1000
    a.axhspan(0, reserve, facecolor="#e6e4d9", zorder=1)
    a.text(.2, reserve / 2, "Protected reserve", color=SOFT, va="center", fontsize=10)
    a.axvline(7, ymax=.78, ls=":", color=SOFT, lw=1.1)
    for i, (name, color, marker) in enumerate([("Full requests", RUST, "s"), ("Early rationing", TEAL, "o")]):
        sample = monthly[monthly["policy"] == i]
        month = sample["month"]
        storage = np.r_[sample["initial_m3"][0], sample["storage_m3"]] / 1000
        short = sample["shortage_m3"] / 1000
        a.plot(np.r_[0, month], storage, color=color, label=name, lw=2.2, marker=marker, ms=5.4,
               mec=PAPER, mew=.8, linestyle="-" if i == 0 else "--")
        active = month >= 8
        centers = month[active] + (i - .5)*.36
        b.bar(centers, short[active], width=.335, color=color)
        peak = np.argmax(short[active])
        b.text(centers[peak], np.max(short) + .35, f"{np.max(short):.1f}", color=color, weight="bold",
               ha="center", va="bottom", fontsize=10.5)
    a.legend(loc="upper center", ncols=2, handlelength=1.8, columnspacing=1.5)
    a.set(title="Reservoir storage through the year", xlabel="End of month", ylabel="Stored water  (thousand m³)",
          xlim=(-.35, 12.4), xticks=[0, 3, 6, 9, 12], xticklabels=["Start", "Mar", "Jun", "Sep", "Dec"],
          ylim=(0, 100), yticks=np.arange(0, 81, 20))
    b.set(title="Shortfalls in the last five months", xlabel="Month", ylabel="Unmet demand  (thousand m³)",
          xlim=(7.45, 12.55), xticks=range(8, 13), xticklabels=["Aug", "Sep", "Oct", "Nov", "Dec"],
          ylim=(0, 15), yticks=np.arange(0, 15, 2))
    b.text(.04, .90, "Months with a shortfall", color=SOFT, fontsize=10, transform=b.transAxes)
    for i, (name, color) in enumerate([("Full requests", RUST), ("Early rationing", TEAL)]):
        count = np.count_nonzero(monthly["shortage_m3"][monthly["policy"] == i] > 0)
        b.text(.04, .81-.08*i, f"{name}    {count}", color=color, weight="bold", fontsize=10.3,
               transform=b.transAxes)
    finish(fig, "water-security", "Synthetic year  /  Demand is 20,000 m³ per month. Rationing starts below 60,000 m³ of accessible water. Both shortages are ongoing in December.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    folder = args.build.resolve() / "water-security-data"
    folder.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_water_security"], cwd=folder, check=True)

    def table(name):
        return np.genfromtxt(folder / f"{name}.csv", delimiter=",", names=True)

    storm(table("storm"), table("balance"), args.output)
    drought(table("reservoir"), args.output)
