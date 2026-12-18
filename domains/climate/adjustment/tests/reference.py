"""Type-7 empirical transfer checks using SciPy ranks and NumPy quantiles."""
import numpy as np
from scipy.stats import rankdata

obs = np.array([1., 3., 12., 14., 24.])
hist = np.array([-2., 7., 10., 29.])
future = np.array([20., 7., 18., 25., 0., 7., 8., 34.])
p = (rankdata(future) - 1) / (len(future) - 1)
print("temperature QDM", future + np.quantile(obs, p) - np.quantile(hist, p))
print("temperature QM", np.quantile(obs, np.interp(future, hist, np.linspace(0, 1, len(hist)))))

obs = np.array([0., 1.2, 4., 8., 3., 5., 15., 0.])
hist = np.array([0., 1.1, 6., 3., 2., 12., .4, 0.])
future = np.array([3., 0., 0., 2., .25, 14., .6, 4.])
rate = lambda x: np.mean(x >= 1)
count = round(len(future) * (rate(obs) + rate(future) - rate(hist)))
p = np.linspace(0, 1, count)
q = lambda x: np.quantile(x[x >= 1], p)
result = np.zeros_like(future)
result[np.argsort(future)[-count:]] = np.maximum(1, q(obs) * q(future) / q(hist))
print("conditional rain QDM", result)
