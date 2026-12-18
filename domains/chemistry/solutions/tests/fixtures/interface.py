"""Solve the planar boundary value problem by SciPy collocation."""
import os
from pathlib import Path

import numpy as np
import scipy
from scipy import constants as sc
from scipy.integrate import quad_vec, solve_bvp

temperature, density = 298.15, 997.
epsilon = sc.epsilon_0*78.37
vt = sc.Boltzmann*temperature/sc.elementary_charge
faraday = sc.Avogadro*sc.elementary_charge
m = np.array([.006, .009, .0025, .001])
z = np.array([1, -1, 2, -2])
moment = np.sum(m*z**2)
kappa = np.sqrt(density*faraday*moment/(vt*epsilon))
stern, permanent = .65, -.0042
distances = np.array([0., .1, 1., 3., 8., 18.])


def site_charge(local_ph):
    # Amphoteric (+, neutral, -) and monoprotic (neutral, -) site families.
    a, b, d = 10.**(local_ph-5.5), 10.**(local_ph-9.1), 10.**(local_ph-7.7)
    return faraday*(1.1e-6*(1-a*b)/(1+a+a*b)-.4e-6*d/(1+d))


def solve(ph, electronic):
    def ode(x, state):
        mobile = m[:, None]*np.exp(-z[:, None]*state[0])
        return np.stack((state[1], -np.sum(z[:, None]*mobile, axis=0)/moment))

    def boundary(left, right):
        charge = -epsilon*vt*kappa*left[1]
        local = ph+(left[0]+charge/(vt*stern))/np.log(10.)
        return np.array([charge-permanent-electronic-site_charge(local), right[0]+right[1]])

    grid = np.linspace(0, 36, 361)
    sol = solve_bvp(ode, boundary, grid, np.zeros((2,len(grid))), tol=1e-10, bc_tol=1e-12, max_nodes=15000)
    if not sol.success:
        raise RuntimeError(sol.message)
    y0, dy = sol.sol(0)
    charge = -epsilon*vt*kappa*dy
    return sol.sol, np.array([vt*y0+charge/stern, vt*y0, charge])


def references():
    for ph in (4., 7.4, 10.):
        for electronic in (-.03, 0., .03):
            profile, value = solve(ph, electronic)
            h = 1e-5
            a, b, c, d = [solve(ph, electronic+k*h)[1] for k in (-2, -1, 1, 2)]
            slopes = (a-8*b+8*c-d)/(12*h)
            integral, error = quad_vec(lambda x: m*np.expm1(-z*profile(x)[0]), 0., 36.,
                                       epsabs=1e-13, epsrel=1e-11)
            if error > 1e-11:
                raise ValueError('excess integral failed')
            # Differentiate electronic charge against reaction potential,
            # and total supported charge against diffuse-plane potential.
            yield [ph, electronic, 1/kappa, *value, 1/slopes[0], slopes[2]/slopes[1],
                   *(vt*profile(distances)[0]), *(integral*density/kappa)]


if __name__ == '__main__':
    root = Path(os.environ.get('SCIENCE_CACHE', Path(__file__).resolve().parents[5] / 'data/cache'))
    path = root / 'interface/reference.txt'
    rows = np.array(list(references()))
    if not np.all(np.isfinite(rows)):
        raise ValueError('nonfinite reference')
    path.parent.mkdir(parents=True, exist_ok=True)
    np.savetxt(path, rows, fmt='%.17g', header=f'SciPy {scipy.__version__} planar BVP')
    print(path)
