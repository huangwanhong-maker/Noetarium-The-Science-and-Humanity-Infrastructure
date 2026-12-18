"""Reproduce the finite-box reference values in check_reconstruction.cpp.

Python 3 and NumPy. No files read or written. A full FFT and dense periodic
tent functions serve as a check on packed transforms and local stencils.
"""
import numpy as np

n, side = 10, 100.0
axis = np.array([2.0, -1.0, 2.0]) / 3
bias, growth, radius = 1.7, 0.72, 8.5
j = np.arange(173)
xyz = np.stack(((13*j*j + 7) % 521 / 5, (17*j + 3) % 401 / 4 - 5,
                (j*j + 31*j) % 607 / 6), axis=1)
weights = 0.25 + (j % 9) / 4
uniform = (np.indices((n,)*3).reshape(3, -1).T + 0.5) * side / n


def tents(points):
    offsets = points[:, :, None] * (n/side) - np.arange(n)
    offsets -= n * np.rint(offsets/n)
    a, b, c = np.maximum(0, 1 - np.abs(offsets)).transpose(1, 0, 2)
    return np.einsum('hi,hj,hk->hijk', a, b, c).reshape(len(points), -1)


def density(points, w):
    return ((w @ tents(points)) * (n**3 / w.sum()) - 1).reshape((n,)*3)


ks = np.fft.fftfreq(n, side/n) * (2*np.pi)
K = np.stack(np.meshgrid(ks, ks, ks, indexing='ij'), axis=-1)
k2 = (K*K).sum(axis=-1)
k = np.sqrt(k2)
mu = np.divide(K @ axis, k, out=np.zeros_like(k), where=k > 0)
pre = density(xyz, weights)
keep = (k > 0) & (np.abs(K).max(axis=-1) < np.pi*n/side)
S = np.zeros_like(K, dtype=complex)
S[keep] = (1j * K[keep] * (np.fft.fftn(pre)[keep] * np.exp(-k2[keep]*radius**2/2)
                            / (k2[keep] * (bias + growth*mu[keep]**2)))[:, None])
S = np.fft.ifftn(S, axes=(0, 1, 2)).real
np.set_printoptions(precision=16)
print('S[2,3,4]', S[2, 3, 4])


def move(x, f):
    shift = tents(x) @ S.reshape(-1, 3)
    return (x - shift - f*np.outer(shift @ axis, axis)) % side


displaced = move(xyz, growth)
print('displaced[0]', displaced[0])
W = np.sinc(K * side/(2*np.pi*n)).prod(axis=-1)**2
shell = (k >= 0.13) & (k < 0.19)
L = np.polynomial.legendre.legvander(mu[shell], 4)[:, ::2] * [1, 5, 9]
B = np.fft.fftn(pre)[shell] / W[shell]
print('modes, k', k[shell].size, k[shell].mean())
for name, f in [('RecSym', growth), ('RecIso', 0.0)]:
    shifted = move(uniform, f)
    reconstructed = density(displaced, weights) - density(shifted, np.ones(len(uniform)))
    print(name, 'shifted[70]', shifted[70], 'density norm', np.linalg.norm(reconstructed))
    A = np.fft.fftn(reconstructed)[shell] / W[shell]
    for u, v in [(A, A), (B, B), (A, B)]:
        print('P0, P2, P4', (u*v.conj()).real @ L * side**3 / n**6 / len(A))
