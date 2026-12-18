"""Render simulated detector and collision studies and six optional public cases."""
import argparse
import csv
import io
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from matplotlib.colors import to_rgb, ListedColormap
from matplotlib.ticker import PercentFormatter
from matplotlib.patches import Patch
from render import ROOT, INK, SOFT, TEAL, RUST, OCEAN, PURPLE, PAPER, np, plate, finish


def contacts(t, out):
    fig, a, b = plate(73, "Quantum dynamics   /   Two contacts",
                      "What changes when a counter misses events?",
                      "An excitation enters an empty site at rate 1.2 and leaves an occupied site at rate 3.1. Each recorded event counts once.")
    cut = t[t["efficiency"] == 1.]
    for key, color, label in [("first_in", OCEAN, "Entry then exit"), ("first_out", RUST, "Exit then entry")]:
        a.plot(cut["delay"], cut[key], color=color, label=label)
    a.set(title="Order matters at short delays", xlabel="Delay  (time units)", xlim=(0, 1.25), ylim=(0, 2),
          ylabel="Connected correlation  (time⁻²)")
    a.legend(loc="upper right", title="Perfect counters", title_fontsize=10)
    for p, color in [(1., OCEAN), (.85, TEAL), (.5, RUST)]:
        cut = t[t["efficiency"] == p]
        b.semilogx(cut["duration"], cut["noise"], color=color, label=f"{p:.0%} recorded")
    b.set(title="Fluctuations in entries minus exits", xlabel="Counting interval  (time units)",
          xlim=(.01, 100), ylim=(-.02, 1.02), ylabel="Variance / mean total count")
    b.legend(loc="upper right")
    finish(fig, "contacts", "A perfect record gives the change in occupation, bounded by one. "
           "Independent missed detections leave a noise floor of one minus efficiency.", out)


def collision(t, flux, out):
    fig, a, b = plate(74, "Molecular dynamics   /   Avoided crossing",
                      "The two outgoing channels travel at different speeds",
                      "The incoming packet starts in channel 0. The potential couples the channels near the origin, splitting the outgoing wave.")
    x = np.unique(t["x"])
    time = np.unique(t["time"])
    dx = x[1] - x[0]
    dt = time[1] - time[0]
    upper, lower = [t[key].reshape(len(time), len(x)) for key in ("upper", "lower")]
    prob = upper+lower
    colors = ((upper[..., None]*np.array(to_rgb(RUST)) + lower[..., None]*np.array(to_rgb(OCEAN)))
              / np.maximum(1.e-30, prob[..., None]))
    opacity = np.sqrt(prob/prob.max())[..., None]
    picture = opacity*colors + (1-opacity)*np.array(to_rgb(PAPER))
    a.grid(False)
    a.imshow(picture, origin="lower", aspect="auto", interpolation="bilinear",
             extent=(x[0]-.5*dx, x[-1]+.5*dx, time[0]-.5*dt, time[-1]+.5*dt))
    a.axvline(0, ls=":", lw=1, color=SOFT)
    a.set(title="Nuclear probability density", xlabel="Position  (bohr)", xlim=(-26, 26), ylim=(0, 6700),
          ylabel="Time  (atomic units)")
    a.legend(handles=[Patch(color=RUST, label="Channel 0"), Patch(color=OCEAN, label="Channel 1")], loc="upper left")
    energy = flux["energy"]
    heights = flux["upper"] * np.sqrt((energy+.01)/(energy-.01))
    b.fill_between(energy*1000, heights, flux["upper"], color=RUST, alpha=.10)
    b.plot(energy*1000, heights, color=SOFT, ls="--", label="Squared height ratio")
    b.plot(energy*1000, flux["upper"], color=RUST, label="Transmitted flux fraction")
    b.set(title="Transmission into channel 0", xlabel="Total energy  (millihartree)",
          ylabel="Ratio to incident beam", xlim=(20.5, 31.5), ylim=(.14, .435))
    b.yaxis.set_major_formatter(PercentFormatter(1.))
    b.legend(loc="upper left")
    finish(fig, "packet-speed", "Tully model I   /   Color strength scales with the square root of density. "
           "Flux also accounts for the lower exit speed in channel 0.", out)


def landscape(fields, scene, out):
    from image_reference import measure, regions, masks
    folder = fields/"geography/landscape"
    values, ranks = measure(folder/"check_geography_image_persistence", scene)
    locations = regions(folder/"check_geography_region_witnesses", values)
    lower, upper, core, extent = max(v for (d, h, _), v in locations.items() if d == 4 and not h)
    certain, _ = masks(values, "free", .03, .55, .45)
    raster = np.zeros(values.shape, dtype=int)
    raster[np.isnan(values)] = 1
    raster[certain] = 2
    raster.ravel()[extent] = 3
    raster.ravel()[core] = 4
    fig, a, b = plate(75, "Satellite observations   /   Melbourne",
                      "How much of one connected patch is certain?",
                      "Let missing cells vary freely. Shift each measured NDVI by up to 0.03 and vary the threshold between 0.45 and 0.55.")
    fig.subplots_adjust(left=.046, right=.962, wspace=.30)
    a.grid(False)
    colors = ["#f0ede5", "#c4c9d4", "#aed0c8", "#edb47d", TEAL]
    a.imshow(raster, interpolation="nearest", cmap=ListedColormap(colors), extent=(0, 2.56, 0, 2.56), vmin=0, vmax=4)
    a.set(title="Largest confirmed core", xlabel="Distance east  (km)", ylabel="Distance north  (km)",
          xticks=[0, 1, 2], yticks=[0, 1, 2])
    x = np.arange(3, 17)/20
    for missing, radius, label, color in [("bg", 0, "Treat gaps as background", SOFT),
                                           ("free", 0, "Gaps free", OCEAN),
                                           ("free", .03, "Gaps free and ±0.03", TEAL)]:
        y = [ranks[4, missing, radius, t, t][0] for t in range(3, 17)]
        b.plot(x, y, color=color, label=label, marker="o", ms=4)
    b.set(title="Guaranteed patches at each threshold", xlabel="NDVI threshold",
          ylabel="Side-connected patches", xlim=(.137, .815), ylim=(0, 350))
    b.axvspan(.45, .55, facecolor=RUST, alpha=.10, zorder=0)
    b.legend(loc="upper right")
    finish(fig, "patch-core", f"Sentinel-2   /   Dark teal marks one core ({lower/10000:.1f} ha). "
           f"Orange adds its possible extent ({upper/10000:.2f} ha in total). Side adjacency, 20 m cells.", out)


def census(fields, directory, out):
    from validate_melbourne import products, region, aggregates, run
    if not all((directory/f"abs-{i}.xlsx").is_file() for i in range(2)):
        raise FileNotFoundError("prepare both ABS workbooks with validate_melbourne.py")
    groups = aggregates(region(products(directory)))
    binary = fields/"geography/disaggregation/check_geography_disaggregation"
    west = [(p, ch) for k, p, ch in groups if k == 2]
    y = np.concatenate([ch[:, 6] for _, ch in west])
    if len(y) != 1967 or y.sum() != 853001:
        raise ValueError("unexpected holdout")
    fig, a, b = plate(76, "Census geography   /   Melbourne West",
                      "The right totals can still give very wide intervals",
                      "Both models preserve the same 61 area totals. Test their predictions on 1,967 smaller areas withheld from training.")
    fraction = np.arange(1, len(y)+1)/len(y)
    for stage, label, color in [(1, "Coarse dispersion", PURPLE), (2, "Fine-scale pilot", TEAL)]:
        predicted, _, _, lo, hi = run(binary, groups, stage)["target"].T
        i = 0
        for p, ch in west:
            np.testing.assert_allclose(predicted[i:i+len(ch)].sum(), p[6], rtol=0., atol=1.e-6)
            i += len(ch)
        covered = np.mean((lo <= y) & (y <= hi))
        width = hi-lo
        a.step(np.sort(width), fraction, color=color, where="post", label=label)
        b.step(np.sort(np.abs(predicted-y)), fraction, where="post", color=color, label=f"{label}   {covered:.1%}")
    for ax, xmax in [(a, 10000), (b, 2000)]:
        ax.set_xscale("symlog", linthresh=10)
        ax.set(xlim=(0, xmax), ylim=(-.015, 1.029), ylabel="Share of areas at or below this value")
        ax.yaxis.set_major_formatter(PercentFormatter(1))
    a.set(title="Width of the nominal 90% interval", xlabel="Residents  (log scale above 10)")
    b.set(title="Error in the predicted mean", xlabel="Absolute error in residents  (log scale above 10)")
    a.legend(loc="upper left")
    b.legend(loc="lower right", title="Interval coverage", title_fontsize=10)
    finish(fig, "census-width", "Australian Bureau of Statistics, 2021 Census   /   The second model also "
           "uses 31 fine-scale splits outside the test region. Mean width falls from 1,099 to 208.", out)


def commuting(fields, book, out):
    from new_york import census as load, scenario
    counts, margin = load(book, False)
    data = " ".join(str(x) for x in np.r_[counts.ravel(), margin.ravel()])
    text = subprocess.check_output([fields/"economics/example_economics_commuting"], input=data, text=True)
    result = {row.split()[0]: np.array(row.split()[1:], float) for row in text.splitlines()}
    names = ["Bronx", "Brooklyn", "Manhattan", "Queens", "Staten Island"]
    fig, a, b = plate(77, "Urban economics   /   New York City",
                      "How would a commuting disruption affect rents?",
                      "Apply a 4% utility penalty to workers entering Manhattan from another borough. Vary residential mobility and housing supply.")
    fig.subplots_adjust(left=.16, right=.96, wspace=.25)
    loc = np.arange(5)[::-1]
    for offset, key, mobility, stock, color, label in [
            (.15, "fixed", 0., 1., SOFT, "Fixed homes"),
            (0., "mobile", 1.5, 1., RUST, "Mobile households"),
            (-.15, "housing", 1.5, 1.05, TEAL, "Mobile + housing")]:
        expected = scenario(counts, mobility, stock)
        for name in ("jobs", "rent"):
            np.testing.assert_allclose(result[key+"_"+name], expected[name], rtol=1.e-10)
        for ax, values in [(a, result[key+"_jobs"]/counts.sum(axis=0)), (b, result[key+"_rent"])]:
            ax.hlines(loc+offset, 0, (values-1)*100, color=color, lw=2)
            ax.scatter((values-1)*100, loc+offset, s=26, color=color, label=label, zorder=4)
    for ax in [a, b]:
        ax.grid(False)
        ax.axvline(0, lw=.9, color=SOFT)
        ax.set(yticks=loc, ylim=(-.52, 4.6), xlabel="Modeled change  (%)")
        ax.set_yticklabels(names if ax == a else [])
    a.set(title="Jobs by workplace", xlim=(-4, 4))
    b.set(title="Rent by residence", xlim=(-1.2, 2.25))
    b.legend(loc="lower right")
    finish(fig, "boroughs", "2016–2020 ACS flows within five boroughs   /   The third scenario "
           "raises Manhattan housing supply by 5% at fixed rent. Parameters are illustrative.", out)


def particles(fields, directory, out):
    import ace
    ace.fetch(directory, False)
    edges, *data = ace.pair(directory)
    ref = ace.reference(edges, data[2], data[3], data[5])
    binary = fields/"chemistry/example_chemistry_ace"
    single, train, test = ace.evaluate(binary.resolve(), edges, data, ref, 70, 1.e4)
    dates, valid, temp, ss, y, spectra = data
    xx = np.c_[train, temp, ss, y, spectra][train | test]
    stream = io.StringIO()
    print(len(edges)-1, *edges, file=stream)
    np.savetxt(stream, xx, fmt=["%d"]+["%.17g"]*(xx.shape[1]-1))
    text = subprocess.check_output([binary], input=stream.getvalue(), text=True)
    pred = np.loadtxt(io.StringIO(text), skiprows=1)
    np.testing.assert_allclose(pred[:, 2], ref[test, single], rtol=1.e-9, atol=1.e-9)
    fig, a, b = plate(78, "Aerosol chemistry   /   Southern Ocean",
                      "Which particle model predicts the later observations?",
                      "Fit water uptake through January 2017. Compare predictions of cloud condensation nuclei with 2,008 later measurements.")
    a.scatter(y[test], pred[:, 2], s=9, alpha=.25, color=TEAL, linewidths=0)
    bound = max(y[test].max(), pred[:, 2].max())*1.025
    a.plot([0, bound], [0, bound], lw=1.4, color=SOFT, ls="--")
    a.set(xlim=(0, bound), ylim=(0, bound), xlabel="Measured number  (cm⁻³)",
          ylabel="Predicted number  (cm⁻³)", title="One fitted class,  κ = 0.40")
    levels = np.unique(ss[test])
    loc = np.arange(len(levels))
    for j, color, label in [(1, SOFT, "Fixed κ = 0.60"), (2, TEAL, "One fitted class"), (3, RUST, "Two fitted classes")]:
        rmse = [np.sqrt(np.mean((pred[ss[test] == s, j] - y[test & (ss == s)])**2)) for s in levels]
        b.bar(loc + (j-2)*.245, rmse, width=.234, color=color, label=label)
    b.set(xticks=loc, xticklabels=[f"{s*100:.2f}" for s in levels], xlabel="Supersaturation  (%)",
          title="Prediction errors on later dates", ylabel="Root mean square error  (cm⁻³)")
    b.legend(loc="upper left")
    finish(fig, "aerosol", "ACE-SPACE   /   Two fitted classes raise pooled test error from 16.20 to 22.49 cm⁻³. "
           "The comparison excludes 12 extreme particle spectra.", out)


def streams(fields, directory, out):
    import stream_observations as usgs
    from scipy.special import ndtri
    fig, a, b = plate(79, "River observation   /   Connecticut",
                      "How often does the oxygen interval cover the reading?",
                      "Start each test day with one oxygen measurement. Supply recorded temperature, depth and light for the rest of the day.")
    n = 0
    nominal = np.arange(1, 100)/100
    b.plot([0, 1], [0, 1], color=SOFT, lw=1.1, ls="--")
    colors = [OCEAN, TEAL, PURPLE, RUST, "#8b6723"]
    for site in usgs.FILES:
        with usgs.archive(directory, site, False) as z:
            for member in sorted(name for name in z.namelist() if name.endswith("inputs.csv")):
                label = site+" 20"+member.split(".")[1]
                with io.TextIOWrapper(z.open(member), encoding="utf-8-sig") as data:
                    train, test = usgs.days(csv.DictReader(data))
                rows = [str(group)+" "+" ".join(map(str, day.ravel()))
                        for group, records in enumerate([train, test]) for day in records]
                text = subprocess.check_output([fields/"hydrology/example_hydrology_connecticut"],
                                               input="\n".join(rows)+"\n", text=True)
                grid = np.loadtxt(text.splitlines()[:61])
                k, p, r, _ = grid[np.argmin(grid[:, 3])]
                design, covariance, _ = usgs.joint(test, k, .7)
                model = design @ [1, p, r]
                sd = np.sqrt(np.diagonal(covariance, axis1=1, axis2=2))
                error = np.abs(model - test[:, 1:, 0])
                curve = np.mean(error[:, :, None] <= sd[:, :, None]*ndtri((1+nominal)/2), axis=(0, 1))
                np.testing.assert_allclose(curve[89], float(text.splitlines()[61].split()[-1]), atol=1.e-12)
                b.plot(nominal, curve, lw=1.8, color=colors[n], label=label)
                b.scatter(.9, curve[89], color=colors[n], s=22)
                if n == 0:
                    j = np.argsort(np.mean(error**2, axis=1))[len(test)//2]
                    t = np.arange(1, 96)*.25
                    w = ndtri(.95)*sd[j]
                    a.fill_between(t, model[j]-w, model[j]+w, alpha=.21, color=OCEAN, lw=0, label="Nominal 90% interval")
                    a.plot(t, model[j], color=OCEAN, label="Prediction")
                    a.plot(np.arange(96)*.25, test[j, :, 0], color=RUST, label="Measurement", lw=1.8)
                    a.set(title=label+"   /   Median error day", xlabel="Hours after opening", xticks=[0, 6, 12, 18, 24],
                          ylabel="Dissolved oxygen  (mg/L)", xlim=(0, 24))
                n += 1
    if n != 5:
        raise ValueError("unexpected USGS archive selection")
    a.legend(loc="best", facecolor=PAPER, frameon=True, edgecolor="none")
    b.set(title="Point coverage on 243 held-out days", xlabel="Nominal coverage", ylabel="Observed coverage",
          xlim=(0, 1), ylim=(0, 1))
    b.xaxis.set_major_formatter(PercentFormatter(1))
    b.yaxis.set_major_formatter(PercentFormatter(1))
    b.legend(loc="upper left")
    finish(fig, "stream-coverage", "USGS   /   Dots mark coverage at the 90% target. The test holds out later dates "
           "in each year. The bands condition on the fitted rates and measured inputs.", out)


def galaxy(program, fields, directory, out):
    import validate_sdss as sdss
    if not (directory/"spec-0015.fits").exists():
        raise FileNotFoundError("prepare SDSS spectra with validate_sdss.py")
    hdus = sdss.read_product(directory, "0015")
    bins = sdss.pixels(sdss.fits.named(hdus, "COADD"))
    stream = io.StringIO()
    np.savetxt(stream, bins, fmt="%.17g %.17g %.17g %.17g %.17g %d")
    text = subprocess.check_output([program, "--sdss"], input=stream.getvalue(), text=True)
    z, width = map(float, text.splitlines()[0].split())
    continuum, lines = np.loadtxt(io.StringIO(text), skiprows=1).T
    ref = sdss.run(fields/"astronomy/emission_lines/check_astronomy_emission_lines", bins)
    np.testing.assert_allclose([z, width], ref["peak"][0, :2], rtol=2.e-10)
    catalog = sdss.fits.named(hdus, "SPECOBJ").values("Z")[0]
    velocity = sdss.C*(np.log1p(z) - np.log1p(catalog))
    fig, a, b = plate(80, "Galaxy spectroscopy   /   SDSS 0266–51602–0015",
                      "A single redshift from multiple emission lines",
                      f"Fit 2,125 detector pixels before opening the catalog. The best joint fit gives z = {z:.7f} and a velocity dispersion of {width/1000:.1f} km/s.")
    x = bins[:, :2].mean(axis=1)
    y = np.where(bins[:, 5] == 0, bins[:, 2], np.nan)
    for ax, title, limits, cap, marks in [(a, "Oxygen doublet", (526.5, 535.), 203, (1, 2)),
                                          (b, "Hydrogen and nitrogen", (695, 703), 565, (4, 3, 5))]:
        near = (x > limits[0]-1) & (x < limits[1]+1)
        ax.step(x[near], y[near], where="mid", color=SOFT, lw=1.1, label="Observed")
        ax.plot(x[near], continuum[near]+lines[near], color=RUST, lw=1.7, label="Fit")
        ax.plot(x[near], continuum[near], color=TEAL, ls="--", lw=1.3, label="Continuum")
        for j in marks:
            pos = sdss.REST[j]*(1+z)
            name = "Hα" if j == 3 else "[N II]" if j > 3 else "[O III]"
            top = np.nanmax(y[np.abs(x-pos)<.6])
            ax.text(pos, top+.055*cap, name, ha="center", va="bottom", fontsize=10, color=INK)
        ax.set(title=title, xlabel="Observed wavelength  (nm)", ylabel="Flux density per nm",
               xlim=limits, ylim=(0, cap))
    b.legend(loc="upper left")
    finish(fig, "redshift", f"Sloan Digital Sky Survey DR17   /   Density in 10⁻¹⁷ erg cm⁻² s⁻¹ nm⁻¹. "
           f"The fitted shift differs from the catalog by {velocity:.2f} km/s in log wavelength.", out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="directory containing plot_boundaries")
    parser.add_argument("--fields", type=Path, help="build tree from check-field-methods.mjs")
    parser.add_argument("--scene", type=Path, help="Melbourne scene CSV")
    parser.add_argument("--abs", type=Path, help="directory containing ABS workbooks")
    parser.add_argument("--nyc", type=Path, help="ACS commuting workbook")
    parser.add_argument("--ace", type=Path, help="directory with ACE-SPACE inputs")
    parser.add_argument("--usgs", type=Path, help="directory with USGS stream archives")
    parser.add_argument("--sdss", type=Path, help="directory with SDSS DR17 spectra")
    parser.add_argument("--output", type=Path, default=ROOT/"assets/gallery")
    args = parser.parse_args()
    if not args.fields and any([args.scene, args.abs, args.nyc, args.ace, args.usgs, args.sdss]):
        parser.error("the public cases require --fields")
    for module in ["geography/landscape/tests", "geography/disaggregation/tests", "economics/commuting/examples",
                   "chemistry/aerosol/tests", "hydrology/tests", "astronomy/emission_lines/tests"]:
        sys.path.insert(0, str(ROOT/"domains"/module))
    program = args.build.resolve()/"plot_boundaries"
    out = args.output
    out.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.build) as tmp:
        subprocess.run([program], check=True, cwd=tmp)

        def read(name):
            return np.genfromtxt(Path(tmp)/(name+".csv"), delimiter=",", names=True)

        contacts(read("contacts"), out)
        collision(read("packets"), read("branching"), out)
    if args.scene:
        landscape(args.fields, args.scene, out)
    if args.abs:
        census(args.fields, args.abs, out)
    if args.nyc:
        commuting(args.fields, args.nyc, out)
    if args.ace:
        particles(args.fields, args.ace, out)
    if args.usgs:
        streams(args.fields, args.usgs, out)
    if args.sdss:
        galaxy(program, args.fields, args.sdss, out)


if __name__ == "__main__":
    main()
