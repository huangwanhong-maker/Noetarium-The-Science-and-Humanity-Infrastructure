"""Independent reference stationary points, using mpmath numerical differentiation."""

import mpmath as mp


def energy(x, y):
    return (-200 * mp.exp(-(x - 1)**2 - 10 * y**2)
            - 100 * mp.exp(-x**2 - 10 * (y - half)**2)
            - 170 * mp.exp(-6.5 * (x + half)**2 + 11 * (x + half) * (y - 1.5)
                           - 6.5 * (y - 1.5)**2)
            + 15 * mp.exp(mp.mpf(".7") * ((x + 1)**2 + (y - 1)**2)
                          + mp.mpf(".6") * (x + 1) * (y - 1)))


mp.mp.dps = 45
half = mp.mpf(".5")
for guess in [(-.56, 1.44), (-.82, .62), (-.05, .47), (.21, .29), (.62, .03)]:
    x, y = mp.findroot(lambda a, b: (mp.diff(energy, (a, b), (1, 0)),
                                     mp.diff(energy, (a, b), (0, 1))), guess)
    xx = mp.diff(energy, (x, y), (2, 0))
    xy = mp.diff(energy, (x, y), (1, 1))
    yy = mp.diff(energy, (x, y), (0, 2))
    eig = mp.eigsy(mp.matrix([[xx, xy], [xy, yy]]), eigvals_only=True)
    print(*(mp.nstr(z, 18) for z in (x, y, energy(x, y), eig[0], eig[1])))
