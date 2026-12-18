#include <astrochemistry/lines/observing.hpp>
#include <fstream>
#include <iomanip>

int main(int argc, char** argv) {
  using namespace astrochemistry::lines;
  if (argc != 2) return 2;
  auto co = load_lamda(std::string(argv[1]) + "/lamda-co/co.dat");
  std::ofstream file("co.csv");
  file << std::setprecision(13) << "redshift,density,Tbg,excitation,contrast,integral,observer\n";
  for (double total : {300., 3000., 300000.}) {
    for (int k = 0; k <= 160; ++k) {
      double z = k * .05;
      Cloud gas{20, {{2, .75 * total}, {3, .25 * total}}, 1e16, 2, cmb(z)};
      const auto l = solve(co, gas).lines[0];
      auto rest = observe(l, 0, 1e-12), obs = observe(l, z, 1e-12);
      file << z << ',' << total << ',' << gas.background << ',' << l.excitation << ',' << rest.mean_kelvin << ','
           << l.integrated() << ',' << obs.mean_kelvin << '\n';
    }
  }
  return !file;
}
