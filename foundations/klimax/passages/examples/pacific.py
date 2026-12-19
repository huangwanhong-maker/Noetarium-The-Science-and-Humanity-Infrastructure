"""Cross-check finite-record crossings against a complex generating function."""
import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import subprocess

import numpy as np

URL = "https://psl.noaa.gov/data/correlation/nina34.anom.data"
SHA = "5aa1e502be8bb4d63ba7d2ae39d2a3448a8f0f7f712387c99fbe493a92e52f2d"


def load(folder, fetch=False):
    file = folder / "monthly"
    if file.exists():
        data = file.read_bytes()
    elif fetch:
        data = subprocess.check_output(["curl", "-fsSL", "--retry", "2", URL])
    else:
        raise FileNotFoundError("supply monthly or request --fetch")
    a = np.loadtxt(BytesIO(data), skiprows=1, max_rows=78)
    np.testing.assert_array_equal(a[:, 0], np.arange(1948, 2026))
    values = np.rint(100*a[:, 1:].ravel()).astype("<i2")
    if sha256(values.tobytes()).hexdigest() != SHA:
        raise ValueError("1948–2025 data have changed, restore the documented vintage")
    if not file.exists():
        folder.mkdir(parents=True, exist_ok=True)
        file.write_bytes(data)
    return values


def run(binary, values):
    raw = subprocess.check_output([binary], input=" ".join(map(str, values)), text=True)
    result = {}
    for line in raw.splitlines():
        key, kind, index, *x = line.split()
        result[key, int(kind), int(index)] = np.array(x, float)
    return result


def model(train, seasonal):
    counts = np.zeros((12, 6, 6))
    np.add.at(counts, (np.arange(len(train)-1) % 12, train[:-1], train[1:]), 1)
    def normalized(x):
        return x / x.sum(axis=-1, keepdims=True)
    start = normalized(np.bincount(train[::12], minlength=6) + .5)
    pooled = normalized(counts.sum(axis=0) + .05)
    return start, normalized(seasonal*counts + 8*pooled)


def generating(start, transition, record, stride, phase):
    # At most 156 crossings. Evaluate the conditional probability polynomial
    # at 160 roots of unity and invert it, without tracking integer counts.
    roots = np.exp(-2j*np.pi*np.arange(160)/160)
    v = np.zeros((160, 2, 6), dtype=complex)
    v[:, 0] = start
    evidence = 0.
    observed = []
    for t, x in enumerate(record):
        if t:
            v = v @ transition[(t-1) % 12]
        if t % stride == phase or t in (0, len(record)-1):
            v[:, :, np.arange(6) != x] = 0
            if x in (0, 5):
                observed.append(x)
        v[:, 1, 0] += v[:, 0, 0]
        v[:, 0, 0] = 0
        v[:, 0, 5] += roots*v[:, 1, 5]
        v[:, 1, 5] = 0
        scale = v[0].real.sum()
        v /= scale
        evidence += np.log(scale)
    pmf = np.fft.ifft(v.sum(axis=(1, 2))).real[:157]
    return np.count_nonzero(np.diff(observed) == 5), evidence, pmf


def validate(rows, series):
    symbols = np.digitize(series, [-79, -40, 0, 40, 80])
    train, record = symbols[:624], symbols[624:]
    def check(x, ref):
        np.testing.assert_allclose(x, ref, rtol=1e-10, atol=1e-10, equal_nan=False)
    for kind in (0, 1):
        start, transition = model(train, kind)
        brier = []
        for t, x in enumerate(record[:-6]):
            if x in (0, 5):
                continue
            p = np.eye(6)[x]
            label = 2
            for j in range(6):
                a = transition[(t+j) % 12].copy()
                a[[0, 5]] = np.eye(6)[[0, 5]]
                p = p @ a
                new = record[t+j+1]
                if label == 2 and new in (0, 5):
                    label = int(new == 5)
            pred = rows["forecast", kind, t]
            check(pred, [p[0], p[5], p[1:5].sum(), label])
            brier.append(np.sum((pred[:3]-np.eye(3)[label])**2))
        print(f"seasonal={kind}   forecasts={len(brier)}   Brier={np.mean(brier):.6f}")
        for stride in (1, 3, 6, 12):
            sample = []
            for phase in range(stride):
                code = 100*stride + phase
                raw, evidence, pmf = generating(start, transition, record, stride, phase)
                check(rows["law", kind, code], pmf)
                stats = rows["passages", kind, code]
                check(stats[:2], [raw, evidence])
                count = rows["law", kind, code]
                mean = count @ np.arange(len(count))
                check(stats[2:4], [mean, count @ (np.arange(len(count))-mean)**2])
                duration = rows["duration", kind, code]
                check([duration.sum(), rows["entries", kind, code].sum()], [mean, mean])
                check(stats[4], duration @ np.arange(len(record)))
                sample.append([raw, mean])
            print(f"{stride:2d} months   mean observed, reconstructed = {np.mean(sample, axis=0)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    a = load(args.cache, args.fetch)
    validate(run(args.binary.resolve(), a), a)
