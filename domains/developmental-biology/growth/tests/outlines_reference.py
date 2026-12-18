"""PyEFD 1.7.0 and independent Gauss quadrature on the original edges."""
import numpy as np
from pyefd import calculate_dc_coefficients, elliptic_fourier_descriptors

p = np.array([[0., 0.], [.36, .31], [1.4, .78], [.81, 1.2], [1.2, 1.7],
              [0., 3.4], [-.82, 1.7], [-.65, 1.34], [-1.2, .71], [-.31, .33], [0., 0.]])
dc = np.array(calculate_dc_coefficients(p))
coeff = elliptic_fourier_descriptors(p, order=6, normalize=False)
print("center", dc.tolist())
for row in coeff:
    print(row.tolist())


def evaluate(t):
    phase = 2. * np.pi * np.outer(t, np.arange(1, 7))
    return dc + np.cos(phase) @ coeff[:, 0::2] + np.sin(phase) @ coeff[:, 1::2]


dt = np.linalg.norm(np.diff(p, axis=0), axis=1)
dt /= dt.sum()
nodes, weights = np.polynomial.legendre.leggauss(40)
rms = mismatch = t0 = 0.
for i, step in enumerate(dt):
    s = .5 * (1. + nodes[:, None])
    arc = t0 + s[:, 0] * step
    t0 += step
    reference = p[i] * (1. - s) + p[i+1] * s
    y = evaluate(arc)
    reflected = evaluate(-arc) * [-1., 1.]
    rms += .5 * step * (weights @ np.sum((reference-y)**2, axis=1))
    mismatch += .5 * step * (weights @ np.sum((reflected-y)**2, axis=1))
print("reconstruction", np.sqrt(rms), "asymmetry", np.sqrt(mismatch)/3.4)
