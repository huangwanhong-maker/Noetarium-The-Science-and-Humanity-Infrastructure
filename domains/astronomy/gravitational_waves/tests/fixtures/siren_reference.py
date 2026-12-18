"""Independent redshift-space bright-siren integration with Astropy 7.0 and SciPy 1.15."""
from pathlib import Path
import sys

import numpy as np
from astropy.cosmology import LambdaCDM
from scipy.integrate import cumulative_trapezoid, quad
from scipy.special import ndtr

C = 299792.458
Z_MAX = .45
GAIN = [(.965, .35), (1.04, .65)]
EVENTS = [(30200., 2100., 410.), (49200., 2400., 790.)]


def reference(h0, gain):
    universe = LambdaCDM(H0=h0, Om0=.31, Ode0=.61, Tcmb0=0.)

    def distance(z):
        return universe.luminosity_distance(z).value / gain

    def rate(z):
        return universe.differential_comoving_volume(z).value * (1 + z)**.7

    def available(z):
        return rate(z) * np.exp(-1.5*z)

    def integral(f):
        return quad(f, 0., Z_MAX, epsabs=0., epsrel=3e-11, points=[.1, .16])[0]

    detected = integral(lambda z: available(z) * ndtr(np.log(850 / distance(z)) / .2))
    likelihood = 1.
    for velocity, sd, observation in EVENTS:
        def event(z):
            gw = np.log(distance(z) / observation) / .2
            host = (velocity - z*C) / sd
            return available(z) * np.exp(-.5*(gw*gw + host*host))
        likelihood *= integral(event) / detected
    return likelihood, detected / integral(rate)


def main():
    grid = np.array([40., 45., 53., 62., 69., 75., 81., 90., 105., 115.])
    rows = []
    for h in grid:
        a, b = [reference(h, gain) for gain, _ in GAIN]
        rows.append([h, (GAIN[0][1]*a[0] + GAIN[1][1]*b[0])/h, a[1], b[1]])
    output = np.array(rows)
    output[:, 1] /= np.trapezoid(output[:, 1], grid)
    np.savetxt(Path(__file__).with_name("siren_reference.txt"), output, fmt="%.16g")
    if len(sys.argv) > 1:
        # The Euclidean volume factors and the distance-squared interim
        # prior cancel for this sample. Compute the direct convolution.
        distance = np.loadtxt(sys.argv[1])
        h = np.linspace(20., 160., 1401)
        probability = np.array([np.mean(np.exp(-.5*((x*distance-3017.)/166.)**2))/x for x in h])
        cumulative = cumulative_trapezoid(probability, h, initial=0)
        cumulative /= cumulative[-1]
        intervals = np.diff(cumulative)
        order = np.argsort(-intervals)
        region = order[:1+np.searchsorted(np.cumsum(intervals[order]), .683)]
        centers = (h[1:]+h[:-1])/2
        print("GW170817 mode, quantiles and highest-density region edges",
              h[np.argmax(probability)], np.interp([.16, .5, .84], cumulative, h),
              centers[region].min(), centers[region].max())


if __name__ == "__main__":
    main()
