"""Independent scene and time integral references for check_thermal.cpp.

Python 3, NumPy and SciPy. Rays intersect the first visible surface. Numerical
quadrature integrates piecewise temperatures without the C++ envelope formula.
"""

import math

import numpy as np
from scipy.constants import Stefan_Boltzmann
from scipy.integrate import quad


def surface(angle, covered):
    # Cross-sectional ray from offset +4 m, z=1.5. Walls at +10 and -8.
    # The component parallel to an infinite street leaves intersections unchanged.
    dx, dz = math.sin(angle), math.cos(angle)
    hits = [(math.inf, 0)]
    if dz < 0:
        hits.append((-1.5 / dz, 1))
    for side, x, height in [(2, 10, 20), (3, -8, 8)]:
        if dx and (x - 4) / dx > 0:
            distance = (x - 4) / dx
            if 0 <= 1.5 + dz * distance <= height:
                hits.append((distance, side))
    if covered and dz > 0:
        distance = (4 - 1.5) / dz
        if 1 <= 4 + dx * distance <= 6:
            hits.append((distance, 4))
    return min(hits)[1]


def solid_angles(covered):
    # Locate changes of visible surface by ray tracing, then refine by bisection.
    bins = np.linspace(-math.pi, math.pi, 1025)
    weights = np.zeros(5)
    for lo, hi in zip(bins[:-1], bins[1:]):
        left, right = surface(lo, covered), surface(hi, covered)
        a, b = lo, hi
        if left != right:
            for _ in range(50):
                middle = (a + b) / 2
                if surface(middle, covered) == left:
                    a = middle
                else:
                    b = middle
        weights[left] += a - lo
        weights[right] += hi - a
    return weights / (2 * math.pi)


def radiation(covered):
    v = solid_angles(covered)
    assert np.isclose(sum(v), 1)
    sw = v @ [125, 110, 65, 50, 20]
    if covered:
        sw += .1 * ((solid_angles(False) - v) @ [125, 110, 65, 50, 0])
    lw = v @ [360, 540, 475, 445, 470]
    # A beam from the south at 60 degrees above horizontal, on an isotropic sphere.
    beam = .1 if surface(-math.pi / 6, covered) == 4 else 1
    projected = quad(lambda x: math.cos(x) * math.sin(x) / 2, 0, math.pi / 2)[0]
    sw += projected * 850 * beam
    print("covered", covered, "views", v)
    print("incident SW and LW", sw, lw)
    print("day and night equivalent C",
          ((.70 * sw / .97 + lw) / Stefan_Boltzmann) ** .25 - 273.15,
          (lw / Stefan_Boltzmann) ** .25 - 273.15)


def service():
    # Baseline 24 -> 39, alternative 36 -> 26, base 30, 17 occupants, 90 minutes.
    def excess(t):
        return max(24 + 15 * t - 30, 0) - max(36 - 10 * t - 30, 0)

    def integrate(f):
        return 17 * 1.5 * quad(f, 0, 1, epsabs=1e-11, epsrel=1e-11)[0]

    print("paired cooling and warming", integrate(lambda t: max(25 * t - 12, 0)),
          integrate(lambda t: max(12 - 25 * t, 0)))
    print("avoided and added excess", integrate(lambda t: max(excess(t), 0)),
          integrate(lambda t: max(-excess(t), 0)))


if __name__ == "__main__":
    np.set_printoptions(precision=14)
    radiation(False)
    radiation(True)
    service()
