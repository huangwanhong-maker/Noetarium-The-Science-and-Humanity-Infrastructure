"""Independent SciPy check of the nonstationary maximum likelihood fit."""
import numpy as np
from scipy.optimize import minimize
from scipy.stats import genextreme, gumbel_r

i = np.arange(120)
x = (i % 10 - 4.5) / 3
p = ((i * 47) % 121 + .5) / 121
y = genextreme.ppf(p, -.12, loc=50 + 3 * x, scale=8 * np.exp(.07 * x))


def objective(t):
    # SciPy parameterizes the shape with the opposite sign.
    m, s, b, c, shape = t
    return -genextreme.logpdf(y, -shape, loc=m + b * x, scale=s * np.exp(x * c)).sum()


fit = minimize(objective, [50, 8, 3, .07, .12], method="Nelder-Mead",
               options={"maxiter": 6000, "xatol": 5e-9, "fatol": 1e-11})
if not fit.success:
    raise RuntimeError(fit.message)
print(*fit.x, fit.fun)
print(*gumbel_r.fit(y))
