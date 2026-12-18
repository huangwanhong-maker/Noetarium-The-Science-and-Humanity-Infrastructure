"""US Job Corps offer example and independent marginal/transport linear programs."""

import argparse
import hashlib
import lzma
from pathlib import Path
import struct
import subprocess

import numpy as np
from scipy.optimize import linprog
from scipy.sparse import coo_matrix

URL = ("https://raw.githubusercontent.com/cran/causalweight/"
       "84b6412a13a2b7953e73ae2cacc8b696f7a6a18a/data/JC.RData")
DIGEST = "648193776d404c5f1a487722868bdcc4b58ae21e453ad4a066c409cfb8115e16"


def load(cache, download):
    file = cache / "JC.RData"
    if file.exists():
        raw = file.read_bytes()
    elif download:
        raw = subprocess.run(["curl", "-fsSL", "--max-time", "60", "--retry", "2", URL],
                             check=True, stdout=subprocess.PIPE).stdout
    else:
        raise FileNotFoundError(f"provide {file} or run with --download")
    if hashlib.sha256(raw).hexdigest() != DIGEST:
        raise ValueError("unexpected Job Corps release")
    if not file.exists():
        cache.mkdir(parents=True, exist_ok=True)
        file.write_bytes(raw)

    # Only this exact digest. Its RDX3 data frame has 46 plain XDR
    # double vectors, followed by the name attribute. No R evaluation.
    body = lzma.decompress(raw)
    if not body.startswith(b"RDX3\nX\n") or body[45:47] != b"JC":
        raise ValueError("unexpected RDX layout")
    offset, columns = 55, []
    for _ in range(46):
        if struct.unpack_from(">II", body, offset) != (14, 9240):
            raise ValueError("expected 9,240 numeric entries")
        columns.append(np.frombuffer(body, dtype=">f8", offset=offset+8, count=9240))
        offset += 8*9241
    if body[offset+16:offset+21] != b"names":
        raise ValueError("missing variable names")
    offset += 29
    table = {}
    for column in columns:
        tag, length = struct.unpack_from(">II", body, offset)
        if tag != 0x40009:
            raise ValueError("unexpected name tag")
        offset += 8
        table[body[offset:offset+length].decode("ascii")] = column
        offset += length
    assignment, group, weeks, earnings = [table[k] for k in ("assignment", "female", "pworky4", "earny4")]
    if not (np.isin(assignment, [0, 1]).all() and np.isin(group, [0, 1]).all()
            and ((weeks >= 0) & (weeks <= 100)).all()
            and np.isfinite(earnings).all() and (earnings >= 0).all()):
        raise ValueError("invalid assignment or outcome data")
    if np.any(earnings[weeks == 0] != 0):
        raise ValueError("zero-outside-work decomposition fails on these outcomes")
    strata = []
    for g in [0, 1]:
        arms = []
        for z in [0, 1]:
            rows = (assignment == z) & (group == g)
            arms.append((rows.sum(), np.sort(earnings[rows & (weeks > 0)].astype(float))))
        strata.append(arms)
    return strata


def payload(sample):
    return "".join(f"{n} {len(y)}\n" + " ".join(map(str, y.tolist())) + "\n"
                   for arms in sample for n, y in arms)


def prepare(data, scenario):
    cap = {5: 1000., 6: 250.}.get(scenario, 500.)
    if scenario == 0:
        data = [[(sum(g[z][0] for g in data), np.concatenate([g[z][1] for g in data]))
                 for z in [0, 1]]]
    groups = []
    for arms in data:
        margins = []
        for n, observed in arms:
            y = np.minimum(cap, observed)
            if scenario >= 7:
                y = 25 * np.floor(y/25)
            e = np.sqrt(np.log(8*len(data)/.05)/(2*n)) if scenario == 4 else 0.
            margins.append((y, n, e))
        groups.append(margins)
    return groups, cap


def conditions(data, lost):
    result = []
    for group in data:
        lower = [max(0., len(y)/n-e) for y, n, e in group]
        upper = [min(1., len(y)/n+e) for y, n, e in group]
        result.append((max(0., sum(lower)-1, lower[0]-lost), min(upper)))
    return result


class Program:
    """Sparse linear program in Charnes-Cooper coordinates."""
    def __init__(self, cells, floor):
        self.cost = []
        self.rows, self.equalities = [], []
        self.t = self.variable()
        self.q = [self.variable() for _ in cells]
        # Sum of scaled common masses across equally weighted strata.
        self.equalities.append(([(v, 1.) for v in self.q], len(self.q)))
        self.rows.append(([(self.t, -1.)], -1.))
        if floor:
            self.rows.append(([(self.t, floor)], 1.))
        for v, (lo, hi) in zip(self.q, cells):
            self.rows.append(([(self.t, lo), (v, -1.)], 0.))
            self.rows.append(([(self.t, -hi), (v, 1.)], 0.))

    def variable(self, coefficient=0.):
        self.cost.append(coefficient)
        return len(self.cost)-1

    def add_mean(self, q, margins):
        for j, (outcome, mass) in enumerate(margins):
            terms = []
            for value, w in zip(outcome, mass):
                k = self.variable((2*j-1)*value/len(self.q))
                self.rows.append(([(k, 1.), (self.t, -w)], 0.))
                terms.append((k, 1.))
            self.equalities.append((terms+[(q, -1.)], 0.))

    def add_transport(self, q, margins, score):
        (a, s), (b, t) = margins
        table = [[self.variable(score(y-x)/len(self.q)) for y in b] for x in a]
        self.equalities.append(([(k, 1.) for row in table for k in row]+[(q, -1.)], 0.))
        for matrix, mass in [(table, s), (zip(*table), t)]:
            for row, w in zip(matrix, mass):
                self.rows.append(([(k, 1.) for k in row]+[(self.t, -w)], 0.))

    def add_probability(self, q, margins, threshold, inclusive, upper):
        # The min cut of the ordered bipartite threshold graph. A
        # control tail has a nested set of qualifying offer outcomes.
        (a, s), (b, t) = margins
        j = np.searchsorted(b, a+threshold, side="left" if inclusive else "right")
        cum = np.r_[0., t.cumsum()]
        k = self.variable(1/len(self.q))
        self.rows.append(([(k, 1.), (q, -1.)], 0.))
        if upper:
            cut = min(s.sum(), t.sum(), (s.cumsum()-s+cum[-1]-cum[j]).min())
            self.rows.append(([(k, 1.), (self.t, -cut)], 0.))
        else:
            cut = min(s.sum(), t.sum(), (s.sum()-s.cumsum()+cum[j]).min())
            self.rows.append(([(q, 1.), (k, -1.), (self.t, -cut)], 0.))

    def matrix(self, rows):
        data, i, j, rhs = [], [], [], []
        for k, (terms, target) in enumerate(rows):
            rhs.append(target)
            for index, amount in terms:
                i.append(k)
                j.append(index)
                data.append(amount)
        return coo_matrix((data, (i, j)), shape=(len(rows), len(self.cost))).tocsr(), rhs

    def solve(self, upper, target=None):
        sign = -1 if upper else 1
        cost = sign*np.array(self.cost)
        if target is not None:
            self.rows.append((list(enumerate(self.cost)), target))
            cost[:] = 0
            cost[self.t] = 1.
        result = linprog(cost, *self.matrix(self.rows), *self.matrix(self.equalities),
                         method="highs", options={"primal_feasibility_tolerance": 1e-9,
                                                  "dual_feasibility_tolerance": 1e-9})
        if not result.success:
            raise ArithmeticError(result.message)
        return sign*result.fun, 1/result.x[self.t]


def solve(data, cap, cells, floor, upper, threshold=None, inclusive=False,
          target=None, transport=False, fixed=None, accounting=False):
    model = Program(cells, floor)
    if accounting:
        model.equalities = [([(model.t, 1.)], 1.)]
        model.rows.append(([(q, -1.) for q in model.q], -floor*len(cells)))
    elif fixed is not None:
        model.equalities.append(([(model.t, fixed)], 1.))
    for q, arms in zip(model.q, data):
        margins = []
        for z, (y, n, epsilon) in enumerate(arms):
            values, counts = np.unique(y, return_counts=True)
            mass = counts/n
            if epsilon > 0:
                endpoint = cap if bool(z) == upper else 0.
                values, mass = np.r_[values, endpoint], np.r_[mass, epsilon]
                idx = np.argsort(values)
                values, mass = values[idx], mass[idx]
            margins.append((values, mass))
        if transport:
            def score(d):
                if threshold is None:
                    return d
                return float(d >= threshold if inclusive else d > threshold)
            model.add_transport(q, margins, score)
        elif threshold is None:
            model.add_mean(q, margins)
        else:
            model.add_probability(q, margins, threshold, inclusive, upper)
    return model.solve(upper, target)


def verify(sample, text):
    output = {}
    for line in text.splitlines():
        name, scenario, *values = line.split()
        key = name, int(scenario)
        if key in output:
            raise ValueError(f"duplicate answer {key}")
        output[key] = np.array(values, dtype=float)
        if not np.isfinite(output[key]).all():
            raise ValueError(f"nonfinite result {key}")
    compared = 0

    def compare(actual, expected):
        nonlocal compared
        np.testing.assert_allclose(actual, expected, atol=2e-7, rtol=1e-8)
        compared += np.size(expected)

    for j, arms in enumerate(sample):
        compare(output.pop(("rates", j)), [len(y)/n for n, y in arms])
    for scenario in range(9):
        data, cap = prepare(sample, scenario)
        lost = {2: .01, 3: 1., 8: 1.}.get(scenario, 0.)
        floor = .8 if scenario == 8 else 0.
        cells = conditions(data, lost)
        common = np.mean(cells, axis=0)
        common[0] = max(floor, common[0])
        compare(output.pop(("common", scenario)), common)
        if scenario != 4:
            levels = np.mean([[y.sum()/n for y, n, e in g] for g in data], axis=0)
            net = levels[1]-levels[0]
            lo, hi = [solve(data, cap, cells, floor, high, transport=scenario >= 7, accounting=True)[0]
                      for high in [False, True]]
            compare(output.pop(("levels", scenario)), [*levels, lo, hi, net-hi, net-lo])
        for name, d, inclusive in [("mean", None, False), ("positive", 0., False),
                                   ("nonnegative", 0., True), ("fifty", 50., True)]:
            row = output.pop((name, scenario))
            if row.shape != (4,):
                raise ValueError(f"invalid result shape {name} {scenario}")
            for j in (0, 1):
                value, overlap = solve(data, cap, cells, floor, bool(j), d, inclusive,
                                       transport=scenario >= 7)
                compare(row[j], value)
                # The same value can hold for a range of common masses.
                if abs(row[j+2]-overlap) > 1e-7:
                    attainable, overlap = solve(data, cap, cells, floor, bool(j), d, inclusive,
                                                transport=scenario >= 7, fixed=row[j+2])
                    np.testing.assert_allclose(row[j], attainable, atol=2e-7, rtol=1e-8)
                compare(row[j+2], overlap)

        if ("break", scenario) in output:
            rates = np.mean([[len(y)/n for y, n, _ in g] for g in data], axis=0)
            relaxed = conditions(data, 1.)
            required = []
            for d, target in ((None, 0.), (0., .05)):
                _, overlap = solve(data, cap, relaxed, 0., False, d, target=target)
                required.extend(rates-overlap)
            compare(output.pop(("break", scenario)), required)

        if scenario >= 7:
            # For each candidate quantile check the CDF on both sides
            # by optimizing all pairwise transport masses directly.
            for name, q in [("tenth", .1), ("median", .5), ("ninetieth", .9)]:
                row = output.pop((name, scenario))
                for j in (0, 1):
                    value = row[j]
                    if value % 25:
                        raise AssertionError("not on outcome grid")
                    left, _ = solve(data, cap, cells, floor, bool(j), value, True, transport=True)
                    right, _ = solve(data, cap, cells, floor, bool(j), value, False, transport=True)
                    if not 1-left < q <= 1-right+1e-9:
                        raise AssertionError("transport CDF did not cross at quantile")
                    left, _ = solve(data, cap, cells, floor, bool(j), value, True,
                                    transport=True, fixed=row[j+2])
                    right, _ = solve(data, cap, cells, floor, bool(j), value, False,
                                     transport=True, fixed=row[j+2])
                    if not 1-left < q <= 1-right+1e-9:
                        raise AssertionError("quantile witness does not support the breakpoint")
                    compared += 2
    if output:
        raise ValueError(f"unexpected answers {output.keys()}")
    print(f"Compared {compared} results to independent HiGHS linear programs and empirical margins.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    sample = load(args.cache, args.download)
    completed = subprocess.run([str(args.executable.resolve())], input=payload(sample),
                               text=True, check=True, stdout=subprocess.PIPE)
    print(completed.stdout, end="")
    verify(sample, completed.stdout)


if __name__ == "__main__":
    main()
