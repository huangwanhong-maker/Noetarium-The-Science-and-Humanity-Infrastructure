"""OpenMM Reference direct and mutual charge-induced dipoles. No covalent maps."""
from io import StringIO
from pathlib import Path
import openmm as mm
from openmm import unit

CASES = [
    ([(0.5, .0013, .39), (-0.5, .0013, .39)], [(0, 0, 0), (.21, 0, 0)]),
    ([(.35, .0015, .39), (-.62, .0018, .42), (.27, .0009, .31)],
     [(.05, -.06, .09), (-.03, .13, .02), (.23, .03, -.1)]),
    ([(.12, .001, .36), (-.34, .0011, .37), (.05, .0017, .39), (.17, .0006, .43)],
     [(-.08, .13, .1), (.02, .04, .22), (-.13, .29, -.07), (.22, .31, -.14)]),
]


def case(sites, coordinates, mutual):
    model = mm.System()
    field = mm.AmoebaMultipoleForce()
    for q, a, damp in sites:
        model.addParticle(12.)
        field.addMultipole(q, [0.]*3, [0.]*9, field.NoAxisType, -1, -1, -1, damp, a**(1/6), a)
    field.setNonbondedMethod(field.NoCutoff)
    field.setPolarizationType(field.Mutual if mutual else field.Direct)
    field.setMutualInducedTargetEpsilon(1e-11)
    field.setMutualInducedMaxIterations(1000)
    model.addForce(field)
    context = mm.Context(model, mm.VerletIntegrator(.001), mm.Platform.getPlatformByName("Reference"))
    context.setPositions(coordinates)
    state = context.getState(getEnergy=True, getForces=True)
    energy = state.getPotentialEnergy().value_in_unit(unit.kilojoules_per_mole)
    forces = state.getForces().value_in_unit(unit.kilojoules_per_mole / unit.nanometer)
    dipoles = field.getInducedDipoles(context)
    return energy, forces, dipoles


def main():
    target = Path(__file__).resolve().parents[5] / "data/cache/polarization/amoeba.txt"
    target.parent.mkdir(parents=True, exist_ok=True)
    with StringIO() as out:
        print(f"# OpenMM {mm.__version__} mutual n (q alpha thole x y z)... E F... dipole...", file=out)
        for sites, xyz in CASES:
            for mutual in (False, True):
                energy, forces, dipoles = case(sites, xyz, mutual)
                inputs = [x for s, r in zip(sites, xyz) for x in (*s, *r)]
                values = [*inputs, energy, *(x for vec in forces for x in vec), *(x for vec in dipoles for x in vec)]
                print(int(mutual), len(xyz), *(f"{x:.16g}" for x in values), file=out)
        target.write_text(out.getvalue())


if __name__ == "__main__":
    main()
