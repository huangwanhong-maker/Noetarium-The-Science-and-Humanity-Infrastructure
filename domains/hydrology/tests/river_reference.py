"""Independent numerical benchmarks for river_oxygen.hpp and river_treatment.hpp.

Requires NumPy and SciPy. No network access or C++ build required.
"""
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import brentq, linprog, minimize_scalar


def integrate(inlet, rates, tmax):
    sat, k, a, b, source = rates

    def rhs(t, state):
        o, c, n, gas = state
        flux = k*(sat-o)
        return flux+source-a*c-b*n, -a*c, -b*n, flux

    sol = solve_ivp(rhs, [0, tmax], [*inlet, 0], method="DOP853", dense_output=True,
                    rtol=1e-13, atol=1e-14)
    if not sol.success:
        raise ArithmeticError(sol.message)
    return sol.sol


def single():
    f = integrate([8, 12, 4], (9, .5, .38, .2, -.13), 7)
    minimum = minimize_scalar(lambda t: f(t)[0], bounds=(0, 7), method="bounded",
                              options={"xatol": 1e-11})
    print("end [oxygen, carbon, nitrogen, gas]", f(7))
    print("minimum and day", minimum.fun, minimum.x)
    print("crossings", brentq(lambda t: f(t)[0]-5, 0, 2), brentq(lambda t: f(t)[0]-5, 2, 7))


def reaches(warm, x):
    q0, q1 = (4, 1.7) if warm else (1.2, 3.2)
    rates = ([(8.2, .89, .55, .22, -.16), (8.2, .64, .43, .34, -.20), (8.2, .7, .47, .26, -.12)]
             if warm else [(9, .81, .43, .16, -.12), (9, .57, .32, .29, -.16), (9, .54, .36, .2, -.07)])
    effluent = np.array([[6., 87, 12], [7, 64, 25], [6, 75, 21]])
    effluent[:, 1:] *= 1 - np.array(x)[:, None]*np.array([[.9, .7], [.8, .8], [.92, .91]])
    one = integrate(np.average([[8.9, 1.8, .6], effluent[0]], axis=0, weights=[q0, .4]), rates[0], 1)
    two = integrate(np.average([[8.7, 2, .8], effluent[1]], axis=0, weights=[q1, .25]), rates[1], 1.4)
    mixed = np.average([one(1)[:3], two(1.4)[:3], effluent[2]],
                       axis=0, weights=[q0+.4, q1+.25, .35])
    three = integrate(mixed, rates[2], 4.2)
    return [(one, 1, 17), (two, 1.4, 10), (three, 4.2, 56)]


def intervention():
    # Include every checkpoint in one LP. The C++ solver generates only
    # the necessary rows at continuously located critical points.
    def oxygen(warm, treatment):
        return np.concatenate([f(np.linspace(0, length, 12001))[0]
                               for f, length, _ in reaches(warm, treatment)])

    cases = []
    for warm in [False, True]:
        base = oxygen(warm, np.zeros(3))
        gains = np.column_stack([oxygen(warm, x)-base for x in np.eye(3)])
        cases.append(np.column_stack([-gains, base-6]))
        for f, days, km in reaches(warm, np.zeros(3)):
            z = minimize_scalar(lambda t: f(t)[0], bounds=(0, days), method="bounded",
                                options={"xatol": 1e-11})
            value, time = min((f(0)[0], 0), (z.fun, z.x), (f(days)[0], days))
            print("baseline", warm, value, "at km", time / days * km)
    for rows in [*cases, np.vstack(cases)]:
        res = linprog([17, 10, 11], A_ub=rows[:, :3], b_ub=rows[:, -1],
                      bounds=(0, 1), method="highs",
                      options={"primal_feasibility_tolerance": 1e-10, "dual_feasibility_tolerance": 1e-10})
        if not res.success:
            raise ArithmeticError(res.message)
        print("cost, shares", res.fun, res.x)


if __name__ == "__main__":
    np.set_printoptions(precision=14)
    single()
    intervention()
