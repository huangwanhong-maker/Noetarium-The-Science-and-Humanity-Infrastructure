"""Independent checks for the food-web examples with NumPy and SciPy.

For the Chesapeake application pass --archive and --binary as in README.md.
The script performs no downloads and writes no data.
"""
from argparse import ArgumentParser
from csv import reader
from hashlib import sha256
from io import StringIO
from pathlib import Path
from subprocess import run
from zipfile import ZipFile

import numpy as np
from scipy.linalg import expm, solve_continuous_lyapunov
from scipy.optimize import linprog
from scipy.stats import entropy

np.set_printoptions(precision=13, suppress=True)


def bounds(diet, lo, hi, maximize):
    """Independent occupancy-measure LP seeded with one visit at each node.

    Variables are x[i] total visits and y[i,j] total traversals. Incoming
    traversals plus the initial visit give x, and all visits at nonbasal
    nodes move to another node. Share bounds are linear constraints on y/x.
    Optimizing a strictly positive sum of starting values recovers all
    endpoints since one stationary policy realizes them simultaneously.
    """
    n = len(diet)
    arcs = np.argwhere(hi > 0)
    m = len(arcs)
    incoming = np.zeros((n, n+m))
    outgoing = np.zeros_like(incoming)
    inequality = np.zeros((2*m, n+m))
    for k, (i, j) in enumerate(arcs):
        outgoing[i, n+k] = 1
        incoming[j, n+k] = 1
        inequality[2*k, i], inequality[2*k, n+k] = lo[i, j], -1
        inequality[2*k+1, i], inequality[2*k+1, n+k] = -hi[i, j], 1
    active = hi.sum(axis=1) > 0
    visits = np.eye(n, n+m)
    matrix = np.vstack((visits-incoming, (visits-outgoing)[active]))
    target = np.r_[np.ones(n), np.zeros(active.sum())]
    result = linprog(np.r_[np.full(n, -1 if maximize else 1), np.zeros(m)],
                     inequality, np.zeros(2*m), matrix, target, method="highs",
                     options={"primal_feasibility_tolerance": 1.e-10,
                              "dual_feasibility_tolerance": 1.e-10})
    if not result.success:
        raise RuntimeError(result.message)
    policy = np.zeros_like(diet)
    for k, (i, j) in enumerate(arcs):
        policy[i, j] = result.x[n+k] / result.x[i]
    levels = np.linalg.solve(np.eye(n)-policy, np.ones(n))
    np.testing.assert_allclose(levels.sum(), abs(result.fun), rtol=1.e-10)
    return levels


def examples():
    j = np.array([[-1.2, -.35, .25], [.45, -.65, -.7], [.1, .9, -.3]])
    q = np.array([[1., .1, .2], [.1, 2., 0.], [.2, 0., .7]])
    print("spectrum", np.linalg.eigvals(j))
    print("reactivity", np.linalg.eigvalsh((j+j.T) / 2)[-1])
    print("gain", np.linalg.svd(expm(1.4*j), compute_uv=False)[0])
    print("press", -np.linalg.inv(j))
    print("stationary covariance", solve_continuous_lyapunov(j, -q))
    p = solve_continuous_lyapunov(j.T, -np.eye(3))
    print("maximum stationary variance", np.linalg.eigvalsh(p)[-1])
    diet = np.array([[0., 0., 0., 0.], [1., 0., 0., 0.],
                     [.2, .45, 0., .35], [.05, .15, .6, .2]])
    lo, hi = .8*diet, np.minimum(1., 1.2*diet)
    print("minimum levels", bounds(diet, lo, hi, False))
    print("maximum levels", bounds(diet, lo, hi, True))


def absorption(diet):
    """Enumerate first arrival paths in successively increasing lengths."""
    n = len(diet)
    basal = np.flatnonzero(diet.sum(axis=1) == 0)
    arrivals = np.eye(n)[:, basal]
    sources = np.zeros_like(arrivals)
    first = np.zeros(n)
    second = np.zeros(n)
    for count in range(1, 2000):
        sources += arrivals
        mass = arrivals.sum(axis=1)
        first += count*mass
        second += count**2 * mass
        if np.max(np.abs(sources.sum(axis=1)-1)) < 2.e-15:
            return first, second-first**2, sources
        arrivals = diet @ arrivals
    raise RuntimeError("path enumeration failed to converge")


def chesapeake(path, binary):
    with ZipFile(path) as data:
        edges = data.read("edges.csv")
        digest = sha256(edges).hexdigest()
        if digest != "39d26f9fdf0c58b6a6dd1f4d57696de9c50460511753c92e004ede09fc9a7bbc":
            raise ValueError("unexpected version of the Chesapeake edge list")
        rows = list(reader(StringIO(data.read("nodes.csv").decode())))[1:]
    if [int(r[0]) for r in rows] != list(range(39)) or [int(r[2]) for r in rows] != [1]*33+[2]*3+[3, 4, 5]:
        raise ValueError("compartment IDs or boundary types changed")
    a = np.zeros((39, 39))
    for i, j, f in np.loadtxt(StringIO(edges.decode()), delimiter=","):
        a[int(i), int(j)] += f
    n = 36
    internal = a[:n, :n]
    values = np.r_[internal.ravel(), a[36, :n], a[:n, 37], a[:n, 38]]
    result = run([str(binary.resolve())], input=" ".join(map(str, values)), capture_output=True,
                 check=True, text=True)
    header, details = result.stdout.split("\n", 1)
    global_actual = np.fromstring(header, sep=" ")
    actual = np.loadtxt(StringIO(details))

    incoming = a[:, :n].sum(axis=0)
    outgoing = a[:n].sum(axis=1)
    through = np.maximum(incoming, outgoing)
    correction = incoming-outgoing
    print("added inputs, exports", np.maximum(-correction, 0).sum(), np.maximum(correction, 0).sum())
    a[36, :n] += through-incoming
    a[:n, 37] += through-outgoing
    p = internal/through[:, None]
    # Geometric series of visits, without inverting I-P.
    power = np.eye(n)
    visits = np.zeros_like(power)
    for _ in range(2000):
        visits += power
        power = power @ p
        if np.max(power.sum(axis=1)) < 1.e-15:
            break
    else:
        raise RuntimeError("flow series failed to converge")
    recycled = 1-1/np.diag(visits)
    joint = entropy(a.ravel(), base=2)
    information = entropy(a.sum(axis=1), base=2)+entropy(a.sum(axis=0), base=2)-joint

    food = internal.copy()
    food[:, 33:] = 0
    amounts = food.sum(axis=0)
    diet = food.T/np.where(amounts > 0, amounts, 1)[:, None]
    level, variance, source = absorption(diet)
    omnivory = diet @ (level**2) - (diet @ level)**2
    lo = .9*diet
    hi = np.minimum(1., 1.1*diet)
    smallest = bounds(diet, lo, hi, False)
    largest = bounds(diet, lo, hi, True)
    prey, consumer = np.nonzero(food)
    weights = food[prey, consumer]
    differences = np.eye(n)[consumer]-np.eye(n)[prey]
    sqrtw = np.sqrt(weights)
    height = np.linalg.lstsq(differences*sqrtw[:, None], sqrtw, rcond=None)[0]
    incoherence = np.average((differences@height-1)**2, weights=weights)
    old = np.sqrt(np.average((differences@level-1)**2, weights=weights))
    expected_global = np.array([np.max(abs(correction)/through), through.sum(),
                                np.average(recycled, weights=through),
                                np.average(visits.sum(axis=1), weights=a[36, :n]),
                                a.sum(), joint, information, old, incoherence])
    expected = np.column_stack((level, variance, omnivory, height, recycled, visits.sum(axis=1),
                                smallest, largest, source))
    np.testing.assert_allclose(global_actual, expected_global, atol=1.e-10, rtol=1.e-11)
    np.testing.assert_allclose(actual, expected, atol=1.e-9, rtol=1.e-10)
    print("global", global_actual)
    print("maximum absolute error by compartment metric", np.max(abs(actual-expected), axis=0))
    for i in (7, 12, 18, 32):
        print(rows[i][1], actual[i])


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--binary", type=Path)
    args = parser.parse_args()
    if bool(args.archive) != bool(args.binary):
        parser.error("provide both --archive and --binary, or neither")
    examples()
    if args.archive:
        chesapeake(args.archive, args.binary)
