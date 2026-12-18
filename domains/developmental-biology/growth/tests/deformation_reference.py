"""Regenerate deformation checks using SciPy fits and explicit deletion."""
import numpy as np
from scipy.interpolate import RBFInterpolator

source = np.array([[0., 0.], [2., .1], [2.4, 1.6], [1., 2.8],
                   [-.3, 1.2], [.8, .8], [1.45, 1.7]])
target = np.array([[.1, -.1], [2.2, .3], [2.8, 2.2], [.7, 3.1],
                   [-.4, .9], [.85, .67], [1.25, 1.55]])
p = np.array([1.09, 1.22])


def fit(a, b):
    return RBFInterpolator(a, b, kernel="thin_plate_spline", smoothing=penalty, degree=1)


def rms(v):
    return np.sqrt(np.mean(np.sum(v * v, axis=1)))


for penalty in (0., .23):
    model = fit(source, target)
    derivatives = []
    for e in np.eye(2) * 1.e-4:
        a, b, c, d = model([p-2*e, p-e, p+e, p+2*e])
        derivatives.append((a - 8*b + 8*c - d) / 1.2e-3)
    loo = []
    for i, x in enumerate(source):
        keep = np.arange(len(source)) != i
        loo.append(target[i] - fit(source[keep], target[keep])([x])[0])
    print("smoothing", penalty, "value", model([p])[0].tolist())
    print("gradient", np.array(derivatives).T.tolist())
    print("residual rms", rms(model(source)-target), "loo rms", rms(np.array(loo)))
