"""Independent check of two correlated Gaussian inversions with SciPy.

Run with one or more paths to check_air_quality_retrieval_optimal.
No external data or Python packages are required to run the CTests.
"""
import argparse
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import least_squares


def verify_case(nonlinear):
    prior = np.array([.25, .65])
    sa = np.array([[.36, .12], [.12, .25]])
    se = np.array([[.0004, .00009, .00003],
                   [.00009, .0009, .00006],
                   [.00003, .00006, .000225]])
    k = np.array([[1.1, .3], [.25, 1.3], [.8, .4]])
    y = np.array([.382, .517, .45] if nonlinear else [.91, .67, .61])

    def predicted(x):
        return np.exp(-(k@x)) if nonlinear else k@x + [.05, -.02, .08]

    def residual(x):
        return np.r_[np.linalg.solve(np.linalg.cholesky(se), y-predicted(x)),
                     np.linalg.solve(np.linalg.cholesky(sa), prior-x)]

    # Trust-region optimizer in physical coordinates with numerical
    # differentiation independent of the Jacobian in the C++ example.
    solution = least_squares(residual, prior, jac="cs", method="trf",
                             ftol=1.e-14, xtol=1.e-14, gtol=1.e-14)
    if not solution.success:
        raise ValueError(solution.message)
    x = solution.x
    jac = k if not nonlinear else -predicted(x)[:, None]*k
    # Independent Bayesian conditioning in observation space.
    gain = np.linalg.solve(se + jac@sa@jac.T, jac@sa).T
    kernel = gain@jac
    posterior = np.linalg.inv(np.linalg.inv(sa) + jac.T@np.linalg.solve(se, jac))
    noise = gain@se@gain.T
    smooth = posterior-noise
    dofs = np.trace(kernel)
    information = .5*np.log(np.linalg.det(sa)/np.linalg.det(posterior))
    result = np.r_[x, predicted(x), solution.fun[:3]@solution.fun[:3],
                   solution.fun[3:]@solution.fun[3:], dofs, information,
                   gain.ravel(), kernel.ravel(), noise.ravel(), smooth.ravel(),
                   posterior.ravel()]
    print("nonlinear" if nonlinear else "linear")
    print(result)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries", nargs="*", type=Path)
    args = parser.parse_args()
    np.set_printoptions(precision=14)
    expected = np.stack([verify_case(i) for i in (False, True)])
    for exe in args.binaries:
        output = subprocess.check_output([exe.resolve(), "--reference"], text=True)
        actual = np.asarray([line.split() for line in output.strip().splitlines()], float)
        np.testing.assert_allclose(actual[0], expected[0], atol=1.e-12, rtol=1.e-11)
        np.testing.assert_allclose(actual[1], expected[1], atol=1.e-8, rtol=1.e-8)
        print(exe, "maximum absolute differences", np.max(abs(actual-expected), axis=1))


if __name__ == "__main__":
    main()
