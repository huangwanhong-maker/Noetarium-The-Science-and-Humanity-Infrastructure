"""Render daily reanalysis indices and a synthetic climatic water balance."""
import argparse
from pathlib import Path
import subprocess
import sys

from render import ROOT, INK, PAPER, TEAL, OCEAN, RUST, SOFT, plate, finish, np


def weather(daily, rainfall, out):
    fig, a, b = plate(34, "Climate   /   Melbourne reanalysis", "Hot days and heavy rain in Melbourne",
                      "The heat threshold varies with the season. The wettest day and the wettest five days can peak in different years.")
    d, tx, limit = daily["day"], daily["tx"], daily["reference"]
    hot = tx > limit
    a.scatter(d[~hot], tx[~hot], color=OCEAN, alpha=.56, s=10, lw=0)
    a.plot(d, limit, color=INK, lw=1.2, label="90th percentile")
    a.scatter(d[hot], tx[hot], color=RUST, s=17, lw=.35, edgecolor=PAPER, zorder=3)
    a.text(.5, .915, f"{hot.sum()} days above the threshold", ha="center", transform=a.transAxes,
           color=RUST, weight="bold", fontsize=10.6)
    a.legend(loc="lower center", frameon=True, facecolor=PAPER, edgecolor="none")
    a.set(title="Daily maximum temperature in 2025", xlim=(-5, 370), ylim=(0, 47),
          xlabel="Month  (UTC)", ylabel="Highest hourly sample  (°C)",
          xticks=[1, 60, 121, 182, 244, 305], xticklabels=["Jan", "Mar", "May", "Jul", "Sep", "Nov"])
    years, rx1, rx5 = rainfall["year"], rainfall["rx1"], rainfall["rx5"]
    b.vlines(years, rx1, rx5, color="#9db8c1", lw=2.2, zorder=2)
    b.scatter(years, rx5, color=TEAL, edgecolor=PAPER, s=58, lw=1., label="5 days", zorder=3)
    b.scatter(years, rx1, marker="D", color=OCEAN, edgecolor=PAPER, s=41, lw=1., label="1 day", zorder=3)
    j = np.argmax(rx5)
    b.annotate(f"{rx5[j]:.1f} mm", (years[j], rx5[j]), xytext=(0, 10), ha="center",
               textcoords="offset points", fontsize=10, weight="bold", color=TEAL)
    j = np.argmax(rx1)
    b.annotate(f"{rx1[j]:.1f} mm", (years[j], rx1[j]), xytext=(years[j], 12), ha="center",
               fontsize=10, weight="bold", color=OCEAN,
               arrowprops=dict(arrowstyle="-", lw=1, ls=":", color=OCEAN, shrinkB=5))
    b.set(title="Annual rainfall maxima", ylabel="Accumulated rainfall  (mm)", xlabel="Calendar year",
          xlim=(2008.25, 2025.75), ylim=(0, max(110, rx5.max()+14)), xticks=np.arange(2009, 2026, 3))
    b.legend(loc="upper right", ncol=2, handletextpad=.15, columnspacing=.8)
    finish(fig, "weather", "Open-Meteo.com  /  Copernicus ERA5  /  CC BY 4.0     •     UTC days. The short 2009–2018 reference uses five-day windows centred on each date.", out)


def drought(data, out):
    fig, a, b = plate(35, "Climate   /   Water demand", "The same rain, a larger water deficit",
                      "Adding 4 °C to each day leaves the rainfall index unchanged. Higher evaporative demand deepens the annual deficit.")
    month, spi = data["month"], data["spi"]
    for ax in (a, b):
        ax.axhline(0, color=SOFT, lw=1.)
        ax.set(xticks=np.arange(1, 13), xticklabels=list("JFMAMJJASOND"))
    a.bar(month, spi, color=np.where(spi < 0, RUST, OCEAN), width=.69)
    a.axhline(-1., color=SOFT, lw=1.2, ls=":")
    a.text(.04, .375, "Drought trigger", transform=a.transAxes, color=SOFT, fontsize=10)
    j = np.argmin(spi)
    a.annotate(f"August    {spi[j]:.2f}".replace("-", "−"), (month[j], spi[j]), xytext=(0, -18),
               textcoords="offset points", ha="center", fontsize=10.5, color=RUST, weight="bold")
    a.set(title="Both climates share one rainfall series", ylabel="Three-month precipitation index  (SPI)",
          xlabel="Ending month", xlim=(.3, 12.7), ylim=(-2.95, 1.23), yticks=[-2, -1, 0, 1])
    cool, warm = data["balance"], data["balance_warm"]
    b.fill_between(month, warm, cool, color="#dfac6a", alpha=.22, lw=0)
    for y, label, color, marker in [(cool, "Baseline", TEAL, "o"), (warm, "+4 °C", RUST, "s")]:
        b.plot(month, y, color=color, marker=marker, markersize=5.4, markeredgecolor=PAPER,
               markeredgewidth=.8, label=label)
        b.annotate(f"{y[-1]:.0f} mm".replace("-", "−"), (12, y[-1]), ha="left", color=color, va="center",
                   xytext=(6, 0), textcoords="offset points", weight="bold", fontsize=10.2)
    b.legend(loc="upper right")
    b.set(title="Rainfall minus reference evapotranspiration", xlabel="Month end", ylabel="Balance since January  (mm)",
          xlim=(.7, 14.75), ylim=(-610, 265), yticks=[-600, -400, -200, 0, 200])
    finish(fig, "drought", f"Synthetic year at 37° N  /  {data['rain'].sum():,.0f} mm of rain. Wind, relative humidity and sunlight stay fixed. FAO-56 estimates demand over short grass.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--cache", type=Path, default=ROOT / "data/cache")
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    folder = args.build.resolve() / "weather-data"
    folder.mkdir(parents=True, exist_ok=True)
    daily = folder / "melbourne.txt"
    source = args.cache.resolve() / "open-meteo-hourly/melbourne/hourly.json"
    subprocess.run([sys.executable, ROOT / "domains/climate/extremes/tests/hourly.py",
                    "--source", source, "--output", daily], check=True)
    subprocess.run([args.build.resolve() / "plot_weather", daily], cwd=folder, check=True)

    def table(name):
        return np.genfromtxt(folder / f"{name}.csv", delimiter=",", names=True)

    weather(table("melbourne"), table("extremes"), args.output)
    drought(table("balance"), args.output)
