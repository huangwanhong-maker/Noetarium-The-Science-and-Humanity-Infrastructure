# Spatial fluctuations and what sensors see

*Draft. Header-only C++20, target `klimax::fluctuations`.*

Two connected sites can fluctuate strongly in opposite directions. Their average can remain quiet. Distinguish the growth of a perturbation, the fluctuations actually excited by the forcing, and the part of those fluctuations a monitor records.

## A slowing spatial contrast

```cpp
#include <klimax/fluctuations/exposure.hpp>
#include <iostream>
#include <iomanip>

int main() {
  using namespace klimax::fluctuations;
  Matrix j(2);
  j.a = {.8, 1., -1.8, -1.};
  Graph pair(2, {{0,1}});
  Vector x{.5, 0, -.5, 0};
  for (double diffusivity : {.5, .95, .999, 1.01}) {
    Dynamics d(pair, j, Vector{.1, diffusivity});
    std::cout << std::setprecision(6) << diffusivity << "  " << d.growth();
    if (d.diffusion_unstable()) {
      std::cout << "  unstable\n";
      continue;
    }
    Stationary law(d, {Matrix::identity(2), Matrix(2), {}});
    auto stats = spatial_moments(law, Vector{1,0});
    std::cout << "  " << stats.mean_variance << "  " << stats.dispersion
              << "  " << law.covariance(x,x,5)/law.covariance(x,x) << '\n';
  }
}
```

| Diffusivity of the second coordinate | Leading growth rate | Variance of spatial mean | Expected spatial variance | Contrast correlation at lag 5 |
|---:|---:|---:|---:|---:|
| 0.5 | −0.100000 | 3.75 | 1.667 | 0.047 |
| 0.95 | −0.026390 | 3.75 | 17.156 | 0.881 |
| 0.999 | −0.000501 | 3.75 | 867.842 | 0.998 |
| 1.01 | +0.004949 | Unstable | Unstable | Unstable |

The Laplacian eigenvalues are 0 and 2. The uniform mode has trace −0.2 and determinant 1. The contrast mode has determinant $1.2(1-d)$, where $d$ is the varied diffusivity. It crosses zero at $d=1$. The variance of the mean is constant because diffusion drops out of the uniform mode. As a second experiment, replace the site covariance by zero and supply `{{1,0,1,0}}` as the shared source. It drives the two sites identically and never excites the contrast. The contrast variance then vanishes even as the decay rate approaches zero.

These are linear fluctuations near an assumed equilibrium. In a nonlinear system a very large predicted variance can invalidate the linearization before the stability boundary. The positive growth rate diagnoses linear instability. Determining the eventual spatial pattern, reversibility or basin of attraction requires additional dynamics.

## Modes, transients and forcing

[`Graph` and `Dynamics`](include/klimax/fluctuations/modes.hpp) implement an undirected graph with positive edge weights and the unnormalized Laplacian $L$. Weights of parallel links add. The state vector is stored by site, with all $p$ coordinates of one site together. Each local Jacobian is the same $J$ and $D$ is a diagonal matrix of nonnegative diffusivities. Choose consistent units so that $J$ and $\lambda D$ have units of inverse time. Zero diffusion allows a local hidden coordinate, such as a colored external drive modeled by its own stable linear equation.

Diagonalize $L=U\Lambda U^\top$. In spatial component $k$ the local generator is $A_k=J-\lambda_k D$. This is the [network instability calculation of Nakao and Mikhailov](https://arxiv.org/abs/1005.1986). A disconnected graph has one zero mode per component. The constructor checks this count from connectivity and rejects unresolved positive eigenvalues. The eigenvectors returned by `basis()` are columns. The orientation within a repeated eigenspace is arbitrary.

| Diagnostic | Definition and use |
|---|---|
| `leading.real()` | Largest real part of a local mode eigenvalue. A positive value implies long-run growth. The imaginary part of the selected eigenvalue gives one angular frequency when the leading pair oscillates. |
| `reactivity` | Largest eigenvalue of $(A_k+A_k^\top)/2$. A positive value permits initial Euclidean norm growth. |
| `gain(t)` | Largest singular value of $e^{tA_k}$, the maximal amplitude factor at a specified time. The matrix $\left(\begin{smallmatrix}-1&4\\0&-1\end{smallmatrix}\right)$ has gain $(2+\sqrt5)/e>1$ at unit time even though both eigenvalues equal −1. |
| `diffusion_unstable()` | The local equilibrium is linearly stable and some nonuniform graph mode grows. The implemented test includes oscillatory instabilities. Review the magnitudes close to numerical zero. |

Reactivity and finite-time gain depend on coordinate scales. Define the norm before comparing physical variables with different units. See [Caswell and Neubert](https://pubmed.ncbi.nlm.nih.gov/19886478/) on detecting reactivity. The related [Physis reaction–diffusion methods](https://github.com/huangwanhong-maker/physis/blob/b6b1f6439318cba6a3af72a96685acc31e2bd998/chemistry/include/physis/chemistry/reaction_diffusion.hpp) include two-species continuum bands. A finite graph only realizes its own discrete spectrum.

### Where the fluctuations come from

[`Stationary`](include/klimax/fluctuations/stationary.hpp) accepts only strictly stable modes. In physical coordinates the process is $dX=A X\,dt+B\,dW$, with
$$
 A=I\otimes J-L\otimes D,\qquad BB^\top=I\otimes Q_s+L\otimes Q_e+\sum_r b_rb_r^\top .
$$

Supply the symmetric positive semidefinite covariance rates $Q_s,Q_e$ as `site` and `link`. The first is independent across sites. The second injects equal and opposite increments across each edge at a rate proportional to its weight. Their units are coordinate products per unit time, with the link rate per unit graph weight. Each site-major `shared` vector $b_r$ is the signed loading of an independent scalar Wiener process. A localized source can be supplied this way too.

Write $g_r=(U^\top\otimes I)b_r$. A shared source generally couples **distinct** spatial modes. Each block of the stationary covariance satisfies

$$
 A_k C_{kl}+C_{kl} A_l^\top=-
 \left[\delta_{kl}(Q_s+\lambda_k Q_e)+
 \sum_r g_{rk}g_{rl}^\top\right].
$$

Diagonal blocks use the [Kinesis Lyapunov solve](https://github.com/huangwanhong-maker/kinesis/blob/89f29c96c6148c131c3d0ed8e71caf9cf1c7fd74/transitions/include/kinesis/transitions/linear.hpp). Off-diagonal blocks use a Sylvester solve. The code checks equation residuals and symmetry by construction. A repeated eigenvalue calls for a whole-subspace calculation or a specified physical sensor. An individual diagonal entry in an arbitrary basis of the eigenspace can change.

[Network linear noise analysis](https://arxiv.org/abs/1305.7318) describes spatial spectra of stochastic reaction–diffusion systems. Here the user supplies the noise rates, so different physical forcing laws can be compared with the same deterministic drift. In particular a peak in a spectrum can occur in a stable system. See [noise-induced temporal dynamics](https://doi.org/10.1103/PhysRevE.87.042719).

### Measurements and spatial summaries

`covariance(h,g,t)` gives $\operatorname{Cov}(h^\top X(s+t),g^\top X(s))$. At positive lag the kernel is $e^{tA}C$. At negative lag exchange the two loadings and use the opposite lag. `spectrum(h,g,omega)` integrates with $e^{-i\omega t}$. It is the corresponding entry of $(i\omega I-A)^{-1}BB^\top(-i\omega I-A^\top)^{-1}$. The implementation solves for the two half transforms using real block matrices. The inverse transform carries $1/(2\pi)$.

For an identical local sensor at every node, `spatial_moments` reports the variance of the spatial mean, expected population variance across nodes, expected edge-weighted squared differences per node, and the variance after centering each connected component separately. These are zero-mean fluctuation contributions. Add the deterministic spatial variance of the local equilibrium when modeling a heterogeneous snapshot. [A 2026 preprint on network warning signals](https://arxiv.org/abs/2608.15476) studies the separation of structural and fluctuation terms. [Estimating dispersion from noisy observations](https://arxiv.org/abs/2510.01959) addresses the inverse question. Temporal change in a fitted dispersion curve also depends on how observations were taken.

## Irregular measurements with overlap

Suppose a slow scalar variable is measured through two overlapping exposures, followed by a request for the state at a later time. Each reading has error variance 0.04.

```cpp
#include <klimax/fluctuations/exposure.hpp>
#include <iostream>

int main() {
  using namespace klimax::fluctuations;
  Matrix drift(1), power(1);
  drift(0,0) = -.5;
  power(0,0) = 1.;
  Stationary state(Dynamics(Graph(1,{}), drift, Vector{0}), {power, Matrix(1), {}});
  std::vector<Exposure> windows{
    {{1}, 0, 1, .04}, {{1}, .5, 2, .04}, {{1}, 2.5, 2.5}
  };
  auto covariance = exposure_covariance(state, windows);
  auto prediction = condition(covariance, Vector{.2, .6});
  std::cout << prediction.mean[0] << " " << prediction.covariance(0,0) << '\n';
}
```

The latent prediction at time 2.5 has mean 0.482575 and variance 0.613433. Without the two observations the stationary variance is 1.

[`Exposure`](include/klimax/fluctuations/exposure.hpp) returns a time **average** on $[a,b]$, with equal endpoints denoting a point measurement. Multiply the loading by duration for an integral and specify the error variance in the resulting units. Independent measurement noise adds only to the diagonal. Common process noise is already in the kernel. If known recording errors are correlated, add their joint covariance to the kernel separately, avoiding double counting.

For $Z=tA_k$ compute $\phi_1(Z)=\int_0^1 e^{sZ}ds$ and $\phi_2(Z)=\int_0^1(1-s)e^{sZ}ds$ by an augmented block exponential. Subtracting two almost equal exponentials would lose precision at short times. For disjoint windows of lengths $u,v$ with gap $g$ and the first window later, replace $e^{tA_k}$ in the lag kernel by

$$
 \phi_1(uA_k)e^{gA_k}\phi_1(vA_k).
$$

For a common window of width $u$, add the two time orderings with $\phi_2(uA_k)$ and exchanged sensors. Its zero-width limit uses $\phi_2(0)=I/2$. Split arbitrary overlaps at the shared endpoints, using the product of the relative lengths of the two pieces as weight. A point reading keeps unit weight. This procedure also covers a point inside a long window.

`condition` takes a covariance for observations followed by queries, and the observed residuals after subtracting a known mean. It returns Gaussian log likelihood, residuals whitened in the supplied order and the conditional means and covariance of the queries. A query before the end of the data gives a smoothed estimate. Positive query error variance predicts a new noisy measurement. Supply zero query variance for a latent projection. The observed block must be numerically positive definite. Duplicate noiseless observations should be combined outside the solve. Parameters learned on the same data require additional uncertainty assessment.

## From exposures to inference

[Quadratic indicators and Gaussian model comparison](indicators.md) account for correlated observation windows, fixed differences among sites and reporting errors. In a six-exposure example, allowing separate unknown site baselines reduces the expected evidence for a slower spatial contrast from 16.83 to 0.89 nats.

## Verification and limits

```sh
cmake -S foundations/klimax -B build/fluctuations -DCMAKE_BUILD_TYPE=Release
cmake --build build/fluctuations --target check_klimax_fluctuations check_klimax_exposure
ctest --test-dir build/fluctuations -R '^check_klimax_(fluctuations|exposure)$' --output-on-failure
OPENBLAS_NUM_THREADS=1 python foundations/klimax/fluctuations/tests/reference.py \
  build/fluctuations/check_klimax_exposure
```

The C++ checks require the sibling foundations and work offline. The optional [SciPy calculation](tests/reference.py) assembles one physical-coordinate drift and noise matrix, solves the full Lyapunov equation by Schur reduction, and integrates the lag kernel by adaptive quadrature using the density of the difference of two uniform times. Its 217 comparisons cover the growth and transient factors, spatial moments, lag and spectral phases, all entries of an 11-window covariance, predictions, innovations and likelihood.

With $n$ sites and $p\le12$ local variables, graph diagonalization takes $O(n^3)$ time. Each small stationary block uses $O(p^6)$ work. Without shared forcing there are $n$ blocks. With shared inputs there can be $n(n+1)/2$ solves and $O(n^2p^2)$ storage. For $m$ windows the dense kernel needs up to $O(nm^2)$ small block exponentials and products, with order at most $3p$. The implementation caches lengths and gaps within one mode. Conditioning costs $O(m^3)$. Near degeneracy, verify sensitivity to link weights and units. The small residual of a linear solve alone cannot establish forward accuracy.

For long time series, consider [state augmentation](https://arxiv.org/abs/2601.02527) or [structured exposure covariances](https://arxiv.org/abs/2601.02462). These approaches exploit temporal structure beyond the dense reference calculation. For linear stochastic equations and filtering see [Särkkä and Solin](https://users.aalto.fi/~ssarkka/pub/sde_book.pdf).
