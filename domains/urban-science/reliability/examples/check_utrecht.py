"""Utrecht transfer study. Opt in with --cache and --binary. See ../utrecht.md.

Source: Rijden de Treinen, Train Archive, monthly services for 2025-01, 2025-02.
https://www.rijdendetreinen.nl/en/open-data/train-archive
CC BY 4.0 https://creativecommons.org/licenses/by/4.0/
This derivative selects NS Intercity stop pairs and collapses repeated slots.
"""

import argparse
import csv
from datetime import date, datetime, timedelta
import gzip
import hashlib
from pathlib import Path
import subprocess
from collections import defaultdict

import numpy as np

ROOT = "https://opendata.rijdendetreinen.nl/public/services/"
DIGESTS = {
    "services-2025-01.csv.gz": "665276d6b5169b65eea9f12751d0a99e878cb0c72ed1158a766421883d0a5fbf",
    "services-2025-02.csv.gz": "f851a3e153f863f649f0fb0421ab550780c1fd5d152c4a3fafbd91da466bfb4e",
}
SETTINGS = [(60, 240), (35, 240), (60, 360)]
CAPS = [0, 60, 120, 180, 240]
NOON = 43200


def check(ok, message):
    if not ok:
        raise ValueError(message)


def archive(cache, filename):
    path = cache / filename
    data = path.read_bytes() if path.exists() else subprocess.check_output(
        ["curl", "--fail", "--location", "--silent", "--show-error", "--retry", "2",
         "--max-time", "180", "--proto", "=https", ROOT + filename])
    check(hashlib.sha256(data).hexdigest() == DIGESTS[filename], f"bad digest {path}")
    if not path.exists():
        path.write_bytes(data)
    return path


def calls(path):
    with gzip.open(path, "rb") as source:
        fields = next(csv.reader([next(source).decode()]))
        check(fields[0] == "Service:RDT-ID" and fields[9] == "Stop:Station code"
              and fields[15] == "Stop:Departure delay", "unexpected schema")
        # The pinned exports have one physical line per stop. Filter bytes
        # before decoding and confirm exact column matches using the CSV parser.
        stream = (line.decode() for line in source if b",Intercity,NS," in line
                  and (b",UT," in line or b",GD," in line or b",ED," in line))
        records = defaultdict(dict)
        for row in csv.reader(stream):
            if row[2:4] != ["Intercity", "NS"] or row[9] not in ("GD", "UT", "ED"):
                continue
            train = records[row[0]]
            check(row[9] not in train, "repeated station in run")
            train[row[9]] = row
    return records.values()


def clock(row, column):
    if not row[column]:
        return None
    start = datetime.fromisoformat(row[1] + "T00:00:00+01:00")
    t = datetime.fromisoformat(row[column]) - start
    check(t.total_seconds() % 60 == 0, "non-minute service")
    return int(t.total_seconds())


def slots(cache):
    days = {(date(2025, 1, 1) + timedelta(days=k)).isoformat(): [{}, {}] for k in range(59)}
    counts = np.zeros((2, 4), dtype=int)
    for filename in DIGESTS:
        for stations in calls(archive(cache, filename)):
            if "UT" not in stations:
                continue
            hub = stations["UT"]
            for side, (a, b) in enumerate((("GD", "UT"), ("UT", "ED"))):
                if a not in stations or b not in stations:
                    continue
                left, right = stations[a], stations[b]
                departure, arrival = clock(left, 14), clock(right, 11)
                if departure is None or arrival is None or departure >= arrival:
                    continue
                t, lag = (arrival, 12) if side == 0 else (departure, 15)
                lo, hi = (7, 10) if side == 0 else (6, 12)
                if not lo * 3600 <= t < hi * 3600:
                    continue
                flags = [left[16], right[13]]
                check(set(flags) <= {"true", "false"}, "missing stop cancellation flag")
                check(left[1] == right[1], "service date mismatch")
                operating = "true" not in flags
                slots = days[hub[1]][side]
                values = slots.setdefault(t, set())
                counts[side, 0] += 1
                if operating:
                    counts[side, 1] += 1
                    values.add((hub[4], t + 60 * int(hub[lag])))
                    check(len(values) == 1, "multiple active trains in a slot")
    payload = []
    for day, sides in days.items():
        for side, table in enumerate(sides):
            counts[side, 2:] += [len(table), sum(map(bool, table.values()))]
            sides[side] = [(t, next(iter(values))[1] if values else -1)
                           for t, values in sorted(table.items()) if side or values]
        feeds, trains = sides
        check(feeds and not any(t < 0 for _, t in feeds), "missing feeder")
        payload.append(f"{day} {len(feeds)} {len(trains)}")
        payload.extend(f"{t} {observed}" for t, observed in feeds + trains)
    np.testing.assert_array_equal(counts, [[1246, 1160, 1181, 1160], [1563, 1412, 1479, 1405]])
    print("Rijden de Treinen. Source rows / active rows / slots / active slots")
    print("Inbound", *counts[0], "outbound", *counts[1])
    print("No listed outbound slot", [day for day, (_, trains) in days.items() if not trains])
    print("Only cancelled slots", [day for day, (_, trains) in days.items()
                                  if trains and all(t < 0 for _, t in trains)])
    return days, "\n".join(payload) + "\n"


def targets(feeds, trains, walk):
    # t is the planned UT slot, observed delays can reorder the receiver list.
    for t, arrival in feeds:
        target = next(((p, u) for p, u in trains if p >= t + walk), None)
        if target is not None:
            yield arrival, arrival + walk, *target


def margins(feeds, trains):
    """Enumerate the one-minute uncertainty window in half-second steps.

    All endpoints lie on the integer minute +/- 30 s grid. Evaluate the
    right limit at a boundary by correcting the next half-step's wait.
    """
    result = np.array([len(feeds), 0, 0, 0, 0, 0, 0, 0], dtype=float)
    actual = np.array([u for _, u in trains if u >= 0] + [NOON])[:, None]
    lo, hi = actual - 30, actual + 30
    lo[-1, 0] = hi[-1, 0] = NOON
    for _, ready, _, t in targets(feeds, trains, 240):
        x = np.arange(-30, 30.5, .5) + ready
        first = np.where(hi >= x, np.maximum(x, lo), NOON).min(axis=0)
        last = np.where(lo >= x, hi, NOON).min(axis=0)
        result += [0, 1, t >= 0, ready <= t <= NOON, ready + 60 <= t <= NOON - 30,
                   ready - 60 <= t <= NOON + 30, (first - x).min(), (last - np.floor(x)).max()]
    return result


def upper_tail(lower, upper):
    # Direct CDF integration at every knot, in 1/60-person units.
    edges = np.unique(np.r_[lower, upper])
    i, j = np.searchsorted(edges, lower), np.searchsorted(edges, upper)
    rates = 60 / np.maximum(upper - lower, 1)
    count = np.bincount(i[i == j], minlength=len(edges))
    slope = (np.bincount(i, rates, minlength=len(edges)) -
             np.bincount(j, rates, minlength=len(edges))).cumsum()
    mass = np.r_[0, np.diff(edges) * slope[:-1]] + count * 60
    cdf = np.cumsum(mass)
    target = 54 * len(lower)
    k = np.searchsorted(cdf, target)
    q = float(edges[k])
    if cdf[k] - 60 * count[k] > target:
        q -= (cdf[k] - 60 * count[k] - target) / slope[k - 1]
    excess = np.maximum(upper - q, 0.)
    integral = np.where(i == j, excess, (excess**2 - np.maximum(lower - q, 0.)**2)
                        / (2 * np.maximum(upper - lower, 1)))
    return q, q + 10 * integral.mean()


def oracle(feeds, trains, seats, walk, cap, shift=0):
    """Exact FIFO using one-person or half-person arrival intervals."""
    feeds = [(t, u + shift) for t, u in feeds]
    trains = [(t, u - shift if u >= 0 else u) for t, u in trains]
    units = 2 if shift else 1
    intents = list(targets(feeds, trains, walk))
    trains = sorted((u, t) for t, u in trains if u >= 0)
    releases = []
    for i, (observed, planned) in enumerate(trains):
        delay = 0
        if i:
            slack = max(0, observed - trains[i - 1][0] - 120)
            delay = max(0, releases[-1] - trains[i - 1][0] - slack)
        now = observed + delay
        ready = [r for a, r, p, _ in intents if planned == p and a <= now and r <= observed + cap]
        releases.append(max([now] + ready))
    # With shifts, release clocks still lie on half-minute boundaries.
    people = [(t, t + width // units, False) for h, width in ((7, 60), (8, 30), (9, 60))
              for t in range(3600 * h, 3600 * (h + 1), width // units)]
    people.extend([(a + walk, a + walk, True) for _, a in feeds] * (16 * units))
    first, last, group = np.array(sorted(people)).T
    boards = np.full(len(people), NOON, dtype=int)
    n = 0
    for time in releases:
        if time > NOON:
            break
        new = min(n + units * seats, np.searchsorted(last, time, side="right"))
        boards[n:new] = time
        n = new
    low, high = boards - last, boards - first
    wait = (low + high) / 2
    # No interval straddles a half-minute, so > 900 can use midpoints.
    above = np.count_nonzero(wait[:n] > 900)
    tail_min = above + np.count_nonzero(wait[n:] >= 900)
    extra = np.array(releases, dtype=int) - np.array([t for t, _ in trains], dtype=int)
    return np.array([len(wait) / units, n / units, wait.sum() / units, wait[group == 1].sum() / units,
                     *upper_tail(low, high),
                     tail_min / len(wait), (above + len(wait) - n) / len(wait),
                     extra.sum(), np.count_nonzero(extra)])



def estimates(delta, block):
    # Circular shift matrix. Directly enumerate the weekly resampling law.
    n = len(delta)
    table = np.stack([np.roll(delta, -k) for k in range(n)])
    full, tail = divmod(n, block)
    sums = table[:, :block].sum(axis=1)
    rem = table[:, :tail].sum(axis=1)
    se = np.sqrt(full * np.var(sums) + np.var(rem)) / n
    if block == 7:
        means = np.array([0.])
        for _ in range(full):
            means = np.add.outer(means, sums).ravel()
        means /= n
        np.testing.assert_allclose([means.mean(), means.std()], [delta.mean(), se], atol=1e-9)
        return delta.mean(), se, np.sort(means)
    return delta.mean(), se, None


def verify(text, days):
    lines = [s.split() for s in text.splitlines()]
    dates = list(days)
    results = np.empty((len(dates), len(SETTINGS), len(CAPS), 10))
    calls = np.empty((len(dates), 8))
    observations = set()
    for fields in lines:
        if fields[0] == "replay":
            _, day, seats, walk, cap, *values = fields
            key = (int(seats), int(walk))
            i, j, k = dates.index(day), SETTINGS.index(key), CAPS.index(int(cap))
            expected = oracle(*days[day], *key, int(cap))
            results[i, j, k] = np.array(values, dtype=float)
            np.testing.assert_allclose(results[i, j, k], expected, rtol=0, atol=1e-8,
                                       err_msg=f"{day} {key} cap {cap}")
            observations.add((i, j, k))
        if fields[0] == "calls":
            day = fields[1]
            i = dates.index(day)
            calls[i] = np.array(fields[2:], dtype=float)
            np.testing.assert_array_equal(calls[i], margins(*days[day]))
            observations.add((i,))
    check(len(observations) == 59 * 16, "missing daily case")
    for name, rows in zip(("January", "February"), (calls[:31], calls[31:])):
        totals = rows.sum(axis=0)
        print(name, "operated inbound / targeted / target operated / met / certain / possible",
              *totals[:6].astype(int), "mean wait bounds, seconds", totals[6:] / totals[1])

    # Direct grid search at all integer through loads. The grid includes
    # both endpoints, at least one of which maximises each linear gap.
    training = results[:31].sum(axis=0)
    costs = training[:, :, 2, None] + training[:, :, 8, None] * np.arange(50, 201)
    losses = costs - costs.min(axis=1, keepdims=True)
    regrets = losses.max(axis=(0, 2))
    selected = regrets.argmin()
    seen = set()
    for row in lines:
        if row[0] == "regret":
            cap, value, load, s, other = map(int, row[1:])
            i, j, k = CAPS.index(cap), load - 50, CAPS.index(other)
            check(value == regrets[i] == costs[s, i, j] - costs[s, k, j], "regret witness")
            seen.add(i)
    check(len(seen) == len(CAPS), "missing regret")
    check([int(r[1]) for r in lines if r[0] == "chosen"] == [CAPS[selected]], "policy selection")
    print("January maximum regrets, passenger-minutes", regrets / 60, "selected cap", CAPS[selected])

    holdout = results[31:]
    for i, setting in enumerate(SETTINGS):
        for j in [0, selected]:
            total = holdout[:, i, j].sum(axis=0)
            masses = holdout[:, i, j, 0]
            tails = np.average(holdout[:, i, j, 6:8], axis=0, weights=masses)
            print(f"February seats {setting[0]} walk {setting[1]} s cap {CAPS[j]} s",
                  "demand, boarded, person-minutes, transfer person-minutes, tail bounds,",
                  "delay min, delayed departures")
            print(*total[:2], *(total[2:4] / 60), *tails, total[8] / 60, total[9])
        effects = holdout[:, i, selected] - holdout[:, i, 0]
        print("Mean daily change in cost with 50, 100, 200 through riders, passenger-minutes",
              (effects[:, 2].mean() + effects[:, 8].mean() * np.array([50, 100, 200])) / 60)

    for offset in [-30, 30]:
        shifts = {}
        for row in lines:
            if row[0] != "shift" or int(row[2]) != offset:
                continue
            day, cap = row[1], int(row[3])
            values = np.array(row[4:], dtype=float)
            reference = oracle(*days[day], 60, 240, cap, offset)
            np.testing.assert_allclose(values, reference[[2, 1, 8]], rtol=0, atol=1e-9)
            shifts[day, cap] = values[0] + 100 * values[2]
        differences = [(shifts[d, CAPS[selected]] - shifts[d, 0]) / 60 for d in dates[31:]]
        print("Opposing clock shifts, arrival offset", offset, "s. Mean and 14 Feb change,",
              "passenger-minutes", np.mean(differences), differences[13])

    seen = set()
    for row in lines:
        if row[0] == "paired":
            _, cap, block, *sample = row
            cap, block = int(cap), int(block)
            changes = holdout[:, 0, CAPS.index(cap)] - holdout[:, 0, 0]
            delta = changes[:, 2] + 100 * changes[:, 8]
            mean, se, exact = estimates(delta, block)
            values = np.array(sample, dtype=float)
            np.testing.assert_allclose(values[:2], [mean, se], atol=1e-9, rtol=0)
            seen.add((cap, block))
            print("Cap", cap, "block", block, "mean, SD and percentile limits, passenger-minutes",
                  values / 60)
            if exact is not None:
                # Compare probability ranks, allowing ties and sample error.
                for p, limit in zip((.025, .975), values[2:]):
                    check(np.mean(exact < limit - 1e-6) <= p + .01 and
                          np.mean(exact <= limit + 1e-6) >= p - .01, "weekly percentile")
                print(f"Exact weekly limits ({len(exact)} means)", np.quantile(exact, [.025, .975]) / 60)
                print("Days better / tied / worse", *(int(f(delta).sum()) for f in
                      [lambda x: x < 0, lambda x: x == 0, lambda x: x > 0]))
                j = delta.argmin()
                print("Largest gain on", dates[31+j], "change", delta[j] / 60,
                      "daily mean without this date", np.delete(delta, j).mean() / 60)
    check(seen == {(cap, block) for cap in [60, CAPS[selected]] for block in [1, 3, 7]},
          "absent paired comparison")
    print("Verified 59 operating calendars, 885 queue replays, clock shifts, regret witnesses and block contrasts.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    days, payload = slots(args.cache)
    text = subprocess.check_output([str(args.binary.resolve())], input=payload, text=True)
    verify(text, days)


if __name__ == "__main__":
    main()
