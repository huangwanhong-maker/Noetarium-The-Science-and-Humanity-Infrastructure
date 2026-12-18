"""Generate optional OpenMM comparisons. Output is kept in the local cache."""
import os
from pathlib import Path

import openmm as mm
from openmm import unit


def references():
    system = mm.System()
    for mass in (1.25, 12., 2.):
        system.addParticle(mass)
    slow = mm.CustomExternalForce("1200*(x*x+y*y+z*z)^2")
    for i in range(3):
        slow.addParticle(i, [])
    middle = mm.HarmonicBondForce()
    middle.addBond(0, 2, .240, 3400.)
    fast = mm.HarmonicBondForce()
    fast.addBond(0, 1, .133, 120000.)
    fast.addBond(1, 2, .146, 97000.)
    for group, field in enumerate((slow, middle, fast)):
        field.setForceGroup(group)
        system.addForce(field)
    integrator = mm.MTSIntegrator(.004 * unit.picosecond, [(0, 1), (1, 3), (2, 12)])
    ctx = mm.Context(system, integrator, mm.Platform.getPlatformByName("Reference"))
    ctx.setPositions([(.120, .020, .080), (-.015, .010, .040), (-.146, .056, .021)])
    ctx.setVelocities([(.45, -.2, .1), (-.34, .04, -.09), (.17, -.06, .15)])
    previous = 0
    for step in (0, 1, 7, 31, 83, 157):
        if step:
            integrator.step(step - previous)
        previous = step
        state = ctx.getState(getPositions=True, getVelocities=True, getEnergy=True)
        positions = state.getPositions().value_in_unit(unit.nanometer)
        velocities = state.getVelocities().value_in_unit(unit.nanometer / unit.picosecond)
        energies = [state.getPotentialEnergy(), state.getKineticEnergy()]
        for group in range(3):
            energies.append(ctx.getState(getEnergy=True, groups={group}).getPotentialEnergy())
        yield [step, state.getTime().value_in_unit(unit.picosecond),
               *(a for frame in (positions, velocities) for vec in frame for a in vec),
               *(e.value_in_unit(unit.kilojoule_per_mole) for e in energies)]


if __name__ == "__main__":
    root = Path(os.environ.get("SCIENCE_CACHE", Path(__file__).resolve().parents[5] / "data/cache"))
    path = root / "respa/reference.txt"
    rows = [" ".join(format(v, ".17g") for v in row) for row in references()]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(f"# OpenMM {mm.__version__} Reference MTSIntegrator\n" + "\n".join(rows) + "\n")
    print(path)
