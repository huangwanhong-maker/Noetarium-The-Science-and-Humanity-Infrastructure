"""Independent references for check_sar.cpp, using NumPy and SciPy.

The complex covariance tail integrates the Jacobi eigenvalue density directly.
A separate Monte Carlo check starts from independent complex normal samples.
"""

import numpy as np
from scipy import integrate, special, stats


def jacobi_tail(loss, looks):
    # Eigenvalues x,y in (0,1) of A (A+B)^-1 under the equal-covariance null.
    # Their joint density is proportional to (x-y)^2 times two Beta(a,a)
    # densities. The loss is -log[16 x(1-x) y(1-y)].
    a, r = looks - 1, np.exp(-loss)

    def endpoint(t):
        return .5*t / (1 + np.sqrt(1 - min(t, 1))) if t <= 1 else .5

    def density(x):
        # Sum contributions from [0,z] and [1-z,1] for y by symmetry.
        z = endpoint(r / (4*x*(1-x)))
        p0 = special.betainc(a, a, z)
        p1 = .5 * special.betainc(a+1, a, z)
        p2 = .5 * (a+1)/(2*a+1) * special.betainc(a+2, a, z)
        part = (x*x + (1-x)**2)*p0 - 2*p1 + 2*p2
        return part * (x*(1-x))**(a-1) / special.beta(a, a)

    # E[(X-Y)^2] for independent beta draws is 1/(2(2a+1)).
    points = [endpoint(r)]
    return 4*(2*a+1)*integrate.quad(density, 0, .5, points=points, epsabs=1e-18, epsrel=1e-11, limit=400)[0]


def monte_carlo(loss, looks, repeats=200000):
    rng = np.random.default_rng(8675309)
    count = 0
    for start in range(0, repeats, 5000):
        shape = (min(repeats-start, 5000), 2, 2, looks)
        z = rng.normal(size=shape) + 1j*rng.normal(size=shape)
        w = z @ z.conj().swapaxes(-1, -2)
        observed = (2*np.linalg.slogdet(w.mean(axis=1))[1] -
                    np.linalg.slogdet(w)[1].sum(axis=1))
        count += (observed >= loss).sum()
    return count/repeats


def check():
    np.set_printoptions(precision=15)
    print('Kuan')
    y = np.array([[1, 1, 2], [1, 10, np.nan], [3, 1, 2.]])
    for i, j in ((0, 0), (1, 1), (2, 2)):
        window = y[max(0, i-1):i+2, max(0, j-1):j+2]
        m, v = np.nanmean(window), np.nanvar(window, ddof=1)
        k = max(0, (v-m*m/4)/1.25)/v
        print(i, j, m, v, k, m + k*(y[i, j]-m))
    for l1, l2 in ((4.4, 7), (1, 1), (12, 2), (200, 100)):
        before, after = .12, .012
        f = stats.f(2*l2, 2*l1)
        p = [stats.gamma.sf(before, l1, scale=10**-1.4 / l1),
             stats.gamma.cdf(after, l2, scale=10**-1.7 / l2),
             f.cdf(after/before*10**.6)]
        print('looks', l1, l2, 'tails', f.cdf(.1), f.sf(.1), 'CI in dB',
              -10-10*np.log10(f.ppf([.975, .025])), 'joint terms', p)
    raw = [.025, 1, .01, .025, .8, .004]
    for method in ('bh', 'by'):
        print(method, stats.false_discovery_control(raw, method=method))

    z = np.array([[1+2j, .5j, -.4+1j, -.7j], [2-.5j, -1-1j, 1.8j, .4]])
    a = z @ z.conj().T / z.shape[1]
    b = np.array([[.5, -.2-.1j], [-.2+.1j, 3.]])
    print('covariance', a)
    eig = np.linalg.eigvalsh(a)
    degree = np.sqrt(1-4*np.linalg.det(a).real/np.trace(a).real**2)
    print('eigenvalues', eig, 'DOP', degree, 'entropy', stats.entropy(eig, base=2),
          'DpRVI', 1-degree*max(eig)/eig.sum())
    gamma = a[0, 1] / np.sqrt(a[0, 0]*a[1, 1])
    print('coherence', abs(gamma), 'phase', np.angle(gamma), 'p', stats.beta.sf(abs(gamma)**2, 1, 3),
          'high-coherence SD', np.sqrt((1/abs(gamma)**2-1)/8))
    loss = (2*np.linalg.slogdet((a+b)/2)[1] - np.linalg.slogdet(a)[1] - np.linalg.slogdet(b)[1])
    print('loss', loss)
    for looks in (2, 4, 7.5, 50):
        print('Jacobi', looks, jacobi_tail(loss, looks))
    p = monte_carlo(loss, 4)
    print('Monte Carlo', p)
    assert abs(p-jacobi_tail(loss, 4)) < .005


if __name__ == '__main__':
    check()
