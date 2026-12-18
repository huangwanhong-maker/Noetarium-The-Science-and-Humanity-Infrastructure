"""Independent finite GLS and dense pixel-space subtraction checks.

Run with NumPy and SciPy. The subtraction calculation uses no Fourier transforms.
"""

import numpy as np
from scipy import linalg, special


def finite():
    i = np.arange(30)
    x, y = i % 6, i // 6
    signal = np.cos(.41*i)*3 + .08*i*i
    variance = 1.+.1*i
    corr = .2 ** (abs(x[:, None]-x) + abs(y[:, None]-y))
    use = (i != 8) & (i != 15)

    def mass(t, sigma):
        return special.ndtr((t+.5)/sigma)-special.ndtr((t-.5)/sigma)

    a = np.column_stack([mass(x-2.1, .9)*mass(y-2.2, 1.1),
                         mass(x-2.8, 1.2)*mass(y-1.9, .8), np.ones(30), x-2.5, y-2])
    cov = corr*np.sqrt(variance[:, None]*variance)
    w = linalg.inv(cov[use][:, use])
    cov_params = linalg.inv(a[use].T @ w @ a[use])
    result = cov_params @ (a[use].T @ w @ signal[use])
    residual = signal[use] - a[use] @ result
    print("GLS", result, cov_params[:2, :2], residual @ w @ residual)


def paired():
    # The null model has one common, unconstrained sky per pixel and a
    # constant offset in the science image. Project out this whole subspace.
    n = 20
    i = np.arange(n)
    center = (2, 2)

    def forward(indices, psf, throughput):
        p = np.zeros(n)
        p[indices] = psf
        return throughput*np.array([
            np.roll(p.reshape(4, 5), (j//5-center[1], j % 5-center[0]), axis=(0, 1)).ravel()
            for j in i]).T

    ref = forward([12, 13, 11, 7, 17], [.48, .17, .12, .15, .08], 1.7)
    sci = forward([12, 11, 7, 17, 18], [.39, .24, .14, .13, .10], .8)
    images = np.r_[np.cos(i*.5)+.1*i, .3*i+np.sin(.81*i)]
    nominal = np.repeat([1.8, 3.1], n)
    actual = np.r_[1.8+.17*i, 3.1+.02*i*i]
    null = np.column_stack([np.vstack([ref, sci]), np.repeat([0., 1.], n)])
    response = np.vstack([np.zeros_like(sci), sci])
    u = linalg.null_space((null / np.sqrt(nominal[:, None])).T)
    contrast = (u/np.sqrt(nominal[:, None])).T
    templates = contrast @ response
    weights = templates.T @ contrast / np.sum(templates**2, axis=0)[:, None]
    gram = templates.T @ templates
    corr = gram / np.sqrt(np.diag(gram)[:, None] * np.diag(gram))
    pick = [0, 6, 7, 14, 19]
    print("retained", u.shape[1], "flux", (weights @ images)[pick])
    print("SD nominal", np.sqrt((weights**2 @ nominal)[pick]))
    print("SD propagated", np.sqrt((weights**2 @ actual)[pick]))
    print("correlation relative to 6", corr[6, pick])
    joint = linalg.pinv(templates[:, [6, 7]]) @ contrast
    print("joint", joint @ images)
    print("joint covariance nominal", (joint*nominal) @ joint.T)
    print("joint covariance propagated", (joint*actual) @ joint.T)


if __name__ == "__main__":
    np.set_printoptions(precision=15)
    finite()
    paired()
