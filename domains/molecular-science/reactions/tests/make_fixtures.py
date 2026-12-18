"""Generate independent SI references using Cantera 3.2.0 and its NASA gas data.

Both rate laws are synthetic teaching inputs. Cantera accepts kmol, J, m, s.
"""
from pathlib import Path

import cantera as ct
import numpy as np


def main():
    root = Path(__file__).parent / "fixtures"
    root.mkdir(exist_ok=True)
    library = {s.name: s for s in ct.Species.list_from_file("nasa_gas.yaml")}
    species = [library[name] for name in ("C2H4", "H2O", "C2H5OH", "CH3OCH3")]
    data = []
    for s in species:
        thermo = s.thermo
        split, *a = thermo.coeffs
        assert len(a) == 14
        data.append([thermo.min_temp, split, thermo.max_temp,
                     thermo.reference_pressure, *a[7:], *a[:7]])
    np.savetxt(root / "nasa7.txt", data, fmt="%.12g")
    gas = ct.Solution(thermo="ideal-gas", kinetics="gas", species=species, reactions=[
        ct.Reaction(equation="C2H4 + H2O <=> C2H5OH", rate=ct.ArrheniusRate(.2, .5, 12e6)),
        ct.Reaction(equation="C2H5OH <=> CH3OCH3", rate=ct.ArrheniusRate(25., -.3, 18e6))
    ])
    rows = []
    for t in (425., 550., 700., 1000., 1250.):
        gas.TPX = t, 1e5, [.48, .45, .06, .01]
        # Only the first forward rate has order two.
        rates = [*(gas.forward_rate_constants * [.001, 1]), *gas.reverse_rate_constants]
        reactor = ct.IdealGasReactor(gas, energy="off", clone=True)
        model = ct.ReactorNet([reactor])
        model.rtol = 1e-12
        model.atol = 1e-20
        for time in (0., 1e-5, .001, .01, .1, 1., 100., 1e4):
            model.advance(time)
            rows.append([t, *rates, time, reactor.phase.P, *(reactor.phase.concentrations * 1000)])
    np.savetxt(root / "cantera.txt", rows, fmt="%.16g")


if __name__ == "__main__":
    main()
