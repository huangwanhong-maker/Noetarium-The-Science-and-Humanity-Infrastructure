"""Optional comparison to the OpenMM Reference platform and PyMBAR 4."""
import math
import os
from pathlib import Path

import numpy as np
import openmm as mm
import pymbar
from openmm import unit
from pymbar import other_estimators as est


def trajectory(reverse):
    # A harmonic bond connects two unequal masses inside a translating trap.
    system = mm.System()
    trap = mm.CustomExternalForce("0.5*(33+85*lam)*((x-0.17*lam)^2+y^2+z^2)+0.73*lam")
    trap.addGlobalParameter("lam", 0.0)
    masses = [1.25, 3.5]
    for i, mass in enumerate(masses):
        system.addParticle(mass)
        trap.addParticle(i, [])
    system.addForce(trap)
    bond = mm.HarmonicBondForce()
    bond.addBond(0, 1, 0.24, 65.0)
    system.addForce(bond)
    dt = 0.037
    c = math.exp(-dt * 4.6)
    integ = mm.CustomIntegrator(dt)
    integ.addGlobalVariable("c", c)
    integ.addGlobalVariable("q", 0)
    integ.addPerDofVariable("noise", 0)
    integ.addPerDofVariable("old", 0)
    integ.addComputePerDof("v", "v+0.5*dt*f/m")
    integ.addComputePerDof("x", "x+0.5*dt*v")
    integ.addComputePerDof("old", "v")
    integ.addComputePerDof("v", "c*v+sqrt(1-c*c)*noise")
    integ.addComputeSum("q", "0.5*m*(v*v-old*old)")
    integ.addComputePerDof("x", "x+0.5*dt*v")
    integ.addComputePerDof("v", "v+0.5*dt*f/m")
    ctx = mm.Context(system, integ, mm.Platform.getPlatformByName("Reference"))
    ctx.setPositions([[-0.18, 0.14, 0.09], [0.22, -0.11, -0.04]])
    ctx.setVelocities([[0.8, 0.4, -0.7], [0.6, -0.3, 0.2]])
    protocol = [(0.0, 2), (0.8, 1), (0.3, 0), (0.55, 4), (1.0, 3)]
    if reverse:
        protocol.reverse()

    def energies():
        state = ctx.getState(energy=True)
        u = state.getPotentialEnergy().value_in_unit(unit.kilojoules_per_mole)
        k = state.getKineticEnergy().value_in_unit(unit.kilojoules_per_mole)
        return u, u + k

    ctx.setParameter("lam", protocol[0][0])
    _, initial = energies()
    w = heat = 0
    i = 0
    for lam, count in protocol:
        old, _ = energies()
        ctx.setParameter("lam", lam)
        new, _ = energies()
        w += new - old
        for _ in range(count):
            values = np.sin(0.4 * (6 * i + np.arange(1, 7))).reshape(2, 3)
            integ.setPerDofVariableByName("noise", values)
            integ.step(1)
            heat += integ.getGlobalVariableByName("q")
            i += 1
    _, final = energies()
    state = ctx.getState(positions=True, velocities=True)
    x = state.getPositions(asNumpy=True).value_in_unit(unit.nanometer)
    v = state.getVelocities(asNumpy=True).value_in_unit(unit.nanometer / unit.picosecond)
    return [initial, final, w, final - initial - heat - w, heat, *x.flat, *v.flat]


def statistics():
    # Unequal populations with synchronized block boundaries.
    a = 1.9 + 2.1 * np.sin(1.17 * np.arange(1, 25))
    b = 0.3 + 1.7 * np.cos(0.72 * np.arange(1, 17))
    n = 8

    def bar(f, r):
        return est.bar(f, r, compute_uncertainty=False)["Delta_f"]

    def exp(x):
        return est.exp(x, compute_uncertainty=False)["Delta_f"]

    def jk(x):
        return np.std(x) * math.sqrt(n - 1)

    def omit(x, block):
        return np.delete(x.reshape(n, -1), block, axis=0).ravel()

    f, r, paired, jf, jr = [], [], [], [], []
    for i in range(n):
        u, v = omit(a, i), omit(b, i)
        f.append(bar(u, b))
        r.append(bar(a, v))
        paired.append(bar(u, v))
        jf.append(exp(u))
        jr.append(-exp(v))
    return [bar(a, b), math.hypot(jk(f), jk(r)), jk(paired), exp(a), -exp(b), jk(jf), jk(jr)]


if __name__ == "__main__":
    cache = Path(os.environ.get("SCIENCE_CACHE", Path(__file__).resolve().parents[5] / "data/cache"))
    path = cache / "switching/reference.txt"
    rows = [trajectory(False), trajectory(True), statistics()]
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="ascii") as out:
        print("# switching v1 OpenMM", mm.__version__, "PyMBAR", pymbar.__version__, file=out)
        for row in rows:
            print(*(format(x, ".17g") for x in row), file=out)
    print(path)
