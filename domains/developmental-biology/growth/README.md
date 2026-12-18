# Geometric morphometrics of planar landmarks

For paired landmarks and replicate digitizations, use [bilateral shape analysis](bilateral.md) to separate directional and individual asymmetry from measurement error.

For repeated observations at known ages, fit an [intrinsic shape trajectory](trajectory.md) and estimate speed and prediction error in radians.

When only the contour is available, use [elliptic Fourier descriptors](outlines.md) to reconstruct a leaf boundary and measure asymmetry.

For changes in local length, area and orientation from corresponding landmarks, use [thin-plate splines and strain](deformation.md). These preserve position and size.

Use `<developmental_biology/growth/landmarks.hpp>` and link
`developmental_biology::growth`. A `Shape` takes a list of complex numbers
whose real and imaginary parts are the x and y coordinates of **ordered,
corresponding** landmarks. Use the same anatomical labels and coordinate
units throughout the sample.

```cpp
using namespace developmental_biology::growth;
Shape small({{0,0},{1,2},{0,3},{-1,2}});
Shape large({{0,0},{2,4},{0,7},{-2,4}});
Shape held_out({{0,0},{1.5,3},{0,5},{-1.5,3}});
auto model = tangent_pca({small,large});
auto scores = model.project(held_out);
auto fit = allometry({small,large});
auto predicted = fit.predict(held_out.centroid_size());
double error_radians = distance(predicted,held_out);
```

Two training specimens illustrate the interface. Statistical inference
needs adequate replication. The centroid size is the square root of the
sum of squared distances from the centroid, in the original units.

## What the geometry removes

Translation and positive scale are removed by centering and normalizing to
a unit complex vector. Rotation acts by a common phase. Kendall's planar
shape space of $k$ landmarks is complex projective space
$\mathbb{CP}^{k-2}$. The quotient retains reflection and landmark order.
The inner product is conjugate linear in its first argument.

For preshapes $x,y$, let $z=x^*y$. The distance is $\arccos|z|$ in radians,
calculated with `atan2` using the perpendicular residual. Alignment
multiplies $y$ by $\bar z/|z|$. When $z=0$ distance remains defined but
there is no unique shortest path. Operations requiring alignment reject
this cut locus within a numerical tolerance.

`horizontal` projects a displacement into the centered subspace orthogonal
to $x$ over the complex numbers. `log_map` scales the aligned residual to
geodesic length. `exp_map` follows a horizontal great circle.
`transport` rotates the initial unit velocity into the final one, fixes its
complex orthogonal complement in the tangent space, then restores the
target phase. These formulas apply to two-dimensional landmark data.
Landmarks on a three-dimensional surface require a different quotient.

## Training and prediction

1. Split specimens into training and evaluation sets before estimating
   a mean or axes. `intrinsic_mean` uses the first sample as a starting
   point and averages log maps with step reduction. Inspect the residual
   and convergence flag. Broad samples may have multiple local means.
2. `tangent_pca` fits a mean and diagonalizes the smaller of the real
   tangent covariance and specimen Gram matrix. Components use sample
   variances and are returned in decreasing order above numerical noise.
   The dense eigensolve has a dimension limit of 4096. Project held-out
   specimens with the saved model. Axis signs are arbitrary.
3. `allometry` fits a tangent-space least-squares regression on centered
   log centroid size. Its predictions have unit size and encode shape.
   The model rejects constant sizes and extrapolation past the shortest
   geodesic chart. Its residual sum of squares uses tangent coordinates.

`tests/check_growth.cpp` recovers variance and slope on a known geodesic
and checks both PCA matrix layouts. [reference.py](../tests/reference.py)
uses an independent real singular value decomposition to fit the rotation.

## Method survey

[Klingenberg's review](https://pmc.ncbi.nlm.nih.gov/articles/PMC4896994/)
distinguishes size, shape and form in allometry. [Plant cell shape](https://pmc.ncbi.nlm.nih.gov/articles/PMC3832843/)
reviews landmark and outline descriptions. A [2026 preprint on Procrustes
contamination](https://arxiv.org/abs/2601.18448) examines how aligning
test and training samples together can affect evaluation.
[Landmark shape spaces with induced metrics](https://arxiv.org/abs/2607.28064)
explores other choices of metric. Sliding landmarks, missing correspondences,
curved trajectory regression and explicit covariance between related specimens
are outside these routines.
