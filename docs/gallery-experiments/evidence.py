"""Finite-size tests, correlated observations and model checks, plates 89–94."""
import argparse
from importlib.util import module_from_spec, spec_from_file_location
import io
from pathlib import Path
import subprocess
import zipfile

from render import ROOT, INK, SOFT, OCEAN, RUST, TEAL, PURPLE, PAPER, plate, finish, np
from matplotlib.ticker import ScalarFormatter, NullLocator, PercentFormatter


def reader(path):
    """Load a local checked reader. No downloaded code enters sys.path."""
    spec = spec_from_file_location(Path(path).stem, ROOT / path)
    module = module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def roots(fields, out):
    stream = subprocess.check_output([fields / "klimax/example_klimax_zeros"], text=True)

    def table(tag):
        return np.loadtxt([s.split(" ", 1)[1] for s in stream.splitlines() if s.startswith(tag+" ")])

    torus = table("field")
    chain = table("chain")
    crossing = table("cross")
    critical = np.arcsinh(1.)/2
    edge = np.arcsin(np.exp(-2.))
    theta = np.arccos(np.sqrt(1.-np.exp(-4.))*np.cos(np.pi/(2*chain[:, 0])))
    np.testing.assert_allclose(chain[:, 1], theta, atol=1e-12)
    if not np.all(np.diff(abs(crossing[:, 1]-critical)) < 0):
        raise ValueError("Unexpected crossing sequence")
    fig, a, b = plate(89, "Statistical physics   /   Ising models",
                      "How close does the first zero get to the real axis?",
                      "The imaginary field of the first partition zero falls in both systems. The one-dimensional ring retains a gap in the large-size limit.")
    a.axhline(edge, color=RUST, ls=":", lw=1.4)
    a.plot(chain[:, 0], chain[:, 1], "s-", color=RUST, label="Ring, β = 1")
    a.plot(torus[:, 0]**2, torus[:, 1], "o-", color=TEAL, label="Square torus, β = βc")
    a.set(xlabel="Number of spins", ylabel="Imaginary field  θ₁", ylim=(0, .46), xlim=(2, 66),
          title="Distance of the closest field zero")
    a.text(63, .107, f"Ring limit  {edge:.4f}", ha="right", color=RUST)
    a.legend()
    b.axhline(critical, color=TEAL, lw=1.5, ls="--")
    b.plot(crossing[:, 0], crossing[:, 1], "o-", color=OCEAN)
    b.text(2.97, critical+.001, f"Critical β  {critical:.5f}", color=TEAL)
    b.set(xlabel="Lengths of the two square tori", ylabel="Inverse temperature  β",
          title="Where the ratios θ₂ / θ₁ agree", xlim=(2.8, 7.2), ylim=(.405, .445),
          xticks=crossing[:, 0], xticklabels=[f"{int(i)-1} and {int(i)}" for i in crossing[:, 0]])
    finish(fig, "partition-edge", "Exact finite histograms   /   Unit coupling. Crossings use adjacent square sizes. "
           "A finite root is evidence to compare across sizes.", out)


def blocking(fields, out):
    binary = fields / "klimax/check_klimax_zeros_sampling"
    data = np.loadtxt(io.StringIO(subprocess.check_output([binary, "--sample"], text=True)))
    fit = data[:, -7:].reshape(256, 2, 7)
    np.testing.assert_array_equal(fit[:, 0, :2], fit[:, 1, :2])
    target = np.array([.5*np.log(.2/.5), np.arccos(-.3/(2*np.sqrt(.2*.5)))])
    errors = fit[:, 0, :2]-target
    fig, a, b = plate(90, "Criticality   /   Correlated records",
                      "Shuffling keeps the root and changes its uncertainty",
                      "Each of 256 simulated records has 16,384 observations. Shuffling leaves all three state counts intact while breaking runs in time.")
    a.axhline(0, color=SOFT, lw=1, ls=":")
    a.axvline(0, color=SOFT, lw=1, ls=":")
    a.scatter(*errors.T, s=13, color=INK, alpha=.45, linewidths=0)
    theta = np.linspace(0, 2*np.pi, 161)
    for k, label, color in [(0, "In time order", TEAL), (1, "Shuffled", RUST)]:
        u, v, w = np.mean(fit[:, k, 4:], axis=0)
        root = np.linalg.cholesky([[u, v], [v, w]])
        a.plot(*(root @ np.array([np.cos(theta), np.sin(theta)])), color=color, label=label)
        x = np.sort(fit[:, k, 4])
        b.step(x*1e3, np.arange(1, len(x)+1)/len(x), where="post", color=color, label=label)
    a.set(xlabel="Real part, error", ylabel="Imaginary part, error", title="Root errors and one-sigma ellipses",
          xlim=(-.145, .145), ylim=(-.135, .135))
    b.axvline(1.60144, color=SOFT, lw=1.5, ls=":", label="Linear approximation")
    b.set(xlabel="Estimated variance of the real part  (× 10⁻³)", ylabel="Fraction of records",
          title="Deleting one block at a time", xlim=(-.05, 2.85), ylim=(0, 1.03))
    b.yaxis.set_major_formatter(PercentFormatter(1))
    b.legend(loc="upper left", bbox_to_anchor=(.12, .99))
    finish(fig, "block-variance", "Three-state simulation   /   The ellipses use average jackknife covariances from "
           "64 blocks. Random mixing cuts estimated variance about fifteenfold.", out)


def diamond(fields, folder, fetch, out):
    nv = reader("foundations/physis/quantum/examples/noise_reference.py")
    rows = nv.measurements(folder, fetch)
    buf = io.StringIO()
    np.savetxt(buf, rows, fmt=["%d"]+["%.17g"]*3)
    raw = subprocess.check_output([fields/"physis/quantum/example_physis_noise", "--nv"],
                                  input=buf.getvalue(), text=True)
    tables = {}
    for line in raw.splitlines():
        tag, name, *values = line.split()
        if tag == "prediction":
            tables.setdefault(name, []).append(list(map(float, values[:3])))
    curves = {name: np.array(t)[:, 2] for name, t in tables.items()}
    n, delay, y, sd = rows.T
    for name, error in [("floor", .367415), ("bands", .081302)]:
        np.testing.assert_allclose(np.array(tables[name])[:, :2], rows[:, :2], rtol=1e-14)
        np.testing.assert_allclose(np.abs(curves[name]-y)[n >= 40].mean(), error, atol=1e-6)
    fig, a, b = plate(91, "Quantum dynamics   /   A single spin in diamond",
                      "Can shorter pulse sequences predict a longer one?",
                      "Five pulse counts up to 32 were used to estimate magnetic noise. At 48 pulses, two separated delay windows test the same model.")
    fig.subplots_adjust(left=.09, right=.964, wspace=.12)
    for ax, choose, label in [(a, delay < 2, "Third harmonic"), (b, delay > 2, "Fifth harmonic")]:
        keep = (n == 48) & choose
        t = delay[keep]
        ax.errorbar(t, y[keep], yerr=sd[keep], color=INK, ls="none", fmt=".", ms=6,
                    elinewidth=.8, capsize=1.5, label="Measurement", zorder=4)
        for name, color, title in [("floor", RUST, "White floor"), ("bands", TEAL, "Floor plus eight bands")]:
            ax.plot(t, curves[name][keep], color=color, label=title)
        ax.set(xlabel="Initial pulse delay  (µs)", title=label, ylim=(-.37, 1.2), xlim=(min(t)-.009, max(t)+.009))
    a.set_ylabel("Spin coherence")
    a.legend(loc="lower left", ncol=1, fontsize=9)
    b.set_yticklabels([])
    finish(fig, "diamond-delay", "Martina et al.   /   Error bars show reported uncertainties. Across 100 withheld "
           "readings at 40 and 48 pulses, mean absolute error falls from 0.367 to 0.081.", out)


def benzene(fields, wheel, fetch, out):
    sol = reader("domains/molecular-science/reweighting/examples/solvation.py")
    sol.prepare(wheel, fetch)
    fig, a, b = plate(92, "Molecular simulation   /   Benzene hydration",
                      "Two estimates agree and both miss the experiment",
                      "Removing charge and then the other interactions gives contributions of opposite sign. Hydration reverses their sum.")
    fig.subplots_adjust(left=.087, right=.955, wspace=.39, bottom=.215)
    totals = np.zeros(2)
    variance = np.zeros(2)
    with zipfile.ZipFile(wheel) as z:
        for i, (leg, label, color) in enumerate([("Coulomb", "Charge", OCEAN), ("VDW", "Van der Waals", RUST)]):
            args = sol.data(z, leg, 4010)
            grid = args[0]
            rows = sol.solve(fields/"molecular_science/example_molecular_science_solvation", *args)
            curve = sol.RT * rows[0]
            totals -= [curve[-1], sol.RT*rows[4][0]]
            width50 = rows[5+sol.WIDTHS.index(50)]
            np.testing.assert_equal(width50[0], 50)
            variance += (width50[1:3]*sol.RT)**2
            a.plot(grid, curve, "o-", ms=5, color=color, label=label)
    np.testing.assert_allclose(totals, [-.12579, -.13964], atol=1e-5)
    a.axhline(0, color=SOFT, ls=":", lw=1.25)
    a.set(title="Removing interactions, step by step", xlabel="Decoupling parameter  λ",
          ylabel="Free energy from start of step  (kJ/mol)", xlim=(-.025, 1.025))
    a.legend(loc="upper left")
    b.axvline(0, color=SOFT, lw=1.25, ls=":")
    for j, (x, sd, color) in enumerate(zip(np.r_[totals, -.9*4.184], np.r_[np.sqrt(variance), .2*4.184],
                                           (TEAL, PURPLE, INK))):
        b.errorbar(x, 2-j, xerr=sd, fmt="o", color=color, capsize=5, ms=7)
        b.text(x, 2-j+.22, f"{x:.2f} ± {sd:.2f}", ha="center", color=color, size=10)
    b.set(title="Hydration in water", xlabel="Free energy  (kJ/mol)", xlim=(-5.1, .83), ylim=(-.55, 2.6),
          yticks=[2, 1, 0], yticklabels=["MBAR", "Integration", "Experiment"])
    finish(fig, "hydration", "Kenney, alchemtest   /   Both methods use 75,600 frames. "
           "Bars show sampling errors at width 50 or the reported experimental uncertainty.", out)


def nitrate(fields, folder, fetch, out):
    isotope = reader("domains/chemistry/isotopes/examples/reference.py")
    series, fit = isotope.paired(fields/"chemistry/example_chemistry_isotopes", folder, fetch)
    fig, a, b = plate(93, "Atmospheric chemistry   /   Aerosol nitrate",
                      "How closely do the isotope measurements agree?",
                      "Each point pairs measurements on one sample. Fits allow for error in both instruments. Dotted lines show agreement.")
    for ax, key, symbol, color, limits in [(a, "d15N", "δ¹⁵N", OCEAN, (-5.2, 5.3)),
                                           (b, "d18O", "δ¹⁸O", TEAL, (51, 77))]:
        x, y, sx, sy = series[key].T
        count, _, intercept, slope, *_, error = fit[key]
        np.testing.assert_equal(count, 23)
        ax.plot(limits, limits, color=SOFT, lw=1.35, ls=":")
        t = np.array([x.min(), x.max()])
        ax.errorbar(x, y, xerr=sx, yerr=sy, ls="none", fmt="o", color=color, ms=4,
                    elinewidth=.85, alpha=.81)
        ax.plot(t, intercept+slope*t, color=RUST, lw=1.9)
        ax.set(xlim=limits, ylim=limits, xlabel="Denitrifier IRMS  (‰)", ylabel="Orbitrap  (‰)",
               title=symbol+f"   /   Reduced χ² of fit  {error:.2f}", aspect="equal")
    finish(fig, "nitrate", "Walters  /  23 pairs per isotope, one reported standard deviation on each axis. "
           "For oxygen, the Orbitrap reading averages 3.23‰ lower.", out)


def background(fields, folder, fetch, out):
    lvk = reader("domains/astronomy/stochastic_gw/examples/lvk.py")
    *files, released = lvk.inputs(folder, fetch)
    f, c, sigma = lvk.tables(files)
    exe = fields/"astronomy/stochastic_gw/example_astronomy_stochastic_lvk"
    result = lvk.run(exe, f, c, sigma, released)
    lvk.statistics(f, c, sigma, result["stat"])
    model = np.array(result["slope"], float)
    np.testing.assert_array_equal(released[:, 0], model[:, 0])
    relative = (model[:, 1]/released[:, 1]-1.)
    np.testing.assert_allclose(max(abs(relative)), .10699802, atol=1e-6)
    fig, a, b = plate(94, "Gravitational waves   /   O1 through O4a",
                      "How much does the assumed spectrum matter?",
                      "The slope sets how the background energy density varies with frequency. Each bound uses the same reference frequency of 25 Hz.")
    a.semilogy(released[:, 0], released[:, 1]*1.e9, "o", ms=5, color=INK, label="LVK release")
    a.semilogy(model[:, 0], model[:, 1]*1.e9, color=TEAL, label="Shared mask, one gain")
    a.set(xlabel="Spectral slope  α", ylabel="Upper limit on Ω at 25 Hz  (× 10⁻⁹)",
          title="95% upper limits", ylim=(.115, 6.2), xlim=(-1.55, 4.2))
    a.yaxis.set_major_formatter(ScalarFormatter())
    a.set_yticks([.15, .25, .5, 1, 2, 4])
    a.yaxis.set_minor_locator(NullLocator())
    a.legend(loc="lower left")
    b.axhline(0, color=SOFT, ls=":", lw=1.25)
    b.vlines(model[:, 0], 0, relative, color=RUST, lw=1.2)
    b.scatter(model[:, 0], relative, s=22, color=RUST)
    b.set(xlabel="Spectral slope  α", ylabel="Difference relative to release",
          title="Simplified calculation minus release", xlim=(-1.55, 4.2))
    b.set_yticks(np.arange(-8, 11, 2)/100.)
    b.yaxis.set_major_formatter(PercentFormatter(1, decimals=0))
    finish(fig, "gw-slope", "LIGO, Virgo and KAGRA, G2502630-v1   /   Our calculation uses a log-uniform amplitude prior. "
           "The absolute relative difference reaches 10.7% across 27 slopes.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fields", type=Path, help="Build tree of check-field-methods.mjs")
    parser.add_argument("--diamond", type=Path)
    parser.add_argument("--solvation", type=Path, help="Path to alchemtest-1.0.0 wheel, read as ZIP")
    parser.add_argument("--nitrate", type=Path)
    parser.add_argument("--lvk", type=Path)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    roots(args.fields, args.output)
    blocking(args.fields, args.output)
    for fn, path in [(diamond, args.diamond), (benzene, args.solvation),
                     (nitrate, args.nitrate), (background, args.lvk)]:
        if path is not None:
            fn(args.fields, path, args.fetch, args.output)


if __name__ == "__main__":
    main()
