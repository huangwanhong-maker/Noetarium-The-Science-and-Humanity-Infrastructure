"""Independent SPI calibration and exceedance transforms with SciPy."""
import numpy as np
from scipy.stats import gamma, norm


def reference(totals):
    p = np.asarray(totals)
    shape, _, scale = gamma.fit(p[p > 0], floc=0)
    mass = np.mean(p == 0)
    print("shape, scale, zero fraction", shape, scale, mass)
    for x in (0, 15, 40, 80, 400):
        cdf = mass / 2 if x == 0 else mass + (1 - mass) * gamma.cdf(x, shape, scale=scale)
        print(x, norm.ppf(cdf.clip(1e-12, 1-1e-12)))


if __name__ == "__main__":
    reference([0, 0, 4, 19, 30, 22, 18, 60, 51, 21, 45, 31, 92])
    rain = np.array([(i * 17 + (i // 12)**2) % 59 for i in range(42 * 12)])
    rolling = np.convolve(rain, np.ones(3), mode="valid")
    for month in [1, 2, 4, 12]:
        idx = np.arange(2, len(rain))
        subset = rolling[(idx % 12 == month - 1) & (idx < 40 * 12)]
        shape, _, scale = gamma.fit(subset[subset > 0], floc=0)
        x = rolling[idx == 41 * 12 + month - 1][0]
        print(month, x, shape, scale, norm.ppf(gamma.cdf(x, shape, scale=scale)))
