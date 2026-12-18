"""Run the gallery's C++ experiments, then render their CSV output with Matplotlib."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.colors import LinearSegmentedColormap
from matplotlib.ticker import MultipleLocator
from matplotlib.lines import Line2D

ROOT = Path(__file__).resolve().parents[2]
PAPER, INK, SOFT = "#faf8f2", "#13283c", "#486072"
OCEAN, RUST, TEAL, PURPLE = "#2054a1", "#bb4627", "#007568", "#833c86"
plt.rcParams.update({
    "figure.facecolor": PAPER, "axes.facecolor": PAPER, "text.color": INK, "axes.labelcolor": INK,
    "axes.edgecolor": "#b5c2c5", "axes.spines.top": False, "axes.spines.right": False,
    "axes.titleweight": "bold", "xtick.color": SOFT, "ytick.color": SOFT,
    "font.size": 11, "axes.titlesize": 13, "axes.labelsize": 11, "lines.linewidth": 2.3,
    "legend.frameon": False, "legend.fontsize": 10, "axes.titlepad": 13, "axes.labelpad": 8,
})


def plate(index, area, title, subtitle, panels=2):
    fig, axes = plt.subplots(1, panels, figsize=(12, 6.6))
    fig.subplots_adjust(left=.085, right=.965, wspace=.29, bottom=.20, top=.695)
    fig.text(.064, .922, f"{index:02}    /    {area.upper()}", color=TEAL, weight="bold", fontsize=10)
    fig.text(.062, .839, title, fontfamily="DejaVu Serif", fontsize=23, weight="bold")
    fig.text(.064, .778, subtitle, fontsize=11.6, color=SOFT)
    fig.add_artist(Line2D([.064, .96], [.107, .107], color="#b9c8c9", lw=.8))
    for ax in axes:
        ax.set_axisbelow(True)
        ax.grid(axis="y", color="#dfe3de", lw=.8)
        ax.tick_params(direction="out", length=3)
    return (fig, *axes)


def finish(fig, name, note, out):
    fig.text(.064, .049, note, fontsize=9.5, color=SOFT)
    fig.savefig(out / f"matter-{name}.png", dpi=150)
    plt.close(fig)


def plots(data, out):
    def table(name):
        return np.genfromtxt(data / f"{name}.csv", delimiter=",", names=True)

    fig, a, b = plate(1, "Electronic structure   /   H₂", "What changes when the spins separate?",
                      "Two electrons in the same minimal basis · the lower unrestricted energy comes with a change in spin.")
    t = table("spin")
    r = t["distance"]
    instability = np.interp(0, -t["curvature"], r)
    for ax in (a, b):
        ax.axvspan(instability, r[-1], color="#edeade")
        ax.axvline(instability, color=SOFT, ls=":", lw=1.3)
        ax.set(xlim=(.5, 4), xlabel="H–H distance  (Å)")
    for key, label, color, ls in [("restricted", "Restricted HF", RUST, "-"),
                                  ("unrestricted", "Unrestricted HF", TEAL, "-"),
                                  ("exact", "Full CI", INK, "--")]:
        a.plot(r, t[key], label=label, color=color, ls=ls)
    a.set(title="Total electronic and nuclear energy", ylabel="Energy  (hartree)")
    a.legend(loc="upper left", frameon=True, facecolor=PAPER, edgecolor="none", framealpha=.94)
    b.plot(r, t["spin"], color=TEAL)
    b.set(title="Spin of the unrestricted state", ylabel=r"$\langle S^2\rangle$  (units of $\hbar^2$)", ylim=(-.05, 1.09))
    b.text(1.30, .10, f"Instability near {instability:.2f} Å", color=SOFT)
    b.text(2.42, .68, "Mixed spin", color=TEAL, weight="bold")
    finish(fig, "spin", "STO-3G  /  Full CI is exact only within this basis. The molecular singlet has zero spin squared at every separation.", out)

    fig, a, b = plate(2, "Electrochemistry   /   Kinetics", "One electrode, two measurements",
                      "Changing the rate of electron transfer separates the current peaks and changes the impedance.")
    scan, ac = table("scan"), table("impedance")
    for rate, color, label in [(1e-2, OCEAN, "10⁻²"), (1e-4, TEAL, "10⁻⁴"), (1e-5, RUST, "10⁻⁵")]:
        t = scan[scan["rate"] == rate]
        a.plot(t["potential"]*1000, t["current"], color=color, lw=1.9, label=label)
        z = ac[ac["rate"] == rate]
        b.plot(z["real"]*1000, -z["imaginary"]*1000, color=color, lw=2)
        b.scatter(z["real"][::25]*1000, -z["imaginary"][::25]*1000, color=color, s=19, zorder=4)
    a.axhline(0, lw=.7, color=SOFT)
    a.set(title="Cyclic scan at 0.1 V/s", xlabel="Potential relative to formal potential  (mV)",
          ylabel="Current density  (A/m²)", xlim=(-255, 255))
    b.set_ylim(-.4, 19.6)
    b.set(title="Small oscillations at equilibrium", xlabel="Real impedance  (mΩ m²)", ylabel="−Imaginary impedance  (mΩ m²)")
    b.legend(*a.get_legend_handles_labels(), loc="upper left", title="Rate  (m/s)", title_fontsize=10,
             facecolor=PAPER, frameon=True, edgecolor="none", framealpha=.95)
    finish(fig, "electrode", "298.15 K  /  The scan starts with oxidized solute only. Impedance uses equal concentrations and includes resistance and capacitance.", out)

    fig, a, b = plate(3, "Astrochemistry   /   CO (1–0)", "Cold gas against a warming sky",
                      "The cloud stays at 20 K. At higher redshift the brighter microwave background turns emission into absorption.")
    co = table("co")
    for n, color, label in [(3e5, OCEAN, "300,000"), (3e3, TEAL, "3,000"), (3e2, RUST, "300")]:
        t = co[co["density"] == n]
        a.plot(t["redshift"], t["excitation"], color=color, label=label)
        b.plot(t["redshift"], t["contrast"], color=color)
    a.plot(t["redshift"], t["Tbg"], "--", color=INK, lw=1.7, label="CMB")
    a.legend(loc="lower right", ncol=2, title="H₂ density  (cm⁻³)", title_fontsize=10)
    a.set(title="Excitation follows the radiation field", xlabel="Redshift", ylabel="Temperature  (K)", xlim=(0, 8), ylim=(0, 26))
    b.axhline(0, color=SOFT, lw=1)
    b.axvline(20/2.7255-1, color=SOFT, lw=1, ls=":")
    b.text(6.48, 2.7, "Zero at\nz ≈ 6.34", color=SOFT, fontsize=10.5)
    b.set(title="Brightness above the background", xlabel="Redshift", ylabel="Disk mean, source frame  (K)", xlim=(0, 8))
    finish(fig, "co", "LAMDA  /  Static sphere with a CO column of 10¹⁶ cm⁻² and a 2 km/s line width. Fixed gas temperature isolates the radiation effect.", out)

    fig, a, b = plate(4, "Radio interferometry   /   M87", "What the telescopes measured",
                      "Two views of the 11 April 2017 high band · amplitudes on all baselines and phases around one triangle.")
    t, tri = table("m87"), table("triangle")
    a.scatter(t["radius"], t["jy"], color=OCEAN, s=4, alpha=.22, linewidths=0)
    a.set(title="8,058 measured visibilities", xlabel="Projected baseline  (billions of wavelengths)",
          ylabel="Amplitude  (Jy)", xlim=(-.23, 8.7), ylim=(-.025, 1.32))
    a.text(2.2, 1.08, "Gaps reflect the\navailable baselines", fontsize=10.5, color=SOFT)
    b.errorbar(tri["time"], tri["degrees"], yerr=tri["sigma"], color=TEAL, alpha=.16, fmt="none", elinewidth=.6)
    b.scatter(tri["time"], tri["degrees"], s=7, color=TEAL, alpha=.56, linewidths=0)
    direction = np.rad2deg(np.angle(np.exp(1j*np.deg2rad(tri["degrees"])).mean()))
    b.axhline(direction, color=RUST, lw=1.3, ls="--")
    b.text(2.42, 101, f"Circular mean  {direction:.1f}°", color=RUST, weight="bold")
    b.set(title="ALMA → SMT → LMT → ALMA", xlabel="UTC  (hours)", ylabel="Closure phase  (degrees)", ylim=(0, 115))
    finish(fig, "m87", "Event Horizon Telescope Collaboration  /  229.0707 GHz. Each of the 395 triangles passes a seven-sigma cut on all three baselines.", out)

    fig, *axes = plate(5, "Radio interferometry   /   Synthetic field", "Separating sources from the telescope response",
                       "A noiseless experiment with 78 calibrated baselines and three point sources of 1.00, 0.48 and 0.22 Jy.", 3)
    field = table("clean")
    fig.subplots_adjust(wspace=.12, left=.06, right=.96, top=.695, bottom=.20)
    cmap = LinearSegmentedColormap.from_list("radio", ["#215bb0", "#0e223a", "#1a8889", "#ffe983", "#fffbea"])
    for ax, label, key in zip(axes, ["Point response", "Dirty image", "Restored model"], ["psf", "dirty", "restored"]):
        ax.grid(False)
        ax.imshow(field[key].reshape(61, 61), cmap=cmap, vmin=-.33, vmax=1, origin="lower",
                  interpolation="nearest", extent=[-30.5,30.5,-30.5,30.5])
        ax.set(title=label, xticks=[-20,0,20], yticks=[-20,0,20])
        ax.invert_xaxis()
        ax.tick_params(labelsize=9)
    axes[0].set_ylabel("North  (pixels)")
    axes[1].set_xlabel("East  (pixels)")
    finish(fig, "clean", "Common colour range from −0.33 to 1  /  Högbom CLEAN stops below 10⁻⁵ Jy per dirty beam. The Gaussian FWHM is 3.2 pixels.", out)

    fig, a, b = plate(6, "Cosmology   /   Distances", "Which part of the expansion can we measure?",
                      "Uncalibrated distances constrain the matter fraction. A gravitational-wave distance and host velocity constrain H₀.")
    t = table("distances")
    for key, label, color, ls in [("bao", "DESI DR2", OCEAN, "-"), ("candles", "Pantheon+", RUST, "-"),
                                  ("joint", "Together", INK, "-"), ("drift", "With drift", TEAL, "--")]:
        a.plot(t["matter"], t[key]-t[key].min(), color=color, label=label, ls=ls, lw=2)
    a.set(title="Flat ΛCDM with free calibrations", xlabel="Matter fraction  Ωₘ", ylabel="Δχ² from each minimum",
          xlim=(.25,.39), ylim=(0,10))
    a.xaxis.set_major_locator(MultipleLocator(.03))
    a.legend(loc="upper right", fontsize=9, facecolor=PAPER, frameon=True, edgecolor="none", framealpha=.92)
    p = table("siren")
    b.fill_between(p["h0"], p["density"], color=TEAL, alpha=.14)
    b.plot(p["h0"], p["density"], color=TEAL)
    mode=p["h0"][p["density"].argmax()]
    b.vlines(mode,0,p["density"].max(),color=SOFT,linestyles=":",lw=1.1)
    b.text(97,.029,f"Mode  {mode:.1f}",color=TEAL,weight="bold")
    b.set(title="Standard siren GW170817", xlabel="Hubble constant  (km/s/Mpc)", ylabel="Posterior density per km/s/Mpc",
          xlim=(30,150), ylim=(0,.039))
    finish(fig, "distances", "Left  /  Optional supernova magnitude drift.      Right  /  Low-spin samples, host flow 3,017 ± 166 km/s and a log-uniform prior.", out)


    fig, a, b = plate(7, "Cosmology   /   Neutral hydrogen", "A radio shadow before the first stars",
                      "Collisions couple the spin temperature to cold gas. As the gas thins, the microwave background takes over.")
    t = table("hydrogen")
    for key, label, color in [("cmb", "Microwave background", RUST), ("spin", "Hydrogen spin", TEAL),
                              ("gas", "Gas", OCEAN)]:
        a.plot(t["redshift"], t[key], label=label, color=color, ls="--" if key == "gas" else "-")
    a.legend(loc="upper right")
    a.set(title="Three temperatures", xlabel="Redshift  (later times to the right)", ylabel="Temperature  (K)", xlim=(300, 30))
    b.plot(t["frequency"], t["brightness"], color=TEAL)
    b.fill_between(t["frequency"], t["brightness"], color=TEAL, alpha=.10)
    trough = t[t["brightness"].argmin()]
    b.scatter(trough["frequency"],trough["brightness"],color=RUST,zorder=4)
    b.text(23., -40.4, f'{trough["brightness"]:.1f} mK at {trough["frequency"]:.1f} MHz', color=RUST, weight="bold")
    b.set(title="Modelled global 21 cm absorption", xlabel="Observed frequency  (MHz)",
          ylabel="Differential brightness  (mK)", xlim=(4,46.5), ylim=(-44,0))
    finish(fig, "hydrogen", "Planck 2018 parameters  /  No stars, extra heating or external ionizing sources. This is a model prediction.", out)

    fig, a, b = plate(8, "Molecular dynamics   /   Temperature exchange", "Which well does the particle occupy?",
                      "One simulated particle travels through five temperature slots. Reweighting combines samples from every slot.")
    walk, est = table("walk"), table("reweight")
    levels = [200,320,500,800,1250]
    slot = np.searchsorted(levels, walk["temperature"])
    a.plot(walk["sweep"], slot, lw=.9, color=SOFT, alpha=.7)
    for mask, label, color in [(walk["position"]<0, "Left well", OCEAN), (walk["position"]>=0, "Right well", RUST)]:
        a.scatter(walk["sweep"][mask],slot[mask],color=color,s=10,label=label,zorder=3)
    a.legend(ncol=2, loc="upper left")
    a.set(title="One walker after equilibration", xlabel="Exchange sweep", ylabel="Temperature slot  (K)", xlim=(-3,253),
          ylim=(-.35,4.91), yticks=range(5), yticklabels=levels)
    b.plot(est["temperature"],est["exact"],color=INK,label="Quadrature",lw=1.7)
    b.errorbar(est["temperature"],est["estimate"],est["se"],fmt="o",ms=4,color=TEAL,elinewidth=1.3,
               capsize=3,label="MBAR ± 1 SE")
    b.legend(loc="lower right")
    b.set(title="Equilibrium occupancy", xlabel="Temperature  (K)",ylabel="Probability of the right well", ylim=(.08,.48))
    finish(fig, "exchange", "Tilted double well  /  Ten synchronized blocks estimate sampling error. Temperature swaps preclude a physical timescale for these jumps.", out)

    fig, a, b = plate(9, "Vibrational spectra   /   Flexible H₂O", "One trajectory, two ways to see vibration",
                      "Small initial displacements excite all three modes. Velocity and charge current give different peak weights.")
    t = table("water")
    for ax, centre, half, label in [(a,2341,33,"Bending mode"),(b,3710,58,"Stretching modes")]:
        x = t["wavenumber_cm_inverse"]
        ax.plot(x, t["velocity_density"], color=OCEAN, label="Velocity")
        ax.plot(x, t["current_density"], color=RUST, label="Charge current", ls="--")
        ax.set(title=label, xlabel="Wavenumber  (cm⁻¹)", ylabel="Normalized power per cm⁻¹",
               xlim=(centre-half,centre+half), ylim=(0,.038 if ax == a else .11))
        ax.xaxis.set_major_locator(MultipleLocator(20))
    b.legend(loc="upper right", fontsize=9.5)
    finish(fig, "water", "Isolated flexible TIP3P  /  A force-field test. The model predicts the bend near 2,341 cm⁻¹. The measured gas-phase bend is near 1,595 cm⁻¹.", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="directory containing plot_* binaries")
    parser.add_argument("--output", type=Path, default=ROOT / "assets/gallery")
    parser.add_argument("--csv", type=Path, help="retain the numerical data in this directory")
    args = parser.parse_args()
    with TemporaryDirectory() as work:
        data = args.csv or Path(work)
        data.mkdir(parents=True, exist_ok=True)
        args.output.mkdir(parents=True, exist_ok=True)
        for name in ["energy", "gas", "radio", "distances", "hydrogen", "exchange"]:
            binary = (args.build / ("plot_"+name)).resolve()
            subprocess.run([binary, ROOT / "data/cache"], cwd=data, check=True)
        with (data / "water.csv").open("w") as water:
            subprocess.run([(args.build / "plot_water").resolve()], stdout=water, check=True)
        plots(data, args.output)
