"""Optional independent numerical references for the C++ checks. Run with NumPy."""
from itertools import combinations, product

import numpy as np

heights = np.array([20, 10, 8, 4, 12])
counts = np.histogram(heights, [2, 5, 10, 20, np.inf])[0]
p = counts / counts.sum()
print("canopy heights", heights.mean(), heights.std(),
      np.quantile(heights, [0, .25, .5, .75, .95, 1]))
print("layers", counts, -p @ np.log(p), np.exp(-p @ np.log(p)))

# Exhaustive finite population. Each row is one plot-equivalent unit (0.25 ha).
truth = [np.array([[12, 13], [22, 25], [31, 34], [42, 47]]),
         np.array([[4, 7], [10, 9], [19, 24], [42, 46], [18, 21]])]
maps = [np.array([[10, 12], [20, 21], [30, 31], [40, 48]]),
        np.array([[3, 4], [8, 8], [20, 21], [40, 42], [15, 17]])]
selected = [[0, 2], [0, 1, 4]]
contrast = np.array([[1, 0], [0, 1], [-1, 1]])


def totals(sample, prediction):
    """Return opening, closing and change, and their estimated covariance."""
    total = np.zeros(2)
    cov = np.zeros((2, 2))
    for y, x, ids in zip(truth, prediction, sample):
        n, N = len(ids), len(x)
        residual = (y - x)[list(ids)]
        total += x.sum(axis=0) + N * residual.mean(axis=0)
        cov += (N - n) * N / n * np.cov(residual.T)
    return .25 * contrast @ total, .25**2 * contrast @ cov @ contrast.T


for mode, predictions in (("direct", [np.zeros_like(x) for x in maps]), ("assisted", maps)):
    estimate, covariance = totals(selected, predictions)
    print(mode, "sample totals", estimate, "SE", np.sqrt(np.diag(covariance)),
          "opening-closing covariance", covariance[0, 1])
    designs = product(combinations(range(4), 2), combinations(range(5), 3))
    values, variances = zip(*(totals(sample, predictions) for sample in designs))
    exact = .25 * contrast @ np.vstack(truth).sum(axis=0)
    actual = np.cov(np.array(values).T, ddof=0)
    print(mode, len(values), "samples, true totals", exact, "variance", np.diag(actual))
    np.testing.assert_allclose(np.mean(values, axis=0), exact)
    np.testing.assert_allclose(np.mean(variances, axis=0), actual, atol=1e-12)

# Balanced intercept-only area model, equal direct sampling variances D=1.
# The REML estimate of A is max(0, unbiased variance of direct means - D).
means = np.array([10., 14., 20., 22., 34.])
A = max(0., means.var(ddof=1) - 1)
gamma = A / (A + 1)
print("between-region variance", A, "shrinkage", gamma,
      "predicted means", gamma * means + (1 - gamma) * means.mean())

# Synthetic training plots, four blocks, each row = H95, cover, biomass Mg/ha.
training = np.array([
    [7, .25, 10], [10, .4, 22], [15, .5, 39], [20, .75, 86],
    [9, .3, 11], [16, .6, 38], [21, .55, 52], [24, .8, 91],
    [10, .25, 19], [17, .6, 64], [22, .65, 100], [26, .85, 167],
    [8, .45, 14], [11, .5, 28], [14, .45, 37], [25, .7, 100],
])
external = np.array([[11, .45, 24], [13, .6, 39], [30, .85, 182], [6, .2, 4]])


def design(data):
    return np.column_stack([np.ones(len(data)), np.log(data[:, :2])])


def predict(train, test):
    x = design(train)
    y = np.log(train[:, 2])
    beta = np.linalg.lstsq(x, y, rcond=None)[0]
    smear = np.exp(y - x @ beta).mean()
    return beta, smear, smear * np.exp(design(test) @ beta)


def errors(deviation):
    return deviation.mean(), np.abs(deviation).mean(), np.sqrt(np.mean(deviation**2))


np.set_printoptions(precision=14)
coefficients, correction, predictions = predict(training, external)
print("log coefficients", coefficients, "smear", correction)
print("external mean predictions", predictions, "bias, MAE, RMSE", errors(predictions - external[:, 2]))
blocks = np.arange(len(training)) // 4
heldout = np.zeros(len(training))
for block in np.unique(blocks):
    test = blocks == block
    heldout[test] = predict(training[~test], training[test])[2]
print("block CV", heldout, "bias, MAE, RMSE", errors(heldout - training[:, 2]))
