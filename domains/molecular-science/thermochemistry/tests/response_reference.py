"""Independent Cantera 3.2 equilibrium derivatives. Prints small checks only."""
import cantera as ct
import numpy as np

from make_fixtures import phase

gas = phase(["CO", "H2O", "CO2", "H2", "CH4"])
feed = np.array([1., 1., 0., 0., 0.])
mass = feed @ gas.molecular_weights / 1000  # kg for 2 mol
temperature, pressure = 875, 2.4e5


def evaluate(t, p):
    gas.TPX = t, p, feed
    gas.equilibrate("TP", solver="gibbs", rtol=1e-13)
    return np.array([gas.enthalpy_mass, gas.entropy_mass, gas.cp_mass, 1/gas.density])*mass


def derivative(f, x, h):
    return (8*(f(x+h)-f(x-h))-(f(x+2*h)-f(x-2*h)))/(12*h)


if __name__ == "__main__":
    h, s, cp, v = evaluate(temperature, pressure)
    ht, _, _, vt = derivative(lambda t: evaluate(t, pressure), temperature, .4)
    _, _, _, vp = derivative(lambda p: evaluate(temperature, p), pressure, 90)
    print("mass, H, S, frozen Cp, V", mass, h, s, cp, v)
    print("equilibrium Cp, expansion, compressibility", ht, temperature*vt/v, -pressure*vp/v)

    def density(p):
        gas.TPX = temperature, pressure, feed
        gas.SP = s/mass, p
        gas.equilibrate("SP", solver="vcs", rtol=1e-12)
        return gas.density

    print("sound speed", derivative(density, pressure, 90)**(-.5))
    for pair, value in [("HP", h), ("SP", s)]:
        gas.TPX = temperature, pressure, feed
        setattr(gas, pair, (value/mass, 1e5))
        gas.equilibrate(pair, solver="vcs", rtol=1e-12)
        print(pair, gas.T)
