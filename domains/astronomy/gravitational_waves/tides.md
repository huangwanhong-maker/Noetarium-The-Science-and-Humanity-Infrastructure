# Aligned spins and stellar tides in a Fourier inspiral

[`TaylorF2`](include/astronomy/gravitational_waves/tides.hpp) predicts the
face-on complex strain of a quasi-circular compact binary during inspiral.
It shares masses, distance units and the sign of the Fourier phase with
[`Coalescence`](include/astronomy/gravitational_waves/coalescence.hpp).
The two stars can have different deformabilities and spin-induced quadrupoles.

```cpp
#include <iostream>
#include <astronomy/gravitational_waves/tides.hpp>

namespace gw = astronomy::gravitational_waves;

int main() {
  // Detector-frame solar masses, aligned spins, Lambda_1, Lambda_2, kappa_1, kappa_2.
  const gw::TaylorF2 stars(1.6, 1.3, 0.10, -0.05, 111, 550, 4, 7);
  const auto h = stars(500, 125);             // 500 Hz, 125 Mpc, strain per Hz
  const double shift = stars.tidal_phase(500); // radians
  const double lambda = stars.inspiral().tides; // combined deformability
  const double end = stars.last_frequency();   // Hz, exclusive
  std::cout << h << ' ' << shift << ' ' << lambda << ' ' << end << '\n';
}
```

Masses already include the redshift factor 1 + z. Each dimensionless spin χᵢ
is signed along the orbital axis with |χᵢ| < 1. The nonnegative quadrupolar
deformability Λᵢ and positive κᵢ are independent inputs. In geometric units
the spin-induced mass quadrupole is Qᵢ = −κᵢ mᵢ³ χᵢ². The defaults are zero
spin, zero deformability and κᵢ = 1 (Kerr). For spinning stars supply κᵢ
explicitly. The example values are illustrative and impose no equation of state.

## Phase and amplitude

The implementation starts from the [physis inspiral series](../../../foundations/physis/gravitation/include/physis/gravitation/inspiral.hpp).
Write M = m₁ + m₂ in light travel seconds, Xᵢ = mᵢ/M, η = X₁X₂ and
v = (πMf)^(1/3). The intrinsic phase is

    Ψ = 3/(128 η v⁵) [ Σ₀⁷ (aₖ + bₖ log v) vᵏ + Σ₁₀¹⁵ tₖ vᵏ ].

The point-mass terms run through 3.5 post-Newtonian order
([Buonanno et al., Eq. 3.18](https://arxiv.org/abs/0907.0700)). The code
keeps the 1.5PN spin-orbit and 2PN Kerr spin terms from physis, adds the
2PN non-Kerr quadrupole, and includes [spin-orbit coupling through
3.5PN](https://arxiv.org/abs/1303.7412) and [quadratic spin effects through
3PN](https://arxiv.org/abs/1501.01529). The amplitude remains the leading
quadrupole result, proportional to chirp mass to the 5/6 power and f^(−7/6)
divided by luminosity distance. The returned waveform is A exp(−iΨ).
To include coalescence time t and gravitational-wave phase φ with the usual
stationary phase offset, multiply by exp[−i(2πft − φ − π/4)]. Apply inclination,
detector response and site delays separately as in the [network guide](network.md).

The optional ninth argument selects the adiabatic mass quadrupole tidal terms.
The leading coefficient is −39 Λ̃/2. Higher terms retain the individual Λᵢ.

| `gw::TidalSeries` value | Tidal powers of v inside the brackets |
|---|---|
| `leading_5pn` | 10 |
| `through_6pn` | 10, 12 |
| `corrected_75pn` (default) | 10, 12, 13, 14, 15 with the 2025 correction |
| `lalsuite_8_0_2` | 10, 12, 13, 14, 15 as in the reference release |

The default follows [Narikawa, Uchikata & Tanaka, Eq. 4 in version 5](https://arxiv.org/pdf/2106.09193v5)
including the [Henry, Faye & Blanchet correction](https://arxiv.org/abs/2005.13367v4).
Two coefficients at 7PN differ from those in [LALSuite 8.0.2](https://pypi.org/project/lalsuite/8.0.2/).
Subtracting the older phase from the corrected one gives exactly

    ΔΨ = −(5/12) (πMf)³ (Λ₁ X₁⁴ + Λ₂ X₂⁴).

For two 1.4 solar mass stars with Λ₁ = Λ₂ = 370, this is −0.00306128 rad
at 1250 Hz. Use `tidal_phase(f)` to isolate the entire tidal term accurately
even at low frequencies where the point-mass phase is large.

## Domain and verification

The one-sided waveform and `height` vanish at f ≤ 0 and at or above the
Schwarzschild test-particle ISCO frequency 1/(6^(3/2) π M). The phase
functions accept positive frequencies and evaluate the series directly.
Use a lower analysis cutoff when stellar contact, tidal disruption or strong
gravity occurs earlier. The ISCO convention makes no prediction of those
events. The approximation requires v small and omits precession, eccentricity,
cubic spin terms, dynamical tides, current quadrupole and mass octupole tides,
merger, ringdown and higher harmonics.

[The independent check](tests/check_tides.cpp) reads [66 frozen samples](tests/fixtures/taylorf2_reference.txt)
covering five binaries, including a mixed binary and unequal spinning stars.
It checks the unwrapped phase and complex strain at 5PN, 6PN and the reference
7.5PN tidal order. The corrected default is checked against the analytic
difference above. The reference phase agrees within 10⁻¹⁰ rad and the complex
strain within 2 × 10⁻¹⁰ relative error. The shared Mpc/c constant accounts for
about 1.59 × 10⁻¹⁰ of that relative amplitude difference. These are numerical
agreement tests between implementations. Model errors can be much larger.

Only fixture regeneration needs Python. In an isolated environment with
`lalsuite==8.0.2`, run [the generator](tests/fixtures/taylorf2_reference.py).
It obtains complex strain from `SimInspiralTaylorF2` at a 1 Hz grid spacing.
The associated one-second time shift is an integer number of cycles on every
sample. An orbital reference phase of 3π/8 cancels the sign and stationary
phase offset in that routine. The unwrapped phase uses the coefficients from
`SimInspiralTaylorF2AlignedPhasing`. Phase and spin order are 7, amplitude
order is zero, and the quadrupole deviations passed to LAL are κᵢ − 1.
