"""Reference values of the light lost to a transiting planet, by 30-digit quadrature (mpmath).

Writes fixtures/light-reference.txt: lines `k z u1 u2 lost`, the fraction of the star's light that a dark disc
of radius k at distance z takes from a star of quadratic limb darkening. The integral is done the other way
round from the module's: over the planet's own disc, in polar coordinates about its centre, of the star's
brightness where the two discs overlap. Run with: python make_light_reference.py (mpmath 1.3).
"""
import os

import mpmath as mp

mp.mp.dps = 30


def lost(k, z, u1, u2):
    k, z, u1, u2 = map(mp.mpf, (k, z, u1, u2))

    def bright(r2):
        mu = mp.sqrt(max(mp.mpf(0), 1 - r2))
        return 1 - u1 * (1 - mu) - u2 * (1 - mu) ** 2

    def ring(s):  # the circle of radius s about the planet's centre, over the angles where it lies on the star
        if s == 0:
            return mp.mpf(0)
        if z + s <= 1:
            reach = mp.mpf(0)
        else:
            c = (1 - z * z - s * s) / (2 * z * s)
            if c <= -1:
                return mp.mpf(0)
            reach = mp.acos(c)
        # x measured from the far side, with the limb's square root taken out by a square substitution
        width = mp.pi - reach
        f = lambda q: bright(z * z + s * s + 2 * z * s * mp.cos(reach + width * q * q)) * 2 * width * q
        return 2 * s * mp.quad(f, [0, 1])

    points = [mp.mpf(0)]
    if 0 < 1 - z < k:
        points.append(1 - z)
    if 0 < z - 1 < k:
        points = [z - 1]
    points.append(k)
    total = mp.pi * (1 - u1 / 3 - u2 / 6)
    return mp.quad(ring, points) / total


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    lines = ["# k z u1 u2 lost; " + __doc__.split("\n")[0], "# mpmath " + mp.__version__ + ", 30 digits; retrieved by make_light_reference.py"]
    for k in ("0.005", "0.01", "0.1", "0.3"):
        K = mp.mpf(k)
        for z in ("0", K / 2, "0.5", 1 - K - mp.mpf("0.001"), 1 - K / 2, "1", 1 + K / 2):
            for u in (("0.4", "0.26"), ("0.6", "0")):
                lines.append(" ".join([k, mp.nstr(mp.mpf(z), 17), *u, mp.nstr(lost(k, z, *u), 17)]))
    with open(os.path.join(here, "fixtures", "light-reference.txt"), "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
