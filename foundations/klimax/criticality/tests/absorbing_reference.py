"""Compare the dihedral orbit calculation with unrestricted SciPy generators."""

import argparse
from functools import lru_cache
import subprocess

import numpy as np
from scipy.optimize import brentq
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import eigs, expm_multiply


@lru_cache(maxsize=None)
def operators(length):
    # Explicit state space. Count each directed nearest-neighbor contact
    # separately and include the transition to zero before deleting that row.
    n = 2**length
    rows, columns, weights = [], [], []
    for i in range(n):
        for j in range(length):
            if (i >> j) & 1:
                rows.append(i)
                columns.append(i - 2**j)
                weights.append(0)
                for direction in (-1, 1):
                    k = (j+direction) % length
                    if not (i >> k) & 1:
                        rows.append(i)
                        columns.append(i + 2**k)
                        weights.append(1)

    def killed(flag):
        values = np.array(weights) == flag
        matrix = coo_matrix((values.astype(float), (rows, columns)), shape=(n, n)).tocsr()
        matrix.setdiag(-np.asarray(matrix.sum(axis=1)).ravel())
        return matrix[1:, 1:].tocsr()

    m = np.array([i.bit_count() for i in range(1, n)])
    return killed(0), killed(1), m


def leading(matrix):
    val, vec = eigs(matrix, k=1, which="LR", v0=np.ones(matrix.shape[0]), tol=1e-13)
    if abs(val[0].imag) > 1e-11:
        raise ValueError("unexpected complex eigenvalue")
    p = vec[:, 0].real
    return -val[0].real, p/p.sum()


def summary(length, rate):
    death, contact, mass = operators(length)
    hazard, q = leading((death + (rate/2)*contact).T)
    mean = q @ mass
    return np.array([(q @ (mass**2))/mean**2, mean/length, 1/hazard])


def law(length, rate):
    death, contact, mass = operators(length)
    generator = death + (rate/2)*contact
    hazard, q = leading(generator.T)
    _, right = leading(generator)
    interior = q * right / (q @ right)
    start = np.zeros_like(q)
    start[3-1] = 1
    transient = expm_multiply(1.35*generator.T, start)
    survival = transient.sum()
    return np.r_[1/hazard, np.log(survival),
                 np.bincount(mass, q), np.bincount(mass, interior),
                 np.bincount(mass, transient/survival)]


def crossing(large):
    small = large-1

    def difference(rate):
        return summary(small, rate)[0] - summary(large, rate)[0]

    root = brentq(difference, 2.8, 4.1)
    left, right = summary(small, root), summary(large, root)
    delta = .00025
    slopes = [summary(n, root+delta)[0] - summary(n, root-delta)[0] for n in (small, large)]
    powers = np.log([left[1]/right[1], right[2]/left[2], slopes[1]/slopes[0]]) / np.log(large/small)
    return np.r_[root, left[0], powers]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program")
    args = parser.parse_args()
    response = subprocess.check_output([args.program, "--reference"], text=True)
    cases = 0
    for line in response.splitlines():
        name, size, *values = line.split()
        data = np.array(values, dtype=float)
        if name == "law":
            expected = law(int(size), data[0])
            np.testing.assert_allclose(data[1:], expected, rtol=5e-10, atol=1e-11)
        elif name == "cross":
            expected = crossing(int(size))
            np.testing.assert_allclose(data, expected, atol=2e-7, rtol=0)
            print(f"L = {size}, activation {expected[0]:.7f}, ratio {expected[1]:.7f}")
        else:
            raise ValueError(name)
        cases += expected.size
    if cases != 608:
        raise ValueError(f"unexpected number of comparisons: {cases}")
    print(f"All {cases} values agree with unreduced matrices.")


if __name__ == "__main__":
    main()
