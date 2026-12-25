#include <calx/verification/check.hpp>
#include <linguistics/phonetics/phonetics.hpp>

#include <cmath>

int main() {
  using namespace linguistics::phonetics;
  calx::verification::Suite s;

  // 1. Mel scale exact forward/inverse bijection & Bark monotonicity
  s.check("Mel(0 Hz) == 0", hz_to_mel(0.0), 1e-13);
  s.check("Mel(1000 Hz) == 2595*log10(1 + 1000/700)",
          std::abs(hz_to_mel(1000.0) - 2595.0 * std::log10(1.0 + 1000.0 / 700.0)), 1e-11);
  s.check("Exact Mel round-trip mel_to_hz(hz_to_mel(1750)) == 1750",
          std::abs(mel_to_hz(hz_to_mel(1750.0)) - 1750.0), 1e-11);
  s.require("Zwicker Bark scale strictly increasing (0 < 500 < 2000 < 8000 Hz)",
            hz_to_bark(0.0) < hz_to_bark(500.0) && hz_to_bark(500.0) < hz_to_bark(2000.0) &&
                hz_to_bark(2000.0) < hz_to_bark(8000.0));

  // 2. Neutral adult schwa uniform vocal-tract formants (L = 17.5 cm, c = 350 m/s -> 500, 1500, 2500 Hz)
  const double f1 = uniform_tube_formant_Hz(1);
  const double f2 = uniform_tube_formant_Hz(2);
  const double f3 = uniform_tube_formant_Hz(3);
  s.check("Schwa F1 == 500 Hz", std::abs(f1 - 500.0), 1e-12);
  s.check("Schwa F2 == 1500 Hz (3 * F1)", std::abs(f2 - 1500.0), 1e-12);
  s.check("Schwa F3 == 2500 Hz (5 * F1)", std::abs(f3 - 2500.0), 1e-12);
  s.check("Exact uniform formant spacing F2 - F1 == F3 - F2 == 1000 Hz",
          std::abs((f3 - f2) - (f2 - f1)), 1e-12);

  // 3. Fant (1960) source-filter resonator DC normalization |H(0)| == 1 & resonance amplification |H(F)| > 1
  s.check("Fant resonator DC gain |H(0)| == 1", std::abs(fant_formant_magnitude(0.0, 500.0, 60.0) - 1.0), 1e-13);
  s.require("Fant resonator peaks strongly at formant frequency F1=500 Hz",
            fant_formant_magnitude(500.0, 500.0, 60.0) > 8.0);

  // 4. Vowel Space Area for canonical Peterson-Barney corner vowels (/i/, /a/, /u/)
  //    /i/: (270, 2290), /a/: (730, 1090), /u/: (300, 870) -> VSA > 250,000 Hz^2
  const double vsa = vowel_space_area_Hz2({270.0, 2290.0}, {730.0, 1090.0}, {300.0, 870.0});
  s.check("Peterson-Barney corner VSA exact determinant == 308600 Hz^2", std::abs(vsa - 308600.0), 1e-9);

  return s.done();
}
