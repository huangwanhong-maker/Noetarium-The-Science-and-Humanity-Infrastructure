"""Small independent PHREEQC 3.8.6 calculation. Requires phreeqc==1.1.1.

The restricted reaction list, constant log K values, and near-ideal
coefficients are deliberate, to separate solver error from differences
between thermodynamic databases. No input file or downloaded data.
"""
from phreeqc import Phreeqc

DATABASE = """
SOLUTION_MASTER_SPECIES
 H H+ -1 H 1.008
 H(1) H+ -1 0
 H(0) H2 0 H
 O H2O 0 O 16
 O(-2) H2O 0 0
 O(0) O2 0 O
 E e- 1 0 0
 Ca Ca+2 0 Ca 40.08
 C CO3-2 2 HCO3 12.011
 S SO4-2 0 SO4 32.06
 Alkalinity CO3-2 1 Ca0.5(CO3)0.5 50.05
SOLUTION_SPECIES
 H+ = H+
 -gamma 1e12 0
 e- = e-
 H2O = H2O
 2 H2O = O2 + 4 H+ + 4 e-
 -log_k -86.08
 2 H+ + 2 e- = H2
 -log_k -3.15
 H2O = OH- + H+
 -log_k -14
 -gamma 1e12 0
 Ca+2 = Ca+2
 -gamma 1e12 0
 CO3-2 = CO3-2
 -gamma 1e12 0
 SO4-2 = SO4-2
 -gamma 1e12 0
 CO3-2 + H+ = HCO3-
 -log_k 10.33
 -gamma 1e12 0
 CO3-2 + 2 H+ = H2CO3
 -log_k 16.68
 -gamma 1e12 0
 Ca+2 + CO3-2 = CaCO3
 -log_k 3.224
 -gamma 1e12 0
 Ca+2 + CO3-2 + H+ = CaHCO3+
 -log_k 10.91
 -gamma 1e12 0
 Ca+2 + SO4-2 = CaSO4
 -log_k 2.25
 -gamma 1e12 0
PHASES
Calcite
 CaCO3 = Ca+2 + CO3-2
 -log_k -8.48
Anhydrite
 CaSO4 = Ca+2 + SO4-2
 -log_k -4.36
Aragonite
 CaCO3 = Ca+2 + CO3-2
 -log_k -8.336
END
"""

INPUT = """
SELECTED_OUTPUT
 -reset false
 -high_precision true
 -pH true
 -ionic_strength true
 -water true
 -molalities Ca+2 CO3-2 SO4-2 HCO3- H2CO3 CaCO3 CaHCO3+ CaSO4
 -equilibrium_phases Calcite Anhydrite Aragonite
 -saturation_indices Calcite Anhydrite Aragonite
SOLUTION 1
 temp 25
 pH 7.5 charge
 units mol/kgw
 Ca 0.04
 C 0.01
 S 0.035
EQUILIBRIUM_PHASES 1
 Calcite 0 0
 Anhydrite 0 0
 Aragonite 0 0
END
"""
engine = Phreeqc()
if engine.LoadDatabaseString(DATABASE) or engine.RunString(INPUT):
    raise RuntimeError(engine.GetErrorString())
print(engine.GetVersionString())
for key, values in engine.GetSelectedOutput().items():
    print(key, values)


# A different independent check uses SciPy's bounded trust-region least
# squares with *all* log molalities as unknowns, unit neutral gammas and
# a Davies coefficient of exactly .509. Assume both saturated minerals,
# then verify the amounts and the suppressed polymorph independently.
def davies_reference():
    import numpy as np
    from scipy.optimize import least_squares

    z = np.array([2, -2, -2, -1, 0, 0, 1, 0, 1, -1])
    totals = np.array([.04, .01, .035])

    def equations(logx):
        m = 10 ** logx
        ca, co3, so4, hco3, h2co3, pair, complex1, sulfate, h, oh, solid, anhydrite, strength = m
        t = np.sqrt(strength)
        loga = logx[:10] - .509 * z**2 * (t / (1 + t) - .3 * strength)
        a, b, c, d, e, f, g, k, proton, hydroxide = loga
        reactions = [d - b - proton - 10.33, e - b - 2 * proton - 16.68, f - a - b - 3.224,
                     g - a - b - proton - 10.91, k - a - c - 2.25, proton + hydroxide + 14,
                     a + b + 8.48, a + c + 4.36]
        amount = np.array([ca + pair + complex1 + sulfate + solid + anhydrite,
                           co3 + hco3 + h2co3 + pair + complex1 + solid,
                           so4 + sulfate + anhydrite])
        return np.r_[reactions, amount / totals - 1, np.dot(z, m[:10]) / .01,
                     .5 * np.dot(z**2, m[:10]) / strength - 1]

    guess = [-2, -6, -2, -2, -2, -5, -4, -2, -6, -8, -3, -2, -1]
    result = least_squares(equations, guess, bounds=(-30., 0.), gtol=1e-14, ftol=1e-14, xtol=1e-14)
    assert result.success and max(abs(result.fun)) < 1e-11
    values = 10 ** result.x
    t = np.sqrt(values[-1])
    q = result.x[:10] - .509 * z**2 * (t / (1 + t) - .3 * values[-1])
    assert min(values[-3:-1]) > 0 and q[0] + q[1] < -8.336
    print("Davies molalities, phases and ionic strength", values.tolist())
    print("Davies pH", -q[8])


davies_reference()
