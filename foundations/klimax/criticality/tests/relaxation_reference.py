"""Independent branching-process and lag regression check with NumPy and SciPy."""
import io
import subprocess
import sys

import numpy as np
from scipy.optimize import least_squares


def slopes(data, k, axis):
    windows = np.lib.stride_tricks.sliding_window_view(data, k + 1, axis=-1)
    centered = windows - windows.mean(axis=axis, keepdims=True)
    pairs = centered.reshape(-1, k + 1)
    return np.linalg.lstsq(pairs[:, :1], pairs[:, 1:], rcond=None)[0][0]


def estimate(data, k, axis):
    y = slopes(data, k, axis)

    def error(x):
        return x[1] * x[0]**np.arange(k) - y

    result = least_squares(error, [.9, y[0]], bounds=([0, 0], [1, np.inf]),
                           ftol=1e-14, xtol=1e-14, gtol=1e-14)
    return [*result.x, np.sqrt(np.mean(result.fun**2)), *y]


def one_run(data, k, axis):
    value = estimate(data, k, axis)
    m = np.array([estimate(np.delete(data, i, axis=0), k, axis)[0] for i in range(len(data))])
    error = -1 if max(m.max(), value[0]) >= 1 - 1e-10 else m.std() * np.sqrt(len(m) - 1)
    return np.insert(value, 3, error)


def generate(seed=9471, multiplier=.91, detection=.12, runs=32, length=512):
    # Poisson offspring plus a time-dependent immigration rate.
    rng = np.random.default_rng(seed)
    total = np.zeros(runs, dtype=int)
    samples = []
    for t in range(-120, length):
        rate = 8 + 6 * np.cos(t / 23)
        total = rng.poisson(multiplier * total + rate)
        if t >= 0:
            samples.append(total.copy())
    return rng.binomial(np.array(samples).T, detection)


def main(program):
    data, k = generate(), 12
    buf = io.StringIO()
    print(*data.shape, k, 1, file=buf)
    np.savetxt(buf, data, fmt="%d")
    output = subprocess.check_output([program, "--reference"], input=buf.getvalue(), text=True)
    computed = np.loadtxt(io.StringIO(output))
    expected = np.array([one_run(data, k, axis) for axis in ((0, 1), 1, 0)])
    np.testing.assert_allclose(computed[:, 4:], expected[:, 4:], atol=1e-13, rtol=1e-12)
    np.testing.assert_allclose(computed[:, :4], expected[:, :4], atol=2e-7, rtol=1e-6)
    for label, result in zip(("Pooled", "Per trial", "Per time"), computed):
        m, amp, residual, se, first = result[:5]
        print(f"{label:10} slope {first:.6f}   multiplier {m:.6f}   amplitude {amp:.6f}"
              f"   residual {residual:.6f}   jackknife SE {se:.6f}")


if __name__ == "__main__":
    main(sys.argv[1])
