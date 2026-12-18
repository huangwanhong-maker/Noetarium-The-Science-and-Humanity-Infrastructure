"""Regenerate independent PR equilibrium results with thermo 0.6.1."""
from pathlib import Path

from thermo import ChemicalConstantsPackage, CEOSGas, CEOSLiquid, FlashVL, PRMIX


def flash_model(names, interactions):
    constants, correlations = ChemicalConstantsPackage.from_IDs(names)
    params = dict(Tcs=constants.Tcs, Pcs=constants.Pcs,
                  omegas=constants.omegas, kijs=interactions)
    print(names, params)
    cp = correlations.HeatCapacityGases
    model = FlashVL(constants, correlations,
                    gas=CEOSGas(PRMIX, eos_kwargs=params, HeatCapacityGases=cp),
                    liquid=CEOSLiquid(PRMIX, eos_kwargs=params, HeatCapacityGases=cp))
    model.PT_SS_TOL = 1e-24
    model.PT_SS_MAXITER = 500
    return model


def cases():
    pair = flash_model(["methane", "ethane"], [[0., 0.], [0., 0.]])
    # Illustrative symmetric interaction parameters, not fitted data.
    triple = flash_model(["methane", "ethane", "propane"],
                         [[0., .012, .018], [.012, 0., .005], [.018, .005, 0.]])
    for p in (.1, .5, 1., 1.018, 1.1, 1.5, 2., 2.5, 3., 3.5, 3.975, 4., 5., 8.):
        yield pair, 220., 1e6 * p, [.5, .5]
    for model, t, z in ((pair, 190., [.67, .33]), (pair, 245., [.3, .7]),
                        (triple, 235., [.36, .26, .38]), (triple, 275., [.22, .53, .25])):
        for p in (.1, .7, 1.5, 2., 3., 4.5, 8.):
            yield model, t, 1e6 * p, z


def main():
    path = Path(__file__).parent / "fixtures" / "thermo.txt"
    path.parent.mkdir(exist_ok=True)
    with path.open("w") as out:
        for model, t, p, z in cases():
            result = model.flash(T=t, P=p, zs=z)
            # Feed size, temperature, pressure, overall fractions, vapor fraction.
            row = [len(z), t, p, *z, result.VF]
            # Next, properties of the phases present, liquid first.
            for phase in [*result.liquids, result.gas]:
                if phase is not None:
                    row += [*phase.zs, phase.Z(), phase.H_dep(), phase.S_dep(),
                            *phase.lnphis(), *phase.fugacities()]
            print(*(f"{v:.15g}" for v in row), file=out)


if __name__ == "__main__":
    main()
