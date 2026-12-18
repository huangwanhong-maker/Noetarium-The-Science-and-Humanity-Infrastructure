"""Rijke tube replay. Check the reference, predictions and lead-time audit."""

import argparse
import hashlib
from pathlib import Path
import subprocess

import numpy as np
from scipy.special import gammaln, logsumexp

REV = "d56b5df879efbd557dad38aca1281cd00dc404c9"
PREFIX = (f"https://raw.githubusercontent.com/ThomasMBury/deep-early-warnings-pnas/{REV}"
          "/test_empirical/thermoacoustic/data/thermo_experiments/")
SUBDIR = {"fixed": "quasi_static_experiments/", "ramp": "Rate%20dependent%20transitions/pressure%20data/"}
DIGESTS = {
    "fixed/1.txt": "125dcab342b154420349576816736a507fd069872388edaf6336396cd2a7c597",
    "fixed/2.txt": "7d27a3a92fe114ee13931d83fc9198fbc03968140853ef73e1a214d3430f1d7f",
    "fixed/3.txt": "417a4e987adbb55d1d1c8582a15690491c801f96a269745cf3b52961d532aa2f",
    "fixed/4.txt": "3151b1659ef87d076aaa654e7fdd69468ccb45ca0a7ce388579671bceb8b11b9",
    "fixed/5.txt": "69778ac14d893c4232539d9f0eebb13b69effd70f263048ac118a8f371043159",
    "fixed/6.txt": "9b928910f9ed89cca967bb051e5677e1b59ebc8d025f2dedb40c90e3e29dcc9d",
    "fixed/7.txt": "256e9ce060634a794e1983ae752a0c3a779877c75583d9b1a545cf2e10c021c0",
    "fixed/8.txt": "2d357092e6bfb9b8b4934af459e24ea3b87cf76945139be42f0b1ff2ee96f1cc",
    "fixed/9.txt": "4f8196e48ec92a1a413b3db75bd0fd2f138f9f72bfe8d2350b93786148d1d27b",
    "fixed/10.txt": "1ddb5ea6a1ed59c94c606960cfa6ed537881038d9cf011a42baf91aebe447485",
    "ramp/1.txt": "5d4f7e5fbf8a70a848a31a744f2dbbac366d0a5514649c199c133303b033ed93",
    "ramp/6.txt": "61532c330ea068aa85be4da258a966b6ab4d41c1485ab223cf1469ec42bd5958",
    "ramp/7.txt": "f3b6cf8ae3251a03bc5f81eadab2fb62bf0bf58220b8c04cb6428daa51f4bc50",
    "ramp/8.txt": "21a10fb6292cf1874234d784af367102ccb4b1355068a0f4dd385f55a92f936f",
    "ramp/9.txt": "55f1b9ebadc2128508665a293c118a6a3850bec2eec9c6afb2020ae160c0bc74",
    "ramp/10.txt": "77f9f4166facfb822fee473e267d32b93f2d03aef22319a983e2c7a9f505bd02",
    "ramp/11.txt": "0d3b851c428dcca84e8366143385dea6cfb0b141b073f7528af47423f65b9881",
    "ramp/12.txt": "8b8631d75c3a9b8dfebbfcc15116b37e684ded2cc5c467e8188d13d88cf4cc5f",
    "ramp/13.txt": "986e38c19cce188c808e0ab6e4281d88e25a9886cde083bf5509da54d9e108eb",
    "ramp/14.txt": "d37b41c1c790702d7afddc1a1170f7d70910ee5f632c53d064bea36b5ae26932",
    "ramp/15.txt": "31944f6b53f1c7602c1521a9516ad9254057886d26afd0bfeb5223dbdb9d9eb8",
    "ramp/16.txt": "aa85ad45174b91ebe545ea81bfdd27e35347af832ce0a8687b2314eb7c0bebd2",
    "ramp/17.txt": "c049af745dec4e0653304a75d955b3d80626f97521f67f7a9bf359fee4ed5606"
}


def pressure(root, name, fetch):
    path = root / name
    if not path.exists():
        if not fetch:
            raise FileNotFoundError(f"Missing {path}, use --fetch to download the records")
        path.parent.mkdir(parents=True, exist_ok=True)
        kind, filename = name.split("/")
        url = PREFIX + SUBDIR[kind] + filename
        partial = path.with_suffix(".partial")
        subprocess.run(["curl", "--fail", "-sSL", "--retry", "2", "--max-time", "150",
                        url, "-o", partial], check=True)
        if hashlib.sha256(partial.read_bytes()).hexdigest() != DIGESTS[name]:
            raise ValueError(f"Digest mismatch for {url}")
        partial.replace(path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != DIGESTS[name]:
        raise ValueError(f"Unexpected pressure file {path}")
    t, voltage = np.loadtxt(path, unpack=True)
    if len(t) % 500 or not np.isfinite(voltage).all():
        raise ValueError("Bad pressure layout")
    np.testing.assert_allclose(t-t[0], np.arange(len(t))/10000, atol=2e-6, rtol=0)
    return (voltage.reshape(-1, 500)*(1000/.2175)).std(axis=1)


def load(root, fetch=False):
    return {(p.parent.name, int(p.stem)): pressure(root, str(p.as_posix()), fetch)
            for p in map(Path, DIGESTS)}


def run(binary, records):
    src = "".join(f"{kind} {i} {len(row)}\n" + " ".join(map(str, row)) + "\n"
                  for (kind, i), row in records.items())
    ret = subprocess.run([binary, "--detail"], text=True, input=src, stdout=subprocess.PIPE, check=True)
    thresholds, paths, results = {}, {}, {}
    for line in ret.stdout.splitlines():
        record, kind, idx, *fields = line.split()
        key = (kind, int(idx))
        if record == "case":
            key += (fields[0], int(fields[1]), int(fields[2]))
            results[key] = tuple(map(int, fields[3:]))
        elif record == "cutoff":
            thresholds[key] = list(map(float, fields))
        elif record == "path":
            paths.setdefault(key, []).append(list(map(float, fields)))
        else:
            raise ValueError(f"Bad record {record}")
    return thresholds, {k: np.asarray(v) for k, v in paths.items()}, results


def paths_reference(y):
    # Weighted normal equations, with the ridge added to a fresh
    # precision matrix each time. Density uses the univariate t law.
    n = len(y)-1
    x = np.column_stack([np.ones(n), y[:-1]])
    decay = np.array([1., .95, .8])
    stats = np.zeros((3, 3, 3))
    mass = np.zeros(3)
    logw = np.full(3, -np.log(3.))
    terms, maximum = [], []
    for i, (row, v) in enumerate(zip(x, y[1:])):
        inv = np.linalg.inv(stats[:, :2, :2] + .04*np.eye(2))
        rhs = stats[:, :2, 2]
        mu = np.einsum("i,aij,aj->a", row, inv, rhs)
        h = np.einsum("i,aij,j->a", row, inv, row)
        dev = stats[:, 2, 2] - np.einsum("ai,aij,aj->a", rhs, inv, rhs)
        df = 4 + mass
        s2 = (1+h)*(.01+dev)/df
        ll = (gammaln((df+1)/2) - gammaln(df/2) - .5*np.log(np.pi*df*s2)
              - (df+1)/2*np.log1p((v-mu)**2/(df*s2)))
        step = logsumexp(logw + ll)
        terms.append(step)
        logw = np.log(.99*np.exp(logw + ll - step)+.01/3)
        a = np.r_[row, v]
        stats = stats*decay[:, None, None] + np.outer(a, a)
        mass = mass*decay+1
        # Refit the null on each complete prefix by SVD least squares.
        design, response = x[:i+1], y[1:i+2]
        beta = np.linalg.lstsq(design, response, rcond=None)[0]
        rss = np.sum((response-design @ beta)**2)
        variance = max(.01**2, rss/(i+1))
        maximum.append(-.5*((i+1)*np.log(2*np.pi*variance)+rss/variance))
    total = np.cumsum(terms)
    evidence = total - maximum
    return np.column_stack([terms, total, evidence, np.maximum.accumulate(np.maximum(evidence, 0))])


def triggers(values, start, high, low, required):
    # Work with times of individual exceedances instead of a state machine.
    times = []
    for idx in range(start+required-1, len(values)):
        first = idx+1-required
        if not np.all(values[first:idx+1] > high):
            continue
        if times:
            # Stored times are one-based. Ten readings after an issue
            # are skipped and at least one reset must have been observed.
            if first < times[-1]+10 or not np.any(values[times[-1]:first] <= low):
                continue
        times.append(idx+1)
    return times


def verify(records, thresholds, paths, results):
    rel = {k: np.log(v/np.mean(v[:5])) for k, v in records.items()}
    worst = np.zeros(4)
    count = 0
    for key, signal in records.items():
        control = [np.max(y[5:]) for k, y in rel.items() if k != key and k[0] == "fixed"]
        cutoff = max(control)
        np.testing.assert_allclose(thresholds[key], [cutoff, 1/(len(control)+1)], atol=1e-13, rtol=0)
        reference = paths_reference(np.log(signal))
        trace = paths[key]
        np.testing.assert_allclose(trace[:, :3], np.column_stack([np.arange(2, len(signal)+1),
                                                                 signal[1:], rel[key][1:]]), atol=1e-12, rtol=0)
        worst = np.maximum(worst, np.max(abs(trace[:, 3:] - reference), axis=0))
        np.testing.assert_allclose(trace[:, 3:], reference, atol=2e-6, rtol=0)
        count += len(trace)
        high = signal > 100
        onset = np.flatnonzero(high[:-1] & high[1:])
        if (len(onset) > 0) != (key[0] == "ramp"):
            raise ValueError(f"Unexpected event label {key}")
        event = int(len(onset) > 0)
        end = onset[0] if event else len(signal)
        policies = {"level": triggers(rel[key], 5, cutoff, cutoff/2, 2),
                    "change": triggers(np.r_[0., reference[:, 2]], 1, np.log(20.), 0., 1)}
        for method, alarms in policies.items():
            times = [t for t in alarms if t <= end]
            for low, high in ((2, 40), (10, 40), (2, 200)):
                leads = [end-t for t in times if event and low <= end-t <= high]
                early = sum(end-t >= high and (not event or end-t != high) for t in times)
                duplicate = max(0, len(leads)-1)
                censored = len(times)-early-len(leads)
                expected = (end, event, len(times), times[0] if times else 0,
                            max(leads, default=0), early, duplicate, censored, event-int(bool(leads)))
                idx = key + (method, low, high)
                if expected != results[idx]:
                    raise ValueError(f"Episode mismatch at {idx}: {expected} vs {results[idx]}")
    print(f"Verified {count} prefix scores, maximum absolute discrepancies", worst)
    for kind in ("fixed", "ramp"):
        for low, high in ((2, 40), (10, 40), (2, 200)):
            for method in ("level", "change"):
                rows = np.array([v for k, v in results.items() if k[0] == kind and k[2:] == (method, low, high)])
                hits = rows[:, 4] > 0
                print(kind, method, low, high, "issues", sum(rows[:, 2]), "hits", sum(hits),
                      "false", sum(rows[:, 5]), "duplicates", sum(rows[:, 6]), "censored", sum(rows[:, 7]))
    print("ID, onset in s, first issue in s and timely lead in s (zero when absent) for each rule")
    for kind, i in records:
        if kind != "ramp":
            continue
        x, y = (results[kind, i, name, 2, 40] for name in ("level", "change"))
        print(i, *(round(t/20, 2) for t in (x[0], x[3], x[4], y[3], y[4])))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("binary", type=Path)
    ap.add_argument("cache", type=Path)
    ap.add_argument("--fetch", action="store_true")
    args = ap.parse_args()
    data = load(args.cache, args.fetch)
    verify(data, *run(args.binary.resolve(), data))


if __name__ == "__main__":
    main()
