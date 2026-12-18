"""Independent dense balance, complex derivatives and explicit path enumeration."""

import subprocess
import sys
import numpy as np


def prepare():
    h = np.array([14, 11, 10, 8, 6, 12, 11.3, 9.6, 8.4, 4, 11.1, 8.5, 7.4, 6.6, 5,
                  10.1, 7.1, 5.7, 4.2, 2, 9, 8.1, 7.2, 3.2, 1])
    i = np.arange(25)
    x, y = i % 5, i//5
    dx, dy = x[:, None]-x, y[:, None]-y
    distance = np.hypot(dx*1.25, dy*.75)
    intercept, outlets = np.isin(i, [13, 21]), np.isin(i, [9, 24])
    edge = ((np.maximum(abs(dx), abs(dy)) == 1) & (h[:, None] > h) &
            ~(intercept | outlets)[:, None])
    params = np.r_[.8+.02*i, .1+.01*(i % 4), h, 1.3]
    return params, np.sin(.71*i), intercept, outlets, distance, edge


def paths(matrix, distance, stop, elevation, start):
    def visit(i, probability, length):
        if stop[i]:
            yield probability, length, elevation[i]
        for j in np.flatnonzero(matrix[i]):
            yield from visit(j, probability*matrix[i, j], length+distance[i, j])

    data = list(visit(start, 1., 0.))
    if not data:
        return np.zeros(6)
    w, x, y = np.array(data).T
    mx, my = np.average(x, weights=w), np.average(y, weights=w)
    moment = lambda a, b: np.average(a*b, weights=w)
    return [w.sum(), mx, moment(x-mx, x-mx), my, moment(y-my, y-my), moment(x-mx, y-my)]


def main(binary):
    params, reward, stop, outlet, distance, edge = prepare()
    n = len(reward)
    i, j = np.nonzero(edge)
    data = np.fromstring(subprocess.check_output([binary, "--reference"], text=True), sep=" ")

    def model(x):
        supply, rate, h = x[:n], x[n:2*n], x[2*n:3*n]
        prob = np.zeros(edge.shape, dtype=x.dtype)
        prob[i, j] = ((h[i]-h[j])/distance[i, j])**x[-1]
        prob[i, j] /= prob.sum(axis=1)[i]
        prob *= np.exp(-rate[:, None]*distance)
        return prob, np.linalg.solve(np.eye(n)-prob.T, supply)

    # Holomorphic extension on a fixed edge set, including losses and splitting.
    def derivative(direction):
        _, through = model(params+1.e-20j*direction)
        return np.imag(through@reward)/1.e-20

    matrix, supply = model(params)
    gradient = np.array([derivative(d) for d in np.eye(len(params))])
    losses = supply*(1.-matrix.sum(axis=1)-stop-outlet)
    arrive = [paths(matrix, distance, stop, params[2*n:3*n], k) for k in range(n)]
    expected = np.r_[supply, supply*stop, supply*outlet, losses, gradient[:-1],
                     reward@supply, gradient[-1], np.ravel(arrive)]
    np.testing.assert_allclose(data, expected, atol=2.e-12, rtol=2.e-12)
    print(data.size, "transport checks, max absolute difference", np.max(abs(data-expected)))


if __name__ == "__main__":
    main(sys.argv[1])
