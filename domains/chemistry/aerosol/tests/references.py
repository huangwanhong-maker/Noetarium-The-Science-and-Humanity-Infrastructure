"""Independent numerical references for the offline C++ checks.

Requires Python, NumPy, SciPy and mpmath. Run this file directly.
"""

import mpmath as mp
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import root

mp.mp.dps = 55
r = mp.mpf("6.02214076e23") * mp.mpf("1.380649e-23")
a = 4 * mp.mpf("0.072") * mp.mpf("0.01801528") * 1e9 / (r * mp.mpf("298.15") * 997)
print("Kelvin length", a)


def kohler(dry, k, guess, rh):
    """Solve the untransformed Köhler curve and derivative at high precision."""
    d, k, rh = map(mp.mpf, (dry, k, rh))

    def saturation(x):
        return (x**3 - d**3) / (x**3 - d**3 * (1 - k)) * mp.exp(a / x)

    critical = mp.findroot(lambda x: mp.diff(saturation, x), guess)
    wet = mp.findroot(lambda x: saturation(x) - rh, (d, critical), solver="bisect",
                      tol=mp.mpf("1e-46"), maxsteps=250)
    print("dry, k, wet at maximum, SS, wet at RH", *(float(x) for x in
          (d, k, critical, saturation(critical) - 1, wet)))


kohler(100, ".3", 650, ".90")
kohler(20, ".01", 22, ".80")
kohler(250, "1.28", 5400, ".99")

R = float(r)
density = np.array([1300., 1250., 1200., 1150.])
molar_mass = np.array([.28, .24, .21, .18])
alpha = np.array([.05, .38, .8, .25])
diffusion = np.array([4.2, 5., 5.8, 6.]) * 1e-6
total = np.array([2., 6., 12., 4.])
initial = np.array([0., 2., .4, .2])
np.set_printoptions(precision=15)


def experiment(temp, retained, p0, end):
    seed = retained * 1.2
    n = retained * 950e6
    inventory = retained * total
    # Convert C* to vapour pressure, adjust, then convert back.
    pressure = np.array([.1, 2., 20., 300.]) * 1e-9 * R * 298.15 / molar_mass
    pressure *= np.exp(np.array([90., 78., 64., 51.]) * 1000 / R * (1/298.15 - 1/temp))
    star = 1e9 * pressure * molar_mass / (R * temp)
    thermal = np.sqrt(8 * R * temp / (np.pi * molar_mass))

    def radius(p):
        return np.cbrt((seed / 1320 + np.sum(p / density)) * 1e-9 / n * 3 / (4 * np.pi))

    def excess(p):
        return inventory - p - star * p / (seed + p.sum())

    def rates(p):
        rad = radius(p)
        kn = 3 * diffusion / (thermal * rad)
        correction = (1 + kn) / (1 + kn * (.377 + 4 / (3 * alpha) * (1 + kn)))
        return 4 * np.pi * rad * n * diffusion * correction

    print(f"\nT={temp}, retained={retained}, duration={end} s")
    eq = root(excess, x0=inventory * seed / (seed + star), tol=1e-12)
    if not eq.success or np.max(abs(excess(eq.x))) > 1e-10 or not (eq.x > 0).all():
        raise RuntimeError(eq.message)
    print("equilibrium", eq.x, "mass", seed + eq.x.sum())
    print("C*", star)
    print("initial diameter and sink", 2e9 * radius(p0), rates(p0))
    out = solve_ivp(lambda _, p: rates(p) * excess(p), [0, end], p0,
                    rtol=5e-13, atol=2e-15, method="Radau")
    if not out.success:
        raise RuntimeError(out.message)
    p = out.y[:, -1]
    print("final", p, "diameter", 2e9 * radius(p))
    return p


cold = experiment(287, 1., initial, 1800)
experiment(304, .3, cold * .3, 2400)


def sections(tension):
    """Three moving populations competing for two vapours, six ODEs."""
    n = np.array([4000., 600., 30.]) * 1e6
    seed = np.array([.02, .8, .7])
    core = seed / [1400., 1500., 1000.]
    temp = 298.15
    mass = np.array([.21, .18])
    rho = np.array([1280., 1200.])
    alpha = np.array([.35, .9])
    diffusion = np.array([5e-6, 6e-6])
    thermal = np.sqrt(8 * R * temp / (np.pi * mass))
    star = np.array([.45, 40.])
    inventory = np.array([2., 4.])
    start = np.array([[.01, 0], [.2, .2], [.1, .05]])
    curvature = 2 * tension * mass / (R * temp * rho)

    def radius(p):
        volume = core + (p / rho).sum(axis=1)
        return np.cbrt(volume * 1e-9 / n * 3 / (4 * np.pi))

    def rates(_, state):
        p = state.reshape(start.shape)
        gas = inventory - p.sum(axis=0)
        rad = radius(p)[:, None]
        kn = 3 * diffusion / (thermal * rad)
        sink = 4 * np.pi * rad * n[:, None] * diffusion * (1 + kn) / (1 + kn * (.377 + 4/(3*alpha) * (1 + kn)))
        activity = p / (seed + p.sum(axis=1))[:, None]
        return (sink * (gas - star * np.exp(curvature / rad) * activity)).ravel()

    out = solve_ivp(rates, [0, 3600], start.ravel(), rtol=5e-13, atol=2e-15, method="Radau")
    if not out.success:
        raise RuntimeError(out.message)
    p = out.y[:, -1].reshape(start.shape)
    print("\norganic surface tension", tension)
    print("particles", p, "gas", inventory - p.sum(axis=0))
    print("final diameters", 2e9 * radius(p))


sections(.035)
sections(0.)
