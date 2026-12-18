"""Print independent column and convolution checks. Optional NumPy and SciPy only."""
from math import exp, log, pi, sqrt

from scipy.integrate import quad
from scipy.special import ndtr
from scipy.stats import lognorm

mpc = 648000 / pi * 149597870700.0 * 1e6
for j in (1, 2):
    value = quad(lambda z: (1 + z)**j * (1 - .1 * z) /
                 sqrt(.31 * (1 + z)**3 + .69), .125, 2.8)[0]
    print(value * .195 * 299792.458 / 68 * (1 if j == 1 else 6.6524587321e-29 * mpc))


def references(z, cosmic_mean, a, host_median, b, dm, low, high):
    # Direct convolution over linear DM, with the cosmic DM as the integration variable.
    c = lognorm(a, scale=cosmic_mean * exp(-a * a / 2))
    h = lognorm(b, scale=host_median / (1 + z))

    def moment(k):
        return quad(lambda x: x**k * c.pdf(x) * h.pdf(dm - x),
                    0, dm, epsabs=1e-16, epsrel=5e-13)[0]

    pdf = moment(0)
    mean = moment(1) / pdf
    sd = sqrt(moment(2) / pdf - mean**2)

    # Integrate out C after evaluating H's CDF at both detection boundaries.
    def integrand(x):
        def host_cdf(t):
            return 0 if t <= x else ndtr(log((t - x) * (1 + z) / host_median) / b)
        return c.pdf(x) * (host_cdf(high) - host_cdf(low))

    p = quad(integrand, 0, high, points=[low], epsabs=1e-14, epsrel=1e-12)[0]
    print(log(pdf), mean, sd, p, log(pdf / p))


references(.65, 640, .24, 130, .85, 810, 550, 980)
references(.2, 180, .6, 260, .05, 410, 380, 525)
references(1., 920, .08, 400, 1.3, 1650, 1400, 2210)

# Rare large DM with a narrow cosmic component. Integrate in standard
# normal cosmic coordinates and use the survival function in the host tail.
def rare(k):
    def integrand(u):
        x = 200 * exp(.02 * u - .02**2 / 2)
        h = lognorm(.2, scale=100 / 1.2)
        term = h.sf(2000 - x) - h.sf(2100 - x) if k < 0 else h.pdf(2000 - x) * x**k
        return exp(-u * u / 2) / sqrt(2 * pi) * term

    return quad(integrand, -32, 32, epsabs=1e-80, epsrel=1e-12)[0]


pdf = rare(0)
mean = rare(1) / pdf
print(log(pdf), mean, sqrt(rare(2) / pdf - mean**2), rare(-1))
