# Elliptic Fourier analysis of plant outlines

[`outlines.hpp`](include/developmental_biology/growth/outlines.hpp)
summarizes a closed planar boundary as a sum of ellipses. A biological
example is a leaf whose homologous positions along the margin are hard
to identify. The input is an ordered polygon. Each specimen can have
a different number of points. Link `developmental_biology::growth` with
C++20.

```cpp
#include <developmental_biology/growth/outlines.hpp>
#include <iostream>

int main() {
  using namespace developmental_biology::growth;
  Landmarks blade{{0,0},{1,.4},{.7,1.3},{0,3.7},{-.7,1.3},{-1,.4}};
  auto edited = blade;
  edited[1] += Complex{.22,.09};
  EllipticFourier a(blade,20), b(edited,20);
  std::cout << outline_distance(a,b) << "\n";
  std::cout << a.bilateral_asymmetry(blade[3]) << " "
            << b.bilateral_asymmetry(edited[3]) << "\n";
  std::cout << b.retained_power(6) << " " << b.rms_error(6) << "\n";
}
```

The first point in this example is the anatomical base and vertex 3
is the tip. The two sides of the first blade mirror one another.
Moving one vertex increases the bilateral error. This illustration
uses synthetic outlines.

## Arc length and reconstruction

`EllipticFourier(points,order)` includes the closing edge automatically.
A single repeated first vertex at the end is accepted. Reject
self-intersections, touches between nonadjacent edges, backtracking,
unresolved edges, and degenerate areas. Orientation is preserved in
the raw descriptors. `polygon_area()` is positive for counterclockwise
traversal. `perimeter()` includes the closing edge.

Let $t$ be the fraction of total perimeter from the first point.
With complex numbers as two-dimensional vectors the truncated curve is

$$
f_H(t)=m+\sum_{n=1}^H
\big(C_n\cos(2\pi n t)+S_n\sin(2\pi n t)\big).
$$

`center()` returns the arc-length mean $m$. For each entry in
`coefficients()`, `cosine` is $C_n=(a_n,c_n)$ and `sine` is
$S_n=(b_n,d_n)$ in the
[Kuhl and Giardina convention](https://doi.org/10.1016/0146-664X(82)90034-X).
For an edge from arc fraction $u$ to $v$ with constant velocity $q$,
its contribution to $C_n$ is
$2q[\cos(\omega v)-\cos(\omega u)]/\omega^2$ for $\omega=2\pi n$.
Replace cosines by sines for $S_n$. The implementation uses half-angle
identities and a translated, scaled polygon to retain precision.

| Operation | Interpretation |
| --- | --- |
| `point(t,H)` | Periodic reconstructed location at the original arc fraction |
| `reconstructed_area(H)` | Signed area $\pi\sum n\det(C_n,S_n)$ by Green's formula |
| `retained_power(H)` | Fraction of original centered boundary variance explained |
| `rms_error(H)` | Root mean square displacement from the piecewise linear input at corresponding arc fractions |

Omit $H$ to use every stored harmonic. Order zero in a query gives only
the mean. For power and error, integrate the original polygon's centered
second moment $V$ along each edge exactly. Parseval gives squared error
$V-\tfrac12\sum_{n=1}^H(|C_n|^2+|S_n|^2)$. Subdividing a straight edge
preserves these descriptors in exact arithmetic. Very small residuals
can be lost when subtracting nearly equal powers. A truncated curve can
round sharp corners or intersect itself. Its area includes winding and
its parameter is generally nonuniform along the reconstructed curve.

## Comparing specimens

`normalized()` first makes traversal counterclockwise. The principal
right singular direction of the first ellipse sets the arc phase. A
complex division makes its major semiaxis real and of unit length.
The opposite choice of that axis changes the sign of every even
harmonic. The implementation picks a sign using a dominant real
component of the even harmonics, with near ties resolved by scan order.
Such a sign convention can jump as an outline varies.

`outline_distance(a,b)` handles this last ambiguity by testing **both**
sign choices. The value is the smaller root mean square distance of
the normalized reconstructions over a full period. Use equal orders.
The comparison removes translation, rotation, positive scale, cyclic
start and traversal direction. Specimen reflection is retained.
Normalization rejects a negligible first harmonic and a nearly circular
first ellipse whose squared semiaxis gap is at most $10^{-10}$ times
their squared sum. Raw coefficients and anatomical comparisons remain
available. Rankings may be sensitive to noise close to that limit.

## Biological orientation

`bilateral_asymmetry(tip,H)` uses a supplied tip and the first point of
the polygon as the base. Express $f_H$ relative to that base, dividing
by the complex vector from base to tip to obtain $g$. The measure is

$$
\left(\int_0^1 |g(t)-\overline{g(-t)}|^2\,dt\right)^{1/2}.
$$

This compares reflected positions on opposite sides at equal traveled
arc fractions in units of base-to-tip length. The computation includes
the displacement of the perimeter mean from the axis. It depends on
the marked base and direction. Petiole inclusion, asymmetric landmark
placement or a difference in side lengths can all change the result.
No correspondence along veins or fitted optimal mirror line is implied.

## Checks and limits

[41 checks](tests/check_outlines.cpp) include exact triangular-wave
coefficients for a diamond, edge subdivision, cyclic and reversed
samples, visibility of a reflection, and aberrant contours.
Run `python3 -B tests/outlines_reference.py` with NumPy and
[PyEFD 1.7.0](https://pyefd.readthedocs.io/en/latest/_modules/pyefd.html)
for the [independent reference](tests/outlines_reference.py).
The six raw harmonics agreed within $7\times10^{-16}$ in the tested
build. Independent Gaussian quadrature on each edge gave reconstruction
RMS 0.06047657 and bilateral error 0.10829524.

For $N$ vertices the simple-polygon validation takes $O(N^2)$ work.
Harmonic integration takes $O(NH)$ work and $O(N+H)$ memory. The maximum
order is 65536. More harmonics cannot recover detail missing from the
digitized boundary. Validate the chosen order against repeat tracings
and the size of the structures of interest.

[Wu et al. (2026)](https://doi.org/10.1111/2041-210x.70330) investigate
complete descriptor normalization for morphological comparisons.
The [LeafContourEFD preprint](https://doi.org/10.64898/2026.04.16.718881)
addresses leaf orientation and lateral asymmetry in an image workflow.
This module starts with the extracted polygon and defines its comparison
and bilateral statistic explicitly above. Its external coefficient
comparison covers the raw descriptors.
