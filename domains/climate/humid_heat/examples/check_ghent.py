"""Replay Hellebosch et al.'s Ghent observations and independently check C++.

Source: Hellebosch, Top, Takacs, De Ridder and Caluwaerts,
doi:10.5281/zenodo.13785282 (CC BY 4.0). Selection, derived quantities,
permutation experiments and limitations are documented in ../ghent.md.
"""

import argparse
import csv
from datetime import datetime, timedelta
from hashlib import sha256
from io import StringIO
from itertools import permutations
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import linear_sum_assignment, newton


SHA256 = {
    "Campbell1_device_intercomparison.csv": "49f7a913993456ce3a8d4157af5655db2b395126c9935532623d8bdd78361840",
    "Campbell2_device_intercomparison.csv": "7794fd12f87b4a5465014a3c756afd39b10f255d8e20fd7deae9254ad7d005ff",
    "VLINDER_device_intercomparison.csv": "58ede94de95939da9f30483cc3acecbd3deafbaee15e422f056f3669a8dd3f76",
    "Campbell1_measurement_campaign.csv": "6249c9b8f525304d3a367c571d126e468e6cd97974bbc049d518508ec0e01573",
    "Campbell2_measurement_campaign.csv": "bd3a24979059cb432089f6308121b871fbd1f9dd609046d46f49df610d4baeab",
    "VLINDER_measurement_campaign.csv": "b191aa3bc64a2f1245105ade07772e93a6d59663b11a739ab05450ad6806564c",
}
PERIODS = ("device_intercomparison", "measurement_campaign")
ORIGINS = ("2023-05-27", "2023-06-09")
CUTS = ((17, 0), (18, 0), (18.5, 0), (19, 0), (19.5, 0), (18, 29))
SLOTS = np.arange(40, 76)   # 10:00 to 18:45 CEST, 36 labels per day


def check(ok, message):
    if not ok:
        raise ValueError(message)


def read(cache, name, start, days):
    path = cache / name
    if path.is_file():
        content = path.read_bytes()
    else:
        url = f"https://zenodo.org/api/records/13785282/files/{name}/content"
        content = subprocess.check_output(["curl", "-fsSL", "--proto", "=https",
                                           "--max-time", "120", "--retry", "3", url])
    check(sha256(content).hexdigest() == SHA256[name], f"digest mismatch for {name}")
    if not path.exists():
        path.write_bytes(content)
    rows = list(csv.DictReader(StringIO(content.decode("utf-8-sig"))))
    check(len(rows) == days * 96, f"length mismatch for {name}")
    for i, row in enumerate(rows):
        stamp = datetime.fromisoformat(row["datetime"])
        check(stamp.isoformat() == (start + timedelta(minutes=i * 15)).isoformat(),
              f"missing or unexpected local time in {name}")
    return rows


def data(cache):
    cache.mkdir(exist_ok=True, parents=True)
    campaigns = {}
    for period, (name, date) in enumerate(zip(PERIODS, ORIGINS)):
        days = 6 + period
        start = datetime.fromisoformat(date + "T00:00:00+02:00")
        pressure, *sites = [read(cache, f"{site}_{name}.csv", start, days)
                            for site in ("VLINDER", "Campbell1", "Campbell2")]
        field = [[float(p["P"] or "nan"),
                  *(float(site[key] or "nan") for site in (one, two)
                    for key in ("Tap", "RH", "Tg", "Taa", "SWR"))]
                 for p, one, two in zip(pressure, *sites)]
        panel = np.array(field).reshape(days, 96, 11)[:, SLOTS]
        check(np.isfinite(np.delete(panel, 9, axis=2)).all(), "incomplete primary series")
        check(np.sum(~np.isfinite(panel[:, :, 9])) == period * 2, "active shield gaps changed")
        campaigns[period] = panel
    return campaigns


def payload(campaigns):
    stream = StringIO()
    for period, panel in campaigns.items():
        for day, block in enumerate(panel):
            for time, values in zip(SLOTS, block):
                print(period, day, time, *np.nan_to_num(values, nan=-999.), file=stream)
    return stream.getvalue()


def parse(text):
    rows = {}
    lengths = {"station": 2, "contrast": 1, "frequency": 2, "pair": 3, "blocks": 3, "clock": 3}
    for line in text.splitlines():
        label, *values = line.split()
        n = lengths[label]
        key = (label, *map(int, values[:n]))
        numbers = np.asarray(values[n:], float)
        if label in {"station", "contrast"}:
            rows.setdefault(key, []).append(numbers)
        else:
            check(key not in rows, "duplicate summary row")
            rows[key] = numbers
    for key in rows:
        if key[0] in {"station", "contrast"}:
            width = 12 if key[0] == "station" else 5
            rows[key] = np.array(rows[key]).reshape(6+key[1], len(SLOTS), width)
    return rows


def sat(t):
    # ASHRAE liquid saturation equation, direct powers instead of Horner form.
    k = t + 273.15
    return np.exp(-5800.2206/k + 1.3914993 - .048640239*k + 4.1764768e-5*k**2
                  - 1.4452093e-8*k**3 + 6.5459673*np.log(k))


def wet(t, e, p):
    # Solve the total enthalpy balance with vectorized secants.
    r = .621945 * e / (p-e)
    initial = 1.006*t + r*(2501 + 1.86*t)

    def balance(w):
        s = sat(w)
        q = .621945 * s / (p-s)
        return 1.006*w + q*(2501 + 1.86*w) - (initial + 4.186*w*(q-r))

    w = newton(balance, np.broadcast_to(t-5., initial.shape), tol=2e-10)
    check(np.max(np.abs(balance(w))) < 1e-9, "enthalpy closure")
    return w


def check_station(panel, site, period, rows):
    p = panel[:, :, 0]
    t, h, g, active, sw = np.moveaxis(panel[:, :, 5*site-4:5*site+1], 2, 0)
    e = sat(t)*h/100
    w = wet(t, e, p)
    endpoints = [wet(t+b*.4, sat(t+b*.4)*(h+b*4)/100, p+b*100) for b in (-1, 1)]
    valid = np.isfinite(active)
    fixed_e = np.full_like(t, np.nan)
    fixed_h = np.full_like(t, np.nan)
    fixed_e[valid] = wet(active[valid], e[valid], p[valid])
    fixed_h[valid] = wet(active[valid], sat(active[valid])*h[valid]/100, p[valid])
    expected = np.stack([t, h, g, w, e, *endpoints, active, fixed_e, fixed_h, sw, p], axis=-1)
    np.testing.assert_allclose(rows["station", period, site], expected, atol=2e-10, rtol=0)
    return expected


def check_contrast(sites, period, rows):
    one, two = sites.values()
    total = two[:, :, 3] - one[:, :, 3]
    components = [total]
    for coordinate in (1, 4):
        dt = np.zeros_like(total)
        for ref in [one, two]:
            counter = []
            for st in [one, two]:
                dry = st[:, :, 0]
                e = ref[:, :, 4] if coordinate == 4 else ref[:, :, 1]*sat(dry)/100
                counter.append(wet(dry, e, st[:, :, 11]))
            dt += (counter[1] - counter[0]) / 2
        components.extend([dt, total-dt])
    np.testing.assert_allclose(rows["contrast", period], np.stack(components, axis=-1),
                               atol=2e-10, rtol=0)


def pair_stats(matrix):
    n = len(matrix)
    lo = matrix[linear_sum_assignment(matrix)].sum()
    hi = matrix[linear_sum_assignment(matrix, maximize=True)].sum()
    centered = matrix - matrix.mean(0) - matrix.mean(1)[:, None] + matrix.mean()
    return np.array([lo, hi, matrix.sum()/n, np.sum(centered**2)/(n-1)])


def distribution(scores):
    lo, hi = scores.min(), scores.max()
    counts = np.bincount(scores-lo)
    check(len(counts) == hi-lo+1, "incomplete score distribution")
    return np.r_[scores[0], scores.mean(), scores.var(), lo, counts]


def clock_distribution(scores):
    # Scores by slot and permutation. Multiply probability-generating
    # polynomials with Python integers, normalizing once after the product.
    total = np.array([1], dtype=object)
    first = 0
    for choices in scores:
        lo = int(choices.min())
        first += lo
        mass = np.bincount(choices-lo).astype(object)
        total = np.polynomial.polynomial.polymul(total, mass)
    return np.r_[scores[:, 0].sum(), scores.mean(1).sum(), scores.var(1).sum(),
                 first, np.array(total / sum(total), float)]


def check_pairings(rows, sites):
    days, slots = 7, len(SLOTS)
    perms = np.array(list(permutations(range(days))))
    for mode in (0, 1):
        scores = {}
        within = {}
        for site, records in sites.items():
            t, h, _, _, e, _, _, _, _, _, _, p = records.reshape(-1, 12).T
            donor = sat(t[:, None])*h[None, :]/100 if mode == 0 else e[None, :]
            wb = wet(t[:, None], donor, p[:, None])
            for key, (cut, dry) in enumerate(CUTS):
                matrix = ((wb >= cut) & (t[:, None] >= dry)).astype(np.int64)
                counts = []
                for delta, column in [(-1, 5), (0, 3), (1, 6)]:
                    counts.append(np.sum((records[:, :, column] >= cut) &
                                         (records[:, :, 0]+delta*.4 >= dry)))
                np.testing.assert_equal(counts[1], np.trace(matrix))
                np.testing.assert_equal(counts, rows["frequency", key, site])
                clocks = [matrix[j::slots, j::slots] for j in range(slots)]
                independent = np.sum([pair_stats(m) for m in clocks], axis=0)
                np.testing.assert_allclose(np.r_[pair_stats(matrix), independent],
                                           rows["pair", key, site, mode], atol=2e-10, rtol=0)
                score = np.sum(clocks, axis=0)[np.arange(days), perms].sum(axis=1)
                scores[key, site] = score
                within[key, site] = np.stack([m[np.arange(days), perms].sum(axis=1) for m in clocks])
                np.testing.assert_allclose(clock_distribution(within[key, site]),
                                           rows["clock", key, site, mode], atol=2e-10, rtol=0)
                np.testing.assert_allclose(distribution(score), rows["blocks", key, site, mode],
                                           atol=2e-10, rtol=0)
        for key in range(len(CUTS)):
            difference = scores[key, 2]-scores[key, 1]
            matched = within[key, 2]-within[key, 1]
            np.testing.assert_allclose(clock_distribution(matched), rows["clock", key, 0, mode],
                                       atol=2e-10, rtol=0)
            np.testing.assert_allclose(distribution(difference), rows["blocks", key, 0, mode],
                                       atol=2e-10, rtol=0)


def summarize(rows):
    for period in (0, 1):
        diff = rows["station", period, 2] - rows["station", period, 1]
        mean = np.nanmean(diff, axis=(0, 1))
        print(PERIODS[period], "paired differences, pavement site minus canopy site in field")
        print("Tap RH Tg Tw e Taa Tw-fixed-e Tw-fixed-RH SWR",
              np.round(mean[[0, 1, 2, 3, 4, 7, 8, 9, 10]], 6))
        print("Tw, T(RH), RH, T(e), e", np.round(rows["contrast", period].mean((0, 1)), 6))
        print("wet-bulb daily contrasts", np.round(diff[:, :, 3].mean(1), 6))
    trial = rows["station", 0, 2][:, :, 3]-rows["station", 0, 1][:, :, 3]
    offset = trial[:3].mean()
    print(f"days 1-3 offset {offset:.6f} K, days 4-6 residual {trial[3:].mean()-offset:.6f} K")
    diff = rows["station", 1, 2]-rows["station", 1, 1]
    print("common active shield labels, mean Tw contrasts at Tap / Taa fixed e / Taa fixed RH",
          np.round(diff[np.isfinite(diff[:, :, 7])].mean(0)[[3, 8, 9]], 6))
    print("open with lower RH and higher vapour pressure", ((diff[:, :, 1] < 0) & (diff[:, :, 4] > 0)).sum())
    for site in (1, 2):
        print("daily counts at 18 C", site, (rows["station", 1, site][:, :, 3] >= 18).sum(1))
    print("open 18 C count after applying early control offset", (rows["station", 1, 2][:, :, 3]-offset >= 18).sum())
    for kind in ("clock", "blocks"):
        observed, mean, var, first, *mass = rows[kind, 1, 2, 1]
        print(f"{kind} vapour, open at 18 C, mean {mean:.6f}, sd {np.sqrt(var):.6f}, "
              f"mass >= observed {sum(mass[int(observed-first):])/sum(mass):.8f}")
    print("field counts, defined on 252 quarter-hours per site")
    for i, (wet_cut, dry) in enumerate(CUTS):
        print(f"wet >= {wet_cut:g} C and dry >= {dry:g} C")
        for site in (1, 2):
            print("  site", site, "certain/observed/possible", rows["frequency", i, site].astype(int))
        for mode in (0, 1):
            print("  donor", ("RH", "vapour pressure")[mode])
            for site in (1, 2, 0):
                event, mean, variance, first, *mass = rows["blocks", i, site, mode]
                print(f"    {site or 'gap'} observed {event:g} blocked mean {mean:.3f} "
                      f"sd {np.sqrt(variance):.3f} support {first:g} to {first+len(mass)-1:g}",
                      "free/clock [min,max,mean,var]" if site else "",
                      np.round(rows["pair", i, site, mode], 3) if site else "")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--cache", type=Path, required=True)
    args = parser.parse_args()
    campaigns = data(args.cache)
    text = subprocess.check_output([args.binary.resolve()], input=payload(campaigns), text=True)
    rows = parse(text)
    for period, panel in campaigns.items():
        sites = {site: check_station(panel, site, period, rows) for site in (1, 2)}
        check_contrast(sites, period, rows)
        if period:
            check_pairings(rows, sites)
    summarize(rows)
    print("Ghent verified: 936 station records, 24 pairing scenarios, 36 block and 36 independent-clock distributions.")


if __name__ == "__main__":
    main()
