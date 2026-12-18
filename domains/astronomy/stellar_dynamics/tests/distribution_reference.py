"""Independent velocity integrals for the Plummer distribution. Prints constants only."""
from math import hypot, pi, sqrt

from scipy.integrate import quad

# GM=a=N=1. The distribution is the exact sum of two powers.
k = 1 / 1.3**2
factor = 3 / (4 * pi) / (sqrt(8) * pi**2)


def exact(q):
    return factor * (8 * k * q**1.5 + (128 / 7) * (1 - k) * q**3.5)


def local(r, v, mu):
    """Direct polar quadrature in the two unobserved stretched velocities."""
    a = 1 + k * r**2
    d = mu**2 + (1 - mu**2) / a
    binding = 1 / hypot(1, r) - v**2 / (2 * d)
    if binding <= 0:
        return 0.0
    mass = quad(lambda u: 2*pi*u*exact(max(0, binding - u*u/2)),
                0, sqrt(2 * binding), epsabs=2e-14, epsrel=2e-13)[0]
    return mass / (a * sqrt(d))


def projected(R, v, axis):
    def profile(z):
        r = hypot(R, z)
        mu = [z/r, R/r, 0][axis]
        return local(r, v, mu)
    sigma = 1 / (pi * (1+R**2)**2)
    return 2 * quad(profile, 0, float("inf"), epsabs=2e-13, epsrel=2e-12)[0] / sigma


if __name__ == "__main__":
    for v in (0, .38, .83):
        print(v, [projected(.8, v, channel) for channel in range(3)])
