"""Replay one measured hydrograph and check the hypothetical control study.

Data: USGS Water Data for the Nation, site USGS-11264500 (Merced River
at Happy Isles Bridge, California), daily means, WY 1981-2025. See
../merced.md for quality flags, assumptions and limits of interpretation.
"""

import argparse
import csv
from datetime import date, timedelta
from hashlib import sha256
from io import StringIO
from pathlib import Path
import subprocess

import numpy as np


NAME = "11264500.csv"
URL = ("https://api.waterdata.usgs.gov/ogcapi/v0/collections/daily/items?"
       "monitoring_location_id=USGS-11264500&parameter_code=00060"
       "&time=1980-10-01/2025-09-30&limit=50000&f=csv")
DIGEST = "4808714cef8991924f810f18efdc41aa9f07b6145590c646b04a811b1879ba04"
# Previous-volume classes, shrinkage, tail mixture, intervals, action divisions, capacity
CONFIG = {
    "full": (1, 0, 0., 100, 0, 100),
    "calendar": (1, 0, 0., 100, 10, 100),
    "lag": (3, 3, 0., 100, 10, 100),
    "tail": (3, 3, .25, 100, 10, 100),
    "grid": (3, 3, 0., 200, 10, 100),
    "actions": (3, 3, 0., 100, 20, 100),
    "raw": (3, 0, 0., 100, 10, 100),
    "small": (3, 3, 0., 70, 10, 70),
    "large": (3, 3, 0., 130, 10, 130),
}


def check(ok, message):
    if not ok:
        raise ValueError(message)


def data(cache):
    cache.mkdir(parents=True, exist_ok=True)
    path = cache / NAME
    body = path.read_bytes() if path.is_file() else subprocess.check_output(
        ["curl", "-fsSL", "--proto", "=https", "--retry", "3", "--max-time", "180", URL])
    rows = sorted(csv.DictReader(StringIO(body.decode("utf-8-sig"))), key=lambda item: item["time"])
    start = date(1980, 10, 1)
    check(len(rows) == (date(2025, 10, 1)-start).days, "incomplete daily record")
    digest = sha256()
    volume = np.zeros((45, 12))
    tags = {"ESTIMATED": 0, "ICE": 0, "REVISED": 0}
    for i, row in enumerate(rows):
        day = start + timedelta(days=i)
        check(row["time"] == day.isoformat(), "missing or duplicated daily label")
        check((row["monitoring_location_id"], row["parameter_code"], row["statistic_id"],
               row["unit_of_measure"], row["approval_status"]) ==
              ("USGS-11264500", "00060", "00003", "ft^3/s", "Approved"), "metadata mismatch")
        q = float(row["value"])
        check(np.isfinite(q) and q >= 0, "invalid flow")
        qualifier = row["qualifier"]
        digest.update(f"{day}|{q:.17g}|{qualifier}\n".encode())
        for key in tags:
            tags[key] += key in qualifier
        volume[day.year+(day.month >= 10)-1981, (day.month+2) % 12] += q*(.3048**3)*86400
    check(digest.hexdigest() == DIGEST, "daily digest changed, check for USGS revisions")
    check(tags == {"ESTIMATED": 221, "ICE": 1, "REVISED": 94}, "quality flags changed")
    if not path.exists():
        path.write_bytes(body)
    return volume


def payload(volume):
    return "\n".join(map(str, volume.ravel()))+"\n"


def parse(text):
    rows = {}
    for line in text.splitlines():
        label, name, *data_row = line.split()
        values = np.asarray(data_row, float)
        if label in ("month", "band"):
            group = rows.setdefault((label, name), [])
            check(values[0] == len(group), "non-contiguous output")
            group.append(values[1:])
        else:
            check(label == "trial" and (label, name) not in rows, "unexpected output")
            rows[label, name] = values
    for name in CONFIG:
        rows["month", name] = np.array(rows["month", name]).reshape(180, 15)
        rows["band", name] = np.array(rows["band", name]).reshape(180, 5)
    return rows


def estimate(training, classes, prior):
    cuts = np.quantile(training, np.arange(1, classes)/classes, axis=0,
                       method="inverted_cdf").reshape(classes-1, 12)
    states = np.sum(training[None, :, :] > cuts[:, None, :], axis=0)
    transitions = {}
    for month in range(12):
        origins = states[:-1, -1] if month == 0 else states[:, month-1]
        values = training[-len(origins):, month]
        destination = states[-len(origins):, month]
        for state in range(classes):
            same = (origins == state)
            counts = same + prior / len(same)
            if not counts.sum():
                counts = np.ones(len(same))
            transitions[month, state] = values, destination, counts/counts.sum()
    return cuts, transitions


def controls(storage, q, fractions, capacity):
    # Volumes in millions of m³. Work in gross withdrawals, then discount
    # delivery once. The library starts from delivered requests.
    gross = storage + q
    evaporation = np.minimum(.5, gross)
    release = np.clip(gross-.5, 0., 3.)
    water = np.maximum(0., gross-3.5)
    limit = np.clip(water-3., 0., 20.)
    withdrawal = np.minimum(limit, fractions*(16./.95))
    delivery = withdrawal*.95
    ration = np.minimum(16., limit*.95)-delivery
    remaining = water-withdrawal
    end = np.minimum(remaining, capacity)
    spill = np.maximum(0., remaining-capacity)
    penalty = (1-delivery/16.)**2 + (1-release/3.)**2
    return (end, evaporation, release, withdrawal, withdrawal*.05, delivery,
            ration, spill, penalty)


def boundary(end):
    return 3*(np.maximum(60-end, 0.)/60)**2


def evaluate(storage, forecast, actions, grid, mix, after):
    q, state, p = forecast
    end, *_, loss = controls(storage[:, None, None], q, actions[None, :, None], grid[-1])
    if after is None:
        loss += boundary(end)
    else:
        for j, regime in enumerate(state):
            loss[:, :, j] += np.interp(end[:, :, j], grid, after[regime])

    def objective(y):
        mean = y @ p
        if not mix:
            return mean
        # Convex upper-tail representation. An optimal knot is one of
        # the possible losses, including when the boundary is an atom.
        tail = np.full_like(mean, np.inf)
        for j in range(len(p)):
            knot = y[..., j]
            candidate = knot + (np.maximum(y-knot[..., None], 0.) @ p)/.15
            tail = np.minimum(tail, candidate)
        return (1-mix)*mean + mix*tail

    return objective(loss), objective(loss.min(axis=1))


def check_run(name, volumes, rows):
    classes, prior, mix, intervals, divisions, capacity = CONFIG[name]
    actions = np.linspace(1, 0, divisions+1) if divisions else np.array([1.])
    grid = np.linspace(0., capacity, intervals+1)
    training = volumes[:30]/1e6
    observed = volumes[30:].ravel()/1e6
    cuts, transitions = estimate(training, classes, prior)
    table = [None]*13
    for t in reversed(range(12)):
        table[t] = np.array([evaluate(grid, transitions[t, k], actions, grid, mix, table[t+1])[0].min(1)
                             for k in range(classes)])

    actual = rows["month", name]
    previous = training[-1, -1]
    storage = 60.
    trace = []
    for i, inflow in enumerate(observed):
        month = i % 12
        regime = int(np.sum(previous > cuts[:, month-1]))
        forecast = transitions[month, regime]
        volumes_m, _, p = forecast
        expected = volumes_m @ p
        crps = (np.abs(volumes_m-inflow) @ p
                - .5*p @ np.abs(volumes_m[:, None]-volumes_m[None, :]) @ p)
        order = np.argsort(volumes_m)
        cdf = np.cumsum(p[order])
        lo, hi = volumes_m[order[np.searchsorted(cdf+1e-14, [.1, .9])]]
        included = p[(volumes_m >= lo) & (volumes_m <= hi)].sum()
        interval_score = hi-lo + 10*max(0., lo-inflow, inflow-hi)
        np.testing.assert_allclose(rows["band", name][i],
                                   [lo, hi, included, lo <= inflow <= hi, interval_score],
                                   atol=1e-9, rtol=1e-11)
        values, preview = evaluate(np.array([storage]), forecast, actions, grid, mix, table[month+1])
        # Check optimality directly. Equal-cost caps may differ when
        # physical limits bind in every positive-probability branch.
        cap = actual[i, 2]
        j = np.argmin(np.abs(actions-cap))
        check(abs(actions[j]-cap) <= 1e-14 and values[0, j]-values.min() < 1e-10,
              f"nonoptimal {name} decision {i}")
        step = controls(storage, inflow, cap, capacity)
        storage = step[0]
        terminal = boundary(storage) if month == 11 else 0.
        trace.append([expected, crps, cap, values.min(), preview[0], *step, terminal])
        previous = inflow
    reference = np.array(trace)
    np.testing.assert_allclose(actual, reference, atol=1e-9, rtol=1e-11, err_msg=name)
    user = 16-reference[:, 10]
    environment = 3-reference[:, 7]
    duration = longest = 0
    for x in user:
        duration = duration+1 if x > 1e-10 else 0
        longest = max(longest, duration)
    summary = [reference[:, 1].mean(), reference[:, 13:].sum(), (user > 1e-10).sum(),
               user.sum(), user.max(), longest, (environment > 1e-10).sum(), environment.sum(), 0.]
    np.testing.assert_allclose(rows["trial", name], summary, atol=1e-9, rtol=1e-11, err_msg=name)


def summarize(volume, rows):
    print("annual mean volume, training and holdout", *(a.sum(1).mean()/1e6 for a in (volume[:30], volume[30:])))
    print("rule      CRPS    loss    failed    deficit    peak    run    eco-failed    eco-deficit    residual")
    for name in CONFIG:
        print(f"{name:8}", *[f"{x:.6f}" for x in rows["trial", name]])
    print("central 80%, average width, nominal law mass, covered count, interval score")
    for name in ("calendar", "lag", "raw"):
        lo, hi, achieved, covered, score = rows["band", name].T
        print(name, (hi-lo).mean(), achieved.mean(), covered.sum(), score.mean())
    baseline = rows["month", "calendar"]
    lag = rows["month", "lag"]
    crps_diff = (baseline[:, 1]-lag[:, 1]).reshape(-1, 12).mean(1)
    loss_diff = (baseline[:, 13:]-lag[:, 13:]).reshape(-1, 12, 2).sum((1, 2))
    print("calendar minus lag (positive means improvement)")
    for title, series in (("CRPS", crps_diff), ("loss", loss_diff)):
        print(title, "by year", np.round(series, 6))
        print("years improved", np.sum(series > 1e-10))
        print("means excluding contiguous three-year score blocks", np.round([
            np.delete(series, np.s_[j:j+3]).mean() for j in range(len(series)-2)], 6))
    print("lag mean one-step preview gap", np.mean(lag[:, 3]-lag[:, 4]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", required=True, type=Path)
    parser.add_argument("--binary", required=True, type=Path)
    args = parser.parse_args()
    volume = data(args.cache)
    text = subprocess.check_output([args.binary.resolve()], input=payload(volume), text=True)
    rows = parse(text)
    for name in CONFIG:
        check_run(name, volume, rows)
    summarize(volume, rows)
    print("Verified 16,436 approved daily flows, 540 monthly volumes and 1,620 held-out decisions.")


if __name__ == "__main__":
    main()
