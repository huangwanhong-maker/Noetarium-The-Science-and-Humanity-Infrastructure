// Checks of oceanography::seawater: UNESCO (1983) EOS-80 seawater density reference check values at 0 & 10000 dbar,
// Fofonoff/Bryden potential temperature, Brunt-Vaisala stratification, Millero freezing point, and SOFAR sound channel.

#include <oceanography/seawater/seawater.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace os = oceanography::seawater;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact UNESCO (1983, Technical Paper 44) EOS-80 Reference Check Values!
  // S = 35 psu, T = 25 C, p = 0 dbar -> rho = 1023.34306 kg/m^3
  // S = 35 psu, T =  5 C, p = 0 dbar -> rho = 1027.67547 kg/m^3
  // S = 35 psu, T =  5 C, p = 10000 dbar -> rho = 1069.48914 kg/m^3 (Fofonoff & Millard 1983, UNESCO Tech Paper 44)
  s.check("UNESCO EOS-80 check value rho(35, 25 C, 0 dbar) == 1023.34306 kg/m^3",
          os::density_kg_m3(35.0, 25.0, 0.0) - 1023.34306, 1e-4);
  s.check("UNESCO EOS-80 check value rho(35, 5 C, 0 dbar) == 1027.67547 kg/m^3",
          os::density_kg_m3(35.0, 5.0, 0.0) - 1027.67547, 1e-4);
  s.check("UNESCO EOS-80 deep-ocean check value rho(35, 5 C, 10000 dbar) == 1069.48914 kg/m^3",
          os::density_kg_m3(35.0, 5.0, 10000.0) - 1069.48914, 1e-3);

  // ---- 2. Potential Temperature (Fofonoff 1977 UNESCO check value: S=40, T=40, p=10000 dbar -> theta = 36.89073 C)
  s.check("UNESCO potential temperature check theta(40, 40 C, 10000 -> 0 dbar) == 36.89073 C",
          os::potential_temperature_C(40.0, 40.0, 10000.0, 0.0) - 36.89073, 5e-4);

  // ---- 3. Brunt-Vaisala Stratification & Seawater Freezing Point
  const double rho_sfc = os::density_kg_m3(35.0, 20.0, 0.0);
  const double rho_200 = os::density_kg_m3(35.0, 10.0, 0.0);
  s.require("thermocline (20 C -> 10 C over 200 m) is stably stratified (N^2 > 5e-5 s^-2)",
            os::brunt_vaisala_N2(rho_sfc, rho_200, 200.0) > 5e-5);
  s.check("UNESCO freezing point of 35 psu surface seawater == -1.922 C",
          os::freezing_point_C(35.0, 0.0) - (-1.922), 0.005);

  // ---- 4. Mackenzie (1981) Sound Speed & SOFAR Deep Sound Channel Minimum (~1000 m)
  const double c_sfc  = os::sound_speed_m_s(20.0, 35.0, 0.0);     // warm surface ~ 1521 m/s
  const double c_1000 = os::sound_speed_m_s(4.0,  34.8, 1000.0);  // cold thermocline base ~ 1483 m/s (minimum!)
  const double c_4000 = os::sound_speed_m_s(2.0,  34.9, 4000.0);  // high-pressure abyss ~ 1526 m/s
  s.require("SOFAR sound channel minimum at ~1000 m is strictly slower than both surface and 4000 m abyss",
            c_1000 < c_sfc - 25.0 && c_1000 < c_4000 - 25.0);

  return s.done();
}
