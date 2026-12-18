"""Solve the augmented universal kriging system directly, including Lagrange multipliers."""
import numpy as np
from scipy.spatial.distance import cdist
from scipy.special import ndtr

# Last column is the covariate, excluded from the anisotropic distance.
x = np.array([[0, 0, .5], [1, 0, .8], [0, 1, .15], [1, 1, .6], [.6, .3, .9], [2, 0, .7]])
q = np.array([[.2, .4, .1], [.8, .9, .3], [1.5, .7, .45], [.5, .5, .9]])
values = np.array([12, 16, 10, 14, 14, 17])
noise = np.array([.2, .3, .1, .4, .2, .5])
f = np.column_stack([np.ones(len(x)), x[:, 2]])
g = np.column_stack([np.ones(len(q)), q[:, 2]])


def cov(a, b):
    c, s = np.cos(.3), np.sin(.3)
    transform = np.array([[c, -s], [s, c]]) / np.array([1.2, .6])
    return 4 * np.exp(-cdist(a[:, :2] @ transform, b[:, :2] @ transform))


a = np.block([[cov(x, x) + np.diag(noise), f], [f.T, np.zeros((2, 2))]])
b = np.vstack([cov(x, q), g.T])
sol = np.linalg.solve(a, b)
mu = values @ sol[:len(values)]
post = cov(q, q) - b.T @ sol
pop = np.array([100., 200., 300., 0.])
w = pop / pop.sum()
print(mu)
print(np.diag(post))
print(w @ mu, w @ post @ w, pop @ ndtr((mu - 13) / np.sqrt(np.diag(post))))
print((w @ post[:, 3])**2 / (post[3, 3] + .15))
