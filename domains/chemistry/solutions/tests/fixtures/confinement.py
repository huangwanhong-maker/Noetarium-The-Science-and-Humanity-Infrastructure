"""Independent collocation checks for unequal and charge-regulating plates."""
import os
from pathlib import Path

import numpy as np
import scipy
from scipy.integrate import solve_bvp, quad_vec

from interface import density, epsilon, faraday, kappa, m, moment, permanent, site_charge, stern, vt, z


def solve(width, pair, ph, delta=(0., 0.)):
    # 'a' prescribed electronic charge and binding, 'b' prescribed reaction
    # potential with a finite Stern layer, 'c' bare prescribed potential.
    def ode(x, state):
        mobile = m[:, None]*np.exp(-z[:, None]*state[0])
        return np.stack((state[1], -np.sum(z[:, None]*mobile, axis=0)/moment))

    def wall(side, state):
        vd = vt*state[0]
        q = (2*side-1)*epsilon*vt*kappa*state[1]
        if pair[side] == 'c':
            return vd+.035-delta[side], vd, q, q
        v = vd+q/stern
        qe = q-permanent-site_charge(ph+v/(vt*np.log(10.)))
        residual = qe if pair[side] == 'a' else v-.020-delta[side]
        return residual, v, q, qe

    def boundary(left, right):
        return np.array([wall(0, left)[0], wall(1, right)[0]])

    axis = np.linspace(0, width*kappa, 201)
    sol = solve_bvp(ode, boundary, axis, np.zeros((2,len(axis))), tol=1e-10, bc_tol=1e-12, max_nodes=15000)
    if not sol.success:
        raise RuntimeError(sol.message)
    plates = np.array([wall(0, sol.sol(0)), wall(1, sol.sol(axis[-1]))])
    return sol.sol, plates


def references():
    for kind, pair in enumerate(('aa', 'ab', 'ac', 'bc', 'bb', 'cc')):
        for width in (2e-9, 8e-9):
            profile, plates = solve(width, pair, 7.4)
            length = width*kappa
            y, dy = profile(length*.5)
            pressure = vt*faraday*density*np.sum(m*np.expm1(-z*y)) - .5*epsilon*(vt*kappa*dy)**2
            excess, error = quad_vec(lambda x: m*np.expm1(-z*profile(x)[0]), 0., length, epsabs=1e-14)
            if error > 1e-10:
                raise ValueError("unresolved gap inventory")
            row = [kind, width, pressure, *plates[:, 1:].ravel(),
                   *(vt*profile(np.linspace(0, length, 5))[0]), *(excess*density/kappa)]
            if 'a' not in pair:
                h = 2e-6
                for i in range(2):
                    def charges(t):
                        return solve(width, pair, 7.4, np.eye(2)[i]*t)[1][:, 3]
                    row.extend((charges(-2*h)-8*charges(-h)+8*charges(h)-charges(2*h))/(12*h))
            if not np.all(np.isfinite(row)):
                raise ValueError('nonfinite solution')
            yield ' '.join(format(value, '.17g') for value in row)


if __name__ == '__main__':
    root = Path(os.environ.get('SCIENCE_CACHE', Path(__file__).resolve().parents[5] / 'data/cache'))
    path = root / 'confinement/reference.txt'
    rows = list(references())
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(f'# SciPy {scipy.__version__} confined BVP\n' + '\n'.join(rows) + '\n')
    print(path)
