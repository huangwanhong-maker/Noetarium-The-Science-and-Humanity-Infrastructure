"""Independent CO-only split-error fit to Table 1 of Noterdaeme et al. (2011)."""
from pathlib import Path
import numpy as np
from scipy.optimize import brentq, minimize_scalar

data = Path(__file__).with_name("co-temperatures.csv")
z, t, low, high = np.loadtxt(data, skiprows=1, usecols=[1, 2, 3, 4], delimiter=",").T


def chi(beta):
    d = 2.7255 * np.exp((1 - beta) * np.log1p(z)) - t
    return np.sum((d / np.where(d > 0, high, low))**2)


b = minimize_scalar(chi, bracket=(-.2, .2), tol=1e-11).x
left, right = [brentq(lambda x: chi(x) - chi(b) - 1, b, end) for end in (-.5, .5)]
print(b, left, right, chi(b))
