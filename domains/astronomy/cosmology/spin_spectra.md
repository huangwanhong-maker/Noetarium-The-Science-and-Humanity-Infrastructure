# Full-sky spin correlations and E/B mixing

The [CMB solver](include/astronomy/cosmology/microwave_background.hpp) already uses Wigner transforms internally. The [survey module](../large_scale_structure/survey.md) supplies tomographic shear power, including intrinsic alignments, under first-order Limber projection. [spin_spectra.hpp](include/astronomy/cosmology/spin_spectra.hpp) connects such angular spectra to real-space correlations and masked measurements. The angular transform uses the full sphere. Any radial approximation used to obtain the original power remains in effect.

## Inputs and usage

`SpinPower{ee,bb,eb}` contains Cℓ from ℓ = 0, with zeros at 0 and 1. Empty BB or EB means zero. Supply `SpinPower{cmb.ee,cmb.bb}` for the existing CMB spectra or collect an E-mode spectrum for one shear-bin pair. EE, BB and symmetrized EB must refer to fields with a common scalar mask and map transfer function. Use consistent units throughout. Convert Dℓ to Cℓ by multiplying by 2π/[ℓ(ℓ+1)].

```cpp
#include <array>
#include <astronomy/cosmology/spin_spectra.hpp>
using namespace astronomy::cosmology;
SpinPower signal{std::vector<double>(36,1.)};
signal.ee[0]=signal.ee[1]=0.;
auto xi=spin_correlation(signal,0.1); // radians

auto mask=ring_mask_power(std::array{-1.,-.45,.25,1.},
                          std::array{.75,0.,1.},70);
std::vector<double> beam(36);
for (int l=0; l<=35; ++l) beam[l]=std::exp(-.0005*l*(l+1));
auto pseudo=pseudo_spin_power(signal,mask,35,beam);
SpinBandResponse response({2,6,13,24,36},mask,beam);
auto bands=response.decouple(pseudo);
```

The example starts with pure E power on 2 ≤ ℓ ≤ 35. A pair of weighted caps induces pseudo-BB = 0.0922302 at ℓ = 2. The first corrected B band is below 10⁻¹² in the **ensemble mean**. Individual realizations still have sample variance and ambiguous modes.

## Correlations and scalar masks

Use parallel-transported bases along the connecting great circle. For x = cos θ and wℓ = (2ℓ+1)/(4π), the convention follows the [polarization correlation method](https://arxiv.org/abs/astro-ph/0303414),

- `plus` = ∑ wℓ (EE + BB) d^ℓ_{2,2}(θ),
- `minus` + i `cross` = ∑ wℓ (EE − BB + 2i EB) d^ℓ_{2,−2}(θ).

The E+iB convention fixes the sign of the imaginary part. For an externally specified real scalar mask w(n), use W_L = ∑ₘ |w_Lm|²/(2L+1), including its monopole. A unit full sky is W₀ = 4π and all higher powers zero. `ring_mask_power` analytically integrates piecewise constant weights in cos(colatitude) and assumes zero outside the supplied edges. General masks can supply W_L directly.

For a statistically isotropic sky independent of its mask, `pseudo_spin_power` first multiplies the input by bℓ² if a map beam bℓ is supplied. It multiplies the correlation functions by ∑ (2L+1)W_L P_L(x)/(4π) and projects back onto the Wigner functions. Since each d here is polynomial in x of degree ℓ, the Gauss–Legendre rule integrates degree ℓ_in + ℓ_out + L_mask exactly in exact arithmetic. The cost is quadratic in comparable cutoffs with linear working storage. A mask spectrum through ℓ_in + ℓ_out covers all couplings between retained multipoles. Unmodeled sky power beyond ℓ_in can still leak in.

## Bandpowers and bias

Following [MASTER](https://arxiv.org/abs/astro-ph/0105302) and its [spin generalization](https://arxiv.org/abs/1809.09603), `SpinBandResponse` builds the binned expectation matrix K directly from the angular integrals. The model takes Cℓ constant in each half-open band [lower, upper) and zero outside the edge range. The measured pseudo spectra are averaged with weights 2ℓ+1. Edges need not be uniform. For B bands, matrix ordering is all B EE values, then BB and EB.

- `decouple(measured,bias)` bins the measured and optional additive pseudo spectra and returns K⁻¹ times their difference. Supply the expected noise bias **after** masking and measurement. The default bias is zero.
- `decouple_covariance(C)` propagates a supplied covariance of those binned differences as K⁻¹ C K⁻ᵀ. The caller supplies survey noise, sample variance and cross-correlations. Only dimensions, symmetry and diagonal signs are checked.
- `condition_number()` reports the 1-norm condition number. Rank loss and values ≥ 10¹⁰ throw. Even a nonsingular inverse can amplify noise strongly. Test wider bands and inspect errors.
- For a curved theoretical spectrum, compute the forward pseudo spectrum over a sufficiently padded input range and apply the same band correction as for data. This retains the response to within-bin variation. Correct separately for power outside the assumed band range or include guard bands.

The model takes measured powers or theory spectra as inputs. It does not reconstruct maps, purify B modes or infer a survey covariance. Signal-dependent masks can [bias standard MASTER](https://arxiv.org/abs/2302.05436). Other extensions include [component-dependent weights](https://arxiv.org/abs/2410.07077) and [catalogue template deprojection](https://arxiv.org/abs/2510.19912). The 2026 UNIONS analyses demonstrate why [B-mode checks](https://arxiv.org/abs/2604.03227) and [harmonic-space inference](https://arxiv.org/abs/2605.13543) require survey-specific scale cuts and validation.

## Independent checks

[Tests](tests/check_spin_spectra.cpp) compare against an independent SymPy sum of Wigner 3j symbols. Use Legendre coefficients (0.5,0.2,0.18,−0.06) for the mask, so W_L = 4π a_L²/(2L+1)². For each input k from 2 to 8 set (EE, BB, EB) = (1/k,1/(k+1)²,(−1)^k/(4k)). The contribution to output ℓ from k,L is multiplied by

(2k+1)(2L+1) W_L [wigner_3j(ℓ,k,L,2,−2,0)]²/(4π).

For odd ℓ+k+L, swap EE and BB and negate EB. The largest absolute discrepancy across the 30 outputs was 1.4×10⁻¹⁶. Other checks cover variance conservation with a mask, full-sky identity through ℓ = 256, caps, covariance, noise subtraction and ill-conditioned beams.

The optional [ESA/Planck 2018](https://arxiv.org/abs/1907.12875) test uses the measured EE column in the [registered product](../../../data/registry/planck-2018-spectra.json). Fetch with `python data/acquisition/fetch.py planck-2018-spectra`. Interpolate Dℓ linearly between published centers at each integer 48 through 1988, convert to Cℓ in μK², and zero the other modes. Independent SciPy `special.eval_jacobi` values use [(1±x)/2]² times P_{ℓ−2} with indices (0,4) and (4,0) respectively. At one degree these give ξ₊ = 0.56115717 and ξ₋ = 1.86070784 μK². The C++ result agrees to within 1.1×10⁻¹¹ μK² across five angles. This interpolation checks the transform on observational data. Planck's band windows and likelihood would be needed for parameter inference.
