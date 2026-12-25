// Acoustic phonetics and speech science:
//   - Mel psychoacoustic pitch scale (O'Shaughnessy 1987) & exact inverse
//   - Zwicker & Terhardt (1980) Bark critical-band rate scale
//   - Uniform vocal-tract quarter-wave resonant formant frequencies F_k = (2k - 1) c / (4 L)
//   - Fant (1960) source-filter single-formant resonance transfer magnitude |H(f)|
//   - Vowel Space Area (VSA) triangle in (F1, F2) plane via exact shoelace determinant
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact acoustics & coordinate transforms): uniform closed-open tube odd-harmonic
//     quarter-wave resonances, exact Mel forward/inverse bijection, exact 2D triangle area,
//     and Fant second-order pole transfer peak at resonance.
//   - Grade B (psychoacoustic/physiological reference parameters): Zwicker Bark fit, standard
//     adult vocal-tract length L ~ 17.5 cm, speed of sound in warm humid air c ~ 350 m/s.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace linguistics::phonetics {

inline constexpr double kPi                 = 3.14159265358979323846;
inline constexpr double kWarmAirSoundSpeed  = 350.0;  // m/s (37 C humid vocal tract)
inline constexpr double kDefaultTractLength = 0.175;  // m (17.5 cm neutral adult vocal tract)

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("linguistics::phonetics: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Mel & Bark Psychoacoustic Frequency Scales
// ============================================================================================

// Standard Mel scale: m(f) = 2595 * log10(1 + f / 700).
inline double hz_to_mel(double freq_Hz) {
  detail::require(freq_Hz >= 0.0, "non-negative frequency required");
  return 2595.0 * std::log10(1.0 + freq_Hz / 700.0);
}

inline double mel_to_hz(double mel) {
  detail::require(mel >= 0.0, "non-negative Mel value required");
  return 700.0 * (std::pow(10.0, mel / 2595.0) - 1.0);
}

// Zwicker & Terhardt (1980) analytical Bark critical-band scale [Bark].
inline double hz_to_bark(double freq_Hz) {
  detail::require(freq_Hz >= 0.0, "non-negative frequency required");
  return 13.0 * std::atan(0.00076 * freq_Hz) + 3.5 * std::atan(std::pow(freq_Hz / 7500.0, 2));
}

// ============================================================================================
// 2. Uniform Vocal-Tract Quarter-Wave Formants & Fant (1960) Source-Filter Resonance
// ============================================================================================

// Exact k-th formant resonance (k >= 1) of a uniform closed-open tube of length L [m]:
//   F_k = (2 k - 1) * c / (4 * L).
// For L = 0.175 m, c = 350 m/s: F1 = 500 Hz, F2 = 1500 Hz, F3 = 2500 Hz (neutral schwa).
inline double uniform_tube_formant_Hz(int k_mode, double tract_length_m = kDefaultTractLength,
                                      double sound_speed_m_s = kWarmAirSoundSpeed) {
  detail::require(k_mode >= 1 && tract_length_m > 0.0 && sound_speed_m_s > 0.0,
                  "positive mode index, tract length, and sound speed required");
  return static_cast<double>(2 * k_mode - 1) * sound_speed_m_s / (4.0 * tract_length_m);
}

// Fant (1960) normalized single-formant analog resonator magnitude |H(f)| with DC gain |H(0)| == 1:
//   |H(f)| = (F^2 + (B/2)^2) / sqrt( (F^2 - f^2 + (B/2)^2)^2 + (f * B)^2 ),
// where F is formant frequency [Hz] and B is 3-dB bandwidth [Hz].
inline double fant_formant_magnitude(double freq_Hz, double formant_F_Hz, double bandwidth_B_Hz) {
  detail::require(freq_Hz >= 0.0 && formant_F_Hz > 0.0 && bandwidth_B_Hz > 0.0,
                  "valid non-negative frequency and positive F, B required");
  const double hb = 0.5 * bandwidth_B_Hz;
  const double num = formant_F_Hz * formant_F_Hz + hb * hb;
  const double re = num - freq_Hz * freq_Hz;
  const double im = freq_Hz * bandwidth_B_Hz;
  return num / std::hypot(re, im);
}

// ============================================================================================
// 3. Vowel Space Area (VSA) Triangle in (F1, F2) Plane
// ============================================================================================

struct FormantPair {
  double f1_Hz = 0.0;
  double f2_Hz = 0.0;
};

// Exact area of the corner-vowel triangle (typically /i/, /a/, /u/) in Hz^2:
//   VSA = 0.5 * | F1_i (F2_a - F2_u) + F1_a (F2_u - F2_i) + F1_u (F2_i - F2_a) |.
inline double vowel_space_area_Hz2(FormantPair v1, FormantPair v2, FormantPair v3) {
  return 0.5 * std::abs(v1.f1_Hz * (v2.f2_Hz - v3.f2_Hz) +
                        v2.f1_Hz * (v3.f2_Hz - v1.f2_Hz) +
                        v3.f1_Hz * (v1.f2_Hz - v2.f2_Hz));
}

}  // namespace linguistics::phonetics