"""Independent small checks for vertex.hpp and landmarks.hpp. No file inputs."""
from sympy import Matrix, Rational, diff, hessian, sqrt, symbols
import numpy as np


def mechanics():
    coords = symbols("p:12")
    x = [Matrix(coords[i:i+2]) for i in range(0, 12, 2)]
    values = [0, 0, .8, -.18, 2, 0, 2.2, .83, 1.15, 1.27, 0, 1]
    displacement = [.5, .4, -.6, .9, .71, -.83, .2, .35, -.25, .15, .27, -.23]
    at = dict(zip(coords, (Rational(str(a)) for a in values)))
    v = Matrix([Rational(str(a)) for a in displacement])

    def length(i, j):
        d = x[i] - x[j]
        return sqrt(d.dot(d))

    energy = 0
    for face, ka, kp in [([0, 1, 4, 5], 3, Rational(1, 5)),
                         ([1, 2, 3, 4], 4, Rational(7, 10))]:
        edges = list(zip(face, face[1:] + face[:1]))
        perimeter = sum(length(i, j) for i, j in edges)
        area = sum(Matrix.hstack(x[i], x[j]).det() for i, j in edges) / 2
        energy += (ka * (area - 1)**2 + kp * (perimeter - 4)**2) / 2
    energy += sum(length(i, (i+1) % 6) for i in range(6))/10 - Rational(37, 100)*length(1, 4)
    print("energy", energy.xreplace(at).evalf(18))
    print("force component", -diff(energy, coords[3]).xreplace(at).evalf(18))
    curvature = v.dot(hessian(energy, coords).xreplace(at) * v)
    print("directional curvature", curvature.evalf(18))


def shapes():
    a = np.array([[1, 0], [0, 1], [-1, 0], [0, -1]], dtype=float)
    b = np.array([[0, 0], [1, 2], [.3, 3], [-.7, 1]], dtype=float)
    b -= b.mean(axis=0)
    a /= np.linalg.norm(a)
    b /= np.linalg.norm(b)
    u, _, vt = np.linalg.svd(a.T @ b)
    rotation = u @ np.diag([1, np.linalg.det(u @ vt)]) @ vt
    print("shape distance", 2*np.arcsin(.5*np.linalg.norm(a @ rotation-b)))


if __name__ == "__main__":
    mechanics()
    shapes()
