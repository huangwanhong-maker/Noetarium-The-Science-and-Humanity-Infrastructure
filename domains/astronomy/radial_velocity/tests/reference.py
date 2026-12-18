"""Independent quadrature, automatic numerical kernel derivatives and kriging."""

import mpmath as mp
import numpy as np
from scipy.integrate import quad
from scipy.stats import multivariate_normal
from scipy.special import softmax, logsumexp
from scipy.optimize import brentq

mp.mp.dps = 40
np.set_printoptions(precision=15)


def signal(t, p):
    period, e, m0 = p
    m = 2 * np.pi * t / period + m0
    anomaly = brentq(lambda a: a - e * np.sin(a) - m, m - 1.0, m + 1.0, xtol=1e-14)
    nu = 2 * np.arctan2(np.sqrt(1 + e) * np.sin(anomaly / 2), np.sqrt(1 - e) * np.cos(anomaly / 2))
    return np.cos(nu) + e, np.sin(nu)


def average(t, width, p):
    if width == 0:
        return signal(t, p)
    return np.array(
        [
            quad(
                lambda z: signal(t + z * width, p)[i], -0.5, 0.5, epsabs=5e-14, epsrel=5e-14, limit=400
            )[0]
            for i in range(2)
        ]
    )


def orbit():
    for t, w in [(-0.1, 0.33), (4.5, 0.78), (-10.0, 25.92), (0.01, 11.7)]:
        print("Exposure", t, w, average(t, w, (11.7, 0.91, -0.04)))


def kriging():
    # time, observed, sd, channel, width
    train = [
        (0, 2, 0.6, 0, 0.1),
        (0.1, 4, 0.2, 2, 0),
        (0.9, 8, 0.7, 1, 0.12),
        (1.1, -1, 0.4, 0, 0.03),
        (1.9, 4, 0.8, 1, 0),
        (2.1, 2, 0.3, 2, 0),
        (3.0, 9, 0.5, 0, 0.3),
        (4.1, 6, 0.8, 1, 0.15),
        (5.3, 3, 0.3, 2, 0),
        (7.0, 1, 0.7, 0, 0),
        (8.0, 2, 0.4, 1, 0.4),
    ]
    future = [(0.3, 1, 0.5, 1, 0.2), (3.9, 3, 0.2, 2, 0), (8.4, -2, 0.5, 0, 0.25)]
    channels = [(0.5, 1.4, -0.3), (0.3, 1.1, 0.5), (0.15, -0.25, 0.12)]

    def process(lag):
        return mp.exp(-(lag**2) / (2 * 5**2) - 2 * mp.sin(mp.pi * lag / 4.3) ** 2 / 0.83**2)

    def cov(a, b):
        _, v, w = channels[a[3]]
        _, r, s = channels[b[3]]
        z = (mp.mpf(a[0]), mp.mpf(b[0]))

        def k(x, y):
            return process(x - y)

        return float(
            v * r * k(*z)
            + w * r * mp.diff(k, z, (1, 0))
            + v * s * mp.diff(k, z, (0, 1))
            + w * s * mp.diff(k, z, (1, 1))
        )

    def design(d):
        t, _, _, i, w = d
        return [float(i == j) for j in range(3)] + (
            [0.0, 0.0, 0.0] if i == 2 else [t - 2, *average(t - 2, w, (3.7, 0.4, 0.52))]
        )

    data = train + future
    y = np.array([x[1] for x in data])
    c = np.array([[cov(a, b) for b in data] for a in data])
    c += np.diag([a[2] ** 2 + channels[a[3]][0] ** 2 for a in data])
    x = np.array([design(row) for row in data])
    n = len(train)
    p = x.shape[1]
    aug = np.block([[c[:n, :n], x[:n]], [x[:n].T, np.zeros((p, p))]])
    rhs = np.hstack([c[n:, :n], x[n:]])
    theta = np.linalg.solve(aug, np.r_[y[:n], np.zeros(p)])
    pred = rhs @ theta
    pcov = c[n:, n:] - rhs @ np.linalg.solve(aug, rhs.T)
    print("Coefficients", theta[n:])
    print("Beta variance", np.diag(-np.linalg.inv(aug)[n:, n:]))
    print("Prediction", pred)
    print("Covariance", pcov)
    for r, m in [(y[:n] - x[:n] @ theta[n:], c[:n, :n]), (y[n:] - pred, pcov)]:
        chi = r @ np.linalg.solve(m, r)
        print(
            "Chi2, log likelihood",
            chi,
            -0.5 * (chi + np.linalg.slogdet(m)[1] + len(m) * np.log(2 * np.pi)),
        )
    print("Signed activity", cov(train[1], train[6]), cov(train[6], train[1]), cov(train[3], train[3]))

    # Integrate linear coefficients in data space, then condition a
    # single multivariate Normal and a mixture of two such distributions.
    beta0 = np.array([1.0, 2.0, 3.0, 0.0, 0.0, 0.0])
    weights = np.array([0.75, 0.25])
    means, matrices, joint, training = [], [], [], []
    for sd in ([5.0, 3.0, 4.0, 0.5, 0.0, 0.0], [5.0, 3.0, 4.0, 0.5, 2.0, 2.0]):
        sigma = np.diag(np.square(sd))
        m = x @ beta0
        z = c + x @ sigma @ x.T
        training.append(multivariate_normal.logpdf(y[:n], m[:n], z[:n, :n]))
        joint.append(multivariate_normal.logpdf(y, m, z))
        precision = np.linalg.inv(z[:n, :n])
        gain = z[n:, :n] @ precision
        means.append(m[n:] + gain @ (y[:n] - m[:n]))
        matrices.append(z[n:, n:] - gain @ z[:n, n:])
    gain = sigma @ x[:n].T @ precision
    print("Proper posterior", beta0 + gain @ (y[:n] - m[:n]))
    print("Proper variance", np.diag(sigma - gain @ x[:n] @ sigma))
    print("Log evidences", training)
    print("Proper forecast", means[1], matrices[1], joint[1] - training[1])
    prob = softmax(np.log(weights) + training)
    average_mean = prob @ np.array(means)
    total_cov = sum(
        w * (g + np.outer(b - average_mean, b - average_mean)) for w, b, g in zip(prob, means, matrices)
    )
    mixture_log = logsumexp(training, b=weights)
    print(
        "Mixture", prob, average_mean, total_cov, mixture_log, logsumexp(joint, b=weights) - mixture_log
    )


if __name__ == "__main__":
    orbit()
    kriging()
