"""Independent TP equilibrium and reaction data. Reference build uses Cantera 3.2.0."""
from pathlib import Path

import cantera as ct
import numpy as np


def phase(names):
    data = ct.Solution("gri30.yaml")
    return ct.Solution(thermo="ideal-gas", species=[data.species(s) for s in names])


def main():
    names = ["CO", "H2O", "CO2", "H2"]
    shift, extended = phase(names), phase(names + ["CH4"])
    nu = np.array([-1, -1, 1, 1])
    r = ct.gas_constant / 1000  # Cantera uses kmol
    rows = []
    for t in (500, 700, 950, 1000, 1100, 1500, 2500):
        for p in (1e4, 1e5, 1e6):
            for gas in (shift, extended):
                gas.TPX = t, p, {"CO": 1, "H2O": 1}
            h = r * t * (nu @ shift.standard_enthalpies_RT)
            s = r * (nu @ shift.standard_entropies_R)
            cp = r * (nu @ shift.standard_cp_R)
            ln_k = -(nu @ shift.standard_gibbs_RT)
            for gas in (shift, extended):
                gas.equilibrate("TP", solver="vcs", rtol=1e-12)
            rows.append([t, p, h, s, cp, ln_k, shift.X[2], *extended.X])
    path = Path(__file__).parent / "fixtures" / "cantera.txt"
    path.parent.mkdir(exist_ok=True)
    np.savetxt(path, rows, fmt="%.15g")


if __name__ == "__main__":
    main()
