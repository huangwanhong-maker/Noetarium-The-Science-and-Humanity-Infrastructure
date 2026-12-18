"""Compare time reversal with direct Markov products and whole-record reflections."""
import argparse
from itertools import product
from pathlib import Path
import subprocess

import numpy as np
from scipy.special import rel_entr


def ring(program):
    rows = subprocess.check_output([program, "--reference"], text=True).splitlines()
    transition = np.zeros((6, 6))
    for i in range(6):
        transition[i, [(i-1) % 6, i, (i+1) % 6]] = [.1, .15, .75]
    labels = np.array([0, 0, 1, 0, 1, 1])
    pi = np.full(6, 1/6)
    checked = 0
    runs = {}
    for line in rows:
        label, a, b, c, *values = line.split()
        if label != "ring":
            raise ValueError("malformed ring record")
        noise, lag, size = float(a), int(b), int(c)
        emission = np.where(labels[:, None] == [0, 1], 1-noise, noise)
        kernel = np.linalg.matrix_power(transition, lag)
        # Independently sum hidden paths for every possible recorded sequence.
        probs = np.empty(2**size)
        for index, word in enumerate(product(range(2), repeat=size)):
            backward = emission[:, word[-1]]
            for letter in reversed(word[:-1]):
                backward = emission[:, letter] * (kernel @ backward)
            probs[index] = pi @ backward
        rev = probs.reshape([2]*size).T.ravel()
        full = (size-1)*lag*np.sum(rel_entr(transition/6, transition.T/6))
        sampled = (size-1)*np.sum(rel_entr(kernel/6, kernel.T/6))
        kl = rel_entr(probs, rev).sum()
        triangular = .5 * ((probs-rev)**2/(probs+rev)).sum()
        expected = np.r_[full, sampled, kl, triangular, probs]
        np.testing.assert_allclose(np.array(values, float), expected, atol=1e-13, rtol=1e-12)
        checked += len(expected)
        runs[noise, lag, size] = np.array(values, float)
    if len(runs) != 72:
        raise ValueError("expected all ring cases")
    return runs, checked


def empirical(blocks, k, lag, flips):
    n = 3**k
    powers = 3**np.arange(k-1, -1, -1)
    counts = []
    for y in blocks:
        rows = np.lib.stride_tricks.sliding_window_view(y, 1+lag*(k-1))[:, ::lag]
        counts.append(np.bincount(rows @ powers, minlength=n))
    counts = np.array(counts)
    backwards = np.arange(n).reshape([3]*k).T.ravel()
    observed = counts.sum(axis=0)
    p = observed / observed.sum()
    q = p[backwards]
    kl = rel_entr(p, q).sum()
    js = rel_entr(p, (p+q)/2).sum()
    tv = abs(p-q).sum()/2
    missing = p[q == 0].sum()
    peak = np.argmax(observed-observed[backwards])
    audit = [k, lag, observed.sum(), kl, js, tv, missing,
             peak, observed[peak], observed[backwards[peak]]]
    # Reflect whole count tables and pool directly under every orientation.
    informative = ((observed+observed[backwards] > 0) & (backwards > np.arange(n)))
    base = observed[informative]
    other = observed[backwards][informative]
    swaps = (counts[:, backwards]-counts)[:, informative]
    all_scores = []
    for batch in np.array_split(flips, 32):
        forward = base + batch @ swaps
        reverse = base + other - forward
        all_scores.append((((forward-reverse)**2/(base+other)).sum(axis=1))/observed.sum())
    return audit, np.concatenate(all_scores)


def rain(program, source):
    from rain_reference import read
    totals, _ = read(source)
    days = np.arange("2009-01-01", "2027-01-01", dtype="datetime64[Y]").astype("datetime64[h]")
    years = np.split(totals, (days[1:-1]-days[0]).astype(int))
    text = "\n".join(f"{len(y)} " + " ".join(map(str, y)) for y in years)
    results = iter(subprocess.check_output([program, "--rain"], input=text, text=True).splitlines())

    def parse(tag):
        field, *values = next(results).split()
        if field != tag:
            raise ValueError(f"expected {tag}, read {field}")
        return np.array(values, float)

    blocks = [np.digitize(y, [1, 10]) for y in years]
    flips = (np.arange(2**16)[:, None] >> np.arange(17)) & 1
    audits, samples = [], []
    for length, lag in product((2, 4, 6), (1, 3, 12)):
        audit = parse("case")
        expected, scores = empirical(blocks, length, lag, flips)
        np.testing.assert_allclose(audit, expected, atol=1e-13, rtol=1e-12)
        audits.append(audit)
        samples.append(scores)
    samples = np.array(samples).T
    means = samples.mean(axis=0)
    normalized = samples/means
    peaks = normalized.max(axis=1)
    p = (normalized >= normalized[0]-1e-12).mean(axis=0)
    adjusted = (peaks[:, None] >= normalized[0]-1e-12).mean(axis=0)
    expected = np.array([samples[0], means, p, adjusted]).T
    tests = np.array([parse("test") for _ in audits])
    np.testing.assert_allclose(tests, expected, atol=1e-13, rtol=1e-12)
    np.testing.assert_array_equal(parse("family"), [len(flips), adjusted.min()])
    if next(results, None) is not None:
        raise ValueError("unexpected extra lines")
    return np.column_stack([audits, tests])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program", type=Path)
    parser.add_argument("--rain", type=Path)
    args = parser.parse_args()
    program = args.program.resolve()
    rings, checked = ring(program)
    print(f"{checked} independent values on the six-state ring")
    print("width  full   noiseless   12% error   stride 2   stride 4")
    for k in range(2, 9):
        scores = [rings[0, 1, k][0]] + [rings[e, stride, k][2]
                                       for e, stride in [(0, 1), (.12, 1), (0, 2), (0, 4)]]
        print(k, " ".join(f"{x/(k-1):.7g}" for x in scores))
    if args.rain:
        print("length lag total KL JS variation missing code forward reverse score mean p adjusted")
        for row in rain(program, args.rain):
            print(" ".join(f"{x:.8g}" for x in row))
