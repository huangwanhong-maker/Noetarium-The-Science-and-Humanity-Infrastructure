# Spherical Navigation Charts: Great Circles, Mercator Conformal Projection, and Rhumb Lines

## 1. Orthodromes vs. Loxodromes (`navigation::charts`)

On a sphere of radius $R$, the shortest path between two points $(\phi_1, \lambda_1)$ and $(\phi_2, \lambda_2)$ is the great-circle arc (orthodrome), whose central angle $\sigma$ is computed without small-angle cancellation via the Haversine formula $\sigma = 2\operatorname{atan2}(\sqrt{h}, \sqrt{1 - h})$ with $h = \sin^2(\Delta\phi/2) + \cos\phi_1 \cos\phi_2 \sin^2(\Delta\lambda/2)$ (symmetric under endpoint swap; Lean `R09`–`R10`).

A rhumb line (loxodrome) maintains constant true compass bearing $\theta$ across every meridian. Mapping latitude $\phi$ into Mercator isometric latitude $\psi(\phi) = \ln\tan(\pi/4 + \phi/2) = \operatorname{arsinh}(\tan\phi)$ (whose exact inverse is the Gudermannian $\phi = \arctan(\sinh\psi)$) turns loxodromes into straight lines of constant slope $\tan\theta = \Delta\lambda / \Delta\psi$ and exact arc length:

$$d_{\text{rhumb}} = R \sqrt{(\Delta\phi)^2 + (q\,\Delta\lambda)^2}, \qquad q = \begin{cases} \Delta\phi / \Delta\psi & \text{if } |\Delta\psi| > 0, \\ \cos\phi_1 & \text{if } \phi_1 = \phi_2. \end{cases}$$

Along meridians ($\Delta\lambda = 0$) and the equator ($\phi_1 = \phi_2 = 0$), great circles and rhumb lines coincide identically (Lean `R06`–`R07`). On oblique or mid-latitude trans-oceanic routes (e.g., Tokyo to San Francisco), the great circle arches poleward and strictly saves over $350\ \mathrm{km}$ compared to the constant-bearing loxodrome.

## References

- Snyder, J. P. (1987), *Map Projections: A Working Manual*, U.S. Geological Survey Professional Paper 1395.
- Bowditch, N. (2019), *The American Practical Navigator*, National Geospatial-Intelligence Agency Pub. 9.
