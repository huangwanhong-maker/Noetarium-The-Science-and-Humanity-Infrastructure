"""Independent levels calculation for check_markets.cpp, including a closure."""
import numpy as np
from scipy.optimize import least_squares

pay = np.array([1.3, .85, 1., 1.45])
slope = np.array([.17, .29, .20, .32])
supply = np.array([.75, 0., 1.25])
productivity = np.array([1.1, .97, 1.06, .92])
stock = np.array([1.2, .92, 1.01])
efficiency = np.array([1.1, .72])
alpha = np.array([.35, .25])
c = np.array([[[45, 11, 9, 0], [13, 26, 5, 17], [4, 0, 23, 9]],
              [[7, 28, 11, 21], [0, 0, 0, 0], [8, 23, 17, 5]]], dtype=float)
amenity = np.array([[.93, 1.1, 1.02], [1.1, .9, .95]])
commute = np.ones_like(c)
commute[0, 0, 1], commute[0, 1, 0] = .94, 1.06
commute[1, 2, 1], commute[1, 0, 2] = .9, 1.12
commute[0, 1, 1] = 0.  # paid utility weight removed from the job choice set


def accounts(counts, wage):
    labour = np.einsum("gij,g->j", counts, efficiency)
    housing = np.einsum("gij,g,g,j->i", counts, efficiency, alpha, wage)
    return labour, housing


def choice(wage, rent):
    flow, utility = np.zeros_like(c), np.zeros(2)
    for g, (theta, eta) in enumerate([(4., 1.6), (3.3, .7)]):
        row = c[g].sum(axis=1)
        ix = row > 0
        z = c[g, ix]*(commute[g, ix]*wage/pay)**theta
        access = (z.sum(axis=1)/row[ix])**(1/theta)
        shares = row[ix]*(access*amenity[g, ix]*rent[ix]**(-alpha[g]))**eta
        utility[g] = np.log(shares.sum()/row.sum())/eta
        flow[g, ix] = row.sum()*shares[:, None]/shares.sum()*z/z.sum(axis=1)[:, None]
    return flow, utility


def excess(x):
    l0, h0 = accounts(c, pay)
    labour, spending = accounts(choice(x[:4], x[4:])[0], x[:4])
    return np.r_[x[:4]-pay*productivity*(l0/labour)**slope,
                 spending/x[4:]/h0-stock*x[4:]**supply]


if __name__ == "__main__":
    z = least_squares(excess, np.r_[pay, [1., 1., 1.]], bounds=(1.e-4, np.inf),
                      jac="3-point", gtol=1.e-14, ftol=1.e-14, xtol=1.e-14)
    assert z.success and np.max(np.abs(excess(z.x))) < 2.e-13
    flow, utility = choice(z.x[:4], z.x[4:])
    print("wage ratios", (z.x[:4]/pay).tolist())
    print("rent ratios", z.x[4:].tolist())
    print("flow", flow.ravel().tolist())
    print("welfare", utility.tolist())
    print("baseline", accounts(c, pay))
