# Acoustic Phonetics: Perceptual Scales, Uniform Vocal-Tract Formants, and Vowel Space Area

*Companion note to `linguistics::phonetics` ([ADR 0293](../../../development/decisions/0293-market-competition-and-acoustic-phonetics-wave10.md)). Machine-checked theorems `C11`–`C20` live in [`CompetitionAndPhoneticsLaws.lean`](../../../formal/lean/Noetarium/CompetitionPhonetics/CompetitionAndPhoneticsLaws.lean).*

## 1. Perceptual Frequency Scales (Mel and Bark)

- **Mel scale (O'Shaughnessy 1987):** $m(f) = 2595\log_{10}(1 + f / 700)$, with exact algebraic inverse $f(m) = 700(10^{m/2595} - 1)$.
- **Bark critical-band rate (Zwicker & Terhardt 1980):** $z(f) = 13\arctan(0.00076\,f) + 3.5\arctan((f / 7500)^2)$.

## 2. Quarter-Wave Vocal-Tract Formants and Fant (1960) Source–Filter Resonance

A uniform closed–open vocal tract of length $L$ filled with warm humid air ($c \approx 350\ \mathrm{m/s}$) resonates at odd quarter-wave harmonics:
$$F_k = \frac{(2k - 1)c}{4L}, \qquad k = 1, 2, 3, \dots$$
For neutral adult $L = 17.5\ \mathrm{cm}$, $(F_1, F_2, F_3) = (500, 1500, 2500)\ \mathrm{Hz}$ (canonical schwa /ə/), with constant inter-formant spacing $\Delta F = c / (2L) = 1000\ \mathrm{Hz}$. Each single-formant resonance with center frequency $F$ and bandwidth $B$ obeys Fant's normalized transfer magnitude $|H(f)| = (F^2 + (B/2)^2)/\sqrt{(F^2 - f^2 + (B/2)^2)^2 + (fB)^2}$, with exact DC gain $|H(0)| = 1$.

## 3. Vowel Space Area (VSA)

The corner-vowel triangle $(/i/, /a/, /u/)$ in the $(F_1, F_2)$ plane has exact area $\mathrm{VSA} = \frac{1}{2}|F_{1,i}(F_{2,a} - F_{2,u}) + F_{1,a}(F_{2,u} - F_{2,i}) + F_{1,u}(F_{2,i} - F_{2,a})|$, invariant under uniform frequency shifts and cyclic vertex permutations.
