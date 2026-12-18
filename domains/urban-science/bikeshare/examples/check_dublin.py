"""Build the Dublin panel, run C++ and independently check every public result."""

import argparse
import csv
import datetime as dt
import hashlib
import itertools
import shutil
import subprocess
from pathlib import Path
from urllib.request import urlopen

import numpy as np
from scipy.linalg import expm
from scipy.special import logsumexp
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import expm_multiply

URL = ("https://data.smartdublin.ie/dataset/33ec9fe2-4957-4e9a-ab55-c5e917c7a9ab/"
       "resource/e432e75f-ad0d-44ff-8e09-2a5ab88972e5/download/dublin-bikes_station_status_112025.csv")
SHA256 = "3244549f066e4b0dd40af07a678b060a2b314ae39c3be77094f448305d991cac"
DECEMBER = ("https://data.smartdublin.ie/dataset/33ec9fe2-4957-4e9a-ab55-c5e917c7a9ab/"
            "resource/89b9cc0c-e1da-4993-ba99-b64c70953d4e/download/dublin-bikes_station_status_122025.csv")
DECEMBER_HASH = "0f531ee96766a7e46d73d7b4f810acd744ed6893dd2ea61be77b409b579b436c"
STATIONS = range(1, 7)
WEEKDAYS = [i for i in range(1, 31) if dt.date(2025, 11, i).weekday() < 5] + list(range(31, 36))
RATES = np.asarray(list(itertools.product(2.0 ** (np.arange(-6, 17) / 2), repeat=2)))


def archive(cache, name, url, digest):
    cache.mkdir(parents=True, exist_ok=True)
    path = cache / name
    if path.exists():
        raw = path.read_bytes()
    elif shutil.which("curl"):
        raw = subprocess.check_output(["curl", "--fail", "--location", "--silent", "--show-error",
                                       "--max-time", "150", "--retry", "2", url])
    else:
        with urlopen(url, timeout=150) as response:
            raw = response.read()
    if hashlib.sha256(raw).hexdigest() != digest:
        raise ValueError("Unexpected SHA-256 of Dublin station data")
    if not path.exists():
        path.write_bytes(raw)
    return path


def panel(cache):
    """Never bridge unusable records or look forward to a later report."""
    raw = {i: {} for i in STATIONS}
    capacity = {}
    files = (archive(cache, "dublin.csv", URL, SHA256), archive(cache, "december.csv", DECEMBER, DECEMBER_HASH))
    for path in files:
        read(path, raw, capacity)
    return intervals(raw, capacity)


def read(path, raw, capacity):
    with path.open(encoding="utf-8-sig", newline="") as f:
        rows = csv.reader(f)
        headings = next(rows)
        if headings[1:8] != ["last_reported", "station_id", "num_bikes_available", "num_docks_available",
                            "is_installed", "is_renting", "is_returning"] or headings[-1] != "capacity":
            raise ValueError("Unexpected station columns")
        for row in rows:
            i = int(row[2])
            if i not in raw:
                continue
            stamp = dt.datetime.fromisoformat(row[1])
            minute = (stamp.hour - 7) * 60 + stamp.minute
            day = (stamp.date() - dt.date(2025, 11, 1)).days + 1
            if day not in WEEKDAYS or minute < -5 or minute > 120:
                continue
            key = day, minute
            if stamp.second or minute % 5 or key in raw[i]:
                raise ValueError("Overlapping or off-grid report")
            bikes, docks, cap = int(row[3]), int(row[4]), int(row[-1])
            if capacity.setdefault(i, cap) != cap:
                raise ValueError("Changing capacity")
            usable = row[5:8] == ["true"] * 3 and min(bikes, docks) >= 0 and bikes + docks == cap
            raw[i][key] = bikes if usable else None


def intervals(raw, capacity):
    records = {}
    for i, snapshots in raw.items():
        sample = []
        for day in WEEKDAYS:
            stock = [snapshots.get((day, minute), snapshots.get((day, minute - 5))) for minute in range(0, 121, 10)]
            if day == WEEKDAYS[0]:
                initial = stock[0]
                if initial is None:
                    raise ValueError("Missing initial inventory")
            for j, (start, end) in enumerate(zip(stock, stock[1:])):
                if start is not None and end is not None:
                    exact = (day, j * 10) in snapshots and (day, (j + 1) * 10) in snapshots
                    sample.append((day, start, end, int(exact)))
        records[i] = (capacity[i], initial, np.asarray(sample, dtype=int))
    return records


def run(binary, records):
    inputs = [f"{i} {c} {x} {day} {a} {b}\n" for i, (c, x, panel_rows) in records.items()
              for day, a, b, _ in panel_rows]
    result = subprocess.run([str(binary)], text=True, input="".join(inputs), stdout=subprocess.PIPE, check=True)
    output = {}
    for line in result.stdout.splitlines():
        key, *values = line.split()
        output[key] = np.asarray(values, dtype=float)
    return output


def check(actual, expected, label):
    np.testing.assert_allclose(actual, expected, rtol=2e-8, atol=2e-8, err_msg=label)

def calibration(c, train, shock):
    # Rows of expm(Q/6), including arbitrary numbers of unobserved events.
    n = c + 1
    matrices, likelihoods = [], []
    a, b = train[:, 1:3].T
    for pickup, returns in RATES:
        q = np.diag(np.full(c, pickup), -1) + np.diag(np.full(c, returns), 1)
        q -= np.diag(q.sum(axis=1))
        matrix = (1 - shock) * expm(q / 6) + shock / n
        matrices.append(matrix)
        likelihoods.append(np.log(matrix[a, b]).sum())
    z = logsumexp(likelihoods)
    p = np.exp(likelihoods - z)
    return p, np.average(matrices, axis=0, weights=p), z - np.log(len(p))


def scores(matrix, rows):
    start, end = rows[:, 1:3].T
    c = len(matrix) - 1
    predictions = matrix[start]
    ecdf = np.arange(c) >= end[:, None]
    ranked = np.square(np.cumsum(predictions, axis=1)[:, :-1] - ecdf).mean()
    persistence = np.square((np.arange(c) >= start[:, None]).astype(float) - ecdf).mean()
    empty = np.square(predictions[:, 0] - (end == 0)).mean()
    full = np.square(predictions[:, c] - (end == c)).mean()
    return [len(end), -np.log(matrix[start, end]).mean(), ranked, persistence, empty, full]


def moments(c, rates, fraction):
    # Independent block exponentials. Differentiating the tilted generator
    # twice gives linear ODEs for the joint first and second raw loss moments.
    n = c + 1
    q, blocked, p, r, pp, rr = np.zeros((6, n, n))
    for count, probability in ((1, 1 - fraction), (3, fraction)):
        for direction, rate, first, second in ((-1, rates[0], p, pp), (1, rates[1], r, rr)):
            for state in range(n):
                raw = state + direction * count
                to = max(0, min(raw, c))
                lost = abs(to - raw)
                intensity = rate * probability / count
                q[state, to] += intensity
                q[state, state] -= intensity
                if lost:
                    blocked[state, to] += intensity
                    first[state, to] += intensity * lost
                    second[state, to] += intensity * lost**2
    denied = 1 - expm(2 * (q - blocked)).sum(axis=1)
    system = np.zeros((5 * n + 3, 5 * n + 3))
    system[:-3, :-3] = np.kron(np.eye(5), q)
    system[2*n:3*n, :n] = 2 * p
    system[3*n:4*n, n:2*n] = 2 * r
    system[4*n:5*n, :n] = r
    system[4*n:5*n, n:2*n] = p
    system[:4*n, -3] = np.vstack((p, r, pp, rr)).sum(axis=1)
    system[0, -2] = system[c, -1] = 1
    solution = expm(2 * system)
    endpoint = solution[:n, :n]
    return np.column_stack([endpoint @ np.arange(n), endpoint[:, 0], endpoint[:, c],
                            solution[:n, -2:], denied, solution[:-3, -3].reshape(5, n).T])


def reference(c, posterior, share):
    # Numerical summation neglects branches of posterior mass below 1e-22.
    table = sum(p * moments(c, rates, share) for p, rates in zip(posterior, RATES) if p > 1e-22)
    table[:, 8] -= table[:, 6] ** 2
    table[:, 9] -= table[:, 7] ** 2
    table[:, 10] -= table[:, 6] * table[:, 7]
    return table


def tail(c, initial, posterior, fraction, mean, cap=32):
    # Sparse master equation over inventory and capped denial count.
    bins = cap + 1
    n = (c + 1) * bins
    start = np.zeros(n)
    start[initial * bins] = 1
    ix = np.arange(n)
    stock, loss = np.divmod(ix, bins)
    operators = []
    for direction in (-1, 1):
        operator = 0
        for size, share in ((1, 1 - fraction), (3, fraction)):
            proposed = stock + direction * size
            end = np.clip(proposed, 0, c)
            misses = np.abs(proposed - end)
            target = bins * end + np.minimum(cap, loss + misses)
            matrix = coo_matrix((np.tile(np.ones(n), 2) * np.repeat([1, -1], n),
                                 (np.r_[target, ix], np.tile(ix, 2))), shape=(n, n))
            operator += (share / size) * matrix.tocsr()
        operators.append(operator)
    law = np.zeros(bins)
    for prob, (pickup, returns) in zip(posterior, RATES):
        if prob > 1e-22:
            q = pickup * operators[0] + returns * operators[1]
            vector = expm_multiply(2 * q, start)
            law += prob * vector.reshape(c + 1, bins).sum(axis=0)
    excess = mean - law @ np.arange(bins)
    shortfall = min(t + (excess + law @ np.maximum(np.arange(bins) - t, 0)) / .05 for t in range(bins))
    print(f"Station 2, batch share {fraction}, P(L>=10)={law[10:].sum():.6f}, "
          f"mean={mean:.6f}, expected shortfall at 95%={shortfall:.6f}")
    return [excess, mean, shortfall, *law]


def enumeration(inventory, tables, demand, budget=8):
    # Exhaustive enumeration, independent of the inventory dynamic program.
    capacities = [v.shape[1] - 1 for v in tables]
    losses = [t[:, :, 6:8].sum(axis=2).mean(axis=0) for t in tables]
    floors = [(1 - t[:, :, 6:8] / q).min(axis=(0, 2)) for t, q in zip(tables, demand)]

    def search(prefix, supplied, taken, cost, floor):
        j = len(prefix)
        if j == len(inventory):
            if supplied == taken:
                yield cost, floor, supplied, prefix
            return
        lo = max(0, inventory[j] - (budget - taken))
        hi = min(capacities[j], inventory[j] + (budget - supplied))
        for stock in range(lo, hi + 1):
            delta = stock - inventory[j]
            yield from search(prefix + [stock], supplied + max(delta, 0), taken + max(-delta, 0),
                              cost + losses[j][stock], min(floor, floors[j][stock]))

    best = {}
    count = 0
    for cost, floor, moves, target in search([], 0, 0, 0, 1):
        count += 1
        choices = {"initial": (moves,), "cost": (cost, moves), "floor": (-floor, cost, moves)}
        if target[4] == inventory[4]:
            choices["restricted"] = (cost, moves)
        for name, key in choices.items():
            if name in best and key >= best[name][0]:
                continue
            info = [moves, cost, floor, *target]
            for scenario in (0, 1):
                rows = np.asarray([t[scenario, k] for k, t in zip(target, tables)])
                fill = (1 - rows[:, 6:8] / demand).min()
                info.extend([*rows[:, 6:8].sum(axis=0), rows[:, 5].sum(), fill])
            best[name] = key, info
    return count, {name: result[1] for name, result in best.items()}


def verify(output, records):
    inventory, tables, demand, exact_scores = [], [], [], []
    for i, (capacity, initial, data) in records.items():
        train = data[data[:, 0] <= 21]
        validation = data[(data[:, 0] > 21) & (data[:, 0] <= 28)]
        test = data[data[:, 0] > 28]
        baseline, simple, _ = calibration(capacity, train, 0)
        p, fitted, evidence = calibration(capacity, train, .03)
        check(output[f"rates_{i}"], [len(train), len(test), *(baseline @ RATES), *(p @ RATES), evidence,
                                     1 / np.dot(p, p)], f"posterior station {i}")
        check(output[f"validation_{i}"], scores(fitted, validation), f"validation station {i}")
        check(output[f"base_{i}"], scores(simple, test), f"baseline station {i}")
        check(output[f"mixture_{i}"], scores(fitted, test), f"mixture station {i}")
        exact_scores.append(scores(fitted, test[test[:, 3] == 1]))
        for day in np.unique(test[:, 0]):
            check(output[f"day_{i}_{day}"], scores(fitted, test[test[:, 0] == day]), f"day {day} station {i}")
        attempts = 2 * (p @ RATES)
        scenarios = np.stack([reference(capacity, p, f) for f in (0, .45)])
        for j in (0, 1):
            check(output[f"reference_{i}_{j}"], [*attempts, *scenarios[j, initial]], f"moments station {i}, case {j}")
            if i == 2:
                check(output[f"tail_{j}"], tail(capacity, initial, p, (0, .45)[j],
                      scenarios[j, initial, 6:8].sum()), "station 2 tail")
        tables.append(scenarios)
        inventory.append(initial)
        demand.append(attempts)
        print(f"Station {i}, train {len(train)}, validation {len(validation)}, test {len(test)}, "
              f"posterior rates {attempts[0]/2:.4f}, {attempts[1]/2:.4f}")
    exact = np.array(exact_scores)
    print("Exactly timed test pairs", int(exact[:, 0].sum()), np.average(exact[:, 1:], weights=exact[:, 0], axis=0))
    count, optimal = enumeration(inventory, tables, np.asarray(demand))
    for name in optimal:
        check(output[name], optimal[name], "exhaustive " + name)
        print(name, " ".join(f"{v:.6f}" for v in output[name]))
    for name in ("validation", "base", "mixture"):
        values = np.array([output[f"{name}_{i}"] for i in STATIONS])
        print(name, "rows", int(values[:, 0].sum()), "loss, RPS, persistence RPS, empty/full Brier",
              np.average(values[:, 1:], weights=values[:, 0], axis=0))
    print(f"Dublin verified, including {count} feasible inventory vectors.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    args = parser.parse_args()
    inputs = panel(args.cache)
    verify(run(args.binary, inputs), inputs)
