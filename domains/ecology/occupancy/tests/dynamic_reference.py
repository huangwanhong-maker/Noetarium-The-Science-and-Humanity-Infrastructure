"""Optional NumPy/SciPy check. Enumerate all 32 possible five-season histories.

This deliberately uses products in probability space over a short panel.
It fits the log-likelihood by complex-step gradients and a second optimizer,
then differences those gradients to estimate observed information.
"""
from itertools import product

import numpy as np
from scipy.optimize import minimize, root


def observations():
    # Use raw 32-bit MT19937 output so both programs can regenerate the panel.
    rng = np.random.RandomState(1776)

    def draw(threshold):
        return int(rng.randint(0, 2**32, dtype=np.uint32)) % 1000 < threshold

    visits = (2, 3, 2, 1, 3)
    obs = np.full((200, 5, 3), -1)
    for i in range(len(obs)):
        present = draw(450)
        for t, effort in enumerate(visits):
            if t:
                present = draw(740 if present else (380 if i % 2 else 140))
            for v in range(effort):
                if (i + 3*t + v) % 11:
                    obs[i, t, v] = int(present and draw(550 if v else 350))
    return obs


data = observations()
states = np.array(list(product([0, 1], repeat=5)))
valid = np.all((states[None, :, :] == 1) | (data.max(axis=2)[:, None, :] < 1), axis=2)
gains = np.sum(np.diff(states, axis=1) == 1, axis=1)
losses = np.sum(np.diff(states, axis=1) == -1, axis=1)
used = states[:, :-1].sum(axis=1)
ones, zeros = [], []
for slots in (data[:, :, :1], data[:, :, 1:]):
    ones.append(np.sum(slots == 1, axis=2) @ states.T)
    zeros.append(np.sum(slots == 0, axis=2) @ states.T)


def weights(theta):
    def sigmoid(x):
        return 1 / (1 + np.exp(-x))

    psi, _, _, extinction, p0, _ = sigmoid(theta)
    colonization = sigmoid(theta[1] + theta[2]*(np.arange(len(data)) % 2))[:, None]
    p1 = sigmoid(theta[4] + theta[5])
    return (valid * np.where(states[:, 0] == 1, psi, 1-psi)
            * colonization**gains * (1-colonization)**(4-used-gains)
            * extinction**losses * (1-extinction)**(used-losses)
            * p0**ones[0] * (1-p0)**zeros[0] * p1**ones[1] * (1-p1)**zeros[1])


def objective(theta):
    return -np.log(weights(theta).sum(axis=1)).sum()


def gradient(theta):
    return np.array([objective(theta + 1j*1e-18*d).imag / 1e-18 for d in np.eye(6)])


if __name__ == "__main__":
    seed = minimize(objective, np.zeros(6), jac=gradient, method="BFGS")
    optimum = root(gradient, seed.x)
    h = 1e-5
    theta = optimum.x
    info = np.array([(gradient(theta + h*d) - gradient(theta - h*d))/(2*h) for d in np.eye(6)])
    print("negative log-likelihood", objective(theta))
    print("coefficients", *theta)
    print("max score", np.max(np.abs(gradient(theta))))
    for row in np.linalg.inv(info):
        print(*row)
    w = weights(theta)
    posterior = w / w.sum(axis=1, keepdims=True)
    print("smoothed", *np.mean(posterior @ states, axis=0))
