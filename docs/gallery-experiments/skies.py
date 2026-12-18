"""Render the radio search, electron column and BAO derivative experiments."""
import argparse
from pathlib import Path
import subprocess

from matplotlib.colors import LinearSegmentedColormap

from render import ROOT, INK, PAPER, TEAL, OCEAN, RUST, plate, finish, np


def burst(channels, scores, out):
    fig, a, b = plate(31, "Radio astronomy   /   Fast radio bursts", "Reversing a radio pulse’s delay",
                      "A synthetic pulse reaches the top of the band first. Searching arrival time and dispersion together brings it back into focus.")
    ramp = LinearSegmentedColormap.from_list(
        "radio", ["#131d39", "#1b3562", "#136583", "#129994", "#87d4af", "#ffe38d", "#ffad53"])
    ramp.set_bad("#d2d4cf")
    f = np.unique(channels["ghz"])
    t = np.unique(channels["time"])
    data = channels["intensity"].reshape(len(f), len(t))
    a.grid(False)
    a.imshow(data, extent=(0, t[-1] + 1, f.min() - .005, f.max() + .005), cmap=ramp, vmin=-1.5, vmax=5.5,
             interpolation="nearest", aspect="auto")
    a.set(title="Received intensity by channel", ylabel="Radio frequency  (GHz)", xlabel="Time  (ms)",
          xticks=np.arange(0, 281, 40))
    a.text(.95, .89, "Higher frequencies\narrive earlier", color=PAPER, ha="right", va="top",
           weight="bold", transform=a.transAxes, bbox=dict(facecolor=INK, edgecolor="none", alpha=.80, pad=5))
    dm, times = np.unique(scores["dm"]), np.unique(scores["start"])
    signal = scores["snr"].reshape(len(dm), len(times))
    j, i = np.unravel_index(np.nanargmax(signal), signal.shape)
    b.grid(False)
    b.pcolormesh(times, dm, signal, cmap=ramp, shading="nearest", vmin=0, vmax=signal[j, i])
    b.contour(times, dm, signal, levels=signal[j, i] * np.array([.25, .5, .75]), colors=PAPER, linewidths=.8)
    b.scatter(times[i], dm[j], s=86, lw=1.2, facecolor="none", edgecolor=INK, zorder=5)
    b.text(.95, .91, f"Peak at {times[i]:.1f} ms\nDM = {dm[j]:.2f}", transform=b.transAxes, color=PAPER,
           weight="bold", ha="right", va="top", fontsize=10.8)
    b.text(.05, .07, f"Local S/N    {signal[j, i]:.1f}", color=PAPER, transform=b.transAxes, weight="bold")
    b.set(title="Signal-to-noise ratio after alignment", xlabel="Start time at 1.65 GHz  (ms)",
          ylabel="Dispersion measure  (pc cm⁻³)", xticks=np.arange(5, 66, 10), yticks=np.arange(55, 96, 10))
    finish(fig, "burst", "Injected DM 75 pc cm⁻³  /  Gray bands mark missing samples. White contours trace 25%, 50% and 75% of the peak score for an 8 ms pulse.", out)


def electrons(history, selection, out):
    fig, a, b = plate(32, "Cosmology   /   Free electrons", "Which radio bursts enter the sample?",
                      "Dispersion and scattering weight the same electrons differently. A search window also changes the distribution at fixed redshift.")
    z = history["z"]
    for key, label, color in [("dm", "Dispersion", TEAL), ("tau", "Optical depth", RUST)]:
        y = history[key] / history[key][-1]
        a.plot(z, y, label=label, color=color)
        x = np.interp(.5, y, z)
        a.plot([x, x], [0, .5], ls=":", color=color, lw=1.2)
        a.scatter(x, .5, color=color, edgecolor=PAPER, zorder=4)
        a.text(x, .06, f"{x:.1f}", color=color, ha="center", weight="bold",
               bbox=dict(facecolor=PAPER, pad=1.2, edgecolor="none"))
    a.set(xlabel="Source redshift", ylabel="Fraction of the value at redshift 12", xlim=(0, 12),
          ylim=(0, 1.05), title="How the column accumulates", yticks=np.arange(0, 1.01, .25))
    a.legend(loc="lower right")
    dm = selection["dm"]
    inside = selection["detected"] > 0
    pdf = selection["pdf"] * 1000
    b.fill_between(dm, 0, pdf, where=inside, color=TEAL, alpha=.22, lw=0)
    b.plot(dm, pdf, color=INK, label="All bursts")
    b.plot(dm[inside], selection["detected"][inside] * 1000, color=TEAL, label="Detected sample")
    for x in dm[inside][[0, -1]]:
        b.axvline(x, color=TEAL, lw=1.1, ls=":")
    b.text(.965, .64, f"{selection['completeness'][0]:.1%} retained", transform=b.transAxes, color=TEAL,
           weight="bold", ha="right", fontsize=11)
    b.set(title="A population at redshift 0.65", xlabel="Extragalactic dispersion  (pc cm⁻³)",
          ylabel="Probability density  (per 1,000 pc cm⁻³)", ylim=(0, 1.12 * np.max(selection["detected"]) * 1000),
          xlim=(100, 1400), xticks=np.arange(200, 1401, 200))
    b.legend(loc="upper right")
    finish(fig, "electron-column", "Illustrative model  /  Diffuse electron fraction 0.84. The shaded area is the probability of passing a cut from 500 to 850 pc cm⁻³.", out)


def distances(curves, locations, out):
    fig, a, b = plate(33, "Cosmology   /   DESI DR2", "How smooth is the distance curve?",
                      "Flat geometry predicts that the slope of transverse distance equals radial distance. Six measured redshifts constrain the difference.")
    extent = np.max(np.abs(curves["mean"]) + curves["sd"])
    lim = np.ceil(extent)
    for i, (ax, title, color) in enumerate(((a, "Squared exponential", OCEAN), (b, "Matérn 5/2", RUST))):
        d = curves[curves["kernel"] == i]
        z, mean, sigma = d["z"], d["mean"], d["sd"]
        ax.fill_between(z, mean - sigma, mean + sigma, color=color, alpha=.18, lw=0)
        ax.axhline(0, ls="--", color=INK, lw=1.25)
        ax.plot(z, mean, lw=2.15, color=color)
        at = np.argmin(np.abs(z - 1))
        ax.errorbar(1., mean[at], yerr=sigma[at], marker="o", color=color, mfc=PAPER,
                    mew=1.6, capsize=4, lw=1.7)
        ax.text(.05, .91, f"At z = 1     {mean[at]:.2f} ± {sigma[at]:.2f}".replace("-", "−"),
                color=color, weight="bold", ha="left", transform=ax.transAxes)
        ax.set(title=title, ylabel=r"Distance residual  $(D_M^\prime-D_H)/r_d$", xlabel="Redshift",
               ylim=(-lim * 1.1, lim * 1.35), xlim=(.4, 2.4), xticks=np.arange(.4, 2.41, .4))
        ax.plot(locations["z"], np.full(len(locations), -.995 * lim), marker="|", linestyle="none",
                markersize=9, markeredgewidth=2.2, color=INK)
    finish(fig, "expansion", "DESI DR2 anisotropic BAO  /  Ticks mark measured redshifts. Shading gives one posterior standard deviation with fixed prior scale and length.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--cache", type=Path, default=ROOT / "data/cache")
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    folder = args.build.resolve() / "skies-data"
    folder.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.build.resolve() / "plot_skies", args.cache.resolve() / "desi-dr2-bao"], cwd=folder, check=True)

    def table(name):
        return np.genfromtxt(folder / f"{name}.csv", delimiter=",", names=True)

    burst(table("channels"), table("scores"), args.output)
    electrons(table("columns"), table("selection"), args.output)
    distances(table("geometry"), table("locations"), args.output)
