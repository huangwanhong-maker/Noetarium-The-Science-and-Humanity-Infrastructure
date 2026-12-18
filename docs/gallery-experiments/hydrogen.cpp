#include <astronomy/cosmology/hydrogen21.hpp>
#include <fstream>
#include <iomanip>

int main() {
  using namespace astronomy::cosmology;
  const Recombination history(planck_2018());
  std::ofstream out("hydrogen.csv");
  out << std::setprecision(13) << "redshift,frequency,gas,spin,cmb,brightness,tau\n";
  for (int i = 300; i <= 3000; ++i) {
    const auto line = hydrogen21(history, i * .1);
    out << i * .1 << ',' << line.frequency_mhz << ',' << line.gas_temperature << ',' << line.spin_temperature << ','
        << line.radiation_temperature << ',' << line.brightness_mk << ',' << line.optical_depth << '\n';
  }
  return !out;
}
